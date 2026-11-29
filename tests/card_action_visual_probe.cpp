/**
 * @file   card_action_visual_probe.cpp
 * @brief  CardActionBar（卡片动作 4 + 更多）独立视觉探针
 *
 * 不依赖整包目标文件：只编 CardActionBar + 本文件，用真实 style.qss（token 解析后）
 * 复刻列表卡 / 瀑布流卡的外形，验证：
 *  - 折叠态只有 4 个动作 + 1 个「更多」；
 *  - 点「更多」在当前窗口内展开功能面板（带图标和名称），再点收起；
 *  - 面板样式（圆角、底色、悬停）跟着主题走。
 *
 * 用法：pwsh -NoProfile -File tests\build_card_action_visual_probe.ps1
 * 输出：.tmp_action_bar/out/visual_*.png
 */
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QRegularExpression>
#include <QThread>
#include <QVBoxLayout>

#include <cstdio>

#include "components/CardActionBar.h"

static int g_pass = 0;
static int g_fail = 0;

static void check(bool ok, const QString &msg)
{
    if (ok)
        ++g_pass;
    else
        ++g_fail;
    std::fprintf(stderr, "[%s] %s\n", ok ? "PASS" : "FAIL", qPrintable(msg));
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
        {"@BORDER@", "#e8eaed"}, {"@BORDER_STRONG@", "#dadce0"},
        {"@TEXT_SECONDARY@", "#666666"}, {"@TEXT_TERTIARY@", "#888888"},
        {"@TEXT_PRIMARY@", "#333333"}, {"@TEXT_ACCENT@", "#1b5e20"},
        {"@PRIMARY_BG@", "#e8f5e9"},
        {"@PRIMARY@", "#2E7D32"}, {"@PRIMARY_HOVER@", "#256428"},
        {"@PRIMARY_PRESSED@", "#1B5E20"},
        {"@PRIMARY_RGBA_12@", "rgba(46, 125, 50, 0.12)"},
        {"@PRIMARY_RGBA_20@", "rgba(46, 125, 50, 0.2)"},
        {"@PRIMARY_RGBA_38@", "rgba(46, 125, 50, 0.38)"},
        {"@ACCENT_TEXT@", "#1b5e20"},
        {"@TEXT_ON_PRIMARY@", "#ffffff"},
        {"@SUCCESS@", "#10B981"}, {"@INFO@", "#2196F3"},
        {"@WARNING@", "#F57C00"}, {"@DANGER@", "#D32F2F"},
    };
    for (const auto &kv : t)
        style.replace(QLatin1String(kv.k), QLatin1String(kv.v));
    static const QRegularExpression re(QStringLiteral("@([A-Za-z0-9_.\\-]+)@"));
    style.replace(re, QStringLiteral("#ececec"));
    return style;
}

static QIcon glyphIcon(const QColor &color, int variant)
{
    QPixmap pm(36, 36);
    pm.setDevicePixelRatio(2.0);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(color, 1.6));
    p.setBrush(Qt::NoBrush);
    const QRectF r(4, 4, 10, 10);
    switch (variant % 4)
    {
    case 0: p.drawEllipse(r); break;
    case 1: p.drawRoundedRect(r, 2, 2); break;
    case 2: p.drawLine(r.topLeft(), r.bottomRight()); p.drawLine(r.topRight(), r.bottomLeft()); break;
    default: p.drawRect(r); break;
    }
    p.end();
    return QIcon(pm);
}

static QList<QPushButton *> makeActions(QWidget *host, const QStringList &labels,
                                        const QString &objectName, const QColor &color)
{
    QList<QPushButton *> out;
    for (int i = 0; i < labels.size(); ++i)
    {
        auto *btn = new QPushButton();
        btn->setObjectName(objectName);
        btn->setFixedSize(32, 32);
        btn->setToolTip(labels.at(i));
        btn->setCursor(Qt::PointingHandCursor);
        btn->setIcon(glyphIcon(color, i));
        btn->setIconSize(QSize(18, 18));
        btn->setParent(host);
        out.append(btn);
    }
    return out;
}

