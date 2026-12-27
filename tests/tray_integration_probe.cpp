/**
 * @file   tray_integration_probe.cpp
 * @brief  托盘快捷菜单接进真实主窗口后的集成探针
 *
 * 覆盖：
 *   1. 真实 MainWindow 里能创建托盘图标与托盘弹窗；
 *   2. 模拟托盘右键（activated -> Context）能弹出卡片；
 *   3. 点按卡片里的资源中心 / 实例管理 / 下载任务 / AI 助手 / 内存优化 / 打开设置，
 *      主窗口会被叫回来并切到对应页面；
 *   4. 主窗口隐藏时，点「显示主界面」能把窗口叫回来；
 *   5. 卡片顶部版本名跟着 MainWindow 的版本走。
 */

#include "mainwindow.h"
#include "components/SystemTray.h"
#include "components/TrayPopup.h"
#include "utils/ThemeManager.h"

#include <QAbstractButton>
#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QLabel>
#include <QSettings>
#include <QSystemTrayIcon>
#include <QVector>

#include <cstdio>

namespace {

int g_failures = 0;

void expect(const char *label, bool condition)
{
    fprintf(stderr, "[probe] %-56s %s\n", label, condition ? "OK" : "FAIL");
    fflush(stderr);
    if (!condition)
        ++g_failures;
}

void pump(int ms)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < ms)
        QApplication::processEvents(QEventLoop::AllEvents, 20);
}

QString titleText(MainWindow *w)
{
    QLabel *title = w ? w->findChild<QLabel *>(QStringLiteral("titleLabel")) : nullptr;
    return title ? title->text() : QString();
}

TrayPopup *visibleTrayPopup()
{
    for (QWidget *widget : QApplication::topLevelWidgets()) {
        auto *popup = qobject_cast<TrayPopup *>(widget);
        if (popup && popup->isVisible())
            return popup;
    }
    return nullptr;
}

QAbstractButton *findActionButton(TrayPopup *popup, TrayAction action)
{
    if (!popup)
        return nullptr;
    for (QAbstractButton *button : popup->findChildren<QAbstractButton *>()) {
        const QVariant value = button->property("trayAction");
        if (value.isValid() && static_cast<TrayAction>(value.toInt()) == action)
            return button;
    }
    return nullptr;
}

bool openTrayPopup(QSystemTrayIcon *icon)
{
    if (!icon)
        return false;
    const bool ok = QMetaObject::invokeMethod(
        icon, "activated", Qt::DirectConnection,
        Q_ARG(QSystemTrayIcon::ActivationReason, QSystemTrayIcon::Context));
    if (!ok)
        fprintf(stderr, "[probe] 无法触发托盘 activated(Context)\n");
    pump(150);
    return ok;
}

void clickAction(QSystemTrayIcon *icon, TrayAction action)
{
    TrayPopup *popup = visibleTrayPopup();
    if (!popup) {
        openTrayPopup(icon);
        popup = visibleTrayPopup();
    }
    QAbstractButton *button = findActionButton(popup, action);
    expect("弹窗里能找到指定入口", button != nullptr);
    if (button) {
        button->click();
        pump(500);
    }
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("BlockBox"));
    QCoreApplication::setApplicationName(QStringLiteral("BlockBox"));

    const QString outDir = QStringLiteral("D:/BlockBox/_out/tray_popup_probe");
    QDir().mkpath(outDir);
    const QString settingsDir = outDir + QStringLiteral("/integration_settings");
    QDir().mkpath(settingsDir);
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir);

    ThemeManager::instance()->setTheme(&app, ThemeManager::LightTheme);
    ThemeManager::instance()->setThemeColor(QStringLiteral("#2E7D32"));
    qRegisterMetaType<QSystemTrayIcon::ActivationReason>();
    pump(150);

    if (!SystemTray::isAvailable()) {
        fprintf(stderr, "[probe] 当前环境没有系统托盘，跳过集成探针\n");
        return 0;
    }

    MainWindow w;
    w.resize(1280, 820);
    w.show();
    pump(1500);

    SystemTray *tray = w.findChild<SystemTray *>();
    expect("真实主窗口创建了托盘对象", tray != nullptr);
    QSystemTrayIcon *icon = tray ? tray->findChild<QSystemTrayIcon *>() : nullptr;
    expect("托盘对象里有系统托盘图标", icon != nullptr);
    if (!tray || !icon) {
        fprintf(stderr, "[probe] failures=%d\n", g_failures);
        return 1;
    }

    expect("托盘图标已显示", icon->isVisible());

    // 模拟右键：弹出卡片
    expect("模拟托盘右键 activated(Context) 成功", openTrayPopup(icon));
    TrayPopup *popup = visibleTrayPopup();
    expect("托盘右键后弹出自绘卡片", popup != nullptr);
    if (!popup) {
        fprintf(stderr, "[probe] failures=%d\n", g_failures);
        return 1;
    }

    QLabel *subtitle = popup->findChild<QLabel *>(QStringLiteral("traySubtitle"));
    expect("卡片副标题包含当前版本名",
           subtitle && subtitle->text().contains(QStringLiteral("Java版")));

    const int buttonCount = [popup]() {
        int count = 0;
        for (QAbstractButton *button : popup->findChildren<QAbstractButton *>()) {
            if (button->property("trayAction").isValid())
                ++count;
        }
        return count;
    }();
    expect("集成后的快捷菜单仍有 10 个入口", buttonCount == 10);

    // 各常用入口切页（不触发真正启动 / 退出 / 联网检查）
    auto checkNavigation = [&](TrayAction action, const QString &expectTitle,
                               const char *label) {
        clickAction(icon, action);
        const QString title = titleText(&w);
        fprintf(stderr, "[probe] %s -> title=%s\n", label, title.toLocal8Bit().constData());
        expect(label, title.contains(expectTitle));
    };

    checkNavigation(TrayAction::OpenResources, QStringLiteral("资源"), "点资源中心切到资源页");
    checkNavigation(TrayAction::OpenInstanceManager, QStringLiteral("选择实例"),
                    "点实例管理切到实例列表");
    checkNavigation(TrayAction::OpenTaskList, QStringLiteral("任务列表"),
                    "点下载任务切到任务列表");
    checkNavigation(TrayAction::OpenAiAssistant, QStringLiteral("AI 助手"),
                    "点 AI 助手切到 AI 页面");
    checkNavigation(TrayAction::OpenMemoryOptimize, QStringLiteral("内存优化"),
                    "点内存优化切到内存优化页");
    checkNavigation(TrayAction::OpenSettings, QStringLiteral("设置"),
                    "点打开设置切到设置页");

    // 主窗口隐藏后，从托盘卡片点「显示主界面」应把它叫回来
    w.hide();
    pump(200);
    expect("主窗口已隐藏", !w.isVisible());
    openTrayPopup(icon);
    expect("主窗口隐藏时仍能弹出托盘卡片", visibleTrayPopup() != nullptr);
    clickAction(icon, TrayAction::ShowWindow);
    expect("点显示主界面后主窗口回到前台", w.isVisible());

    fprintf(stderr, "[probe] failures=%d\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
