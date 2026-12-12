/**
 * @file   UniversalDrop.cpp
 * @brief  万能拖识别实现
 * @author BlockBox Team
 * @date   2026-11-28
 */
#include "UniversalDrop.h"

#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QMimeData>
#include <QUrl>

#include "utils/FileImportRouter.h"
#include "utils/QuickLaunchManager.h"
#include "utils/UpdateChecker.h"

#include "DropInspect.h"

namespace UniversalDrop {
namespace {

/** 本文件的翻译入口（命名空间里的自由函数没有 QObject::tr 可用） */
QString tr(const char *text)
{
    return QCoreApplication::translate("UniversalDrop", text);
}

/** 文本文件里有没有崩溃报告的特征（只看开头一段，避免大日志拖慢识别） */
bool looksLikeCrashReport(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return false;
    const QByteArray head = file.read(96 * 1024);
    file.close();
    if (head.isEmpty())
        return false;

    const QString text = QString::fromUtf8(head);
    return text.contains(QStringLiteral("---- Minecraft Crash Report ----"))
        || text.contains(QStringLiteral("Minecraft Crash Report"))
        || text.contains(QStringLiteral("A detailed walkthrough of the error"))
        || text.contains(QStringLiteral("java.lang.OutOfMemoryError"))
        || text.contains(QStringLiteral("Exception in thread"));
}

QString displayNameForPath(const QString &path)
{
    const QFileInfo fi(path);
    return fi.fileName().isEmpty() ? path : fi.fileName();
}

/** 读一个 JSON 对象，失败返回空对象 */
QJsonObject readJsonObject(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    const QByteArray data = file.readAll();
    file.close();

    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(data, &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject())
        return {};
    return doc.object();
}

/** 是不是 Minecraft 版本 JSON（版本目录里那份 <名字>.json） */
bool looksLikeVersionJson(const QString &path)
{
    const QJsonObject obj = readJsonObject(path);
    if (obj.isEmpty())
        return false;

    const QString id = obj.value(QStringLiteral("id")).toString().trimmed();
    if (id.isEmpty())
        return false;

    // 版本 JSON 至少要带这些字段之一；pack.mcmeta、指令包之类不会同时命中
    return obj.contains(QStringLiteral("libraries"))
        || obj.contains(QStringLiteral("mainClass"))
        || obj.contains(QStringLiteral("assetIndex"))
        || obj.contains(QStringLiteral("downloads"))
        || obj.contains(QStringLiteral("inheritsFrom"))
        || obj.contains(QStringLiteral("jar"));
}

QString versionIdFromJson(const QString &path)
{
    const QJsonObject obj = readJsonObject(path);
    QString id = obj.value(QStringLiteral("id")).toString().trimmed();
    if (id.isEmpty())
        id = QFileInfo(path).completeBaseName();
    return id;
}

bool looksLikeBlockboxZip(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return false;
    const QByteArray magic = file.read(2);
    file.close();
    return magic == QByteArrayLiteral("PK");
}

QStringList blockboxZipEntries(const QString &path)
{
    if (!looksLikeBlockboxZip(path))
        return {};
    return FileImportRouter::listZipEntries(path);
}

Item makeItem(Kind kind, const QString &location, const QString &name,
              const QString &note = QString(), bool isUrl = false)
{
    Item item;
    item.kind = kind;
    item.location = location;
    item.displayName = name.isEmpty() ? displayNameForPath(location) : name;
    item.note = note;
    item.isUrl = isUrl;
    return item;
}

const QStringList &directLinkSuffixes()
{
    static const QStringList suffixes = {
        QStringLiteral(".jar"),   QStringLiteral(".zip"),     QStringLiteral(".mrpack"),
        QStringLiteral(".blockbox"), QStringLiteral(".mcpack"), QStringLiteral(".mcaddon"),
        QStringLiteral(".mcworld"), QStringLiteral(".mctemplate"), QStringLiteral(".mcstructure"),
        QStringLiteral(".litematic"), QStringLiteral(".schematic"), QStringLiteral(".schem"),
    };
    return suffixes;
}

bool looksLikeAuthServerUrl(const QUrl &url)
{
    const QString path = url.path().toLower();
    const QString host = url.host().toLower();
    if (path.contains(QStringLiteral("yggdrasil"))
        || path.contains(QStringLiteral("authlib"))
        || path.contains(QStringLiteral("authserver")))
        return true;

    // 常见的皮肤站：只填域名也能认出是认证服务器
    static const QStringList knownHosts = {
        QStringLiteral("littleskin.cn"), QStringLiteral("mcskin.cn"),
        QStringLiteral("skin.prinzeugen.net"), QStringLiteral("ely.by"),
    };
    for (const QString &known : knownHosts) {
        if (host == known || host.endsWith(QLatin1Char('.') + known))
            return true;
    }
    return false;
}

Item classifyUrl(const QUrl &url, const QString &displayName = QString())
{
    Item item;
    item.isUrl = true;
    item.location = url.toString();
    item.displayName = displayName.isEmpty() ? url.fileName() : displayName;
    if (item.displayName.isEmpty())
        item.displayName = url.host();

    const QString scheme = url.scheme().toLower();
    const QString path = url.path().toLower();

    if (scheme == QLatin1String("blockbox")) {
        item.kind = Kind::ContentLink;
        item.note = QStringLiteral("方块盒子链接");
        return item;
    }

    if (looksLikeAuthServerUrl(url)) {
        item.kind = Kind::AuthServerLink;
        item.note = url.host();
        return item;
    }

    for (const QString &suffix : directLinkSuffixes()) {
        if (path.endsWith(suffix)) {
            item.kind = Kind::DirectLink;
            return item;
        }
    }

    item.kind = Kind::ContentLink;
    return item;
}

Item classifyBlockboxFile(const QString &path)
{
    // 插件 / 整合包都是 zip；先看文件头，避免对几十 MB 的整合包做全文件扫描
    if (looksLikeBlockboxZip(path)) {
        const QStringList entries = blockboxZipEntries(path);
        bool hasPluginManifest = false;
        for (const QString &entry : entries) {
            const QString lower = entry.toLower();
            if (lower == QLatin1String("plugin.json"))
                hasPluginManifest = true;
        }

        if (hasPluginManifest)
            return makeItem(Kind::Plugin, path, displayNameForPath(path));

        return makeItem(Kind::Modpack, path, displayNameForPath(path),
                        tr("整合包 / 实例归档"));
    }

    // 桌面快捷启动 .blockbox：图标 + 载荷，不是 zip
    QuickLaunchManager::Target target;
    QString error;
    if (QuickLaunchManager::parseQuickLaunchFile(path, &target, &error)) {
        return makeItem(Kind::QuickLaunch, path, displayNameForPath(path),
                        tr("快捷启动：%1").arg(target.title));
    }

    return makeItem(Kind::Unknown, path, displayNameForPath(path));
}

Item classifyDirectory(const QString &path)
{
    const QDir dir(path);
    const QString dirName = QFileInfo(path).fileName();

    // 存档：根目录有 level.dat
    if (QFile::exists(dir.filePath(QStringLiteral("level.dat"))))
        return makeItem(Kind::World, path, dirName);

    // 整个游戏目录：带 versions/
    if (QDir(dir.filePath(QStringLiteral("versions"))).exists())
        return makeItem(Kind::GameFolder, path, dirName, tr("游戏目录"));

    // 版本目录：<目录名>.json 是版本 JSON，或者根目录任意一份版本 JSON
    const QString ownJson = dir.filePath(dirName + QStringLiteral(".json"));
    if (QFile::exists(ownJson) && looksLikeVersionJson(ownJson)) {
        return makeItem(Kind::Version, path, versionIdFromJson(ownJson),
                        tr("版本目录"));
    }
    const QFileInfoList jsonFiles = dir.entryInfoList({QStringLiteral("*.json")},
                                                      QDir::Files | QDir::NoDotAndDotDot);
    for (const QFileInfo &jsonFile : jsonFiles) {
        if (looksLikeVersionJson(jsonFile.absoluteFilePath())) {
            return makeItem(Kind::Version, path, versionIdFromJson(jsonFile.absoluteFilePath()),
                            tr("版本目录"));
        }
    }

    return makeItem(Kind::Unknown, path, dirName);
}

Item classifyFile(const QString &path)
{
    const QFileInfo fi(path);
    const QString name = fi.fileName();
    const QString lower = name.toLower();

    if (UpdateChecker::isUpdatePackageFile(path))
        return makeItem(Kind::UpdatePackage, path, name, tr("方块盒子更新包"));

    if (lower.endsWith(QStringLiteral(".blockbox")))
        return classifyBlockboxFile(path);

    // 图片：拖进来直接用系统看图器打开，不当成"未知文件"拒掉
    if (lower.endsWith(QStringLiteral(".png")) || lower.endsWith(QStringLiteral(".jpg"))
        || lower.endsWith(QStringLiteral(".jpeg")) || lower.endsWith(QStringLiteral(".bmp"))
        || lower.endsWith(QStringLiteral(".gif")) || lower.endsWith(QStringLiteral(".webp")))
        return makeItem(Kind::Image, path, name, tr("图片"));

    // 多人游戏服务器列表
    if (lower == QLatin1String("servers.dat"))
        return makeItem(Kind::ServerList, path, name, tr("服务器列表"));

    // 崩溃报告 / 游戏日志：拖进来先离线分析一遍
    if (lower.endsWith(QStringLiteral(".log"))
        || (lower.startsWith(QStringLiteral("crash-")) && lower.endsWith(QStringLiteral(".txt"))))
        return makeItem(Kind::CrashLog, path, name,
                        lower.contains(QStringLiteral("hs_err")) ? tr("JVM 崩溃日志")
                                                                 : tr("游戏日志"));

    if (lower.endsWith(QStringLiteral(".txt")) && looksLikeCrashReport(path))
        return makeItem(Kind::CrashLog, path, name, tr("崩溃报告"));

    if (lower.endsWith(QStringLiteral(".litematic"))
        || lower.endsWith(QStringLiteral(".schematic"))
        || lower.endsWith(QStringLiteral(".schem"))
        || lower.endsWith(QStringLiteral(".nbt")))
        return makeItem(Kind::Projection, path, name);

    if (lower.endsWith(QStringLiteral(".mrpack")))
        return makeItem(Kind::Modpack, path, name);

    if (lower.endsWith(QStringLiteral(".json"))) {
        if (looksLikeVersionJson(path))
            return makeItem(Kind::Version, path, versionIdFromJson(path), tr("版本 JSON"));
    }

    // 加载器安装器不能当模组塞进 mods/：给一句明确的指引
    if (lower.endsWith(QStringLiteral(".jar"))) {
        const bool loaderInstaller =
            (lower.contains(QStringLiteral("installer"))
             && (lower.contains(QStringLiteral("forge"))
                 || lower.contains(QStringLiteral("neoforge"))
                 || lower.contains(QStringLiteral("fabric"))
                 || lower.contains(QStringLiteral("quilt"))))
            || lower.startsWith(QStringLiteral("optifine_"));
        if (loaderInstaller)
            return makeItem(Kind::LoaderInstaller, path, name, tr("加载器安装器"));

        // 数据包也可以是 .jar：包里有 pack.mcmeta + data/ 且没有 assets/
        const QStringList entries = FileImportRouter::listZipEntries(path);
        bool hasPackMcmeta = false;
        bool hasDataDir = false;
        bool hasAssetsDir = false;
        for (const QString &entry : entries) {
            if (entry == QLatin1String("pack.mcmeta"))
                hasPackMcmeta = true;
            else if (entry.startsWith(QLatin1String("data/")))
                hasDataDir = true;
            else if (entry.startsWith(QLatin1String("assets/")))
                hasAssetsDir = true;
        }
        if (hasPackMcmeta && hasDataDir && !hasAssetsDir)
            return makeItem(Kind::DataPack, path, name);
    }

    switch (FileImportRouter::detectFileType(path)) {
    case ImportFileType::Mod:
        return makeItem(Kind::JavaMod, path, name);
    case ImportFileType::ShaderPack:
        return makeItem(Kind::ShaderPack, path, name);
    case ImportFileType::ResourcePack:
        return makeItem(Kind::ResourcePack, path, name);
    case ImportFileType::DataPack:
        return makeItem(Kind::DataPack, path, name);
    case ImportFileType::World:
        return makeItem(Kind::World, path, name);
    case ImportFileType::Modpack:
        return makeItem(Kind::Modpack, path, name);
    case ImportFileType::Plugin:
        return makeItem(Kind::Plugin, path, name);
    case ImportFileType::BedrockResource:
        return makeItem(Kind::BedrockResource, path, name);
    case ImportFileType::CommandPack:
        // 指令包暂不走万能拖：没有统一的「问一句再导入」入口，先按不支持处理
        return makeItem(Kind::Unknown, path, name);
    case ImportFileType::Unknown:
        break;
    }

    // 路由认不出的 zip：只带 config/ 的那种，当作配置包（装进实例的 config/）
    if (lower.endsWith(QStringLiteral(".zip")) && !DropInspect::configEntries(path).isEmpty())
        return makeItem(Kind::ConfigBundle, path, name, tr("配置包"));

    return makeItem(Kind::Unknown, path, name);
}

} // namespace

Item classifyPath(const QString &path)
{
    const QFileInfo fi(path);
    if (!fi.exists())
        return makeItem(Kind::Unknown, path, displayNameForPath(path));

    if (fi.isDir())
        return classifyDirectory(path);

    return classifyFile(path);
}

Item classifyText(const QString &text)
{
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty())
        return {};

