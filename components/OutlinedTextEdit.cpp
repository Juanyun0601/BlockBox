#include "OutlinedTextEdit.h"
#include "TextOutlineLayer.h"
#include "utils/ThemeManager.h"

#include <QAbstractTextDocumentLayout>
#include <QPainter>
#include <QPaintEvent>
#include <QScrollBar>
#include <QTextBlock>
#include <QTextDocument>
#include <QTextLayout>
#include <QVector>

namespace
{
/// 切片缓存总预算：只保留最近看过的区域，长日志滚走后旧切片会被淘汰
constexpr int kTileBudgetBytes = 24 * 1024 * 1024;
/// 单个切片的目标设备像素数：太大则新切片生成时卡顿，太小则位图分配/绘制次数过多
constexpr int kTargetTileDevicePixels = 160000;

inline void hashCombine(quint64 &seed, quint64 value)
{
    seed ^= value + 0x9e3779b97f4a7c15ULL + (seed << 6) + (seed >> 2);
}
} // namespace

OutlinedTextEdit::OutlinedTextEdit(QWidget *parent)
    : QTextEdit(parent),
      m_outlineWidth(1),
      m_customColor(false),
      m_outlineEnabled(true)
{
    m_tiles.setMaxCost(kTileBudgetBytes);

    // 跟随主题文字边框颜色变化实时重绘
    connect(ThemeManager::instance(), &ThemeManager::textBorderColorChanged,
            this, [this](const QString &) {
        if (!m_customColor)
        {
            clearOutlineCache();
            viewport()->update();
        }
    });
}

int OutlinedTextEdit::outlineWidth() const
{
    return m_outlineWidth;
}

void OutlinedTextEdit::setOutlineWidth(int width)
{
    const int clamped = qMax(1, width);
    if (clamped == m_outlineWidth)
        return;
    m_outlineWidth = clamped;
    clearOutlineCache();
    viewport()->update();
}

QColor OutlinedTextEdit::outlineColor() const
{
    if (m_customColor)
        return m_outlineColor;
    return QColor(ThemeManager::instance()->currentTextBorderColor());
}

void OutlinedTextEdit::setOutlineColor(const QColor &color)
{
    m_customColor = true;
    if (m_outlineColor == color)
        return;
    m_outlineColor = color;
    clearOutlineCache();
    viewport()->update();
}

bool OutlinedTextEdit::outlineEnabled() const
{
    return m_outlineEnabled;
}

void OutlinedTextEdit::setOutlineEnabled(bool enabled)
{
    if (m_outlineEnabled == enabled)
        return;
    m_outlineEnabled = enabled;
    if (!enabled)
        clearOutlineCache();
    viewport()->update();
}

void OutlinedTextEdit::clearOutlineCache()
{
    m_tiles.clear();
    m_geometryKey.clear();
}

/*
 * 描边按「文档坐标上的横向切片」缓存，只给本次重画的区域里真正需要的切片生成位图。
 *
 * 流式回答每 50ms 追加一段正文时，外层滚动区会把整条可见区域都重画一遍：
 * 旧做法每次都要把整篇正文（往后的高度可达几千像素）重新渲染、膨胀、上色后
 * 再按一个很小的脏区裁掉，耗时随回答变长线性上涨；现在可见区域的大部分
 * 切片直接命中缓存，只有最末尾新冒出来的切片需要重新生成。
 */
