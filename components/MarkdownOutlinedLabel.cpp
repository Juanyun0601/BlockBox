#include "MarkdownOutlinedLabel.h"
#include "utils/ThemeManager.h"

#include <QAbstractTextDocumentLayout>
#include <QPainter>
#include <QPaintEvent>
#include <QPalette>
#include <QStyle>
#include <QStyleOption>
#include <QTextCursor>
#include <QTextDocument>

namespace
{
// 切片描边缓存的总字节预算：只保留最近看过的区域，长回答滚到末尾时
// 早先的切片会被淘汰，不会把整篇的描边图都留在内存里。
constexpr int kTileBudgetBytes = 24 * 1024 * 1024;

// 单个切片的目标设备像素数：太大则一次生成卡顿，太小则图片分配和绘制次数过多。
constexpr int kTargetTileDevicePixels = 160000;
} // namespace

MarkdownOutlinedLabel::MarkdownOutlinedLabel(const QString &text, QWidget *parent)
    : QLabel(text, parent),
      m_outlineWidth(1),
      m_customColor(false)
{
    m_tiles.setMaxCost(kTileBudgetBytes);

    // 跟随主题文字边框颜色变化实时重绘
    connect(ThemeManager::instance(), &ThemeManager::textBorderColorChanged,
            this, [this](const QString &) {
        if (!m_customColor)
            update();
    });
}

MarkdownOutlinedLabel::~MarkdownOutlinedLabel()
{
    delete m_outlineDoc;
}

int MarkdownOutlinedLabel::outlineWidth() const
{
    return m_outlineWidth;
}

void MarkdownOutlinedLabel::setOutlineWidth(int width)
{
    m_outlineWidth = qMax(1, width);
    update();
}

QColor MarkdownOutlinedLabel::outlineColor() const
{
    if (m_customColor)
        return m_outlineColor;
    return QColor(ThemeManager::instance()->currentTextBorderColor());
}

void MarkdownOutlinedLabel::setOutlineColor(const QColor &color)
{
    m_customColor = true;
    m_outlineColor = color;
    update();
}

void MarkdownOutlinedLabel::setClippedTextPainting(bool enabled)
{
    if (m_clippedTextPainting == enabled)
        return;
    m_clippedTextPainting = enabled;
    update();
}

bool MarkdownOutlinedLabel::clippedTextPainting() const
{
    return m_clippedTextPainting;
}

MarkdownOutlinedLabel::OutlineKey MarkdownOutlinedLabel::currentKey() const
{
    OutlineKey key;
    key.text = text();
    key.font = font();
    key.textFormat = int(textFormat());
    key.alignment = alignment();
    key.wordWrap = wordWrap();
    key.width = rect().width();
    key.outlineWidth = m_outlineWidth;
    key.color = outlineColor();
    key.dpr = devicePixelRatioF();
    return key;
}

void MarkdownOutlinedLabel::clearOutlineTiles()
{
    m_tiles.clear();
}

void MarkdownOutlinedLabel::updateOutlineCache(const OutlineKey &key)
{
    const bool contentChanged = !m_configured || !key.sameContent(m_key);
    const bool widthChanged = !m_configured || key.width != m_key.width;
    const bool appearanceChanged = !m_configured
                                   || key.outlineWidth != m_key.outlineWidth
                                   || key.color != m_key.color
                                   || !qFuzzyCompare(key.dpr, m_key.dpr);

    if (contentChanged)
    {
        // 文本 / 字体 / 格式变了才重新解析；按宽度改排版由 setTextWidth 完成。
        delete m_outlineDoc;
        m_outlineDoc = nullptr;
        if (!key.text.isEmpty() && key.width > 0)
            m_outlineDoc = TextOutlineLayer::buildLabelDocument(this, key.width);
        clearOutlineTiles();
    }
    else if (widthChanged)
    {
        if (m_outlineDoc)
            m_outlineDoc->setTextWidth(double(key.width));
        else if (!key.text.isEmpty() && key.width > 0)
            m_outlineDoc = TextOutlineLayer::buildLabelDocument(this, key.width);
        clearOutlineTiles();
    }
    else if (appearanceChanged)
    {
        // 只换了描边宽度/颜色/DPR 时文档可复用，丢掉旧切片重新生成即可。
        clearOutlineTiles();
    }

    m_key = key;
    m_configured = true;
}

int MarkdownOutlinedLabel::tileHeightDev(const OutlineKey &key) const
{
    const int devWidth = qMax(1, qRound(key.width * key.dpr));
    const int h = kTargetTileDevicePixels / devWidth;
    return qBound(64, h, 512);
}

void MarkdownOutlinedLabel::paintEvent(QPaintEvent *event)
{
    const OutlineKey key = currentKey();
    updateOutlineCache(key);

    const QRect exposed = event->rect().intersected(rect());
    const bool clipped = m_clippedTextPainting && m_outlineDoc;

    if (clipped)
    {
        // 样式表背景要先画，否则会盖住随后绘制的描边（正文标签通常是透明的）
        QPainter p(this);
        QStyleOption opt;
        opt.initFrom(this);
        style()->drawPrimitive(QStyle::PE_Widget, &opt, &p, this);
    }

    if (!exposed.isEmpty() && m_outlineDoc)
        paintOutline(exposed);

    if (clipped)
    {
        paintClippedText(exposed);
        return;
    }

    // 默认仍由 QLabel 绘制正文，保证所有既有标签的样式与交互不变
    QLabel::paintEvent(event);
}

