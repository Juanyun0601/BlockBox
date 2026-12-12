#ifndef SEARCHPAGE_H
#define SEARCHPAGE_H

#include <QLabel>
#include <QLineEdit>
#include <QList>
#include <QNetworkAccessManager>
#include <QScrollArea>
#include <QSet>
#include <QTimer>
#include <QVBoxLayout>
#include <QVector>
#include <QWidget>

#include "utils/ForumContentService.h"
#include "utils/LocalSearchProvider.h"
#include "utils/content/ContentData.h"
#include "utils/mod/CurseForgeAPI.h"
#include "utils/mod/ModData.h"
#include "utils/mod/ModrinthAPI.h"

class AiSearchSummary;
class SearchQueryResolver;
class SearchSuggestPopup;
class FlowLayout;
class QPushButton;

/**
 * @brief 搜索页单条结果：在线资源 / 论坛帖子 / 社区用户 / 本地内容
 *
 * 三种来源共用同一张卡片（模组卡片样式），差异只在图标、类型标签、
 * 右侧统计数字与点击后的去向。本地内容（功能 / 实例 / 模组 / 存档 / 服务器 /
 * 截图 / 教程…）由 LocalSearchHit 描述，跳转交回 MainWindow 解析。
 */
struct SearchResultItem
{
    enum Kind
    {
        OnlineResource,
        ForumThread,
        ForumUser,
        Local
    };

    Kind kind = OnlineResource;

    QString title;         ///< 标题（在线资源优先中文名）
    QString summary;       ///< 模组简介 / 帖子命中片段（单行展示）
    QString sourceLabel;   ///< CurseForge / Modrinth / 双源 / 社区
    QString kindLabel;     ///< 模组 / 整合包 / 光影包…（空表示不显示）
    QStringList chips;     ///< 版本 / 加载器 / 板块 / 时间等附加信息
    QString stat;          ///< 右侧统计文案（本地结果可直接带）

    // ── 在线资源 ──
    ModInfo modInfo;
    ContentType contentType = ContentType::Mod;
    QString iconUrl;
    qint64 downloadCount = -1;

    // ── 论坛帖子 / 社区用户 ──
    int threadId = 0;
    int userId = 0;
    int replies = -1;
    int views = -1;

    // ── 本地内容 ──
    LocalSearchHit local;
};

/**
 * @brief 全局搜索页（顶栏搜索）
 *
 * 输入关键词即时搜出本地的一切：功能入口、设置页、实例、实例内容（模组 /
 * 存档 / 资源包 / 光影包 / 截图 / 录像 / 数据包 / 投影）、服务器、收藏、
 * 插件、下载任务、聊天收藏、方块图书馆教程、好友与群聊；随后联网补上
 * 在线资源（CurseForge / Modrinth）、社区帖子与社区用户。
 *
 * 关键词按空格 / 逗号切成多个词分别匹配（标题权重最高），结果按相似度排序，
 * 命中处高亮；输入框里 ↑↓ 选择、回车打开、Esc 清空；没输入时展示最近搜索
 * 与常用入口，点一下就搜。
 */
class SearchPage : public QWidget
{
    Q_OBJECT

public:
    explicit SearchPage(QWidget *parent = nullptr);
    ~SearchPage() override;

    /** 进入搜索页时聚焦输入框并全选，方便直接覆盖输入 */
    void setSearchFocus();
    /** 清空关键词与结果，回到未搜索状态 */
    void clearSearch();
    /** 同步当前实例上下文（本地实例 / 模组 / 存档搜索范围），进页面时调用 */
    void setLocalContext(const QString &instancePath, bool bedrockEdition);
    /** 方块图书馆的本地文档缓存路径：有了它教程正文也能搜到 */
    void setLibraryCachePath(const QString &path);
    /** 设置项索引（设置页提供）：有了它「内存分配」这类具体设置也能搜到 */
    void setSettingsRows(const QVector<SettingsRowHit> &rows);

signals:
    /** 点开在线资源：跳转资源详情页 */
    void navigateToResourceDetail(const ModInfo &info, ContentType contentType);
    /** 点开论坛帖子：跳转帖子详情页 */
    void navigateToForumThread(int threadId);
    /** 点开社区用户：跳转用户主页 */
    void navigateToForumUser(int userId);
    /** 点开教程文档：跳图书馆并定位到该小节 */
    void navigateToLibrary(const QString &volume, const QString &chapter, const QString &anchor);
    /** 点开具体设置项：打开对应设置子页并定位 / 过滤到这一项 */
    void navigateToSettingRow(int settingsTabIndex, const QString &rowText);
    /** 点开本地内容：MainWindow 按 LocalSearchHit::action 跳转 */
    void navigateToLocal(const LocalSearchHit &hit);

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;
    /** 窗口宽度变化时重新折行空态芯片 */
    void resizeEvent(QResizeEvent *event) override;

private:
    /** 结果分区（在线 / 论坛 / 各本地分组共用同一套结构） */
    struct ResultSection
    {
        QLabel *header = nullptr;
        QWidget *container = nullptr;
        QVBoxLayout *layout = nullptr;
    };
    enum SectionId
    {
        SectionFeatures = 0,    ///< 功能与设置
        SectionInstances,       ///< 本地实例
        SectionInstanceContent, ///< 模组 / 存档 / 截图 / 录像 / 数据包 / 投影
        SectionServers,         ///< 服务器
        SectionFavorites,       ///< 收藏夹
        SectionPlugins,         ///< 插件
        SectionTasks,           ///< 下载任务
        SectionMessages,        ///< 好友 / 群聊 / 聊天收藏
        SectionLibrary,         ///< 教程文档
        SectionOnline,          ///< 在线资源
        SectionCommunity,       ///< 社区帖子与用户
        SectionCount
    };