    // 从资源管理器拖进来的纯文本路径
    if (QFileInfo::exists(trimmed))
        return classifyPath(trimmed);

    QUrl url(trimmed, QUrl::TolerantMode);
    const QString scheme = url.scheme().toLower();
    if (scheme == QLatin1String("http") || scheme == QLatin1String("https")
        || scheme == QLatin1String("blockbox")) {
        return classifyUrl(url, url.fileName());
    }

    // 没写协议的认证服务器地址（如 littleskin.cn/api/yggdrasil/）
    if (!trimmed.contains(QLatin1Char(' ')) && trimmed.contains(QLatin1Char('.'))
        && (trimmed.contains(QStringLiteral("yggdrasil"), Qt::CaseInsensitive)
            || trimmed.contains(QStringLiteral("authlib"), Qt::CaseInsensitive))) {
        QUrl withScheme(QStringLiteral("https://") + trimmed);
        if (withScheme.isValid() && !withScheme.host().isEmpty())
            return classifyUrl(withScheme, withScheme.host());
    }

    return makeItem(Kind::Unknown, trimmed, trimmed);
}

QList<Item> classifyMime(const QMimeData *mime)
{
    QList<Item> items;
    if (!mime)
        return items;

    const auto appendUnique = [&items](const Item &item) {
        if (item.kind == Kind::Unknown && item.location.isEmpty())
            return;
        for (const Item &existing : items) {
            if (existing.location == item.location && existing.kind == item.kind)
                return;
        }
        items.append(item);
    };

    if (mime->hasUrls()) {
        const QList<QUrl> urls = mime->urls();
        for (const QUrl &url : urls) {
            if (url.isLocalFile()) {
                appendUnique(classifyPath(url.toLocalFile()));
                continue;
            }
            const QString scheme = url.scheme().toLower();
            if (scheme == QLatin1String("http") || scheme == QLatin1String("https")
                || scheme == QLatin1String("blockbox")) {
                appendUnique(classifyUrl(url, url.fileName()));
            }
        }
    } else if (mime->hasText()) {
        const QString text = mime->text();
        const QString firstLine = text.section(QLatin1Char('\n'), 0, 0).trimmed();
        if (!firstLine.isEmpty())
            appendUnique(classifyText(firstLine));
    }

    // 版本 JSON + 同名客户端 jar 一起拖进来：合成一条「版本」，
    // 免得 jar 被当成模组塞进 mods/
    for (int i = 0; i < items.size(); ++i) {
        if (items.at(i).kind != Kind::Version || items.at(i).isUrl)
            continue;
        const QFileInfo versionInfo(items.at(i).location);
        if (!versionInfo.isFile() || versionInfo.suffix().compare("json", Qt::CaseInsensitive) != 0)
            continue;

        const QString base = versionInfo.completeBaseName();
        for (int j = items.size() - 1; j >= 0; --j) {
            if (j == i || items.at(j).kind != Kind::JavaMod || items.at(j).isUrl)
                continue;
            const QFileInfo jarInfo(items.at(j).location);
            if (jarInfo.completeBaseName().compare(base, Qt::CaseInsensitive) != 0)
                continue;
            items[i].companions.append(items.at(j).location);
            items.removeAt(j);
            if (j < i)
                --i;
        }
    }

    return items;
}

