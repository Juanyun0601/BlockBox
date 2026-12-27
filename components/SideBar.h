/**
 * @file   SideBar.h
 * @brief  侧边栏组件类声明 - 手风琴式层级导航
 * @author BlockBox Team
 * @date   2026-05-10
 */
#ifndef SIDEBAR_H
#define SIDEBAR_H

#include <QWidget>
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QIcon>
#include <QColor>
#include <QHash>
#include <QPointer>
#include <QPoint>
#include <QVariant>
#include <QVector>
#include <QPropertyAnimation>
#include <QParallelAnimationGroup>
#include <QGraphicsOpacityEffect>
#include <QSequentialAnimationGroup>

class UiDropIndicator;

/**
 * @brief 导航项数据结构，支持层级嵌套
 */
struct NavItem
{
    QString id;                     // 稳定标识（界面编辑模式下用来保存顺序与判断归属）
    QString text;                   // 显示文本
    QString iconPath;               // 图标路径（SVG 资源或图片文件）
    bool iconIsSvg = true;          // 图标是否为 SVG（false 时按普通图片加载，不染色）
    bool isSectionLabel = false;    // 是否为分组标签
    bool isParentItem = false;      // 是否为主导航项（顶级）
    bool hideInSidebar = false;     // 是否在侧边栏中隐藏（仅数据，不渲染按钮）
    bool opensSeparatePage = false; // 打开独立整页（如插件页），不占用设置内容堆栈的序号
    QVariant data;                  // 附加数据（如收藏夹分组的 ID）
    QVector<NavItem> children;      // 子导航项列表
};

class SideBar : public QWidget
{
    Q_OBJECT

public:
    explicit SideBar(QWidget *parent = nullptr);
    ~SideBar();

    void setSelectedIndex(int index);
    void clearSelection();
    void setNavIconColor(const QColor &color);

    /** 左栏宽度（分界线拖拽会调用）：窄=仅图标，中等=图标上文字下，宽=图标文字横排 */
    void setSidebarWidth(int width);
    int sidebarWidth() const { return m_sidebarWidth; }

    /** 设置版本模式（true=基岩版），重建导航结构（资源子导航内容随版本切换） */
    void setBedrockMode(bool bedrock);
    /** 当前是否为基岩版模式 */
    bool isBedrockMode() const { return m_bedrockMode; }

    /** Rust 版模式：资源子导航换成「版本 / 实例 / 账号 / 日志 / 存档」 */
    void setRustMode(bool rust);
    bool isRustMode() const { return m_rustMode; }

    /** 获取主导航数据 */
    const QVector<NavItem>& parentItems() const { return m_parentItems; }

    /** 重建导航数据并重新渲染（收藏夹列表变化时调用） */
    void refreshNavStructure();

    void animateEntrance();

    /** 子导航面板收起后，在侧边栏底部显示/隐藏"展开"按钮 */
    void setExpandButtonVisible(bool visible);

    /** 在侧边栏底部（"展开"按钮上方）挂载应用内更新的圆形进度按钮 */
    void setUpdateButton(QWidget *button);

protected:
    void showEvent(QShowEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

public slots:
    void onButtonClicked();

signals:
    /** 父导航项被点击（无子项时直接导航，有子项时展开/收起） */
    void parentItemClicked(int parentIndex);
    /** 子导航项被点击 */
    void childItemClicked(int parentIndex, int childIndex);
    /** "展开"按钮被点击（用于重新展开已收起的子导航面板） */
    void expandRequested();
    /** 左栏宽度发生变化（分界线拖拽 / 恢复设置时），供子导航气泡等跟随 */
    void sidebarWidthChanged(int width);

private:
    enum class SidebarDisplayMode { Compact, Default, Expanded };

    void initUI();
    void buildNavStructure();
    void renderParentItems();
    SidebarDisplayMode modeForWidth(int width) const;
    /** 宽度跨过模式阈值时重建导航按钮、调整布局边距与底部按钮尺寸 */
    void applyDisplayMode();
    /** 取下导航按钮与占位项，延迟删除旧按钮 */
    void clearParentItemWidgets();
    /** 界面编辑模式下把被选中的左栏项标出来 */
    void applyEditHighlights();
    /** 让勾选态始终跟随真正所在的页面（编辑模式点选不改页面） */
    void applyCheckedState();
    QString selectedItemId() const;
    /** 编辑模式下拖拽落点：左栏内部排序 */
    bool handleScrollDrop(QEvent *event);

    void refreshNavIcons();
    QIcon loadColoredIcon(const QString &path, const QColor &color) const;

    QVBoxLayout *m_mainLayout;
    QScrollArea *m_scrollArea;
    QWidget *m_scrollContent;
    QVBoxLayout *m_scrollLayout;

    /** 子导航收起后用于重新展开的按钮 */
    QPushButton *m_expandBtn;

    /** 主导航数据 */
    QVector<NavItem> m_parentItems;
    /** 主导航按钮列表 */
    QList<QPushButton *> m_parentButtons;
    /** 主导航按钮图标标签（垂直布局下与按钮一一对应） */
    QList<QLabel *> m_parentIconLabels;
    /** 主导航按钮文字标签（垂直布局下与按钮一一对应） */
    QList<QLabel *> m_parentTextLabels;

    /** 当前选中的父项索引 */
    int m_selectedParentIndex;
    /** 当前版本模式（true=基岩版） */
    bool m_bedrockMode = false;
    /** Rust 版模式（资源子导航使用 Rust 专用入口） */
    bool m_rustMode = false;

    QColor m_iconNormalColor;
    QColor m_iconSelectedColor;

    int m_sidebarWidth = 76;
    SidebarDisplayMode m_displayMode = SidebarDisplayMode::Default;

    /** 滑动高亮背景 */
    QWidget *m_selectionHighlight;
    void initSelectionHighlight();
    void slideHighlightTo(int buttonIndex);
    QRect indicatorRect(QPushButton *btn) const;

    // 编辑模式拖拽排序
    UiDropIndicator *m_dropIndicator = nullptr;
    QPointer<QPushButton> m_dragPressButton;
    QPoint m_dragPressPos;
    bool m_suppressNextClick = false;
    /** 侧边栏底部「应用内更新」按钮（MainWindow 挂进来的），编辑模式下要禁用 */
    QWidget *m_updateButton = nullptr;
};

#endif // SIDEBAR_H