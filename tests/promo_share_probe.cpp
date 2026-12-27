/**
 * @file   promo_share_probe.cpp
 * @brief  推荐分享页（第三次启动方块盒子时展示）视觉 / 交互探针
 *
 * 覆盖：
 *   1. 独立页面浅色 / 深色 / 窄屏（单列）截图；
 *   2. 四张卡片：推荐给朋友 / 关注官方账号 / GitHub Star / 存在问题？；
 *   3. 复制推荐文案后按钮反馈与剪贴板内容；
 *   4. 「前去反馈问题」发出 feedbackRequested；
 *   5. 「继续使用方块盒子」发出 finished；
 *   6. 在真实 MainWindow 里 showPromoSharePage()：侧边栏隐藏、顶栏标题、
 *      去反馈后切到反馈页、继续使用后回到主页。
 */

#include "mainwindow.h"
#include "pages/PromoSharePage.h"
#include "utils/PromoShareSchedule.h"
#include "utils/ThemeManager.h"

#include <QApplication>
#include <QClipboard>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFrame>
#include <QGuiApplication>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QWidget>

#include <cstdio>

namespace {

int g_failures = 0;

void expect(const char *label, bool condition)
{
    fprintf(stderr, "[probe] %-46s %s\n", label, condition ? "OK" : "FAIL");
    fflush(stderr);
    if (!condition)
        ++g_failures;
}

void pump(QWidget *w, int ms)
{
    QElapsedTimer t;
    t.start();
    while (t.elapsed() < ms) {
        QApplication::processEvents(QEventLoop::AllEvents, 20);
        if (w)
            w->repaint();
    }
}

bool grab(QWidget *w, const QString &path)
{
    if (!w)
        return false;
    const bool ok = w->grab().save(path);
    fprintf(stderr, "[%s] %s\n", ok ? "ok" : "FAIL", path.toLocal8Bit().constData());
    fflush(stderr);
    return ok;
}

QPushButton *findButtonByText(QWidget *root, const QString &needle)
{
    for (auto *button : root->findChildren<QPushButton *>()) {
        if (button->isVisible() && button->text().contains(needle))
            return button;
    }
    return nullptr;
}

QString titleText(MainWindow *w)
{
    QLabel *title = w->findChild<QLabel *>(QStringLiteral("titleLabel"));
    return title ? title->text() : QString();
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("BlockBox"));
    QCoreApplication::setApplicationName(QStringLiteral("BlockBox"));

