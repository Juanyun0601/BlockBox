/**
 * @file   RustInstanceAssistantWindow.cpp
 * @brief  Rust 版实例助手窗口实现
 * @author BlockBox Team
 * @date   2026-12-26
 */
#include "RustInstanceAssistantWindow.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QShowEvent>
#include <QStackedWidget>
#include <QVBoxLayout>

#include "pages/AiChatPage.h"
#include "pages/RustInstanceAssistantContentPage.h"
#include "pages/RustInstanceAssistantHomePage.h"
#include "pages/RustInstanceLogPage.h"
#include "pages/settings/RustInstanceSettingsPage.h"
#include "utils/ThemeManager.h"
#include "utils/horizon/HorizonInstanceManager.h"
#include "utils/horizon/HorizonPaths.h"

RustInstanceAssistantWindow::RustInstanceAssistantWindow(QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle(tr("Rust 版实例助手"));
    setWindowFlags(Qt::Window | Qt::WindowCloseButtonHint);
    setFixedWidth(450);
    setMinimumHeight(520);
    resize(450, 720);

    initUI();
    applyThemeStyles();

    connect(ThemeManager::instance(), &ThemeManager::themeColorChanged,
            this, &RustInstanceAssistantWindow::applyThemeStyles);
    connect(ThemeManager::instance(), &ThemeManager::themeChanged,
            this, &RustInstanceAssistantWindow::applyThemeStyles);
    connect(HorizonInstanceManager::instance(), &HorizonInstanceManager::changed,
            this, &RustInstanceAssistantWindow::onManagerChanged);
}

RustInstanceAssistantWindow::~RustInstanceAssistantWindow() = default;

void RustInstanceAssistantWindow::setHighlightPos(int pos)
{
    m_highlightPos = pos;
    if (m_selectionHighlight)
        m_selectionHighlight->move(pos, (m_navContainer ? m_navContainer->height() : 0) - 3);
}

void RustInstanceAssistantWindow::setInstanceId(const QString &instanceId)
{
    m_instanceId = instanceId;

    if (m_homePage)
        m_homePage->setInstanceId(m_instanceId);
    if (m_contentPage)
        m_contentPage->setInstanceId(m_instanceId);
    if (m_logPage)
        m_logPage->setInstanceId(m_instanceId);
    if (m_settingsPage)
        m_settingsPage->setInstanceId(m_instanceId);

    if (m_aiChatPage) {
        const HorizonInstance instance =
            HorizonInstanceManager::instance()->instanceById(m_instanceId);
        if (!instance.id.isEmpty()) {
            m_aiChatPage->setInstanceContext(HorizonPaths::instanceDir(instance.id),
                                             HorizonPaths::gameVersionOfTag(instance.tag),
                                             QStringLiteral("Horizon"));
        }
    }
    refreshWindowTitle();
}

void RustInstanceAssistantWindow::initUI()
{
    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);
    m_mainLayout->setSpacing(0);

    // ── 顶部导航栏（与 Java / 基岩版实例助手同一套横向滚动 + 高亮条）──
    m_navBar = new QWidget(this);
    m_navBar->setObjectName(QStringLiteral("rustAssistantNavBar"));
    QVBoxLayout *navBarLayout = new QVBoxLayout(m_navBar);
    navBarLayout->setContentsMargins(0, 0, 0, 0);
    navBarLayout->setSpacing(0);

    m_scrollArea = new QScrollArea(m_navBar);
    m_scrollArea->setObjectName(QStringLiteral("rustAssistantNavScroll"));
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scrollArea->setStyleSheet(QStringLiteral(
        "QScrollArea { background: transparent; border: none; }"
        "QScrollArea > QWidget > QWidget { background: transparent; }"));

    m_navContainer = new QWidget();
    m_navContainer->setObjectName(QStringLiteral("rustAssistantNavContainer"));
    m_navLayout = new QHBoxLayout(m_navContainer);
    m_navLayout->setContentsMargins(4, 0, 4, 0);
    m_navLayout->setSpacing(2);

    const QStringList navItems = {tr("首页"), tr("AI助手"), tr("内容"), tr("日志"), tr("设置")};
    for (int i = 0; i < navItems.size(); ++i) {
        QPushButton *btn = createNavButton(navItems.at(i), i);
        m_navButtons.append(btn);
        m_navLayout->addWidget(btn);
    }
    m_scrollArea->setWidget(m_navContainer);
    navBarLayout->addWidget(m_scrollArea);

    m_selectionHighlight = new QWidget(m_navContainer);
    m_selectionHighlight->setObjectName(QStringLiteral("rustAssistantHighlight"));
    m_selectionHighlight->setFixedHeight(3);
    m_selectionHighlight->raise();

    m_mainLayout->addWidget(m_navBar);

    // ── 标签页面 ──
    m_stackedWidget = new QStackedWidget();
    m_stackedWidget->setObjectName(QStringLiteral("rustAssistantStackedWidget"));
    for (int i = 0; i < navItems.size(); ++i) {
        QWidget *page = new QWidget();
        page->setObjectName(QStringLiteral("rustAssistantPage%1").arg(i));
        m_stackedWidget->addWidget(page);
        if (i == Home)
            buildHomePage(page);
        else if (i == AiChat)
            buildAiChatPage(page);
        else if (i == Content)
            buildContentPage(page);
        else if (i == Logs)
            buildLogsPage(page);
        else if (i == Settings)
            buildSettingsPage(page);
    }
    m_mainLayout->addWidget(m_stackedWidget, 1);

    m_highlightAnim = new QPropertyAnimation(this, "highlightPos", this);
    m_highlightAnim->setDuration(250);
    m_highlightAnim->setEasingCurve(QEasingCurve::OutCubic);

    if (!m_navButtons.isEmpty())
        m_navButtons.first()->setChecked(true);
    m_stackedWidget->setCurrentIndex(Home);
}

