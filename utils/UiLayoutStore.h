/**
 * @file   UiLayoutStore.h
 * @brief  界面编辑模式：左栏 / 更多页 / 顶栏 / 首页卡片与卡内小按钮 / 子导航的顺序与归属
 *
 * 这一份数据只负责“界面元素放在哪里、排在第几”，不直接操作控件；
 * 各个页面在编辑模式下把被点选的元素告诉这里，由这里改顺序并落盘，
 * 再通过 layoutChanged(scope) 通知对应页面重建。这样侧边栏、更多页、
 * 顶栏和首页可以共用一套编辑模式，而不用各自维护一份顺序。
 */
#pragma once

#include <QObject>
#include <QStringList>

class UiLayoutStore : public QObject
{
    Q_OBJECT

public:
    struct Meta
    {
        QString title;
        QString description;
        QString iconPath;
        QString color1;
        QString color2;
        bool isMoreEntry;
    };

    static UiLayoutStore *instance();

    // ── 编辑模式开关 ──
    bool isEditMode() const { return m_editMode; }
    void setEditMode(bool enabled);

    // ── 顺序（读取时自动补齐新版本新增的项，并丢掉已经不存在的项）──
    QStringList sidebarOrder() const;
    QStringList moreOrder() const;
    QStringList topbarOrder() const;
    QStringList homeCardOrder() const;
    /** key：quicklinks/java、quicklinks/bedrock、quicklinks/rust、websites */
    QStringList homeSmallOrder(const QString &key) const;

    // ── 稳定标识 ──
    static QStringList defaultSidebarOrder();
    static QStringList defaultMoreOrder();
    static QStringList defaultTopbarOrder();
    static QStringList defaultHomeCardOrder();
    static QStringList homeSmallDefaultOrder(const QString &key);

    static QString pluginEntryId(const QString &pluginId, const QString &entryId);
    static bool isSidebarBaseId(const QString &id);
    static bool isBuiltinMoreId(const QString &id);
    static bool isPluginMoreId(const QString &id);
    static bool isMoreEntryId(const QString &id);
    bool isInSidebar(const QString &id) const;
    bool isInMore(const QString &id) const;
    /** 在左栏里是否因为设置页的“显示/隐藏”开关而暂时不显示 */
    bool isSidebarItemHiddenBySettings(const QString &id) const;

    // ── 跨容器移动 ──
    bool canMoveToMore(const QString &id) const;
    bool canMoveToSidebar(const QString &id) const;
    void moveToMore(const QString &id);
    void moveToSidebar(const QString &id);

    // ── 顺序调整 ──
    void moveSidebarItem(const QString &id, int delta);
    void moveMoreItem(const QString &id, int delta);
    void moveTopbarItem(const QString &id, int delta);
    void moveHomeCard(const QString &cardType, int delta);
    void moveHomeSmallItem(const QString &key, const QString &id, int delta);

    /**
     * 拖拽排序：把 id 放到 visible 列表的 targetInsertIndex 位置。
     * targetInsertIndex 是拖拽时算出的插入位置（0..visible.size()），
     * visible 是按当前显示顺序排列的可见项；被设置隐藏的项仍留在 internal order 里。
     */
    void reorderItem(const QString &scope, const QString &key, const QString &id,
                     const QStringList &visible, int targetInsertIndex);

    /** 拖拽跨组：把更多页的项拖到左栏的 visible 列表第 targetInsertIndex 个位置 */
    void moveToSidebarAt(const QString &id, const QStringList &visible, int targetInsertIndex);
    /** 拖拽跨组：把左栏的项拖到更多页主入口列表第 targetInsertIndex 个位置 */
    void moveToMoreAt(const QString &id, const QStringList &visible, int targetInsertIndex);

    // ── 子导航栏顺序（按父项 id + 版本模式分别保存）──
    /**
     * 子导航面板刚构建时把它当前的父项、版本模式与默认项顺序登记进来。
     * 编辑条的上移/下移和拖拽落点都靠这份上下文换算。
     */
    void setSubnavContext(const QString &parentId, const QString &mode,
                          const QStringList &defaultOrder);
    /** 读取并清理子导航顺序：去掉已经不在当前分组里的项，补齐新项 */
    QStringList subnavOrder(const QString &parentId, const QString &mode,
                            const QStringList &defaultOrder) const;
    bool canMoveSubnavItem(const QString &id, int delta) const;
    void moveSubnavItem(const QString &id, int delta);

    // ── 当前选中项（集中给悬浮编辑条用）──
    const QString &selectionKind() const { return m_selectionKind; }
    const QString &selectionId() const { return m_selectionId; }
    const QString &selectionParent() const { return m_selectionParent; }
    void select(const QString &kind, const QString &id,
                const QString &parent = QString(), const QString &label = QString());
    void clearSelection();
    bool canMoveSelected(int delta) const;
    bool canMoveSelectedToOtherContainer() const;
    /** 供悬浮编辑条显示“左栏 · 首页”“首页 · 资源下载 · 模组”这样的当前上下文 */
    QString selectionLabel() const;

    // ── 隐藏/显示（只针对界面编辑里可编辑的项目，顺序位置保留）──
    QStringList hiddenItems(const QString &scopeKey) const;
    bool isItemHidden(const QString &scopeKey, const QString &id) const;
    void setItemHidden(const QString &scopeKey, const QString &id, bool hidden);
    /** 当前选中的项目是否支持隐藏（子导航的分组标题不支持） */
    bool canToggleSelectedHidden() const;
    bool isSelectedHidden() const;
    void setSelectedHidden(bool hidden);

    // ── 展示元数据（标题 / 说明 / 图标 / 卡片配色）──
    Meta metaFor(const QString &id) const;
    /** 首页小按钮所在大卡片的标题：资源下载 / 常用网站 */
    static QString homeSmallCardTitle(const QString &key);

signals:
    void editModeChanged(bool enabled);
    /** scope：sidebar / more / topbar / homeCards / homeSmall/<key> / subnav */
    void layoutChanged(const QString &scope);
    void selectionChanged();

private:
    UiLayoutStore() = default;

    static void normalizeOrders(QStringList *sidebar, QStringList *more);
    static void ensureInOrder(QStringList &target, const QStringList &defaults,
                              const QStringList &other, const QString &id);
    QStringList normalizedSidebarOrder() const;
    QStringList normalizedMoreOrder() const;
    void saveOrders(const QStringList &sidebar, const QStringList &more);

    static bool moveInList(QStringList *order, const QString &id, int delta,
                           const QStringList &visibleOrder);
    bool canMoveSidebarItem(const QString &id, int delta) const;
    bool canMoveMoreItem(const QString &id, int delta) const;
    /** 当前选中项对应的隐藏列表 key；不支持隐藏时返回空 */
    QString selectedHiddenScopeKey() const;
    static QString layoutScopeForHiddenKey(const QString &scopeKey);

    bool m_editMode = false;
    QString m_selectionKind;
    QString m_selectionId;
    QString m_selectionParent;
    QString m_selectionLabel;

    // 子导航当前上下文：父项、版本模式、该分组默认项顺序
    QString m_subnavContextParent;
    QString m_subnavContextMode;
    QStringList m_subnavContextDefaultOrder;

    // 侧边栏/更多页的顺序会被 SideBar、MorePage 多次读取，缓存一份避免反复读配置
    mutable QStringList m_sidebarCache;
    mutable QStringList m_moreCache;
    mutable bool m_sidebarCacheValid = false;
    mutable bool m_moreCacheValid = false;
};
