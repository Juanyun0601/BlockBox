#ifndef LOCALSEARCHPROVIDER_H
#define LOCALSEARCHPROVIDER_H

#include <QDateTime>
#include <QFileInfo>
#include <QHash>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVector>

#include "utils/FavoritesManager.h"
#include "utils/mod/ModData.h"
#include "utils/mod/ModScanner.h"

/** 论坛好友快照（ForumChatService.h），私有检索方法签名用 */
struct ForumFriendSnapshot;

/**
 * @brief 设置页里的一条可搜索条目（由设置页提供，搜索页只负责按文字匹配）
 *
 * 设置页是唯一知道自己「有哪些卡片、哪些设置行」的地方，所以索引由它产出，
 * 这里只保留定位需要的最小字段。
 */
struct SettingsRowHit
{
    QString title;        ///< 设置项名称（设置行第一行文字 / 卡片标题）
    QString cardTitle;    ///< 所在卡片标题
    QString pageTitle;    ///< 所在设置子页标题（如「设置>界面设置」）
    int stackIndex = -1;  ///< 所在设置子页序号（跳转定位用）
};

/**
 * @brief 全局搜索的一条本地结果
 *
 * 只描述「搜到了什么、点了去哪」，页面跳转由 MainWindow 解析 action 完成，
 * 搜索页不需要感知任何页面细节。
 *
 * score 由 SearchMatch 打分给出，搜索页据此把同一分区里最像的结果排前面。
 */
struct LocalSearchHit
{
    enum Action
    {
        Feature,          ///< 功能入口 / 设置页签：featureId + settingsTabId
        JavaInstance,     ///< Java 实例：payload = 实例路径
        BedrockInstance,  ///< 基岩版实例：跳基岩实例管理
        RustInstance,     ///< Rust 版实例：payload = 实例 ID，跳 Rust 实例列表
        LocalMod,         ///< 当前实例的本地模组：modInfo
        InstanceContent,  ///< 实例内容（存档/资源包/光影包/截图/录像/数据包/投影）：
                          ///< payload = 实例路径 + childNavIndex
        Server,           ///< 服务器列表：payload = 实例路径，chips 带地址
        FavoriteFolder,   ///< 在线收藏夹分组：payload = 分组 ID
        OnlineFavorite,   ///< 收藏的资源：favorite
        Plugin,           ///< 已安装插件：跳插件管理
        Task,             ///< 下载任务：payload = 任务 ID
        Friend,           ///< 论坛好友 / 群聊 / 聊天收藏：userId
        LibraryDoc,       ///< 方块图书馆教程：libraryVolume + libraryChapter + libraryAnchor
        ForumUser,        ///< 社区用户：userId → 用户主页
        SettingsItem,     ///< 具体设置项：settingsTabIndex + settingsRowText
        LaunchGame,       ///< 启动游戏
    };

    Action action = Feature;

    int score = 0;        ///< 匹配得分（越大越靠前）

    QString title;        ///< 主标题（匹配可含别名）
    QString summary;      ///< 副标题（路径 / 描述 / 片段）
    QString kindLabel;    ///< 类型标签：功能 / 设置 / 实例 / 模组 / 存档…
    QStringList chips;    ///< 附加信息芯片（版本 / 加载器 / 大小…）
    QString stat;         ///< 右上角统计文案（可选）

    // ── 各 action 的载荷 ──
    QString featureId;        ///< Feature：功能标识（MainWindow 解析）
    int settingsTabId = -1;   ///< Feature：SettingsTabId 枚举值（-1 表示非设置项）
    QString payload;          ///< 实例路径 / 收藏夹 ID / 任务 ID
    int childNavIndex = -1;   ///< InstanceContent：实例管理页子导航索引
    int userId = 0;           ///< Friend / ForumUser：用户 ID（负数表示群聊）
    bool online = false;      ///< Friend：是否在线

    // ── 教程文档：跳 LibraryPage::openAt ──
    QString libraryVolume;
    QString libraryChapter;
    QString libraryAnchor;

    // ── 具体设置项：跳 SettingsPage::openSettingRow ──
    int settingsTabIndex = -1;   ///< 设置子页序号
    QString settingsRowText;     ///< 设置项文字（定位 + 过滤）

    ModInfo modInfo;          ///< LocalMod
    FavoriteItem favorite;    ///< OnlineFavorite
};

Q_DECLARE_METATYPE(LocalSearchHit)

/**
 * @brief 本地搜索数据源：功能入口 / 本地实例 / 实例内容 / 服务器 / 收藏夹 /
 *        插件 / 任务 / 聊天收藏 / 教程文档 / 好友
 *
 * search() 全部是本地内存与目录操作，即时返回；模组较多时由 ModScanner
 * 后台扫描并经 modsFound 异步补上。好友、社区用户来自论坛服务，经
 * friendsFound / usersFound 返回，未登录或请求失败时静默为空。
 *
 * 目录列表按「目录修改时间」缓存，连续输入时不会每次都重扫截图、录像这类
 * 动辄上千项的目录。
 */