void RustInstanceAssistantWindow::applyThemeStyles()
{
    if (m_stackedWidget) {
        m_stackedWidget->setStyleSheet(ThemeManager::instance()->resolveTokens(QStringLiteral(
            "QStackedWidget#rustAssistantStackedWidget { background: @BG_BASE@; border: none; }")));
    }
    if (m_navBar) {
        m_navBar->setStyleSheet(ThemeManager::instance()->resolveTokens(QStringLiteral(
            "QWidget#rustAssistantNavBar { background: @BG_BASE@; border-bottom: 1px solid @BORDER@; }")));
    }
    if (m_selectionHighlight) {
        m_selectionHighlight->setStyleSheet(ThemeManager::instance()->resolveTokens(QStringLiteral(
            "QWidget#rustAssistantHighlight { background: @PRIMARY@; border-radius: 2px; }")));
    }

    const QString btnStyle = ThemeManager::instance()->resolveTokens(QStringLiteral(
        "QPushButton {"
        "  border: none;"
        "  border-radius: 6px;"
        "  padding: 4px 12px;"
        "  font-size: 12px;"
        "  font-weight: 500;"
        "  color: @TEXT_SECONDARY@;"
        "  background: transparent;"
        "}"
        "QPushButton:hover {"
        "  background: @BG_HOVER@;"
        "}"
        "QPushButton:checked {"
        "  color: @PRIMARY@;"
        "  font-weight: 600;"
        "}"));
    for (QPushButton *btn : m_navButtons)
        btn->setStyleSheet(btnStyle);
}

QPushButton *RustInstanceAssistantWindow::createNavButton(const QString &text, int index)
{
    QPushButton *btn = new QPushButton(text);
    btn->setObjectName(QStringLiteral("rustAssistantNavBtn%1").arg(index));
    btn->setCheckable(true);
    btn->setFixedHeight(34);
    btn->setCursor(Qt::PointingHandCursor);
    connect(btn, &QPushButton::clicked, this, [this, index]() {
        switchToTab(index);
    });
    return btn;
}

void RustInstanceAssistantWindow::switchToTab(int index)
{
    if (index < 0 || index >= m_navButtons.size())
        return;

    m_currentIndex = index;
    for (int i = 0; i < m_navButtons.size(); ++i)
        m_navButtons.at(i)->setChecked(i == index);
    ensureTabVisible(index);

    if (m_highlightAnim->state() == QPropertyAnimation::Running)
        m_highlightAnim->stop();
    m_highlightAnim->setStartValue(m_highlightPos);
    const int endPos = m_navButtons.at(index)->x() + m_navButtons.at(index)->width() / 2
                       - m_selectionHighlight->width() / 2;
    m_highlightAnim->setEndValue(endPos);
    m_highlightAnim->start();

    m_stackedWidget->setCurrentIndex(index);

    switch (index) {
    case Home:
        if (m_homePage)
            m_homePage->refresh();
        break;
    case Content:
        if (m_contentPage)
            m_contentPage->refresh();
        break;
    case Logs:
        if (m_logPage)
            m_logPage->refresh();
        break;
    case Settings:
        if (m_settingsPage) {
            m_settingsPage->refreshFromManager();
            m_settingsPage->setInstanceId(m_instanceId);
        }
        break;
    default:
        break;
    }
}

void RustInstanceAssistantWindow::updateHighlightGeometry()
{
    if (m_currentIndex < 0 || m_currentIndex >= m_navButtons.size())
        return;
    QPushButton *btn = m_navButtons.at(m_currentIndex);
    int barWidth = btn->width() / 2;
    if (barWidth < 20)
        barWidth = 20;
    m_selectionHighlight->setFixedWidth(barWidth);
    const int x = btn->x() + btn->width() / 2 - barWidth / 2;
    m_selectionHighlight->move(x, m_navContainer->height() - 3);
    m_highlightPos = x;
}

void RustInstanceAssistantWindow::ensureTabVisible(int index)
{
    if (index < 0 || index >= m_navButtons.size())
        return;
    QPushButton *btn = m_navButtons.at(index);
    const int scrollViewWidth = m_scrollArea->viewport()->width();
    const int scrollPos = m_scrollArea->horizontalScrollBar()->value();
    const int btnLeft = btn->x();
    const int btnRight = btn->x() + btn->width();
    if (btnLeft < scrollPos)
        m_scrollArea->horizontalScrollBar()->setValue(btnLeft - 8);
    else if (btnRight > scrollPos + scrollViewWidth)
        m_scrollArea->horizontalScrollBar()->setValue(btnRight - scrollViewWidth + 8);
}

