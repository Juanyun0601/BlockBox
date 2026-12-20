/**
 * @file   CardHoverReveal.h
 * @brief  列表式卡片右侧功能图标的「悬停显示」辅助类
 *
 * 列表卡片（modCardListItem）平时只显示名称与信息，右侧那排功能图标先藏起来，
 * 鼠标移到这张卡片上时再出现，移开后再次收起。手机 / 平板等触屏设备没有鼠标悬停，
 * 会保持原来的常显，功能不会因此点不到。
 *
 * 用法：卡片创建时或按钮都加进去之后调用一次即可（按钮晚些才加进来也会自动识别）：
 *   CardHoverReveal::attach(card);
 * 动作按钮按 cardRole="actionBtn" 或 objectName（modCardActionBtn /
 * contentCardActionBtn）自动识别；带 primaryAction 属性的主操作按钮不参与，
 * 始终显示。
 */
#ifndef CARDHOVERREVEAL_H
#define CARDHOVERREVEAL_H

#include <QList>
#include <QObject>
#include <QPointer>

class QEvent;
class QWidget;

class CardHoverReveal : public QObject
{
    Q_OBJECT

public:
    /**
     * 给一张列表卡片装上悬停显示。
     * @param card 需要监听悬停的卡片（一般是 modCardListItem）
     * @return 挂在卡片上的辅助对象；重复调用或触屏设备上返回 nullptr / 已有对象
     */
    static CardHoverReveal *attach(QWidget *card);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    explicit CardHoverReveal(QWidget *card);

    /** 找出卡片里需要随悬停显隐的功能图标（跳过折叠在「更多」里、暂不可见的） */
    void collectActions();
    /** 按当前是否悬停，把功能区显示 / 收起 */
    void applyVisibility();
    /** 鼠标当前是否还在卡片范围内（看全局光标位置，避免子控件切换误判） */
    bool cursorInsideCard() const;

    QPointer<QWidget> m_card;
    QList<QPointer<QWidget>> m_actions;
    bool m_hovered = false;
    bool m_scanScheduled = false;
};

#endif // CARDHOVERREVEAL_H
