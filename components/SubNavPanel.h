/**
 * @file   SubNavPanel.h
 * @brief  子导航卡片组面板组件声明
 * @author BlockBox Team
 * @date   2026-06-18
 */
#ifndef SUBNAVPANEL_H
#define SUBNAVPANEL_H

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QIcon>
#include <QColor>
#include <QPoint>
#include <QList>
#include <QPointer>
#include <QPropertyAnimation>
#include <QStringList>

#include "components/SideBar.h"

class QTimer;
class UiDropIndicator;

class SubNavPanel : public QWidget
{
    Q_OBJECT

public:
    explicit SubNavPanel(QWidget *parent = nullptr);
    ~SubNavPanel();

    /** 设置关联的侧边栏，用于获取导航数据 */
    void setSideBar(SideBar *sideBar);
    /** 显示指定父项的子导航卡片组 */
    void showForParent(int parentIndex, bool selectFirst = true);
    /** 隐藏面板 */
    void hidePanel();
    /** 设置当前选中的子项索引（同步按钮 checked、图标与高亮），childIndex=-1 表示清除选中 */
    void setSelectedChild(int childIndex);
    /** 获取当前展开的父项索引，未展开时返回 -1 */
    int currentParentIndex() const { return m_currentParentIndex; }
    /** 清空顶部搜索框（切换分组/收起面板时调用，会同步发出空查询信号） */
    void clearSearch();
    /** 当前搜索框关键词（去空白） */
    QString searchQuery() const;
    /**
     * @brief 直接写入搜索框内容并立即生效
     *
     * 顶栏全局搜索跳到「某个设置项」时用它回填关键词：页面按这个词过滤，
     * 用户也能在搜索框里看到并一键清空。
     */
    void setSearchQuery(const QString &query);

    /** 悬浮气泡面板的固定宽度 */
    static constexpr int kWidth = 240;
    /** 面板与父容器边缘 / 侧边栏之间的间距 */
    static constexpr int kMargin = 10;

    /** 重新计算并按侧边栏贴靠悬浮几何（父容器尺寸变化时调用） */
    void updateFloatGeometry();

signals:
    /** 子导航项被点击 */
    void childItemClicked(int parentIndex, int childIndex);
    /** 面板可见性变化（展开/收起）；true=气泡显示，false=气泡隐藏 */
    void panelVisibilityChanged(bool visible);
    /** 顶部搜索框内容变化（已做 200ms 防抖）；用于过滤当前页面主内容区 */
    void searchQueryChanged(const QString &query);

protected:
    /** 监听搜索输入框的焦点/悬停，驱动胶囊的 searchFocus 属性；编辑模式下也处理拖拽 */
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void clearContent();
    /** 按父项重建子导航内容（不负责显示/动画/滚动重置） */
    void buildContentForParent(int parentIndex);
    /** 顺序变化后就地重建，保留当前选中页、编辑选中项和滚动位置 */
    void rebuildSubnavContent();
    /** 编辑模式下把子导航项变成可选中/可拖拽，并锁住搜索与收起 */
    void updateEditInteraction();
    /** 按编辑模式的选择高亮子导航项 */
    void applyEditSelection();
    /** 编辑模式下选中一个子导航项（项或分组标题） */
    void selectEntry(QWidget *entry);
    /** 普通/编辑模式下的子导航项点击分发 */
    void handleEntryClicked(QWidget *entry);
    /** 编辑模式下子导航项的按下/移动/松开，负责启动拖拽 */
    bool handleEntryMouse(QWidget *entry, QEvent *event);
    /** 当前子导航的版本模式（java / bedrock / rust） */
    QString modeKey() const;
    /** 当前可见条目的稳定 id 列表（按显示顺序） */
    QStringList currentEntryIds() const;
    /** 处理掉落：子导航内排序 */
    bool handleSubnavDrop(QEvent *event);
    QIcon loadColoredIcon(const QString &path, const QColor &color) const;
    /** 按图标类型加载：SVG 染色，普通图片原样缩放 */
    QIcon loadIcon(const QString &path, bool isSvg, const QColor &color) const;
    /** 搜索框次要色（图标 / 占位提示），跟随明暗主题 */
    QColor searchMutedColor() const;
    /** 刷新搜索框图标与占位提示色（聚焦/有内容/换主题时调用） */
    void updateSearchChrome();

    QVBoxLayout *m_mainLayout;
    QWidget *m_header;
    QLabel *m_headerTitle;
    QPushButton *m_collapseBtn;
    QWidget *m_searchRow;
    QWidget *m_searchContainer;
    QLabel *m_searchIcon;
    QLineEdit *m_searchEdit;
    QTimer *m_searchDebounce;
    QScrollArea *m_scrollArea;
    QWidget *m_scrollContent;
    QVBoxLayout *m_contentLayout;

    QList<QPushButton *> m_buttons;
    QList<QPushButton *> m_sectionLabels;
    /** 子导航里的所有可见条目（分组标题 + 按钮），按显示顺序 */
    QList<QWidget *> m_entryWidgets;

    SideBar *m_sideBar;
    int m_currentParentIndex;
    int m_currentChildIndex;
    int m_highlightRetryCount = 0; // slideHighlightTo 的延迟重试计数，防止无限递归
    QColor m_iconNormalColor;
    QColor m_iconSelectedColor;

    QWidget *m_selectionHighlight;
    void slideHighlightTo(int childIndex);
    QPushButton *findButtonByChildIndex(int childIndex) const;

    // 编辑模式：子导航顺序与拖拽
    UiDropIndicator *m_dropIndicator = nullptr;
    QPointer<QWidget> m_dragPressEntry;
    QPoint m_dragPressGlobalPos;
    bool m_suppressNextClick = false;
    QString m_currentParentId;
    QString m_currentParentText;
};

#endif // SUBNAVPANEL_H