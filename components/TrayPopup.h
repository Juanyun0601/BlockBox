/**
 * @file   TrayPopup.h
 * @brief  托盘右键快捷菜单（圆角卡片弹窗）声明
 * @author BlockBox Team
 * @date   2026-12-27
 *
 * 托盘图标的右键菜单不再用系统默认的 QMenu，而是自己画一张卡片：
 * 顶部是品牌、版本和运行状态，中间是「启动游戏」主按钮与常用功能宫格，
 * 底部是显示主界面、打开设置和退出。配色跟随方块盒子当前主题。
 */
#ifndef TRAYPOPUP_H
#define TRAYPOPUP_H

#include <QPoint>
#include <QString>
#include <QWidget>

#include "components/TrayAction.h"

class QLabel;
class TrayActionButton;

class TrayPopup : public QWidget
{
    Q_OBJECT

public:
    explicit TrayPopup(QWidget *parent = nullptr);
    ~TrayPopup() override;

    /** 启动按钮下方那行提示：当前实例名或各版本启动说明 */
    void setLaunchHint(const QString &hint);

    /** 顶部版本前的版本名（Java版 / 基岩版 / Rust版） */
    void setEditionLabel(const QString &label);

    /** 按当前主题重新上色（主题 / 主题色切换后调用） */
    void refreshTheme();

    /** 语言切换后重刷所有文案 */
    void retranslateUi();

    /** 在指定屏幕坐标旁弹出（自动避开屏幕边缘） */
    void popupAt(const QPoint &globalPos);

signals:
    /** 用户点了某个入口。弹窗已收起，接收方可以放心打开窗口或退出 */
    void actionRequested(TrayAction action);

protected:
    void keyPressEvent(QKeyEvent *event) override;

private:
    void buildUi();
    void updateSubtitle();
    void updateLaunchSubtitle();
    void updateStatusText();
    void trigger(TrayAction action);
    QString textForAction(TrayAction action) const;

    QWidget *m_card = nullptr;
    QLabel *m_titleLabel = nullptr;
    QLabel *m_subtitleLabel = nullptr;
    QLabel *m_statusLabel = nullptr;
    QLabel *m_sectionLabel = nullptr;
    TrayActionButton *m_launchButton = nullptr;
    QString m_launchHint;
    QString m_editionLabel;
};

#endif // TRAYPOPUP_H
