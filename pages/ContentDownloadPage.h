#ifndef CONTENTDOWNLOADPAGE_H
#define CONTENTDOWNLOADPAGE_H

#include <QWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QPushButton>
#include <QLabel>
#include <QNetworkAccessManager>
#include <QMap>
#include <QStringList>
#include "../utils/mod/CurseForgeAPI.h"
#include "../utils/mod/ModrinthAPI.h"
#include "../components/ContentViewSwitch.h"
#include "../components/MasonryContentCard.h"
#include "../components/TranslateSwitchCard.h"
#include "../components/CardListTranslator.h"
#include "../utils/content/ContentData.h"
#include "../utils/horizon/HorizonModsService.h"
#include "../utils/PageFilter.h"

class BlurLoadingOverlay;
class ContentCategoryFilterDialog;
class MCModAPI;
class SearchQueryResolver;
class SearchSuggestPopup;
class FlowLayout;
class QTimer;
class QUrl;
class WebPageWindow;

struct ContentInstanceFilterData
{
    QString instanceName;
    QString gameVersion;
    QString loaderType;
};

class ContentDownloadPage : public QWidget
{
    Q_OBJECT

public:
    explicit ContentDownloadPage(ContentType contentType, QWidget *parent = nullptr);
    ~ContentDownloadPage();

    void loadInstances();
    void refreshCurrentSource();
    void loadInitialMods();
    void applyMCIMSetting();
    void setCurrentInstancePath(const QString &path);
    /** Rust 版模式：搜索/安装都走官方启动器，实例下拉换成 Rust 实例 */
    void setRustMode(bool rust);
    bool isRustMode() const { return m_rustMode; }
    void setRustInstanceId(const QString &id);
    QString rustInstanceId() const { return m_rustInstanceId; }
    /** 设置搜索框文本并自动触发搜索（用于从本地搜索无结果跳转） */
    void setSearchText(const QString &text);
    QString selectedGameVersion() const;
    QString selectedLoader() const;

    /**
     * 子导航搜索框分发：本地过滤已加载卡片（按卡片文本匹配），
     * 不发起网络搜索；新结果落卡（placeCards）后自动重新应用。
     */
    Q_INVOKABLE void applyPageFilter(const QString &query);

