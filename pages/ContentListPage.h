#ifndef CONTENTLISTPAGE_H
#define CONTENTLISTPAGE_H

#include <QWidget>
#include <QComboBox>
#include <QLineEdit>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QPushButton>
#include <QLabel>
#include <QSet>
#include <QString>
#include <QVector>
#include "../utils/content/ContentData.h"
#include "../components/ContentViewSwitch.h"

class BlurLoadingOverlay;
class MasonryLayout;

class ContentListPage : public QWidget
{
    Q_OBJECT

public:
    explicit ContentListPage(ContentType contentType, QWidget *parent = nullptr);
    ~ContentListPage();

    void loadInstances();

    /** 子导航搜索框分发：同步到页内搜索框（复用既有过滤管线） */
    Q_INVOKABLE void applyPageFilter(const QString &query);

signals:
    void contentClicked(const ModInfo &info);
    /** 卡片点击「问问AI」：请求跳转 AI 助手并引用该本地资源 */
    void askAiRequested(const ResourceReference &ref);

private slots:
    void onInstanceChanged(int index);
    void onRefreshClicked();
    void onSearchTextChanged(const QString &text);
    void onFilterChanged(int index);
    void onTimeFilterChanged(int index);
    void onSizeFilterChanged(int index);
    void onSortChanged(int index);
    void onGroupModeChanged(int index);
    void onToggleMod(const ModInfo &info);
    void onDeleteMod(const ModInfo &info);
    void onContentContextMenu(const QPoint &pos);

private:
    void initUI();
    void setupConnections();
    void refreshContentList();
    void doScan(const QString &folderPath);
    void onScanFinished(const LocalModList &result);
    void clearCards();
    void placeCards();
    void showLoading(bool show);
    void showEmptyHint(bool show);
    void applyFilter();
    /** 按当前排序模式重排 m_modList.mods（名称忽略大小写并去掉 .disabled 后缀） */
    void sortFileList();
    /** 视图偏好持久化键（按内容类型隔离） */
    QString viewPrefKey() const;
    /** 状态分组标题与列表重排 */
    QWidget *createGroupHeader(const QString &groupKey, const QString &title, int count);
    void clearGroupHeaders();
    void layoutGroupedCards(const QVector<bool> &visible);
    /** 列表式卡片（自 onScanFinished 内联构建抽取） */
    QWidget *createListCard(const ModInfo &info);
    /** 瀑布流卡片（复用 MasonryContentCard 组件） */
    QWidget *createMasonryCard(const ModInfo &info);
    void addCard(const ModInfo &info);
    void onViewModeChanged(ContentViewSwitch::ViewMode mode);
    void rebuildCards();

    bool eventFilter(QObject *obj, QEvent *event) override;

    enum FilterMode { FilterAll = 0, FilterEnabled = 1, FilterDisabled = 2 };
    enum GroupMode { GroupNone = 0, GroupEnabled = 1 };

    // Content type
    ContentType m_contentType;
    ContentTypeConfig m_config;

    // UI elements
    QComboBox *m_instanceCombo;
    QComboBox *m_filterCombo;
    QLineEdit *m_searchEdit;    // 行1搜索（按名称过滤）
    QString m_searchText;       // 当前搜索词（trim 后）
    // 时间 / 大小 / 排序筛选
    QComboBox *m_timeCombo;
    QComboBox *m_sizeCombo;
    QComboBox *m_sortCombo;
    QComboBox *m_groupCombo = nullptr;
    int m_groupMode = GroupEnabled;
    QSet<QString> m_collapsedGroups;
    QList<QWidget *> m_groupHeaderWidgets;
    QPushButton *m_refreshBtn;
    QLabel *m_statsLabel;
    QScrollArea *m_scrollArea;
    QWidget *m_cardContainer;
    QGridLayout *m_cardGridLayout;
    MasonryLayout *m_cardFlowLayout;   // 瀑布流布局（与 m_cardGridLayout 二选一）
    ContentViewSwitch *m_viewSwitch;   // 列表式 / 瀑布流切换
    int m_viewMode;                    // ContentViewSwitch::ViewMode
    BlurLoadingOverlay *m_loadingOverlay;
    QLabel *m_emptyLabel;

    // Data
    LocalModList m_modList;
    QList<QWidget*> m_cardWidgets;
    int m_currentFilter;
    int m_timeFilter;   // 0=全部 1=7天 2=30天 3=一年
    int m_sizeFilter;   // 0=全部 1=<10MB 2=10~100MB 3=>100MB
    int m_sortMode;     // 0=名称A→Z 1=名称Z→A 2=大小↓ 3=大小↑ 4=时间新→旧 5=时间旧→新
    bool m_isLoading;
};

#endif // CONTENTLISTPAGE_H