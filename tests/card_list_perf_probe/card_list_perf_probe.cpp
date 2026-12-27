/**
 * 卡片列表性能探针：用真实 MasonryContentCard 构建几十张卡片，
 * 统计批量构建、整页绘制与连续滚动的耗时。
 *
 * 用法：qmake card_list_perf_probe.pro && mingw32-make release
 *       release/card_list_perf_probe.exe
 */
#include <QApplication>
#include <QElapsedTimer>
#include <QLayout>
#include <QScrollArea>
#include <QScrollBar>
#include <QVBoxLayout>
#include <QWidget>

#include <cstdio>

#include "components/CardMetaLabel.h"
#include "components/MasonryContentCard.h"
#include "layouts/MasonryLayout.h"
#include "utils/IconHelper.h"
#include "utils/mod/ModData.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace {

ModInfo makeInfo(int i)
{
    ModInfo info;
    info.source = QStringLiteral("modrinth");
    info.id = QStringLiteral("probe-%1").arg(i);
    info.name = QStringLiteral("方块盒子性能测试模组 %1").arg(i);
    info.chineseName = info.name;
    info.description = QStringLiteral(
        "这是一段用于测试卡片排版和滚动性能的中文简介，包含一些比较长的描述文字，"
        "让卡片高度接近真实列表里的显示效果。第 %1 张。").arg(i);
    info.loaders << QStringLiteral("fabric");
    info.gameVersions << QStringLiteral("1.21.1");
    info.categories << QStringLiteral("性能");
    info.dateModified = QDateTime::currentDateTime().addDays(-i);
    info.downloadCount = 120000 - i * 37;
    return info;
}

QList<MasonryContentCard::ActionSpec> makeActions()
{
    QList<MasonryContentCard::ActionSpec> actions;
    actions.append({ QStringLiteral(":/Images/Icons/star.svg"), QStringLiteral("收藏"),
                     QColor(), []() {}, QString() });
    actions.append({ QStringLiteral(":/Images/Icons/share.svg"), QStringLiteral("分享给好友"),
                     QColor(), []() {}, QString() });
    actions.append({ QStringLiteral(":/Images/Icons/shopping_cart.svg"), QStringLiteral("加入购物车"),
                     QColor(), []() {}, QString() });
    actions.append({ QStringLiteral(":/Images/Icons/download.svg"), QStringLiteral("一键下载"),
                     QColor(), []() {}, QString() });
    return actions;
}

QWidget *makeListCard(int i, QWidget *parent)
{
    auto *card = new QWidget(parent);
    card->setObjectName(QStringLiteral("modCardListItem"));
    card->setFixedHeight(76);

    auto *mainLayout = new QHBoxLayout(card);
    mainLayout->setContentsMargins(14, 12, 14, 12);
    mainLayout->setSpacing(14);

    auto *iconLabel = new QLabel(card);
    iconLabel->setObjectName(QStringLiteral("modCardIcon"));
    iconLabel->setFixedSize(48, 48);
    QPixmap icon(48, 48);
    icon.fill(QColor(QStringLiteral("#4CAF50")));
    iconLabel->setPixmap(icon);
    mainLayout->addWidget(iconLabel);

    auto *infoLayout = new QVBoxLayout();
    infoLayout->setSpacing(6);
    auto *nameLabel = new QLabel(QStringLiteral("本地模组卡片 %1 - 一个比较长的模组名称").arg(i), card);
    nameLabel->setObjectName(QStringLiteral("modCardName"));
    infoLayout->addWidget(nameLabel);

    auto *chipsWidget = new QWidget(card);
    auto *chipsLayout = new QHBoxLayout(chipsWidget);
    chipsLayout->setContentsMargins(0, 0, 0, 0);
    chipsLayout->setSpacing(14);
    chipsLayout->addWidget(new CardMetaLabel(CardMetaIcons::loader(),
                                             QStringLiteral("Fabric 1.21.1"), chipsWidget));
    chipsLayout->addWidget(new CardMetaLabel(CardMetaIcons::download(),
                                             QStringLiteral("12.3 万 下载"), chipsWidget));
    chipsLayout->addWidget(new CardMetaLabel(CardMetaIcons::time(),
                                             QStringLiteral("3 天前"), chipsWidget));
    chipsLayout->addWidget(new CardMetaLabel(CardMetaIcons::source(),
                                             QStringLiteral("Modrinth"), chipsWidget));
    chipsLayout->addStretch();
    infoLayout->addWidget(chipsWidget);
    mainLayout->addLayout(infoLayout, 1);

    auto *btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(4);
    btnLayout->setContentsMargins(0, 0, 0, 0);
    const QColor themeColor(QStringLiteral("#2E7D32"));
    const QStringList icons = { QStringLiteral(":/Images/Icons/star.svg"),
                                QStringLiteral(":/Images/Icons/share.svg"),
                                QStringLiteral(":/Images/Icons/shopping_cart.svg"),
                                QStringLiteral(":/Images/Icons/download.svg") };
    for (const QString &path : icons) {
        auto *btn = new QPushButton(card);
        btn->setObjectName(QStringLiteral("modCardActionBtn"));
        btn->setFixedSize(32, 32);
        btn->setIcon(IconHelper::loadColoredIcon(path, themeColor, 18));
        btn->setIconSize(QSize(18, 18));
        btnLayout->addWidget(btn);
    }
    mainLayout->addLayout(btnLayout);
    return card;
}

} // namespace

