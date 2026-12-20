// AI 回答 Markdown 渲染性能探针
//
// 复刻 AiChatPage 收尾时的完整链路，用真实结构的 AI 回答测最坏耗时：
//   原文 Markdown → AiMarkdownStyle::toRichText → QLabel(RichText) 排版 → 绘制
// 同时对比 MarkdownOutlinedLabel 的「按可见切片绘制」与旧「整标签高度一次绘制」
// 两种描边方案，并逐像素校验两者输出一致。
//
// 用法：ai_markdown_perf_probe.exe [倍数 倍数 ...]
//   默认测 1、2、4 倍 sample_reply.md；样本文件从当前目录读取。
// 输出：控制台 + ai_markdown_perf_probe.log
#include <QApplication>
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFile>
#include <QFont>
#include <QImage>
#include <QLabel>
#include <QPainter>
#include <QPaintEvent>
#include <QPixmap>
#include <QTextDocument>
#include <QWidget>

#include <cstdio>
#include <vector>

#include "MarkdownOutlinedLabel.h"
#include "TextOutlineLayer.h"
#include "utils/AiMarkdownStyle.h"

namespace {

const int kLabelWidth = 800;     // 近似 AI 气泡正文宽度（窗口 860 减边距）
const int kViewportHeight = 600; // 近似消息区可见高度

QFile g_log;

void say(const QString &line)
{
    const QByteArray utf8 = line.toUtf8();
    std::fwrite(utf8.constData(), 1, size_t(utf8.size()), stdout);
    std::fputc('\n', stdout);
    std::fflush(stdout);
    if (g_log.isOpen())
    {
        g_log.write(utf8);
        g_log.write("\n");
        g_log.flush();
    }
}

double msSince(const QElapsedTimer &t)
{
    return double(t.nsecsElapsed()) / 1e6;
}

QString repeatMarkdown(const QString &one, int times)
{
    if (times <= 1)
        return one;
    QString out;
    out.reserve(one.size() * times + times * 64);
    for (int i = 0; i < times; ++i)
    {
        out += one;
        out += QStringLiteral("\n\n---\n\n### 附：第 %1 轮回答\n\n").arg(i + 2);
    }
    return out;
}

int forceLayout(QLabel *label, int width)
{
    label->setWordWrap(true);
    label->setFixedWidth(width);
    label->ensurePolished();
    int h = label->heightForWidth(width);
    if (h <= 0)
        h = label->sizeHint().height();
    label->setFixedSize(width, h);
    QCoreApplication::processEvents();
    return h;
}

QLabel *makePlainLabel()
{
    auto *label = new QLabel;
    label->setObjectName(QStringLiteral("msgContent"));
    label->setWordWrap(true);
    label->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    label->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    label->setTextFormat(Qt::RichText);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::LinksAccessibleByMouse);
    return label;
}

MarkdownOutlinedLabel *makeOutlineLabel()
{
    auto *label = new MarkdownOutlinedLabel;
    label->setObjectName(QStringLiteral("msgContent"));
    label->setWordWrap(true);
    label->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    label->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::LinksAccessibleByMouse);
    label->setClippedTextPainting(true);   // 与 AiChatPage 的 AI 正文标签一致
    return label;
}

/// 只渲染标签的某个可见区域（等价于滚动到该位置后的局部重绘）。
QImage renderVisibleRegion(QLabel *label, int y, int viewHeight, double *elapsedMs = nullptr)
{
    const int w = label->width();
    const int h = qMin(viewHeight, qMax(0, label->height() - y));
    const qreal dpr = label->devicePixelRatioF();
    // 渲染目标也要按设备像素比建图，否则高分屏下测到的是 1× 的软件渲染结果。
    QImage img(QSize(qMax(1, w), qMax(1, h)) * dpr, QImage::Format_ARGB32_Premultiplied);
    img.setDevicePixelRatio(dpr);
    img.fill(Qt::transparent);
    if (h <= 0 || w <= 0)
        return img;

    QPainter p(&img);
    QElapsedTimer timer;
    timer.start();
    label->render(&p, QPoint(0, 0), QRegion(0, y, w, h));
    const double ms = msSince(timer);
    p.end();
    if (elapsedMs)
        *elapsedMs = ms;
    return img;
}

