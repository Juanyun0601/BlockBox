/**
 * @file   HorizonAndroidApp.cpp
 * @brief  安卓端 Rust 版：内置 Starling/Sunrise 引擎（原 Horizon Android）的启动
 * @author BlockBox Team
 * @date   2026-12-11
 */
#include "HorizonAndroidApp.h"

#include <QCoreApplication>
#include <QDir>
#include <QBuffer>
#include <QCryptographicHash>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QImageReader>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QSysInfo>

#include <algorithm>

#include "utils/AndroidBridge.h"

#ifdef Q_OS_ANDROID
#include <QJniObject>
#include <QJniEnvironment>
#endif

namespace HorizonAndroidApp {

namespace {

/** 内置引擎版本：与 android/sync_starling_engine.ps1 取下来的上游引擎对应 */
const QString kEngineVersion = QStringLiteral("0.9.3");

#ifdef Q_OS_ANDROID

QJniObject activityContext()
{
    return QNativeInterface::QAndroidApplication::context();
}

QString currentPackageName()
{
    QJniObject activity = activityContext();
    if (!activity.isValid())
        return {};
    QJniEnvironment env;
    QJniObject name = activity.callObjectMethod("getPackageName", "()Ljava/lang/String;");
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        return {};
    }
    return name.isValid() ? name.toString() : QString();
}

QString sharedStarlingDir()
{
    // 和内置引擎用同一个判断（StarlingActivity.sharedFolder）：没有「所有文件访问」
    // 权限时它会返回 null，引擎自己退回应用私有目录，我们也要退回同一处。
    QJniEnvironment env;
    QJniObject context = activityContext();
    if (context.isValid()) {
        QJniObject folder = QJniObject::callStaticObjectMethod(
            "io/github/juanluci/starling/StarlingActivity",
            "sharedFolder",
            "(Landroid/content/Context;)Ljava/lang/String;",
            context.object<jobject>());
        if (env->ExceptionCheck()) {
            env->ExceptionClear();
        } else {
            // Java 方法正常返回：null 就是没有共享存储权限，和内置引擎一样退回私有目录。
            return folder.isValid() ? folder.toString() : QString();
        }
    }

    // 极少数情况下 Java 侧还没就绪：照引擎的默认规则自己拼 /sdcard/Starling。
    QJniObject dir = QJniObject::callStaticObjectMethod(
        "android/os/Environment", "getExternalStorageDirectory", "()Ljava/io/File;");
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        return {};
    }
    if (!dir.isValid())
        return {};
    QJniObject path = dir.callObjectMethod("getAbsolutePath", "()Ljava/lang/String;");
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        return {};
    }
    const QString root = path.isValid() ? path.toString() : QString();
    return root.isEmpty() ? QString() : root + QStringLiteral("/Starling");
}

QString privateFilesDir()
{
    QJniObject context = activityContext();
    if (!context.isValid())
        return {};
    QJniEnvironment env;
    QJniObject files = context.callObjectMethod("getFilesDir", "()Ljava/io/File;");
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        return {};
    }
    if (!files.isValid())
        return {};
    QJniObject path = files.callObjectMethod("getAbsolutePath", "()Ljava/lang/String;");
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        return {};
    }
    return path.isValid() ? path.toString() : QString();
}

#else

QString currentPackageName() { return {}; }
QString sharedStarlingDir() { return {}; }
QString privateFilesDir() { return {}; }

#endif // Q_OS_ANDROID

QString launcherConfigPath()
{
    const QString folder = gameFolder();
    return folder.isEmpty() ? QString() : folder + QStringLiteral("/android-launcher.json");
}

QJsonObject readLauncherConfig()
{
    const QString path = launcherConfigPath();
    if (path.isEmpty())
        return {};
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    return document.isObject() ? document.object() : QJsonObject();
}

bool writeLauncherConfig(const QJsonObject &config, QString *error)
{
    const QString path = launcherConfigPath();
    if (path.isEmpty()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "找不到内置 Rust 版的数据目录。");
        return false;
    }
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "无法保存 Rust 版配置：%1").arg(file.errorString());
        return false;
    }
    file.write(QJsonDocument(config).toJson(QJsonDocument::Indented));
    if (!file.commit()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "无法保存 Rust 版配置：%1").arg(file.errorString());
        return false;
    }
    return true;
}

QString profileRoot()
{
    const QString folder = gameFolder();
    return folder.isEmpty() ? QString() : folder + QStringLiteral("/profiles");
}

QString profileDirInternal(quint32 id)
{
    const QString folder = gameFolder();
    if (folder.isEmpty())
        return {};
    if (id == 0)
        return folder;
    return profileRoot() + QStringLiteral("/profile-") + QString::number(id);
}

QString accountsDirPath()
{
    const QString folder = privateFolder();
    return folder.isEmpty() ? QString() : folder + QStringLiteral("/accounts");
}

QString accountsFilePath()
{
    const QString dir = accountsDirPath();
    return dir.isEmpty() ? QString() : dir + QStringLiteral("/accounts.json");
}

QJsonObject readAccountsFile()
{
    QFile file(accountsFilePath());
    if (!file.open(QIODevice::ReadOnly))
        return {};
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    return document.isObject() ? document.object() : QJsonObject();
}

bool writeAccountsFile(const QJsonObject &accounts, QString *error)
{
    const QString path = accountsFilePath();
    if (path.isEmpty()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "找不到 Rust 版的账号目录。");
        return false;
    }
    if (!QDir().mkpath(accountsDirPath())) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "无法创建 Rust 版账号目录。");
        return false;
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)
        || file.write(QJsonDocument(accounts).toJson(QJsonDocument::Indented) + "\n") < 0
        || !file.commit()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "无法保存 Rust 版账号：%1").arg(file.errorString());
        return false;
    }
    return true;
}

