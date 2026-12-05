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
    abort();

    m_url = url;
    m_destPath = destPath;
    m_expectedSha = expectedSha.trimmed().toLower();
    m_expectedSize = expectedSize;
    m_received = 0;
    m_finished = false;

    QDir().mkpath(QFileInfo(destPath).absolutePath());

    // 先落在 .part 上，校验通过再改名，中途断掉不会留下"看起来完整"的包
    m_file.setFileName(destPath + QStringLiteral(".part"));
    if (!m_file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        fail(tr("无法写入下载文件：%1").arg(m_file.errorString()));
        return;
    }

    m_hash = new QCryptographicHash(QCryptographicHash::Sha256);

    if (!m_manager)
        m_manager = new QNetworkAccessManager(this);

    QNetworkRequest request{QUrl(url)};
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("BlockBox/1.0"));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(60000);

    m_reply = m_manager->get(request);
    connect(m_reply, &QNetworkReply::readyRead, this, &HorizonDownload::onReadyRead);
    connect(m_reply, &QNetworkReply::finished, this, &HorizonDownload::onReplyFinished);
    connect(m_reply, &QNetworkReply::errorOccurred, this, &HorizonDownload::onReplyError);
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
        fail(tr("下载失败：%1").arg(m_reply->errorString()));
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
        fail(tr("下载失败：%1").arg(networkError));
        return;
    }

    const QString actual = m_hash ? QString::fromLatin1(m_hash->result().toHex()) : QString();

    m_finished = true;
    if (m_file.isOpen())
        m_file.close();

    if (!m_expectedSha.isEmpty() && actual != m_expectedSha) {
        QFile::remove(m_file.fileName());
        delete m_hash;
        m_hash = nullptr;
        emit finished(false,
                      tr("下载的文件校验不通过（SHA-256 不一致），已丢弃。"),
                      m_destPath);
        return;
    }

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
