/**
 * @file   VersionDownloader.cpp
 * @brief  版本下载器类实现（全异步架构）
 * @author BlockBox Team
 * @date   2026-05-30
 */
#include "VersionDownloader.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrl>

#include <QCryptographicHash>
#include <QThreadPool>
#include <QTimer>

#include "FileReuse.h"
#include "DownloadTaskManager.h"
#include "net/Download.h"
#include "net/ChecksumValidator.h"
#include "net/NetworkAccess.h"
#include "net/HttpMetaCache.h"

#include <QStandardPaths>
#include <algorithm>
#include <functional>
#include <memory>

#include "SettingsManager.h"

#include "utils/ManifestCache.h"

namespace {

const QString kOfficialManifestUrl =
    QStringLiteral("https://launchermeta.mojang.com/mc/game/version_manifest_v2.json");
const QString kStarcloudMirrorRoot = QStringLiteral("starcloud.cn-nb1.rains3.com/mc");

// 只改写 Mojang 的原版下载域名；Modrinth / CurseForge / Fabric 等第三方地址原样放行
bool takeUrlPrefix(const QString &url, const QString &prefix, QString *rest = nullptr)
{
    if (!url.startsWith(prefix, Qt::CaseInsensitive))
        return false;
    if (rest)
        *rest = url.mid(prefix.length());
    return true;
}

QString normalizeMirrorRoot(const QString &raw)
{
    QString value = raw.trimmed();
    if (value.isEmpty())
        return QString();
    if (value.startsWith(QStringLiteral("https://"), Qt::CaseInsensitive))
        value = value.mid(8);
    else if (value.startsWith(QStringLiteral("http://"), Qt::CaseInsensitive))
        value = value.mid(7);
    value = value.trimmed();
    while (value.startsWith(QLatin1Char('/')))
        value.remove(0, 1);
    while (value.endsWith(QLatin1Char('/')))
        value.chop(1);
    return value;
}

QString customMirrorRoot()
{
    return normalizeMirrorRoot(
        SettingsManager::instance()->getProperty(QStringLiteral("download/customMirrorUrl")).toString());
}

// BMCLAPI / RainYun / Starcloud / 自定义镜像布局：meta 与 data 路径不变，只换主机；
// assets 走 /assets，库走 /maven。
QString rewriteRoot(const QString &url, const QString &mirror)
{
    if (mirror.isEmpty())
        return url;
    const QStringList metaHosts = {
        QStringLiteral("piston-meta.mojang.com"),
        QStringLiteral("piston-data.mojang.com"),
        QStringLiteral("launchermeta.mojang.com"),
        QStringLiteral("launcher.mojang.com"),
    };
    for (const QString &host : metaHosts) {
        QString rest;
        if (takeUrlPrefix(url, QStringLiteral("https://") + host, &rest))
            return QStringLiteral("https://") + mirror + rest;
    }
    QString rest;
    if (takeUrlPrefix(url, QStringLiteral("https://resources.download.minecraft.net"), &rest))
        return QStringLiteral("https://") + mirror + QStringLiteral("/assets") + rest;
    if (takeUrlPrefix(url, QStringLiteral("https://libraries.minecraft.net"), &rest)
        || takeUrlPrefix(url, QStringLiteral("https://libraries.mojang.com"), &rest))
        return QStringLiteral("https://") + mirror + QStringLiteral("/maven") + rest;
    return url;
}

// 上海交大镜像：meta/data 路径不变，资源走 /assets，库走 /libraries（不是 /maven）
QString rewriteSjtu(const QString &url)
{
    const QString root = QStringLiteral("mirror.sjtu.edu.cn/minecraft");
    const QStringList metaHosts = {
        QStringLiteral("piston-meta.mojang.com"),
        QStringLiteral("piston-data.mojang.com"),
        QStringLiteral("launchermeta.mojang.com"),
        QStringLiteral("launcher.mojang.com"),
    };
    for (const QString &host : metaHosts) {
        QString rest;
        if (takeUrlPrefix(url, QStringLiteral("https://") + host, &rest))
            return QStringLiteral("https://") + root + rest;
    }
    QString rest;
    if (takeUrlPrefix(url, QStringLiteral("https://resources.download.minecraft.net"), &rest))
        return QStringLiteral("https://") + root + QStringLiteral("/assets") + rest;
    if (takeUrlPrefix(url, QStringLiteral("https://libraries.minecraft.net"), &rest)
        || takeUrlPrefix(url, QStringLiteral("https://libraries.mojang.com"), &rest))
        return QStringLiteral("https://") + root + QStringLiteral("/libraries") + rest;
    return url;
}

// FastMinecraftMirror：按服务拆到独立子域
QString rewriteFastmirror(const QString &url)
{
    const QList<QPair<QString, QString>> hosts = {
        {QStringLiteral("piston-meta.mojang.com"), QStringLiteral("launchermeta.fastmcmirror.org")},
        {QStringLiteral("launchermeta.mojang.com"), QStringLiteral("launchermeta.fastmcmirror.org")},
        {QStringLiteral("piston-data.mojang.com"), QStringLiteral("launcher.fastmcmirror.org")},
        {QStringLiteral("launcher.mojang.com"), QStringLiteral("launcher.fastmcmirror.org")},
    };
    for (const auto &entry : hosts) {
        QString rest;
        if (takeUrlPrefix(url, QStringLiteral("https://") + entry.first, &rest))
            return QStringLiteral("https://") + entry.second + rest;
    }
    QString rest;
    if (takeUrlPrefix(url, QStringLiteral("https://resources.download.minecraft.net"), &rest))
        return QStringLiteral("https://resources.fastmcmirror.org") + rest;
    if (takeUrlPrefix(url, QStringLiteral("https://libraries.minecraft.net"), &rest)
        || takeUrlPrefix(url, QStringLiteral("https://libraries.mojang.com"), &rest))
        return QStringLiteral("https://libraries.fastmcmirror.org") + rest;
    return url;
}

// 把已知镜像地址还原为官方地址，便于在切换源 / 自动多源时重新改写
QString officialMirrorUrl(const QString &url)
{
    QString official = url;
    // 按路径更具体的先处理（资源 / 库 / 客户端），最后再处理镜像根
    const QStringList roots = {
        QStringLiteral("bmclapi2.bangbang93.com"),
        QStringLiteral("mirrors.rainyun.com"),
        QStringLiteral("mirror.sjtu.edu.cn/minecraft"),
        QStringLiteral("starcloud.cn-nb1.rains3.com/mc"),
    };
    for (const QString &root : roots) {
        const QString base = QStringLiteral("https://") + root;
        if (takeUrlPrefix(official, base + QStringLiteral("/libraries"))) {
            official.replace(base + QStringLiteral("/libraries"),
                             QStringLiteral("https://libraries.minecraft.net"));
        } else if (takeUrlPrefix(official, base + QStringLiteral("/maven"))) {
            official.replace(base + QStringLiteral("/maven"),
                             QStringLiteral("https://libraries.minecraft.net"));
        } else if (takeUrlPrefix(official, base + QStringLiteral("/assets"))) {
            official.replace(base + QStringLiteral("/assets"),
                             QStringLiteral("https://resources.download.minecraft.net"));
        } else if (takeUrlPrefix(official, base + QStringLiteral("/v1/objects"))) {
            official.replace(base + QStringLiteral("/v1/objects"),
                             QStringLiteral("https://piston-data.mojang.com/v1/objects"));
        } else if (takeUrlPrefix(official, base)) {
            official.replace(base, QStringLiteral("https://launchermeta.mojang.com"));
        }
    }

    const QStringList fastmirrorHosts = {
        QStringLiteral("launchermeta.fastmcmirror.org"),
        QStringLiteral("launcher.fastmcmirror.org"),
        QStringLiteral("resources.fastmcmirror.org"),
        QStringLiteral("libraries.fastmcmirror.org"),
    };
    for (const QString &host : fastmirrorHosts) {
        const QString base = QStringLiteral("https://") + host;
        if (host == QLatin1String("launchermeta.fastmcmirror.org")) {
            if (takeUrlPrefix(official, base))
                official.replace(base, QStringLiteral("https://launchermeta.mojang.com"));
        } else if (host == QLatin1String("launcher.fastmcmirror.org")) {
            if (takeUrlPrefix(official, base))
                official.replace(base, QStringLiteral("https://piston-data.mojang.com"));
        } else if (host == QLatin1String("resources.fastmcmirror.org")) {
            if (takeUrlPrefix(official, base))
                official.replace(base, QStringLiteral("https://resources.download.minecraft.net"));
        } else if (host == QLatin1String("libraries.fastmcmirror.org")) {
            if (takeUrlPrefix(official, base))
                official.replace(base, QStringLiteral("https://libraries.minecraft.net"));
        }
    }

    const QString customRoot = customMirrorRoot();
    if (!customRoot.isEmpty()) {
        const QString base = QStringLiteral("https://") + customRoot;
        if (takeUrlPrefix(official, base + QStringLiteral("/libraries"))) {
            official.replace(base + QStringLiteral("/libraries"),
                             QStringLiteral("https://libraries.minecraft.net"));
        } else if (takeUrlPrefix(official, base + QStringLiteral("/maven"))) {
            official.replace(base + QStringLiteral("/maven"),
                             QStringLiteral("https://libraries.minecraft.net"));
        } else if (takeUrlPrefix(official, base + QStringLiteral("/assets"))) {
            official.replace(base + QStringLiteral("/assets"),
                             QStringLiteral("https://resources.download.minecraft.net"));
        } else if (takeUrlPrefix(official, base + QStringLiteral("/v1/objects"))) {
            official.replace(base + QStringLiteral("/v1/objects"),
                             QStringLiteral("https://piston-data.mojang.com/v1/objects"));
        } else if (takeUrlPrefix(official, base)) {
            official.replace(base, QStringLiteral("https://launchermeta.mojang.com"));
        }
    }
    return official;
}

/// 把官方地址改写成指定下载源的地址；该源没有对应路径时原样返回
QString downloadUrlForSource(const QString &url, VersionDownloader::DownloadSource source)
{
    if (url.isEmpty())
        return url;
    const QString official = officialMirrorUrl(url);
    switch (source) {
    case VersionDownloader::Official:
        return official;
    case VersionDownloader::BMCL:
        return rewriteRoot(official, QStringLiteral("bmclapi2.bangbang93.com"));
    case VersionDownloader::Fastmirror:
        return rewriteFastmirror(official);
    case VersionDownloader::Sjtu:
        return rewriteSjtu(official);
    case VersionDownloader::Starcloud:
        return rewriteRoot(official, kStarcloudMirrorRoot);
    case VersionDownloader::Custom: {
        const QString root = customMirrorRoot();
        return root.isEmpty() ? official : rewriteRoot(official, root);
    }
    case VersionDownloader::Rainyun:
        return rewriteRoot(official, QStringLiteral("mirrors.rainyun.com"));
    case VersionDownloader::Auto:
        return official;
    }
    return official;
}

QStringList candidateUrlsFor(const QString &url,
                             const QList<VersionDownloader::DownloadSource> &order)
{
    QStringList candidates;
    if (url.isEmpty())
        return candidates;
    for (VersionDownloader::DownloadSource source : order) {
        const QString candidate = downloadUrlForSource(url, source);
        if (!candidate.isEmpty() && !candidates.contains(candidate))
            candidates << candidate;
    }
    if (candidates.isEmpty())
        candidates << officialMirrorUrl(url);
    return candidates;
}

/// 自动（多源聚合）的默认候选顺序：Fastmirror → Starcloud → 自定义 → BMCLAPI → 官方
QList<VersionDownloader::DownloadSource> defaultAutoSourceOrder()
{
    QList<VersionDownloader::DownloadSource> order;
    order << VersionDownloader::Fastmirror;
    order << VersionDownloader::Starcloud;
    if (!customMirrorRoot().isEmpty())
        order << VersionDownloader::Custom;
    order << VersionDownloader::BMCL;
    order << VersionDownloader::Official;
    return order;
}

QString sourceDisplayName(VersionDownloader::DownloadSource source)
{
    switch (source) {
    case VersionDownloader::BMCL:
        return QCoreApplication::translate("VersionDownloader", "BMCLAPI");
    case VersionDownloader::Fastmirror:
        return QCoreApplication::translate("VersionDownloader", "FastMinecraftMirror");
    case VersionDownloader::Sjtu:
        return QCoreApplication::translate("VersionDownloader", "上海交大镜像");
    case VersionDownloader::Starcloud:
        return QCoreApplication::translate("VersionDownloader", "Starcloud 加速");
    case VersionDownloader::Custom:
        return QCoreApplication::translate("VersionDownloader", "自定义镜像");
    case VersionDownloader::Rainyun:
        return QCoreApplication::translate("VersionDownloader", "RainYun");
    case VersionDownloader::Auto:
        return QCoreApplication::translate("VersionDownloader", "自动（多源聚合）");
    case VersionDownloader::Official:
        break;
    }
    return QCoreApplication::translate("VersionDownloader", "仅官方");
}

} // namespace

