#include "utils/AiMarkdownStyle.h"

#include <QApplication>
#include <QCache>
#include <QColor>
#include <QFont>
#include <QFontDatabase>
#include <QLabel>
#include <QMutex>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>
#include <QTextList>
#include <QTextTable>

namespace
{

/// 排版用色：跟随明暗主题取一套柔和的底色，避免浅色代码块出现在深色回答里
struct Palette
{
    QColor codeBg;
    QColor inlineCodeBg;
    QColor inlineCodeText;
    QColor quoteBg;
    QColor quoteText;
    QColor tableBorder;
    QColor tableHeadBg;
    QColor link;
    QColor heading;
};

/// 按比例把主题色混进底色：标题/引用/表头只用很淡的一层，避免抢正文
QColor mixColor(const QColor &base, const QColor &overlay, qreal amount)
{
    const qreal t = qBound(0.0, amount, 1.0);
    return QColor(qRound(base.red() * (1.0 - t) + overlay.red() * t),
                  qRound(base.green() * (1.0 - t) + overlay.green() * t),
                  qRound(base.blue() * (1.0 - t) + overlay.blue() * t));
}

Palette makePalette(bool dark, const QColor &accent)
{
    Palette p;
    if (dark)
    {
        p.codeBg         = QColor(QStringLiteral("#262626"));
        p.inlineCodeBg   = QColor(QStringLiteral("#3a3a3a"));
        p.inlineCodeText = QColor(QStringLiteral("#f0a3b5"));
        p.quoteBg        = QColor(QStringLiteral("#262626"));
        p.quoteText      = QColor(QStringLiteral("#a9b0b8"));
        p.tableBorder    = QColor(QStringLiteral("#3f3f3f"));
        p.tableHeadBg    = QColor(QStringLiteral("#303030"));
        p.link           = QColor(QStringLiteral("#7ab8ff"));
        p.heading        = QColor(QStringLiteral("#f3f4f6"));
    }
    else
    {
        p.codeBg         = QColor(QStringLiteral("#f1f3f5"));
        p.inlineCodeBg   = QColor(QStringLiteral("#f0f1f3"));
        p.inlineCodeText = QColor(QStringLiteral("#c7254e"));
        p.quoteBg        = QColor(QStringLiteral("#f5f7f9"));
        p.quoteText      = QColor(QStringLiteral("#5b6470"));
        p.tableBorder    = QColor(QStringLiteral("#d6dbe1"));
        p.tableHeadBg    = QColor(QStringLiteral("#eef1f4"));
        p.link           = QColor(QStringLiteral("#1a73e8"));
        p.heading        = QColor(QStringLiteral("#111827"));
    }

    if (accent.isValid())
    {
        // 标题：浅色主题压深、深色主题提亮，保证在卡片底色上足够清楚
        p.heading = dark ? accent.lighter(150) : accent.darker(135);
        const QColor base = dark ? QColor(QStringLiteral("#1f1f1f"))
                                 : QColor(QStringLiteral("#ffffff"));
        p.quoteBg     = mixColor(base, accent, dark ? 0.14 : 0.06);
        p.tableHeadBg = mixColor(base, accent, dark ? 0.20 : 0.11);
        p.tableBorder = mixColor(p.tableBorder, accent, dark ? 0.20 : 0.18);
    }
    return p;
}

/// 等宽字体：优先用字重均匀的编程字体，缺字体时退回系统固定字体
QString monoFamily()
{
    static const QString family = []() {
        const QStringList families = QFontDatabase::families();
        const QStringList preferred{
            QStringLiteral("Consolas"),
            QStringLiteral("Cascadia Mono"),
            QStringLiteral("JetBrains Mono"),
            QStringLiteral("Source Code Pro"),
            QStringLiteral("DejaVu Sans Mono"),
        };
        for (const QString &name : preferred)
        {
            if (families.contains(name, Qt::CaseInsensitive))
                return name;
        }
        return QFontDatabase::systemFont(QFontDatabase::FixedFont).family();
    }();
    return family;
}

bool looksLikeMonoFamily(const QString &family)
{
    if (family.isEmpty())
        return false;
    static const QStringList hints{
        QStringLiteral("mono"), QStringLiteral("courier"), QStringLiteral("consolas"),
        QStringLiteral("menlo"), QStringLiteral("monaco"), QStringLiteral("code"),
    };
    for (const QString &hint : hints)
    {
        if (family.contains(hint, Qt::CaseInsensitive))
            return true;
    }
    return family.compare(monoFamily(), Qt::CaseInsensitive) == 0;
}

/// 字号：常规气泡 14px、紧凑模式 13px，代码/表格再小一档
struct Metrics
{
    qreal body = 10.5;       // ≈14px @96dpi
    qreal code = 9.0;        // ≈12px
    qreal inlineCode = 9.75; // ≈13px
    qreal table = 9.75;
    qreal h1 = 20.0, h2 = 17.0, h3 = 15.0; // px
};

Metrics makeMetrics(bool compact)
{
    Metrics m;
    if (compact)
    {
        m.body = 9.75;        // ≈13px
        m.code = 8.5;
        m.inlineCode = 9.0;
        m.table = 9.0;
        m.h1 = 18.0;
        m.h2 = 16.0;
        m.h3 = 14.0;
    }
    return m;
}

void styleTable(QTextTable *table, const Palette &p, const Metrics &m)
{
    if (!table)
        return;

    QTextTableFormat tf = table->format();
    tf.setBorder(1);
    tf.setBorderBrush(p.tableBorder);
    tf.setBorderStyle(QTextFrameFormat::BorderStyle_Solid);
    tf.setBorderCollapse(true);
    tf.setCellSpacing(0);
    tf.setCellPadding(6);
    tf.setWidth(QTextLength(QTextLength::PercentageLength, 100));
    tf.setAlignment(Qt::AlignLeft);
    tf.setTopMargin(6);
    tf.setBottomMargin(8);
    table->setFormat(tf);

    for (int row = 0; row < table->rows(); ++row)
    {
        for (int col = 0; col < table->columns(); ++col)
        {
            QTextTableCell cell = table->cellAt(row, col);
            QTextTableCellFormat cf = cell.format().toTableCellFormat();
            cf.setBorder(1);
            cf.setBorderBrush(p.tableBorder);
            cf.setBorderStyle(QTextFrameFormat::BorderStyle_Solid);
            if (row == 0)
                cf.setBackground(p.tableHeadBg);
            cell.setFormat(cf);

            // 单元格文本统一字号；表头行加粗。按块整块合并格式，避免在首格
            // 用「光标选到块尾」时选不到文字导致字号/加粗丢失。
            QTextCharFormat cellFmt;
            cellFmt.setFontPointSize(m.table);
            if (row == 0)
                cellFmt.setFontWeight(QFont::Bold);

            QTextBlock block = cell.firstCursorPosition().block();
            while (block.isValid())
            {
                QTextCursor bc(block);
                QTextTable *owner = bc.currentTable();
                if (owner != table)
                    break;
                const QTextTableCell ownerCell = owner->cellAt(bc);
                if (ownerCell.row() != row || ownerCell.column() != col)
                    break;
                bc.select(QTextCursor::BlockUnderCursor);
                bc.mergeCharFormat(cellFmt);
                block = block.next();
            }
        }
    }
}

/// 一次渲染的产物：HTML 给 QLabel 显示，纯文本给复制/全选定位用。
/// 纯文本直接取自已解析的文档，不再为了它把 HTML 重新解析一遍。
struct RenderResult
{
    QString html;
    QString plain;
};

/// 转换缓存：同一条回答在切对话、切主题、重绘时会再次走这里，命中后直接复用。
/// 预算按字符数计（HTML + 纯文本），大回答会自然挤掉小条目，避免内存无限增长。
constexpr int kRenderCacheBudget = 6 * 1024 * 1024;

QMutex &renderCacheMutex()
{
    static QMutex mutex;
    return mutex;
}

QCache<QString, RenderResult> &renderCache()
{
    static QCache<QString, RenderResult> cache;
    static const bool initialized = []() {
        cache.setMaxCost(kRenderCacheBudget);
        return true;
    }();
    Q_UNUSED(initialized);
    return cache;
}

/// 缓存的键必须覆盖所有影响 HTML 的输入：原文、明暗、紧凑模式、主题色、基准字体
/// （字体变化会改变内联字号/默认字体族；等宽字体族在进程内只解析一次）。
QString renderCacheKey(const QString &markdown, bool dark, bool compact, const QColor &accent)
{
    QString key;
    key.reserve(markdown.size() + 128);
    key += markdown;
    key += QChar(0x1f);
    key += dark ? QLatin1Char('1') : QLatin1Char('0');
    key += compact ? QLatin1Char('1') : QLatin1Char('0');
    key += QChar(0x1f);
    key += accent.isValid() ? accent.name(QColor::HexArgb) : QStringLiteral("-");
    key += QChar(0x1f);
    key += QApplication::font().key();
    key += QChar(0x1f);
    key += monoFamily();
    return key;
}

/// Markdown → 带内联样式的富文本 HTML（未走缓存的核心实现）
RenderResult renderMarkdown(const QString &markdown, bool dark, bool compact,
                            const QColor &accent)
{
    RenderResult result;
    if (markdown.trimmed().isEmpty())
        return result;

    const Palette p = makePalette(dark, accent);
    const Metrics m = makeMetrics(compact);

    QTextDocument doc;
    doc.setDocumentMargin(0);
    QFont base = QApplication::font();
    base.setPointSizeF(m.body);
    base.setWeight(QFont::Normal);
    doc.setDefaultFont(base);
    doc.setMarkdown(markdown);

    bool inCodeRun = false;
    for (QTextBlock b = doc.firstBlock(); b.isValid(); b = b.next())
    {
        QTextBlockFormat bf = b.blockFormat();
        const int heading = bf.headingLevel();
        const bool code = bf.hasProperty(QTextFormat::BlockCodeFence);
        const int quote = bf.property(QTextFormat::BlockQuoteLevel).toInt();
        const bool listItem = (b.textList() != nullptr);
        const bool tableCell = (QTextCursor(b).currentTable() != nullptr);
        const qreal ruler = bf.property(QTextFormat::BlockTrailingHorizontalRulerWidth).toReal();

        bf.setTopMargin(0);
        bf.setBottomMargin(8);
        bf.setLineHeight(158, QTextBlockFormat::ProportionalHeight);

        if (ruler > 0)
        {
            // Qt 的分隔线固定用黑色绘制、样式表管不到；这里改成留白，避免大白/大黑横杠
            bf.clearProperty(QTextFormat::BlockTrailingHorizontalRulerWidth);
            bf.setTopMargin(8);
            bf.setBottomMargin(8);
            bf.setLineHeight(100, QTextBlockFormat::ProportionalHeight);
        }
        else if (code)
        {
            if (!inCodeRun)
                bf.setTopMargin(8);
            const QTextBlock next = b.next();
            const bool lastOfRun = !next.isValid()
                                   || !next.blockFormat().hasProperty(QTextFormat::BlockCodeFence);
            bf.setBottomMargin(lastOfRun ? 8 : 0);
            bf.setLeftMargin(12);
            bf.setRightMargin(10);
            bf.setBackground(p.codeBg);
            bf.setLineHeight(125, QTextBlockFormat::ProportionalHeight);
        }
        else if (heading > 0)
        {
            // 标题缩小到和聊天正文相称的层级，且首行贴顶不留空
            bf.setTopMargin(b.previous().isValid() ? (heading == 1 ? 6 : 14) : 0);
            bf.setBottomMargin(heading == 1 ? 8 : 6);
            bf.setLineHeight(130, QTextBlockFormat::ProportionalHeight);
        }
        else if (quote > 0)
        {
            bf.setTopMargin(6);
            bf.setBottomMargin(8);
            bf.setLeftMargin(12);
            bf.setRightMargin(8);
            bf.setBackground(p.quoteBg);
            bf.setLineHeight(150, QTextBlockFormat::ProportionalHeight);
        }
        else if (tableCell)
        {
            bf.setBottomMargin(1);
            bf.setLineHeight(126, QTextBlockFormat::ProportionalHeight);
        }
        else if (listItem)
        {
            bf.setTopMargin(1);
            bf.setBottomMargin(1);
            bf.setLineHeight(148, QTextBlockFormat::ProportionalHeight);
        }
        else if (b.text().isEmpty())
        {
            bf.setBottomMargin(0);
            bf.setLineHeight(100, QTextBlockFormat::ProportionalHeight);
        }

        QTextCursor cur(b);
        cur.setBlockFormat(bf);

        QTextCharFormat blockFmt;
        if (heading > 0)
        {
            const qreal px = (heading == 1) ? m.h1 : (heading == 2 ? m.h2 : m.h3);
            blockFmt.setFontPointSize(px * 0.75);
            blockFmt.setFontWeight(QFont::Bold);
            blockFmt.setForeground(p.heading);
        }
        else if (code)
        {
            blockFmt.setFontFamilies({monoFamily()});
            blockFmt.setFontPointSize(m.code);
        }
        else if (quote > 0)
        {
            blockFmt.setForeground(p.quoteText);
        }
        if (!blockFmt.isEmpty())
        {
            cur.select(QTextCursor::BlockUnderCursor);
            cur.mergeCharFormat(blockFmt);
        }

        // 行内格式：代码片段与链接
        const bool inTable = tableCell;
        for (auto it = b.begin(); !it.atEnd(); ++it)
        {
            const QTextFragment fragment = it.fragment();
            if (!fragment.isValid())
                continue;

            const QTextCharFormat fmt = fragment.charFormat();
            const QStringList families = fmt.fontFamilies().toStringList();
            const bool inlineCode = !code && !families.isEmpty()
                                    && looksLikeMonoFamily(families.first());

            int end = fragment.position() + fragment.length();
            QTextCursor fc(b);
            fc.setPosition(fragment.position());
            fc.setPosition(end, QTextCursor::KeepAnchor);

            if (inlineCode)
            {
                QTextCharFormat codeFmt;
                codeFmt.setFontFamilies({monoFamily()});
                codeFmt.setFontPointSize(inTable ? m.table : m.inlineCode);
                codeFmt.setForeground(p.inlineCodeText);
                codeFmt.setBackground(p.inlineCodeBg);
                fc.mergeCharFormat(codeFmt);
            }
            else if (fmt.isAnchor())
            {
                QTextCharFormat linkFmt;
                linkFmt.setForeground(p.link);
                linkFmt.setFontUnderline(false);
                fc.mergeCharFormat(linkFmt);
            }
        }

        inCodeRun = code;
    }

    // 表格：补边框、表头底色、单元格留白
    QList<QTextTable *> tables;
    for (QTextBlock b = doc.firstBlock(); b.isValid(); b = b.next())
    {
        if (QTextTable *t = QTextCursor(b).currentTable())
        {
            if (!tables.contains(t))
                tables.append(t);
        }
    }
    for (QTextTable *t : tables)
        styleTable(t, p, m);

    result.plain = doc.toPlainText();
    result.html = doc.toHtml();
    return result;
}

/// 缓存查表/写回：命中和返回都只是 QString 隐式共享，几乎零拷贝。
RenderResult cachedRender(const QString &markdown, bool dark, bool compact,
                          const QColor &accent)
{
    if (markdown.trimmed().isEmpty())
        return RenderResult();

    const QString key = renderCacheKey(markdown, dark, compact, accent);
    {
        QMutexLocker<QMutex> locker(&renderCacheMutex());
        if (const RenderResult *hit = renderCache().object(key))
            return *hit;
    }

    const RenderResult rendered = renderMarkdown(markdown, dark, compact, accent);
    {
        QMutexLocker<QMutex> locker(&renderCacheMutex());
        if (!renderCache().object(key))
        {
            const int cost = qMax(1, rendered.html.size() + rendered.plain.size());
            renderCache().insert(key, new RenderResult(rendered), cost);
        }
    }
    return rendered;
}

} // namespace