void RustInstanceAssistantWindow::refreshWindowTitle()
{
    const HorizonInstance instance =
        HorizonInstanceManager::instance()->instanceById(m_instanceId);
    if (instance.id.isEmpty()) {
        setWindowTitle(tr("Rust 版实例助手"));
        return;
    }
    const QString name = instance.name.isEmpty() ? instance.id : instance.name;
    setWindowTitle(tr("实例助手 · %1").arg(name));
}

void RustInstanceAssistantWindow::onManagerChanged()
{
    if (m_instanceId.isEmpty())
        return;
    if (!HorizonInstanceManager::instance()->contains(m_instanceId)) {
        // 当前实例被删掉了：收起助手，别让它停在已经不存在的实例上
        m_instanceId.clear();
        close();
        return;
    }
    refreshWindowTitle();
}

void RustInstanceAssistantWindow::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    updateHighlightGeometry();
}

void RustInstanceAssistantWindow::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    updateHighlightGeometry();
}

// ============================================================================
// 标签页面
// ============================================================================

void RustInstanceAssistantWindow::buildHomePage(QWidget *page)
{
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_homePage = new RustInstanceAssistantHomePage(page);
    layout->addWidget(m_homePage, 1);

    connect(m_homePage, &RustInstanceAssistantHomePage::launchRequested,
            this, &RustInstanceAssistantWindow::launchRequested);
    connect(m_homePage, &RustInstanceAssistantHomePage::contentRequested,
            this, [this](int kind) {
                if (m_contentPage)
                    m_contentPage->setKind(static_cast<RustInstanceAssistantContentPage::Kind>(kind));
                switchToTab(Content);
            });
    connect(m_homePage, &RustInstanceAssistantHomePage::logsRequested,
            this, [this]() { switchToTab(Logs); });
    connect(m_homePage, &RustInstanceAssistantHomePage::settingsRequested,
            this, [this]() { switchToTab(Settings); });
}

void RustInstanceAssistantWindow::buildAiChatPage(QWidget *page)
{
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_aiChatPage = new AiChatPage(page);
    m_aiChatPage->setCompactMode(true);
    // 和另外两个实例助手保持一致：只做聊天，并支持把游戏画面截给 AI 看
    m_aiChatPage->setChatOnlyMode(true);
    m_aiChatPage->setGameScreenshotEnabled(true);
    layout->addWidget(m_aiChatPage, 1);
}

void RustInstanceAssistantWindow::buildContentPage(QWidget *page)
{
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_contentPage = new RustInstanceAssistantContentPage(page);
    layout->addWidget(m_contentPage, 1);

    connect(m_contentPage, &RustInstanceAssistantContentPage::browseRequested,
            this, &RustInstanceAssistantWindow::browseResourcesRequested);
    connect(m_contentPage, &RustInstanceAssistantContentPage::changed,
            this, [this]() {
                if (m_homePage)
                    m_homePage->refresh();
            });
}

void RustInstanceAssistantWindow::buildLogsPage(QWidget *page)
{
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_logPage = new RustInstanceLogPage(page);
    m_logPage->setCompactMode(true);
    layout->addWidget(m_logPage, 1);
}

void RustInstanceAssistantWindow::buildSettingsPage(QWidget *page)
{
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_settingsPage = new RustInstanceSettingsPage(page);
    m_settingsPage->setCompactMode(true);
    layout->addWidget(m_settingsPage, 1);

    connect(m_settingsPage, &RustInstanceSettingsPage::upgradeRequested,
            this, &RustInstanceAssistantWindow::upgradeRequested);
    connect(m_settingsPage, &RustInstanceSettingsPage::rollbackRequested,
            this, &RustInstanceAssistantWindow::rollbackRequested);
    connect(m_settingsPage, &RustInstanceSettingsPage::healthCheckRequested,
            this, &RustInstanceAssistantWindow::healthCheckRequested);
    connect(m_settingsPage, &RustInstanceSettingsPage::prepareRequested,
            this, &RustInstanceAssistantWindow::prepareRequested);
    connect(m_settingsPage, &RustInstanceSettingsPage::instanceRemoved,
            this, &RustInstanceAssistantWindow::instanceRemoved);
    connect(m_settingsPage, &RustInstanceSettingsPage::accountRequested,
            this, &RustInstanceAssistantWindow::accountRequested);
    connect(m_settingsPage, &RustInstanceSettingsPage::manageBuildsRequested,
            this, [this]() { emit manageBuildsRequested(m_instanceId); });
    connect(m_settingsPage, &RustInstanceSettingsPage::settingChanged,
            this, [this]() {
                if (m_homePage)
                    m_homePage->refresh();
            });
    connect(m_settingsPage, &RustInstanceSettingsPage::instanceInfoChanged,
            this, [this](const QString &) {
                refreshWindowTitle();
                if (m_homePage)
                    m_homePage->refresh();
            });
}