VersionDownloader::DownloadSource VersionDownloader::fromSetting(int settingSource)
{
    switch (static_cast<::DownloadSource>(settingSource)) {
    case ::DownloadSource::BMCL:       return BMCL;
    case ::DownloadSource::Auto:       return Auto;
    case ::DownloadSource::Fastmirror: return Fastmirror;
    case ::DownloadSource::Sjtu:       return Sjtu;
    case ::DownloadSource::Starcloud:  return Starcloud;
    case ::DownloadSource::Custom:     return Custom;
    case ::DownloadSource::Rainyun:    return Rainyun;
    case ::DownloadSource::Official:   break;
    }
    return Official;
}

VersionDownloader* VersionDownloader::m_instance = nullptr;
static QMutex s_vdInstanceMutex;

VersionDownloader::VersionDownloader()
    : m_downloadSource(Official)
    , m_currentPhase(DownloadPhase::Idle)
    , m_isDownloading(false)
    , m_isPaused(false)
    , m_totalBytes(0)
    , m_downloadedBytes(0)
    , m_clientJarSize(0)
    , m_lastSpeedBytes(0)
    , m_lastSpeedTime(0)
{
}

VersionDownloader::~VersionDownloader()
{
    abortAllActiveReplies();
    {
        QMutexLocker locker(&m_stateMutex);
        m_isDownloading = false;
        m_isPaused = false;
    }
}

VersionDownloader* VersionDownloader::instance()
{
    if (!m_instance) {
        QMutexLocker locker(&s_vdInstanceMutex);
        if (!m_instance) {
            m_instance = new VersionDownloader();
        }
    }
    return m_instance;
}

void VersionDownloader::downloadVanilla(const QString &versionId, const QString &instancePath,
                                         const QString &instanceName, const QStringList &loaders)
{
    // 参考 HMCL 做法：新实例目录始终为 <root>/versions/<versionId>/
    downloadVanillaTo(versionId, instancePath + "/versions/" + versionId, instanceName, loaders);
}