QString AiMarkdownStyle::toRichText(const QString &markdown, bool dark, bool compact,
                                    const QColor &accent)
{
    return cachedRender(markdown, dark, compact, accent).html;
}

void AiMarkdownStyle::applyToLabel(QLabel *label, const QString &markdown, bool dark,
                                   bool compact, const QColor &accent)
{
    if (!label)
        return;

    label->setProperty("bbAiMarkdown", markdown);
    if (markdown.trimmed().isEmpty())
    {
        label->setProperty("bbAiPlain", QString());
        label->setTextFormat(Qt::PlainText);
        label->setText(QString());
        return;
    }

    const RenderResult rendered = cachedRender(markdown, dark, compact, accent);
    if (rendered.html.isEmpty())
    {
        label->setProperty("bbAiPlain", markdown);
        label->setTextFormat(Qt::PlainText);
        label->setText(markdown);
        return;
    }

    label->setTextFormat(Qt::RichText);
    label->setText(rendered.html);

    // 纯文本取自同一份已解析文档（见 renderMarkdown），与标签内文档内容一致。
    label->setProperty("bbAiPlain", rendered.plain);
}

QString AiMarkdownStyle::markdownOf(const QLabel *label)
{
    if (!label)
        return QString();
    return label->property("bbAiMarkdown").toString();
}

QString AiMarkdownStyle::plainTextOf(const QLabel *label)
{
    if (!label)
        return QString();
    const QVariant plain = label->property("bbAiPlain");
    if (plain.isValid())
        return plain.toString();
    return label->text();
}