QString kindName(Kind kind)
{
    switch (kind) {
    case Kind::UpdatePackage:   return tr("方块盒子更新包");
    case Kind::JavaMod:         return tr("模组");
    case Kind::ResourcePack:    return tr("资源包");
    case Kind::ShaderPack:      return tr("光影包");
    case Kind::World:           return tr("世界存档");
    case Kind::DataPack:        return tr("数据包");
    case Kind::Projection:      return tr("投影");
    case Kind::ServerList:      return tr("服务器列表");
    case Kind::ConfigBundle:    return tr("配置包");
    case Kind::CrashLog:        return tr("崩溃日志");
    case Kind::Image:           return tr("图片");
    case Kind::BedrockResource: return tr("基岩版资源");
    case Kind::Plugin:          return tr("方块盒子插件");
    case Kind::Modpack:         return tr("整合包");
    case Kind::LoaderInstaller: return tr("加载器安装器");
    case Kind::Version:         return tr("游戏版本");
    case Kind::GameFolder:      return tr("游戏目录");
    case Kind::QuickLaunch:     return tr("快捷启动");
    case Kind::ContentLink:     return tr("网页链接");
    case Kind::AuthServerLink:  return tr("第三方认证服务器");
    case Kind::DirectLink:      return tr("下载链接");
    case Kind::Unknown:         break;
    }
    return tr("未知文件");
}

