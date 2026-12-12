/**
 * @file   settings_load_timing_probe.cpp
 * @brief  设置页加载耗时探针：量「打开设置页」和各子页首次切换的真实毫秒数
 *
 * 背景：设置页原先在构造时把十几个子页的控件一次性全建出来，首次打开要等
 * 一到两秒。现在子页按需创建（打开只建当前这一页，切过去再建，空闲后台预热），
 * 这个探针用来对比改动前后的耗时：
 *
 *   1. 首开耗时：构造整个设置页（按需创建后只建当前这一页）；
 *   2. 逐子页耗时：setCurrentSettingsTab 切到每个子页、首次把它的控件建出来；
 *   3. 旧行为开销：searchableRows() 会建全部子页（顶栏搜索需要扫描全部设置项），
 *      它的耗时≈改动前一次打开设置页的总开销。
 *
 * 探针不显示窗口（不进 showEvent），所以后台预热不会插进来干扰计时。
 * 链接主程序全部目标文件（只替换 main.cpp），构建脚本见
 * tests/build_settings_load_probe.bat。
 */
#include <QApplication>
#include <QElapsedTimer>
#include <QScrollArea>
#include <QStackedWidget>
#include <QWidget>

#include <cstdio>

#include "pages/SettingsPage.h"
#include "utils/ThemeManager.h"

namespace {

int widgetCount(const QWidget *root)
{
    return root ? root->findChildren<QWidget *>().size() : 0;
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // 和主程序一样套上真实主题样式表（四百多 KB 的 QSS 是控件创建耗时的大头，
    // 不套的话量出来的数字没有参考价值）
    ThemeManager::setTheme(&app, ThemeManager::LightTheme);
    QCoreApplication::processEvents();

    // ── 1. 首开耗时 ──
    QScrollArea area;
    area.setWidgetResizable(true);
    QElapsedTimer timer;
    timer.start();
    auto *page = new SettingsPage(&area);
    const qint64 firstOpenMs = timer.elapsed();
    area.setWidget(page);
    std::printf("[首开] 构造设置页：%lld ms（控件 %d 个）\n",
                firstOpenMs, widgetCount(page));

    auto *stack = page->findChild<QStackedWidget *>(QStringLiteral("settingsContentStack"));
    const int pageCount = stack ? stack->count() : 0;
    std::printf("[首开] 内容堆栈子页数：%d\n", pageCount);

    // ── 2. 逐子页首次切换耗时 ──
    qint64 tabSumMs = 0;
    for (int i = 0; i < pageCount; ++i) {
        QElapsedTimer tabTimer;
        tabTimer.start();
        page->setCurrentSettingsTab(i);
        const qint64 ms = tabTimer.elapsed();
        tabSumMs += ms;
        QWidget *current = stack ? stack->currentWidget() : nullptr;
        std::printf("[切页] %2d %-26s %5lld ms  控件 %4d 个  (%s)\n",
                    i,
                    qUtf8Printable(page->tabTitle(i)),
                    ms,
                    widgetCount(current),
                    current ? qUtf8Printable(current->objectName()) : "-");
    }
    std::printf("[切页] 十来个子页首次逐个切换合计：%lld ms\n", tabSumMs);

    // ── 3. 旧行为（一次把全部子页建出来）的开销 ──
    {
        QScrollArea area2;
        area2.setWidgetResizable(true);
        auto *page2 = new SettingsPage(&area2);
        area2.setWidget(page2);
        QElapsedTimer allTimer;
        allTimer.start();
        const QVector<SettingsPage::SearchableRow> rows = page2->searchableRows();
        const qint64 allMs = allTimer.elapsed();
        std::printf("[全部] 建全部子页（改动前打开设置页的等价开销）：%lld ms"
                    "，可搜索设置项 %d 条\n",
                    allMs, rows.size());
        delete page2;
    }

    // ── 4. 真的把设置页显示出来：等后台预热跑完，再逐个切页应当接近 0 ms ──
    {
        QScrollArea area3;
        area3.resize(1180, 800);
        area3.setWidgetResizable(true);
        auto *page3 = new SettingsPage(&area3);
        area3.setWidget(page3);
        area3.show();

        QElapsedTimer waitTimer;
        waitTimer.start();
        while (waitTimer.elapsed() < 5000)
            QCoreApplication::processEvents(QEventLoop::AllEvents, 20);

        qint64 worstTabMs = 0;
        for (int i = 0; i < pageCount; ++i) {
            QElapsedTimer tabTimer;
            tabTimer.start();
            page3->setCurrentSettingsTab(i);
            worstTabMs = qMax(worstTabMs, tabTimer.elapsed());
            QCoreApplication::processEvents();
        }
        std::printf("[预热] 显示后等 5 秒，再逐个切页：最慢 %lld ms（应接近 0）\n",
                    worstTabMs);
        page3->close();
        delete page3;
    }

    std::printf("结论：首开 %lld ms，改动前约等于 %lld ms 左右\n",
                firstOpenMs, firstOpenMs + tabSumMs);
    std::fflush(stdout);

    // 探针直接结束进程：MainWindow 里的后台任务在无事件循环时会崩，这里不析构
    std::_Exit(0);
}
