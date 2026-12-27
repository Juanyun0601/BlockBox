/**
 * @file   HorizonPaths.cpp
 * @brief  Rust 版（Horizon）的目录约定与状态检查实现
 * @author BlockBox Team
 * @date   2026-12-05
 */
#include "HorizonPaths.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QProcess>
#include <QStandardPaths>

#include <algorithm>
#include <functional>

#include "platform.h"
#include "utils/SettingsManager.h"
#include "utils/horizon/HorizonAndroidApp.h"

#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace {

const char *kFallbackGameVersion = "26.3";
const char *kCompleteMarker = ".installed";
const char *kResourcesManifest = "horizon-resources.json";
const char *kDefaultMirror = "https://dl.playhorizon.dev";
const char *kMirrorSettingKey = "horizon/mirrorBase";
// 方块盒子 CDN 上的 Horizon 镜像：目录结构与官方 dl.playhorizon.dev 一致
const char *kBlockboxMirror = "https://cdn.mcblockbox.top/horizon";
const char *kBlockboxMirrorSettingKey = "horizon/blockboxMirrorBase";
const char *kUseBlockboxMirrorKey = "horizon/useBlockboxMirror";

/** 把镜像地址规整成「协议 + 主机 + 可选路径」，去掉尾部斜杠与多余空白 */
QString normalizedMirror(const QString &raw)
{
    QString base = raw.trimmed();
    if (base.isEmpty())
        return QString::fromLatin1(kDefaultMirror);

    // 只接受 http(s)：其它写法（本地路径、file:// 等）一律回退默认镜像
    if (!base.startsWith(QStringLiteral("http://"), Qt::CaseInsensitive)
        && !base.startsWith(QStringLiteral("https://"), Qt::CaseInsensitive)) {
        return QString::fromLatin1(kDefaultMirror);
    }
    while (base.endsWith(QLatin1Char('/')))
        base.chop(1);
    return base;
}

QString dataRootInternal()
{
    // 与基岩版分开存放；桌面端跟随数据目录（装在只读位置时会自动落到用户目录）
    const QString base = Platform::getDataDirectory();
    return QDir::cleanPath(base + QStringLiteral("/horizon"));
}

} // namespace