static QWidget *buildListCard(QWidget *parent, CardActionBar **barOut)
{
    auto *card = new QWidget(parent);
    card->setObjectName("modCardListItem");
    card->setProperty("cardRole", "container");
    card->setFixedHeight(76);

    auto *mainLayout = new QHBoxLayout(card);
    mainLayout->setContentsMargins(14, 12, 14, 12);
    mainLayout->setSpacing(14);

    auto *icon = new QLabel(card);
    icon->setObjectName("modCardIcon");
    icon->setProperty("cardRole", "icon");
    icon->setFixedSize(48, 48);
    icon->setStyleSheet("background:#e8f5e9;border-radius:12px;");
    mainLayout->addWidget(icon);

    auto *info = new QVBoxLayout();
    info->setSpacing(6);
    auto *name = new QLabel(QStringLiteral("生存世界 Alpha"), card);
    name->setObjectName("modCardName");
    name->setProperty("cardRole", "name");
    info->addWidget(name);
    auto *chips = new QHBoxLayout();
    auto *chip = new QLabel(QStringLiteral("2026-11-28"), card);
    chip->setObjectName("modChip");
    chip->setProperty("cardRole", "chip");
    chips->addWidget(chip);
    chips->addStretch();
    info->addLayout(chips);
    mainLayout->addLayout(info, 1);

    auto *bar = new CardActionBar(card);
    bar->setActionButtonStyle(QStringLiteral("modCardActionBtn"),
                              QStringLiteral("cardRole"), QStringLiteral("actionBtn"));
    const QStringList labels = {QStringLiteral("收藏"), QStringLiteral("快捷启动"),
                                QStringLiteral("存档设置"), QStringLiteral("备份与恢复"),
                                QStringLiteral("地图"), QStringLiteral("版本转化"),
                                QStringLiteral("数据包"), QStringLiteral("查看详情"),
                                QStringLiteral("问问AI"), QStringLiteral("打开文件位置"),
                                QStringLiteral("删除")};
    for (QPushButton *btn : makeActions(card, labels, QStringLiteral("modCardActionBtn"), QColor("#2E7D32")))
    {
        btn->setProperty("cardRole", "actionBtn");
        bar->addAction(btn);
    }
    bar->finish();
    mainLayout->addWidget(bar);

    if (barOut)
        *barOut = bar;
    return card;
}

static QWidget *buildMasonryCard(QWidget *parent, CardActionBar **barOut)
{
    auto *card = new QWidget(parent);
    card->setObjectName("contentCard");
    card->setFixedWidth(260);

    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(1, 1, 1, 1);
    cardLayout->setSpacing(0);
    auto *banner = new QLabel(card);
    banner->setFixedHeight(120);
    banner->setStyleSheet("background:#2E7D32;border-radius:12px;");
    cardLayout->addWidget(banner);

    auto *body = new QWidget(card);
    auto *bv = new QVBoxLayout(body);
    bv->setContentsMargins(12, 12, 12, 10);
    bv->setSpacing(6);
    auto *name = new QLabel(QStringLiteral("生存世界 Alpha"), body);
    name->setObjectName("modCardName");
    bv->addWidget(name);
    auto *chips = new QHBoxLayout();
    auto *chip = new QLabel(QStringLiteral("2026-11-28"), body);
    chip->setObjectName("contentChip");
    chips->addWidget(chip);
    chips->addStretch();
    bv->addLayout(chips);
    bv->addStretch();

    auto *btnLayout = new QHBoxLayout();
    btnLayout->setContentsMargins(0, 4, 0, 0);
    auto *bar = new CardActionBar(body);
    bar->setActionButtonStyle(QStringLiteral("contentCardActionBtn"));
    const QStringList labels = {QStringLiteral("收藏"), QStringLiteral("快捷启动"),
                                QStringLiteral("存档设置"), QStringLiteral("备份与恢复"),
                                QStringLiteral("地图"), QStringLiteral("版本转化"),
                                QStringLiteral("数据包"), QStringLiteral("查看详情"),
                                QStringLiteral("问问AI"), QStringLiteral("打开文件位置"),
                                QStringLiteral("删除")};
    for (QPushButton *btn : makeActions(body, labels, QStringLiteral("contentCardActionBtn"), QColor("#2E7D32")))
        bar->addAction(btn);
    bar->finish();
    btnLayout->addStretch();
    btnLayout->addWidget(bar);
    bv->addLayout(btnLayout);
    cardLayout->addWidget(body);

    if (barOut)
        *barOut = bar;
    return card;
}

static QWidget *buildSmallCard(QWidget *parent, CardActionBar **barOut)
{
    auto *card = new QWidget(parent);
    card->setObjectName("modCardListItem");
    card->setProperty("cardRole", "container");
    card->setFixedHeight(64);

    auto *row = new QHBoxLayout(card);
    row->setContentsMargins(12, 10, 12, 10);
    row->setSpacing(10);

    auto *name = new QLabel(QStringLiteral("生存世界 Alpha"), card);
    name->setObjectName("modCardName");
    row->addWidget(name, 1);

    auto *bar = new CardActionBar(card);
    bar->setActionButtonStyle(QStringLiteral("modCardActionBtn"));
    const QStringList labels = {QStringLiteral("收藏"), QStringLiteral("快捷启动"),
                                QStringLiteral("问问AI"), QStringLiteral("打开文件位置"),
                                QStringLiteral("删除")};
    for (QPushButton *btn : makeActions(card, labels, QStringLiteral("modCardActionBtn"), QColor("#2E7D32")))
    {
        btn->setFixedSize(28, 28);
        btn->setIconSize(QSize(16, 16));
        bar->addAction(btn);
    }
    bar->finish();
    row->addWidget(bar);

    if (barOut)
        *barOut = bar;
    return card;
}

