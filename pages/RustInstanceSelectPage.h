/**
 * @file   RustInstanceSelectPage.h
 * @brief  Rust 版（Horizon）实例选择页 — 布局与 Java / 基岩版实例页一致
 * @author BlockBox Team
 * @date   2026-12-06
 *
 * 数据来自 HorizonInstanceManager，每个实例是一套 HORIZON_HOME；
 * 版本本体共享，卡片上直接标出「版本 / 是否准备好资源 / 上次游玩 / 占用」。
 */

#ifndef RUSTINSTANCESELECTPAGE_H
#define RUSTINSTANCESELECTPAGE_H

#include <QFutureWatcher>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMap>
#include <QPushButton>
#include <QResizeEvent>
#include <QShowEvent>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QVector>
#include <QWidget>

#include "components/ContentViewSwitch.h"
#include "layouts/MasonryLayout.h"
#include "utils/horizon/HorizonInstanceManager.h"

class RustInstanceSelectPage : public QWidget
{
    Q_OBJECT

public:
    explicit RustInstanceSelectPage(QWidget *parent = nullptr);

    void refresh();

signals:
    void launchRequested(const QString &instanceId);
    void manageBuildsRequested();
    void healthCheckRequested(const QString &instanceId);
    /** 打开该实例的实例设置（与 Java 版实例设置同一套界面） */
    void settingsRequested(const QString &instanceId);
    /** 打开该实例的日志与诊断 */
    void logsRequested(const QString &instanceId);
    /** 打开该实例的存档与内容 */
    void savesRequested(const QString &instanceId);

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

private:
    void initUI();
    void initLeftSidebar();
    void initRightMainBar();
    void rebuildCards();
    void rebuildMasonry();
    void clearMasonry();
    void addListCard(const HorizonInstance &inst, QListWidget *listWidget);
    QWidget *buildMasonryCard(const HorizonInstance &inst, QWidget *parent);
    void addMasonryCard(const HorizonInstance &inst);
    void launchInstance(const QString &id);
    void renameInstance(const QString &id);
    void deleteInstance(const QString &id);
    void openInstanceFolder(const QString &id);
    /** 实例卡片上的「更多」：日志与诊断 / 存档与内容 */
    void showInstanceMenu(const QString &id, QWidget *anchor);
    void updateLeftBubbleGeometry();
    void slideHighlightTo(QPushButton *target);
    static QMap<QString, qint64> calculateSizesStatic(const QStringList &instanceIds);
    void startAsyncSizeCalculation();
    QString stateText(const HorizonInstance &inst) const;

    QHBoxLayout *m_mainLayout = nullptr;
    QVBoxLayout *m_leftLayout = nullptr;
    QWidget *m_leftWidget = nullptr;
    QWidget *m_folderHighlight = nullptr;

    QVBoxLayout *m_rightLayout = nullptr;
    QHBoxLayout *m_topLayout = nullptr;
    ContentViewSwitch *m_viewSwitch = nullptr;
    int m_viewMode = 0;

    QListWidget *m_instanceListWidget = nullptr;
    QWidget *m_masonryContainer = nullptr;
    MasonryLayout *m_masonryLayout = nullptr;
    QStackedWidget *m_viewStack = nullptr;
    QWidget *m_emptyState = nullptr;

    QMap<QString, QList<QLabel *>> m_sizeLabels;
    QFutureWatcher<QMap<QString, qint64>> m_sizeWatcher;

    static constexpr int kBubbleWidth = 200;
    static constexpr int kBubbleMargin = 10;
};

#endif // RUSTINSTANCESELECTPAGE_H