namespace HorizonPaths {

QString gameVersion()
{
    return QString::fromLatin1(kFallbackGameVersion);
}

QString binarySuffix()
{
#ifdef Q_OS_WIN
    return QStringLiteral(".exe");
#else
    return QString();
#endif
}

QString platformName()
{
#if defined(Q_OS_WIN)
    return QStringLiteral("Windows x64");
#elif defined(Q_OS_MACOS)
    return QStringLiteral("macOS");
#elif defined(Q_OS_LINUX)
    return QStringLiteral("Linux x86_64");
#else
    return QCoreApplication::translate("HorizonPaths", "当前系统");
#endif
}

bool isSupportedPlatform()
{
    if (Platform::isMobile())
        return false;
#if defined(Q_OS_WIN)
#if defined(Q_PROCESSOR_ARM) || defined(Q_PROCESSOR_ARM_64)
    // 官方 Windows 构建只给 x64；ARM64 上不冒充可用
    return false;
#else
    return true;
#endif
#elif defined(Q_OS_MACOS) || defined(Q_OS_LINUX)
    return true;
#else
    return false;
#endif
}

QString launcherAssetName()
{
#if defined(Q_OS_WIN)
    return QStringLiteral("horizon-launcher-windows-x64.zip");
#elif defined(Q_OS_MACOS)
#if defined(Q_PROCESSOR_ARM_64)
    return QStringLiteral("horizon-launcher-macos-arm64.zip");
#else
    return QStringLiteral("horizon-launcher-macos-x64.zip");
#endif
#elif defined(Q_OS_LINUX)
    return QStringLiteral("horizon-launcher-linux-x86_64.tar.gz");
#else
    return QString();
#endif
}

QString gameAssetName()
{
#if defined(Q_OS_WIN)
    return QStringLiteral("horizon-windows-x64.zip");
#elif defined(Q_OS_MACOS)
#if defined(Q_PROCESSOR_ARM_64)
    return QStringLiteral("horizon-macos-arm64.zip");
#else
    return QStringLiteral("horizon-macos-x64.zip");
#endif
#elif defined(Q_OS_LINUX)
    return QStringLiteral("horizon-linux-x86_64.tar.gz");
#else
    return QString();
#endif
}

bool hasPlatformBuild()
{
    return !launcherAssetName().isEmpty() && !gameAssetName().isEmpty();
}

QString dataRoot()
{
    return dataRootInternal();
}

QString runtimeRoot()
{
    return dataRoot() + QStringLiteral("/runtime");
}

QString versionsRoot()
{
    return runtimeRoot() + QStringLiteral("/versions");
}

QString instancesRoot()
{
    return dataRoot() + QStringLiteral("/instances");
}

QString instanceDir(const QString &instanceId)
{
    // 手机端的实例 id 就是内置 Starling 的配置编号，目录由引擎自己的 profile 决定。
    if (HorizonAndroidApp::isAndroidRuntime()) {
        bool ok = false;
        const uint profile = instanceId.toUInt(&ok);
        if (ok)
            return HorizonAndroidApp::profileDir(profile);
    }
    return instancesRoot() + QLatin1Char('/') + instanceId;
}

QString metaFile()
{
    return dataRoot() + QStringLiteral("/meta.json");
}

QString downloadsRoot()
{
    return dataRoot() + QStringLiteral("/downloads");
}

QString savesDir(const QString &instanceId)
{
    return instanceDir(instanceId) + QStringLiteral("/saves");
}

QString logsDir(const QString &instanceId)
{
    return instanceDir(instanceId) + QStringLiteral("/logs");
}

QString crashReportsDir(const QString &instanceId)
{
    return instanceDir(instanceId) + QStringLiteral("/crash-reports");
}

QString resourcePacksDir(const QString &instanceId)
{
    return instanceDir(instanceId) + QStringLiteral("/resourcepacks");
}

QString shaderPacksDir(const QString &instanceId)
{
    return instanceDir(instanceId) + QStringLiteral("/shaderpacks");
}

QString datapacksDir(const QString &instanceId)
{
    return instanceDir(instanceId) + QStringLiteral("/datapacks");
}

QString screenshotsDir(const QString &instanceId)
{
    return instanceDir(instanceId) + QStringLiteral("/screenshots");
}

QString modsDir(const QString &instanceId)
{
    // Starling 的模组是沙箱包，放在 sunrise-mods，而不是 Java 版/旧 Horizon 的 mods。
    if (HorizonAndroidApp::isAndroidRuntime())
        return instanceDir(instanceId) + QStringLiteral("/sunrise-mods");
    return instanceDir(instanceId) + QStringLiteral("/mods");
}

QString backupsDir(const QString &instanceId)
{
    return instanceDir(instanceId) + QStringLiteral("/backups");
}

QString mirrorBase()
{
    const QString configured =
        SettingsManager::instance()->property(kMirrorSettingKey).toString();
    return normalizedMirror(configured);
}

QString blockboxMirrorBase()
{
    const QString configured =
        SettingsManager::instance()->property(kBlockboxMirrorSettingKey).toString();
    return normalizedMirror(configured.isEmpty() ? QString::fromLatin1(kBlockboxMirror)
                                                 : configured);
}

bool useBlockboxMirror()
{
    return SettingsManager::instance()->property(kUseBlockboxMirrorKey, true).toBool();
}

QStringList downloadCandidates(const QString &url)
{
    QStringList candidates;
    if (url.isEmpty())
        return candidates;

    const QString upstream = QString::fromLatin1(kDefaultMirror);
    const QString configured = mirrorBase();

    QString relative;
    if (url.startsWith(upstream + QLatin1Char('/')))
        relative = url.mid(upstream.size());
    else if (url.startsWith(configured + QLatin1Char('/')))
        relative = url.mid(configured.size());

    if (useBlockboxMirror() && !relative.isEmpty()) {
        const QString mirrored = blockboxMirrorBase() + relative;
        if (mirrored != url)
            candidates << mirrored;
    }
    if (!candidates.contains(url))
        candidates << url;
    return candidates;
}

QString catalogUrl()
{
    return mirrorBase() + QStringLiteral("/catalog.json");
}

QString releasesJsonUrl()
{
    return mirrorBase() + QStringLiteral("/releases.json");
}

QString releasesPageUrl()
{
    return QStringLiteral("https://playhorizon.dev/releases");
}

QStringList catalogUrls()
{
    QStringList urls;
    if (useBlockboxMirror()) {
        // CDN 会按 URL 缓存列表；带小时级版本号，最多一小时就能拿到官方新目录
        const QString version = QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyyMMddHH"));
        const QString mirrored = blockboxMirrorBase() + QStringLiteral("/catalog.json?v=")
                                 + version;
        urls << mirrored;
    }
    if (!urls.contains(catalogUrl()))
        urls << catalogUrl();
    return urls;
}

QString launcherExe()
{
    return runtimeRoot() + QStringLiteral("/horizon-launcher") + binarySuffix();
}

QString clientExe(const QString &tag)
{
    const QString dir = versionDir(tag);
    const QString plain = dir + QStringLiteral("/horizon-client") + binarySuffix();
    if (QFileInfo::exists(plain))
        return plain;
#ifdef Q_OS_MACOS
    // 官方 macOS 包把游戏放在应用包里，和启动器同一个目录结构
    const QString bundled = dir + QStringLiteral("/Horizon.app/Contents/MacOS/horizon-client");
    if (QFileInfo::exists(bundled))
        return bundled;
#endif
    return plain;
}

QString sessionsDir()
{
    return dataRoot() + QStringLiteral("/sessions");
}

QString versionDir(const QString &tag)
{
    return versionsRoot() + QLatin1Char('/') + tag;
}

bool isTagInstalled(const QString &tag)
{
    if (tag.isEmpty())
        return false;
    const QDir dir(versionDir(tag));
    if (!dir.exists())
        return false;
    return QFileInfo::exists(versionDir(tag) + QStringLiteral("/") + QString::fromLatin1(kCompleteMarker));
}

QString gameVersionOfTag(const QString &tag)
{
    const QJsonObject lock = researchLock(tag);
    const QJsonObject minecraft = lock.value(QStringLiteral("minecraft")).toObject();
    const QString version = minecraft.value(QStringLiteral("version")).toString();
    return version.isEmpty() ? gameVersion() : version;
}

QJsonObject researchLock(const QString &tag)
{
    QFile file(versionDir(tag) + QStringLiteral("/research-lock.json"));
    if (!file.open(QIODevice::ReadOnly))
        return {};
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    return doc.isObject() ? doc.object() : QJsonObject();
}

QString preparedResourcesDir(const QString &tag)
{
    return versionDir(tag) + QStringLiteral("/.local/horizon-client/") + gameVersionOfTag(tag);
}

bool isTagPrepared(const QString &tag)
{
    if (tag.isEmpty())
        return false;
    return QFileInfo::exists(preparedResourcesDir(tag) + QLatin1Char('/')
                             + QString::fromLatin1(kResourcesManifest));
}

bool hasTagSounds(const QString &tag)
{
    if (tag.isEmpty())
        return false;
    return QFileInfo::exists(preparedResourcesDir(tag)
                             + QStringLiteral("/assets/minecraft/sounds.json"));
}

QStringList installedTags()
{
    QStringList tags;
    QDir dir(versionsRoot());
    if (!dir.exists())
        return tags;
    const QStringList entries = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &name : entries) {
        if (name.startsWith(QLatin1Char('.')))
            continue;
        if (isTagInstalled(name))
            tags << name;
    }
    // 目录名里的日期在前，倒序即可让最近的版本排在最前
    std::sort(tags.begin(), tags.end(), std::greater<QString>());
    return tags;
}