/// 旧实现：每次绘制都把整个标签高度渲染成一张描边层（没有切片，也没有缓存）。
class FullOutlineLabel : public QLabel
{
public:
    using QLabel::QLabel;

    void paintEvent(QPaintEvent *event) override
    {
        const QRect r = rect();
        if (!text().isEmpty() && !r.isEmpty())
        {
            const QImage textImg = TextOutlineLayer::renderLabelText(this, r);
            if (!textImg.isNull())
            {
                const QImage ring = TextOutlineLayer::buildOutlineRing(textImg, 1);
                const QPixmap layer = TextOutlineLayer::colorizeRing(
                    ring, QColor(QStringLiteral("#e8e8e8")), devicePixelRatioF());
                if (!layer.isNull())
                {
                    QPainter p(this);
                    p.setClipRect(event->rect());
                    p.drawPixmap(0, 0, layer);
                    p.end();
                }
            }
        }
        QLabel::paintEvent(event);
    }
};

FullOutlineLabel *makeOldLabel()
{
    auto *label = new FullOutlineLabel;
    label->setObjectName(QStringLiteral("msgContent"));
    label->setWordWrap(true);
    label->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    label->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    label->setTextFormat(Qt::RichText);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::LinksAccessibleByMouse);
    return label;
}

int compareImages(const QImage &a, const QImage &b, int *maxDiff = nullptr)
{
    if (a.size() != b.size() || a.isNull() || b.isNull())
        return -1;
    int diff = 0;
    int worst = 0;
    for (int y = 0; y < a.height(); ++y)
    {
        const QRgb *la = reinterpret_cast<const QRgb *>(a.constScanLine(y));
        const QRgb *lb = reinterpret_cast<const QRgb *>(b.constScanLine(y));
        for (int x = 0; x < a.width(); ++x)
        {
            const int d = qMax(qMax(qAbs(qRed(la[x]) - qRed(lb[x])),
                                    qAbs(qGreen(la[x]) - qGreen(lb[x]))),
                               qMax(qAbs(qBlue(la[x]) - qBlue(lb[x])),
                                    qAbs(qAlpha(la[x]) - qAlpha(lb[x]))));
            if (d > 0)
            {
                ++diff;
                if (diff <= 12)
                    std::fprintf(stderr, "  diff@%d,%d a=%08x b=%08x d=%d\n", x, y, la[x], lb[x], d);
            }
            worst = qMax(worst, d);
        }
    }
    if (maxDiff)
        *maxDiff = worst;
    return diff;
}

QImage grabImage(QLabel *label)
{
    const qreal dpr = label->devicePixelRatioF();
    QImage img(QSize(label->width(), label->height()) * dpr, QImage::Format_ARGB32_Premultiplied);
    img.setDevicePixelRatio(dpr);
    img.fill(Qt::transparent);
    QPainter p(&img);
    label->render(&p, QPoint(0, 0), QRegion(label->rect()));
    p.end();
    return img;
}

