// 文字描边 + 滚动 视觉探针
//
// 场景：启动游戏详情页的启动日志控件（OutlinedTextEdit，描边层 + 正文）。
// 现象：滚动日志后描边与正文错位。
// 校验点：
//   1. 任意滚动位置整幅重绘后，描边层必须与正文逐像素重合（与「同状态新建编辑器」比对）；
//   2. 描边像素必须贴着字形（外描边环的每个像素附近都要有字形像素）；
//   3. 打印重建耗时，判断每次滚动重建描边层的代价。
//
// 输出 PNG 到 D:/BlockBox/_out 供人工核对。

#include <QAbstractTextDocumentLayout>
#include <QApplication>
#include <QColor>
#include <QDir>
#include <QElapsedTimer>
#include <QFont>
#include <QFrame>
#include <QImage>
#include <QPalette>
#include <QPixmap>
#include <QScrollBar>
#include <QTextEdit>
#include <QTextOption>

#include <cstdio>

#include "OutlinedTextEdit.h"
#include "TextOutlineLayer.h"

namespace
{

const QColor kTextColor(255, 64, 64);   ///< 正文字色（红），与白色描边区分
const QColor kOutlineColor(255, 255, 255);
const QSize kViewportSize(760, 420);
const int kLogLines = 80;

int g_failures = 0;

void check(const char *name, bool ok, const QString &detail = QString())
{
    std::printf("[%s] %-46s %s\n", ok ? " OK " : "FAIL", name,
                qUtf8Printable(detail));
    if (!ok)
        ++g_failures;
}

/// 造一台「启动日志」编辑器：与 pages/LaunchDetailsPage.cpp 的配置保持一致
OutlinedTextEdit *makeLogEditor(int lines)
{
    auto *edit = new OutlinedTextEdit();
    edit->setObjectName(QStringLiteral("detailsTextEdit"));
    edit->setOutlineColor(kOutlineColor);
    edit->setOutlineWidth(1);
    edit->setReadOnly(true);
    edit->setUndoRedoEnabled(false);
    edit->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    edit->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    edit->setLineWrapMode(QTextEdit::WidgetWidth);
    edit->setWordWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    edit->setFrameShape(QFrame::NoFrame);

    QFont logFont(QStringLiteral("Consolas"), 11);
    logFont.setStyleHint(QFont::Monospace);
    edit->setFont(logFont);

    QPalette pal = edit->palette();
    pal.setColor(QPalette::Base, QColor(24, 24, 24));
    pal.setColor(QPalette::Text, kTextColor);
    pal.setColor(QPalette::WindowText, kTextColor);
    edit->setPalette(pal);

    for (int i = 0; i < lines; ++i)
    {
        // 每行文字长度都不一样：错位的描边层不可能碰巧叠在另一行的字形上，
        // 以免把「错位」误判成「对齐」。
        edit->append(QString(
            "<span style='color:#ff8080'>[21:15:%1.000]</span> "
            "<span style='color:#ff3030'>正在准备启动 Minecraft 1.21.4，"
            "加载实例 BlockBox Test Instance（第 %2 行）%3</span>")
            .arg(i % 60, 2, 10, QLatin1Char('0'))
            .arg(i + 1)
            .arg(QString(i % 9 + 1, QLatin1Char('='))));
    }
    edit->resize(kViewportSize + QSize(edit->verticalScrollBar()->sizeHint().width()
                                           + 2 * edit->frameWidth() + 2,
                                       2 * edit->frameWidth() + 2));
    return edit;
}

QImage grabViewport(OutlinedTextEdit *edit)
{
    // 视口整幅重绘：grab() 会走完整 paintEvent，而不是屏幕滚动时的局部拷贝
    return edit->viewport()->grab().toImage();
}

inline bool isRingPixel(const QColor &c)
{
    return c.red() > 200 && c.green() > 200 && c.blue() > 200;
}

inline bool isGlyphPixel(const QColor &c)
{
    // 正文统一用红色系：描边是白色，靠「红多绿蓝少」把字形像素挑出来
    return c.red() > 120 && c.red() - c.green() > 60 && c.red() - c.blue() > 60;
}

struct LayerStats
{
    int ringPixels = 0;
    int orphanRing = 0;
    QRect ringBox;
    QRect glyphBox;
};

/// 统计描边像素是否贴着字形：外描边宽度 w 时，环上任意像素与字形的
/// 切比雪夫距离不应超过 w + 1（抗锯齿余量）。
LayerStats analyzeLayer(const QImage &img, int outlineWidth)
{
    LayerStats st;
    const int radius = outlineWidth + 1;
    QImage glyphMask(img.size(), QImage::Format_Grayscale8);
    glyphMask.fill(0);
    for (int y = 0; y < img.height(); ++y)
    {
        const QRgb *line = reinterpret_cast<const QRgb *>(img.constScanLine(y));
        uchar *maskLine = glyphMask.scanLine(y);
        for (int x = 0; x < img.width(); ++x)
            maskLine[x] = isGlyphPixel(QColor(line[x])) ? 255 : 0;
    }

    for (int y = 0; y < img.height(); ++y)
    {
        const QRgb *line = reinterpret_cast<const QRgb *>(img.constScanLine(y));
        for (int x = 0; x < img.width(); ++x)
        {
            const QColor c(line[x]);
            if (isGlyphPixel(c))
                st.glyphBox = st.glyphBox.united(QRect(x, y, 1, 1));
            if (!isRingPixel(c))
                continue;
            ++st.ringPixels;
            st.ringBox = st.ringBox.united(QRect(x, y, 1, 1));

            bool near = false;
            for (int dy = -radius; dy <= radius && !near; ++dy)
            {
                const int gy = y + dy;
                if (gy < 0 || gy >= glyphMask.height())
                    continue;
                const uchar *row = glyphMask.constScanLine(gy);
                for (int dx = -radius; dx <= radius; ++dx)
                {
                    const int gx = x + dx;
                    if (gx < 0 || gx >= glyphMask.width())
                        continue;
                    if (row[gx])
                    {
                        near = true;
                        break;
                    }
                }
            }
            if (!near)
                ++st.orphanRing;
        }
    }
    return st;
}

int diffPixelCount(const QImage &a, const QImage &b, int tolerance = 8)
{
    if (a.size() != b.size() || a.isNull() || b.isNull())
        return -1;
    int diff = 0;
    const QImage ia = a.convertToFormat(QImage::Format_ARGB32);
    const QImage ib = b.convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < ia.height(); ++y)
    {
        const QRgb *la = reinterpret_cast<const QRgb *>(ia.constScanLine(y));
        const QRgb *lb = reinterpret_cast<const QRgb *>(ib.constScanLine(y));
        for (int x = 0; x < ia.width(); ++x)
        {
            const QColor ca(la[x]);
            const QColor cb(lb[x]);
            if (qAbs(ca.red() - cb.red()) > tolerance
                || qAbs(ca.green() - cb.green()) > tolerance
                || qAbs(ca.blue() - cb.blue()) > tolerance)
                ++diff;
        }
    }
    return diff;
}

