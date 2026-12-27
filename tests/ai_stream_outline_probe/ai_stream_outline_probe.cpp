// AI 助手流式阶段描边性能探针（贴近真实结构）：
// QScrollArea + 消息容器 + 历史气泡 + 流式 OutlinedTextEdit（高度随正文增长），
// 每 50ms 追加正文并滚到底部，统计每拍耗时与 paintEvent 矩形大小。
#include <QApplication>
#include <QElapsedTimer>
#include <QFile>
#include <QFrame>
#include <QHash>
#include <QLabel>
#include <QImage>
#include <QPainter>
#include <QPaintEvent>
#include <QRegion>
#include <QScrollArea>
#include <QScrollBar>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include "OutlinedTextEdit.h"

namespace {
struct PaintCounter : QObject
{
    QHash<QString, int> counts;
    QHash<QString, qint64> areas;
    QHash<QObject *, qint64> byPtr;
    int total = 0;
    bool eventFilter(QObject *obj, QEvent *ev) override
    {
        if (ev->type() == QEvent::Paint)
        {
            if (auto *w = qobject_cast<QWidget *>(obj))
            {
                const QString key = QString::fromLatin1(w->metaObject()->className())
                    + QLatin1Char(':') + w->objectName();
                ++counts[key];
                if (auto *pe = static_cast<QPaintEvent *>(ev))
                {
                    const qint64 a = qint64(pe->rect().width()) * pe->rect().height();
                    areas[key] += a;
                    byPtr[w] += a;
                }
                ++total;
            }
        }
        return QObject::eventFilter(obj, ev);
    }
    QString describe(QWidget *w) const
    {
        if (!w)
            return QString();
        QWidget *p = w->parentWidget();
        QString s = QString::fromLatin1(w->metaObject()->className()) + QLatin1Char('#') + w->objectName()
                    + QLatin1Char('(') + QString::number(w->width()) + QLatin1Char('x')
                    + QString::number(w->height()) + QStringLiteral(") parent=");
        if (p)
            s += QString::fromLatin1(p->metaObject()->className()) + QLatin1Char('#') + p->objectName();
        return s;
    }
};

struct ProbeEdit : OutlinedTextEdit
{
    using OutlinedTextEdit::OutlinedTextEdit;
    QVector<QRect> rects;
    int paintCount = 0;
    void paintEvent(QPaintEvent *e) override
    {
        rects.append(e->rect());
        ++paintCount;
        OutlinedTextEdit::paintEvent(e);
    }
    QString takeRectsSummary()
    {
        QString s;
        for (const QRect &r : rects)
            s += QStringLiteral("%1x%2 ").arg(r.width()).arg(r.height());
        rects.clear();
        return s;
    }
};

QString makeText(int chars)
{
    QString s;
    s.reserve(chars * 3);
    const QString base = QStringLiteral(
        "方块盒子的流式渲染探针文本用于模拟模型输出的中文正文内容。"
        "这里包含一些代码 `int main()` 与链接 [示例](https://example.com) 以贴近真实 Markdown 输入。");
    while (s.size() < chars)
        s += base;
    return s.left(chars);
}
} // namespace

