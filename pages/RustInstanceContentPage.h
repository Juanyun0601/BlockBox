/**
 * @file   RustInstanceContentPage.h
 * @brief  Rust 版实例资源管理页（存档 / 模组 / 资源包 / 光影包 / 数据包）
 * @author BlockBox Team
 * @date   2026-12-18
 *
 * 布局对齐 Java 版 InstanceFilePage：顶部筛选卡（搜索 / 视图切换 / 筛选 / 排序）、
 * 中间的卡片列表（列表 / 瀑布流）+ 底部操作栏。
 * 目录就是 HORIZON_HOME 下的 saves / mods / resourcepacks / shaderpacks / datapacks。
 */

#ifndef RUSTINSTANCECONTENTPAGE_H
#define RUSTINSTANCECONTENTPAGE_H

#include <QDateTime>
#include <QFutureWatcher>
#include <QHash>
#include <QList>
#include <QPoint>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVector>
#include <QWidget>

#include "components/ContentViewSwitch.h"

class CardActionBar;
class CardSelectionOverlay;
class QComboBox;
class QEvent;
class QFileInfo;
class QGridLayout;
class QLabel;
class QLineEdit;
class QPushButton;
class QScrollArea;
class MasonryLayout;
struct ResourceReference;

class RustInstanceContentPage : public QWidget
{
    Q_OBJECT

public:
    enum Kind {
        Saves,
        Mods,
        ResourcePacks,
        ShaderPacks,
        DataPacks,
        Screenshots
    };
    Q_ENUM(Kind)

    explicit RustInstanceContentPage(Kind kind, QWidget *parent = nullptr);

    void setInstanceId(const QString &instanceId);
    QString instanceId() const { return m_instanceId; }
    Kind kind() const { return m_kind; }
    void refresh();

    /** 子导航搜索框分发：同步到页内搜索框 */
    Q_INVOKABLE void applyPageFilter(const QString &query);

signals:
    /** 内容变化（导入 / 删除 / 备份完成） */
    void changed();
    /** 想去资源下载页（category 取 RustResourcesPage::Category 的整数值） */
    void browseRequested(int category);
    /** 卡片上的「问问AI」：带着这个资源去问 AI 助手 */
    void askAiRequested(const ResourceReference &ref);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    struct Entry
    {
        QString name;        ///< 磁盘上的真实文件名（禁用时带 .disabled）
        QString displayName; ///< 显示名（去掉 .disabled）
        bool isDir = false;
        bool enabled = true;
        qint64 size = 0; ///< 文件夹为 -1
        QDateTime modified;
    };

    QString title() const;
    QString iconPath() const;
    int browseCategory() const;
    QString targetDir() const;
    bool acceptEntry(const QFileInfo &info) const;
    bool isDisableable() const;
    QString resourceTypeName() const;
    QString instanceRoot() const;
    QString entryPath(const Entry &entry) const;
    QString entryDisplayName(const QString &fileName) const;
    CardActionBar *buildActionBar(QWidget *parent, const Entry &entry, int buttonSize,
                                  int iconSize, const QString &buttonObjectName,
                                  const QString &roleProperty, const QVariant &roleValue);
    void toggleEntryEnabled(const Entry &entry);
    void renameEntry(const Entry &entry);
    void copyEntryPath(const Entry &entry);
    void showEntryDetails(const Entry &entry);
    void toggleFavorite(const Entry &entry);
    void setFavoriteButtonVisual(QPushButton *btn, bool fav);
    void refreshFavoriteButtons();
    void askAiAboutEntry(const Entry &entry);
    QVector<Entry> visibleEntries() const;
    void rebuildCards();
    QWidget *buildListCard(const Entry &entry);
    QWidget *buildMasonryCard(const Entry &entry);
    /** 给卡片挂上选中高亮遮罩（按磁盘文件名记录，重建后能恢复选中态） */
    void attachSelectionOverlay(QWidget *card, const Entry &entry);
    /** 选中状态相关（卡片点击 / 全选 / 滑动多选） */
    void toggleCardSelection(const QString &entryName);
    void setCardSelected(const QString &entryName, bool selected, bool animate = true);
    void selectAllCards();
    void clearSelection();
    void updateSelectionUi();
    bool allVisibleSelected() const;
    QStringList selectedEntryNames() const;
    /** 滑动快速多选：查找全局坐标命中的卡片索引 */
    int cardIndexAtGlobal(const QPoint &globalPos) const;
    /** 滑动快速多选：将卡片加入 / 移出选中集合（只改这一张） */
    void selectCardDuringDrag(int idx);
    void deselectCardDuringDrag(int idx);
    void deleteSelected();
    void backupSelected();
    void importFiles();
    void importPaths(const QStringList &paths);
    void deleteEntry(const Entry &entry);
    void backupWorlds(const QStringList &worlds);
    /** 把某个存档发送快捷启动到桌面（点桌面图标直接进这个存档） */
    void createSaveShortcut(const QString &saveName);
    void onBackupFinished();
    void openEntry(const Entry &entry);
    void updateEmptyState(int visibleCount);
    void setBusy(bool busy);
    void onViewModeChanged(ContentViewSwitch::ViewMode mode);

    Kind m_kind;
    QString m_instanceId;
    QVector<Entry> m_entries;

    // 顶部筛选
    QLineEdit *m_searchEdit = nullptr;
    ContentViewSwitch *m_viewSwitch = nullptr;
    QComboBox *m_timeCombo = nullptr;
    QComboBox *m_sizeCombo = nullptr;
    QComboBox *m_sortCombo = nullptr;
    QLabel *m_statsLabel = nullptr;
    /** 安卓端数据包按存档世界管理：世界选择器与当前世界名 */
    QComboBox *m_worldCombo = nullptr;
    QString m_worldName;

    // 中间列表
    QScrollArea *m_scrollArea = nullptr;
    QWidget *m_cardContainer = nullptr;
    QLabel *m_emptyLabel = nullptr;
    int m_viewMode = 0;

    // 底部操作栏
    QPushButton *m_selectAllBtn = nullptr;
    QPushButton *m_deleteSelectedBtn = nullptr;
    QPushButton *m_backupSelectedBtn = nullptr;
    QPushButton *m_importBtn = nullptr;
    QPushButton *m_backupAllBtn = nullptr;
    QPushButton *m_refreshBtn = nullptr;
    QPushButton *m_installNewBtn = nullptr;

    QString m_search;
    int m_timeFilter = 0;
    int m_sizeFilter = 0;
    int m_sortMode = 4; // 默认时间新→旧
    int m_visibleCount = 0;

    // 选中状态（按磁盘文件名记录，排序 / 搜索后仍能对上卡片）
    QVector<Entry> m_visibleEntries;
    QList<QWidget *> m_cardWidgets;
    QHash<QString, CardSelectionOverlay *> m_selectionOverlays;
    QSet<QString> m_selectedNames;
    bool m_dragSelectActive = false;
    bool m_dragMoved = false;
    QPoint m_dragPressPos;
    int m_dragAnchorIdx = -1;
    int m_dragLastHoverIdx = -1;

    QFutureWatcher<QString> m_backupWatcher;
    bool m_busy = false;
    int m_backupDone = 0;
};

#endif // RUSTINSTANCECONTENTPAGE_H
