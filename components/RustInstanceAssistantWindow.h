/**
 * @file   RustInstanceAssistantWindow.h
 * @brief  Rust 版实例助手窗口（450px 悬浮小窗：首页 / AI助手 / 内容 / 日志 / 设置）
 * @author BlockBox Team
 * @date   2026-12-26
 *
 * 对齐 Java 版 / 基岩版实例助手的窗口形态，标签按 Rust 版（Horizon）的能力组织：
 *   0 首页   —— RustInstanceAssistantHomePage（状态 + 启动 + 统计 + 快捷操作）
 *   1 AI助手 —— AiChatPage（紧凑、仅聊天、可截图游戏画面）
 *   2 内容   —— RustInstanceAssistantContentPage（存档 / 模组 / 资源包 / 光影 / 数据包 / 截图）
 *   3 日志   —— RustInstanceLogPage（游戏日志 / 启动日志 / 崩溃原因 / 复制诊断）
 *   4 设置   —— RustInstanceSettingsPage（实例设置 + 升级回滚 + 备份维护）
 */

#ifndef RUSTINSTANCEASSISTANTWINDOW_H
#define RUSTINSTANCEASSISTANTWINDOW_H

#include <QEasingCurve>
#include <QList>
#include <QPropertyAnimation>
#include <QString>
#include <QWidget>

class AiChatPage;
class QHBoxLayout;
class QPushButton;
class QScrollArea;
class QStackedWidget;
class QVBoxLayout;
class RustInstanceAssistantContentPage;
class RustInstanceAssistantHomePage;
class RustInstanceLogPage;
class RustInstanceSettingsPage;

class RustInstanceAssistantWindow : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(int highlightPos READ highlightPos WRITE setHighlightPos)

public:
    enum Tab {
        Home = 0,
        AiChat,
        Content,
        Logs,
        Settings,
        TabCount
    };
    Q_ENUM(Tab)

    explicit RustInstanceAssistantWindow(QWidget *parent = nullptr);
    ~RustInstanceAssistantWindow() override;

    int highlightPos() const { return m_highlightPos; }
    void setHighlightPos(int pos);

    /** 注入当前 Rust 实例 ID，同步到所有子页面 */
    void setInstanceId(const QString &instanceId);
    QString instanceId() const { return m_instanceId; }

    /** 切换标签（0 首页 1 AI助手 2 内容 3 日志 4 设置） */
    void switchToTab(int index);
    int currentTab() const { return m_currentIndex; }

signals:
    void launchRequested(const QString &instanceId);
    void healthCheckRequested(const QString &instanceId);
    void upgradeRequested(const QString &instanceId);
    void rollbackRequested(const QString &instanceId);
    void prepareRequested(const QString &instanceId);
    void manageBuildsRequested(const QString &instanceId);
    void accountRequested();
    void instanceRemoved(const QString &instanceId);
    void browseResourcesRequested(int category);

protected:
    void showEvent(QShowEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void onManagerChanged();

private:
    void initUI();
    void applyThemeStyles();
    QPushButton *createNavButton(const QString &text, int index);
    void updateHighlightGeometry();
    void ensureTabVisible(int index);
    void refreshWindowTitle();

    void buildHomePage(QWidget *page);
    void buildAiChatPage(QWidget *page);
    void buildContentPage(QWidget *page);
    void buildLogsPage(QWidget *page);
    void buildSettingsPage(QWidget *page);

    QVBoxLayout *m_mainLayout = nullptr;
    QWidget *m_navBar = nullptr;
    QScrollArea *m_scrollArea = nullptr;
    QWidget *m_navContainer = nullptr;
    QHBoxLayout *m_navLayout = nullptr;
    QWidget *m_selectionHighlight = nullptr;
    QStackedWidget *m_stackedWidget = nullptr;
    QList<QPushButton *> m_navButtons;
    QPropertyAnimation *m_highlightAnim = nullptr;

    int m_currentIndex = 0;
    int m_highlightPos = 0;

    RustInstanceAssistantHomePage *m_homePage = nullptr;
    AiChatPage *m_aiChatPage = nullptr;
    RustInstanceAssistantContentPage *m_contentPage = nullptr;
    RustInstanceLogPage *m_logPage = nullptr;
    RustInstanceSettingsPage *m_settingsPage = nullptr;

    QString m_instanceId;
};

#endif // RUSTINSTANCEASSISTANTWINDOW_H