void VersionDownloader::downloadVanillaTo(const QString &versionId, const QString &targetInstancePath,
                                           const QString &instanceName, const QStringList &loaders,
                                           bool attachTask)
{
    if (m_isDownloading)
    {
        // 之前这里静默返回，用户点了安装没有任何反应，看起来像“装不上”
        emit downloadFailed(tr("已有下载任务正在进行，请等待完成或取消后再试"));
        return;
    }

    m_currentVersionId = versionId;
    ++m_taskGeneration;
    // 修改现有实例时，直接以既有实例目录为目标，实例目录与名称保持不变
    m_currentInstancePath = targetInstancePath;
    // 新任务开始：使上一个任务遗留的在途复用扫描结果作废
    ++m_reuseScanId;
    {
        QMutexLocker locker(&m_stateMutex);
        m_isDownloading = true;
    }
    m_isPaused = false;
    m_currentPhase = DownloadPhase::ManifestFetch;

    QString taskName = instanceName;
    if (taskName.isEmpty())
    {
        taskName = targetInstancePath.split("/").last();
        if (taskName.isEmpty())
        {
            taskName = versionId;
        }
    }

    // attachTask=false：调用方（整合包安装）已经把这次安装挂在一条任务上，
    // 这里不另建任务，任务栏里就不会出现第二条同一次安装的记录
    QString taskId;
    if (attachTask)
    {
        taskId = DownloadTaskManager::instance()->addTaskWithType(
            taskName, m_currentInstancePath, versionId, loaders, TaskType::InstanceInstall);
    }
    m_currentTaskId = taskId;

    emit downloadStarted(taskId);
    if (!taskId.isEmpty())
    {
        DownloadTaskManager::instance()->updateTaskStatus(taskId, DownloadTaskStatus::Downloading, tr("开始下载"));
        DownloadTaskManager::instance()->updateTaskStage(taskId, DownloadStage::ManifestFetch);
    }
    emit statusChanged(QString("开始下载 Minecraft %1...").arg(versionId));
    updateTaskStatus(tr("开始下载"));

    // 构造本次任务的候选源顺序：手动选源时只用该源；自动（多源聚合）时
    // 先测速排序，再把多个源作为同一文件的回退候选逐个尝试。
    m_sourceOrder.clear();
    if (m_downloadSource == Auto)
    {
        m_sourceOrder = defaultAutoSourceOrder();
        emit statusChanged(tr("正在自动调度下载源（多源聚合测速中）..."));
        probeAutoDownloadSource([this]() { fetchManifest(); });
    }
    else
    {
        m_sourceOrder << m_downloadSource;
        fetchManifest();
    }
}

void VersionDownloader::probeAutoDownloadSource(std::function<void()> onReady)
{
    struct ProbeState {
        int pending = 0;
        QHash<int, qint64> latencyMs;
        QList<DownloadSource> order;
    };
    auto state = QSharedPointer<ProbeState>::create();
    const int taskGeneration = m_taskGeneration;
    state->order = m_sourceOrder;
    state->pending = state->order.size();

    for (DownloadSource source : state->order) {
        QString probeUrl = downloadUrlForSource(kOfficialManifestUrl, source);
        if (probeUrl.isEmpty())
            probeUrl = kOfficialManifestUrl;
        QNetworkRequest request{QUrl(probeUrl)};
        request.setTransferTimeout(4000);
        request.setAttribute(QNetworkRequest::Http2AllowedAttribute, false);
        QNetworkReply *reply = Net::networkAccessManager()->head(request);
        auto timer = QSharedPointer<QElapsedTimer>::create();
        timer->start();

        connect(reply, &QNetworkReply::finished, this,
                [this, reply, state, source, timer, onReady, taskGeneration]() {
            reply->deleteLater();
            const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            if (status >= 200 && status < 400 && reply->error() == QNetworkReply::NoError)
                state->latencyMs.insert(static_cast<int>(source), qMax<qint64>(1, timer->elapsed()));

            if (--state->pending > 0)
                return;
            if (taskGeneration != m_taskGeneration || !m_isDownloading || m_isPaused)
                return;

            QList<DownloadSource> ordered = state->order;
            std::stable_sort(ordered.begin(), ordered.end(),
                             [&state](DownloadSource a, DownloadSource b) {
                const int ka = static_cast<int>(a);
                const int kb = static_cast<int>(b);
                const bool okA = state->latencyMs.contains(ka);
                const bool okB = state->latencyMs.contains(kb);
                if (okA != okB)
                    return okA;
                if (okA && state->latencyMs.value(ka) != state->latencyMs.value(kb))
                    return state->latencyMs.value(ka) < state->latencyMs.value(kb);
                return false;
            });
            m_sourceOrder = ordered;

            QStringList names;
            for (DownloadSource source : m_sourceOrder)
                names << sourceDisplayName(source);
            emit statusChanged(tr("自动（多源聚合）：将依次尝试 %1").arg(names.join(QStringLiteral("、"))));
            updateTaskStatus(tr("自动（多源聚合）：正在按测速顺序下载"));
            onReady();
        });
    }

    if (state->pending == 0)
        onReady();
}

void VersionDownloader::cancelDownload()
{
    {
        QMutexLocker locker(&m_stateMutex);
        m_isDownloading = false;
        m_isPaused = false;
    }
    // 取消任务：在途复用扫描结果作废
    ++m_reuseScanId;

    m_totalBytes = 0;
    m_downloadedBytes = 0;
    m_clientJarSize = 0;

    abortAllActiveReplies();

    if (!m_currentTaskId.isEmpty())
    {
        DownloadTaskManager::instance()->cancelTask(m_currentTaskId);
        m_currentTaskId.clear();
    }

    m_currentVersionId.clear();
    m_currentInstancePath.clear();
    m_currentPhase = DownloadPhase::Idle;

    emit downloadCancelled();
}

void VersionDownloader::pauseDownload()
{
    if (!m_isDownloading || m_isPaused)
    {
        return;
    }

    {
        QMutexLocker locker(&m_stateMutex);
        m_isPaused = true;
    }

    // MultiMC 进度逻辑：中止阶段作业，已完成文件保留在完成集合中，
    // 恢复时重新扫描磁盘续传
    if (m_phaseJob)
    {
        m_phaseJob->abort();
    }

    if (!m_currentTaskId.isEmpty())
    {
        DownloadTaskManager::instance()->pauseTask(m_currentTaskId);
    }

    emit downloadPaused();
}

void VersionDownloader::resumeDownload()
{
    if (!m_isPaused)
    {
        return;
    }

    {
        QMutexLocker locker(&m_stateMutex);
        m_isPaused = false;
    }

    if (!m_currentTaskId.isEmpty())
    {
        DownloadTaskManager::instance()->resumeTask(m_currentTaskId);
    }

    switch (m_currentPhase)
    {
    case DownloadPhase::ClientJar:
        // 客户端 JAR 被暂停：重新发起网络下载（复用扫描会在磁盘上找到已完成文件）
        downloadClientJarFromNetwork();
        break;
    case DownloadPhase::Libraries:
        // 重新扫描磁盘：已完成的文件（完成集合）跳过，剩余重建阶段作业
        startLibrariesDownload();
        break;
    case DownloadPhase::Assets:
        startAssetsDownload();
        break;
    default:
        break;
    }

    emit downloadResumed();
}

bool VersionDownloader::isDownloading() const
{
    QMutexLocker locker(&m_stateMutex);
    return m_isDownloading;
}

bool VersionDownloader::isPaused() const
{
    QMutexLocker locker(&m_stateMutex);
    return m_isPaused;
}

QString VersionDownloader::currentTaskId() const
{
    return m_currentTaskId;
}

void VersionDownloader::setCurrentTaskId(const QString &taskId)
{
    m_currentTaskId = taskId;
}

void VersionDownloader::cleanupActiveReply(QNetworkReply *reply)
{
    m_activeReplies.removeOne(reply);
    reply->deleteLater();
}

void VersionDownloader::abortAllActiveReplies()
{
    for (QNetworkReply *reply : m_activeReplies)
    {
        reply->abort();
        reply->deleteLater();
    }
    m_activeReplies.clear();
    // MultiMC net 层的在途单文件任务：abort 后由 aborted 回调收尾
    const QList<NetJob::Ptr> jobs = m_fileJobs;
    m_fileJobs.clear();
    for (const auto &job : jobs)
    {
        if (job)
            job->abort();
    }
    if (m_phaseJob)
    {
        const NetJob::Ptr phaseJob = m_phaseJob;
        m_phaseJob.reset();
        phaseJob->abort();
    }
    m_phaseActionReceived.clear();
}