int main(int argc, char **argv)
{
    QApplication app(argc, argv);

    // 与正式界面同结构的关键卡片样式（探针只关心绘制成本，不依赖完整主题表）
    app.setStyleSheet(QStringLiteral(
        "QWidget#contentCard { background-color: #ffffff; border: 1px solid #e8eaed; border-radius: 16px; }"
        "QWidget#contentCard:hover { background-color: #eaeaea; border: 1px solid rgba(46,125,50,0.38); border-radius: 16px; }"
        "QPushButton#contentCardActionBtn { background-color: transparent; border: none; border-radius: 8px; padding: 6px; color: #888888; }"
        "QPushButton#contentCardActionBtn:hover { background-color: #eaeaea; color: #2E7D32; }"
        "QLabel#contentCardName { background-color: transparent; color: #333333; font-size: 14px; font-weight: 700; border: none; padding: 0; }"
        "QLabel#contentCardDesc { background-color: transparent; color: #888888; font-size: 12px; border: none; padding: 0; }"
        "QLabel#contentChip { background-color: #e8f5e9; color: #1b5e20; border: 1px solid transparent; border-radius: 9px; padding: 2px 10px; font-size: 11px; }"
        "QLabel#contentChip[chipStyle=\"meta\"] { background-color: transparent; border: none; border-radius: 0; color: #888888; padding: 0; font-size: 11px; }"
        "QWidget#modCardListItem { background-color: #ffffff; border: 1px solid #e8eaed; border-radius: 12px; }"
        "QLabel#modCardIcon { background-color: #e8f5e9; border: none; border-radius: 12px; }"
        "QLabel#modCardName { background-color: transparent; color: #333333; font-size: 14px; font-weight: 600; }"
        "QPushButton#modCardActionBtn { background-color: transparent; border: none; border-radius: 8px; padding: 6px; }"));

    QWidget win;
    win.resize(1100, 700);
    auto *root = new QVBoxLayout(&win);
    root->setContentsMargins(0, 0, 0, 0);

    auto *area = new QScrollArea(&win);
    area->setWidgetResizable(true);
    area->setFrameShape(QFrame::NoFrame);
    area->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    root->addWidget(area);

    auto *container = new QWidget;
    auto *layout = new MasonryLayout(container, 14, 10, 10);
    layout->setContentsMargins(14, 14, 14, 14);

    constexpr int kCardCount = 80;
    const QList<MasonryContentCard::ActionSpec> actions = makeActions();

    QElapsedTimer buildTimer;
    buildTimer.start();
    for (int i = 0; i < kCardCount; ++i) {
        QWidget *card = MasonryContentCard::build(makeInfo(i), container, actions);
        layout->addWidget(card);
    }
    const double buildMs = buildTimer.nsecsElapsed() / 1e6;

    area->setWidget(container);
    win.show();
    QCoreApplication::processEvents();
    QCoreApplication::processEvents();

    double grabMs = 0.0;
    QElapsedTimer grabTimer;
    for (int pass = 0; pass < 3; ++pass) {
        grabTimer.start();
        QPixmap shot = container->grab();
        grabMs += grabTimer.nsecsElapsed() / 1e6;
        if (shot.isNull())
            std::fprintf(stderr, "grab failed\n");
    }

    QScrollBar *bar = area->verticalScrollBar();
    const int max = bar->maximum();
    double scrollMs = 0.0;
    int frames = 0;
    QElapsedTimer scrollTimer;
    for (int y = 0; y <= max; y += 60) {
        scrollTimer.start();
        bar->setValue(y);
        QCoreApplication::processEvents();
        scrollMs += scrollTimer.nsecsElapsed() / 1e6;
        ++frames;
    }

    std::printf("cards=%d container=%dx%d build=%.1fms grab3=%.1fms scroll=%dsteps/%.1fms\n",
                kCardCount, container->width(), container->height(), buildMs, grabMs,
                frames, scrollMs);

    // 列表式卡片（固定行高、无卡片阴影）：大量本地/在线资源时对照
    QWidget *listContainer = new QWidget;
    auto *listLayout = new QVBoxLayout(listContainer);
    listLayout->setContentsMargins(14, 14, 14, 14);
    listLayout->setSpacing(8);
    listLayout->addStretch(1);
    constexpr int kListCount = 300;
    buildTimer.restart();
    for (int i = 0; i < kListCount; ++i)
        listLayout->insertWidget(listLayout->count() - 1, makeListCard(i, listContainer));
    const double listBuildMs = buildTimer.nsecsElapsed() / 1e6;
    area->setWidget(listContainer);
    QCoreApplication::processEvents();
    QCoreApplication::processEvents();
    double listGrabMs = 0.0;
    for (int pass = 0; pass < 3; ++pass) {
        grabTimer.restart();
        QPixmap shot = listContainer->grab();
        listGrabMs += grabTimer.nsecsElapsed() / 1e6;
        if (shot.isNull())
            std::fprintf(stderr, "list grab failed\n");
    }
    bar = area->verticalScrollBar();
    const int listMax = bar->maximum();
    double listScrollMs = 0.0;
    int listFrames = 0;
    for (int y = 0; y <= listMax; y += 120) {
        scrollTimer.restart();
        bar->setValue(y);
        QCoreApplication::processEvents();
        listScrollMs += scrollTimer.nsecsElapsed() / 1e6;
        ++listFrames;
    }
    std::printf("list_cards=%d container=%dx%d build=%.1fms grab3=%.1fms scroll=%dsteps/%.1fms\n",
                kListCount, listContainer->width(), listContainer->height(), listBuildMs,
                listGrabMs, listFrames, listScrollMs);
    return 0;
}