void measureScale(const QString &one, int scale, bool compareFull)
{
    const QString md = repeatMarkdown(one, scale);
    say(QStringLiteral("\n========== 样本 x%1：%2 字符 ==========").arg(scale).arg(md.size()));

    // 1) 仅 Markdown 解析（QTextDocument::setMarkdown）
    {
        QElapsedTimer t;
        QTextDocument doc;
        QFont base = QApplication::font();
        base.setPointSizeF(10.5);
        doc.setDefaultFont(base);
        t.start();
        doc.setMarkdown(md);
        const double parseMs = msSince(t);
        say(QStringLiteral("  [1] setMarkdown 解析            : %1 ms（块数 %2）")
                .arg(parseMs, 0, 'f', 2).arg(doc.blockCount()));
    }

    // 2) 仅 Markdown → 富文本 HTML（首次调用，未命中缓存）
    QString html;
    {
        QElapsedTimer t;
        t.start();
        html = AiMarkdownStyle::toRichText(md, false, false);
        const double ms = msSince(t);
        say(QStringLiteral("  [2] toRichText（冷缓存）        : %1 ms（HTML %2 字符）")
                .arg(ms, 0, 'f', 2).arg(html.size()));
    }

    // 2b) 校验：纯文本改为取自同一份解析文档后，与「重新解析 HTML」仍一致
    {
        QLabel *label = makePlainLabel();
        AiMarkdownStyle::applyToLabel(label, md, false, false);
        const QString propPlain = AiMarkdownStyle::plainTextOf(label);
        QTextDocument htmlDoc;
        htmlDoc.setHtml(html);
        const QString htmlPlain = htmlDoc.toPlainText();
        const bool same = (propPlain == htmlPlain);
        say(QStringLiteral("  [2b] 纯文本一致性校验           : %1（%2 / %3 字符）")
                .arg(same ? QStringLiteral("PASS") : QStringLiteral("FAIL"))
                .arg(propPlain.size()).arg(htmlPlain.size()));
        if (!same)
        {
            int i = 0;
            while (i < propPlain.size() && i < htmlPlain.size() && propPlain.at(i) == htmlPlain.at(i))
                ++i;
            say(QStringLiteral("       首个差异位置 %1：'%2' vs '%3'")
                    .arg(i).arg(propPlain.mid(i, 16)).arg(htmlPlain.mid(i, 16)));
        }
        label->deleteLater();
    }

    // 3) applyToLabel 全流程（缓存命中后只做 setText + 属性）
    {
        QLabel *label = makePlainLabel();
        QElapsedTimer t;
        t.start();
        AiMarkdownStyle::applyToLabel(label, md, false, false);
        const double ms = msSince(t);
        label->deleteLater();
        say(QStringLiteral("  [3] applyToLabel（缓存命中）    : %1 ms").arg(ms, 0, 'f', 2));
    }

    // 4) 普通 QLabel：整篇排版 + 整幅绘制（无描边，作为 Qt 自身成本参照）
    {
        QLabel *label = makePlainLabel();
        label->setText(html);
        QElapsedTimer t;
        t.start();
        const int h = forceLayout(label, kLabelWidth);
        const double layoutMs = msSince(t);
        double visibleFirstMs = 0, visibleSecondMs = 0;
        renderVisibleRegion(label, 0, kViewportHeight, &visibleFirstMs);
        renderVisibleRegion(label, 0, kViewportHeight, &visibleSecondMs);
        t.restart();
        const QPixmap shot = label->grab();
        const double paintMs = msSince(t);
        say(QStringLiteral("  [4] 普通 QLabel（无描边）       : 布局 %1 ms，整幅绘制 %2 ms，高 %3 px")
                .arg(layoutMs, 0, 'f', 2).arg(paintMs, 0, 'f', 2).arg(h));
        say(QStringLiteral("      QLabel 自身可见区域绘制      : 首屏 %1 ms，再次 %2 ms")
                .arg(visibleFirstMs, 0, 'f', 2).arg(visibleSecondMs, 0, 'f', 2));
        label->deleteLater();
    }

    // 4b) 交互标志对 QLabel 重绘成本的影响（判断是否文字选择控件拖慢重绘）
    {
        const struct { const char *name; Qt::TextInteractionFlags flags; } variants[] = {
            {"可选+可点链接", Qt::TextSelectableByMouse | Qt::LinksAccessibleByMouse},
            {"仅可选", Qt::TextSelectableByMouse},
            {"无交互", Qt::NoTextInteraction},
        };
        for (const auto &v : variants)
        {
            QLabel *label = makePlainLabel();
            label->setTextInteractionFlags(v.flags);
            label->setText(html);
            forceLayout(label, kLabelWidth);
            double a = 0, b = 0, c = 0;
            renderVisibleRegion(label, 0, kViewportHeight, &a);
            renderVisibleRegion(label, 0, kViewportHeight, &b);
            renderVisibleRegion(label, 0, kViewportHeight, &c);
            say(QStringLiteral("      QLabel[%1] 首屏 %2 / %3 / %4 ms")
                    .arg(QString::fromUtf8(v.name))
                    .arg(a, 0, 'f', 2).arg(b, 0, 'f', 2).arg(c, 0, 'f', 2));
            label->deleteLater();
        }
    }

    // 5) 新描边标签（正文 + 描边都只画可见区域）：构造 + 排版 + 首屏绘制
    {
        MarkdownOutlinedLabel *label = makeOutlineLabel();
        QElapsedTimer t;
        t.start();
        AiMarkdownStyle::applyToLabel(label, md, false, false);
        const double applyMs = msSince(t);
        t.restart();
        const int h = forceLayout(label, kLabelWidth);
        const double layoutMs = msSince(t);
        const QSize sz(kLabelWidth, h);
        const qreal dpr = label->devicePixelRatioF();
        say(QStringLiteral("  [5] 新描边标签：applyToLabel %1 ms，布局 %2 ms，高 %3 px，dpr %4")
                .arg(applyMs, 0, 'f', 2).arg(layoutMs, 0, 'f', 2).arg(h).arg(dpr));

        double firstMs = 0, secondMs = 0, midMs = 0, resizeMs = 0;
        renderVisibleRegion(label, 0, kViewportHeight, &firstMs);
        renderVisibleRegion(label, 0, kViewportHeight, &secondMs);
        const int midY = qMax(0, (h - kViewportHeight) / 2);
        renderVisibleRegion(label, midY, kViewportHeight, &midMs);

        // 模拟拖动窗口宽度：宽度改变后只需重画当前可见的几片
        const int newWidth = kLabelWidth - 60;
        const int newHeight = forceLayout(label, newWidth);
        renderVisibleRegion(label, 0, kViewportHeight, &resizeMs);
        say(QStringLiteral("      可见区域绘制：首屏 %1 ms，同位置再次 %2 ms，滚到中部 %3 ms，改宽后首屏 %4 ms")
                .arg(firstMs, 0, 'f', 2).arg(secondMs, 0, 'f', 2)
                .arg(midMs, 0, 'f', 2).arg(resizeMs, 0, 'f', 2));
        say(QStringLiteral("      改宽后高度 %1 px（旧标签尺寸 %2×%3）")
                .arg(newHeight).arg(sz.width()).arg(sz.height()));

        // 6) 旧实现对照：同样只画首屏，但内部仍整幅生成描边层
        {
            FullOutlineLabel *oldLabel = makeOldLabel();
            oldLabel->setText(html);
            const int oldH = forceLayout(oldLabel, kLabelWidth);
            const qint64 pixels = qint64(kLabelWidth) * oldH * qint64(dpr * dpr);
            if (pixels <= 30'000'000)
            {
                double oldFirstMs = 0;
                renderVisibleRegion(oldLabel, 0, kViewportHeight, &oldFirstMs);
                say(QStringLiteral("  [6] 旧描边标签（整幅）首屏       : %1 ms（整幅图约 %2 MPx，%3×%4）")
                        .arg(oldFirstMs, 0, 'f', 2)
                        .arg(double(pixels) / 1e6, 0, 'f', 2)
                        .arg(qRound(kLabelWidth * dpr)).arg(qRound(oldH * dpr)));
            }
            else
            {
                say(QStringLiteral("  [6] 旧描边标签（整幅）           : 跳过绘制（整幅图约 %1 MPx，正是需要避免的内存峰值）")
                        .arg(double(pixels) / 1e6, 0, 'f', 2));
            }

            if (compareFull)
            {
                // 逐像素校验：新「可见切片」实现与旧「整幅」实现输出必须完全一致
                MarkdownOutlinedLabel *cmpNew = makeOutlineLabel();
                AiMarkdownStyle::applyToLabel(cmpNew, md, false, false);
                forceLayout(cmpNew, kLabelWidth);
                const QImage newShot = grabImage(cmpNew);
                const QImage oldShot = grabImage(oldLabel);
                int maxDiff = 0;
                const int diff = compareImages(newShot, oldShot, &maxDiff);
                say(QStringLiteral("  [7] 整幅输出像素校验            : %1（差异像素 %2，最大通道差 %3）")
                        .arg(diff == 0 && maxDiff == 0 ? QStringLiteral("PASS") : QStringLiteral("FAIL"))
                        .arg(diff).arg(maxDiff));

                // 选中态：两边选中同一段文字，高亮与文字颜色也应逐像素一致
                cmpNew->setSelection(20, 200);
                oldLabel->setSelection(20, 200);
                const QImage newSel = renderVisibleRegion(cmpNew, 0, kViewportHeight);
                const QImage oldSel = renderVisibleRegion(oldLabel, 0, kViewportHeight);
                int selMaxDiff = 0;
                const int selDiff = compareImages(newSel, oldSel, &selMaxDiff);
                say(QStringLiteral("  [8] 选中态像素校验              : %1（差异像素 %2，最大通道差 %3）")
                        .arg(selDiff == 0 && selMaxDiff == 0 ? QStringLiteral("PASS") : QStringLiteral("FAIL"))
                        .arg(selDiff).arg(selMaxDiff));

                // 带样式表（颜色/字号由 QSS 决定）时，自绘正文与 QLabel 原绘制也要一致
                const QString qss = QStringLiteral(
                    "QLabel#msgContent { color: #234567; background: transparent; font-size: 14px; }"
                    "QLabel#msgContent a { color: #ff5500; text-decoration: none; }"
                    "QLabel#msgContent code { background: #eeeeee; color: #aa0000;"
                    " font-family: Consolas, 'Courier New', monospace; padding: 1px 4px; }"
                    "QLabel#msgContent pre { background: #e0e4e8; border: 1px solid #cccccc;"
                    " border-radius: 8px; padding: 8px 10px; margin: 4px 0; }");
                MarkdownOutlinedLabel *qssNew = makeOutlineLabel();
                qssNew->setStyleSheet(qss);
                AiMarkdownStyle::applyToLabel(qssNew, md, false, false);
                forceLayout(qssNew, kLabelWidth);
                FullOutlineLabel *qssOld = makeOldLabel();
                qssOld->setStyleSheet(qss);
                qssOld->setText(html);
                forceLayout(qssOld, kLabelWidth);
                const QImage qssNewShot = renderVisibleRegion(qssNew, 0, kViewportHeight);
                const QImage qssOldShot = renderVisibleRegion(qssOld, 0, kViewportHeight);
                int qssMaxDiff = 0;
                const int qssDiff = compareImages(qssNewShot, qssOldShot, &qssMaxDiff);
                say(QStringLiteral("  [9] QSS 颜色/字号像素校验        : %1（差异像素 %2，最大通道差 %3）")
                        .arg(qssDiff == 0 && qssMaxDiff == 0 ? QStringLiteral("PASS") : QStringLiteral("FAIL"))
                        .arg(qssDiff).arg(qssMaxDiff));
                qssNew->deleteLater();
                qssOld->deleteLater();
                cmpNew->deleteLater();
            }
            oldLabel->deleteLater();
        }
        label->deleteLater();
    }
}

} // namespace

