// 验证「长历史向前分帧插入」的滚动锚点算法：
// 模拟 AiChatPage::processProgressiveHistoryBatch 的插入 + 布局 + 滚动修正，
// 检查在贴底/用户上翻两种情况下，视口里的内容是否保持不动。
#include <QApplication>
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFrame>
#include <QLabel>
#include <QScrollArea>
#include <QScrollBar>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>
#include <cstdio>

static QWidget *makeItem(QWidget *parent, int h, const QString &text)
{
    auto *w = new QFrame(parent);
    auto *l = new QVBoxLayout(w);
    l->setContentsMargins(4, 4, 4, 4);
    auto *lab = new QLabel(text, w);
    lab->setWordWrap(true);
    lab->setFixedHeight(h);
    l->addWidget(lab);
    return w;
}

int main(int argc, char **argv)
{
    QApplication app(argc, argv);

    QWidget win;
    win.resize(700, 620);
    auto *outer = new QVBoxLayout(&win);
    outer->setContentsMargins(0, 0, 0, 0);
    auto *area = new QScrollArea(&win);
    area->setWidgetResizable(true);
    auto *container = new QWidget;
    auto *layout = new QVBoxLayout(container);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(6);
    area->setWidget(container);
    outer->addWidget(area);

    const int total = 400;
    for (int i = 200; i < total; ++i)
        layout->addWidget(makeItem(container, 40 + (i % 5) * 30, QStringLiteral("最新消息 %1").arg(i)));
    layout->addStretch();

    win.show();
    QCoreApplication::processEvents();
    QApplication::processEvents();

    QScrollBar *sb = area->verticalScrollBar();
    sb->setValue(sb->maximum());
    QCoreApplication::processEvents();
    printf("initial max=%d value=%d\n", sb->maximum(), sb->value());

    // 贴底状态：向前批量插入，必须始终停在底部
    int next = 199;
    QElapsedTimer t;
    t.start();
    int batches = 0;
    while (next >= 0)
    {
        const int oldValue = sb->value();
        const int oldMax = sb->maximum();
        const bool wasAtBottom = (oldMax - oldValue) <= 4;
        QElapsedTimer bt;
        bt.start();
        while (next >= 0 && bt.elapsed() < 6)
        {
            QWidget *w = makeItem(container, 40 + (next % 5) * 30, QStringLiteral("更早消息 %1").arg(next));
            layout->insertWidget(0, w);
            --next;
        }
        layout->activate();
        QCoreApplication::sendPostedEvents(container, QEvent::LayoutRequest);
        const int newMax = sb->maximum();
        if (wasAtBottom)
        {
            sb->setValue(newMax);
            const int token = batches;
            QTimer::singleShot(0, &app, [sb, token, batches]() {
                Q_UNUSED(token);
                Q_UNUSED(batches);
                sb->setValue(sb->maximum());
            });
        }
        else
        {
            sb->setValue(qBound(0, oldValue + (newMax - oldMax), newMax));
        }
        QCoreApplication::processEvents();
        ++batches;
    }
    printf("prepend-at-bottom batches=%d totalMs=%.1f finalMax=%d finalValue=%d gap=%d\n",
           batches, t.nsecsElapsed() / 1e6, sb->maximum(), sb->value(),
           sb->maximum() - sb->value());

    // 用户上翻场景：先滚到中间，记录一条参考消息相对视口的位置，
    // 再向前插入 100 条，检查该消息在视口里的位置不变。
    for (int i = 0; i < 100; ++i)
        layout->insertWidget(i, makeItem(container, 40 + (i % 5) * 30, QStringLiteral("预置消息 %1").arg(i)));
    layout->activate();
    QCoreApplication::processEvents();
    sb->setValue(sb->maximum() / 2);
    QCoreApplication::processEvents();

    // 找当前视口顶部附近的一条可见消息作为参照
    QWidget *anchor = nullptr;
    int anchorY = 0;
    for (int i = 0; i < layout->count(); ++i)
    {
        QWidget *w = layout->itemAt(i)->widget();
        if (!w)
            continue;
        const int y = w->mapTo(container, QPoint(0, 0)).y();
        if (y >= sb->value() && (!anchor || y < anchorY))
        {
            anchor = w;
            anchorY = y;
        }
    }
    if (anchor)
    {
        const int startValue = sb->value();
        const int beforeRel = anchorY - startValue;
        double maxShift = 0;
        bool fixPending = false;
        int anchorValue = 0, anchorMax = 0;
        for (int round = 0; round < 40; ++round)
        {
            QWidget *w = makeItem(container, 40 + (round % 5) * 30, QStringLiteral("新增更早 %1").arg(round));
            const int oldValue = sb->value();
            const int oldMax = sb->maximum();
            layout->insertWidget(0, w);
            layout->activate();
            QCoreApplication::sendPostedEvents(container, QEvent::LayoutRequest);
            const int newMax = sb->maximum();
            sb->setValue(qBound(0, oldValue + (newMax - oldMax), newMax));
            if (!fixPending)
            {
                fixPending = true;
                anchorValue = oldValue;
                anchorMax = oldMax;
                QTimer::singleShot(0, [&]() {
                    if (!fixPending)
                        return;
                    const int m = sb->maximum();
                    sb->setValue(qBound(0, anchorValue + (m - anchorMax), m));
                    fixPending = false;
                });
            }
            QCoreApplication::processEvents();
            const int nowY = anchor->mapTo(container, QPoint(0, 0)).y();
            const double shift = double(nowY - sb->value()) - double(beforeRel);
            maxShift = qMax(maxShift, qAbs(shift));
        }
        printf("prepend-while-scrolled anchor=%s maxViewShift=%.1fpx scrollValue=%d\n",
               qPrintable(anchor->findChild<QLabel *>()->text()), maxShift, sb->value());
    }
    else
    {
        printf("prepend-while-scrolled no-anchor-found\n");
    }
    return 0;
}