int main(int argc, char **argv)
{
    QFile log(QStringLiteral("ai_stream_outline_probe.log"));
    log.open(QIODevice::WriteOnly | QIODevice::Truncate);
    auto say = [&](const QString &s) {
        log.write((s + QStringLiteral("\n")).toUtf8());
        log.flush();
    };

    QApplication app(argc, argv);
    PaintCounter paintCounter;
    app.installEventFilter(&paintCounter);
    const bool outline = !(argc > 1 && QString::fromLocal8Bit(argv[1]) == QLatin1String("off"));

    QWidget win;
    win.resize(860, 720);
    auto *root = new QVBoxLayout(&win);
    root->setContentsMargins(0, 0, 0, 0);
    auto *area = new QScrollArea(&win);
    area->setWidgetResizable(true);
    area->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *container = new QWidget();
    auto *msgLayout = new QVBoxLayout(container);
    msgLayout->setContentsMargins(24, 16, 24, 16);
    msgLayout->setSpacing(8);
    area->setWidget(container);
    root->addWidget(area, 1);

    for (int i = 0; i < 10; ++i)
    {
        auto *l = new QLabel(QStringLiteral(
            "### 历史消息 %1\n\n这是之前的 **Markdown** 回复，包含列表：\n\n"
            "- 第一项说明\n- 第二项说明\n\n结尾还有一段较长的总结文字。").arg(i), container);
        l->setWordWrap(true);
        msgLayout->addWidget(l);
    }

    auto *bubble = new QFrame(container);
    auto *bl = new QVBoxLayout(bubble);
    bl->setContentsMargins(14, 10, 14, 10);
    auto *edit = new ProbeEdit(bubble);
    edit->setOutlineEnabled(outline);
    const int staticMode = qEnvironmentVariableIntValue("PROBE_STATIC");
    if (staticMode >= 1) {
        edit->setAttribute(Qt::WA_StaticContents, true);
        edit->viewport()->setAttribute(Qt::WA_StaticContents, true);
    }
    if (staticMode >= 2) {
        container->setAttribute(Qt::WA_StaticContents, true);
        area->viewport()->setAttribute(Qt::WA_StaticContents, true);
        area->setAttribute(Qt::WA_StaticContents, true);
    }
    edit->setReadOnly(true);
    edit->setUndoRedoEnabled(false);
    edit->setAcceptRichText(false);
    edit->setFrameStyle(QFrame::NoFrame);
    edit->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    edit->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    edit->setLineWrapMode(QTextEdit::WidgetWidth);
    edit->document()->setDocumentMargin(0);
    bl->addWidget(edit);
    msgLayout->addWidget(bubble);
    msgLayout->addStretch();

    win.show();
    QCoreApplication::processEvents();

    say(QStringLiteral("dpr=%1 viewport=%2x%3 outline=%4")
            .arg(edit->devicePixelRatioF())
            .arg(edit->viewport()->width()).arg(edit->viewport()->height()).arg(outline));

    const int target = (argc > 3) ? qMax(400, QString::fromLocal8Bit(argv[3]).toInt()) : 8000;
    const int step = 40;
    const bool useNewlines = (argc > 2 && QString::fromLocal8Bit(argv[2]) == QLatin1String("nl"));
    QString content;
    content.reserve(target);
    QElapsedTimer wall;
    wall.start();
    double sumMs = 0, maxMs = 0, sumPaintRectsArea = 0;
    double insertMs = 0, heightMs = 0, scrollMs = 0, pumpMs = 0, layoutMs = 0;
    int ticks = 0, totalPaints = 0;
    int lastMaxRectH = 0;
    qint64 lastArea = 0;
    QString sample;
    while (content.size() < target)
    {
        const int n = qMin(step, target - content.size());
        QString chunk = makeText(n);
        if (useNewlines && (content.size() / 120) != ((content.size() + chunk.size()) / 120))
            chunk += QLatin1Char('\n');
        content += chunk;

        QElapsedTimer t;
        t.start();
        edit->moveCursor(QTextCursor::End);
        edit->insertPlainText(chunk);
        insertMs += t.nsecsElapsed() / 1e6;

        QElapsedTimer th;
        th.start();
        const int h = qMax(int(edit->document()->size().height()) + 2,
                           edit->fontMetrics().height() + 4);
        edit->setFixedHeight(h);
        heightMs += th.nsecsElapsed() / 1e6;

        QElapsedTimer ts;
        ts.start();
        QScrollBar *sb = area->verticalScrollBar();
        sb->setValue(sb->maximum());
        scrollMs += ts.nsecsElapsed() / 1e6;

        QElapsedTimer tl;
        tl.start();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::LayoutRequest);
        layoutMs += tl.nsecsElapsed() / 1e6;

        QElapsedTimer tp;
        tp.start();
        QCoreApplication::processEvents();
        pumpMs += tp.nsecsElapsed() / 1e6;

        const double ms = t.nsecsElapsed() / 1e6;
        sumMs += ms;
        maxMs = qMax(maxMs, ms);
        totalPaints += edit->paintCount;
        edit->paintCount = 0;
        int tickMaxH = 0;
        qint64 tickArea = 0;
        for (const QRect &r : edit->rects) {
            tickMaxH = qMax(tickMaxH, r.height());
            tickArea += qint64(r.width()) * r.height();
        }
        sumPaintRectsArea += tickArea;
        lastMaxRectH = tickMaxH;
        lastArea = tickArea;
        edit->rects.clear();
        if (ticks == 0)
            sample = QStringLiteral("%1x%2").arg(edit->viewport()->width()).arg(edit->viewport()->height());
        ++ticks;

        if (content.size() % 2000 < step)
        {
            say(QStringLiteral("len=%1 vpH=%2 tick avg=%3ms max=%4ms paints=%5 lastMaxRectH=%6 lastArea=%7")
                    .arg(content.size())
                    .arg(edit->viewport()->height())
                    .arg(sumMs / ticks, 0, 'f', 2)
                    .arg(maxMs, 0, 'f', 2)
                    .arg(totalPaints)
                    .arg(lastMaxRectH)
                    .arg(lastArea));
        }
    }
    say(QStringLiteral("DONE ticks=%1 avg=%2ms max=%3ms paints=%4 avgPaintedArea=%5 wall=%6ms insert=%7 height=%8 scroll=%9 layout=%10 pump=%11")
            .arg(ticks).arg(sumMs / ticks, 0, 'f', 2).arg(maxMs, 0, 'f', 2)
            .arg(totalPaints)
            .arg(sumPaintRectsArea / qMax(1, totalPaints), 0, 'f', 0)
            .arg(wall.elapsed())
            .arg(insertMs / qMax(1, ticks), 0, 'f', 2)
            .arg(heightMs / qMax(1, ticks), 0, 'f', 2)
            .arg(scrollMs / qMax(1, ticks), 0, 'f', 2)
            .arg(layoutMs / qMax(1, ticks), 0, 'f', 2)
            .arg(pumpMs / qMax(1, ticks), 0, 'f', 2));

    {
        QList<QPair<QString, int>> list;
        for (auto it = paintCounter.counts.constBegin(); it != paintCounter.counts.constEnd(); ++it)
            list.append(qMakePair(it.key(), it.value()));
        std::sort(list.begin(), list.end(),
                  [](const QPair<QString, int> &a, const QPair<QString, int> &b) { return a.second > b.second; });
        QString s;
        for (int i = 0; i < qMin(8, list.size()); ++i)
            s += QStringLiteral("%1=%2 ").arg(list.at(i).first).arg(list.at(i).second);
        say(QStringLiteral("PAINT-COUNT total=%1 %2").arg(paintCounter.total).arg(s));

        QList<QPair<QString, qint64>> areaList;
        for (auto it = paintCounter.areas.constBegin(); it != paintCounter.areas.constEnd(); ++it)
            areaList.append(qMakePair(it.key(), it.value()));
        std::sort(areaList.begin(), areaList.end(),
                  [](const QPair<QString, qint64> &a, const QPair<QString, qint64> &b) { return a.second > b.second; });
        QString as;
        for (int i = 0; i < qMin(6, areaList.size()); ++i)
            as += QStringLiteral("%1=%2k ").arg(areaList.at(i).first).arg(areaList.at(i).second / 1000);
        say(QStringLiteral("PAINT-AREA %1").arg(as));

        QList<QPair<QObject *, qint64>> ptrList;
        for (auto it = paintCounter.byPtr.constBegin(); it != paintCounter.byPtr.constEnd(); ++it)
            ptrList.append(qMakePair(it.key(), it.value()));
        std::sort(ptrList.begin(), ptrList.end(),
                  [](const QPair<QObject *, qint64> &a, const QPair<QObject *, qint64> &b) { return a.second > b.second; });
        for (int i = 0; i < qMin(6, ptrList.size()); ++i)
        {
            auto *w = qobject_cast<QWidget *>(ptrList.at(i).first);
            say(QStringLiteral("PAINT-TOP %1k %2").arg(ptrList.at(i).second / 1000).arg(paintCounter.describe(w)));
        }
    }

    // ---- 正确性：任意脏区序列增量绘制，必须与整幅重绘逐像素一致 ----
    {
        auto configure = [](OutlinedTextEdit *e, const QString &txt) {
            e->setOutlineEnabled(true);
            e->setReadOnly(true);
            e->setFocusPolicy(Qt::NoFocus);
            e->setUndoRedoEnabled(false);
            e->setAcceptRichText(false);
            e->setFrameStyle(QFrame::NoFrame);
            e->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
            e->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
            e->setLineWrapMode(QTextEdit::WidgetWidth);
            e->document()->setDocumentMargin(0);
            e->setPlainText(txt);
            e->moveCursor(QTextCursor::End);
            e->resize(700, 520);
        };
        OutlinedTextEdit ref;
        OutlinedTextEdit inc;
        configure(&ref, content);
        configure(&inc, content);
        ref.show();
        inc.show();
        QCoreApplication::processEvents();

        // 先确认两台编辑器整幅渲染本身完全一致（排除控件状态差异）
        {
            QImage a(inc.size(), QImage::Format_ARGB32_Premultiplied);
            QImage b(inc.size(), QImage::Format_ARGB32_Premultiplied);
            a.fill(Qt::transparent);
            b.fill(Qt::transparent);
            {
                QPainter pa(&a);
                ref.render(&pa);
            }
            {
                QPainter pb(&b);
                inc.render(&pb);
            }
            int diff = 0;
            for (int y = 0; y < a.height(); ++y) {
                const QRgb *pa = reinterpret_cast<const QRgb *>(a.constScanLine(y));
                const QRgb *pb = reinterpret_cast<const QRgb *>(b.constScanLine(y));
                for (int x = 0; x < a.width(); ++x)
                    if (pa[x] != pb[x])
                        ++diff;
            }
            say(QStringLiteral("FULL_RENDER_SELFCHECK %1 diffPixels=%2")
                    .arg(diff == 0 ? QStringLiteral("PASS") : QStringLiteral("FAIL")).arg(diff));
            if (diff > 0) {
                a.save(QStringLiteral("verify_ref_full.png"));
                b.save(QStringLiteral("verify_inc_full.png"));
            }
        }

        quint32 rng = 0x1234567u;
        auto nextRand = [&rng]() { rng = rng * 1664525u + 1013904223u; return rng >> 8; };

        // 每次只渲染一个脏区到独立画布，再拿该脏区与整幅渲染比对：
        // 逐块验证增量绘制与整幅绘制逐像素一致。QWidget::render 每次会把画布
        // 其余部分重置掉，不能把多次结果累积到同一张图上，所以逐块比对。
        auto checkRegions = [&](int count, int scrollValue) {
            ref.verticalScrollBar()->setValue(scrollValue);
            inc.verticalScrollBar()->setValue(scrollValue);
            QImage reference(ref.size(), QImage::Format_ARGB32_Premultiplied);
            reference.fill(Qt::transparent);
            {
                QPainter fp(&reference);
                ref.render(&fp);
            }
            int diff = 0, maxChannel = 0, compared = 0;
            for (int i = 0; i < count; ++i) {
                const int w = 40 + int(nextRand() % 360);
                const int h = 12 + int(nextRand() % 140);
                const int x = int(nextRand() % qMax(1, inc.width() - w + 1));
                const int y = int(nextRand() % qMax(1, inc.height() - h + 1));
                const QRect r(x, y, w, h);
                QImage chunk(inc.size(), QImage::Format_ARGB32_Premultiplied);
                chunk.fill(Qt::transparent);
                {
                    QPainter pp(&chunk);
                    // render() 把 sourceRegion 的包围盒左上角画到 targetOffset，
                    // 传 r.topLeft() 才能让脏区留在画布原地，便于逐像素比对
                    inc.render(&pp, r.topLeft(), QRegion(r));
                }
                for (int yy = r.top(); yy <= r.bottom(); ++yy) {
                    const QRgb *a = reinterpret_cast<const QRgb *>(reference.constScanLine(yy));
                    const QRgb *b = reinterpret_cast<const QRgb *>(chunk.constScanLine(yy));
                    for (int xx = r.left(); xx <= r.right(); ++xx) {
                        const int d = qMax(qMax(qAbs(qRed(a[xx]) - qRed(b[xx])),
                                               qAbs(qGreen(a[xx]) - qGreen(b[xx]))),
                                           qMax(qAbs(qBlue(a[xx]) - qBlue(b[xx])),
                                                qAbs(qAlpha(a[xx]) - qAlpha(b[xx]))));
                        ++compared;
                        if (d > 0) { ++diff; maxChannel = qMax(maxChannel, d); }
                    }
                }
            }
            say(QStringLiteral("VERIFY %1 scroll=%2 regions=%3 comparedPixels=%4 diffPixels=%5 maxChannelDiff=%6")
                    .arg(diff == 0 ? QStringLiteral("PASS") : QStringLiteral("FAIL"))
                    .arg(scrollValue).arg(count).arg(compared).arg(diff).arg(maxChannel));
            return diff;
        };
        int totalDiff = 0;
        totalDiff += checkRegions(50, 0);
        const int maxScroll = inc.verticalScrollBar()->maximum();
        if (maxScroll > 0) {
            totalDiff += checkRegions(40, (maxScroll * 37) / 100);
            totalDiff += checkRegions(40, (maxScroll * 83) / 100);
        }
        if (totalDiff > 0) {
            QImage reference(ref.size(), QImage::Format_ARGB32_Premultiplied);
            reference.fill(Qt::transparent);
            QPainter fp(&reference);
            ref.render(&fp);
            fp.end();
            reference.save(QStringLiteral("verify_full.png"));
        }
    }

    return 0;
}
