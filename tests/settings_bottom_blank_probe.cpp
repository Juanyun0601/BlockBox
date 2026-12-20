/**
 * @file   settings_bottom_blank_probe.cpp
 * @brief  设置页「滚到底后下面多出一截空白」探针
 *
 * 背景：设置页的内容堆栈里塞了十来张子页，早期版本外层滚动区按「所有子页里
 * 最高的那张」摆放设置页，于是切到矮一些的子页、滚到底以后还能多滚出一大段空白。
 * 现在内容堆栈外面包了一层只按当前子页量高度的容器，这个探针逐个切子页量：
 * 设置页高度、滚动条可滚距离、最后一张卡片底部到页面底部的距离。
 * 底部空白正常应该只剩页面底边距（约 24px）。
 *
 * 构建 / 运行见 tests/build_settings_bottom_blank_probe.ps1。
 */
#include <QApplication>
#include <QElapsedTimer>
#include <QLayout>
#include <QScrollArea>
#include <QScrollBar>
#include <QStackedWidget>
#include <QWidget>

#include <cstdio>
#include <cstdlib>

#include "components/CollapsibleSectionCard.h"
#include "pages/SettingsPage.h"
#include "utils/ThemeManager.h"

namespace {

/** 跑一会儿事件循环：让布局、滚动区、后台预热都稳定下来 */
void spin(int ms)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < ms)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
}

int visibleBottomIn(const QLayout *layout);

/** 一个布局里可见子项的最低点（相对父控件坐标） */
int visibleBottomIn(const QLayout *layout)
{
    if (!layout)
        return 0;
    int bottom = 0;
    for (int i = 0; i < layout->count(); ++i) {
        QLayoutItem *item = layout->itemAt(i);
        if (!item)
            continue;
        if (QWidget *w = item->widget()) {
            if (w->isVisible())
                bottom = qMax(bottom, w->geometry().bottom() + 1);
        } else if (QLayout *child = item->layout()) {
            bottom = qMax(bottom, visibleBottomIn(child));
        }
    }
    return bottom;
}

/** 子页内容的最低点 */
int contentBottomOf(const QWidget *page)
{
    if (!page)
        return 0;
    return visibleBottomIn(page->layout());
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    ThemeManager::setTheme(&app, ThemeManager::LightTheme);
    QCoreApplication::processEvents();

    QScrollArea area;
    area.resize(1180, 800);
    area.setWidgetResizable(true);
    auto *page = new SettingsPage(&area);
    area.setWidget(page);
    area.show();
    // 等后台预热把其余子页建完，再强制全部建一遍，保证量到的是「全部子页都在」的状态
    spin(4000);
    page->searchableRows();
    spin(300);

    auto *stack = page->findChild<QStackedWidget *>(QStringLiteral("settingsContentStack"));
    if (!stack) {
        std::printf("[x] 找不到设置内容堆栈\n");
        std::fflush(stdout);
        std::_Exit(1);
    }

    QScrollBar *bar = area.verticalScrollBar();
    const int tabCount = stack->count();
    std::printf("滚动区视口 %dx%d，设置页 1172x%d，子页 %d 张\n",
                area.viewport()->width(), area.viewport()->height(),
                page->height(), tabCount);
    std::printf("%-4s %-22s %7s %7s %7s %9s\n",
                "序号", "子页", "页高", "可滚动", "内容底", "底部空白");

    int worstBlank = 0;
    for (int i = 0; i < tabCount; ++i) {
        page->setCurrentSettingsTab(i);
        spin(250);
        QWidget *current = stack->currentWidget();
        if (!current)
            continue;
        const int contentBottom = contentBottomOf(current);
        const int blank = page->height() - contentBottom;
        worstBlank = qMax(worstBlank, blank);
        std::printf("%-4d %-22s %7d %7d %7d %9d\n",
                    i,
                    qUtf8Printable(page->tabTitle(i)),
                    page->height(),
                    bar->maximum(),
                    contentBottom,
                    blank);
        std::fflush(stdout);
    }

    std::printf("最坏底部空白：%d px（正常应约等于页面底边距 24px）\n", worstBlank);
    std::fflush(stdout);

    // 顺手把两张最容易看出问题的页面滚到底截图，方便肉眼复核
    for (const int tab : {3, 0}) {
        page->setCurrentSettingsTab(tab);
        spin(300);
        bar->setValue(bar->maximum());
        spin(150);
        const QString file = QStringLiteral("probe_out/settings_blank_tab%1.png").arg(tab);
        area.grab().save(file);
        std::printf("截图：%s\n", qUtf8Printable(file));
        std::fflush(stdout);
    }

    // 动态对照：在常规设置里折叠 / 展开一张卡片，内容高度变化后滚动区也要跟着变
    page->setCurrentSettingsTab(0);
    spin(250);
    if (QWidget *current = stack->currentWidget()) {
        const auto cards = current->findChildren<CollapsibleSectionCard *>();
        if (!cards.isEmpty()) {
            const int beforeH = page->height();
            const int beforeMax = bar->maximum();
            cards.first()->setCollapsed(!cards.first()->isCollapsed());
            spin(250);
            std::printf("[动态] 折叠卡片：页高 %d → %d，可滚动 %d → %d，底部空白 %d\n",
                        beforeH, page->height(), beforeMax, bar->maximum(),
                        page->height() - contentBottomOf(current));
            cards.first()->setCollapsed(!cards.first()->isCollapsed());
            spin(250);
            std::printf("[动态] 再展开：页高 %d，可滚动 %d，底部空白 %d\n",
                        page->height(), bar->maximum(),
                        page->height() - contentBottomOf(current));
        }
    }
    std::fflush(stdout);

    // 探针直接结束进程：主程序的后台任务在无事件循环时析构会崩
    std::_Exit(0);
}
