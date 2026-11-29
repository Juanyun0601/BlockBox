/**
 * @file   card_action_probe.cpp
 * @brief  本地资源卡片「图标按钮 4 + 更多」视觉/行为探针
 *
 * 构造真实 InstanceFilePage（存档类型：动作按钮最多的一种），合成临时实例目录，
 * 在列表 / 瀑布流两种视图、宽窄两种宽度下截图，并断言：
 *  - 折叠态只显示 4 个常用动作 + 1 个「更多」按钮；
 *  - 点「更多」后全部动作可见（卡片随高度变化）；
 *  - 再点一次收起。
 *
 * 输出：.tmp_action_bar/out/*.png
 * 用法：qmake card_action_probe.pro && mingw32-make release && release/card_action_probe.exe
 */
#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QLabel>
#include <QLayout>
#include <QPushButton>
#include <QRegularExpression>
#include <QSettings>
#include <QTemporaryDir>
#include <QThread>

#include <cstdio>

#include "components/ContentViewSwitch.h"
#include "pages/InstanceFilePage.h"

static int g_pass = 0;
static int g_fail = 0;

static void check(bool ok, const QString &msg)
{
    if (ok)
    {
        ++g_pass;
        std::fprintf(stderr, "[PASS] %s\n", qPrintable(msg));
    }
    else
    {
        ++g_fail;
        std::fprintf(stderr, "[FAIL] %s\n", qPrintable(msg));
    }
}

template <typename Pred>
static bool spinUntil(Pred pred, int timeoutMs = 8000)
{
    QElapsedTimer t;
    t.start();
    while (!pred())
    {
        if (t.elapsed() > timeoutMs)
            return false;
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        QThread::msleep(5);
    }
    return true;
}

static QList<QWidget *> cardsOf(QWidget *page)
{
    QList<QWidget *> out;
    const auto all = page->findChildren<QWidget *>();
    for (QWidget *w : all)
    {
        if (!w->property("filePath").isValid())
            continue;
        QWidget *parent = w->parentWidget();
        QLayout *lay = parent ? parent->layout() : nullptr;
        if (lay && lay->indexOf(w) >= 0)
            out.append(w);
    }
    return out;
}

static QString g_resolvedQss;

static void shoot(QWidget *w, const QString &name)
{
    QDir().mkpath(QStringLiteral(".tmp_action_bar/out"));
    QCoreApplication::processEvents();
    // 探针环境里 ThemeManager 会用 qrc 里的旧样式表覆盖一次，截图前重新套上工作区的
    if (!g_resolvedQss.isEmpty())
    {
        qApp->setStyleSheet(g_resolvedQss);
        QCoreApplication::processEvents();
    }
    const QString path = QStringLiteral(".tmp_action_bar/out/%1.png").arg(name);
    w->grab().save(path);
    std::fprintf(stderr, "[shot] %s\n", qPrintable(path));
}

static QPushButton *moreBtnOf(QWidget *card)
{
    for (QPushButton *b : card->findChildren<QPushButton *>())
        if (b->property("moreBtn").toBool())
            return b;
    return nullptr;
}

static int visibleActionCount(QWidget *card, bool countMore = false)
{
    int n = 0;
    for (QPushButton *b : card->findChildren<QPushButton *>())
    {
        if (b->property("moreBtn").toBool() && !countMore)
            continue;
        if (b->isVisible())
            ++n;
    }
    return n;
}

// ── 与 savesettings_visual_probe 同族的精简 token 表 ──
static QString resolveTokens(QString style)
{
    struct KV { const char *k; const char *v; };
    const QVector<KV> t = {
        {"@BG_BASE@", "#f5f5f5"}, {"@BG_CARD@", "#ffffff"},
        {"@BG_CONTENT@", "#fafafa"}, {"@BG_MUTED@", "#f8f9fa"},
        {"@BG_HOVER@", "#eaeaea"}, {"@BG_PRESSED@", "#e0e0e0"},
        {"@BG_TRACK@", "#e8e8e8"}, {"@BG_TAB@", "#f0f0f0"},
        {"@BG_DISABLED@", "#d5d7db"}, {"@BG_MSG@", "#edf0f4"},
        {"@BG_GLASS@", "rgba(255, 255, 255, 0.72)"},
        {"@BG_GLASS_TASKBAR@", "rgba(255, 255, 255, 0.42)"},
        {"@BORDER_GLASS_TASKBAR@", "rgba(255, 255, 255, 0.55)"},
        {"@BORDER@", "#e8eaed"}, {"@BORDER_STRONG@", "#dadce0"},
        {"@BORDER_HOVER@", "#bdbdbd"}, {"@BORDER_DASHED@", "#c4c7c5"},
        {"@BORDER_DISABLED@", "#b0b0b0"}, {"@BORDER_LIGHT@", "#f0f1f3"},
        {"@TEXT_SECONDARY@", "#666666"}, {"@TEXT_TERTIARY@", "#888888"},
        {"@TEXT_DISABLED@", "#bbbbbb"}, {"@TEXT_PRIMARY@", "#333333"},
        {"@TEXT_BORDER@", "#e8eaed"}, {"@TEXT_ACCENT@", "#1b5e20"},
        {"@PRIMARY_BG@", "#e8f5e9"},
        {"@BLACK_RGBA_0.06@", "rgba(0, 0, 0, 0.06)"},
        {"@BLACK_RGBA_0.08@", "rgba(0, 0, 0, 0.08)"},
        {"@BLACK_RGBA_0.10@", "rgba(0, 0, 0, 0.10)"},
        {"@BLACK_RGBA_0.13@", "rgba(0, 0, 0, 0.13)"},
        {"@BLACK_RGBA_0.25@", "rgba(0, 0, 0, 0.25)"},
        {"@PRIMARY@", "#2E7D32"},
        {"@PRIMARY_HOVER@", "#256428"},
        {"@PRIMARY_PRESSED@", "#1B5E20"},
        {"@PRIMARY_DARK@", "#1B5E20"},
        {"@PRIMARY_RGBA_12@", "rgba(46, 125, 50, 0.12)"},
        {"@PRIMARY_RGBA_20@", "rgba(46, 125, 50, 0.2)"},
        {"@PRIMARY_RGBA_38@", "rgba(46, 125, 50, 0.38)"},
        {"@TEXT_ON_PRIMARY@", "#ffffff"},
        {"@SUCCESS@", "#10B981"}, {"@INFO@", "#2196F3"},
        {"@WARNING@", "#F57C00"}, {"@DANGER@", "#D32F2F"},
        {"@WARNING_TEXT_DARK@", "#856404"},
        {"@WARNING_RGBA_26@", "rgba(255, 152, 0, 0.26)"},
    };
    for (const auto &kv : t)
        style.replace(QLatin1String(kv.k), QLatin1String(kv.v));
    static const QRegularExpression re(QStringLiteral("@([A-Za-z0-9_.\\-]+)@"));
    style.replace(re, QStringLiteral("#ececec"));
    return style;
}

