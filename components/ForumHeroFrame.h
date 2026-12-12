/**
 * @file   ForumHeroFrame.h
 * @brief  论坛帖子 / 资源主题头卡片（顶部一条 3px 品牌渐变）
 * @author BlockBox Team
 * @date   2026-12-11
 *
 * 网页版 thread.html 的 .thread-hero::after 就是这一条：贴着圆角画，
 * 不越过 1px 描边，标题区因此多一层主色，不会显得是一张纯白卡。
 *
 * 论坛主题详情页与「资源 > 投影」各来源的投影详情页共用这一张头卡，
 * 保证四个来源的详情页顶部是同一个样子。
 */
#pragma once

#include <QColor>
#include <QFrame>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>
#include <QRectF>

#include "utils/StyleKit.h"

class ForumHeroFrame : public QFrame
{
public:
    explicit ForumHeroFrame(QWidget *parent = nullptr)
        : QFrame(parent)
    {
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        QFrame::paintEvent(event);

        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);

        // 裁进卡片内圈（描边内侧），顶角跟着圆角走
        QPainterPath clip;
        clip.addRoundedRect(QRectF(1, 1, width() - 2, height() - 2), 15, 15);
        painter.setClipPath(clip);

        QLinearGradient gradient(0, 0, width(), 0);
        gradient.setColorAt(0.0, QColor(StyleKit::resolve(QStringLiteral("@PRIMARY@"))));
        gradient.setColorAt(1.0, QColor(StyleKit::resolve(QStringLiteral("@PRIMARY_GRAD1@"))));
        painter.fillRect(QRectF(1, 1, width() - 2, 3), gradient);
    }
};