QString accountKeyFor(const QString &provider, const QString &uuid)
{
    return provider == QStringLiteral("ely") ? QStringLiteral("ely") + uuid : uuid;
}

bool isOfflineNameValid(const QString &name)
{
    if (name.isEmpty() || name.size() > 16)
        return false;
    for (const QChar ch : name) {
        if (!(ch.isLetterOrNumber() && ch.unicode() < 128) && ch != QLatin1Char('_'))
            return false;
    }
    return true;
}

bool isSkinIdValid(const QString &id)
{
    if (id.size() != 64)
        return false;
    for (const QChar ch : id) {
        const ushort c = ch.unicode();
        const bool hex = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f')
                         || (c >= 'A' && c <= 'F');
        if (!hex)
            return false;
    }
    return true;
}

QString wardrobeDirPath()
{
    const QString folder = gameFolder();
    return folder.isEmpty() ? QString() : folder + QStringLiteral("/wardrobe");
}

QString wardrobeIndexPath()
{
    const QString dir = wardrobeDirPath();
    return dir.isEmpty() ? QString() : dir + QStringLiteral("/wardrobe.json");
}

bool readWardrobe(QJsonObject *out, QString *error)
{
    const QString path = wardrobeIndexPath();
    if (path.isEmpty()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "找不到本地衣柜目录。");
        return false;
    }
    if (!QFileInfo::exists(path)) {
        QJsonObject fresh;
        fresh.insert(QStringLiteral("schema"), 1);
        fresh.insert(QStringLiteral("entries"), QJsonArray());
        fresh.insert(QStringLiteral("selections"), QJsonObject());
        *out = fresh;
        return true;
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "打不开本地皮肤索引。");
        return false;
    }
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "本地皮肤索引已损坏，暂时不能修改。");
        return false;
    }
    QJsonObject value = document.object();
    if (value.value(QStringLiteral("schema")).toInt(0) != 1) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "这个本地皮肤索引需要更新的方块盒子。");
        return false;
    }
    if (!value.value(QStringLiteral("entries")).isArray())
        value.insert(QStringLiteral("entries"), QJsonArray());
    if (!value.value(QStringLiteral("selections")).isObject())
        value.insert(QStringLiteral("selections"), QJsonObject());
    *out = value;
    return true;
}

bool writeWardrobe(const QJsonObject &wardrobe, QString *error)
{
    const QString path = wardrobeIndexPath();
    if (path.isEmpty() || !QDir().mkpath(wardrobeDirPath())) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "无法创建本地衣柜目录。");
        return false;
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)
        || file.write(QJsonDocument(wardrobe).toJson(QJsonDocument::Indented) + "\n") < 0
        || !file.commit()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "无法保存本地皮肤索引：%1").arg(file.errorString());
        return false;
    }
    return true;
}

QVector<quint32> profileIds(const QJsonObject &config)
{
    QVector<quint32> ids;
    ids.append(0);
    const quint32 active = static_cast<quint32>(
        std::max(0, config.value(QStringLiteral("profile")).toInt(0)));
    ids.append(active);
    const QDir dir(profileRoot());
    if (dir.exists()) {
        const QStringList entries = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QString &entry : entries) {
            if (!entry.startsWith(QStringLiteral("profile-")))
                continue;
            bool ok = false;
            const uint id = entry.mid(8).toUInt(&ok);
            if (ok)
                ids.append(id);
        }
    }
    std::sort(ids.begin(), ids.end());
    ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
    return ids;
}

bool startEmbeddedRust(QString *error)
{
    if (!isAndroidRuntime()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "内置 Rust 版只能在安卓设备上启动。");
        return false;
    }

#ifdef Q_OS_ANDROID
    // Starling/Sunrise 的 Android 游戏本体要求 Android 8.0（API 26）及以上。
    if (QNativeInterface::QAndroidApplication::sdkVersion() < 26) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "Rust 版需要 Android 8.0 及以上；当前系统的版本太低，"
                                     "Java 版仍然可以继续使用。");
        return false;
    }
#endif

    if (!AndroidBridge::launchEmbeddedRust()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "启动内置 Rust 版失败：系统拒绝打开内置的 Rust 版。");
        return false;
    }
    return true;
}

} // namespace

bool isAndroidRuntime()
{
#ifdef Q_OS_ANDROID
    return true;
#else
    return false;
#endif
}

QStringList knownPackageIds()
{
    // 兼容旧调用；现在 Rust 版本体已经内置在方块盒子里，不再检测独立应用。
    return {QStringLiteral("io.github.juanluci.starling"),
            QStringLiteral("dev.starling.android"),
            QStringLiteral("com.starling.android"),
            QStringLiteral("io.github.starling.android"),
            QStringLiteral("dev.horizon.android"),
            QStringLiteral("dev.horizon.android.dev")};
}

InstalledInfo installed()
{
    InstalledInfo info;
    if (!isAndroidRuntime())
        return info;

    // 原生引擎与游戏本体已随方块盒子 APK 一起安装，所以永远视为已安装。
    info.installed = true;
    info.packageId = currentPackageName();
    info.versionName = kEngineVersion;
    return info;
}

