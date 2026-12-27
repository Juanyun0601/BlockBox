/**
 * @file   SystemTray.cpp
 * @brief  系统托盘图标与托盘快捷菜单实现
 * @author BlockBox Team
 * @date   2026-11-25
 */
#include "components/SystemTray.h"

#include <QApplication>
#include <QCursor>
#include <QIcon>
#include <QSystemTrayIcon>

#include "components/TrayPopup.h"
#include "utils/AppVersion.h"

namespace {
/// 托盘图标复用软件自己的应用图标（Windows 下 ico 在任务栏与托盘都清晰）
const char kTrayIconPath[] = ":/Images/icon.ico";
}

SystemTray::SystemTray(QObject *parent)
    : QObject(parent)
{
    // 没有托盘服务的环境（手机 / 平板 / 精简 Linux 桌面）什么都不建，
    // 主窗口据此保持「关窗即退出」的老行为
    if (!QSystemTrayIcon::isSystemTrayAvailable())
        return;

    qRegisterMetaType<TrayAction>("TrayAction");

    m_trayIcon = new QSystemTrayIcon(this);

    QIcon icon(QString::fromLatin1(kTrayIconPath));
    if (icon.isNull())
        icon = QApplication::windowIcon();
    m_trayIcon->setIcon(icon);

    // 左键单击 / 双击托盘图标 = 把窗口叫回来；右键 = 弹出自绘快捷菜单
    connect(m_trayIcon, &QSystemTrayIcon::activated, this,
            [this](QSystemTrayIcon::ActivationReason reason) {
                if (reason == QSystemTrayIcon::Trigger
                    || reason == QSystemTrayIcon::DoubleClick) {
                    emit showWindowRequested();
                } else if (reason == QSystemTrayIcon::Context) {
                    showPopup();
                }
            });
    // 点通知本体同样把窗口叫回来（下载完成、提醒这类通知点一下就能看详情）
    connect(m_trayIcon, &QSystemTrayIcon::messageClicked, this,
            &SystemTray::showWindowRequested);

    retranslateUi();
}

SystemTray::~SystemTray()
{
    if (m_trayIcon)
        m_trayIcon->hide();

    // 弹窗是独立的顶层窗口（无父控件），只能自己回收
    delete m_popup;
    m_popup = nullptr;
}

bool SystemTray::isAvailable()
{
    return QSystemTrayIcon::isSystemTrayAvailable();
}

void SystemTray::show()
{
    if (m_trayIcon)
        m_trayIcon->show();
}

void SystemTray::hide()
{
    if (m_trayIcon)
        m_trayIcon->hide();
}

bool SystemTray::isVisible() const
{
    return m_trayIcon && m_trayIcon->isVisible();
}

void SystemTray::showBalloon(const QString &title, const QString &body, int msecs)
{
    if (!m_trayIcon || !m_trayIcon->isVisible())
        return;

    m_trayIcon->showMessage(title, body, QSystemTrayIcon::Information, msecs);
}

void SystemTray::setLaunchHint(const QString &hint)
{
    m_launchHint = hint;
    if (m_popup)
        m_popup->setLaunchHint(hint);
}

void SystemTray::setEditionLabel(const QString &label)
{
    m_editionLabel = label;
    if (m_popup)
        m_popup->setEditionLabel(label);
}

void SystemTray::retranslateUi()
{
    if (!m_trayIcon)
        return;

    if (m_popup)
        m_popup->retranslateUi();
    m_trayIcon->setToolTip(tr("方块盒子 %1\n左键显示主界面，右键打开快捷菜单")
                               .arg(AppVersion::current()));
}

void SystemTray::showPopup()
{
    if (!m_trayIcon)
        return;

    if (!m_popup) {
        m_popup = new TrayPopup();
        connect(m_popup, &TrayPopup::actionRequested, this, &SystemTray::dispatchAction);
        m_popup->retranslateUi();
        m_popup->setEditionLabel(m_editionLabel);
        m_popup->setLaunchHint(m_launchHint);
        m_popup->refreshTheme();
    }

    // 托盘图标通常贴着任务栏：直接在鼠标位置旁弹出，弹窗自己会避开屏幕边缘
    m_popup->popupAt(QCursor::pos());
}

void SystemTray::dispatchAction(TrayAction action)
{
    switch (action) {
    case TrayAction::ShowWindow:
        emit showWindowRequested();
        break;
    case TrayAction::LaunchGame:
        emit launchGameRequested();
        break;
    case TrayAction::OpenInstanceManager:
        emit openInstanceManagerRequested();
        break;
    case TrayAction::OpenResources:
        emit openResourcesRequested();
        break;
    case TrayAction::OpenTaskList:
        emit openTaskListRequested();
        break;
    case TrayAction::OpenAiAssistant:
        emit openAiRequested();
        break;
    case TrayAction::OpenMemoryOptimize:
        emit openMemoryOptimizeRequested();
        break;
    case TrayAction::OpenSettings:
        emit openSettingsRequested();
        break;
    case TrayAction::CheckUpdates:
        emit checkUpdatesRequested();
        break;
    case TrayAction::Quit:
        emit quitRequested();
        break;
    }
}