QProcessEnvironment processEnvironment(const QString &gameHome)
{
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("HORIZON_LAUNCHER_HOME"), QDir::toNativeSeparators(runtimeRoot()));
    if (!gameHome.isEmpty())
        env.insert(QStringLiteral("HORIZON_HOME"), QDir::toNativeSeparators(gameHome));
    // 启动器由方块盒子统一管理，别让它在后台把自己换掉，导致我们记录的版本对不上
    env.insert(QStringLiteral("HORIZON_LAUNCHER_NO_SELF_UPDATE"), QStringLiteral("1"));
    return env;
}

void ensureBaseDirs()
{
    for (const QString &path : {dataRoot(), runtimeRoot(), versionsRoot(), instancesRoot(), downloadsRoot(),
                               sessionsDir()})
        QDir().mkpath(path);
}

QString humanSize(qint64 bytes)
{
    if (bytes <= 0)
        return QStringLiteral("0 B");
    const char *units[] = {"B", "KB", "MB", "GB", "TB"};
    double value = static_cast<double>(bytes);
    int unit = 0;
    while (value >= 1024.0 && unit < 4) {
        value /= 1024.0;
        ++unit;
    }
    return QStringLiteral("%1 %2").arg(value, 0, 'f', unit == 0 ? 0 : 1).arg(QString::fromLatin1(units[unit]));
}

void hideConsoleWindow(QProcess *process)
{
    if (!process)
        return;
#ifdef Q_OS_WIN
    process->setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments *args) {
        args->flags |= CREATE_NO_WINDOW;
    });
#else
    Q_UNUSED(process);
#endif
}

} // namespace HorizonPaths
