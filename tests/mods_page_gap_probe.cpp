/**
 * @file   mods_page_gap_probe.cpp
 * @brief  实例管理资源页顶部筛选栏 / 列表 / 底部操作栏之间的间距探针
 *
 * 验证筛选栏到列表、列表到底部操作栏之间不再留空白（连续贴合）。
 * 输出：build-win-release/probe_out/mods_gaps_after.png
 */

#include <QApplication>
#include <QComboBox>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QEvent>
#include <QEventLoop>
#include <QFile>
#include <QFont>
#include <QFontDatabase>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHash>
#include <QLabel>
#include <QLineEdit>
#include <QPixmap>
#include <QPoint>
#include <QPushButton>
#include <QQueue>
#include <QScrollArea>
#include <QSettings>
#include <QThread>
#include <QTemporaryDir>
#include <QVBoxLayout>
#include <QWidget>

#include <cstdio>

#include "utils/ThemeManager.h"

#define private public
#include "pages/InstanceModsPage.h"
#undef private

namespace {

int g_failures = 0;

void check(bool ok, const QString &what, const QString &detail = QString())
{
    if (ok) {
        std::fputs("  [PASS] ", stderr);
    } else {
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

    InstanceModsPage *page = new InstanceModsPage();

    LocalModList fake;
    for (int i = 0; i < 24; ++i) {
        ModInfo mod;
        mod.id = QStringLiteral("probe_%1").arg(i);
        mod.name = QStringLiteral("Probe Mod %1").arg(i);
        mod.fileName = QStringLiteral("probemod%1.jar").arg(i);
        mod.filePath = QStringLiteral("C:/tmp/probemods/probemod%1.jar").arg(i);
        mod.fileSize = 1024 * (100 + i);
        mod.enabled = true;
        mod.loaderType = QStringLiteral("Fabric");
        mod.latestVersion = QStringLiteral("1.0.%1").arg(i);
        fake.mods.append(mod);
        ++fake.enabledCount;
    }
    fake.totalCount = fake.mods.size();
    page->onScanCompleted(fake);

    QWidget window;
    window.setObjectName("modsGapProbeWindow");
    auto *windowLayout = new QVBoxLayout(&window);
    windowLayout->setContentsMargins(0, 0, 0, 0);
    windowLayout->addWidget(page);
    window.resize(1120, 760);
    window.show();
    settle(800);

    QWidget *filterCard = page->findChild<QWidget *>("filterCard");
    QWidget *bottomBar = page->findChild<QWidget *>("modBottomBar");
    check(filterCard != nullptr, QStringLiteral("找到顶部筛选栏"));
    check(page->m_scrollArea != nullptr, QStringLiteral("找到列表滚动区"));
    check(bottomBar != nullptr, QStringLiteral("找到底部操作栏"));
    if (!filterCard || !page->m_scrollArea || !bottomBar) {
        fprintf(stderr, "PROBE RESULT: FAIL\n");
        return 1;
    }

    // 同一父控件（页面）内比较竖直坐标，检查相邻控件是否无缝贴合
    const int filterBottom = filterCard->mapTo(page, QPoint(0, filterCard->height())).y();
    const int scrollTop = page->m_scrollArea->mapTo(page, QPoint(0, 0)).y();
    const int scrollBottom = page->m_scrollArea->mapTo(
        page, QPoint(0, page->m_scrollArea->height())).y();
    const int bottomTop = bottomBar->mapTo(page, QPoint(0, 0)).y();
    const int gapTop = scrollTop - filterBottom;
    const int gapBottom = bottomTop - scrollBottom;

    check(gapTop == 0, QStringLiteral("筛选栏与列表之间没有空白"),
          QStringLiteral("gap=%1 px").arg(gapTop));
    check(gapBottom == 0, QStringLiteral("列表与底部操作栏之间没有空白"),
          QStringLiteral("gap=%1 px").arg(gapBottom));
    check(!page->m_cardWidgets.isEmpty(), QStringLiteral("已生成模组卡片"));
    if (!page->m_cardWidgets.isEmpty()) {
        const int firstCardTop = page->m_cardWidgets.first()->mapTo(
            page->m_scrollArea->viewport(), QPoint(0, 0)).y();
        check(firstCardTop == 6, QStringLiteral("第一张卡片顶部留出一点空隙"),
              QStringLiteral("y=%1 px").arg(firstCardTop));
    }

    const QString shotPath = QDir(QCoreApplication::applicationDirPath())
        .filePath(QStringLiteral("mods_gaps_after.png"));
    const bool shotOk = window.grab().save(shotPath);
    fprintf(stderr, "  [shot] %s (%s)\n", qPrintable(shotPath),
            shotOk ? "ok" : "failed");

    fprintf(stderr, "PROBE RESULT: %s\n", g_failures == 0 ? "PASS" : "FAIL");
    return g_failures == 0 ? 0 : 1;
}