void MarkdownOutlinedLabel::paintClippedText(const QRect &exposed)
{
    if (!m_outlineDoc || exposed.isEmpty())
        return;

    QPainter p(this);
    QAbstractTextDocumentLayout::PaintContext ctx;
    ctx.clip = QRectF(exposed);   // 只遍历与可见区域相交的排版块
    ctx.palette = palette();
    ctx.cursorPosition = -1;

    if (hasSelectedText())
    {
        const int start = selectionStart();
        const int maxPos = qMax(0, m_outlineDoc->characterCount() - 1);
        if (start >= 0)
        {
            QAbstractTextDocumentLayout::Selection selection;
            selection.cursor = QTextCursor(m_outlineDoc);
            selection.cursor.setPosition(qBound(0, start, maxPos));
            selection.cursor.setPosition(qBound(0, start + selectedText().size(), maxPos),
                                         QTextCursor::KeepAnchor);
            selection.format.setBackground(ctx.palette.highlight());
            selection.format.setForeground(ctx.palette.highlightedText());
            ctx.selections.append(selection);
        }
    }

    p.setClipRect(exposed);
    p.setPen(palette().color(QPalette::WindowText));
    m_outlineDoc->documentLayout()->draw(&p, ctx);
    p.end();
}

void MarkdownOutlinedLabel::paintOutline(const QRect &exposed)
{
    if (!m_outlineDoc)
        return;

    const qreal dpr = m_key.dpr;
    const int devWidth = qRound(m_key.width * dpr);
    const int devHeight = qRound(height() * dpr);
    if (devWidth <= 0 || devHeight <= 0)
        return;

    // 可见区域换算成设备像素行，保证覆盖到抗锯齿边缘所在的整行。
    const int topDev = qMax(0, qFloor(exposed.top() * dpr));
    const int bottomDev = qMin(devHeight, qCeil((exposed.bottom() + 1) * dpr));
    if (bottomDev <= topDev)
        return;

    const int tileH = tileHeightDev(m_key);
    const int firstTile = topDev / tileH;
    const int lastTile = (bottomDev - 1) / tileH;

    QPainter p(this);
    p.setClipRect(exposed);
    for (int idx = firstTile; idx <= lastTile; ++idx)
    {
        const int tileTop = idx * tileH;
        const int tileBottom = qMin(tileTop + tileH, devHeight);
        if (tileBottom <= tileTop)
            break;

        QPixmap *cached = m_tiles.object(idx);
        if (!cached)
        {
            const QPixmap tile = renderTile(tileTop, tileBottom, m_key);
            if (tile.isNull())
                continue;
            const int cost = qMax(1, tile.width() * tile.height() * 4);
            m_tiles.insert(idx, new QPixmap(tile), cost);
            cached = m_tiles.object(idx);
            if (!cached)
                continue;
        }
        // 切片按设备像素对齐：逻辑 y = 设备行 / DPR，整数 DPR 下就是整数坐标，
        // 非整数 DPR 下也仍落在与整幅渲染相同的设备像素行上。
        p.drawPixmap(QPointF(0.0, double(tileTop) / dpr), *cached);
    }
    p.end();
}

QPixmap MarkdownOutlinedLabel::renderTile(int tileTopDev, int tileBottomDev, const OutlineKey &key)
{
    if (!m_outlineDoc)
        return QPixmap();

    const qreal dpr = key.dpr;
    const int devWidth = qRound(key.width * dpr);
    const int devHeight = qRound(height() * dpr);
    if (devWidth <= 0 || devHeight <= 0)
        return QPixmap();

    // 膨胀每轮会向四周扩散 outlineWidth 个设备像素。切片上下各多渲染这么多行，
    // 再多给 1 行缓冲，让切片边界那一行也落在图像内部按整幅渲染的同样规则栅格化
    // （非整数 DPR 下少这 1 行会在接缝处留下 1px 的淡边）。
    const int marginDev = m_outlineWidth + 1;
    const int srcTop = qMax(0, tileTopDev - marginDev);
    const int srcBottom = qMin(devHeight, tileBottomDev + marginDev);
    if (srcBottom <= srcTop)
        return QPixmap();

    const QRect srcRect(0, srcTop, devWidth, srcBottom - srcTop);
    const QImage textImg = TextOutlineLayer::renderDocumentDeviceRegion(m_outlineDoc, srcRect, dpr);
    if (textImg.isNull())
        return QPixmap();

    const QImage ring = TextOutlineLayer::buildOutlineRing(textImg, m_outlineWidth);
    const QImage colored = TextOutlineLayer::colorizeRingImage(ring, key.color);
    if (colored.isNull())
        return QPixmap();

    const QRect cropRect(0,
                         tileTopDev - srcTop,
                         qMin(devWidth, colored.width()),
                         qMin(tileBottomDev - tileTopDev, colored.height() - (tileTopDev - srcTop)));
    if (cropRect.isEmpty())
        return QPixmap();

    const QImage tileImg = colored.copy(cropRect);
    if (tileImg.isNull())
        return QPixmap();

    QPixmap pix = QPixmap::fromImage(tileImg);
    pix.setDevicePixelRatio(dpr);
    return pix;
}