void VersionDownloader::failDownload(const QString &error)
{
    m_isDownloading = false;
    // 任务失败：在途复用扫描结果作废
    ++m_reuseScanId;
    abortAllActiveReplies();

    if (!m_currentTaskId.isEmpty())
    {
        DownloadTaskManager::instance()->updateTaskStatus(m_currentTaskId, DownloadTaskStatus::Failed, error);
    }

    emit downloadFailed(error);
}

// ── 清单类 JSON：MultiMC net 层的 HttpMetaCache 缓存下载 ──
// ETag/Last-Modified 条件请求：内容未变时服务器回 304，直接复用本地缓存
void VersionDownloader::fetchJsonCached(const QStringList &urls, const QString &resourcePath,
                                        std::function<void(bool ok, const QByteArray &data)> onDone)
{
    HttpMetaCache *metaCache = HttpMetaCache::instance();
    metaCache->addBase(QStringLiteral("meta"),
                       QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                           + QStringLiteral("/cache/download-meta"));

    auto entry = metaCache->resolveEntry(QStringLiteral("meta"), resourcePath);
    auto dl = Net::Download::makeCached(QUrl(urls.first()), entry);
    for (int i = 1; i < urls.size(); ++i)
        dl->addUrlFallback(QUrl(urls.at(i)));

    auto job = NetJob::Ptr(new NetJob(resourcePath, Net::networkAccessManager()));
    job->addNetAction(dl);

    connect(job.get(), &Task::finished, this, [this, job, entry, onDone]() {
        if (!job->wasSuccessful() || !m_isDownloading || m_isPaused)
        {
            onDone(false, QByteArray());
            return;
        }
        QFile file(entry->getFullPath());
        if (!file.open(QIODevice::ReadOnly))
        {
            onDone(false, QByteArray());
            return;
        }
        onDone(true, file.readAll());
    });
    job->start();
}

void VersionDownloader::fetchManifest()
{
    ManifestCache *cache = ManifestCache::instance();
    DownloadTaskManager::instance()->updateTaskStage(m_currentTaskId, DownloadStage::ManifestFetch);

    if (cache->isManifestValid())
    {
        QString versionUrl = cache->getVersionUrl(m_currentVersionId);
        if (!versionUrl.isEmpty())
        {
            m_currentPhase = DownloadPhase::VersionJsonFetch;
            fetchVersionJson();
            return;
        }
    }

    emit statusChanged(tr("正在获取版本清单..."));
    updateTaskStatus(tr("正在获取版本清单"));

    // 按本次候选源顺序聚合所有可用下载地址（手动选源时只有单源，
    // 自动（多源聚合）时会包含多个镜像并带官方兜底）。
    const QStringList urls = candidateUrlsFor(kOfficialManifestUrl, m_sourceOrder);

    fetchJsonCached(urls, QStringLiteral("version_manifest_v2.json"),
        [this](bool ok, const QByteArray &data) {
            if (!ok || data.isEmpty())
            {
                if (m_isDownloading && !m_isPaused)
                    failDownload(tr("获取版本清单失败"));
                return;
            }

            QJsonParseError parseErr;
            QJsonDocument doc = QJsonDocument::fromJson(data, &parseErr);
            if (parseErr.error != QJsonParseError::NoError || doc.isNull())
            {
                failDownload(tr("版本清单解析失败: %1").arg(parseErr.errorString()));
                return;
            }
            QJsonObject rootObj = doc.object();

            if (!rootObj.contains("versions"))
            {
                failDownload(tr("版本清单格式错误"));
                return;
            }

            ManifestCache::instance()->setManifest(rootObj);

            QString versionUrl = ManifestCache::instance()->getVersionUrl(m_currentVersionId);
            if (versionUrl.isEmpty())
            {
                failDownload(QStringLiteral("找不到版本 %1").arg(m_currentVersionId));
                return;
            }

            m_currentPhase = DownloadPhase::VersionJsonFetch;
            fetchVersionJson();
        });
}

void VersionDownloader::fetchVersionJson()
{
    ManifestCache *cache = ManifestCache::instance();
    DownloadTaskManager::instance()->updateTaskStage(m_currentTaskId, DownloadStage::VersionJson);

    QJsonObject versionManifest = cache->getVersionJson(m_currentVersionId);
    if (!versionManifest.isEmpty())
    {
        m_currentVersionManifest = versionManifest;
        m_currentPhase = DownloadPhase::ClientJar;
        downloadClientJar();
        return;
    }

    emit statusChanged(tr("正在获取版本详情..."));
    updateTaskStatus(tr("正在获取版本详情"));

    QString versionUrl = cache->getVersionUrl(m_currentVersionId);
    const QStringList urls = candidateUrlsFor(versionUrl, m_sourceOrder);

    fetchJsonCached(urls, QStringLiteral("versions/") + m_currentVersionId
                        + QStringLiteral(".json"),
        [this](bool ok, const QByteArray &data) {
            if (!ok || data.isEmpty())
            {
                if (m_isDownloading && !m_isPaused)
                    failDownload(tr("获取版本详情失败"));
                return;
            }

            QJsonParseError parseErr;
            QJsonDocument doc = QJsonDocument::fromJson(data, &parseErr);
            if (parseErr.error != QJsonParseError::NoError || doc.isNull())
            {
                failDownload(tr("版本 JSON 解析失败: %1").arg(parseErr.errorString()));
                return;
            }
            QJsonObject versionManifest = doc.object();

            m_currentVersionManifest = versionManifest;
            ManifestCache::instance()->setVersionJson(m_currentVersionId, versionManifest);

            m_currentPhase = DownloadPhase::ClientJar;
            downloadClientJar();
        });
}

void VersionDownloader::downloadClientJar()
{
    DownloadTaskManager::instance()->updateTaskStage(m_currentTaskId, DownloadStage::ClientJar);

    QString versionPath = m_currentInstancePath;

    QDir versionDir(versionPath);
    if (!versionDir.exists() && !versionDir.mkpath("."))
    {
        // 安卓换存储位置、磁盘写满、目录被占用等情况：直接说清是「写不进去」，
        // 而不是让用户等一轮下载后才看到网络/文件错误
        failDownload(tr("无法创建实例文件夹：%1\n请检查存储空间，或在安装位置旁点 + 换一个可写文件夹后重试。")
                         .arg(QDir::toNativeSeparators(versionPath)));
        return;
    }

    QString jsonFileName = QFileInfo(versionPath).fileName() + ".json";
    QString versionJsonPath = versionPath + "/" + jsonFileName;
    QFile versionJsonFile(versionJsonPath);
    if (!versionJsonFile.open(QIODevice::WriteOnly))
    {
        failDownload(tr("实例文件夹无法写入：%1\n请检查存储空间，或在安装位置旁点 + 换一个可写文件夹后重试。")
                         .arg(QDir::toNativeSeparators(versionPath)));
        return;
    }
    {
        QJsonDocument doc(m_currentVersionManifest);
        if (versionJsonFile.write(doc.toJson()) < 0)
        {
            versionJsonFile.close();
            failDownload(tr("实例文件夹无法写入：%1\n请检查存储空间后重试。")
                             .arg(QDir::toNativeSeparators(versionPath)));
            return;
        }
    }
    versionJsonFile.close();

    m_totalBytes = 0;
    m_downloadedBytes = 0;
    calculateTotalSize(m_currentVersionManifest);
    addAssetTotalSize(m_currentVersionManifest);

    qint64 clientSize = 0;
    QString clientSha1;
    if (m_currentVersionManifest.contains("downloads"))
    {
        QJsonObject downloads = m_currentVersionManifest["downloads"].toObject();
        if (downloads.contains("client"))
        {
            QJsonObject client = downloads["client"].toObject();
            clientSize = client["size"].toVariant().toLongLong();
            clientSha1 = client["sha1"].toString();
        }
    }
    m_clientJarSize = clientSize;

    // 参考 PCL2：先尝试复用本机其他实例的同版本客户端 JAR（硬链接/复制），失败再走网络下载
    if (clientSize > 0)
    {
        QString clientJarPath = versionPath + "/" + m_currentVersionId + ".jar";
        startClientJarReuseScan(clientJarPath, clientSize, clientSha1);
        return;
    }

    // manifest 未提供大小时无法校验复用，维持旧行为直接下载
    downloadClientJarFromNetwork();
}

