/**
 * @file   EditionSwitchDialog.h
 * @brief  游戏版本选择弹窗：Java 版 / 基岩版 / Rust 版三选一
 * @author BlockBox Team
 * @date   2026-12-04
 *
 * 点顶栏版本入口时弹出：居中卡片里纵向排三张版本卡片，
 * 点哪张就切到哪个版本；点卡片外或 Esc 取消。
 */
#ifndef EDITIONSWITCHDIALOG_H
#define EDITIONSWITCHDIALOG_H

#include "AppDialogBase.h"
#include "utils/GameEdition.h"

class QPushButton;

class EditionSwitchDialog : public AppDialogBase
{
    Q_OBJECT

public:
    explicit EditionSwitchDialog(QWidget *parent, GameEdition current);

    /**
     * @brief 弹出版本选择弹窗
     * @param parent   父窗口
     * @param current  当前版本（卡片上标「当前」）
     * @param selected 用户选中的版本（取消时不写）
     * @return 用户是否选了版本
     */
    static bool choose(QWidget *parent, GameEdition current, GameEdition *selected);

    GameEdition selectedEdition() const { return m_selected; }

private:
    void initUI();
    QPushButton *createEditionOption(GameEdition edition);

    GameEdition m_current;
    GameEdition m_selected;
    /// 用户是否真的点过某张版本卡（决定「选了版本」还是「取消」）
    bool m_selectionMade = false;
};

#endif // EDITIONSWITCHDIALOG_H
