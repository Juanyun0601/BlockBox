/**
 * @file   RustInstanceAssistantContentPage.h
 * @brief  Rust 版实例助手 - 内容页（存档 / 模组 / 资源包 / 光影包 / 数据包 / 截图）
 * @author BlockBox Team
 * @date   2026-12-26
 *
 * 实例助手小窗只有 450px 宽，不复用宽屏的内容页，改为单列紧凑卡片：
 * 顶部分类标签 + 搜索 / 排序，中间是每项一张的操作卡片，底部是当前分类的常用操作。
 * 目录仍是 HORIZON_HOME 下的 saves / mods / resourcepacks / shaderpacks / datapacks /
 * screenshots，和「实例管理 > 存档与内容」看到的是同一批文件。
 */

#ifndef RUSTINSTANCEASSISTANTCONTENTPAGE_H
#define RUSTINSTANCEASSISTANTCONTENTPAGE_H

#include <QDateTime>
#include <QFutureWatcher>
#include <QList>
#include <QString>
#include <QVector>
#include <QWidget>

class QComboBox;
class QFileInfo;
class QLabel;
class QLineEdit;
class QPushButton;
class QScrollArea;
class QVBoxLayout;

class RustInstanceAssistantContentPage : public QWidget
{
    Q_OBJECT

public:
    /** 分类顺序与实例管理里的内容页保持一致 */
    enum Kind {
        Saves = 0,
        Mods,
        ResourcePacks,
        ShaderPacks,
        DataPacks,
        Screenshots
    };
    Q_ENUM(Kind)

    explicit RustInstanceAssistantContentPage(QWidget *parent = nullptr);

    void setInstanceId(const QString &instanceId);
    QString instanceId() const { return m_instanceId; }

    void setKind(Kind kind);
    Kind kind() const { return m_kind; }

    /** 重新扫描当前分类的目录并重建卡片 */
    void refresh();

signals:
    /** 内容有变化（导入 / 删除 / 启用停用 / 备份 / 恢复） */
    void changed();
    /** 请求去「资源」页下载新资源：category 取 RustResourcesPage::Category 的整数值 */
    void browseRequested(int category);

private:
    struct Entry
    {
        QString name;        ///< 磁盘上的真实文件名（停用时带 .disabled）
        QString displayName; ///< 显示名（去掉 .disabled）
        bool isDir = false;
        bool enabled = true;
        qint64 size = 0; ///< 文件夹为 -1
        QDateTime modified;
    };

    void initUI();
    void applyThemeStyles();
    QString title() const;
    QString targetDir() const;
    QString searchPlaceholder() const;
    QString importFilter() const;
    bool isDisableable() const;
    int browseCategory() const;
    bool acceptEntry(const QFileInfo &info) const;
    QString displayNameOf(const QString &fileName) const;
    QString entryPath(const Entry &entry) const;
    QString entryMetaText(const Entry &entry) const;

    void scanEntries();
    void applyFilterAndSort();
    void rebuildCards();
    QWidget *buildCard(const Entry &entry);
    void updateStatsLabel();
    void updateBottomBar();
    void setBusy(bool busy);

    void toggleEntry(const Entry &entry);
    void renameEntry(const Entry &entry);
    void deleteEntry(const Entry &entry);
    void backupWorlds(const QStringList &worlds);
    void restoreWorld(const QString &worldName, const QString &backupPath);
    void importFiles();
    void openEntryFolder(const Entry &entry);
    void openEntry(const Entry &entry);
    void showEntryMenu(const Entry &entry, QWidget *anchor);
    void onBackupFinished();

    QString m_instanceId;
    Kind m_kind = Saves;
    QString m_search;
    int m_sortMode = 0; ///< 0 名称 1 最近修改 2 大小从大到小

    QList<Entry> m_entries;
    QVector<Entry> m_visibleEntries;

    QList<QPushButton *> m_tabButtons;
    QLineEdit *m_searchEdit = nullptr;
    QComboBox *m_sortCombo = nullptr;
    QLabel *m_statsLabel = nullptr;
    QScrollArea *m_scrollArea = nullptr;
    QWidget *m_cardContainer = nullptr;
    QVBoxLayout *m_cardLayout = nullptr;
    QLabel *m_emptyLabel = nullptr;

    QPushButton *m_backupAllBtn = nullptr;
    QPushButton *m_importBtn = nullptr;
    QPushButton *m_installBtn = nullptr;
    QPushButton *m_openDirBtn = nullptr;

    QFutureWatcher<QString> m_backupWatcher;
    bool m_busy = false;
    int m_backupPendingCount = 0;
};

#endif // RUSTINSTANCEASSISTANTCONTENTPAGE_H
