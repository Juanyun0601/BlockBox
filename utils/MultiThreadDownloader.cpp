#include "MultiThreadDownloader.h"
#include "GithubAccelerator.h"

#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QPointer>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QTimer>
#include <QUrl>

namespace {
// 分段读写块大小：流式落盘/合并时按块处理，避免大文件一次性占用过多内存
constexpr qint64 kIoChunkSize = 1024 * 1024;
// 分段传输无数据流动的超时时间（触发后走断点续传重试）
constexpr int kSegmentTransferTimeoutMs = 120000;
// 大小探测（HEAD）重试上限
constexpr int kMaxHeadRetries = 2;
// 单次 Range 请求最多要多少字节：商店 CDN 会主动掐断过长的连接，
// 拆成小块请求后每次都是短连接，断了大不了从断点接着要，不会整段白下。
constexpr qint64 kMaxChunkBytes = 8 * 1024 * 1024;

QString humanSize(qint64 bytes)
{
    if (bytes < 1024)
        return QStringLiteral("%1 B").arg(bytes);
    if (bytes < 1024LL * 1024)
        return QStringLiteral("%1 KB").arg(bytes / 1024.0, 0, 'f', 1);
    if (bytes < 1024LL * 1024 * 1024)
        return QStringLiteral("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 1);
    return QStringLiteral("%1 GB").arg(bytes / (1024.0 * 1024.0 * 1024.0), 0, 'f', 2);
}
} // namespace

MultiThreadDownloader::MultiThreadDownloader(QObject *parent)
    : QObject(parent)
    , m_networkManager(new QNetworkAccessManager(this))
    , m_fileSize(0)
    , m_threadCount(4)
    , m_cancelled(false)
    , m_finished(false)
    , m_completedSegments(0)
{
}

MultiThreadDownloader::~MultiThreadDownloader()
{
    cancelDownload();
}

void MultiThreadDownloader::startDownload(const QString &url, const QString &savePath,
                                            int threadCount, const QString &taskId,
                                            const QString &userAgent)
{
    m_url = GithubAccelerator::instance()->accelerateUrl(url);
    m_savePath = savePath;
    m_threadCount = qBound(1, threadCount, 128);
    m_taskId = taskId;
    m_userAgent = userAgent.trimmed();
    if (m_userAgent.isEmpty()) {
        m_userAgent = QStringLiteral("BlockBox/1.0");
    }
    m_cancelled = false;
    m_finished = false;
    m_completedSegments = 0;
    m_segments.clear();
    m_activeReplies.clear();
    m_fileSize = 0;

    fetchFileSize();
}

void MultiThreadDownloader::fetchFileSize(int attempt)
{
    QNetworkRequest request(m_url);
    request.setHeader(QNetworkRequest::UserAgentHeader, m_userAgent);
    request.setRawHeader("Accept", "*/*");
    request.setTransferTimeout(15000);

    QNetworkReply *reply = m_networkManager->head(request);
    m_activeReplies.insert(reply);

    connect(reply, &QNetworkReply::finished, this, [this, reply, attempt]() {
        m_activeReplies.remove(reply);
        reply->deleteLater();

        if (m_cancelled) {
            failDownload(QStringLiteral("已取消"));
            return;
        }

        if (reply->error() != QNetworkReply::NoError) {
            if (attempt < kMaxHeadRetries) {
                QTimer::singleShot(1000, this, [this, attempt]() {
                    if (!m_cancelled && !m_finished)
                        fetchFileSize(attempt + 1);
                });
                return;
            }
            failDownload(QStringLiteral("无法获取文件信息: %1").arg(reply->errorString()));
            return;
        }

        qint64 fileSize = reply->header(QNetworkRequest::ContentLengthHeader).toLongLong();

        bool acceptRanges = false;
        QByteArray acceptRangesHeader = reply->rawHeader("Accept-Ranges");
        if (acceptRangesHeader.toLower() == "bytes") {
            acceptRanges = true;
        }

        if (!acceptRanges || fileSize <= 0) {
            failDownload(QStringLiteral("服务器不支持多线程分段下载（缺少 Accept-Ranges: bytes），请使用单线程下载"));
            return;
        }

        if (fileSize < 1024 * 1024) {
            m_threadCount = 1;
        }

        m_fileSize = fileSize;
        startSegmentDownloads();
    });
}

void MultiThreadDownloader::startSegmentDownloads()
{
    const QFileInfo saveInfo(m_savePath);
    const QString targetDir = saveInfo.absolutePath();
    QDir().mkpath(targetDir);

    // 分段临时文件放在目标文件所在盘：系统盘（Temp 目录）常常空间紧张，
    // 把两倍于安装包的数据写到系统盘上很容易下到一半就写失败。
    const QString baseName = saveInfo.fileName();
    const QString stamp = QString::number(QDateTime::currentMSecsSinceEpoch());
    m_tempDir = targetDir + QStringLiteral("/.blockbox_parts_") + baseName + QLatin1Char('_') + stamp;
    if (!QDir().mkpath(m_tempDir)) {
        m_tempDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
                    + QStringLiteral("/blockbox_segments_") + baseName + QLatin1Char('_') + stamp;
        QDir().mkpath(m_tempDir);
    }

    // 空间预检：整包都要落在目标盘上，空间不够就别下到一半才发现
    QStorageInfo storage(QFileInfo(m_tempDir).absolutePath());
    storage.refresh();
    if (storage.isValid() && storage.isReady()) {
        const qint64 freeBytes = storage.bytesAvailable();
        if (freeBytes > 0 && freeBytes < m_fileSize) {
            failDownload(QStringLiteral("磁盘空间不足：%1 还需要 %2 可用空间，当前只剩 %3，"
                                        "请换一个保存位置或清理磁盘后重试")
                             .arg(storage.displayName(),
                                  humanSize(m_fileSize),
                                  humanSize(freeBytes)));
            return;
        }
    }

    int actualThreads = qMin(m_threadCount, static_cast<int>(m_fileSize / (256 * 1024)));
    if (actualThreads < 1) actualThreads = 1;

    qint64 segmentSize = m_fileSize / actualThreads;
    m_segments.resize(actualThreads);

    for (int i = 0; i < actualThreads; ++i) {
        Segment &seg = m_segments[i];
        seg.index = i;
        seg.start = i * segmentSize;
        seg.end = (i == actualThreads - 1) ? m_fileSize - 1 : (i + 1) * segmentSize - 1;
        seg.tempPath = m_tempDir + QString("/seg_%1.tmp").arg(i);
        seg.completed = false;
        seg.reply = nullptr;
        seg.file = nullptr;
        seg.received = 0;
        seg.progressMark = 0;
        seg.pendingSkip = 0;
        seg.retries = 0;
    }

    for (int i = 0; i < actualThreads; ++i) {
        requestSegment(i);
    }
}

qint64 MultiThreadDownloader::segmentLength(int index) const
{
    if (index < 0 || index >= m_segments.size())
        return 0;
    const Segment &seg = m_segments.at(index);
    return seg.end - seg.start + 1;
}

void MultiThreadDownloader::requestSegment(int index)
{
    if (m_cancelled || m_finished)
        return;
    if (index < 0 || index >= m_segments.size())
        return;

    Segment &seg = m_segments[index];
    if (seg.completed)
        return;

    // 打开/续写分段临时文件
    if (!seg.file) {
        seg.file = new QFile(seg.tempPath, this);
        QIODevice::OpenMode mode = QIODevice::WriteOnly;
        if (seg.received > 0)
            mode |= QIODevice::Append;
        if (!seg.file->open(mode)) {
            const QString err = seg.file->errorString();
            delete seg.file;
            seg.file = nullptr;
            failDownload(QStringLiteral("无法写入分段 %1 文件: %2").arg(index).arg(err));
            return;
        }
    }

    const qint64 from = seg.start + seg.received;
    if (from > seg.end) {
        // 分段已收满（例如服务器曾发送超额数据），直接收尾
        finalizeSegment(index);
        return;
    }

    // 每次只请求一小块（服务器常会掐断长连接），下一块从续传点接着要
    const qint64 chunkEnd = qMin(seg.end, from + kMaxChunkBytes - 1);

    QNetworkRequest request(m_url);
    request.setHeader(QNetworkRequest::UserAgentHeader, m_userAgent);
    request.setRawHeader("Accept", "*/*");
    request.setRawHeader("Range", QString("bytes=%1-%2").arg(from).arg(chunkEnd).toUtf8());
    request.setTransferTimeout(kSegmentTransferTimeoutMs);
    request.setAttribute(QNetworkRequest::Http2AllowedAttribute, false);

    QNetworkReply *reply = m_networkManager->get(request);
    m_activeReplies.insert(reply);
    seg.reply = reply;
    seg.pendingSkip = -1; // 由首个数据块按响应状态决定是否丢弃前导字节

    reply->setProperty("segIndex", index);

    connect(reply, &QNetworkReply::finished, this, &MultiThreadDownloader::onSegmentFinished);

    connect(reply, &QNetworkReply::readyRead, this, [this, index, reply]() {
        if (index < 0 || index >= m_segments.size())
            return;
        Segment &seg = m_segments[index];
        if (seg.reply != reply || m_cancelled)
            return;
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        consumeReplyData(index, reply, status);
    });

    connect(reply, &QNetworkReply::downloadProgress, this,
        [this](qint64 bytesReceived, qint64 bytesTotal) {
            Q_UNUSED(bytesReceived);
            Q_UNUSED(bytesTotal);
            updateProgress();
        });
}

// 将响应数据流式写入分段文件；返回 false 表示发生致命写入错误（已安排失败流程）
bool MultiThreadDownloader::consumeReplyData(int index, QNetworkReply *reply, int status)
{
    if (m_cancelled || m_finished)
        return false;
    if (index < 0 || index >= m_segments.size())
        return false;

    Segment &seg = m_segments[index];
    const qint64 segLen = segmentLength(index);

    // 服务器忽略 Range 返回全量内容（非 206）时，丢弃响应中位于本分段之前的字节
    if (seg.pendingSkip < 0)
        seg.pendingSkip = (status == 206) ? 0 : (seg.start + seg.received);

    while (reply->bytesAvailable() > 0) {
        if (seg.received >= segLen) {
            // 已收满本分段，丢弃服务器多发的数据
            if (reply->read(kIoChunkSize).isEmpty())
                return true;
            continue;
        }

        QByteArray data;
        if (seg.pendingSkip > 0) {
            data = reply->read(qMin<qint64>(seg.pendingSkip, kIoChunkSize));
            if (data.isEmpty())
                return true;
            seg.pendingSkip -= data.size();
            continue;
        }

        data = reply->read(qMin<qint64>(kIoChunkSize, segLen - seg.received));
        if (data.isEmpty())
            return true;

        qint64 off = 0;
        while (off < data.size()) {
            const qint64 n = seg.file->write(data.constData() + off, data.size() - off);
            if (n <= 0) {
                // 写盘失败（磁盘满等）：终止该请求并直接失败，重试也无法恢复
                seg.reply = nullptr;
                seg.file->close();
                reply->abort();
                const QString msg = QStringLiteral("无法写入分段 %1 文件: %2")
                                        .arg(index).arg(seg.file->errorString());
                delete seg.file;
                seg.file = nullptr;
                QTimer::singleShot(0, this, [this, msg]() { failDownload(msg); });
                return false;
            }
            off += n;
            seg.received += n;
        }
        updateProgress();
    }
    return true;
}

void MultiThreadDownloader::onSegmentFinished()
{
    QNetworkReply *reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) return;