QString deviceAbi()
{
    const QString arch = QSysInfo::currentCpuArchitecture().toLower();
    if (arch.contains(QStringLiteral("arm64")) || arch.contains(QStringLiteral("aarch64")))
        return QStringLiteral("arm64-v8a");
    if (arch.startsWith(QStringLiteral("arm")))
        return QStringLiteral("armeabi-v7a");
    if (arch.contains(QStringLiteral("x86_64")) || arch.contains(QStringLiteral("x64")))
        return QStringLiteral("x86_64");
    if (arch.contains(QStringLiteral("x86")) || arch.contains(QStringLiteral("i386"))
        || arch.contains(QStringLiteral("i686")))
        return QStringLiteral("x86");
    return arch;
}

QString releasesPageUrl()
{
    return QStringLiteral("https://github.com/starling-client/starling/releases");
}

QString downloadDir()
{
    if (isAndroidRuntime())
        return gameFolder();
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
           + QStringLiteral("/horizon-android");
}

QString gameFolder()
{
    if (!isAndroidRuntime())
        return {};

    const QString shared = sharedStarlingDir();
    if (!shared.isEmpty() && QDir().mkpath(shared)) {
        // 引擎会自己探测共享目录是否可写；这里先探一次，避免给它一个只读目录。
        QFile probe(shared + QStringLiteral("/.blockbox-probe"));
        if (probe.open(QIODevice::WriteOnly)) {
            probe.close();
            probe.remove();
            return shared;
        }
    }
    return privateFolder();
}

QString privateFolder()
{
    if (!isAndroidRuntime())
        return {};
    const QString files = privateFilesDir();
    if (!files.isEmpty())
        return files;
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
           + QStringLiteral("/Starling");
}

bool resourcesReady()
{
    if (!isAndroidRuntime())
        return false;
    return QFileInfo::exists(privateFolder()
                             + QStringLiteral("/resources/sunrise-resources.json"));
}

QString profileDir(quint32 id)
{
    return profileDirInternal(id);
}

QVector<ProfileInfo> profiles()
{
    QVector<ProfileInfo> result;
    if (!isAndroidRuntime())
        return result;

    const QJsonObject config = readLauncherConfig();
    const quint32 active = activeProfileId();
    const QVector<quint32> ids = profileIds(config);
    for (quint32 id : ids) {
        ProfileInfo info;
        info.id = id;
        info.name = QStringLiteral("Profile %1").arg(id + 1);
        info.dir = profileDirInternal(id);
        info.active = id == active;
        result.append(info);
    }
    return result;
}

quint32 activeProfileId()
{
    if (!isAndroidRuntime())
        return 0;
    const QJsonObject config = readLauncherConfig();
    const int id = config.value(QStringLiteral("profile")).toInt(0);
    return id > 0 ? static_cast<quint32>(id) : 0;
}

bool selectProfile(quint32 id, QString *error)
{
    if (!isAndroidRuntime()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "只有安卓端有内置 Rust 版配置。");
        return false;
    }

    QJsonObject config = readLauncherConfig();
    config.insert(QStringLiteral("profile"), static_cast<int>(id));
    return writeLauncherConfig(config, error);
}

bool createProfile(quint32 *newId, QString *error)
{
    if (!isAndroidRuntime()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "只有安卓端有内置 Rust 版配置。");
        return false;
    }

    const QJsonObject config = readLauncherConfig();
    const QVector<quint32> ids = profileIds(config);
    const quint32 next = ids.isEmpty() ? 1 : ids.last() + 1;
    if (next == 0) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "配置数量已经用完，无法继续创建。");
        return false;
    }

    QJsonObject updated = config;
    updated.insert(QStringLiteral("profile"), static_cast<int>(next));
    // 新建就落一个空目录：否则切回别的配置后，这个还没启动过的配置会从列表里消失。
    if (!QDir().mkpath(profileDirInternal(next))) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "无法创建配置目录：%1")
                         .arg(profileDirInternal(next));
        return false;
    }
    if (!writeLauncherConfig(updated, error))
        return false;
    if (newId)
        *newId = next;
    return true;
}

bool deleteProfile(quint32 id, QString *error)
{
    if (!isAndroidRuntime()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "只有安卓端有内置 Rust 版配置。");
        return false;
    }
    if (id == 0) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "默认配置不能删除。");
        return false;
    }

    const QString dir = profileDirInternal(id);
    if (dir.isEmpty()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "找不到要删除的配置目录。");
        return false;
    }
    if (QDir(dir).exists() && !QDir(dir).removeRecursively()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "删除配置目录失败：%1").arg(dir);
        return false;
    }

    if (activeProfileId() == id) {
        QJsonObject config = readLauncherConfig();
        config.insert(QStringLiteral("profile"), 0);
        if (!writeLauncherConfig(config, error))
            return false;
    }
    return true;
}

bool launchProfile(quint32 id, QString *error)
{
    if (!isAndroidRuntime()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "内置 Rust 版只能在安卓设备上启动。");
        return false;
    }
    if (!resourcesReady()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "Rust 版的 26.3 资源还没准备好，先在启动器里完成准备。");
        return false;
    }

    QJsonObject config = readLauncherConfig();
    config.insert(QStringLiteral("profile"), static_cast<int>(id));
    config.insert(QStringLiteral("open_directly"), true);
    if (!writeLauncherConfig(config, error))
        return false;

    // 直接启动前清掉可能残留的启动 / 回启动器标记，避免引擎仍按旧选择走。
    const QString privateHome = privateFolder();
    if (!privateHome.isEmpty()) {
        QFile::remove(privateHome + QStringLiteral("/launcher-play"));
        QFile::remove(privateHome + QStringLiteral("/launcher-open"));
    }
    return startEmbeddedRust(error);
}

