#include "TextOutlineLayer.h"

#include <QDebug>
#include <QLabel>
#include <QPainter>
#include <QScrollBar>
#include <QTextBlock>
#include <QTextDocument>
#include <QTextFrame>
#include <QTextOption>
#include <QTextEdit>

namespace TextOutlineLayer
{

QImage buildOutlineRing(const QImage &textImage, int width)
{
    if (textImage.isNull() || textImage.size().isEmpty())
        return QImage();

    const int w = qMax(1, width);

    // 1. 盘状膨胀：8 邻域逐轮并集。直接膨胀抗锯齿 alpha，
    //    外缘自然继承 1px 柔和过渡，不会产生硬边锯齿。
    QImage ring = textImage;
    for (int round = 0; round < w; ++round)
    {
        QImage acc(ring.size(), QImage::Format_ARGB32_Premultiplied);
        acc.fill(Qt::transparent);
        {
            QPainter p(&acc);
            static const QPoint kOffsets[] = {
                QPoint(-1, -1), QPoint(0, -1), QPoint(1, -1),
                QPoint(-1,  0),                QPoint(1,  0),
                QPoint(-1,  1), QPoint(0,  1), QPoint(1,  1)
            };
            for (const QPoint &off : kOffsets)
                p.drawImage(off, ring);
            p.end();
        }
        ring = acc;
    }

    // 2. 抠掉字形本体：alpha 乘以 (1 - 文字alpha)。
    //    落在字形覆盖范围内的膨胀结果全部移除，描边只保留在轮廓之外，
    //    文字抗锯齿边缘不会被描边色垫底，正文保持锐利。
    {
        QPainter p(&ring);
        p.setCompositionMode(QPainter::CompositionMode_DestinationOut);
        p.drawImage(0, 0, textImage);
        p.end();
    }

    return ring;
}

QImage colorizeRingImage(const QImage &ringMask, const QColor &color)
{
    if (ringMask.isNull() || ringMask.size().isEmpty())
        return QImage();

    const QImage src = ringMask.format() == QImage::Format_ARGB32_Premultiplied
                           ? ringMask
                           : ringMask.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    QImage colored(src.size(), QImage::Format_ARGB32_Premultiplied);

    // 掩码只有 alpha 参与着色：把颜色按 alpha 预乘后查表写入，省掉一遍
    // 「整图填色 + DestinationIn 混合」的逐像素合成（大图切片时差异明显）。
    QRgb lut[256];
    for (int a = 0; a < 256; ++a)
        lut[a] = qPremultiply(qRgba(color.red(), color.green(), color.blue(), a));

    for (int y = 0; y < src.height(); ++y)
    {
        const QRgb *in = reinterpret_cast<const QRgb *>(src.constScanLine(y));
        QRgb *out = reinterpret_cast<QRgb *>(colored.scanLine(y));
        for (int x = 0; x < src.width(); ++x)
            out[x] = lut[qAlpha(in[x])];
    }
    return colored;
}

QPixmap colorizeRing(const QImage &ringMask, const QColor &color, qreal devicePixelRatio)
{
    const QImage colored = colorizeRingImage(ringMask, color);
    if (colored.isNull())
        return QPixmap();

    QPixmap pix = QPixmap::fromImage(colored);
    pix.setDevicePixelRatio(devicePixelRatio);
    return pix;
}

QTextDocument *buildLabelDocument(const QLabel *label, int textWidth)
{
    if (!label)
        return nullptr;

    // 按 QLabel 相同的规则构建富文本文档（参照 qlabel.cpp：Markdown 走 setMarkdown，
    // documentMargin 与根帧 margin 均为 0，textWidth 设为标签宽度，默认左对齐 +
    // 同款换行模式），保证描边层与 QLabel 正文逐字形重合。
    // 注意：QTextDocument 默认 documentMargin=4，而 QLabel 内部文档为 0，
    // 不归零会使描边层相对正文整体偏移 (4px, 6px) 出现重影。
    auto *doc = new QTextDocument;
    doc->setDocumentMargin(0);
    doc->setDefaultFont(label->font());
    QTextFrameFormat frameFmt = doc->rootFrame()->frameFormat();
    frameFmt.setMargin(0);
    doc->rootFrame()->setFrameFormat(frameFmt);
    doc->setTextWidth(double(textWidth));
    QTextOption textOpt;
    textOpt.setAlignment(label->alignment());
    textOpt.setWrapMode(label->wordWrap() ? QTextOption::WordWrap : QTextOption::ManualWrap);
    doc->setDefaultTextOption(textOpt);

    switch (label->textFormat())
    {
    case Qt::MarkdownText:
        doc->setMarkdown(label->text());
        break;
    case Qt::RichText:
        doc->setHtml(label->text());
        break;
    default:
        doc->setPlainText(label->text());
        break;
    }
    return doc;
}

QImage renderDocumentDeviceRegion(QTextDocument *doc, const QRect &deviceRegion, qreal dpr)
{
    if (!doc || deviceRegion.isEmpty() || dpr <= 0)
        return QImage();

    QImage textImg(deviceRegion.size(), QImage::Format_ARGB32_Premultiplied);
    textImg.fill(Qt::transparent);
    {
        QPainter p(&textImg);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.scale(dpr, dpr);
        p.setClipRect(QRectF(QPointF(0, 0), QSizeF(deviceRegion.size()) / dpr));
        // 用设备像素对齐的偏移平移文档：平移量是整数设备像素，非整数 DPR 下
        // 文字抗锯齿的亚像素相位与整幅渲染完全相同，切片之间不会出现接缝。
        p.translate(-QPointF(deviceRegion.topLeft()) / dpr);
        doc->drawContents(&p, QRectF(QPointF(deviceRegion.topLeft()) / dpr,
                                     QSizeF(deviceRegion.size()) / dpr));
        p.end();
    }
    return textImg;
}

QImage renderLabelText(const QLabel *label, const QRect &rect)
{
    if (!label || rect.isEmpty() || label->text().isEmpty())
        return QImage();

    const qreal dpr = label->devicePixelRatioF();
    const QSize pxSize = QSize(rect.size()) * dpr;
    QTextDocument *doc = buildLabelDocument(label, rect.width());
    if (!doc)
        return QImage();
    const QImage img = renderDocumentDeviceRegion(doc, QRect(QPoint(0, 0), pxSize), dpr);
    delete doc;
    return img;
}

QImage renderTextEdit(const QTextEdit *edit, const QSize &viewportSize)
{
    if (!edit || !edit->document() || viewportSize.isEmpty())
        return QImage();

    const qreal dpr = edit->devicePixelRatioF();
    const QSize pxSize = QSize(viewportSize) * dpr;

    const int scrollX = edit->horizontalScrollBar()->value();
    const int scrollY = edit->verticalScrollBar()->value();

    QImage textImg(pxSize, QImage::Format_ARGB32_Premultiplied);
    textImg.fill(Qt::transparent);
    {
        QPainter p(&textImg);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.scale(dpr, dpr);
        // 补偿滚动偏移，使描边层与 viewport 坐标系下的正文重合
        p.translate(-scrollX, -scrollY);
        // 只画视口这一块（文档坐标系）：不给裁剪框时整篇文档都要过一遍绘制，
        // 上千行的启动日志每滚一下就要几百毫秒，滚动直接卡死。
        edit->document()->drawContents(
            &p, QRectF(scrollX, scrollY, viewportSize.width(), viewportSize.height()));
        p.end();
    }
    return textImg;
}

QDebug operator<<(QDebug dbg, const CacheKey &key)
{
    QDebugStateSaver saver(dbg);
    dbg.nospace() << "CacheKey(size=" << key.size
                  << " width=" << key.outlineWidth
                  << " scroll=" << key.scrollX << ',' << key.scrollY
                  << " color=" << key.color.name()
                  << " dpr=" << key.dpr
                  << " rev=" << key.docRevision
                  << " textLen=" << key.text.size()
                  << " font=" << key.font.family() << '/' << key.font.pointSize()
                  << " fmt=" << key.textFormat
                  << ')';
    return dbg;
}

}  // namespace TextOutlineLayer
