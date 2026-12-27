/**
 * @file   InstanceGroupHeader.h
 * @brief  实例选择页的分组标题（Java / 基岩 / Rust 共用）
 *
 * 只提供列表视图里可折叠的分组标题行：折叠箭头 + 分组名 + 数量胶囊。
 * 组内实例由各页面自行收集，标题点击后的收起 / 展开也由页面决定。
 */
#ifndef INSTANCEGROUPHEADER_H
#define INSTANCEGROUPHEADER_H

#include <QCollator>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

#include <functional>

#include "utils/ThemeManager.h"

namespace InstanceGroupHeader {

/** 实例名 / 版本号里数字很多，按自然顺序排（1.9 在 1.10 前、1.21 在 1.21.11 前） */
inline bool naturalLess(const QString &a, const QString &b)
{
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    return collator.compare(a, b) < 0;
}

/** 分组标题的折叠箭头随主题文字色实时取色，切深浅主题后不用重建列表也不会发黑 */
class Chevron : public QWidget
{
public:
    explicit Chevron(bool expanded, QWidget *parent = nullptr)
        : QWidget(parent), m_expanded(expanded)
    {
        setFixedSize(16, 16);
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QColor color(ThemeManager::instance()->currentTextColor());
        color.setAlpha(170);
        p.setPen(QPen(color, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        const QPointF center = QRectF(rect()).center();
        QPainterPath path;
        if (m_expanded) {
            path.moveTo(center.x() - 4, center.y() + 2);
            path.lineTo(center.x(), center.y() - 2);
            path.lineTo(center.x() + 4, center.y() + 2);
        } else {
            path.moveTo(center.x() - 4, center.y() - 2);
            path.lineTo(center.x(), center.y() + 2);
            path.lineTo(center.x() + 4, center.y() - 2);
        }
        p.drawPath(path);
    }

private:
    bool m_expanded;
};

/**
 * 往实例列表里加一行分组标题。
 * @param onToggle 点击标题时调用；调用方负责切换折叠状态并重建列表
 * @param expandTip / collapseTip 提示文字，由调用方用所在页面的翻译上下文提供
 */
inline QListWidgetItem *add(QListWidget *listWidget, const QString &groupKey,
                            const QString &title, int count, bool collapsed,
                            const std::function<void()> &onToggle,
                            const QString &expandTip, const QString &collapseTip)
{
    QListWidgetItem *item = new QListWidgetItem(listWidget);
    item->setFlags(Qt::ItemIsEnabled);
    item->setData(Qt::UserRole, QString());
    item->setData(Qt::UserRole + 1, groupKey);
    item->setSizeHint(QSize(0, 38));

    QWidget *host = new QWidget();
    // 列表项自带上下内边距，itemWidget 必须把高度钉死，否则会被压到只有一行字高
    host->setFixedHeight(38);
    QVBoxLayout *hostLayout = new QVBoxLayout(host);
    hostLayout->setContentsMargins(0, 0, 0, 0);
    hostLayout->setSpacing(0);

    QPushButton *btn = new QPushButton(host);
    btn->setObjectName("instanceGroupHeaderBtn");
    btn->setFixedHeight(36);
    btn->setFocusPolicy(Qt::NoFocus);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setToolTip(collapsed ? expandTip : collapseTip);

    QHBoxLayout *row = new QHBoxLayout(btn);
    row->setContentsMargins(4, 0, 10, 0);
    row->setSpacing(8);

    Chevron *arrow = new Chevron(!collapsed, btn);
    row->addWidget(arrow);

    QLabel *titleLabel = new QLabel(title, btn);
    titleLabel->setObjectName("instanceGroupHeaderTitle");
    row->addWidget(titleLabel);

    QLabel *countLabel = new QLabel(QString::number(count), btn);
    countLabel->setObjectName("instanceGroupHeaderCount");
    countLabel->setAlignment(Qt::AlignCenter);
    countLabel->setFixedHeight(20);
    countLabel->setMinimumWidth(22);
    row->addWidget(countLabel);
    row->addStretch();

    // 标签只负责显示，点击落到整行按钮上
    for (QLabel *label : {titleLabel, countLabel})
        label->setAttribute(Qt::WA_TransparentForMouseEvents, true);

    QObject::connect(btn, &QPushButton::clicked, listWidget, [onToggle]() {
        if (onToggle)
            onToggle();
    });

    hostLayout->addWidget(btn);
    QFrame *line = new QFrame(host);
    line->setObjectName("instanceGroupHeaderLine");
    line->setFixedHeight(1);
    hostLayout->addWidget(line);
    listWidget->setItemWidget(item, host);
    return item;
}

} // namespace InstanceGroupHeader

#endif // INSTANCEGROUPHEADER_H