bool prepareResources(QString *error)
{
    if (!isAndroidRuntime()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "内置 Rust 版只能在安卓设备上启动。");
        return false;
    }
    if (resourcesReady()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "26.3 资源已经准备好了，直接启动游戏即可。");
        return false;
    }
    const QString privateHome = privateFolder();
    if (privateHome.isEmpty()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "找不到内置引擎的数据目录。");
        return false;
    }

    QJsonObject config = readLauncherConfig();
    config.insert(QStringLiteral("profile"), static_cast<int>(activeProfileId()));
    if (!writeLauncherConfig(config, error))
        return false;

    // 让引擎把这次启动当作 Play：直接进入游戏进程，游戏自己会打开 26.3 安装 / 准备界面。
    // 不能留下 launcher-open，否则引擎会优先回到启动器并清掉 play 标记。
    QFile::remove(privateHome + QStringLiteral("/launcher-open"));
    QSaveFile play(privateHome + QStringLiteral("/launcher-play"));
    if (!play.open(QIODevice::WriteOnly) || !play.commit()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "无法写入资源准备的启动标记。");
        return false;
    }
    return startEmbeddedRust(error);
}

QString currentWardrobeAccountKey()
{
    if (!isAndroidRuntime())
        return {};
    const QJsonObject root = readAccountsFile();
    const QString selected = root.value(QStringLiteral("selected")).toString();
    if (!selected.isEmpty()) {
        const QJsonArray accounts = root.value(QStringLiteral("accounts")).toArray();
        for (const QJsonValue &value : accounts) {
            const QJsonObject account = value.toObject();
            const QString provider = account.value(QStringLiteral("provider"))
                                         .toString(QStringLiteral("microsoft"));
            const QString uuid = account.value(QStringLiteral("uuid")).toString();
            if (accountKeyFor(provider, uuid) == selected)
                return selected;
        }
    }

    const QString offlineSelected = root.value(QStringLiteral("offline_selected")).toString();
    if (!offlineSelected.isEmpty()) {
        const QJsonArray offline = root.value(QStringLiteral("offline")).toArray();
        for (const QJsonValue &value : offline) {
            if (value.toString() == offlineSelected)
                return QStringLiteral("offline:") + offlineSelected.toLower();
        }
    }
    return {};
}

QString localSkinImagePath(const QString &id)
{
    if (!isAndroidRuntime() || !isSkinIdValid(id))
        return {};
    const QString dir = wardrobeDirPath();
    return dir.isEmpty() ? QString()
                         : dir + QStringLiteral("/images/") + id + QStringLiteral(".png");
}

QString localSkinImagePathForAccount(const QString &accountKey)
{
    if (!isAndroidRuntime())
        return {};
    QString key = accountKey;
    if (key.startsWith(QStringLiteral("offline:")))
        key = QStringLiteral("offline:") + key.mid(8).toLower();
    QJsonObject wardrobe;
    if (!readWardrobe(&wardrobe, nullptr))
        return {};
    const QJsonObject selection = wardrobe.value(QStringLiteral("selections"))
                                      .toObject().value(key).toObject();
    const QString id = selection.value(QStringLiteral("skin")).toString();
    if (!isSkinIdValid(id))
        return {};
    return localSkinImagePath(id);
}

QVector<LocalSkinInfo> localSkins()
{
    QVector<LocalSkinInfo> result;
    if (!isAndroidRuntime())
        return result;
    QJsonObject wardrobe;
    if (!readWardrobe(&wardrobe, nullptr))
        return result;
    const QJsonArray entries = wardrobe.value(QStringLiteral("entries")).toArray();
    for (const QJsonValue &value : entries) {
        const QJsonObject entry = value.toObject();
        if (entry.value(QStringLiteral("kind")).toString() != QStringLiteral("skin"))
            continue;
        const QString id = entry.value(QStringLiteral("id")).toString();
        if (!isSkinIdValid(id))
            continue;
        LocalSkinInfo info;
        info.id = id;
        info.title = entry.value(QStringLiteral("title")).toString();
        result.append(info);
    }
    return result;
}

QString currentLocalSkinId()
{
    if (!isAndroidRuntime())
        return {};
    const QString key = currentWardrobeAccountKey();
    if (key.isEmpty())
        return {};
    QJsonObject wardrobe;
    if (!readWardrobe(&wardrobe, nullptr))
        return {};
    const QJsonObject selections = wardrobe.value(QStringLiteral("selections")).toObject();
    return selections.value(key).toObject().value(QStringLiteral("skin")).toString();
}

QString currentLocalSkinModel()
{
    if (!isAndroidRuntime())
        return {};
    const QString key = currentWardrobeAccountKey();
    if (key.isEmpty())
        return {};
    QJsonObject wardrobe;
    if (!readWardrobe(&wardrobe, nullptr))
        return {};
    const QJsonObject selections = wardrobe.value(QStringLiteral("selections")).toObject();
    const QString model = selections.value(key).toObject()
                              .value(QStringLiteral("model")).toString();
    return model == QStringLiteral("slim") ? model : QStringLiteral("classic");
}