    CurseForgeAPI *curseforgeAPI() const { return m_curseforgeAPI; }
    ModrinthAPI *modrinthAPI() const { return m_modrinthAPI; }
    QString mcmodUrlForMod(const QString &lookupKey) const { return m_mcmodUrls.value(lookupKey); }

signals:
    void contentClicked(const ModInfo &info);
    void downloadRequested(const ModInfo &modInfo, const ModVersionFile &versionFile);
    void instanceSelectionChanged(const QString &instancePath);
    void modMcmodUrlResolved(const QString &lookupKey, const QString &mcmodUrl);
    /**
     * @brief 用户点击卡片上的下载图标，请求一键下载最新版本及必备前置
     * @param info 资源基本信息（可能尚未包含 versionFiles，由接收方按需拉取）
     */
    void cardDownloadRequested(const ModInfo &info);

private slots:
    void onSearchTriggered();
    void onSourceChanged(int index);
    void onInstanceChanged(int index);
    void onVersionFilterChanged(int index);
    void onLoaderFilterChanged(int index);
    void onSortChanged(int index);
    void onViewModeChanged(ContentViewSwitch::ViewMode mode);
    void onFirstPage();
    void onPrevPage();
    void onNextPage();
    void onLastPage();
    void onSearchCompleted(const ModSearchResult &result);
    void onSearchFailed(const QString &error);
    void onRustSearchFinished(bool ok, const QVector<HorizonModItem> &items,
                              const QString &message);
    void onCategoriesLoaded(const QList<ModCategory> &categories);
    /** 分类请求失败：弹窗开着时在弹窗栏里提示，否则走页面加载失败提示 */
    void onCategoriesFailed(const QString &error);
    /** 顶栏「筛选」按钮：弹出居中分类筛选弹窗（Modrinth / CurseForge 两栏） */
    void onCategoryFilterClicked();
    /** 弹窗点确定：记录两源分类筛选并刷新列表 */
    void onCategoryFilterApplied(const QString &modrinthId, const QString &curseforgeId);
    void onChineseNameResolved(const QString &modId, const QString &chineseName, const QString &mcmodUrl);
    void onCardContextMenu(const QPoint &pos);
    /** 中文关键词解析完成，按解析出的关键词发起搜索 */
    void onQueryResolved(quint64 requestId, const QString &original,
                         const QString &keyword, const QString &matchedName);

private:
    void initUI();
    void initAPI();
    void performSearch(bool append = false);
    /** Rust 版：交给 Horizon 官方启动器搜索 */
    void searchRust(const QString &keyword);
    /** 关键词可能已由中文解析成英文，这里才真正请求下载源 */
    void issueSearchRequests(const QString &keyword);
    /** 方块盒子源：搜论坛「资源分享」里对应类型的资源帖 */
    void searchBlockBox(const QString &keyword);
    /** 全部来源模式：两源结果齐后按名称合并同名资源并刷出卡片 */
    void flushAllSourceResults();
    bool eventFilter(QObject *watched, QEvent *event) override;
    void loadCardIcon(QLabel *iconLabel, const QString &iconUrl);
    void clearCards();
    /** 按 m_pageFilterQuery 过滤当前已加载卡片（空查询=恢复显示） */
    void applyLocalCardFilter();
    void addCard(const ModInfo &info);
    void addListCard(const ModInfo &info);
    void addMasonryCard(const ModInfo &info);
    QList<MasonryContentCard::ActionSpec> buildMasonryActions(const ModInfo &info);
    void placeCards();
    void rebuildCards();
    void updatePaginationControls();
    int columnCount() const;
    void showLoading(bool show);
    void setupConnections();
    /** 卡片购物车按钮：加入 / 移出购物车并提示 */
    void toggleCartItem(const ModInfo &info);
    void populateSortCombo(int source);
    void populateVersionLoaderFilter();
    void setFilterCombosVisible(bool visible);
    /** 弹窗打开时补拉未缓存的分类（CurseForge 按内容类型、Modrinth 按项目类型） */
    void fetchCategoriesForFilterDialog(int source);
    /** 把缓存的分类交给弹窗对应栏（Modrinth 按当前内容类型过滤） */
    void fillFilterDialogCategories(int source);
    /** 筛选按钮状态：命中筛选时高亮并在文字上带数量 */
    void updateCategoryFilterButton();
    /** 第一页磁盘缓存的附加键：把当前分类筛选计入（未筛选时为空） */
    QString categoryFilterCacheKey() const;
    /** Java 版地图页：用内置窗口打开 MinecraftMaps，下载直接落到当前存档文件夹 */
    void openMinecraftMapsWindow();
    /** 当前地图页选中的实例存档目录（saves） */
    QString currentSavesFolder() const;
    /** 网页下载结束：压缩包解压成存档放进 saves，普通文件保持原样 */
    void handleMinecraftMapsDownload(const QUrl &url, const QString &fileName,
                                     const QString &filePath, bool success);

    // ── 搜索联想词 ──
    /** 把联想词弹窗挂到搜索框上（initUI 里调用一次） */
    void setupSearchSuggestions();
    /** 按当前输入重建候选：最近搜索 → 当前列表 → 内置名称表 */
    void refreshSearchSuggestions();
    /** 记一条搜索词（最近搜索落盘用的设置键按内容类型分开） */
    void rememberSearchKeyword(const QString &keyword);
    QString recentKeywordsKey() const;

    static constexpr const char *MCIM_BASE = "https://mod.mcimirror.top";
    static constexpr const char *CF_BASE = "https://api.curseforge.com";
    static constexpr const char *MODRINTH_BASE = "https://api.modrinth.com";

    enum SourceType { CurseForge = 0, Modrinth = 1, AllSources = 2, BlockBox = 3, Horizon = 4 };
    enum InstanceComboType { InstanceAny = -1, InstanceCustom = -2 };

