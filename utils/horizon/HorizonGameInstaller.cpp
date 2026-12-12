/**
 * @file   HorizonGameInstaller.cpp
 * @brief  Rust 版游戏本体的下载与安装实现
 * @author BlockBox Team
 * @date   2026-12-05
 */
#include "HorizonGameInstaller.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

#include "HorizonCatalog.h"
#include "HorizonDownload.h"
#include "HorizonPaths.h"
#include "utils/RuntimeArchive.h"

HorizonGameInstaller *HorizonGameInstaller::s_instance = nullptr;

HorizonGameInstaller *HorizonGameInstaller::instance()
{
    if (!s_instance)
        s_instance = new HorizonGameInstaller();
    return s_instance;
}

HorizonGameInstaller::HorizonGameInstaller(QObject *parent)
    : QObject(parent)
    , m_download(new HorizonDownload(this))
{
    connect(m_download, &HorizonDownload::progress, this, &HorizonGameInstaller::onDownloadProgress);
    connect(m_download, &HorizonDownload::finished, this, &HorizonGameInstaller::onDownloadFinished);
    connect(m_download, &HorizonDownload::sourceChanged, this, [this](const QString &url) {
        emit logLine(tr("方块盒子镜像不可用，改用：%1").arg(url));
    });
}

QVector<HorizonBuild> HorizonGameInstaller::installedBuilds() const
{
    QVector<HorizonBuild> builds;
    const QStringList tags = HorizonPaths::installedTags();
    builds.reserve(tags.size());

    for (const QString &tag : tags) {
        HorizonBuild build;
        build.tag = tag;
        build.title = tag;
        build.mcVersion = HorizonPaths::gameVersionOfTag(tag);
        build.installed = true;
        build.prepared = HorizonPaths::isTagPrepared(tag);
        build.hasSounds = HorizonPaths::hasTagSounds(tag);
        build.available = true;
        builds.append(build);
    }
    return builds;
}

QString HorizonGameInstaller::newestInstalledTag() const
{
    const QStringList tags = HorizonPaths::installedTags();
    return tags.isEmpty() ? QString() : tags.first();
}

QVector<HorizonBuild> HorizonGameInstaller::allBuilds() const
{
    QVector<HorizonBuild> result;
    const HorizonCatalog *catalog = HorizonCatalog::instance();

    // 先放镜像目录里的可安装版本（新版本在前），标注本地状态
    for (const HorizonCatalogRelease &release : catalog->installableReleases()) {
        HorizonBuild build;
        build.tag = release.tag;
        build.title = release.title;
        build.mcVersion = HorizonPaths::gameVersionOfTag(release.tag);
        build.publishedAt = release.publishedAt;
        build.installed = HorizonPaths::isTagInstalled(release.tag);
        build.prepared = build.installed && HorizonPaths::isTagPrepared(release.tag);
        build.hasSounds = build.installed && HorizonPaths::hasTagSounds(release.tag);
        build.available = true;
        const HorizonCatalogFile file = release.file(HorizonPaths::gameAssetName());
        build.downloadSize = file.size;
        result.append(build);
    }

    // 再补上目录里没有、但本地已经装好的版本（例如以后官方恢复 GitHub 渠道）
    for (const HorizonBuild &local : installedBuilds()) {
        bool exists = false;
        for (const HorizonBuild &known : result) {
            if (known.tag == local.tag) {
                exists = true;
                break;
            }
        }
        if (!exists)
            result.append(local);
    }

    return result;
}

void HorizonGameInstaller::install(const QString &tag)
{
    if (m_installing) {
        emit installFinished(tag, false, tr("已经有安装任务在进行中。"));
        return;
    }

    HorizonCatalog *catalog = HorizonCatalog::instance();
    HorizonCatalogRelease release = catalog->releaseByTag(tag);
    if (release.isEmpty()) {
        emit installFinished(tag, false, tr("版本清单里没有这个版本：%1").arg(tag));
        return;
    }

    const HorizonCatalogFile file = release.file(HorizonPaths::gameAssetName());
    if (file.path.isEmpty()) {
        emit installFinished(tag, false, tr("这个版本没有当前系统的构建。"));
        return;
    }

    HorizonPaths::ensureBaseDirs();

    m_tag = tag;
    m_installing = true;
    m_archivePath = HorizonPaths::downloadsRoot() + QLatin1Char('/') + tag
                    + (file.name.endsWith(QStringLiteral(".tar.gz")) ? QStringLiteral(".tar.gz")
                                                                    : QStringLiteral(".zip"));

    emit progress(tr("下载 %1").arg(tag), 0);
    // 方块盒子镜像优先，失败自动回退到官方源
    m_download->start(HorizonPaths::downloadCandidates(HorizonCatalog::fileUrl(file)),
                      m_archivePath, file.sha256, file.size);
}