bool importLocalSkin(const QString &filePath, const QString &title, QString *error)
{
    if (!isAndroidRuntime()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "只有安卓端有内置 Rust 版皮肤。");
        return false;
    }
    if (!QFileInfo::exists(filePath) || QFileInfo(filePath).size() > (1024 * 1024)) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "皮肤必须是最多 1 MiB 的 PNG 文件。");
        return false;
    }

    QImageReader reader(filePath, "png");
    reader.setDecideFormatFromContent(true);
    const QImage image = reader.read();
    if (image.isNull()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "这张图片不是可用的 PNG 皮肤。");
        return false;
    }
    const bool sizeOk = (image.width() == 64 && image.height() == 64)
                        || (image.width() == 64 && image.height() == 32);
    if (!sizeOk) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "皮肤图片必须是 64×64（或旧的 64×32）像素。");
        return false;
    }

    QByteArray png;
    QBuffer buffer(&png);
    if (!buffer.open(QIODevice::WriteOnly) || !image.save(&buffer, "PNG")
        || png.isEmpty() || png.size() > (1024 * 1024)) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "无法把这张图片保存为 PNG 皮肤。");
        return false;
    }
    const QString id = QString::fromLatin1(
        QCryptographicHash::hash(png, QCryptographicHash::Sha256).toHex());

    QJsonObject wardrobe;
    if (!readWardrobe(&wardrobe, error))
        return false;
    QJsonArray entries = wardrobe.value(QStringLiteral("entries")).toArray();
    bool exists = false;
    for (const QJsonValue &value : entries) {
        const QJsonObject entry = value.toObject();
        if (entry.value(QStringLiteral("id")).toString() == id
            && entry.value(QStringLiteral("kind")).toString() == QStringLiteral("skin")) {
            exists = true;
            break;
        }
    }
    if (!exists) {
        QString cleanTitle;
        for (const QChar ch : title.trimmed()) {
            const ushort code = ch.unicode();
            if (code >= 0x20 && code != 0x7f)
                cleanTitle.append(ch);
            if (cleanTitle.size() >= 48)
                break;
        }
        if (cleanTitle.isEmpty())
            cleanTitle = QFileInfo(filePath).completeBaseName().left(48);
        if (cleanTitle.isEmpty())
            cleanTitle = QStringLiteral("Skin");
        QJsonObject entry;
        entry.insert(QStringLiteral("id"), id);
        entry.insert(QStringLiteral("title"), cleanTitle);
        entry.insert(QStringLiteral("kind"), QStringLiteral("skin"));
        entries.append(entry);
        wardrobe.insert(QStringLiteral("entries"), entries);
    }

    const QString imagePath = localSkinImagePath(id);
    if (imagePath.isEmpty() || !QDir().mkpath(QFileInfo(imagePath).absolutePath())) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "无法创建皮肤图片目录。");
        return false;
    }
    QSaveFile imageFile(imagePath);
    if (!imageFile.open(QIODevice::WriteOnly) || imageFile.write(png) != png.size()
        || !imageFile.commit()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "无法保存皮肤图片。");
        return false;
    }
    return writeWardrobe(wardrobe, error);
}

bool selectLocalSkin(const QString &id, const QString &model, QString *error)
{
    if (!isAndroidRuntime()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "只有安卓端有内置 Rust 版皮肤。");
        return false;
    }
    if (!isSkinIdValid(id)) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "这张本地皮肤标识无效。");
        return false;
    }
    const QString cleanModel = model == QStringLiteral("slim") ? model : QStringLiteral("classic");
    const QString key = currentWardrobeAccountKey();
    if (key.isEmpty()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "先在账号页选择一个角色，再设置它穿的皮肤。");
        return false;
    }

    QJsonObject wardrobe;
    if (!readWardrobe(&wardrobe, error))
        return false;
    const QJsonArray entries = wardrobe.value(QStringLiteral("entries")).toArray();
    bool found = false;
    for (const QJsonValue &value : entries) {
        const QJsonObject entry = value.toObject();
        if (entry.value(QStringLiteral("kind")).toString() == QStringLiteral("skin")
            && entry.value(QStringLiteral("id")).toString() == id) {
            found = true;
            break;
        }
    }
    if (!found) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "本地衣柜里找不到这张皮肤。");
        return false;
    }

    QJsonObject selections = wardrobe.value(QStringLiteral("selections")).toObject();
    QJsonObject selection = selections.value(key).toObject();
    selection.insert(QStringLiteral("skin"), id);
    selection.insert(QStringLiteral("model"), cleanModel);
    if (!selection.contains(QStringLiteral("cape")))
        selection.insert(QStringLiteral("cape"), QJsonValue(QJsonValue::Null));
    if (!selection.contains(QStringLiteral("hide_cape")))
        selection.insert(QStringLiteral("hide_cape"), false);
    selections.insert(key, selection);
    wardrobe.insert(QStringLiteral("selections"), selections);
    return writeWardrobe(wardrobe, error);
}

bool saveStarlingAccount(const QJsonObject &account, const QJsonObject &secrets, QString *error)
{
    if (!isAndroidRuntime()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "只有安卓端有内置 Rust 版账号。");
        return false;
    }

    QJsonObject cleanAccount = account;
    const QString provider = account.value(QStringLiteral("provider"))
                                 .toString(QStringLiteral("microsoft"));
    const QString uuid = account.value(QStringLiteral("uuid")).toString().toLower();
    const QString name = account.value(QStringLiteral("name")).toString().trimmed();
    if ((provider != QStringLiteral("microsoft") && provider != QStringLiteral("ely"))
        || uuid.size() != 32 || name.isEmpty()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "账号返回的信息不完整，暂时不能保存。");
        return false;
    }
    for (const QChar ch : uuid) {
        const ushort c = ch.unicode();
        const bool hex = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
        if (!hex) {
            if (error)
                *error = QCoreApplication::translate(
                    "HorizonAndroidApp", "账号 UUID 格式不正确。");
            return false;
        }
    }
    cleanAccount.insert(QStringLiteral("provider"), provider);
    cleanAccount.insert(QStringLiteral("uuid"), uuid);
    cleanAccount.insert(QStringLiteral("name"), name);
    const QString key = accountKeyFor(provider, uuid);
    if (key.isEmpty()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "账号标识无效。");
        return false;
    }

    QJsonObject cleanSecrets = secrets;
    cleanSecrets.insert(QStringLiteral("provider"), provider);
    if (cleanSecrets.value(QStringLiteral("refresh_token")).toString().isEmpty()
        || cleanSecrets.value(QStringLiteral("minecraft_token")).toString().isEmpty()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "登录没有拿到完整的令牌，请重试。");
        return false;
    }

    QByteArray sealed;
