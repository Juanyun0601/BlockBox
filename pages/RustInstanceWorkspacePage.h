/**
 * @file   RustInstanceWorkspacePage.h
 * @brief  Rust 版实例工作区：概览 / 设置 / 存档 / 模组 / 资源包 / 光影包 / 数据包 / 日志
 * @author BlockBox Team
 * @date   2026-12-18
 *
 * 子导航不再自绘：和 Java 版一样走左侧悬浮的 SubNavPanel（SideBar 的实例管理分组
 * 在 Rust 版下换成这些子项），这里只负责按子项切换内容页。
 */

#ifndef RUSTINSTANCEWORKSPACEPAGE_H
#define RUSTINSTANCEWORKSPACEPAGE_H

#include <QFutureWatcher>
#include <QString>
#include <QWidget>

class OutlinedLabel;
class QLabel;
class QPushButton;
class QStackedWidget;
class RustInstanceSettingsPage;
class StarlingSettingsPage;
class RustInstanceContentPage;
class RustInstanceLogPage;
struct ResourceReference;

class RustInstanceWorkspacePage : public QWidget
{
    Q_OBJECT

public:
    enum Tab {
        Overview = 0,
        Settings,
        Saves,
        Mods,
        ResourcePacks,
        ShaderPacks,
        DataPacks,
        Screenshots,
        Logs,
        TabCount
    };
    Q_ENUM(Tab)

    explicit RustInstanceWorkspacePage(QWidget *parent = nullptr);

    void setInstanceId(const QString &instanceId);
    QString instanceId() const { return m_instanceId; }
    void setTab(int tab);
    int currentTab() const { return m_currentTab; }
    void refresh();

    /** 子导航搜索框分发：转发给当前子页 */
    Q_INVOKABLE void applyPageFilter(const QString &query);

    static QString tabTitle(int tab);

signals:
    void launchRequested(const QString &instanceId);
    void healthCheckRequested(const QString &instanceId);
    void upgradeRequested(const QString &instanceId);
    void rollbackRequested(const QString &instanceId);
    void prepareRequested(const QString &instanceId);
    void accountRequested();
    void skinsRequested();
    void instanceRemoved(const QString &instanceId);
    void browseResourcesRequested(int category);
    void askAiRequested(const ResourceReference &ref);

private slots:
    void onManagerChanged();
    void onGameStateChanged();
    void onSizeCalculated();

private:
    void initUI();
    QWidget *buildOverviewPage();
    void refreshOverview();
    void updateLaunchButton();
    void startSizeCalculation();
    QString stateText(const QString &instanceId) const;
    bool isRunning(const QString &instanceId) const;
    RustInstanceContentPage *contentPageForTab(int tab) const;

    QString m_instanceId;
    int m_currentTab = Overview;
    QString m_filterQuery;

    QStackedWidget *m_stack = nullptr;

    RustInstanceSettingsPage *m_settingsPage = nullptr;
    StarlingSettingsPage *m_starlingSettingsPage = nullptr;
    RustInstanceContentPage *m_savesPage = nullptr;
    RustInstanceContentPage *m_modsPage = nullptr;
    RustInstanceContentPage *m_rpPage = nullptr;
    RustInstanceContentPage *m_spPage = nullptr;
    RustInstanceContentPage *m_dpPage = nullptr;
    RustInstanceContentPage *m_screenshotsPage = nullptr;
    RustInstanceLogPage *m_logPage = nullptr;

    // 概览页（对齐 Java 版 InstanceOverviewPage）
    QLabel *m_ovIcon = nullptr;
    OutlinedLabel *m_ovName = nullptr;
    QLabel *m_ovVersion = nullptr;
    QLabel *m_ovState = nullptr;
    QLabel *m_ovLastPlayed = nullptr;
    QPushButton *m_ovLaunchBtn = nullptr;
    QLabel *m_modCount = nullptr;
    QLabel *m_rpCount = nullptr;
    QLabel *m_spCount = nullptr;
    QLabel *m_savesCount = nullptr;
    QLabel *m_dpCount = nullptr;
    QLabel *m_sizeLabel = nullptr;
    QLabel *m_pathLabel = nullptr;

    QFutureWatcher<qint64> m_sizeWatcher;
    QString m_sizeTargetId;
};

#endif // RUSTINSTANCEWORKSPACEPAGE_H
