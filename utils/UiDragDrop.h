/**
 * @file   UiDragDrop.h
 * @brief  界面编辑模式的拖拽排序公共工具
 *
 * 只负责生成/解析拖拽数据、计算列表或瀑布流里的插入位置，
 * 以及画一条表示落点的细线。各个页面自己决定哪些控件可以拖、拖完怎么存。
 */
#pragma once

#include <QList>
#include <QPoint>
#include <QRect>
#include <QString>
#include <QWidget>

class QMimeData;

/** 编辑模式里悬浮在目标容器上的落点指示线 */
class UiDropIndicator : public QWidget
{
public:
    explicit UiDropIndicator(QWidget *parent = nullptr);

    /** 按容器坐标设置并显示一条线（横线/竖线由 rect 的宽高决定） */
    void showLine(const QRect &rect);
    void hideLine();

protected:
    void paintEvent(QPaintEvent *event) override;
};

namespace UiDragDrop
{
struct Payload
{
    QString kind;    // sidebar / more / topbar / homeCard / homeSmall / subnav / aiConv
    QString id;      // 被拖拽项的稳定标识
    QString parent;  // homeSmall 时是所属大卡片的排序 key；subnav 时是父导航项 id
};

/** 拖拽数据使用的 MIME 类型 */
const char *mimeType();

QMimeData *makeMimeData(const QString &kind, const QString &id,
                        const QString &parent = QString());
bool parseMimeData(const QMimeData *data, Payload *out);

/** 开始一次拖拽；hotSpot 是按下位置在 source 里的坐标，传 (-1,-1) 则用中心 */
void startDrag(QWidget *source, const QString &kind, const QString &id,
               const QString &parent = QString(), const QPoint &hotSpot = QPoint(-1, -1));

/** 纵向排列的列表：根据鼠标 y 坐标算出插入到第几个位置（items 是可见控件，按显示顺序） */
int verticalInsertionIndex(const QList<QWidget *> &items, int y);

/** 横向/瀑布流排列：根据鼠标位置算出落在哪个控件上、插在它前面还是后面 */
struct FlowDropTarget
{
    int index = 0;    // 目标控件在 items 里的下标
    bool after = false; // true=插在目标控件后面，false=前面
};
FlowDropTarget flowDropTarget(const QList<QWidget *> &items, const QPoint &pos);
int flowInsertionIndex(const FlowDropTarget &target);

/** 纵向列表的落点横线（坐标相对 items 的父容器） */
QRect verticalIndicatorRect(const QList<QWidget *> &items, int insertionIndex,
                            const QRect &fallback);
/** 横向/瀑布流的落点竖线（坐标相对 items 的父容器） */
QRect flowIndicatorRect(const QList<QWidget *> &items,
                        const FlowDropTarget &target, const QRect &fallback);
}