#ifdef Q_OS_ANDROID
    const QByteArray plain = QJsonDocument(cleanSecrets).toJson(QJsonDocument::Compact);
    QJniEnvironment env;
    QJniObject input = QJniObject::fromString(QString::fromLatin1(plain.toBase64()));
    QJniObject output = QJniObject::callStaticObjectMethod(
        "com/blockbox/launcher/StarlingSecretHelper", "sealBase64",
        "(Ljava/lang/String;)Ljava/lang/String;", input.object<jstring>());
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "系统密钥库拒绝了账号令牌，请重试。");
        return false;
    }
    if (!output.isValid()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "系统密钥库拒绝了账号令牌，请重试。");
        return false;
    }
    const QString encoded = output.toString();
    if (encoded.isEmpty()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "系统密钥库拒绝了账号令牌，请重试。");
        return false;
    }
    sealed = QByteArray::fromBase64(encoded.toLatin1());
#else
    Q_UNUSED(cleanSecrets)
#endif
    if (sealed.isEmpty()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "系统密钥库拒绝了账号令牌，请重试。");
        return false;
    }

    const QString accountsDir = accountsDirPath();
    if (accountsDir.isEmpty() || !QDir().mkpath(accountsDir)) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "无法创建账号目录。");
        return false;
    }
    QSaveFile secretFile(accountsDir + QLatin1Char('/') + key + QStringLiteral(".sealed"));
    if (!secretFile.open(QIODevice::WriteOnly) || secretFile.write(sealed) != sealed.size()
        || !secretFile.commit()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "无法保存账号令牌。");
        return false;
    }

    QJsonObject root = readAccountsFile();
    QJsonArray accounts = root.value(QStringLiteral("accounts")).toArray();
    bool replaced = false;
    for (int i = 0; i < accounts.size(); ++i) {
        const QJsonObject candidate = accounts.at(i).toObject();
        const QString candidateProvider = candidate.value(QStringLiteral("provider"))
                                              .toString(QStringLiteral("microsoft"));
        const QString candidateUuid = candidate.value(QStringLiteral("uuid")).toString();
        if (accountKeyFor(candidateProvider, candidateUuid) == key) {
            accounts.replace(i, cleanAccount);
            replaced = true;
            break;
        }
    }
    if (!replaced)
        accounts.append(cleanAccount);
    root.insert(QStringLiteral("accounts"), accounts);
    root.insert(QStringLiteral("selected"), key);
    root.insert(QStringLiteral("offline_selected"), QJsonValue(QJsonValue::Null));
    return writeAccountsFile(root, error);
}

QJsonObject launcherSettings()
{
    if (!isAndroidRuntime())
        return {};
    return readLauncherConfig();
}

bool updateLauncherSettings(const QJsonObject &values, QString *error)
{
    if (!isAndroidRuntime()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "只有安卓端有内置 Rust 版设置。");
        return false;
    }
    QJsonObject config = readLauncherConfig();
    for (auto it = values.constBegin(); it != values.constEnd(); ++it)
        config.insert(it.key(), it.value());
    return writeLauncherConfig(config, error);
}

QVector<AccountInfo> starlingAccounts()
{
    QVector<AccountInfo> result;
    if (!isAndroidRuntime())
        return result;

    const QJsonObject root = readAccountsFile();
    const QString selected = root.value(QStringLiteral("selected")).toString();
    const QString offlineSelected = root.value(QStringLiteral("offline_selected")).toString();

    bool onlineSelected = false;
    const QJsonArray accounts = root.value(QStringLiteral("accounts")).toArray();
    for (const QJsonValue &value : accounts) {
        const QJsonObject account = value.toObject();
        const QString provider = account.value(QStringLiteral("provider"))
                                     .toString(QStringLiteral("microsoft"));
        const QString uuid = account.value(QStringLiteral("uuid")).toString();
        const QString name = account.value(QStringLiteral("name")).toString();
        if (uuid.isEmpty() && name.isEmpty())
            continue;
        AccountInfo info;
        info.key = accountKeyFor(provider, uuid);
        info.name = name;
        info.provider = provider;
        info.uuid = uuid;
        info.offline = false;
        info.selected = !selected.isEmpty() && selected == info.key;
        const QJsonArray skin = account.value(QStringLiteral("skin")).toArray();
        if (skin.size() >= 2) {
            info.skinUrl = skin.at(0).toString();
            info.skinModel = skin.at(1).toString().toLower();
        }
        if (info.selected)
            onlineSelected = true;
        result.append(info);
    }

    const QJsonArray offline = root.value(QStringLiteral("offline")).toArray();
    QSet<QString> seen;
    for (const QJsonValue &value : offline) {
        const QString name = value.toString();
        if (name.isEmpty() || seen.contains(name))
            continue;
        seen.insert(name);
        AccountInfo info;
        info.key = QStringLiteral("offline:") + name;
        info.name = name;
        info.provider = QStringLiteral("offline");
        info.offline = true;
        info.selected = !onlineSelected && !offlineSelected.isEmpty()
                        && offlineSelected == name;
        result.append(info);
    }
    return result;
}

