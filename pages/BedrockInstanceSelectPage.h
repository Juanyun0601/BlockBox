/**
 * @file   BedrockInstanceSelectPage.h
 * @brief  基岩版实例选择页 — 布局与交互同步 Java 版实例选择页
 * @author BlockBox Team
 *
 * 顶部工具条（视图切换 / 分组 / 数据目录 / 新建与导入）+ 列表/瀑布流双视图；
 * 列表视图支持按游戏版本分组与折叠。
 * 点击启动后由 MainWindow 调用 BedrockInstanceManager::activateInstance
 * 建立数据联接，再调用 BedrockLauncher 启动 UWP 基岩版。
 */

#pragma once

#include <QFutureWatcher>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMap>
#include <QPushButton>
#include <QScrollArea>
#include <QSet>
#include <QShowEvent>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QVector>
#include <QWidget>

#include "../components/ContentViewSwitch.h"
#include "../layouts/MasonryLayout.h"
#include "utils/bedrock/BedrockInstanceManager.h"

class QComboBox;

class BedrockInstanceSelectPage : public QWidget
{
    Q_OBJECT

public:
    explicit BedrockInstanceSelectPage(QWidget *parent = nullptr);

    void refresh();

signals:
    void backRequested();
    void launchRequested(const QString &instanceId);

protected:
    void showEvent(QShowEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void onViewModeChanged(ContentViewSwitch::ViewMode mode);
    void onGroupModeChanged(int index);
    void onCreateInstanceClicked();
    void onImportInstanceClicked();
    void onOpenDataDirClicked();
    void onAsyncSizesCalculated();
    void onManagerChanged();

private:
    enum GroupMode { GroupNone = 0, GroupVersion = 1 };

    void initUI();
    void initRightMainBar();
    void rebuildCards();
    void rebuildMasonry();
    void clearMasonry();
    void addListCard(const BedrockInstance &inst, QListWidget *listWidget);
    void addMasonryCard(const BedrockInstance &inst);
    QWidget *buildMasonryCard(const BedrockInstance &inst, QWidget *parent);
    void addGroupHeader(const QString &groupKey, const QString &title, int count);
    void launchInstance(const QString &id);
    void renameInstance(const QString &id);
    void deleteInstance(const QString &id);
    void openInstanceFolder(const QString &id);
    static QMap<QString, qint64> calculateSizesStatic(const QStringList &dirs);
    void startAsyncSizeCalculation();

    // 布局
    QHBoxLayout *m_mainLayout;

    QVBoxLayout *m_rightLayout;
    QHBoxLayout *m_topLayout;
    ContentViewSwitch *m_viewSwitch;
    QComboBox *m_groupCombo = nullptr;
    GroupMode m_groupMode = GroupVersion;
    QSet<QString> m_collapsedGroups;
    int m_viewMode;   // 0=列表式, 1=瀑布流

    QScrollArea *m_instanceScrollArea;
    QWidget *m_instanceContainer;
    QListWidget *m_instanceListWidget;
    QWidget *m_masonryContainer;
    MasonryLayout *m_masonryLayout;
    QStackedWidget *m_viewStack;   // 0=列表 1=瀑布流 2=空状态
    QWidget *m_emptyState;

    // 数据
    QMap<QString, QList<QLabel *>> m_sizeLabels; // 实例ID -> 大小标签（列表/瀑布流各一份）
    QFutureWatcher<QMap<QString, qint64>> m_sizeWatcher;
    bool m_shown = false;
    bool m_versionResolved = false;
    QString m_installedVersion;
};