static QWidget *panelOf(QWidget *root)
{
    for (QWidget *w : root->findChildren<QWidget *>(QStringLiteral("cardActionPanel")))
        if (w->isVisible())
            return w;
    return nullptr;
}

static void makeSave(QDir &root, const QString &name)
{
    root.mkpath(QStringLiteral("saves/") + name);
}

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("BlockBox"));
    QCoreApplication::setApplicationName(QStringLiteral("card_action_probe"));

    QFile qss(QStringLiteral("styles/style.qss"));
    if (!qss.open(QIODevice::ReadOnly))
    {
        std::fprintf(stderr, "cannot open style.qss\n");
        return 2;
    }
    g_resolvedQss = resolveTokens(QString::fromUtf8(qss.readAll()));
    app.setStyleSheet(g_resolvedQss);

    QTemporaryDir tmp(QStringLiteral("bb_card_action_XXXX"));
    if (!tmp.isValid())
        return 2;
    QDir root(tmp.path());
    root.mkpath(QStringLiteral("saves"));
    makeSave(root, QStringLiteral("生存世界 Alpha"));
    makeSave(root, QStringLiteral("建筑存档 Beta"));
    makeSave(root, QStringLiteral("红石测试 Gamma"));
    makeSave(root, QStringLiteral("空岛 Delta"));

    // ── 列表视图 ──
    QSettings().setValue(QStringLiteral("bb_view_instance_file_saves"),
                         static_cast<int>(ContentViewSwitch::List));
    {
        InstanceFilePage page(InstanceFilePage::Save);
        page.resize(1000, 640);
        page.show();
        page.setInstancePath(tmp.path());
        if (!spinUntil([&]() { return cardsOf(&page).size() == 4; }))
            std::fprintf(stderr, "cards not ready (list)\n");
        QThread::msleep(150);
        shoot(&page, QStringLiteral("01_list_wide_collapsed"));

        QWidget *card = cardsOf(&page).value(0);
        check(card != nullptr, QStringLiteral("列表卡存在"));
        if (card)
        {
            const int visible = visibleActionCount(card);
            check(visible == 4, QStringLiteral("列表卡折叠态显示 4 个动作（实际 %1）").arg(visible));
            QPushButton *more = moreBtnOf(card);
            check(more != nullptr, QStringLiteral("列表卡有更多按钮"));
            if (more)
            {
                more->click();
                QThread::msleep(250);
                QWidget *panel = panelOf(&page);
                check(panel != nullptr, QStringLiteral("点更多后展开功能面板"));
                if (panel)
                {
                    const auto items = panel->findChildren<QPushButton *>();
                    check(items.size() == 7,
                          QStringLiteral("面板列出剩余 7 个动作（实际 %1）").arg(items.size()));
                    shoot(&page, QStringLiteral("02_list_wide_expanded"));
                }
                // 再点「更多」应收起
                more->click();
                QThread::msleep(200);
                check(panelOf(&page) == nullptr, QStringLiteral("再次点更多可收起面板"));
                shoot(&page, QStringLiteral("03_list_wide_collapsed_again"));
            }
        }

        page.resize(680, 640);
        QThread::msleep(250);
        shoot(&page, QStringLiteral("04_list_narrow_collapsed"));
    }

    // ── 瀑布流视图 ──
    QSettings().setValue(QStringLiteral("bb_view_instance_file_saves"),
                         static_cast<int>(ContentViewSwitch::Masonry));
    {
        InstanceFilePage page(InstanceFilePage::Save);
        page.resize(1000, 640);
        page.show();
        page.setInstancePath(tmp.path());
        if (!spinUntil([&]() { return cardsOf(&page).size() == 4; }))
            std::fprintf(stderr, "cards not ready (masonry)\n");
        QThread::msleep(250);
        shoot(&page, QStringLiteral("05_masonry_wide_collapsed"));

        QWidget *card = cardsOf(&page).value(0);
        if (card)
        {
            if (QPushButton *more = moreBtnOf(card))
            {
                more->click();
                QThread::msleep(250);
                QWidget *panel = panelOf(&page);
                check(panel != nullptr, QStringLiteral("瀑布流卡点更多也能展开面板"));
                shoot(&page, QStringLiteral("06_masonry_wide_expanded"));
            }
        }

        page.resize(700, 640);
        QThread::msleep(250);
        shoot(&page, QStringLiteral("07_masonry_narrow_collapsed"));
    }

    std::fprintf(stderr, "\nRESULT pass=%d fail=%d\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}















