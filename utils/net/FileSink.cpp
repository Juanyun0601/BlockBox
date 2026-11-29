// Ported from MultiMC launcher/net/FileSink.cpp (Apache-2.0)

#include "FileSink.h"
#include <QFile>
#include <QFileInfo>
#include <QDebug>
#include "FileSystem.h"

namespace Net {

namespace {

// 记录「不支持 Range 的镜像主机」：一旦某个镜像用回 200 拒绝了分段请求，
// 后面遇到同一主机的下载就不再尝试续传，免得每次都白下一整份再判失败。
QSet<QString> &noRangeHosts()
{
    static QSet<QString> s_hosts;
    return s_hosts;
}

} // namespace

FileSink::FileSink(QString filename)
    :m_filename(filename)
{
    // nil
}

FileSink::~FileSink()
{
    // nil
}

QString FileSink::partFilePath() const
{
    return m_filename + QStringLiteral(".part");
}

void FileSink::closePartFile(bool removeIt)
{
    if (m_part_file)
    {
        m_part_file->flush();
        m_part_file->close();
        m_part_file.reset();
    }
    if (removeIt)
        QFile::remove(partFilePath());
}

JobStatus FileSink::init(QNetworkRequest& request)
{
    auto result = initCache(request);
    if(result != Job_InProgress)
    {
        return result;
    }

    if (!FS::ensureFilePathExists(m_filename))
    {
        qCritical() << "无法创建文件夹：" + m_filename;
        return Job_Failed;
    }

    wroteAnyData = false;
    m_resuming = false;
    m_resumeOffset = 0;
    m_lastHost = request.url().host();

    // 只有显式打开续传开关时才看半成品；否则沿用原来的「每次从零写」
    if (m_resumeEnabled && !m_lastHost.isEmpty() && !noRangeHosts().contains(m_lastHost))
    {
        const QFileInfo partInfo(partFilePath());
        if (partInfo.exists() && partInfo.size() > 0)
        {
            // 放置太久（超过一周）的半成品不再续，避免下载失败后留一堆过期残片
            if (partInfo.lastModified().addDays(7) < QDateTime::currentDateTime())
                QFile::remove(partFilePath());
            else
                m_resumeOffset = partInfo.size();
        }
    }

    m_part_file.reset(new QFile(partFilePath()));
    const QIODevice::OpenMode mode = m_resumeOffset > 0
        ? (QIODevice::WriteOnly | QIODevice::Append)
        : (QIODevice::WriteOnly | QIODevice::Truncate);
    if (!m_part_file->open(mode))
    {
        qCritical() << "无法打开写入：" + partFilePath();
        m_part_file.reset();
        return Job_Failed;
    }

    if (!initAllValidators(request))
        return Job_Failed;

    if (m_resumeOffset <= 0)
        return Job_InProgress;

    m_resuming = true;

    // 有半成品：让服务器从断点继续，并把已落盘的部分喂给校验器，
    // 否则最终校验的是「后半段」的哈希，必然不匹配。
    request.setRawHeader("Range",
                         QByteArrayLiteral("bytes=") + QByteArray::number(m_resumeOffset) + "-");
    if (!feedExistingDataToValidators())
    {
        // 半成品读不了：退化成整份重下，别把坏数据带进最终结果
        qWarning() << "续传失败：半成品读取异常，改为重新下载：" << m_filename;
        m_resuming = false;
        m_resumeOffset = 0;
        closePartFile(true);
        m_part_file.reset(new QFile(partFilePath()));
        if (!m_part_file->open(QIODevice::WriteOnly | QIODevice::Truncate))
        {
            qCritical() << "无法打开写入：" + partFilePath();
            m_part_file.reset();
            return Job_Failed;
        }
    }
    return Job_InProgress;
}

bool FileSink::feedExistingDataToValidators()
{
    QFile part(partFilePath());
    if (!part.open(QIODevice::ReadOnly))
        return false;

    while (!part.atEnd())
    {
        QByteArray chunk = part.read(1024 * 1024);
        if (chunk.isEmpty())
            break;
        if (!writeAllValidators(chunk))
            return false;
    }
    part.close();
    return true;
}

JobStatus FileSink::initCache(QNetworkRequest &)
{
    return Job_InProgress;
}

JobStatus FileSink::write(QByteArray& data)
{
    if (!m_part_file)
        return Job_Failed;

    if (!writeAllValidators(data) || m_part_file->write(data) != data.size())
    {
        qCritical() << "写入失败：" + m_filename;
        closePartFile(true);
        wroteAnyData = false;
        return Job_Failed;
    }
    wroteAnyData = true;
    return Job_InProgress;
}

void FileSink::discardPartialData()
{
    if (m_part_file && m_part_file->isOpen())
    {
        m_part_file->flush();
        m_part_file->close();
    }
    m_part_file.reset();
    QFile::remove(partFilePath());
    wroteAnyData = false;
    m_resuming = false;
    m_resumeOffset = 0;
}

JobStatus FileSink::abort()
{
    // 开了续传就把半成品留着（哪怕这一次是「从头开始」的那一次），
    // 下一次带 Range 接着下；没开就清掉，不留垃圾文件
    closePartFile(!m_resumeEnabled);
    failAllValidators();
    m_resuming = false;
    m_resumeOffset = 0;
    return Job_Failed;
}

JobStatus FileSink::finalize(QNetworkReply& reply)
{
    bool gotFile = false;
    QVariant statusCodeV = reply.attribute(QNetworkRequest::HttpStatusCodeAttribute);
    bool validStatus = false;
    int statusCode = statusCodeV.toInt(&validStatus);
    if(validStatus)
    {
        // this leaves out 304 Not Modified
        gotFile = statusCode == 200 || statusCode == 203 || statusCode == 206;
    }

    // 续传必须收到 206（Partial Content）。服务器如果忽略 Range 直接回整份 200，
    // 内容会接在半成品后面，写出一个前半段重复的坏文件——这种直接判失败。
    if (m_resuming && statusCode != 206)
    {
        qWarning() << "服务器不支持断点续传（状态码" << statusCode << "），删除半成品："
                   << m_filename;
        if (!m_lastHost.isEmpty())
            noRangeHosts().insert(m_lastHost);
        closePartFile(true);
        failAllValidators();
        m_resuming = false;
        m_resumeOffset = 0;
        return Job_Failed;
    }

    if (m_resuming)
    {
        // 服务器在 206 里回了「整份文件有多大」：拼完之后对不上，说明远端文件在我们
        // 断点期间被换过（或半成品来路不明），这时不能提交，否则会得到一个混合文件。
        const QByteArray contentRange = reply.rawHeader("Content-Range");
        const int slash = contentRange.lastIndexOf('/');
        if (slash > 0)
        {
            bool ok = false;
            const qint64 total = contentRange.mid(slash + 1).toLongLong(&ok);
            if (ok && total > 0 && QFileInfo(partFilePath()).size() != total)
            {
                qWarning() << "续传后大小与服务器不一致（期望" << total << "），丢弃："
                           << m_filename;
                closePartFile(true);
                failAllValidators();
                m_resuming = false;
                m_resumeOffset = 0;
                return Job_Failed;
            }
        }
    }

    // if we wrote any data, we try to commit it to the real file.
    // if it actually got a proper file, we write it even if it was empty
    if (gotFile || wroteAnyData)
    {
        // ask validators for data consistency
        // we only do this for actual downloads, not 'your data is still the same' cache hits
        if(!finalizeAllValidators(reply))
        {
            // 校验不过说明内容不可信，半成品也不能留
            closePartFile(true);
            m_resuming = false;
            m_resumeOffset = 0;
            return Job_Failed;
        }

        closePartFile(false);
        QFile::remove(m_filename);
        if (!QFile::rename(partFilePath(), m_filename))
        {
            qCritical() << "无法把下载文件改名到最终路径：" << m_filename;
            QFile::remove(partFilePath());
            m_resuming = false;
            m_resumeOffset = 0;
            return Job_Failed;
        }
    }
    else
    {
        closePartFile(!m_resuming);
    }

    m_resuming = false;
    m_resumeOffset = 0;
    return finalizeCache(reply);
}

JobStatus FileSink::finalizeCache(QNetworkReply &)
{
    return Job_Finished;
}

bool FileSink::hasLocalData()
{
    QFileInfo info(m_filename);
    return info.exists() && info.size() != 0;
}
}