QJsonObject currentStarlingAccount()
{
    if (!isAndroidRuntime())
        return {};
    const QJsonObject root = readAccountsFile();
    const QString selected = root.value(QStringLiteral("selected")).toString();
    if (selected.isEmpty())
        return {};
    const QJsonArray accounts = root.value(QStringLiteral("accounts")).toArray();
    for (const QJsonValue &value : accounts) {
        const QJsonObject account = value.toObject();
        const QString provider = account.value(QStringLiteral("provider"))
                                     .toString(QStringLiteral("microsoft"));
        const QString uuid = account.value(QStringLiteral("uuid")).toString();
        if (!accountKeyFor(provider, uuid).isEmpty() && accountKeyFor(provider, uuid) == selected) {
            QJsonObject normalized = account;
            normalized.insert(QStringLiteral("provider"), provider);
            return normalized;
        }
    }
    return {};
}

bool readStarlingSecrets(const QString &key, QJsonObject *secrets, QString *error)
{
    if (secrets)
        *secrets = QJsonObject();
    if (!isAndroidRuntime()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "只有安卓端有内置 Rust 版账号。");
        return false;
    }
    if (key.isEmpty()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "找不到账号标识。");
        return false;
    }
    for (const QChar ch : key) {
        const ushort c = ch.unicode();
        const bool alnum = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z')
                           || (c >= 'a' && c <= 'z');
        if (!alnum) {
            if (error)
                *error = QCoreApplication::translate(
                    "HorizonAndroidApp", "账号标识无效。");
            return false;
        }
    }
    const QString path =
        accountsDirPath() + QLatin1Char('/') + key + QStringLiteral(".sealed");
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || file.size() > (1024 * 1024)) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "这个账号还没有可用的登录令牌，请重新登录。");
        return false;
    }
    const QByteArray sealed = file.readAll();

    QByteArray plain;
#ifdef Q_OS_ANDROID
    QJniEnvironment env;
    QJniObject input = QJniObject::fromString(QString::fromLatin1(sealed.toBase64()));
    QJniObject output = QJniObject::callStaticObjectMethod(
        "com/blockbox/launcher/StarlingSecretHelper", "openBase64",
        "(Ljava/lang/String;)Ljava/lang/String;", input.object<jstring>());
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "无法读取这个账号的登录令牌，请重新登录。");
        return false;
    }
    if (output.isValid()) {
        const QString encoded = output.toString();
        if (!encoded.isEmpty())
            plain = QByteArray::fromBase64(encoded.toLatin1());
    }
#else
    Q_UNUSED(sealed)
#endif
    if (plain.isEmpty()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "无法读取这个账号的登录令牌，请重新登录。");
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(plain, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "这个账号的登录令牌已损坏，请重新登录。");
        return false;
    }
    if (secrets)
        *secrets = document.object();
    return true;
}

bool updateStarlingAccountInfo(const QJsonObject &account, QString *error)
{
    if (!isAndroidRuntime()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "只有安卓端有内置 Rust 版账号。");
        return false;
    }
    QJsonObject clean = account;
    const QString provider = account.value(QStringLiteral("provider"))
                                 .toString(QStringLiteral("microsoft"));
    const QString uuid = account.value(QStringLiteral("uuid")).toString().toLower();
    const QString name = account.value(QStringLiteral("name")).toString().trimmed();
    if ((provider != QStringLiteral("microsoft") && provider != QStringLiteral("ely"))
        || uuid.size() != 32 || name.isEmpty()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "账号资料不完整，无法保存。");
        return false;
    }
    for (const QChar ch : uuid) {
        const ushort c = ch.unicode();
        const bool hex = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
        if (!hex) {
            if (error)
                *error = QCoreApplication::translate(
                    "HorizonAndroidApp", "账号 UUID 格式不正确。");
            return false;
        }
    }
    clean.insert(QStringLiteral("provider"), provider);
    clean.insert(QStringLiteral("uuid"), uuid);
    clean.insert(QStringLiteral("name"), name);

    const QString key = accountKeyFor(provider, uuid);
    QJsonObject root = readAccountsFile();
    QJsonArray accounts = root.value(QStringLiteral("accounts")).toArray();
    bool found = false;
    for (int i = 0; i < accounts.size(); ++i) {
        const QJsonObject candidate = accounts.at(i).toObject();
        const QString candidateProvider = candidate.value(QStringLiteral("provider"))
                                              .toString(QStringLiteral("microsoft"));
        const QString candidateUuid = candidate.value(QStringLiteral("uuid")).toString();
        if (accountKeyFor(candidateProvider, candidateUuid) == key) {
            accounts.replace(i, clean);
            found = true;
            break;
        }
    }
    if (!found) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "账号列表里找不到这个角色，无法保存外观。");
        return false;
    }
    root.insert(QStringLiteral("accounts"), accounts);
    return writeAccountsFile(root, error);
}