void saveCrop(const QImage &img, const QString &path)
{
    QDir().mkpath(QStringLiteral("D:/BlockBox/_out"));
    if (img.save(path))
        std::printf("       shot %s %dx%d\n", qUtf8Printable(path),
                    img.width(), img.height());
}

}  // namespace

int main(int argc, char **argv)
{
    QApplication app(argc, argv);

    // ── 基线：滚动位置 0 ──
    OutlinedTextEdit *edit = makeLogEditor(kLogLines);
    const QImage shot0 = grabViewport(edit);
    const LayerStats base = analyzeLayer(shot0, edit->outlineWidth());
    check("基线（未滚动）描边像素存在",
          base.ringPixels > 500,
          QStringLiteral("ring=%1 glyph=%2").arg(base.ringPixels).arg(!base.glyphBox.isNull()));
    check("基线（未滚动）描边贴合字形",
          base.ringPixels > 0 && base.orphanRing * 100 / qMax(1, base.ringPixels) < 3,
          QStringLiteral("游离 %1 / %2 = %3%")
              .arg(base.orphanRing).arg(base.ringPixels)
              .arg(base.ringPixels ? base.orphanRing * 100.0 / base.ringPixels : 0.0, 0, 'f', 2));
    saveCrop(shot0, QStringLiteral("D:/BlockBox/_out/outline_scroll_base.png"));

    // ── 滚动 37px 后整幅重绘 ──
    const int kScroll = 37;
    edit->verticalScrollBar()->setValue(kScroll);
    const QImage shotScrolled = grabViewport(edit);

    // 同状态参照：先让它排版出滚动范围（首帧抓图完成排版），再滚到 37px，
    // 之后整幅重绘必须与「一直停在 37px 的编辑器」逐像素一致。
    OutlinedTextEdit *reference = makeLogEditor(kLogLines);
    reference->document()->documentLayout()->documentSize();
    reference->viewport()->grab();          // 首帧：排版完成，此时停在顶部
    reference->verticalScrollBar()->setValue(kScroll);
    const QImage shotReference = grabViewport(reference);
    std::printf("       scroll 值：edit=%d ref=%d (max %d)\n",
                edit->verticalScrollBar()->value(),
                reference->verticalScrollBar()->value(),
                edit->verticalScrollBar()->maximum());

    const int diff = diffPixelCount(shotScrolled, shotReference);
    check("滚动 37px 后重绘 == 同状态首帧",
          diff >= 0 && diff == 0,
          QStringLiteral("差异像素 %1 / %2").arg(diff).arg(shotScrolled.width() * shotScrolled.height()));

    const LayerStats scrolled = analyzeLayer(shotScrolled, edit->outlineWidth());
    check("滚动 37px 后描边仍贴合字形",
          scrolled.ringPixels > 0
              && scrolled.orphanRing * 100 / qMax(1, scrolled.ringPixels) < 3,
          QStringLiteral("游离 %1 / %2 = %3%")
              .arg(scrolled.orphanRing).arg(scrolled.ringPixels)
              .arg(scrolled.ringPixels ? scrolled.orphanRing * 100.0 / scrolled.ringPixels : 0.0, 0, 'f', 2));

    std::printf("       基线  ringBox=(%d,%d %dx%d) glyphBox=(%d,%d %dx%d)\n",
                base.ringBox.x(), base.ringBox.y(), base.ringBox.width(), base.ringBox.height(),
                base.glyphBox.x(), base.glyphBox.y(), base.glyphBox.width(), base.glyphBox.height());
    std::printf("       滚动后 ringBox=(%d,%d %dx%d) glyphBox=(%d,%d %dx%d)\n",
                scrolled.ringBox.x(), scrolled.ringBox.y(), scrolled.ringBox.width(), scrolled.ringBox.height(),
                scrolled.glyphBox.x(), scrolled.glyphBox.y(), scrolled.glyphBox.width(), scrolled.glyphBox.height());

    saveCrop(shotScrolled, QStringLiteral("D:/BlockBox/_out/outline_scroll_after_scroll.png"));
    saveCrop(shotReference, QStringLiteral("D:/BlockBox/_out/outline_scroll_reference.png"));

    // ── 连续滚动：每一步都要贴合（模拟滚轮一路下滑） ──
    int worstOrphanPercent = 0;
    for (int step = 1; step <= 8; ++step)
    {
        edit->verticalScrollBar()->setValue(kScroll + step * 23);
        const QImage shot = grabViewport(edit);
        const LayerStats st = analyzeLayer(shot, edit->outlineWidth());
        const int percent = st.ringPixels ? st.orphanRing * 100 / st.ringPixels : 100;
        worstOrphanPercent = qMax(worstOrphanPercent, percent);
        std::printf("       scroll=%-4d ring=%-6d orphan=%-6d (%d%%)\n",
                    kScroll + step * 23, st.ringPixels, st.orphanRing, percent);
    }
    check("连续滚动 8 步描边始终贴合字形", worstOrphanPercent < 3,
          QStringLiteral("最差游离 %1%").arg(worstOrphanPercent));

    // ── 滚回顶部：描边要回到正确位置 ──
    edit->verticalScrollBar()->setValue(0);
    const QImage shotBack = grabViewport(edit);
    const int backDiff = diffPixelCount(shotBack, shot0);
    check("滚回顶部 == 基线", backDiff >= 0 && backDiff == 0,
          QStringLiteral("差异像素 %1").arg(backDiff));

    // ── 重建耗时：滚动时每帧都要重建描边层，确认代价可接受 ──
    {
        QElapsedTimer timer;
        const int kRounds = 20;
        timer.start();
        for (int i = 0; i < kRounds; ++i)
        {
            edit->verticalScrollBar()->setValue(i * 17);
            edit->viewport()->grab();
        }
        const double avgGrab = double(timer.elapsed()) / kRounds;

        timer.restart();
        for (int i = 0; i < kRounds; ++i)
            TextOutlineLayer::renderTextEdit(edit, edit->viewport()->size());
        const double avgText = double(timer.elapsed()) / kRounds;

        timer.restart();
        const QImage textImg = TextOutlineLayer::renderTextEdit(edit, edit->viewport()->size());
        for (int i = 0; i < kRounds; ++i)
        {
            const QImage ring = TextOutlineLayer::buildOutlineRing(textImg, edit->outlineWidth());
            TextOutlineLayer::colorizeRing(ring, kOutlineColor, 1.0);
        }
        const double avgRing = double(timer.elapsed()) / kRounds;

        std::printf("       重建耗时：整幅 grab %.2f ms / 文字离屏 %.2f ms / 膨胀染色 %.2f ms\n",
                    avgGrab, avgText, avgRing);
    }

    // ── 长日志（真实启动日志动辄上千行）：深滚动后重建仍然贴合、代价可控 ──
    {
        OutlinedTextEdit *longLog = makeLogEditor(3000);
        longLog->document()->documentLayout()->documentSize();
        longLog->verticalScrollBar()->setValue(longLog->verticalScrollBar()->maximum() / 2);
        const QImage shotLong = grabViewport(longLog);
        const LayerStats st = analyzeLayer(shotLong, longLog->outlineWidth());
        check("3000 行日志深滚动后描边贴合字形",
              st.ringPixels > 0 && st.orphanRing * 100 / qMax(1, st.ringPixels) < 3,
              QStringLiteral("游离 %1 / %2 = %3%")
                  .arg(st.orphanRing).arg(st.ringPixels)
                  .arg(st.ringPixels ? st.orphanRing * 100.0 / st.ringPixels : 0.0, 0, 'f', 2));

        QElapsedTimer timer;
        const int kRounds = 10;
        timer.start();
        for (int i = 0; i < kRounds; ++i)
        {
            longLog->verticalScrollBar()->setValue(longLog->verticalScrollBar()->maximum() / 2 + i * 13);
            longLog->viewport()->grab();
        }
        std::printf("       [参考] 3000 行整幅 grab（含 Qt 自身全量重绘） %.2f ms\n",
                    double(timer.elapsed()) / kRounds);

        // 真实滚动时 Qt 只重画露出来的那一条，新增代价就是重建描边层本身
        timer.restart();
        for (int i = 0; i < kRounds; ++i)
        {
            longLog->verticalScrollBar()->setValue(longLog->verticalScrollBar()->maximum() / 2 + i * 13);
            const QImage textImg = TextOutlineLayer::renderTextEdit(longLog, longLog->viewport()->size());
            const QImage ring = TextOutlineLayer::buildOutlineRing(textImg, longLog->outlineWidth());
            TextOutlineLayer::colorizeRing(ring, kOutlineColor, 1.0);
        }
        std::printf("       3000 行日志：滚动一帧的新增代价 %.2f ms\n",
                    double(timer.elapsed()) / kRounds);

        // 关掉描边做对照：确认整幅 grab 的耗时来自 Qt 自己，不是描边层
        longLog->setOutlineEnabled(false);
        timer.restart();
        for (int i = 0; i < kRounds; ++i)
        {
            longLog->verticalScrollBar()->setValue(longLog->verticalScrollBar()->maximum() / 2 + i * 13);
            longLog->viewport()->grab();
        }
        std::printf("       [对照] 3000 行关掉描边后整幅 grab %.2f ms\n",
                    double(timer.elapsed()) / kRounds);
        longLog->setOutlineEnabled(true);
    }

    std::printf("\nfailures: %d\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