void VersionDownloader::downloadClientJarFromNetwork()
{
    QString clientUrl = getClientDownloadUrl(m_currentVersionManifest);
    if (clientUrl.isEmpty())
    {
        failDownload(tr("无法获取客户端下载地址"));
        return;
    }

    // 自动（多源聚合）时把各个镜像地址一并交给下载层作为候选，
    // 手动选源时只保留选中源；不再额外混入其它镜像。
    const QStringList clientUrls = candidateUrlsFor(clientUrl, m_sourceOrder);
    m_clientJarSha1.clear();
    if (m_currentVersionManifest.contains("downloads"))
    {
        QJsonObject downloads = m_currentVersionManifest["downloads"].toObject();
        if (downloads.contains("client"))
            m_clientJarSha1 = downloads["client"].toObject()["sha1"].toString();
    }

    QString clientJarPath = m_currentInstancePath + "/" + m_currentVersionId + ".jar";

    emit statusChanged(tr("正在下载客户端 JAR 文件..."));

    // MultiMC net 层传输：Download + FileSink + SHA1 校验，
    // 自动（多源聚合）时携带多个候选地址依次回退
    downloadSingleFile(clientUrls, clientJarPath, m_clientJarSize, m_clientJarSha1, true);
}

void VersionDownloader::startClientJarReuseScan(const QString &clientJarPath, qint64 clientSize,
                                                const QString &expectedSha1)
{
    const int scanId = m_reuseScanId;

    // 候选：其他实例/共享目录下的同版本 JAR（<...>/<versionId>.jar）
    QStringList candidates;
    const QStringList bases = buildReuseBases();
    candidates.reserve(bases.size());
    for (const QString &base : bases)
    {
        candidates << base + "/" + m_currentVersionId + ".jar";
    }

    emit statusChanged(tr("正在检查本地已有文件（复用）..."));
    updateTaskStatus(tr("正在检查本地已有文件"));

    QThreadPool::globalInstance()->start([this, scanId, clientJarPath, clientSize,
                                          expectedSha1, candidates]() {
        // 客户端 JAR 是启动的关键文件且体积有限，复用前按 SHA1 强校验
        bool reused = FileReuse::tryFillFromFilesystem(clientJarPath, clientSize,
                                                       candidates, expectedSha1);
        QMetaObject::invokeMethod(this, [this, scanId, reused]() {
            applyClientJarReuseResult(reused, scanId);
        }, Qt::QueuedConnection);
    });
}

void VersionDownloader::applyClientJarReuseResult(bool reused, int scanId)
{
    if (scanId != m_reuseScanId || !m_isDownloading) return;
    if (m_currentPhase != DownloadPhase::ClientJar) return;

    if (reused)
    {
        m_downloadedBytes += m_clientJarSize;
        updateTaskProgress(m_downloadedBytes, m_totalBytes);
        emit statusChanged(tr("已复用本机同版本文件，跳过客户端 JAR 下载"));
        proceedAfterClientJar();
        return;
    }

    // 暂停状态下不发起网络下载，恢复时由 resumeDownload 的 ClientJar 分支接管
    if (m_isPaused) return;
    downloadClientJarFromNetwork();
}

void VersionDownloader::proceedAfterClientJar()
{
    DownloadTaskManager::instance()->updateTaskStage(m_currentTaskId, DownloadStage::Libraries);
    m_currentPhase = DownloadPhase::Libraries;
    downloadLogConfigs();
    startLibrariesDownload();
}

// ── 文件传输：MultiMC net 层（Download + FileSink + ChecksumValidator）──
// 传输、重试（含退避）、镜像回退、完整性校验全部由 Download/NetJob 负责；
// 这里只负责并发槽位记账、字节进度聚合与阶段推进
void VersionDownloader::downloadSingleFile(const QStringList &urls, const QString &filePath,
                                           qint64 fileSize, const QString &expectedHash,
                                           bool isClientJar)
{
    if (m_isPaused || !m_isDownloading || urls.isEmpty()) return;

    NetFileParams params;
    params.filePath = filePath;
    params.fileSize = fileSize;
    params.expectedHash = expectedHash;
    params.urls = urls;
    params.isClientJar = isClientJar;

    auto dl = Net::Download::makeFile(QUrl(urls.first()), filePath);
    for (int i = 1; i < urls.size(); ++i) {
        if (!urls.at(i).isEmpty() && urls.at(i) != urls.first())
            dl->addUrlFallback(QUrl(urls.at(i)));
    }
    if (!expectedHash.isEmpty())
    {
        dl->addValidator(new Net::ChecksumValidator(
            QCryptographicHash::Sha1, QByteArray::fromHex(expectedHash.toLatin1())));
    }

    connect(dl.get(), &NetAction::netActionProgress, this,
            [this, filePath](int, qint64 bytesReceived, qint64) {
        // 单文件路径（客户端 JAR / 日志配置）：按字节直接汇报
        if (filePath.endsWith(QStringLiteral(".jar")))
            updateTaskProgress(m_downloadedBytes + bytesReceived, m_totalBytes);
    });

    // 单文件一个 NetJob：MultiMC 语义下由 NetJob 负责重试（3 次、带退避）
    auto job = NetJob::Ptr(new NetJob(QFileInfo(filePath).fileName(),
                                      Net::networkAccessManager()));
    job->addNetAction(dl);

    connect(job.get(), &Task::finished, this, [this, params, job]() {
        m_fileJobs.removeAll(job);
        if (job->wasSuccessful())
            onNetFileSucceeded(params);
        else if (job->wasAborted())
            onNetFileAborted(params);
        else
            onNetFileFailed(params);
    });

    m_fileJobs.append(job);
    job->start();
}

// 下载版本清单 logging.client 指定的日志配置文件（log4j2 配置，SHA1 校验）
void VersionDownloader::downloadLogConfigs()
{
    QString clientLogUrl;
    QString clientLogId;
    QString clientLogSha1;
    qint64 clientLogSize = 0;
    if (m_currentVersionManifest.contains("logging"))
    {
        QJsonObject logging = m_currentVersionManifest["logging"].toObject();
        if (logging.contains("client"))
        {
            QJsonObject client = logging["client"].toObject();
            QJsonObject file = client["file"].toObject();
            clientLogId = file["id"].toString();
            clientLogUrl = file["url"].toString();
            clientLogSha1 = file["sha1"].toString();
            clientLogSize = file["size"].toVariant().toLongLong();
        }
    }
    if (clientLogUrl.isEmpty() || clientLogId.isEmpty())
        return; // 该版本没有日志配置

    QString logConfigPath = m_currentInstancePath + "/" + clientLogId;
    if (QFile::exists(logConfigPath))
        return;

    // 该文件不在 calculateTotalSize 的估算里，计入总量避免进度越界
    m_totalBytes += clientLogSize;
    // 日志配置同样跟随候选源顺序（自动时聚合多源）；失败不阻塞安装
    const QStringList logUrls = candidateUrlsFor(clientLogUrl, m_sourceOrder);
    downloadSingleFile(logUrls, logConfigPath, clientLogSize, clientLogSha1, false);
}

void VersionDownloader::onNetFileSucceeded(const NetFileParams &params)
{
    addCompletedFile(params.filePath, params.fileSize);

    // 暂停中：只记账，不推进阶段（恢复时重扫磁盘续传）
    if (m_isPaused) return;
    if (!m_isDownloading) return;

    // 百分比由阶段作业的聚合进度负责，这里不按字节重算，避免进度回跳

    if (params.isClientJar)
    {
        proceedAfterClientJar();
    }
    // 其余单文件（日志配置）不影响阶段推进：所属阶段的 NetJob 自行聚合进度
}