int main(int argc, char **argv)
{
    g_log.setFileName(QStringLiteral("ai_markdown_perf_probe.log"));
    if (!g_log.open(QIODevice::WriteOnly | QIODevice::Truncate))
    {
        std::fprintf(stderr, "cannot open log file\n");
        return 2;
    }

    QApplication app(argc, argv);
    QApplication::setFont(QFont(QStringLiteral("Microsoft YaHei UI"), 10));

    QFile sample(QStringLiteral("sample_reply.md"));
    if (!sample.open(QIODevice::ReadOnly))
    {
        say(QStringLiteral("找不到 sample_reply.md，请在探针目录内运行"));
        return 2;
    }
    const QString one = QString::fromUtf8(sample.readAll());

    std::vector<int> scales;
    for (int i = 1; i < argc; ++i)
        scales.push_back(QString::fromLocal8Bit(argv[i]).toInt());
    if (scales.empty())
        scales = {1, 2, 4};

    // 预热：首次构造 QTextDocument / 字体排版会有一笔进程级的一次性开销，
    // 不先走一遍的话第一个样本会把这笔开销算进「转换耗时」里，数字不可复现。
    {
        const QString warm = one.left(500);
        const QString warmHtml = AiMarkdownStyle::toRichText(warm, false, false);
        QLabel *plain = makePlainLabel();
        plain->setText(warmHtml);
        forceLayout(plain, 400);
        renderVisibleRegion(plain, 0, 200);
        plain->deleteLater();
        MarkdownOutlinedLabel *outlined = makeOutlineLabel();
        AiMarkdownStyle::applyToLabel(outlined, warm, false, false);
        forceLayout(outlined, 400);
        renderVisibleRegion(outlined, 0, 200);
        outlined->deleteLater();
        QCoreApplication::processEvents();
    }

    say(QStringLiteral("样本：%1 字符；标签宽度 %2 px；Qt %3")
            .arg(one.size()).arg(kLabelWidth).arg(QString::fromLatin1(qVersion())));

    for (const int s : scales)
    {
        if (s <= 0)
            continue;
        measureScale(one, s, s == scales.front());
    }

    say(QStringLiteral("\n完成"));
    return 0;
}