    const QString outDir = QStringLiteral("D:/BlockBox/_out/promo_share_probe");
    QDir().mkpath(outDir);
    const QString settingsDir = outDir + QStringLiteral("/probe_settings");
    QDir().mkpath(settingsDir);
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir);

    ThemeManager::instance()->setTheme(&app, ThemeManager::LightTheme);
    ThemeManager::instance()->setThemeColor(QStringLiteral("#2E7D32"));
    pump(nullptr, 120);

    // ── 展示时机：第三次启动才弹，展示过不再弹 ──
    {
        const QString path = outDir + QStringLiteral("/schedule_normal.ini");
        QSettings settings(path, QSettings::IniFormat);
        settings.clear();
        settings.sync();
        expect("第 1 次启动不弹推荐分享页", !PromoShareSchedule::dueOnLaunch(settings, true));
        expect("第 2 次启动不弹推荐分享页", !PromoShareSchedule::dueOnLaunch(settings, true));
        expect("第 3 次启动展示推荐分享页", PromoShareSchedule::dueOnLaunch(settings, true));
        PromoShareSchedule::markShown(settings);
        expect("展示过之后第 4 次不再弹", !PromoShareSchedule::dueOnLaunch(settings, true));
    }
    {
        const QString path = outDir + QStringLiteral("/schedule_late_onboarding.ini");
        QSettings settings(path, QSettings::IniFormat);
        settings.clear();
        settings.sync();
        expect("引导未完成时第 1 次不弹", !PromoShareSchedule::dueOnLaunch(settings, false));
        expect("引导未完成时第 2 次不弹", !PromoShareSchedule::dueOnLaunch(settings, false));
        expect("引导未完成时第 3 次也不弹", !PromoShareSchedule::dueOnLaunch(settings, false));
        expect("引导走完后下一次启动补弹", PromoShareSchedule::dueOnLaunch(settings, true));
    }

    // ── 独立页面：浅色、四张卡片、复制 / 反馈 / 完成信号 ──
    {
        QWidget host;
        host.resize(1280, 900);
        host.show();
        pump(&host, 150);

        PromoSharePage *page = new PromoSharePage(&host);
        page->setGeometry(host.rect());
        page->show();
        pump(page, 260);

        grab(page, outDir + QStringLiteral("/promo_light.png"));

        const QList<QFrame *> cards =
            page->findChildren<QFrame *>(QStringLiteral("promoShareCardItem"));
        expect("推荐分享页有四张卡片", cards.size() == 4);
        expect("宽屏卡片排成 2×2",
               cards.size() == 4
                   && qAbs(cards.at(0)->geometry().top() - cards.at(1)->geometry().top()) <= 2
                   && qAbs(cards.at(2)->geometry().top() - cards.at(3)->geometry().top()) <= 2
                   && cards.at(0)->geometry().top() < cards.at(2)->geometry().top()
                   && qAbs(cards.at(0)->geometry().left() - cards.at(2)->geometry().left()) <= 2);
        expect("有「存在问题？」卡片",
               findButtonByText(page, QStringLiteral("前去反馈问题")) != nullptr);

        bool feedbackEmitted = false;
        bool finishedEmitted = false;
        QObject::connect(page, &PromoSharePage::feedbackRequested, page,
                         [&feedbackEmitted]() { feedbackEmitted = true; });
        QObject::connect(page, &PromoSharePage::finished, page,
                         [&finishedEmitted]() { finishedEmitted = true; });

        QPushButton *copyBtn = findButtonByText(page, QStringLiteral("复制推荐文案"));
        expect("有复制推荐文案按钮", copyBtn != nullptr);
        if (copyBtn) {
            copyBtn->click();
            pump(page, 160);
            expect("复制后按钮给出反馈", copyBtn->text().contains(QStringLiteral("已复制")));
            const QString clip = QGuiApplication::clipboard()->text();
            expect("剪贴板是带官网的推荐文案",
                   clip.contains(QStringLiteral("mcblockbox.top"))
                       && clip.contains(QStringLiteral("方块盒子"))
                       && clip.contains(QStringLiteral("Rust版"))
                       && clip.contains(QStringLiteral("AI助手")));
        }
        grab(page, outDir + QStringLiteral("/promo_copied_light.png"));

        QPushButton *feedbackBtn = findButtonByText(page, QStringLiteral("前去反馈问题"));
        if (feedbackBtn) {
            feedbackBtn->click();
            pump(page, 80);
        }
        expect("点「前去反馈问题」发出反馈信号", feedbackEmitted);

        QPushButton *startBtn =
            page->findChild<QPushButton *>(QStringLiteral("promoShareStartBtn"));
        expect("有「继续使用方块盒子」按钮", startBtn != nullptr);
        if (startBtn) {
            startBtn->click();
            pump(page, 80);
        }
        expect("点「继续使用方块盒子」发出完成信号", finishedEmitted);

        // 深色
        ThemeManager::instance()->setTheme(&app, ThemeManager::DarkTheme);
        pump(page, 260);
        grab(page, outDir + QStringLiteral("/promo_dark.png"));

        // 窄屏：卡片应改成单列
        host.resize(760, 1100);
        page->setGeometry(host.rect());
        pump(page, 260);
        grab(page, outDir + QStringLiteral("/promo_narrow.png"));
        const QList<QFrame *> narrowCards =
            page->findChildren<QFrame *>(QStringLiteral("promoShareCardItem"));
        expect("窄屏卡片改成单列",
               narrowCards.size() == 4
                   && narrowCards.at(0)->geometry().top() < narrowCards.at(1)->geometry().top()
                   && narrowCards.at(1)->geometry().top() < narrowCards.at(2)->geometry().top()
                   && narrowCards.at(2)->geometry().top() < narrowCards.at(3)->geometry().top());

        host.close();
        pump(nullptr, 60);
    }

    // ── 真实主窗口：推荐分享页作为独立整页接入 ──
    ThemeManager::instance()->setTheme(&app, ThemeManager::LightTheme);
    pump(nullptr, 120);
    {
        MainWindow w;
        w.resize(1280, 800);
        w.show();
        pump(&w, 1500);

        w.showPromoSharePage();
        pump(&w, 900);
        grab(&w, outDir + QStringLiteral("/promo_in_mainwindow.png"));

        PromoSharePage *page = w.findChild<PromoSharePage *>(QStringLiteral("PromoSharePage"));
        expect("主窗口能显示推荐分享页", page && page->isVisible());
        expect("顶栏标题为「推荐方块盒子」",
               titleText(&w).contains(QStringLiteral("推荐方块盒子")));

        w.showPromoSharePage();
        pump(&w, 500);
        QPushButton *feedbackBtn = page ? findButtonByText(page, QStringLiteral("前去反馈问题")) : nullptr;
        expect("主窗口里能找到「前去反馈问题」", feedbackBtn != nullptr);
        if (feedbackBtn) {
            feedbackBtn->click();
            pump(&w, 900);
            expect("点反馈后离开推荐分享页", page && !page->isVisible());
            expect("点反馈后顶栏切到「反馈」", titleText(&w).contains(QStringLiteral("反馈")));
        }
        grab(&w, outDir + QStringLiteral("/feedback_after_promo.png"));

        w.showPromoSharePage();
        pump(&w, 600);
        QPushButton *startBtn = page
            ? page->findChild<QPushButton *>(QStringLiteral("promoShareStartBtn"))
            : nullptr;
        expect("主窗口里能找到「继续使用方块盒子」", startBtn != nullptr);
        if (startBtn) {
            startBtn->click();
            pump(&w, 900);
            expect("继续使用后离开推荐分享页", page && !page->isVisible());
            expect("继续使用后回到首页标题", !titleText(&w).contains(QStringLiteral("推荐方块盒子")));
        }
        grab(&w, outDir + QStringLiteral("/home_after_promo.png"));
    }

    fprintf(stderr, "[probe] %s (failures=%d)\n",
            g_failures == 0 ? "PROBE-PASS" : "PROBE-FAIL", g_failures);
    fflush(stderr);
    return g_failures == 0 ? 0 : 1;
}