    m_activeReplies.remove(reply);

    int segIndex = reply->property("segIndex").toInt();
    if (segIndex < 0 || segIndex >= m_segments.size()) {
        reply->deleteLater();
        return;
    }

    Segment &seg = m_segments[segIndex];
    if (seg.reply != reply) {
        reply->deleteLater();
        return;
    }
    seg.reply = nullptr;

    if (m_cancelled) {
        reply->deleteLater();
        return;
    }

    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QNetworkReply::NetworkError err = reply->error();
    QString errorStr = reply->errorString();

    // 不管是正常结束还是被服务器提前断开，都先把已经到达的数据落盘（否则每次断线都白丢一截）
    if (!consumeReplyData(segIndex, reply, status))
        return;
    reply->deleteLater();

    const qint64 segLen = segmentLength(segIndex);
    seg.lastError = (err == QNetworkReply::NoError) ? QStringLiteral("传输不完整") : errorStr;

    if (seg.received >= segLen) {
        finalizeSegment(segIndex);
        return;
    }

    // 这次连接有进展：说明断线只是 CDN 掐长连接，直接接着要下一块，不算失败
    if (seg.received > seg.progressMark) {
        seg.progressMark = seg.received;
        seg.retries = 0;
        requestSegment(segIndex);
        return;
    }

