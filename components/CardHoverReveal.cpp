/**
 * @file   CardHoverReveal.cpp
 * @brief  列表式卡片右侧功能图标「悬停显示」实现
 */
#include "CardHoverReveal.h"

#include "platform.h"

#include <QCursor>
#include <QEvent>
#include <QTimer>
#include <QWidget>

#include <utility>

namespace {

bool isRevealAction(QWidget *widget)
{
    if (!widget)
        return false;
    // 只收功能按钮：主操作按钮（浅主题色底的那颗）始终露在外面
    if (widget->property("primaryAction").toBool())
        return false;
    if (widget->property("cardRole").toString() == QLatin1String("actionBtn"))
        return true;
    const QString name = widget->objectName();
    return name == QLatin1String("modCardActionBtn")
        || name == QLatin1String("contentCardActionBtn");
}

} // namespace

CardHoverReveal::CardHoverReveal(QWidget *card)
    : QObject(card)
    , m_card(card)
{
}

CardHoverReveal *CardHoverReveal::attach(QWidget *card)
{
    if (!card)
        return nullptr;

    // 触屏设备没有真正的悬停：保持功能图标常显，避免点不到
    if (Platform::isMobile())
        return nullptr;

    if (auto *existing = card->findChild<CardHoverReveal *>(
            QString(), Qt::FindDirectChildrenOnly))
        return existing;

    auto *reveal = new CardHoverReveal(card);
    card->installEventFilter(reveal);
    reveal->collectActions();
    reveal->applyVisibility();
    return reveal;
}

void CardHoverReveal::collectActions()
{
    if (!m_card)
        return;

    for (QWidget *widget : m_card->findChildren<QWidget *>()) {
        if (!isRevealAction(widget))
            continue;

        // 已经在管理的按钮：即便它现在被我们收起，也保留在名单里
        if (m_actions.contains(widget))
            continue;

        // 之前就藏着的按钮（例如「更多」面板里折叠的动作）不归这里管，
        // 免得悬停时把折叠的动作一并放出来。
        if (widget->isHidden())
            continue;

        m_actions.append(widget);
    }

    // 清理已经销毁的按钮
    for (int i = m_actions.size() - 1; i >= 0; --i) {
        if (!m_actions.at(i))
            m_actions.removeAt(i);
    }
}

void CardHoverReveal::applyVisibility()
{
    for (const QPointer<QWidget> &action : std::as_const(m_actions)) {
        if (action)
            action->setVisible(m_hovered);
    }
}

bool CardHoverReveal::cursorInsideCard() const
{
    if (!m_card)
        return false;
    if (m_card->isVisible()) {
        const QPoint local = m_card->mapFromGlobal(QCursor::pos());
        if (m_card->rect().contains(local))
            return true;
    }
    // 卡片里可能还有浮层（如「更多」面板）挂在窗口上，光标在浮层时也算留在卡片上
    return m_card->underMouse();
}

bool CardHoverReveal::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_card) {
        switch (event->type()) {
        case QEvent::Enter:
            m_hovered = true;
            collectActions();
            applyVisibility();
            break;
        case QEvent::Leave:
            // 子控件之间切换时 Qt 也可能发 Leave；延后一拍看光标是否真的离开了卡片
            QTimer::singleShot(0, this, [this]() {
                if (!m_card)
                    return;
                if (!cursorInsideCard()) {
                    m_hovered = false;
                    applyVisibility();
                }
            });
            break;
        case QEvent::Show:
            // 重新显示时先把按钮收起；只有光标本来就停在这张卡片上才需要延迟复核，
            // 其它卡片不排定时器（以前每张卡片显示都排一个，列表越长越拖）。
            m_hovered = false;
            applyVisibility();
            if (cursorInsideCard()) {
                QTimer::singleShot(0, this, [this]() {
                    if (!m_card || !m_card->isVisible() || m_hovered)
                        return;
                    if (cursorInsideCard()) {
                        m_hovered = true;
                        applyVisibility();
                    }
                });
            }
            break;
        case QEvent::ChildAdded:
            // 骨架卡片在 attach 之后才加动作按钮，稍后再收一次；
            // 同一轮里连续加了好几个子控件就合并成一次扫描。
            if (!m_scanScheduled) {
                m_scanScheduled = true;
                QTimer::singleShot(0, this, [this]() {
                    m_scanScheduled = false;
                    collectActions();
                    applyVisibility();
                });
            }
            break;
        default:
            break;
        }
    }
    return QObject::eventFilter(watched, event);
}