void HorizonGameInstaller::onDownloadProgress(qint64 received, qint64 total)
{
    int percent = -1;
    if (total > 0)
        percent = static_cast<int>(received * 70 / total);
    emit progress(tr("下载 %1").arg(m_tag), percent);
}

void HorizonGameInstaller::onDownloadFinished(bool ok, const QString &error, const QString &path)
{
    if (!ok) {
        finish(false, error);
        return;
    }

    const QString partial = HorizonPaths::versionsRoot() + QStringLiteral("/.") + m_tag
                            + QStringLiteral(".partial");
    const QString unpacked = partial + QStringLiteral("/unpacked");
    QDir(partial).removeRecursively();
    QDir().mkpath(unpacked);

    emit progress(tr("解压 %1").arg(m_tag), 70);
    QString extractError;
    const bool extracted = RuntimeArchive::extract(
        path, unpacked, &extractError, [this](int percent, const QString &stage) {
            emit progress(stage.isEmpty() ? tr("解压 %1").arg(m_tag) : stage, 70 + percent * 25 / 100);
        });
    if (!extracted) {
        QDir(partial).removeRecursively();
        QFile::remove(path);
        finish(false, tr("解压失败：%1").arg(extractError));
        return;
    }

    QString top = findTopFolder(unpacked);
    if (top.isEmpty() || !looksLikeGameDir(top))
        top = unpacked;
    if (!looksLikeGameDir(top)) {
        QDir(partial).removeRecursively();
        QFile::remove(path);
        finish(false, tr("压缩包里没有 Horizon 游戏程序。"));
        return;
    }

    const QString target = HorizonPaths::versionDir(m_tag);
    QDir(target).removeRecursively();
    if (!QDir().rename(top, target)) {
        QDir(partial).removeRecursively();
        QFile::remove(path);
        finish(false, tr("无法把版本放进运行时目录。"));
        return;
    }

    // 与官方启动器一致的完成标记：空的 .installed
    QFile marker(target + QStringLiteral("/.installed"));
    if (marker.open(QIODevice::WriteOnly))
        marker.close();

    QDir(partial).removeRecursively();
    QFile::remove(path);

    emit progress(tr("已安装 %1").arg(m_tag), 100);
    finish(true, tr("已安装 Rust 版 %1").arg(m_tag));
}

QString HorizonGameInstaller::findTopFolder(const QString &unpackedDir)
{
    const QDir dir(unpackedDir);
    const QFileInfoList entries = dir.entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot);
    if (entries.size() == 1 && entries.first().isDir())
        return entries.first().absoluteFilePath();
    return unpackedDir;
}

bool HorizonGameInstaller::looksLikeGameDir(const QString &dir)
{
    const QDir folder(dir);
    const QStringList entries = folder.entryList(QDir::Files | QDir::NoDotAndDotDot);
    for (const QString &name : entries) {
        if (name.startsWith(QStringLiteral("horizon-client"), Qt::CaseInsensitive))
            return true;
    }
    return false;
}

void HorizonGameInstaller::finish(bool ok, const QString &message)
{
    const QString tag = m_tag;
    m_installing = false;
    m_tag.clear();
    m_archivePath.clear();
    emit progress(ok ? tr("完成") : tr("安装失败"), ok ? 100 : -1);
    emit installFinished(tag, ok, message);
}

bool HorizonGameInstaller::removeBuild(const QString &tag)
{
    if (!HorizonPaths::isTagInstalled(tag))
        return false;
    return QDir(HorizonPaths::versionDir(tag)).removeRecursively();
}

void HorizonGameInstaller::abort()
{
    if (m_download->isRunning())
        m_download->abort();
    if (m_installing) {
        m_installing = false;
        m_tag.clear();
        emit progress(tr("已取消"), -1);
    }
}