    // 服务器明确拒绝访问（节点限流 / 防盗链 / 地址失效）：原地重试只会一直失败，
    // 直接报错让上层换下一个下载节点
    if (status == 401 || status == 403 || status == 404 || status == 416) {
        failDownload(QStringLiteral("下载节点拒绝访问（HTTP %1），请换一个节点重试").arg(status));
        return;
    }

    // 一点数据都没拿到：才计入失败次数，退避后断点续传重试
    retrySegment(segIndex, seg.lastError);
}

void MultiThreadDownloader::finalizeSegment(int index)
{
    if (index < 0 || index >= m_segments.size())
        return;

    Segment &seg = m_segments[index];
    if (seg.file) {
        seg.file->close();
        delete seg.file;
        seg.file = nullptr;
    }
    if (!seg.completed) {
        seg.completed = true;
        seg.received = segmentLength(index);
        ++m_completedSegments;
    }

    updateProgress();

    if (m_completedSegments >= m_segments.size()) {
        mergeSegments();
    }
}

void MultiThreadDownloader::retrySegment(int index, const QString &reason)
{
    Segment &seg = m_segments[index];
    seg.retries++;

    qWarning() << "[MultiThreadDownloader] 分段" << index << "失败（" << reason
               << "），第" << seg.retries << "/" << kMaxSegmentRetries << "次断点续传重试";

    // 关闭句柄落盘，续传点以磁盘上实际字节数为准
    if (seg.file) {
        seg.file->close();
        delete seg.file;
        seg.file = nullptr;
    }
    QFile diskFile(seg.tempPath);
    if (diskFile.size() >= 0)
        seg.received = qMin(seg.received, diskFile.size());

    if (seg.retries > kMaxSegmentRetries) {
        failDownload(QStringLiteral("分段 %1 下载失败（已断点续传重试 %2 次）: %3")
                         .arg(index).arg(kMaxSegmentRetries).arg(reason));
        return;
    }

    // 递增退避后重试
    const int delay = qMin(1000 * seg.retries, 5000);
    QTimer::singleShot(delay, this, [this, index]() {
        requestSegment(index);
    });
}

