/**
 * @file   OutlinedTextEdit.h
 * @brief  带文字外描边的只读 QTextEdit（AI 回答流式输出、日志等长文本使用）
 * @author BlockBox Team
 */
#ifndef OUTLINEDTEXTEDIT_H
#define OUTLINEDTEXTEDIT_H

#include <QCache>
#include <QColor>
#include <QPixmap>
#include <QTextEdit>

/**
 * @class OutlinedTextEdit
 * @brief 在 QTextEdit 正文之下绘制文字外描边层的轻量包装
 *
 * 直接使用编辑器自身的 QTextDocument 离屏渲染文字并生成描边环
 * （TextOutlineLayer：盘状膨胀 + 抠掉字形本体），排版零复刻、逐像素对齐。
 * 描边按「文档坐标上的切片」缓存：流式回答滚到底、日志滚动、窗口改宽时
 * 只重画新露出来的切片，已经看过的内容直接复用缓存位图。
 * 供 AI 助手页流式回答、启动日志等只读纯文本场景使用。
 */
class OutlinedTextEdit : public QTextEdit
{
    Q_OBJECT
    Q_PROPERTY(int outlineWidth READ outlineWidth WRITE setOutlineWidth)
    Q_PROPERTY(QColor outlineColor READ outlineColor WRITE setOutlineColor)
    Q_PROPERTY(bool outlineEnabled READ outlineEnabled WRITE setOutlineEnabled)

public:
    explicit OutlinedTextEdit(QWidget *parent = nullptr);

    int outlineWidth() const;
    void setOutlineWidth(int width);

    /// 描边颜色；默认跟随 ThemeManager 文字边框颜色
    QColor outlineColor() const;
    void setOutlineColor(const QColor &color);

    /// 描边开关（不需要描边的流式编辑器可关闭）
    bool outlineEnabled() const;
    void setOutlineEnabled(bool enabled);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    /// 一张描边切片：覆盖文档坐标里固定的一条横向区域
    struct OutlineTile
    {
        QPixmap pixmap;
        quint64 signature = 0;
    };

    /// 只给脏区覆盖到的文档切片生成/复用描边位图并绘制
    void paintOutline(const QRect &dirtyLogical);
    /// 结构参数（宽度/字体/颜色…）变化时丢掉全部切片缓存
    void clearOutlineCache();
    /// 文档里与指定设备像素行范围相交的文本块
    struct BlockSlice
    {
        int topDev = 0;
        int bottomDev = 0;
        quint64 hash = 0;
    };

    int m_outlineWidth;
    QColor m_outlineColor;
    bool m_customColor;
    bool m_outlineEnabled;

    QCache<int, OutlineTile> m_tiles; ///< 按切片序号缓存的描边位图（含文档内容指纹）
    QString m_geometryKey;            ///< 切片几何/样式指纹；变化即整缓存作废
};

#endif // OUTLINEDTEXTEDIT_H
