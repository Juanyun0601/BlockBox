/**
 * @file   MarkdownOutlinedLabel.h
 * @brief  支持 Markdown/富文本的带描边文字标签（文字笔画描边，非区域边框）
 * @author BlockBox Team
 */
#ifndef MARKDOWNOUTLINEDLABEL_H
#define MARKDOWNOUTLINEDLABEL_H

#include <QCache>
#include <QFont>
#include <QLabel>
#include <QPixmap>

#include "TextOutlineLayer.h"

class QTextDocument;

/**
 * @class MarkdownOutlinedLabel
 * @brief 在 QLabel 基础上为 Markdown/富文本文字绘制外描边轮廓
 *
 * 与 OutlinedLabel 的区别：OutlinedLabel 仅支持纯文本（QPainter::drawText），
 * 无法渲染 Markdown 的加粗/代码/链接等格式。本类将 QLabel 内部的
 * QTextDocument 离屏渲染后，通过 TextOutlineLayer 生成「字形轮廓外侧」的
 * 描边环（盘状膨胀 + 抠掉字形本体），叠在正文之下——描边不垫在文字
 * 抗锯齿边缘之下，正文保持锐利。文字可选、链接点击等 QLabel 既有行为不变。
 *
 * 长回答（比如一条几万字的 AI 回复）的标签高度可达上万像素。描边层若按
 * 整个标签一次性离屏渲染，光一张临时图就要几十上百 MB，而且每次改窗口宽度
 * 都会重算。这里改为按可见区域分片：只解析一次文档，绘制时只为露出来的
 * 若干切片生成描边并做字节预算缓存，滚动、改宽度都不会再整篇重画。
 *
 * 描边颜色默认取 ThemeManager 的当前文字边框颜色（@TEXT_BORDER@）。
 */
class MarkdownOutlinedLabel : public QLabel
{
    Q_OBJECT
    Q_PROPERTY(int outlineWidth READ outlineWidth WRITE setOutlineWidth)
    Q_PROPERTY(QColor outlineColor READ outlineColor WRITE setOutlineColor)

public:
    explicit MarkdownOutlinedLabel(const QString &text = QString(), QWidget *parent = nullptr);
    ~MarkdownOutlinedLabel() override;

    /// 描边宽度（像素）
    int outlineWidth() const;
    void setOutlineWidth(int width);

    /// 描边颜色；默认跟随 ThemeManager 文字边框颜色
    QColor outlineColor() const;
    void setOutlineColor(const QColor &color);

    /**
     * @brief 是否改为自己绘制正文（只画可见区域，而不是交给 QLabel 整篇遍历）
     *
     * QLabel 绘制富文本时会遍历整篇文档；几万像素高的长回答在滚动/改宽时
     * 每次重绘都要扫一遍，实测单次可达几十毫秒。开启后正文与描边一样只渲染
     * 可见切片，代价从「随回答长度增长」变为「随可见区域大小增长」。
     *
     * 仅用于没有内边距、左对齐/顶对齐、背景透明的正文标签；开启后 QLabel
     * 自带的文字绘制与链接悬停下划线不再出现（选择、复制、点击链接仍可用）。
     */
    void setClippedTextPainting(bool enabled);
    bool clippedTextPainting() const;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    /// 描边缓存指纹：只包含会改变描边像素的输入，标签高度刻意不放进来
    /// （高度变化只需多画/少画切片，不必丢弃已有切片）。
    struct OutlineKey
    {
        QString text;
        QFont font;
        int textFormat = 0;
        Qt::Alignment alignment = Qt::Alignment();
        bool wordWrap = false;
        int width = 0;          ///< 逻辑像素宽度（文档排版宽度）
        int outlineWidth = 0;
        QColor color;
        qreal dpr = 1.0;

        bool sameContent(const OutlineKey &other) const
        {
            return text == other.text
                && font == other.font
                && textFormat == other.textFormat
                && alignment == other.alignment
                && wordWrap == other.wordWrap;
        }
    };

    OutlineKey currentKey() const;
    void updateOutlineCache(const OutlineKey &key);
    void clearOutlineTiles();

    void paintOutline(const QRect &exposed);
    void paintClippedText(const QRect &exposed);
    QPixmap renderTile(int tileTopDev, int tileBottomDev, const OutlineKey &key);
    int tileHeightDev(const OutlineKey &key) const;

    int m_outlineWidth;
    QColor m_outlineColor;
    bool m_customColor;
    bool m_clippedTextPainting = false;

    QTextDocument *m_outlineDoc = nullptr;  ///< 解析一次的离屏文档（与 QLabel 同规则）
    OutlineKey m_key;                       ///< 当前缓存指纹
    bool m_configured = false;
    QCache<int, QPixmap> m_tiles;           ///< 可见切片描边缓存（key=切片序号）
};

#endif // MARKDOWNOUTLINEDLABEL_H
