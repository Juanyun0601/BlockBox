/**
 * @file   UniversalDrop.h
 * @brief  万能拖：把拖进来的文件 / 链接识别成「该干什么」
 * @author BlockBox Team
 * @date   2026-11-28
 *
 * 只做识别，不碰界面、不落盘：调用方拿到 Item 列表后自己决定怎么问用户、
 * 怎么安装。这样同一套识别逻辑既能给主窗口拖放用，也能给探针测试用。
 */
#ifndef UNIVERSALDROP_H
#define UNIVERSALDROP_H

#include <QList>
#include <QString>
#include <QStringList>

class QMimeData;

namespace UniversalDrop {

/** 拖入内容能做的事 */
enum class Kind
{
    Unknown = 0,
    UpdatePackage,    ///< 方块盒子自己的更新包（setup.exe / 便携 zip / apk…）
    JavaMod,          ///< Java 版模组（.jar → mods/）
    ResourcePack,     ///< Java 版资源包（.zip → resourcepacks/）
    ShaderPack,       ///< 光影包（.zip → shaderpacks/）
    World,            ///< 世界存档（目录或 .zip → saves/）
    DataPack,         ///< 数据包（.zip/.jar → 存档 datapacks/ 或实例数据包库）
    Projection,       ///< 投影文件（.litematic / .schematic / .schem / .nbt）
    ServerList,       ///< 多人游戏服务器列表（servers.dat）
    ConfigBundle,     ///< 配置包（zip 里是 config/、defaultconfigs/）
    CrashLog,         ///< 崩溃报告 / 游戏日志（.log、crash-*.txt、hs_err_pid*.log）
    Image,            ///< 图片（.png / .jpg…，用系统看图器打开）
    BedrockResource,  ///< 基岩版资源包 / 地图（.mcpack / .mcaddon / .mcworld…）
    Plugin,           ///< 方块盒子插件（.BlockBox）
    Modpack,          ///< 整合包（.mrpack / .zip / 整合包版 .BlockBox）
    LoaderInstaller,  ///< 加载器安装器（Forge / NeoForge / OptiFine 的 installer jar）
    Version,          ///< 游戏版本文件（版本 JSON + 客户端 jar，或版本目录）
    GameFolder,       ///< 整个游戏目录（含 versions/ 的 .minecraft）
    QuickLaunch,      ///< 桌面快捷启动 .blockbox
    ContentLink,      ///< 资源页 / 帖子 / 一键加入等网页链接
    AuthServerLink,   ///< 第三方登录（authlib-injector / Yggdrasil）地址
    DirectLink        ///< 直链下载（.jar / .zip / .mrpack …）
};

/** 单个拖入项 */
struct Item
{
    Kind kind = Kind::Unknown;
    /** 本地绝对路径，或原始链接 */
    QString location;
    /** 显示名（文件名 / 版本名 / 链接标题） */
    QString displayName;
    /** 补充说明，例如「→ mods/」或「版本 1.20.1」 */
    QString note;
    /** location 是否为网址 */
    bool isUrl = false;
    /** 版本文件附带的客户端 jar（识别 JSON 时自动配对同名 jar） */
    QStringList companions;
};

/** 从拖放数据识别（支持本地文件、网页链接、纯文本路径 / 链接） */
QList<Item> classifyMime(const QMimeData *mime);

/** 识别单个本地路径（文件或目录） */
Item classifyPath(const QString &path);

/** 识别一段文本（网址、纯文本路径、认证服务器地址） */
Item classifyText(const QString &text);

/** 类型的中文名 */
QString kindName(Kind kind);

/** 该类型是否属于「装进 Java 实例的资源」 */
bool isJavaContent(Kind kind);

/** 该类型是否要选一个实例（资源、服务器列表、配置包） */
bool needsInstance(Kind kind);

/** 该类型是否需要用户确认后再动手 */
bool isSupported(Kind kind);

/** Java 资源对应的实例子目录（mods / resourcepacks / …） */
QString targetFolder(Kind kind);

/** 是否是可交给 LinkRouter 打开的链接 */
bool isContentLink(Kind kind);

} // namespace UniversalDrop

#endif // UNIVERSALDROP_H