bool isJavaContent(Kind kind)
{
    switch (kind) {
    case Kind::JavaMod:
    case Kind::ResourcePack:
    case Kind::ShaderPack:
    case Kind::World:
    case Kind::DataPack:
        return true;
    default:
        return false;
    }
}

bool isSupported(Kind kind)
{
    return kind != Kind::Unknown;
}

bool needsInstance(Kind kind)
{
    switch (kind) {
    case Kind::JavaMod:
    case Kind::ResourcePack:
    case Kind::ShaderPack:
    case Kind::World:
    case Kind::DataPack:
    case Kind::ServerList:
    case Kind::ConfigBundle:
        return true;
    default:
        return false;
    }
}

QString targetFolder(Kind kind)
{
    switch (kind) {
    case Kind::JavaMod:      return QStringLiteral("mods");
    case Kind::ResourcePack: return QStringLiteral("resourcepacks");
    case Kind::ShaderPack:   return QStringLiteral("shaderpacks");
    case Kind::World:        return QStringLiteral("saves");
    case Kind::DataPack:     return QStringLiteral("datapacks");
    case Kind::ConfigBundle: return QStringLiteral("config");
    case Kind::Projection:   return QStringLiteral("schematics");
    default:                 return QString();
    }
}

bool isContentLink(Kind kind)
{
    return kind == Kind::ContentLink || kind == Kind::AuthServerLink;
}

} // namespace UniversalDrop
