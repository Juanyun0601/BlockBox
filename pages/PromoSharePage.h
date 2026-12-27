/**
 * @file   PromoSharePage.h
 * @brief  推荐分享页声明（第三次启动方块盒子时展示的独立整页）
 * @author BlockBox Team
 * @date   2026-12-27
 *
 * 页面内容：
 *   - 顶部品牌渐变横幅（方块盒子 logo + 感谢语 + 分享号召）
 *   - 四张卡片：推荐给朋友 / 关注官方账号 / GitHub 点 Star / 存在问题？前去反馈
 *   - 底部「继续使用方块盒子」：不分享也能直接回到主界面
 * 本页只展示一次；由主程序按启动次数决定，不依赖新手引导。
 */
#ifndef PROMOSHAREPAGE_H
#define PROMOSHAREPAGE_H

#include <QList>
#include <QString>
#include <QStringList>
#include <QWidget>

class QLabel;
class QPushButton;
class QGridLayout;
class QResizeEvent;
class QShowEvent;
class QTimer;
class QWidget;

/**
 * @brief 推荐分享页：样式跟随全局主题，宽屏 2×2 卡片，窄屏自动单列。
 *
 * 复制文案 / 官方账号 / GitHub Star 是三种宣传方式，
 * 「存在问题？」卡片把使用中遇到的问题引导到软件内的反馈页。
 */
class PromoSharePage : public QWidget
{
    Q_OBJECT

public:
    explicit PromoSharePage(QWidget *parent = nullptr);

signals:
    /** 点击「继续使用方块盒子」：关闭本页回到主界面 */
    void finished();
    /** 点击「前去反馈问题」：由主窗口打开软件内的反馈页 */
    void feedbackRequested();

protected:
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;

private slots:
    /// 复制推荐文案到剪贴板，并更新底部反馈
    void copyRecommendText();
    /// 清掉复制反馈，恢复默认提示与按钮文字
    void resetFeedback();

private:
    void buildUI();
    /// 按窗口宽度重排卡片：宽屏两列，窄屏单列
    void updateCardLayout();
    /// 主题 / 主题色变化后重绘横幅、重新给卡片图标着色
    void applyTheme();
    /// 复制到剪贴板的推荐文案（含官网链接）
    QString recommendText() const;

    QWidget *m_hero = nullptr;
    QGridLayout *m_cardGrid = nullptr;
    QList<QWidget *> m_cards;
    QList<QLabel *> m_iconLabels;
    QStringList m_iconPaths;
    QLabel *m_sectionHint = nullptr;
    QLabel *m_note = nullptr;
    QPushButton *m_copyBtn = nullptr;
    QTimer *m_resetTimer = nullptr;
    int m_columns = 0;
};

#endif // PROMOSHAREPAGE_H
