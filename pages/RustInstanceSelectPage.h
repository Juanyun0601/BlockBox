/**
 * @file   RustInstanceSelectPage.h
 * @brief  Rust 版（Horizon）实例管理页 — 布局与 Java / 基岩版实例页一致
 * @author BlockBox Team
 * @date   2026-12-06
 *
 * 数据来自 HorizonInstanceManager，每个实例是一套 HORIZON_HOME；
 * 版本本体共享，卡片上直接标出「版本 / 是否准备好资源 / 上次游玩 / 占用」。
 *
 * 2026-12-13 起补齐了实例管理该有的东西：
 *   - 顶部搜索 + 排序（最近游玩 / 名称 / 创建时间 / 占用）
 *   - 左侧自定义分类，实例可以归入 / 移出分类
 *   - 多选批量：一键备份所选实例的全部存档、批量删除
 *   - 复制实例（设置与存档一起复制到新实例，后台进行）
 *   - 每个实例单独升级 / 回滚 / 切换版本（下载交给 Rust 版控制台）
 *   - 卡片直接显示「运行中」，运行中的实例不能删 / 复制 / 换版本
 */

#ifndef RUSTINSTANCESELECTPAGE_H
#define RUSTINSTANCESELECTPAGE_H

#include <QFutureWatcher>
#include <QMap>
#include <QStringList>
#include <QVector>
#include <QWidget>

class QComboBox;
class QHBoxLayout;
class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QMenu;
class QProgressBar;
class QPushButton;
class QResizeEvent;
class QShowEvent;
class QStackedWidget;
class QVBoxLayout;

#include "components/ContentViewSwitch.h"
#include "layouts/MasonryLayout.h"
#include "utils/horizon/HorizonInstanceManager.h"

class RustInstanceSelectPage : public QWidget
{
    Q_OBJECT

public:
    explicit RustInstanceSelectPage(QWidget *parent = nullptr);

