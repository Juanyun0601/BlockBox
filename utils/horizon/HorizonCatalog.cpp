/**
 * @file   HorizonCatalog.cpp
 * @brief  Horizon 镜像目录的拉取与解析
 * @author BlockBox Team
 * @date   2026-12-05
 */
#include "HorizonCatalog.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkRequest>
#include <QUrl>

#include <algorithm>

#include "HorizonPaths.h"

HorizonCatalog *HorizonCatalog::s_instance = nullptr;

HorizonCatalog *HorizonCatalog::instance()
{
    if (!s_instance)
        s_instance = new HorizonCatalog();
    return s_instance;
}

HorizonCatalog::HorizonCatalog(QObject *parent)
    : QObject(parent)
    , m_manager(new QNetworkAccessManager(this))
{
}

QString HorizonCatalog::mirrorBase()
{
    return HorizonPaths::mirrorBase();
}

QString HorizonCatalog::catalogUrl()
{
    return HorizonPaths::catalogUrl();
}

QString HorizonCatalog::fileUrl(const HorizonCatalogFile &file)
{
    if (file.path.isEmpty())
        return QString();
    if (file.path.startsWith(QLatin1String("http"), Qt::CaseInsensitive))
        return file.path;
    return mirrorBase() + QLatin1Char('/') + file.path;
}

HorizonCatalogFile HorizonCatalogRelease::file(const QString &name) const
{
    for (const HorizonCatalogFile &entry : files) {
        if (entry.name.compare(name, Qt::CaseInsensitive) == 0)
            return entry;
    }
    return {};
}

void HorizonCatalog::fetch(bool force)
{
    if (m_fetching)
        return;
    if (!force && m_fetched) {
        emit fetchedChanged();
        return;
    }

    m_fetching = true;
    m_error.clear();
    m_pendingUrls = HorizonPaths::catalogUrls();
    m_urlIndex = 0;
    startNextRequest();
}

void HorizonCatalog::startNextRequest()
{
    if (m_reply) {
        m_reply->deleteLater();
        m_reply = nullptr;
    }
    if (m_urlIndex >= m_pendingUrls.size()) {
        m_fetching = false;
        if (m_error.isEmpty())
            m_error = tr("Horizon 版本清单读取失败。");
        emit fetchFailed(m_error);
        return;
    }

    QNetworkRequest request{QUrl(m_pendingUrls.at(m_urlIndex))};
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("BlockBox/1.0"));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(30000);

    m_reply = m_manager->get(request);
    connect(m_reply, &QNetworkReply::finished, this, &HorizonCatalog::onReplyFinished);
}

void HorizonCatalog::onReplyFinished()
{
    if (!m_reply)
        return;

    QNetworkReply *reply = m_reply;
    m_reply = nullptr;
    reply->deleteLater();

    if (reply->error() != QNetworkReply::NoError) {
        m_error = tr("读取 Horizon 版本清单失败：%1").arg(reply->errorString());
        ++m_urlIndex;
        startNextRequest();
        return;
    }

    parse(reply->readAll());
    if (m_fetched) {
        m_fetching = false;
        emit fetchedChanged();
        return;
    }

    // 镜像内容不是有效目录时同样换下一个来源
    if (m_error.isEmpty())
        m_error = tr("Horizon 版本清单内容无法识别。");
    ++m_urlIndex;
    startNextRequest();
}

void HorizonCatalog::parse(const QByteArray &data)
{
    const QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isObject()) {
        m_error = tr("Horizon 版本清单不是有效的 JSON。");
        return;
    }

    const QJsonObject root = doc.object();
    const QJsonArray releases = root.value(QStringLiteral("releases")).toArray();
    if (releases.isEmpty()) {
        m_error = tr("Horizon 版本清单里没有可安装的版本。");
        return;
    }

    QVector<HorizonCatalogRelease> parsed;
    parsed.reserve(releases.size());

    for (const QJsonValue &value : releases) {
        const QJsonObject obj = value.toObject();
        HorizonCatalogRelease release;
        release.tag = obj.value(QStringLiteral("tag")).toString();
        if (release.tag.isEmpty())
            continue;

        const QJsonObject build = obj.value(QStringLiteral("build")).toObject();
        release.title = build.value(QStringLiteral("title")).toString();
        release.notes = build.value(QStringLiteral("notes")).toString();
        release.publishedAt = build.value(QStringLiteral("published_at")).toString();
        release.commit = build.value(QStringLiteral("commit")).toString();
        if (release.title.isEmpty())
            release.title = release.tag;

        const QJsonArray files = obj.value(QStringLiteral("files")).toArray();
        for (const QJsonValue &fileValue : files) {
            const QJsonObject fileObj = fileValue.toObject();
            HorizonCatalogFile file;
            file.name = fileObj.value(QStringLiteral("name")).toString();
            file.path = fileObj.value(QStringLiteral("path")).toString();
            file.sha256 = fileObj.value(QStringLiteral("sha256")).toString().toLower();
            file.size = static_cast<qint64>(fileObj.value(QStringLiteral("size")).toDouble());
            if (!file.name.isEmpty() && !file.path.isEmpty())
                release.files.append(file);
        }

        parsed.append(release);
    }

    // 目录没有明说排序，按发布时间倒序排一遍更稳（解析不了时间的排最后）
    std::sort(parsed.begin(), parsed.end(),
              [](const HorizonCatalogRelease &a, const HorizonCatalogRelease &b) {
                  return a.publishedAt > b.publishedAt;
              });

    m_releases = parsed;
    m_fetched = !m_releases.isEmpty();
    m_error.clear();
}

QVector<HorizonCatalogRelease> HorizonCatalog::installableReleases() const
{
    QVector<HorizonCatalogRelease> result;
    const QString asset = HorizonPaths::gameAssetName();
    if (asset.isEmpty())
        return result;
    for (const HorizonCatalogRelease &release : m_releases) {
        if (!release.file(asset).path.isEmpty())
            result.append(release);
    }
    return result;
}

HorizonCatalogRelease HorizonCatalog::newest() const
{
    const QVector<HorizonCatalogRelease> installable = installableReleases();
    return installable.isEmpty() ? HorizonCatalogRelease() : installable.first();
}

HorizonCatalogRelease HorizonCatalog::releaseByTag(const QString &tag) const
{
    for (const HorizonCatalogRelease &release : m_releases) {
        if (release.tag == tag)
            return release;
    }
    return {};
}