void VersionDownloader::onNetFileFailed(const NetFileParams &params)
{
    if (m_isPaused || !m_isDownloading) return;

    if (params.isClientJar)
    {
        failDownload(tr("下载失败（已自动重试并切换下载源）：%1\n请检查网络连接后重试。")
                         .arg(QFileInfo(params.filePath).fileName()));
        return;
    }
    // 日志配置属于锦上添花的文件：失败不阻塞安装，仅提示
    emit statusChanged(tr("日志配置下载失败，已跳过：%1")
                           .arg(QFileInfo(params.filePath).fileName()));
}

void VersionDownloader::onNetFileAborted(const NetFileParams &params)
{
    Q_UNUSED(params);
    // 暂停/取消路径：abortAllActiveReplies 与恢复重扫已完成清理
}

// ── 阶段作业：MultiMC 进度逻辑 ──
// 库/资源各自装进一个 NetJob：NetJob 按文件数等权聚合（每个文件 0~1000），
// 在途文件按字节占比折算，进度由 NetJob 自己维护，这里只做权重包络映射
void VersionDownloader::startPhaseJob(const QList<PendingDownload> &files, DownloadPhase phase)
{
    if (files.isEmpty())
        return; // 调用方已处理空列表

    m_phaseJobPhase = phase;

    auto job = NetJob::Ptr(new NetJob(phase == DownloadPhase::Libraries
                                          ? tr("下载依赖库") : tr("下载资源文件"),
                                      Net::networkAccessManager()));

    for (const PendingDownload &dl : files)
    {
        auto dlAction = Net::Download::makeFile(QUrl(dl.url), dl.filePath);
        for (const QString &fallback : dl.fallbackUrls) {
            if (!fallback.isEmpty() && fallback != dl.url)
                dlAction->addUrlFallback(QUrl(fallback));
        }
        if (!dl.expectedHash.isEmpty())
        {
            dlAction->addValidator(new Net::ChecksumValidator(
                QCryptographicHash::Sha1, QByteArray::fromHex(dl.expectedHash.toLatin1())));
        }

        const QString fileName = QFileInfo(dl.filePath).fileName();
        NetAction *actionPtr = dlAction.get();
        connect(actionPtr, &NetAction::netActionProgress, this,
                [this, actionPtr, fileName, dl](int, qint64 received, qint64) {
            m_phaseActionReceived[actionPtr] = received;
            DownloadTaskManager::instance()->updateTaskFileProgress(
                m_currentTaskId, fileName, received, dl.fileSize);
            reportPhaseProgress(false);
        });
        connect(actionPtr, &NetAction::succeeded, this, [this, actionPtr, dl](int) {
            m_phaseActionReceived.remove(actionPtr);
            addCompletedFile(dl.filePath, dl.fileSize);
            reportPhaseProgress(true);
        });
        connect(actionPtr, &NetAction::failed, this, [this, actionPtr](int) {
            m_phaseActionReceived.remove(actionPtr);
        });

        job->addNetAction(dlAction);
    }

    connect(job.get(), &Task::progress, this,
            [this](qint64, qint64) { reportPhaseProgress(false); });
    connect(job.get(), &Task::finished, this, [this, job]() {
        onPhaseJobFinished(job);
    });

    m_phaseJob = job;
    job->start();
}

void VersionDownloader::addCompletedFile(const QString &filePath, qint64 fileSize)
{
    if (m_completedFiles.contains(filePath))
        return;
    m_completedFiles.insert(filePath);
    m_downloadedBytes += fileSize;
}

void VersionDownloader::reportPhaseProgress(bool force)
{
    if (!m_phaseJob)
        return;

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (!force && now - m_lastProgressReportMs < 150)
        return;
    m_lastProgressReportMs = now;

    const qint64 current = m_phaseJob->getProgress();
    const qint64 total = m_phaseJob->getTotalProgress();
    if (total <= 0)
        return;

    const double jobPct = qBound(0.0, current * 100.0 / total, 100.0);

    // 阶段权重包络（HMCL 式）：依赖库 25~60、资源文件 60~80
    int startPercent = 0;
    int weight = 0;
    if (m_phaseJobPhase == DownloadPhase::Libraries)   { startPercent = 25; weight = 35; }
    else if (m_phaseJobPhase == DownloadPhase::Assets) { startPercent = 60; weight = 20; }
    else return;

    const int global = qBound(0, startPercent + static_cast<int>(weight * jobPct / 100.0), 100);

    qint64 inFlight = 0;
    for (auto it = m_phaseActionReceived.constBegin();
         it != m_phaseActionReceived.constEnd(); ++it)
    {
        inFlight += it.value();
    }

    // 字节进度对外广播：没有挂任务栏任务时（例如 Rust 版安装流水线）也要能看到走了多少
    emit downloadProgressUpdated(m_downloadedBytes + inFlight, m_totalBytes);

    if (m_currentTaskId.isEmpty())
        return;
    DownloadTaskManager::instance()->updateTaskProgress(
        m_currentTaskId, global, m_downloadedBytes + inFlight, m_totalBytes);
}

void VersionDownloader::onPhaseJobFinished(const NetJob::Ptr &job)
{
    if (m_phaseJob == job)
        m_phaseJob.reset();
    m_phaseActionReceived.clear();

    if (!m_isDownloading)
        return; // 已取消：abortAllActiveReplies 已清理
    if (job->wasAborted())
        return; // 暂停：恢复时重扫磁盘续传

    if (!job->wasSuccessful())
    {
        const QStringList failed = job->getFailedFiles();
        failDownload(tr("下载失败（已自动重试并切换下载源）：%1\n请检查网络连接后重试。")
                         .arg(failed.isEmpty() ? tr("未知文件")
                                               : QFileInfo(failed.first()).fileName()));
        return;
    }

    if (m_phaseJobPhase == DownloadPhase::Libraries)
    {
        DownloadTaskManager::instance()->updateTaskStage(m_currentTaskId, DownloadStage::Assets);
        m_currentPhase = DownloadPhase::Assets;
        startAssetsDownload();
    }
    else if (m_phaseJobPhase == DownloadPhase::Assets)
    {
        completeDownload();
    }
}


void VersionDownloader::startLibrariesDownload()
{
    QList<PendingDownload> all;

    if (m_currentVersionManifest.contains("libraries"))
    {
        QJsonArray libraries = m_currentVersionManifest["libraries"].toArray();
        QString basePath;
        if (SettingsManager::instance()->isVersionIsolationEnabled())
        {
            basePath = m_currentInstancePath;
        }
        else
        {
            // 非隔离模式：共享 libraries 目录在根路径下
            basePath = QDir::cleanPath(m_currentInstancePath + "/../..");
        }
        QString librariesPath = basePath + "/libraries";

        QDir libDir(librariesPath);
        if (!libDir.exists())
        {
            libDir.mkpath(".");
        }

        for (const QJsonValue &value : libraries)
        {
            QJsonObject library = value.toObject();
            if (library.contains("downloads"))
            {
                QJsonObject downloads = library["downloads"].toObject();
                if (downloads.contains("artifact"))
                {
                    QJsonObject artifact = downloads["artifact"].toObject();
                    PendingDownload dl;
                    dl.url = artifact["url"].toString();
                    dl.filePath = librariesPath + "/" + artifact["path"].toString();
                    dl.fileSize = artifact["size"].toVariant().toLongLong();
                    dl.expectedHash = artifact["sha1"].toString();

                    // 自动（多源聚合）时把各镜像地址都作为候选；手动选源时只有该源
                    const QStringList candidates = candidateUrlsFor(dl.url, m_sourceOrder);
                    if (!candidates.isEmpty()) {
                        dl.url = candidates.first();
                        dl.fallbackUrls = candidates.mid(1);
                    }

                    all.append(dl);
                }
            }
        }

        // 在后台线程完成"已在位校验 + 跨实例复用"，之后仅对缺失文件发起网络下载
        startLibraryScan(all, librariesPath);
        return;
    }

    DownloadTaskManager::instance()->updateTaskStage(m_currentTaskId, DownloadStage::Assets);
    m_currentPhase = DownloadPhase::Assets;
    startAssetsDownload();
}