static void shoot(QWidget *w, const QString &name)
{
    QDir().mkpath(QStringLiteral(".tmp_action_bar/out"));
    QCoreApplication::processEvents();
    const QString path = QStringLiteral(".tmp_action_bar/out/%1.png").arg(name);
    w->grab().save(path);
    std::fprintf(stderr, "[shot] %s\n", qPrintable(path));
}

static QWidget *panelOf(QWidget *root)
{
    for (QWidget *w : root->findChildren<QWidget *>(QStringLiteral("cardActionPanel")))
        if (w->isVisible())
            return w;
    return nullptr;
}

int main(int argc, char **argv)
{
    QApplication app(argc, argv);

    QFile qss(QStringLiteral("styles/style.qss"));
    if (!qss.open(QIODevice::ReadOnly))
    {
        std::fprintf(stderr, "cannot open styles/style.qss\n");
        return 2;
    }
    app.setStyleSheet(resolveTokens(QString::fromUtf8(qss.readAll())));

    QWidget win;
    win.setObjectName("probeWindow");
    win.resize(1000, 560);
    auto *lay = new QVBoxLayout(&win);
    lay->setContentsMargins(20, 16, 20, 16);
    lay->setSpacing(8);

    CardActionBar *listBar = nullptr;
    lay->addWidget(buildListCard(&win, &listBar));
    win.show();
    QApplication::processEvents();
    QThread::msleep(150);
    shoot(&win, QStringLiteral("visual_01_list_collapsed"));

    int visible = 0;
    for (QPushButton *btn : listBar->findChildren<QPushButton *>())
        if (btn->isVisible() && !btn->property("moreBtn").toBool())
            ++visible;
    check(visible == 4, QStringLiteral("列表卡折叠态显示 4 个动作（实际 %1）").arg(visible));
    check(listBar->moreButton() != nullptr, QStringLiteral("列表卡有「更多」按钮"));

    if (QPushButton *more = listBar->moreButton())
    {
        more->click();
        QThread::msleep(120);
        QWidget *panel = panelOf(&win);
        check(panel != nullptr, QStringLiteral("点「更多」在窗口内展开功能面板"));
        if (panel)
            check(panel->findChildren<QPushButton *>().size() == 7,
                  QStringLiteral("面板列出 7 个折叠动作"));
        shoot(&win, QStringLiteral("visual_02_list_expanded"));

        more->click();
        QThread::msleep(120);
        check(panelOf(&win) == nullptr, QStringLiteral("再点「更多」收起面板"));
        shoot(&win, QStringLiteral("visual_03_list_collapsed_again"));
    }

    // 瀑布流窄卡
    win.resize(420, 560);
    lay->addStretch();
    CardActionBar *masonryBar = nullptr;
    auto *row = new QHBoxLayout();
    row->addWidget(buildMasonryCard(&win, &masonryBar));
    row->addStretch();
    lay->addLayout(row);
    QThread::msleep(120);
    shoot(&win, QStringLiteral("visual_04_masonry_collapsed"));

    if (QPushButton *more = masonryBar->moreButton())
    {
        more->click();
        QThread::msleep(120);
        check(panelOf(&win) != nullptr, QStringLiteral("窄卡点「更多」也能展开面板"));
        shoot(&win, QStringLiteral("visual_05_masonry_expanded"));
        more->click();
        QThread::msleep(80);
    }

    // 实例助手那种 28px 小按钮卡片
    win.resize(480, 560);
    lay->removeWidget(row->itemAt(0)->widget());
    CardActionBar *smallBar = nullptr;
    lay->insertWidget(lay->count() - 1, buildSmallCard(&win, &smallBar));
    QThread::msleep(150);
    shoot(&win, QStringLiteral("visual_06_small_collapsed"));
    if (QPushButton *more = smallBar->moreButton())
    {
        check(more->size() == QSize(28, 28), QStringLiteral("更多按钮尺寸与同排动作一致（28×28）"));
        more->click();
        QThread::msleep(120);
        check(panelOf(&win) != nullptr, QStringLiteral("小卡片点「更多」也能展开面板"));
        shoot(&win, QStringLiteral("visual_07_small_expanded"));
    }

    std::fprintf(stderr, "\nRESULT pass=%d fail=%d\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}