    /** 结果范围筛选：结果一多时先按「本地 / 在线 / 社区」收一收 */
    enum ResultScope
    {
        ScopeAll = 0,
        ScopeLocal,
        ScopeOnline,
        ScopeCommunity
    };

    void initUI();
    void initAPIs();
    void applyMCIMSetting();
    QWidget *createSearchBar();
    QWidget *createIdlePanel();
    QWidget *createResultsArea();
    QWidget *createSummaryCard(QWidget *parent);
    ResultSection makeSection(QWidget *parent);

    // 搜索流程
    void performSearch(const QString &keyword);
    /** 输入即时刷新：只重建本地分区，联网部分交给防抖后的 performSearch */
    void searchLocalOnly(const QString &keyword);
    void runLocalSearch(const QString &keyword);
    SectionId sectionForHit(const LocalSearchHit &hit) const;
    void onQueryResolved(quint64 requestId, const QString &keyword);
    void startOnlineSearch(const QString &query);
    void startForumSearch(const QString &query);
    void startFriendSearch(const QString &query);
    void onCurseforgeSearchCompleted(const ModSearchResult &result);
    void onModrinthSearchCompleted(const ModSearchResult &result);
    void onCurseforgeSearchFailed();
    void onModrinthSearchFailed();
    void appendMergedOnlineResults();
    void finishSearch();

    // 结果渲染
    void resetResults();
    void clearResultWidgets();
    void appendLocalResults(const QVector<LocalSearchHit> &hits);
    void appendOnlineResults(const QList<ModInfo> &mods);
    void appendForumResults(const QVector<ForumThreadInfo> &threads);
    QWidget *buildResultCard(const SearchResultItem &item, int index);
    /** 在线资源卡片上的购物车按钮：加入 / 移出购物车并提示 */
    void toggleCartItem(const ModInfo &info, ContentType contentType);
    QPixmap makeLetterIcon(const QString &text, const QColor &c1, const QColor &c2, int size) const;
    void loadCardIcon(QLabel *label, const QString &iconUrl);
    void refreshSectionTitles();
    void updateEmptyState();
    void onCardActivated(int index);
    QString highlightKeyword(const QString &text) const;

    // 最近搜索 / 常用入口
    void rebuildQuickChips();
    /** 造一枚空态关键词芯片（QLabel，点击由 eventFilter 分发） */
    QLabel *createQuickChip(const QString &keyword, QWidget *parent);
    void applyQuickKeyword(const QString &keyword);
    void rememberKeyword(const QString &keyword);
    QStringList recentKeywords() const;
    void saveRecentKeywords(const QStringList &keywords);

    // 联想词（输入框下拉）
    /** 根据当前输入算出候选：最近搜索 → 已搜出的本地结果 → 内置名称表 */
    void refreshSuggestions();

    /** 空态芯片按可用宽度折行，并据此算出芯片区高度 */
    void updateIdleChipsLayout();

    // 结果范围筛选
    void initScopeBar();
    int scopeOfSection(int sectionId) const;
    /** 某个范围内的结果条数（ScopeAll 返回总数） */
    int scopeCount(int scope) const;
    void setResultScope(int scope);
    /** 让芯片的选中态跟上 m_scope */
    void syncScopeChips();
    /** 结果有增减（追加上线 / 清空）后的统一收尾：排序表、分区标题、空态、范围芯片 */
    void afterResultsChanged();
    /** 按「分区顺序 + 卡片实际顺序」重建键盘选择用的可见列表 */
    void rebuildVisibleOrder();
    /** 刷新范围芯片的数量 / 显隐，返回芯片栏是否需要显示（纯 UI，不触发重排） */
    bool updateScopeBar();

