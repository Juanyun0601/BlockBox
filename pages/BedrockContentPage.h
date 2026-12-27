#ifndef BEDROCKCONTENTPAGE_H
#define BEDROCKCONTENTPAGE_H

#include <QWidget>
#include <QString>
#include <QStringList>
#include <QMap>
#include <QList>
#include <QVector>

#include "components/ContentViewSwitch.h"
#include "components/MasonryContentCard.h"
#include "utils/mod/ModData.h"
#include "utils/PageFilter.h"

class QComboBox;
class QGridLayout;
class QLabel;
class QLineEdit;
class QPushButton;
class QScrollArea;
class QWidget;
class CurseForgeAPI;
class SearchQueryResolver;
class BlurLoadingOverlay;
class FlowLayout;
class SearchSuggestPopup;
class QTimer;

struct ModInfo;

/**
 * @brief 基岩版社区资源浏览页（CurseForge 源）
 *
 * 与 Java 版 ModDownloadPage / ContentDownloadPage 同风格：
 * 搜索栏 + 分类筛选 + 排序 + 视图切换 + 分页 + 卡片列表/瀑布流。
 * 数据来自 CurseForge（游戏 ID 78022 = Minecraft Bedrock Edition）。
 */
class BedrockContentPage : public QWidget
{
    Q_OBJECT

public:
    explicit BedrockContentPage(QWidget *parent = nullptr);
    ~BedrockContentPage() override;

    /** 设置分类并触发搜索；classId 为 0 表示全部分类 */
    void setCategory(int classId);
    void setSearchText(const QString &text);

    /** 当前选择的下载目标实例 ID（空 = 跟随当前激活实例） */
    QString selectedTargetInstanceId() const;

    /**
     * 子导航搜索框分发：按卡片可见文本（名称/标签等）过滤卡片；
     * 清空查询时恢复全部卡片可见。
     */
    Q_INVOKABLE void applyPageFilter(const QString &query);

    static constexpr const char *MCIM_BASE = "https://mod.mcimirror.top";
    static constexpr const char *CF_BASE   = "https://api.curseforge.com";

signals:
    void contentDetailRequested(const ModInfo &info, int classId);
    /** 下载目标实例下拉变化（id 为空 = 当前激活实例） */
    void targetInstanceChanged(const QString &instanceId);

private slots:
    void onSearchTriggered();
    void onCategoryChanged(int index);
    void onSortChanged(int index);
    void onInstanceChanged(int index);
    void onViewModeChanged(ContentViewSwitch::ViewMode mode);
    void onFirstPage();
    void onPrevPage();
    void onNextPage();
    void onLastPage();
    void onSearchCompleted(const ModSearchResult &result);
    void onSearchFailed(const QString &error);
    /** 中文关键词解析完成，按解析出的关键词发起搜索 */
    void onQueryResolved(quint64 requestId, const QString &original,
                         const QString &keyword, const QString &matchedName);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void showEvent(QShowEvent *event) override;

private:
    void initUI();
    void initAPI();
    void setupConnections();
    void applyMCIMSetting();
    void performSearch(bool append);
    /** 关键词可能已由中文解析成英文，这里才真正请求下载源 */
    void issueSearchRequests(const QString &keyword);
    void loadInitialContent();

    void addCard(const ModInfo &info);
    void addListCard(const ModInfo &info);
    void addMasonryCard(const ModInfo &info);
    QList<MasonryContentCard::ActionSpec> buildMasonryActions(const ModInfo &info);
    void clearCards();
    void placeCards();
    void rebuildCards();
    void showFavoriteMenu(const ModInfo &info, QWidget *anchor);
    void loadCardIcon(QLabel *iconLabel, const QString &iconUrl);
    void updatePaginationControls();
    void showLoading(bool show);
    void populateCategoryCombo();
    /** 刷新「下载到实例」下拉（实例可能新建/删除，进入页面时重读） */
    void repopulateInstanceCombo();
    /** 搜索框联想词：点到空框看历史 / 猜你想搜，输入后看候选 */
    void setupSearchSuggestions();
    void refreshSearchSuggestions();
    void rememberSearchKeyword(const QString &keyword);

    QString selectedClassId() const;
    QString selectedSortField() const;

    QLineEdit *m_searchEdit = nullptr;
    SearchSuggestPopup *m_suggest = nullptr;
    QTimer *m_suggestTimer = nullptr;
    QStringList m_recentSearches;
    QComboBox *m_categoryCombo = nullptr;
    QComboBox *m_sortCombo = nullptr;
    QComboBox *m_instanceCombo = nullptr;
    QScrollArea *m_scrollArea = nullptr;
    QWidget *m_cardContainer = nullptr;
    QGridLayout *m_cardGridLayout = nullptr;
    FlowLayout *m_cardFlowLayout = nullptr;
    ContentViewSwitch *m_viewSwitch = nullptr;
    int m_viewMode = 0;
    BlurLoadingOverlay *m_loadingOverlay = nullptr;

    QWidget *m_paginationBar = nullptr;
    QPushButton *m_firstPageBtn = nullptr;
    QPushButton *m_prevPageBtn = nullptr;
    QLabel *m_pageLabel = nullptr;
    QPushButton *m_nextPageBtn = nullptr;
    QPushButton *m_lastPageBtn = nullptr;

    CurseForgeAPI *m_curseforgeAPI = nullptr;
    SearchQueryResolver *m_queryResolver = nullptr;
    QLabel *m_searchHint = nullptr;
    quint64 m_queryToken = 0;      // 中文解析请求序号，用于丢弃过期结果
    QString m_effectiveQuery;      // 实际发给下载源的关键词（中文解析之后）

    QList<QWidget*> m_cardWidgets;
    QList<ModInfo> m_cardInfos;
    QList<ModInfo> m_allMods;
    QMap<int, QList<ModInfo>> m_pageCache;

    // ── 子导航搜索：卡片过滤 ──
    QString m_pageFilterQuery;
    PageFilter::VisibilityFilter m_pageFilter;

    QString m_currentQuery;
    int m_currentCategory = 0;   // 0 = 全部
    int m_currentPage = 0;
    bool m_hasMore = false;
    bool m_isLoading = false;
    int m_totalHits = 0;
};

#endif // BEDROCKCONTENTPAGE_H
