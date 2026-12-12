/**
 * @file   HorizonDownload.cpp
 * @brief  Horizon 运行时/游戏包的下载器实现
 * @author BlockBox Team
 * @date   2026-12-05
 */
#include "HorizonDownload.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFileInfo>
#include <QNetworkRequest>
#include <QUrl>

HorizonDownload::HorizonDownload(QObject *parent)
    : QObject(parent)
{
}

HorizonDownload::~HorizonDownload()
{
    abort();
}

bool HorizonDownload::isRunning() const
{
    return m_reply != nullptr && !m_finished;
}

void HorizonDownload::start(const QString &url, const QString &destPath, const QString &expectedSha,
                            qint64 expectedSize)
{
    start(QStringList{url}, destPath, expectedSha, expectedSize);
}

void HorizonDownload::start(const QStringList &urls, const QString &destPath,
                            const QString &expectedSha, qint64 expectedSize)
{
    abort();

    m_urls.clear();
    for (const QString &url : urls) {
        if (!url.trimmed().isEmpty() && !m_urls.contains(url))
            m_urls << url;
    }
    m_urlIndex = 0;
    m_destPath = destPath;
    m_expectedSha = expectedSha.trimmed().toLower();
    m_expectedSize = expectedSize;
    m_received = 0;
    m_lastError.clear();
    m_finished = false;

    if (m_urls.isEmpty()) {
        fail(tr("没有可用的下载地址。"));
        return;
    }

    QDir().mkpath(QFileInfo(destPath).absolutePath());
    beginCurrentUrl();
}

void HorizonDownload::beginCurrentUrl()
{
    if (m_urlIndex >= m_urls.size()) {
        fail(m_lastError.isEmpty() ? tr("所有下载源都失败了。") : m_lastError);
        return;
    }

    m_url = m_urls.at(m_urlIndex);
    m_received = 0;

    // 先落在 .part 上，校验通过再改名，中途断掉不会留下"看起来完整"的包
    m_file.setFileName(m_destPath + QStringLiteral(".part"));
    if (!m_file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        fail(tr("无法写入下载文件：%1").arg(m_file.errorString()));
        return;
    }

    m_hash = new QCryptographicHash(QCryptographicHash::Sha256);

    if (!m_manager)
        m_manager = new QNetworkAccessManager(this);

    if (m_urlIndex > 0)
        emit sourceChanged(m_url);

    QNetworkRequest request{QUrl(m_url)};
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("BlockBox/1.0"));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(60000);

    m_reply = m_manager->get(request);
    connect(m_reply, &QNetworkReply::readyRead, this, &HorizonDownload::onReadyRead);
    connect(m_reply, &QNetworkReply::finished, this, &HorizonDownload::onReplyFinished);
    connect(m_reply, &QNetworkReply::errorOccurred, this, &HorizonDownload::onReplyError);
}

void HorizonDownload::retryNextUrl(const QString &reason)
{
    if (m_finished)
        return;
    if (!reason.isEmpty())
        m_lastError = reason;

    if (m_reply) {
        auto *reply = m_reply;
        m_reply = nullptr;
        disconnect(reply, nullptr, this, nullptr);
        reply->abort();
        reply->deleteLater();
    }
    cleanup();

    ++m_urlIndex;
    if (m_urlIndex < m_urls.size()) {
        beginCurrentUrl();
        return;
    }

    m_finished = true;
    emit finished(false, m_lastError.isEmpty() ? tr("所有下载源都失败了。") : m_lastError,
                  m_destPath);
}

void HorizonDownload::abort()
{
    if (!m_reply)
        return;
    m_finished = true;
    auto *reply = m_reply;
    m_reply = nullptr;
    disconnect(reply, nullptr, this, nullptr);
    reply->abort();
    reply->deleteLater();
    cleanup();
}

void HorizonDownload::cleanup()
{
    if (m_file.isOpen())
        m_file.close();
    if (QFileInfo::exists(m_file.fileName()))
        QFile::remove(m_file.fileName());
    delete m_hash;
    m_hash = nullptr;
}

void HorizonDownload::fail(const QString &message)
{
    if (m_finished)
        return;
    m_finished = true;
    if (m_reply) {
        auto *reply = m_reply;
        m_reply = nullptr;
        disconnect(reply, nullptr, this, nullptr);
        reply->deleteLater();
    }
    cleanup();
    emit finished(false, message, m_destPath);
}

void HorizonDownload::onReadyRead()
{
    if (!m_reply || !m_file.isOpen())
        return;
    const QByteArray chunk = m_reply->readAll();
    if (chunk.isEmpty())
        return;
    if (m_file.write(chunk) != chunk.size()) {
        fail(tr("写入下载文件失败：%1").arg(m_file.errorString()));
        return;
    }
    if (m_hash)
        m_hash->addData(chunk);
    m_received += chunk.size();
    const qint64 total = m_reply->header(QNetworkRequest::ContentLengthHeader).toLongLong();
    emit progress(m_received, total > 0 ? total : m_expectedSize);
}

void HorizonDownload::onReplyError(QNetworkReply::NetworkError code)
{
    if (code == QNetworkReply::OperationCanceledError)
        return;
    if (!m_finished && m_reply)
        retryNextUrl(tr("下载失败：%1").arg(m_reply->errorString()));
}

void HorizonDownload::onReplyFinished()
{
    if (!m_reply || m_finished)
        return;

    auto *reply = m_reply;
    m_reply = nullptr;
    const bool networkOk = reply->error() == QNetworkReply::NoError;
    const QString networkError = reply->errorString();
    reply->deleteLater();

    if (!networkOk) {
        // 镜像 404 / 超时 / 断流：自动换下一个候选地址
        retryNextUrl(tr("下载失败：%1").arg(networkError));
        return;
    }

    const QString actual = m_hash ? QString::fromLatin1(m_hash->result().toHex()) : QString();

    if (m_file.isOpen())
        m_file.close();

    if (!m_expectedSha.isEmpty() && actual != m_expectedSha) {
        // 校验不过优先当作「这个源的文件不对」换下一个源；全部试完才报错
        retryNextUrl(tr("镜像文件校验不通过（SHA-256 不一致）"));
        return;
    }

    m_finished = true;
    delete m_hash;
    m_hash = nullptr;

    // 校验通过：.part → 正式文件
    const QString partPath = m_file.fileName();
    if (QFileInfo::exists(m_destPath))
        QFile::remove(m_destPath);
    if (!QFile::rename(partPath, m_destPath)) {
        QFile::remove(partPath);
        emit finished(false, tr("无法重命名下载文件：%1").arg(m_destPath), m_destPath);
        return;
    }

    emit progress(m_received, m_received);
    emit finished(true, QString(), m_destPath);
}
