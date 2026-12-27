/**
 * @file   tray_popup_probe.cpp
 * @brief  托盘快捷菜单（TrayPopup）视觉 / 交互探针
 *
 * 覆盖：
 *   1. 浅色 / 深色主题截图与尺寸（确认在常见分辨率下能完整显示）；
 *   2. 10 个入口按钮文字齐全，点击各自发出对应的 TrayAction；
 *   3. 主题切换后弹窗重绘（深色截图不是浅色残留）；
 *   4. Esc 收起弹窗；
 *   5. 贴近屏幕右下角弹出时不会跑出可用区域。
 */

#include "components/TrayPopup.h"
#include "utils/ThemeManager.h"

#include <QAbstractButton>
#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QLabel>
#include <QScreen>
#include <QSettings>
#include <QVector>

#include <cstdio>

namespace {

int g_failures = 0;

void expect(const char *label, bool condition)
{
    fprintf(stderr, "[probe] %-54s %s\n", label, condition ? "OK" : "FAIL");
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

bool grab(QWidget *widget, const QString &path)
{
    if (!widget)
        return false;
    const bool ok = widget->grab().save(path);
    fprintf(stderr, "[%s] %s\n", ok ? "ok" : "FAIL", path.toLocal8Bit().constData());
    fflush(stderr);
    return ok;
}

QVector<QAbstractButton *> actionButtons(TrayPopup *popup)
{
    QVector<QAbstractButton *> result;
    for (QAbstractButton *button : popup->findChildren<QAbstractButton *>()) {
        if (button->property("trayAction").isValid())
            result.append(button);
    }
    return result;
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("BlockBox"));
    QCoreApplication::setApplicationName(QStringLiteral("BlockBox"));

    const QString outDir = QStringLiteral("D:/BlockBox/_out/tray_popup_probe");
    QDir().mkpath(outDir);
    const QString settingsDir = outDir + QStringLiteral("/probe_settings");
    QDir().mkpath(settingsDir);
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir);

    ThemeManager *theme = ThemeManager::instance();
    theme->setTheme(&app, ThemeManager::LightTheme);
    theme->setThemeColor(QStringLiteral("#2E7D32"));
    pump(150);

    TrayPopup popup;
    popup.setEditionLabel(QStringLiteral("Java版"));
    popup.setLaunchHint(QStringLiteral("当前实例：1.20.1-Fabric"));
    popup.popupAt(QPoint(0, 0));
    pump(120);

    expect("弹窗弹出后可见", popup.isVisible());
    expect("弹窗宽度在 340~420 之间", popup.width() >= 340 && popup.width() <= 420);

    const QScreen *screen = popup.screen() ? popup.screen() : QGuiApplication::primaryScreen();
    const QRect available = screen ? screen->availableGeometry() : QRect(0, 0, 1280, 720);
    fprintf(stderr, "[probe] popup=%dx%d available=%dx%d\n", popup.width(), popup.height(),
            available.width(), available.height());
    expect("弹窗高度不超过 600", popup.height() <= 600);
    expect("弹窗高度不超过当前屏幕可用高度", popup.height() <= available.height());
    grab(&popup, outDir + QStringLiteral("/tray_light.png"));

    // 入口齐全：主按钮 1 + 宫格 6 + 普通行 2 + 退出 1
    const QVector<QAbstractButton *> buttons = actionButtons(&popup);
    expect("托盘菜单共有 10 个入口", buttons.size() == 10);
    int launchCount = 0;
    int tileCount = 0;
    int rowCount = 0;
    int dangerCount = 0;
    for (QAbstractButton *button : buttons) {
        const int action = button->property("trayAction").toInt();
        switch (static_cast<TrayAction>(action)) {
        case TrayAction::LaunchGame: ++launchCount; break;
        case TrayAction::OpenResources:
        case TrayAction::OpenInstanceManager:
        case TrayAction::OpenTaskList:
        case TrayAction::OpenAiAssistant:
        case TrayAction::OpenMemoryOptimize:
        case TrayAction::CheckUpdates: ++tileCount; break;
        case TrayAction::ShowWindow:
        case TrayAction::OpenSettings: ++rowCount; break;
        case TrayAction::Quit: ++dangerCount; break;
        }
    }
    expect("启动主按钮 1 个", launchCount == 1);
    expect("常用功能宫格 6 个", tileCount == 6);
    expect("窗口与设置行 2 个", rowCount == 2);
    expect("退出入口 1 个", dangerCount == 1);

    // 每个入口点一下都发出自己的动作
    QVector<TrayAction> received;
    QObject::connect(&popup, &TrayPopup::actionRequested, &popup,
                     [&received](TrayAction action) { received.append(action); });
    QVector<TrayAction> expected;
    for (QAbstractButton *button : buttons) {
        expected.append(static_cast<TrayAction>(button->property("trayAction").toInt()));
        button->click();
        pump(15);
    }
    expect("点击 10 个入口发出 10 个动作", received.size() == 10);
    bool allMatch = received.size() == expected.size();
    for (int i = 0; allMatch && i < expected.size(); ++i)
        allMatch = (received.at(i) == expected.at(i));
    expect("每个入口的动作与按钮一一对应", allMatch);

    // 弹窗点入口后自动收起
    expect("点击入口后弹窗自动收起", !popup.isVisible());

    // 深色主题（走 loadTheme：正式设置页也是这条路，会发 themeChanged）
    theme->loadTheme(ThemeManager::DarkTheme);
    theme->setThemeColor(QStringLiteral("#2E7D32"));
    pump(150);
    popup.setLaunchHint(QStringLiteral("当前实例：1.20.1-Fabric"));
    popup.popupAt(QPoint(available.left() + 4, available.top() + 4));
    pump(150);
    expect("深色主题下弹窗可见", popup.isVisible());
    expect("深色主题下高度仍不超过 600", popup.height() <= 600);
    grab(&popup, outDir + QStringLiteral("/tray_dark.png"));

    // 贴屏幕右下角：必须完整落在可用区域里（不出屏）
    popup.hide();
    pump(50);
    popup.popupAt(QPoint(available.right() - 1, available.bottom() - 1));
    pump(150);
    const QRect geometry = popup.geometry();
    fprintf(stderr, "[probe] popup geometry=(%d,%d %dx%d) available=(%d,%d %dx%d)\n",
            geometry.x(), geometry.y(), geometry.width(), geometry.height(),
            available.x(), available.y(), available.width(), available.height());
    expect("右下角弹出时顶部不超出屏幕",
           geometry.top() >= available.top());
    expect("右下角弹出时左边不超出屏幕",
           geometry.left() >= available.left());
    expect("右下角弹出时底部不超出屏幕",
           geometry.bottom() <= available.bottom());
    expect("右下角弹出时右边不超出屏幕",
           geometry.right() <= available.right());
    grab(&popup, outDir + QStringLiteral("/tray_dark_bottom_right.png"));

    // Esc 收起
    QKeyEvent escape(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
    QApplication::sendEvent(&popup, &escape);
    pump(60);
    expect("按 Esc 收起弹窗", !popup.isVisible());

    // 回到浅色，方便人工看默认状态
    theme->loadTheme(ThemeManager::LightTheme);
    pump(120);
    popup.setLaunchHint(QStringLiteral("还没有选择实例，点击这里去挑选"));
    popup.popupAt(QPoint(available.right() - 1, available.bottom() - 1));
    pump(120);
    grab(&popup, outDir + QStringLiteral("/tray_light_bottom_right.png"));

    fprintf(stderr, "[probe] failures=%d\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
