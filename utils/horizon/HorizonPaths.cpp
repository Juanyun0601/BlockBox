/**
 * @file   HorizonPaths.cpp
 * @brief  Rust 版（Horizon）的目录约定与状态检查实现
 * @author BlockBox Team
 * @date   2026-12-05
 */
#include "HorizonPaths.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QProcess>
#include <QStandardPaths>

#include <algorithm>
#include <functional>

#include "platform.h"

#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace {

const char *kFallbackGameVersion = "26.3";
const char *kCompleteMarker = ".installed";
const char *kResourcesManifest = "horizon-resources.json";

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

QString launcherExe()
{
    return runtimeRoot() + QStringLiteral("/horizon-launcher") + binarySuffix();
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
    for (const QString &path : {dataRoot(), runtimeRoot(), versionsRoot(), instancesRoot(), downloadsRoot()})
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