    QLineEdit *m_searchEdit;
    /** 搜索框的联想词下拉（最近搜索 / 当前列表 / 内置名称表） */
    SearchSuggestPopup *m_suggest = nullptr;
    QTimer *m_suggestTimer = nullptr;
    QStringList m_recentSearches;
    QComboBox *m_sourceCombo;
    QComboBox *m_instanceCombo;
    QComboBox *m_sortCombo;
    QComboBox *m_versionFilterCombo;
    QComboBox *m_loaderFilterCombo;
    QLabel *m_versionFilterLabel;
    QLabel *m_loaderFilterLabel;

    QScrollArea *m_scrollArea;
    QWidget *m_cardContainer;
    QGridLayout *m_cardGridLayout;
    FlowLayout *m_cardFlowLayout;
    QPushButton *m_filterBtn = nullptr;   // 顶栏「筛选」按钮（视图切换左侧）
    QPushButton *m_minecraftMapsBtn = nullptr;   // Java 版地图页的 MinecraftMaps 入口
    WebPageWindow *m_minecraftMapsWindow = nullptr;
    ContentViewSwitch *m_viewSwitch;
    int m_viewMode;              // 0=列表式, 1=瀑布流
    QList<ModInfo> m_cardInfos;  // 当前页卡片数据缓存
    BlurLoadingOverlay *m_loadingOverlay;
    QWidget *m_paginationBar;
    QPushButton *m_firstPageBtn;
    QPushButton *m_prevPageBtn;
    QLabel *m_pageLabel;
    QPushButton *m_nextPageBtn;
    QPushButton *m_lastPageBtn;

    CurseForgeAPI *m_curseforgeAPI;
    ModrinthAPI *m_modrinthAPI;
    MCModAPI *m_mcmodAPI;
    SearchQueryResolver *m_queryResolver;
    QLabel *m_searchHint;
    quint64 m_queryToken;          // 中文解析请求序号，用于丢弃过期结果
    QString m_effectiveQuery;      // 实际发给下载源的关键词（中文解析之后）
    int m_currentSource;
    int m_currentPage;
    QString m_currentQuery;
    QList<ModInfo> m_allMods;
    QList<ModInfo> m_bufferedMrResults;  // 全部来源：Modrinth 结果缓冲（待合并）
    QList<ModInfo> m_bufferedCfResults;  // 全部来源：CurseForge 结果缓冲（待合并）
    QList<QWidget*> m_cardWidgets;
    bool m_hasMore;
    bool m_isLoading;
    int m_pendingCount;
    int m_totalHits;
    /** 构造后延迟排队的首屏加载是否已被别处提前触发（避免同一份列表加载两次） */
    bool m_initialLoadRequested = false;

    QList<ModCategory> m_categories;
    QMap<int, QList<ModCategory>> m_categoriesCache;
    QMap<int, QList<ModInfo>> m_pageCache;
    QMap<QString, QWidget*> m_chineseNameLookups;
    QMap<QString, QString> m_mcmodUrls;
    QMap<QString, ContentInstanceFilterData> m_instanceDataMap;
    QString m_currentInstancePath;

    // ── 分类筛选（弹窗两栏，各来源独立） ──
    ContentCategoryFilterDialog *m_filterDialog = nullptr;
    QString m_filterMrCategoryId;   // Modrinth 分类筛选（空 = 不限）
    QString m_filterCfCategoryId;   // CurseForge 分类筛选（空 = 不限）

    ContentType m_contentType;
    ContentTypeConfig m_config;
    bool m_rustMode = false;
    QString m_rustInstanceId;
    /** Rust 版当前一次搜索走的来源（modrinth / horizon），用来给结果打来源标记 */
    QString m_rustSearchSource;

    // ── 右下角悬浮翻译卡片（EN 原文 / 中 AI 翻译） ──
    void onListTranslateModeChanged(bool chinese);
    void applyListTranslation();
    void restoreListTranslation();
    void syncTranslateStateWithCards();

    TranslateSwitchCard *m_translateSwitch = nullptr;
    CardListTranslator *m_translator = nullptr;
    bool m_applyingListTranslation = false;   // rebuildCards() 期间不重算翻译状态

    // ── 子导航搜索：本地卡片过滤状态（placeCards 后重新应用） ──
    QString m_pageFilterQuery;
    PageFilter::VisibilityFilter m_pageFilter;
};

#endif