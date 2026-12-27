/**
 * @file   InterfaceEditBar.h
 * @brief  界面编辑模式的悬浮操作条
 *
 * 打开编辑模式后，”先在页面上点一个要调整的元素，再用这条里的按钮移动它。
 * 需要滚动 / 切换页面时编辑条保持不动；点”完成”退出编辑模式。
 */
#pragma once

#include <QWidget>

class QLabel;
class QPushButton;

class InterfaceEditBar : public QWidget
{
    Q_OBJECT

public:
    explicit InterfaceEditBar(QWidget *parent = nullptr);

    /** 父控件尺寸变化时重新贴在内容区底部居中 */
    void updateFloatGeometry();

private:
    void updateFromSelection();
    void applyMove(int delta);
    void applyMoveToOther();

    QLabel *m_contextLabel = nullptr;
    QPushButton *m_prevBtn = nullptr;
    QPushButton *m_nextBtn = nullptr;
    QPushButton *m_crossBtn = nullptr;
    QPushButton *m_hideBtn = nullptr;
    QPushButton *m_doneBtn = nullptr;
};