void VersionDownloader::startLibraryScan(QList<PendingDownload> all, const QString &librariesPath)
{
    if (all.isEmpty())
    {
        DownloadTaskManager::instance()->updateTaskStage(m_currentTaskId, DownloadStage::Assets);
        m_currentPhase = DownloadPhase::Assets;
        startAssetsDownload();
        return;
    }

    const int scanId = m_reuseScanId;
    const QStringList bases = buildReuseBases();

    emit statusChanged(tr("正在检查本地已有文件（复用）..."));
    updateTaskStatus(tr("正在检查本地已有文件"));

    const QSet<QString> completedSnapshot = m_completedFiles;
    QThreadPool::globalInstance()->start([this, scanId, all, bases, librariesPath, completedSnapshot]() {
        QList<PendingDownload> remaining;
        qint64 reusedBytes = 0;

        for (const PendingDownload &dl : all)
        {
            // 本次任务已完成（暂停恢复重扫）：字节已计入，直接跳过
            if (completedSnapshot.contains(dl.filePath))
                continue;
            // 相对 libraries 目录的路径（如 com/google/guava/.../guava.jar）
            QString rel = dl.filePath;
            if (rel.startsWith(librariesPath + "/"))
                rel = rel.mid(librariesPath.size() + 1);

            // 候选：其他实例目录及共享目录中的同路径依赖库
            QStringList candidates;
            candidates.reserve(bases.size());
            for (const QString &base : bases)
            {
                candidates << base + "/libraries/" + rel;
            }

            if (FileReuse::tryFillFromFilesystem(dl.filePath, dl.fileSize, candidates))
                reusedBytes += dl.fileSize;
            else
                remaining.append(dl);
        }

        QMetaObject::invokeMethod(this, [this, scanId, remaining, reusedBytes]() {
            applyLibraryScanResult(remaining, reusedBytes, scanId);
        }, Qt::QueuedConnection);
    });
}

void VersionDownloader::applyLibraryScanResult(QList<PendingDownload> remaining, qint64 reusedBytes, int scanId)
{
    if (scanId != m_reuseScanId || !m_isDownloading) return;
    if (m_currentPhase != DownloadPhase::Libraries) return;
    if (m_isPaused) return; // 恢复时重新进入阶段（重扫磁盘）

    if (reusedBytes > 0)
    {
        m_downloadedBytes += reusedBytes;
        updateTaskProgress(m_downloadedBytes, m_totalBytes);
    }

    if (remaining.isEmpty())
    {
        DownloadTaskManager::instance()->updateTaskStage(m_currentTaskId, DownloadStage::Assets);
        m_currentPhase = DownloadPhase::Assets;
        startAssetsDownload();
        return;
    }

    emit statusChanged(tr("正在下载 %1 个依赖库...").arg(remaining.size()));
    startPhaseJob(remaining, DownloadPhase::Libraries);
}

void VersionDownloader::startAssetsDownload()
{
    if (!m_currentVersionManifest.contains("assetIndex"))
    {
        completeDownload();
        return;
    }

    m_currentPhase = DownloadPhase::Assets;
    DownloadTaskManager::instance()->updateTaskStage(m_currentTaskId, DownloadStage::Assets);
    fetchAssetIndex();
}

void VersionDownloader::fetchAssetIndex()
{
    QJsonObject assetIndex = m_currentVersionManifest["assetIndex"].toObject();
    QString assetId = assetIndex["id"].toString();

    ManifestCache *cache = ManifestCache::instance();
    QJsonObject rootObj = cache->getAssetIndex(assetId);

    // 缓存命中且包含有效对象表 → 直接进入后台扫描，无需重新拉取索引
    if (!rootObj.isEmpty() && rootObj.contains("objects")
        && !rootObj["objects"].toObject().isEmpty())
    {
        // 缓存命中也要把索引写到 assets/indexes/，否则启动器在启动时还会再下载一次
        startAssetsFromIndex(rootObj["objects"].toObject(), assetId,
                             QJsonDocument(rootObj).toJson(QJsonDocument::Compact));
        return;
    }

    emit statusChanged(tr("正在获取资源索引..."));
    updateTaskStatus(tr("正在获取资源索引"));

    QString assetUrl = assetIndex["url"].toString();
    const QStringList urls = candidateUrlsFor(assetUrl, m_sourceOrder);

    fetchJsonCached(urls, QStringLiteral("asset_indexes/") + assetId
                        + QStringLiteral(".json"),
        [this, assetId](bool ok, const QByteArray &data) {
            if (!ok || data.isEmpty())
            {
                if (m_isDownloading && !m_isPaused)
                    failDownload(tr("获取资源索引失败"));
                return;
            }

            QJsonDocument doc = QJsonDocument::fromJson(data);
            QJsonObject rootObj = doc.object();

            ManifestCache::instance()->setAssetIndex(assetId, rootObj);

            if (!rootObj.contains("objects"))
            {
                failDownload(tr("资源索引格式错误"));
                return;
            }

            startAssetsFromIndex(rootObj["objects"].toObject(), assetId, data);
        });
}

void VersionDownloader::startAssetsFromIndex(const QJsonObject &objects, const QString &assetId,
                                             const QByteArray &indexData)
{
    QString basePath;
    if (SettingsManager::instance()->isVersionIsolationEnabled())
    {
        basePath = m_currentInstancePath;
    }
    else
    {
        basePath = QDir::cleanPath(m_currentInstancePath + "/../..");
    }
    QString assetsPath = basePath + "/assets";

    // 索引 JSON 落盘：缓存命中路径原先不写文件，会导致启动时资产索引缺失而重新下载
    if (!indexData.isEmpty())
    {
        QString assetIndexPath = assetsPath + "/indexes/" + assetId + ".json";
        QDir().mkpath(QFileInfo(assetIndexPath).absolutePath());
        QFile file(assetIndexPath);
        if (file.open(QIODevice::WriteOnly))
        {
            file.write(indexData);
            file.close();
        }
    }

    QList<PendingDownload> all;
    all.reserve(objects.size());
    for (auto it = objects.begin(); it != objects.end(); ++it)
    {
        QJsonObject asset = it.value().toObject();
        QString hash = asset["hash"].toString();
        // 跳过无效 hash 的条目，避免拼出错误路径导致整个任务 404 失败
        if (hash.length() < 2)
            continue;

        QString hashPrefix = hash.left(2);

        PendingDownload dl;
        const QString officialAssetUrl =
            QString("https://resources.download.minecraft.net/%1/%2").arg(hashPrefix, hash);
        // 自动（多源聚合）时各镜像地址一并作为候选；手动选源时只用选中源
        const QStringList candidates = candidateUrlsFor(officialAssetUrl, m_sourceOrder);
        dl.url = candidates.isEmpty() ? officialAssetUrl : candidates.first();
        dl.fallbackUrls = candidates.mid(1);
        dl.filePath = assetsPath + "/objects/" + hashPrefix + "/" + hash;
        dl.fileSize = asset["size"].toVariant().toLongLong();
        dl.expectedHash = hash;
        all.append(dl);
    }

    // 在后台线程完成"已在位校验 + 跨实例复用"，之后仅对缺失文件发起网络下载
    startAssetScan(all, assetsPath);
}