class LocalSearchProvider : public QObject
{
    Q_OBJECT

public:
    explicit LocalSearchProvider(QObject *parent = nullptr);

    /** 提供当前实例上下文：Java 模组 / 存档 / 服务器等只在当前实例范围内搜索 */
    void setInstanceContext(const QString &instancePath, bool bedrockEdition);

    /** 方块图书馆的本地文档缓存路径（主窗口注入）：有了它就能把教程正文搜出来 */
    void setLibraryCachePath(const QString &path);

    /**
     * @brief 注入「设置项索引」（设置页提供）
     *
     * 设置页是懒加载的：主窗口在进搜索页后把它的条目交过来，顶栏搜索才能
     * 搜到「内存分配」「深色模式」这种具体设置项，而不只是设置页签。
     */
    void setSettingsRows(const QVector<SettingsRowHit> &rows);

    /** 即时本地检索（功能 / 实例 / 实例内容 / 服务器 / 收藏 / 插件 / 任务 / 聊天收藏 / 教程） */
    QVector<LocalSearchHit> search(const QString &keyword);

    /** 检索当前实例的本地模组：命中缓存时同步出结果，否则后台扫描后经 modsFound 返回 */
    void searchMods(const QString &keyword);

    /** 检索论坛好友与群聊（异步网络），经 friendsFound 返回 */
    void searchFriends(const QString &keyword);

    /** 检索社区用户（异步网络），经 usersFound 返回 */
    void searchCommunityUsers(const QString &keyword);

signals:
    void modsFound(const QVector<LocalSearchHit> &hits);
    void friendsFound(const QVector<LocalSearchHit> &hits);
    /** 社区用户检索结果；带上关键词，方便搜索页丢弃过期回包 */
    void usersFound(const QString &keyword, const QVector<LocalSearchHit> &hits);

private:
    /** 一个目录的扫描结果缓存：目录修改时间没变就直接复用 */
    struct DirCache
    {
        QDateTime stamp;
        QList<QFileInfo> entries;
    };

    void collectFeatures(const QString &kw, QVector<LocalSearchHit> &out);
    void collectInstances(const QString &kw, QVector<LocalSearchHit> &out);
    void collectInstanceContent(const QString &kw, QVector<LocalSearchHit> &out);
    /** 其它实例里的存档：本地所有世界都能搜到，不只看当前实例 */
    void collectOtherWorlds(const QString &kw, QVector<LocalSearchHit> &out);
    void collectServers(const QString &kw, QVector<LocalSearchHit> &out);
    void collectFavorites(const QString &kw, QVector<LocalSearchHit> &out);
    void collectPlugins(const QString &kw, QVector<LocalSearchHit> &out);
    void collectTasks(const QString &kw, QVector<LocalSearchHit> &out);
    void collectChatBookmarks(const QString &kw, QVector<LocalSearchHit> &out);
    void collectLibraryDocs(const QString &kw, QVector<LocalSearchHit> &out);
    void collectSettingsRows(const QString &kw, QVector<LocalSearchHit> &out);
    void collectFriends(const ForumFriendSnapshot &snapshot, const QString &kw);

    QVector<LocalSearchHit> filterMods(const QString &kw);

    /** 目录列表（带缓存）；目录不存在返回空 */
    QList<QFileInfo> cachedEntries(const QString &dirPath);

    /** 解析（必要时）方块图书馆的本地文档包，供 collectLibraryDocs 使用 */
    void ensureLibraryIndex();

    QString m_instancePath;
    bool m_bedrockEdition = false;

    // 本地模组缓存：首次命中后整个实例只扫一遍，mods 目录变化时才重扫
    ModScanner *m_modScanner = nullptr;
    QList<ModInfo> m_modsCache;
    QString m_modsCachePath;
    QDateTime m_modsCacheStamp;
    bool m_modsScanInFlight = false;
    QString m_pendingModsKeyword;

    // 好友请求去抖：同关键词在途时不再重复请求
    quint64 m_friendToken = 0;
    QString m_pendingFriendKeyword;
    bool m_friendRequestInFlight = false;

    // 社区用户请求去抖
    QString m_pendingUserKeyword;
    bool m_userRequestInFlight = false;

    // 目录列表缓存
    QHash<QString, DirCache> m_dirCache;

    // 方块图书馆全文索引（文档包是下载到本地的 JSON，按文件指纹懒加载）
    QString m_libraryCachePath;
    qint64 m_libraryStamp = -1;

    // 设置项索引（设置页建好后由主窗口注入，一次即可）
    QVector<SettingsRowHit> m_settingsRows;

    /** 一条可检索的教程片段 */
    struct LibraryDoc
    {
        QString volume;       ///< 分卷 ID
        QString volumeName;   ///< 分卷显示名
        QString chapterId;    ///< 章节 ID
        QString anchor;       ///< 小节锚点（可空）
        QString heading;      ///< 小节标题
        QString chapter;      ///< 所属章节标题
        QString text;         ///< 正文片段
    };
    QVector<LibraryDoc> m_libraryDocs;
};

#endif // LOCALSEARCHPROVIDER_H
