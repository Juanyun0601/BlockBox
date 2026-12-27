/**
 * @file   online_list_gap_probe.cpp
 * @brief  在线资源列表（模组下载）上下间距探针：筛选栏 / 列表 / 分页栏无缝贴合
 *
 * 不触发真实网络请求，只注入假卡片检查布局几何。
 */

#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QEvent>
#include <QEventLoop>
#include <QFile>
#include <QFont>
#include <QFontDatabase>
#include <QLabel>
#include <QMap>
#include <QNetworkAccessManager>
#include <QPixmap>
#include <QPoint>
#include <QPushButton>
#include <QSettings>
#include <QStringList>
#include <QTemporaryDir>
#include <QThread>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include <cstdio>

#include "utils/ThemeManager.h"
#include "utils/mod/CurseForgeAPI.h"
#include "utils/mod/ModrinthAPI.h"
#include "components/ContentViewSwitch.h"
#include "components/MasonryContentCard.h"
#include "components/TranslateSwitchCard.h"
#include "components/CardListTranslator.h"
#include "utils/PageFilter.h"
#include "utils/mod/ModData.h"

#define private public
#include "pages/ModDownloadPage.h"
#undef private

namespace {

int g_failures = 0;

void check(bool ok, const QString &what, const QString &detail = QString())
{
    if (ok)
        std::fputs("  [PASS] ", stderr);
    else {
        ++g_failures;
        std::fputs("  [FAIL] ", stderr);
    }
    std::fputs(qPrintable(what), stderr);
    if (!detail.isEmpty())
        std::fprintf(stderr, " -- %s", qPrintable(detail));
    std::fputs("\n", stderr);
}

void settle(int ms = 200)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < ms) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 40);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QThread::msleep(15);
    }
}

} // namespace

int main(int argc, char **argv)
{
    QApplication app(argc, argv);

    const QString fontFile = QStringLiteral("C:/Windows/Fonts/msyh.ttc");
    if (QFile::exists(fontFile)) {
        const int fontId = QFontDatabase::addApplicationFont(fontFile);
        const QStringList families = QFontDatabase::applicationFontFamilies(fontId);
        if (!families.isEmpty())
            app.setFont(QFont(families.first(), 9));
    }

    QTemporaryDir temp;
    if (!temp.isValid()) {
        fprintf(stderr, "cannot create temporary directory\n");
        return 2;
    }
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope,
                       temp.path() + "/settings");

    ThemeManager::instance()->loadTheme(ThemeManager::LightTheme);

    ModDownloadPage *page = new ModDownloadPage();
    // 探针只量布局，不让构造函数安排的首次加载去访问网络
    page->m_initialLoadRequested = true;
    for (QTimer *timer : page->findChildren<QTimer *>())
        timer->stop();

    // 列表视图更容易看清卡片与上下栏的贴合关系
    page->m_viewSwitch->setViewMode(ContentViewSwitch::List);
    settle(100);

    for (int i = 0; i < 8; ++i) {
        ModInfo info;
        info.id = QStringLiteral("probe_%1").arg(i);
        info.name = QStringLiteral("Probe Mod %1").arg(i);
        info.author = QStringLiteral("Probe Author");
        info.description = QStringLiteral("probe item");
        info.latestVersion = QStringLiteral("1.0.%1").arg(i);
        info.downloadCount = 1000 + i;
        info.loaders = {QStringLiteral("fabric")};
        info.gameVersions = {QStringLiteral("1.21.1")};
        page->addCard(info);
    }
    page->placeCards();
    page->m_paginationBar->show();

    QWidget window;
    window.setObjectName("onlineListGapProbeWindow");
    auto *windowLayout = new QVBoxLayout(&window);
    windowLayout->setContentsMargins(0, 0, 0, 0);
    windowLayout->addWidget(page);
    window.resize(1120, 760);
    window.show();
    settle(700);

    QWidget *filterCard = page->findChild<QWidget *>("filterCard");
    check(filterCard != nullptr, QStringLiteral("找到顶部筛选栏"));
    check(page->m_scrollArea != nullptr, QStringLiteral("找到列表滚动区"));
    check(page->m_paginationBar != nullptr, QStringLiteral("找到分页栏"));
    if (!filterCard || !page->m_scrollArea || !page->m_paginationBar) {
        fprintf(stderr, "PROBE RESULT: FAIL\n");
        return 1;
    }

    const int filterBottom = filterCard->mapTo(page, QPoint(0, filterCard->height())).y();
    const int scrollTop = page->m_scrollArea->mapTo(page, QPoint(0, 0)).y();
    const int scrollBottom = page->m_scrollArea->mapTo(
        page, QPoint(0, page->m_scrollArea->height())).y();
    const int paginationTop = page->m_paginationBar->mapTo(page, QPoint(0, 0)).y();
    const int gapTop = scrollTop - filterBottom;
    const int gapBottom = paginationTop - scrollBottom;

    check(gapTop == 0, QStringLiteral("筛选栏与列表之间没有空白"),
          QStringLiteral("gap=%1 px").arg(gapTop));
    check(gapBottom == 0, QStringLiteral("列表与分页栏之间没有空白"),
          QStringLiteral("gap=%1 px").arg(gapBottom));
    check(!page->m_cardInfos.isEmpty(), QStringLiteral("已生成资源卡片"));
    if (!page->m_cardWidgets.isEmpty()) {
        const int firstCardTop = page->m_cardWidgets.first()->mapTo(
            page->m_scrollArea->viewport(), QPoint(0, 0)).y();
        check(firstCardTop == 6, QStringLiteral("翻到顶部时第一张卡片留出一点空隙"),
              QStringLiteral("y=%1 px").arg(firstCardTop));
    }

    const QString shotPath = QDir(QCoreApplication::applicationDirPath())
        .filePath(QStringLiteral("online_list_gaps_after.png"));
    const bool shotOk = window.grab().save(shotPath);
    fprintf(stderr, "  [shot] %s (%s)\n", qPrintable(shotPath),
            shotOk ? "ok" : "failed");

    fprintf(stderr, "PROBE RESULT: %s\n", g_failures == 0 ? "PASS" : "FAIL");
    return g_failures == 0 ? 0 : 1;
}