void VersionDownloader::startAssetScan(QList<PendingDownload> all, const QString &assetsPath)
{
    if (all.isEmpty())
    {
        completeDownload();
        return;
    }

    const int scanId = m_reuseScanId;
    const QStringList bases = buildReuseBases();

    emit statusChanged(tr("正在检查本地已有文件（复用）..."));
    updateTaskStatus(tr("正在检查本地已有文件"));

    const QSet<QString> completedSnapshot = m_completedFiles;
    QThreadPool::globalInstance()->start([this, scanId, all, bases, assetsPath, completedSnapshot]() {
        QList<PendingDownload> remaining;
        qint64 reusedBytes = 0;

        for (const PendingDownload &dl : all)
        {
            // 本次任务已完成（暂停恢复重扫）：字节已计入，直接跳过
            if (completedSnapshot.contains(dl.filePath))
                continue;
            // 资源以内容寻址存储：objects/<hash前2位>/<hash>，路径即内容标识，
            // 大小一致即可视为同内容（参考 PCL2 的按大小跳过策略）
            QString rel = dl.filePath;
            if (rel.startsWith(assetsPath + "/"))
                rel = rel.mid(assetsPath.size() + 1);

            QStringList candidates;
            candidates.reserve(bases.size());
            for (const QString &base : bases)
            {
                candidates << base + "/assets/" + rel;
            }

            if (FileReuse::tryFillFromFilesystem(dl.filePath, dl.fileSize, candidates))
                reusedBytes += dl.fileSize;
            else
                remaining.append(dl);
        }

        QMetaObject::invokeMethod(this, [this, scanId, remaining, reusedBytes]() {
            applyAssetScanResult(remaining, reusedBytes, scanId);
        }, Qt::QueuedConnection);
    });
}

void VersionDownloader::applyAssetScanResult(QList<PendingDownload> remaining, qint64 reusedBytes, int scanId)
{
    if (scanId != m_reuseScanId || !m_isDownloading) return;
    if (m_currentPhase != DownloadPhase::Assets) return;
    if (m_isPaused) return; // 恢复时重新进入阶段（重扫磁盘）

    if (reusedBytes > 0)
    {
        m_downloadedBytes += reusedBytes;
        updateTaskProgress(m_downloadedBytes, m_totalBytes);
    }
    if (remaining.isEmpty())
    {
        completeDownload();
        return;
    }

    emit statusChanged(tr("正在下载 %1 个资源文件...").arg(remaining.size()));
    startPhaseJob(remaining, DownloadPhase::Assets);
}

void VersionDownloader::completeDownload()
{
    m_currentPhase = DownloadPhase::Completed;
    // 先复位下载状态再广播完成：完成回调里若同步发起下一次安装，
    // downloadVanillaTo 的 m_isDownloading 守卫会误吞新任务
    m_isDownloading = false;
    emit downloadCompleted(m_currentVersionId, getActualVersionPath());
    DownloadTaskManager::instance()->updateTaskStatus(m_currentTaskId, DownloadTaskStatus::Completed, tr("下载完成"));
    DownloadTaskManager::instance()->updateTaskStage(m_currentTaskId, DownloadStage::Completed, 100);
}

QStringList VersionDownloader::buildReuseBases() const
{
    // 可复用文件的搜索范围（参考 HMCL/PCL2 的共享目录 + 实例目录布局）：
    //  - 所有已注册实例文件夹根：共享 libraries/assets 所在（非隔离实例与外部安装器写入处）
    //  - 每个根下 versions/<实例>/：版本隔离模式下实例自带的 libraries/assets
    // 目标实例自身被排除，避免把目标文件本身当作复用来源
    QStringList roots;
    const QList<InstanceFolderInfo> folders = SettingsManager::instance()->getInstanceFolders();
    for (const InstanceFolderInfo &folder : folders)
    {
        if (!folder.path.isEmpty())
            roots << QDir(folder.path).absolutePath();
    }
    if (roots.isEmpty())
    {
        // 兜底：按目标实例的 <root>/versions/<name> 布局向上推导
        roots << QDir::cleanPath(m_currentInstancePath + "/../..");
        roots << QDir::cleanPath(m_currentInstancePath + "/..");
    }
    roots.removeDuplicates();

    const QString targetAbs = QDir(m_currentInstancePath).absolutePath();

    QStringList bases;
    for (const QString &root : roots)
    {
        bases << root;
        QDir versionsDir(root + "/versions");
        const QStringList instances = versionsDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QString &inst : instances)
        {
            const QString instDir = versionsDir.absoluteFilePath(inst);
            if (QDir(instDir).absolutePath() == targetAbs)
                continue;
            bases << instDir;
        }
    }
    bases.removeDuplicates();
    return bases;
}

void VersionDownloader::setDownloadSource(DownloadSource source)
{
    m_downloadSource = source;
}

VersionDownloader::DownloadSource VersionDownloader::downloadSource() const
{
    return m_downloadSource;
}

QString VersionDownloader::getClientDownloadUrl(const QJsonObject &versionManifest)
{
    if (!versionManifest.contains("downloads"))
    {
        return QString();
    }

    QJsonObject downloads = versionManifest["downloads"].toObject();
    if (!downloads.contains("client"))
    {
        return QString();
    }

    QJsonObject client = downloads["client"].toObject();
    QString url = client["url"].toString();

    // 返回官方原始地址，由调用方按当前下载源决定主线路与回退线路
    return url;
}

/* 依赖库/资源的并发下载上限：BMCLAPI 对单 IP 并发限流严格（429），
 * 用低并发换成功率；官方源维持原有高并发 */
void VersionDownloader::calculateTotalSize(const QJsonObject &versionManifest)
{
    if (versionManifest.contains("downloads"))
    {
        QJsonObject downloads = versionManifest["downloads"].toObject();
        if (downloads.contains("client"))
        {
            m_totalBytes += downloads["client"].toObject()["size"].toVariant().toLongLong();
        }
    }

    if (versionManifest.contains("libraries"))
    {
        QJsonArray libraries = versionManifest["libraries"].toArray();
        for (const QJsonValue &value : libraries)
        {
            QJsonObject library = value.toObject();
            if (library.contains("downloads"))
            {
                QJsonObject downloads = library["downloads"].toObject();
                if (downloads.contains("artifact"))
                {
                    m_totalBytes += downloads["artifact"].toObject()["size"].toVariant().toLongLong();
                }
            }
        }
    }
}

void VersionDownloader::addAssetTotalSize(const QJsonObject &versionManifest)
{
    if (!versionManifest.contains("assetIndex"))
    {
        return;
    }

    QJsonObject assetIndex = versionManifest["assetIndex"].toObject();
    QString assetId = assetIndex["id"].toString();

    ManifestCache *cache = ManifestCache::instance();
    QJsonObject rootObj = cache->getAssetIndex(assetId);

    if (!rootObj.isEmpty() && rootObj.contains("objects"))
    {
        QJsonObject objects = rootObj["objects"].toObject();
        for (auto it = objects.begin(); it != objects.end(); ++it)
        {
            QJsonObject asset = it.value().toObject();
            m_totalBytes += asset["size"].toVariant().toLongLong();
        }
    }
}

void VersionDownloader::updateTaskProgress(qint64 bytesReceived, qint64 bytesTotal)
{
    if (bytesTotal <= 0) return;

    // 字节进度先广播出去：没挂任务栏任务时也要有进度可用（Rust 版安装流水线
    // 靠它把「正在下载 26.3」换算成自己的进度区间）
    emit downloadProgressUpdated(bytesReceived, bytesTotal);

    if (m_currentTaskId.isEmpty()) return;

    int percent = qBound(0, static_cast<int>((bytesReceived * 100) / bytesTotal), 100);
    DownloadTaskManager::instance()->updateTaskProgressPercent(m_currentTaskId, percent);
}

QString VersionDownloader::getActualVersionPath() const
{
    return m_currentInstancePath;
}

void VersionDownloader::updateTaskStatus(const QString &status)
{
    if (m_currentTaskId.isEmpty()) return;
    DownloadTaskManager::instance()->updateTaskStep(m_currentTaskId, status);
}