    void refresh();

public slots:
    /** Rust 版控制台那边的一键升级：页面顶部显示下载进度 */
    void onInstanceUpgradeStarted(const QString &instanceId, const QString &tag);
    void onInstanceUpgradeProgress(const QString &instanceId, const QString &stage, int percent);
    void onInstanceUpgradeFinished(const QString &instanceId, bool ok, const QString &message);

signals:
    void launchRequested(const QString &instanceId);
    /** 安卓端：新建 / 删除了内置引擎的配置，顶栏和 Rust 页需要刷新 */
    void profileChanged();
    void manageBuildsRequested();
    void healthCheckRequested(const QString &instanceId);
    /** 打开该实例的实例设置（与 Java 版实例设置同一套界面） */
    void settingsRequested(const QString &instanceId);
    /** 打开实例管理（工作区概览，带左侧实例子导航） */
    void manageRequested(const QString &instanceId);
    /** 打开该实例的日志与诊断 */
    void logsRequested(const QString &instanceId);
    /** 打开该实例的存档与内容 */
    void savesRequested(const QString &instanceId);
    /** 把这个实例一键升级到最新版（由 Rust 版控制台执行） */
    void upgradeRequested(const QString &instanceId);
    /** 回滚到该实例的上一版 */
    void rollbackRequested(const QString &instanceId);
    /** 切换到某个已安装的版本 */
    void switchVersionRequested(const QString &instanceId, const QString &tag);

protected:
    void showEvent(QShowEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void onViewModeChanged(ContentViewSwitch::ViewMode mode);
    void onCreateInstanceClicked();
    void onOpenDataDirClicked();
    void onManagerChanged();
    void onAsyncSizesCalculated();
    void onSearchChanged(const QString &text);
    void onSortChanged(int index);
    void onBatchToggled(bool checked);
    void onBatchSelectionChanged();
    void onGameStateChanged();
    void onCopyFinished();
    void onBackupFinished();

private:
    enum SortMode {
        SortRecent = 0, ///< 最近游玩
        SortName,       ///< 名称
        SortCreated,    ///< 创建时间
        SortSize        ///< 占用空间
    };

    void initUI();
    void initLeftSidebar();
    void initRightMainBar();

    void rebuildCards(bool skipSizeCalculation = false);
    void rebuildMasonry(bool skipSizeCalculation = false);
    void clearMasonry();
    /** 按当前分类 / 搜索 / 排序整理出要显示的实例 */
    QVector<HorizonInstance> filteredInstances() const;
    bool matchesSearch(const HorizonInstance &inst, const QString &keyword) const;

    void addListCard(const HorizonInstance &inst, QListWidget *listWidget);
    QWidget *buildMasonryCard(const HorizonInstance &inst, QWidget *parent);
    void addMasonryCard(const HorizonInstance &inst);

    void launchInstance(const QString &id);
    void renameInstance(const QString &id);
    void deleteInstance(const QString &id);
    void openInstanceFolder(const QString &id);
    /** 安卓端：把某个内置引擎配置设为当前配置（不启动游戏） */
    void setActiveProfile(const QString &id);
    void duplicateInstance(const QString &id);
    void backupInstance(const QString &id);
    void requestUpgrade(const QString &id);
    void requestRollback(const QString &id);

    /** 实例的「更多」/ 右键菜单统一入口 */
    void showInstanceMenu(const QString &id, const QPoint &globalPos);

    // ── 左侧分类 ──
    void rebuildCategoryButtons();
    void setCategoryFilter(const QString &category);
    void onAddCategoryClicked();
    void onRenameCategory(const QString &category);
    void onDeleteCategory(const QString &category);
    void showCategoryMenu(const QString &category, QPoint globalPos);
    void updateHighlight();
    void slideHighlightTo(QPushButton *target);

    // ── 批量管理 ──
    void setBatchMode(bool on);
    QStringList selectedInstanceIds() const;
    void updateBatchBar();
    void batchBackup();
    void batchDelete();

    // ── 顶部进度条（升级下载 / 复制实例 / 批量备份共用）──
    void showTaskBanner(const QString &stage, int percent);
    void hideTaskBanner();

    bool isInstanceRunning(const QString &id) const;
    QString stateText(const HorizonInstance &inst) const;
    QString sizeText(const QString &id) const;
    void startAsyncSizeCalculation();
    void updateLeftBubbleGeometry();

    static QMap<QString, qint64> calculateSizesStatic(const QStringList &instanceIds);
    static QString copyInstanceDataStatic(const QString &sourceDir, const QString &targetDir);
    static QString backupInstancesStatic(const QStringList &instanceIds, int *backedUpWorlds);

    QHBoxLayout *m_mainLayout = nullptr;
    QVBoxLayout *m_leftLayout = nullptr;
    QWidget *m_leftWidget = nullptr;
    QWidget *m_folderHighlight = nullptr;
    QPushButton *m_allCategoryBtn = nullptr;
    QWidget *m_categoryButtonsWidget = nullptr;
    QVBoxLayout *m_categoryButtonsLayout = nullptr;
    QList<QPushButton *> m_categoryButtons;

    QVBoxLayout *m_rightLayout = nullptr;
    QHBoxLayout *m_topLayout = nullptr;
    ContentViewSwitch *m_viewSwitch = nullptr;
    QLineEdit *m_searchEdit = nullptr;
    QComboBox *m_sortCombo = nullptr;
    QPushButton *m_batchBtn = nullptr;
    int m_viewMode = 0;

    QWidget *m_taskBanner = nullptr;
    QLabel *m_taskLabel = nullptr;
    QProgressBar *m_taskProgress = nullptr;

    QWidget *m_batchBar = nullptr;
    QLabel *m_batchLabel = nullptr;
    QPushButton *m_batchBackupBtn = nullptr;
    QPushButton *m_batchDeleteBtn = nullptr;

    QListWidget *m_instanceListWidget = nullptr;
    QWidget *m_masonryContainer = nullptr;
    MasonryLayout *m_masonryLayout = nullptr;
    QStackedWidget *m_viewStack = nullptr;
    QWidget *m_emptyState = nullptr;
    QLabel *m_emptyLabel = nullptr;

    QMap<QString, QList<QLabel *>> m_sizeLabels;
    QMap<QString, qint64> m_sizes;
    QFutureWatcher<QMap<QString, qint64>> m_sizeWatcher;
    QFutureWatcher<QString> m_copyWatcher;
    QFutureWatcher<QString> m_backupWatcher;

    QString m_currentCategory; ///< 空 = 全部；kUncategorized = 未分类
    QString m_searchQuery;
    int m_sortMode = SortRecent;
    bool m_batchMode = false;
    bool m_busy = false;       ///< 后台正在复制 / 备份 / 删实例：批量按钮暂时禁用
    QString m_copyTargetId;
    QString m_copyTargetName;
    int m_backupDone = 0;

    static constexpr int kBubbleWidth = 200;
    static constexpr int kBubbleMargin = 10;
};

#endif // RUSTINSTANCESELECTPAGE_H