void OutlinedTextEdit::paintOutline(const QRect &dirtyLogical)
{
    QWidget *vp = viewport();
    QTextDocument *doc = document();
    if (!vp || !doc)
        return;

    const QRect dirty = dirtyLogical.intersected(vp->rect());
    if (dirty.isEmpty())
        return;

    const qreal dpr = devicePixelRatioF();
    if (dpr <= 0)
        return;

    const int devW = qRound(vp->width() * dpr);
    if (devW <= 0)
        return;

    QAbstractTextDocumentLayout *dl = doc->documentLayout();
    if (!dl)
        return;

    // 先确保排版是最新的：下面按块取边界、按块高计算切片都依赖它
    const int docHeightDev = qMax(1, qCeil(dl->documentSize().height() * dpr));

    const QColor color = outlineColor();
    const QString geometryKey = QStringLiteral("%1|%2|%3|%4|%5|%6|%7|%8|%9|%10")
                                    .arg(devW)
                                    .arg(dpr)
                                    .arg(font().key(), doc->defaultFont().key())
                                    .arg(int(lineWrapMode()))
                                    .arg(int(wordWrapMode()))
                                    .arg(doc->documentMargin())
                                    .arg(int(doc->defaultTextOption().wrapMode()))
                                    .arg(m_outlineWidth)
                                    .arg(color.name(QColor::HexArgb));
    if (geometryKey != m_geometryKey)
    {
        m_geometryKey = geometryKey;
        m_tiles.clear();
    }

    const int scrollX = horizontalScrollBar()->value();
    const int scrollY = verticalScrollBar()->value();
    const int docTopDev = qMax(0, qFloor((scrollY + dirty.top()) * dpr));
    const int docBottomDev = qMin(docHeightDev, qCeil((scrollY + dirty.bottom() + 1) * dpr));
    if (docBottomDev <= docTopDev)
        return;

    const int marginDev = m_outlineWidth + 1;
    const int tileHDev = qBound(64, kTargetTileDevicePixels / devW, 512);
    const int firstTile = docTopDev / tileHDev;
    const int lastTile = (docBottomDev - 1) / tileHDev;

    // 只哈希与可见切片（含膨胀邻域）相交的文本块；文本不变、排版不变的切片直接复用。
    // 用 hitTest 定位可见区起点，避免长回答里每次都从第一个块遍历到末尾。
    const int bandTopDev = qMax(0, firstTile * tileHDev - marginDev);
    const int bandBottomDev = qMin(docHeightDev, (lastTile + 1) * tileHDev + marginDev);
    QVector<BlockSlice> slices;
    QTextBlock block = doc->begin();
    const qreal bandTopLogical = double(qMax(0, bandTopDev - marginDev)) / dpr;
    const int startPos = dl->hitTest(QPointF(0.5, bandTopLogical), Qt::FuzzyHit);
    if (startPos >= 0)
        block = doc->findBlock(startPos);
    for (; block.isValid(); block = block.next())
    {
        const QRectF r = dl->blockBoundingRect(block);
        if (r.isEmpty())
            continue;
        const int topDev = qFloor(r.top() * dpr);
        const int bottomDev = qCeil(r.bottom() * dpr);
        if (bottomDev < bandTopDev)
            continue;
        if (topDev > bandBottomDev)
            break;

        const QString text = block.text();
        quint64 h = 0xcbf29ce484222325ULL;
        hashCombine(h, quint64(block.position()));
        hashCombine(h, quint64(block.length()));
        hashCombine(h, quint64(qHash(text)));
        hashCombine(h, quint64(block.layout() ? block.layout()->lineCount() : 0));

        BlockSlice slice;
        slice.topDev = topDev;
        slice.bottomDev = bottomDev;
        slice.hash = h;
        slices.append(slice);
    }

    QPainter p(vp);
    p.setClipRect(dirty);

    for (int idx = firstTile; idx <= lastTile; ++idx)
    {
        const int tileTopDev = idx * tileHDev;
        const int tileBottomDev = qMin(tileTopDev + tileHDev, docHeightDev);
        if (tileBottomDev <= tileTopDev)
            continue;

        // 切片指纹：几何参数 + 落在切片（连同膨胀邻域）里的文本块
        quint64 signature = 0x9e3779b97f4a7c15ULL;
        hashCombine(signature, quint64(tileTopDev));
        hashCombine(signature, quint64(tileBottomDev));
        hashCombine(signature, quint64(devW));
        hashCombine(signature, quint64(m_outlineWidth));
        hashCombine(signature, quint64(color.rgba()));
        for (const BlockSlice &slice : slices)
        {
            if (slice.bottomDev < tileTopDev - marginDev)
                continue;
            if (slice.topDev > tileBottomDev + marginDev)
                break;
            hashCombine(signature, slice.hash);
            hashCombine(signature, quint64(slice.topDev));
            hashCombine(signature, quint64(slice.bottomDev));
        }

        OutlineTile *cached = m_tiles.object(idx);
        if (!cached || cached->signature != signature)
        {
            const int srcTopDev = qMax(0, tileTopDev - marginDev);
            const int srcBottomDev = qMin(docHeightDev, tileBottomDev + marginDev);
            if (srcBottomDev <= srcTopDev)
                continue;

            const QRect docRegion(0, srcTopDev, devW, srcBottomDev - srcTopDev);
            const QImage textImg = TextOutlineLayer::renderDocumentDeviceRegion(doc, docRegion, dpr);
            if (textImg.isNull())
                continue;
            const QImage ring = TextOutlineLayer::buildOutlineRing(textImg, m_outlineWidth);
            const QImage colored = TextOutlineLayer::colorizeRingImage(ring, color);
            if (colored.isNull())
                continue;

            const QRect crop(0, tileTopDev - srcTopDev, devW, tileBottomDev - tileTopDev);
            const QImage tileImg = colored.copy(crop.intersected(colored.rect()));
            if (tileImg.isNull())
                continue;

            OutlineTile *entry = new OutlineTile;
            entry->pixmap = QPixmap::fromImage(tileImg);
            entry->pixmap.setDevicePixelRatio(dpr);
            entry->signature = signature;
            const int cost = qMax(1, entry->pixmap.width() * entry->pixmap.height() * 4);
            m_tiles.insert(idx, entry, cost);
            cached = m_tiles.object(idx);
            if (!cached)
                continue;
        }

        // 切片在文档坐标里的原点：视口 y=0 对应文档 y=scrollY
        p.drawPixmap(QPointF(-double(scrollX),
                             double(tileTopDev) / dpr - double(scrollY)),
                     cached->pixmap);
    }

    p.end();
}

void OutlinedTextEdit::paintEvent(QPaintEvent *event)
{
    // 描边先画、正文后画：正文（QSS 设为透明底）盖在描边之上
    if (m_outlineEnabled)
        paintOutline(event ? event->rect() : viewport()->rect());

    QTextEdit::paintEvent(event);
}
