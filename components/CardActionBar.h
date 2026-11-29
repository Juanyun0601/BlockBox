/**
 * @file   CardActionBar.h
 * @brief  本地资源卡片的动作按钮组：只留最常用的 4 个，其余收进「更多」
 *
 * 卡片上的图标动作一多（存档卡最多 11 个）就会挤成一排甚至被卡片裁掉。
 * 这里把动作按使用频率顺序加入，折叠态只显示前 4 个 + 一个「更多」按钮；
 * 点「更多」展开一个功能面板，把其余动作带图标和名称列出来，点任意一项即可执行。
 *
 * 用法：
 *   auto *bar = new CardActionBar(card);
 *   bar->setActionButtonStyle("modCardActionBtn", "cardRole", "actionBtn");
 *   bar->addAction(favBtn);
 *   bar->addAction(quickLaunchBtn);
 *   ...
 *   bar->finish();          // 决定折叠后哪些可见，创建「更多」按钮
 * 卡片布局里直接放 bar 即可（内部只横向排列按钮）。
 */
#ifndef CARDACTIONBAR_H
#define CARDACTIONBAR_H

#include <QColor>
#include <QList>
#include <QPointer>
#include <QVariant>
#include <QWidget>

class QHBoxLayout;
class QHideEvent;
class QPushButton;

class CardActionBar : public QWidget
{
    Q_OBJECT

public:
    explicit CardActionBar(QWidget *parent = nullptr);
    ~CardActionBar() override;

    /** 与卡片其它图标按钮统一外观：目标控件的 objectName 与可选的属性 */
    void setActionButtonStyle(const QString &objectName,
                              const QString &roleProperty = QString(),
                              const QVariant &roleValue = QVariant());

    /** 折叠态保留的常用动作数量（默认 4） */
    void setMaxVisible(int count);
    int maxVisible() const { return m_maxVisible; }

    /** 按使用频率从高到低加入动作按钮 */
    void addAction(QPushButton *action);

    /** 全部动作加完后调用：折叠多余动作并创建「更多」按钮 */
    void finish();

    bool isExpanded() const { return m_expanded; }
    void setExpanded(bool expanded);

    /** 「更多」按钮（无多余动作时为 nullptr） */
    QPushButton *moreButton() const { return m_moreBtn; }

signals:
    /** 展开/收起状态变化（卡片可根据需要调整自身高度） */
    void expandedChanged(bool expanded);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    /** 顶部「更多」按钮的图标：三个圆点，随主题色绘制 */
    void refreshMoreIcon();
    void updateMoreButtonState();
    void buildPanel();
    void showPanel();
    void hidePanel();
    void applyButtonStyle(QPushButton *btn) const;

    QHBoxLayout *m_layout = nullptr;
    QList<QPushButton *> m_actions;   ///< 业务动作，按优先级排序
    QList<QPushButton *> m_hidden;    ///< 折叠进面板的动作
    QPushButton *m_moreBtn = nullptr; ///< 「更多」按钮（懒创建）
    QPointer<QWidget> m_panel;        ///< 展开后的功能面板（挂在卡片所在窗口上）
    QPointer<QWidget> m_host;         ///< 面板宿主窗口
    QString m_buttonObjectName;       ///< 与卡片动作按钮一致的 objectName
    QString m_roleProperty;           ///< 可选的 cardRole 之类属性
    QVariant m_roleValue;
    int m_maxVisible = 4;
    bool m_expanded = false;
    bool m_finished = false;
    bool m_appFilterInstalled = false;
};

#endif // CARDACTIONBAR_H