    // 搜索结果 AI 总结
    /** 当前这次搜索是否值得让 AI 总结（有开关、有模型、结果够多） */
    bool shouldSummarize() const;
    /** 真正发起总结请求（force=true 用于「重新生成」） */
    void requestAiSummary(bool force);
    /** 把当前可见结果拼成给模型的清单文本 */
    QString buildSummaryDigest() const;
    /** 收起 / 隐藏总结卡片（不取消在途请求） */
    void hideAiSummary();
    void setSummaryTip(const QString &text, bool showRetry, bool showToggle);

    // 键盘选择
    void moveKbdSelection(int delta);
    /** @param pos 在「可见结果列表」里的位置（不是 m_items 下标） */
    void setKbdSelection(int pos);
    void resetKbdSelection();

    // 顶部
    QLineEdit *m_searchInput = nullptr;
    QLabel *m_idleHint = nullptr;
    QWidget *m_idlePanel = nullptr;
    QLabel *m_recentTitle = nullptr;
    QWidget *m_recentChipsHost = nullptr;
    FlowLayout *m_recentChipsLayout = nullptr;
    QWidget *m_quickChipsHost = nullptr;
    FlowLayout *m_quickChipsLayout = nullptr;
    QStringList m_recentKeywords;

    // 联想词下拉：候选由输入停顿后的 refreshSuggestions() 算出
    SearchSuggestPopup *m_suggest = nullptr;
    QTimer *m_suggestTimer = nullptr;

    // 结果区
    QWidget *m_resultsPanel = nullptr;
    QScrollArea *m_resultsScroll = nullptr;
    QWidget *m_resultsContainer = nullptr;
    QVBoxLayout *m_resultsLayout = nullptr;
    ResultSection m_sections[SectionCount];
    QLabel *m_statusLabel = nullptr;
    QLabel *m_emptyLabel = nullptr;

    // 搜索源
    CurseForgeAPI *m_curseforgeAPI = nullptr;
    ModrinthAPI *m_modrinthAPI = nullptr;
    SearchQueryResolver *m_queryResolver = nullptr;
    LocalSearchProvider *m_localProvider = nullptr;
    QNetworkAccessManager *m_networkManager = nullptr;
    QTimer *m_debounceTimer = nullptr;
    /** 本地结果防抖：连续打字时只在停顿后重建一次卡片，避免每敲一个字都重排几十张卡 */
    QTimer *m_localTimer = nullptr;
    /** 兜底计时器：网络卡住时也要把「正在搜索…」收尾，不能一直转 */
    QTimer *m_watchdogTimer = nullptr;

    // 当前查询
    quint64 m_queryToken = 0;   ///< 每次搜索自增，用于丢弃过期回包
    bool m_searchActive = false;///< 本轮搜索是否还在等回包
    bool m_searchTimedOut = false; ///< 本轮搜索是否因超时提前收尾
    int m_pendingRequests = 0;  ///< 尚未回包的请求数（关键词解析 + 两个下载源 + 论坛 + 用户）
    QString m_rawKeyword;       ///< 用户输入原文（论坛检索 / 结果高亮）
    QString m_onlineKeyword;    ///< 解析后的英文检索词（下载源用）
    QList<SearchResultItem> m_items;
    QSet<QString> m_seenKeys;   ///< 去重键，跨源合并后只显示一张卡片
    QVector<QWidget *> m_cardWidgets;   ///< 与 m_items 一一对应，键盘选择高亮用
    QVector<int> m_visibleOrder;        ///< 当前可见结果（m_items 下标），按屏幕顺序排列
    int m_kbdPos = -1;                  ///< 键盘当前选中项在 m_visibleOrder 里的位置（-1 未选）

    // 结果范围筛选
    QWidget *m_scopeBar = nullptr;
    QVector<QPushButton *> m_scopeChips;   ///< 下标即 ResultScope
    int m_scope = ScopeAll;

    // AI 总结
    QWidget *m_summaryCard = nullptr;
    QLabel *m_summaryBadge = nullptr;
    QLabel *m_summaryBody = nullptr;
    QLabel *m_summaryHint = nullptr;
    QPushButton *m_summaryRetryBtn = nullptr;
    QPushButton *m_summaryToggleBtn = nullptr;
    AiSearchSummary *m_summarizer = nullptr;
    QTimer *m_summaryTimer = nullptr;      ///< 结果稳定后再请求，避免半截结果被总结
    QTimer *m_summaryFallbackTimer = nullptr; ///< 联网迟迟不返回时，先用已拿到的结果总结
    QString m_summaryKeyword;              ///< 已经为哪个关键词总结过
    bool m_summaryCollapsed = false;

    // 在线资源
    int m_onlinePending = 0;    ///< 两个下载源还差几个回包（0 表示已收尾）
    bool m_curseforgeFailed = false;
    bool m_modrinthFailed = false;
    bool m_forumFailed = false;
    QList<ModInfo> m_curseforgeMods;
    QList<ModInfo> m_modrinthMods;
};

#endif // SEARCHPAGE_H