void MultiThreadDownloader::mergeSegments()
{
    QFile outFile(m_savePath);
    if (!outFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        failDownload(QStringLiteral("无法创建输出文件: %1").arg(m_savePath));
        return;
    }

    for (int i = 0; i < m_segments.size(); ++i) {
        QFile segFile(m_segments[i].tempPath);
        const qint64 expected = segmentLength(i);
        if (!segFile.open(QIODevice::ReadOnly) || segFile.size() != expected) {
            outFile.close();
            failDownload(QStringLiteral("分段 %1 数据不完整，无法合并").arg(i));
            return;
        }
        while (!segFile.atEnd()) {
            const QByteArray chunk = segFile.read(kIoChunkSize);
            if (chunk.isEmpty() || outFile.write(chunk) != chunk.size()) {
                outFile.close();
                failDownload(QStringLiteral("写入输出文件失败: %1").arg(m_savePath));
                return;
            }
        }
        segFile.close();
    }
    outFile.close();

    // 合并结果必须和服务器声明的大小一致，否则不能当成下载成功（宁可失败重下，也别装坏包）
    const qint64 written = QFileInfo(m_savePath).size();
    if (written != m_fileSize) {
        QFile::remove(m_savePath);
        failDownload(QStringLiteral("文件大小不一致（期望 %1，实际 %2），下载已作废，请重试")
                         .arg(humanSize(m_fileSize), humanSize(written)));
        return;
    }

    cleanup();

    qDebug() << "[MultiThreadDownloader] 下载完成：" << m_savePath;
    m_finished = true;
    emit downloadCompleted(m_taskId, m_savePath);
}

void MultiThreadDownloader::updateProgress()
{
    qint64 totalReceived = 0;
    for (const Segment &seg : m_segments) {
        totalReceived += qMin<qint64>(seg.received, seg.end - seg.start + 1);
    }
    emit downloadProgress(m_taskId, totalReceived, m_fileSize);
}

void MultiThreadDownloader::failDownload(const QString &error)
{
    if (m_finished)
        return;
    m_finished = true;
    m_cancelled = true;
    cleanup();
    qWarning() << "[MultiThreadDownloader] 下载失败：" << error;
    emit downloadFailed(m_taskId, error);
}

void MultiThreadDownloader::cancelDownload()
{
    m_cancelled = true;
    cleanup();
}

void MultiThreadDownloader::cleanup()
{
    const QSet<QNetworkReply*> replies = m_activeReplies;
    m_activeReplies.clear();
    for (QNetworkReply *reply : replies) {
        disconnect(reply, nullptr, this, nullptr);
        reply->abort();
        reply->deleteLater();
    }

    for (Segment &seg : m_segments) {
        seg.reply = nullptr;
        if (seg.file) {
            seg.file->close();
            delete seg.file;
            seg.file = nullptr;
        }
    }
    m_segments.clear();

    if (!m_tempDir.isEmpty()) {
        QDir dir(m_tempDir);
        if (dir.exists()) {
            dir.removeRecursively();
        }
        m_tempDir.clear();
    }
}