bool selectStarlingAccount(const QString &key, QString *error)
{
    if (!isAndroidRuntime()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "只有安卓端有内置 Rust 版账号。");
        return false;
    }

    QJsonObject root = readAccountsFile();
    if (key.startsWith(QStringLiteral("offline:"))) {
        const QString name = key.mid(8);
        const QJsonArray offline = root.value(QStringLiteral("offline")).toArray();
        bool found = false;
        for (const QJsonValue &value : offline) {
            if (value.toString() == name) {
                found = true;
                break;
            }
        }
        if (!found) {
            if (error)
                *error = QCoreApplication::translate(
                    "HorizonAndroidApp", "找不到这个离线账号。");
            return false;
        }
        root.insert(QStringLiteral("selected"), QJsonValue(QJsonValue::Null));
        root.insert(QStringLiteral("offline_selected"), name);
        return writeAccountsFile(root, error);
    }

    bool found = false;
    const QJsonArray accounts = root.value(QStringLiteral("accounts")).toArray();
    for (const QJsonValue &value : accounts) {
        const QJsonObject account = value.toObject();
        const QString provider = account.value(QStringLiteral("provider"))
                                     .toString(QStringLiteral("microsoft"));
        const QString uuid = account.value(QStringLiteral("uuid")).toString();
        if (accountKeyFor(provider, uuid) == key) {
            found = true;
            break;
        }
    }
    if (!found) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "找不到这个 Rust 版账号。");
        return false;
    }
    root.insert(QStringLiteral("selected"), key);
    root.insert(QStringLiteral("offline_selected"), QJsonValue(QJsonValue::Null));
    return writeAccountsFile(root, error);
}

bool addStarlingOfflineAccount(const QString &name, QString *error)
{
    if (!isAndroidRuntime()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "只有安卓端有内置 Rust 版账号。");
        return false;
    }
    const QString clean = name.trimmed();
    if (!isOfflineNameValid(clean)) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "离线名字只能是 1-16 位字母、数字和下划线。");
        return false;
    }

    QJsonObject root = readAccountsFile();
    QJsonArray offline = root.value(QStringLiteral("offline")).toArray();
    bool exists = false;
    for (const QJsonValue &value : offline) {
        if (value.toString() == clean) {
            exists = true;
            break;
        }
    }
    if (!exists)
        offline.append(clean);
    root.insert(QStringLiteral("offline"), offline);
    root.insert(QStringLiteral("offline_selected"), clean);
    root.insert(QStringLiteral("selected"), QJsonValue(QJsonValue::Null));
    return writeAccountsFile(root, error);
}

bool removeStarlingOfflineAccount(const QString &name, QString *error)
{
    if (!isAndroidRuntime()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "只有安卓端有内置 Rust 版账号。");
        return false;
    }

    QJsonObject root = readAccountsFile();
    const QJsonArray offline = root.value(QStringLiteral("offline")).toArray();
    QJsonArray kept;
    bool removed = false;
    for (const QJsonValue &value : offline) {
        if (value.toString() == name) {
            removed = true;
            continue;
        }
        kept.append(value);
    }
    if (!removed) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "找不到这个离线账号。");
        return false;
    }
    root.insert(QStringLiteral("offline"), kept);
    if (root.value(QStringLiteral("offline_selected")).toString() == name)
        root.insert(QStringLiteral("offline_selected"), QJsonValue(QJsonValue::Null));
    return writeAccountsFile(root, error);
}

bool openLauncher(QString *error)
{
    if (!isAndroidRuntime()) {
        if (error)
            *error = QCoreApplication::translate(
                "HorizonAndroidApp", "内置 Rust 版只能在安卓设备上启动。");
        return false;
    }

    QJsonObject config = readLauncherConfig();
    if (config.value(QStringLiteral("open_directly")).toBool(false)) {
        config.insert(QStringLiteral("open_directly"), false);
        if (!writeLauncherConfig(config, error))
            return false;
    }
    // 打开启动器时不要继承上一次「直接进游戏」的 play 标记。
    const QString privateHome = privateFolder();
    if (!privateHome.isEmpty())
        QFile::remove(privateHome + QStringLiteral("/launcher-play"));
    return startEmbeddedRust(error);
}

// ───────────────────────────── 服务 ─────────────────────────────

Service *Service::instance()
{
    static Service *service = new Service(qApp);
    return service;
}

Service::Service(QObject *parent)
    : QObject(parent)
{
}

void Service::setError(const QString &message)
{
    m_error = message;
}

void Service::refresh()
{
    const InstalledInfo previousInstalled = m_installed;
    const ReleaseInfo previousLatest = m_latest;

    m_error.clear();
    if (isAndroidRuntime()) {
        m_installed = installed();
        ReleaseInfo release;
        release.valid = true;
        release.bundled = true;
        release.tag = kEngineVersion;
        release.apkAssetName.clear();
        release.apkSize = 0;
        m_latest = release;
    } else {
        m_installed = InstalledInfo();
        m_latest = ReleaseInfo();
    }

    const bool changed = previousInstalled.installed != m_installed.installed
                         || previousInstalled.packageId != m_installed.packageId
                         || previousInstalled.versionName != m_installed.versionName
                         || previousLatest.valid != m_latest.valid
                         || previousLatest.tag != m_latest.tag;
    if (changed)
        emit stateChanged();
}

void Service::fetchLatest(bool force)
{
    Q_UNUSED(force)
    // 不再查询网络：内置引擎的版本就是 latest()。
    refresh();
}

void Service::installLatest()
{
    QString error;
    if (launch(&error)) {
        setError(QString());
        emit installFinished(true, tr("已打开内置 Rust 版。"));
    } else {
        setError(error);
        emit installFinished(false, error);
    }
}

void Service::cancelInstall()
{
    // 兼容旧接口：内置后没有下载/复制可取消。
}

bool Service::launch(QString *error)
{
    return openLauncher(error);
}

} // namespace HorizonAndroidApp
