#include "UiLayoutStore.h"

#include <QColor>
#include <QCoreApplication>

#include <algorithm>

#include "utils/SettingsManager.h"
#include "utils/plugin/PluginManager.h"

namespace {

const char *const kSidebarOrderKey = "uiLayout/sidebarOrder";
const char *const kMoreOrderKey = "uiLayout/moreOrder";
const char *const kTopbarOrderKey = "uiLayout/topbarOrder";
const char *const kHomeCardOrderKey = "uiLayout/homeCardOrder";
const char *const kHomeSmallPrefix = "uiLayout/homeSmall/";
const char *const kSubnavPrefix = "uiLayout/subnav/";
const char *const kHiddenPrefix = "uiLayout/hidden/";

QString subnavOrderKey(const QString &parentId, const QString &mode)
{
    return QString::fromLatin1(kSubnavPrefix) + parentId + QLatin1Char('/') + mode;
}

/** 复用原页面里的翻译上下文：卡片标题/说明原本是在 MorePage、SideBar 等页面里翻译的 */
QString sideBarText(const char *text)
{
    return QCoreApplication::translate("SideBar", text);
}

QString morePageText(const char *text)
{
    return QCoreApplication::translate("MorePage", text);
}

QString topBarText(const char *text)
{
    return QCoreApplication::translate("TopBar", text);
}

QString homePageText(const char *text)
{
    return QCoreApplication::translate("HomePage", text);
}

QStringList deduped(const QStringList &list)
{
    QStringList out;
    for (const QString &item : list) {
        if (!item.isEmpty() && !out.contains(item))
            out << item;
    }
    return out;
}

/** 只留下合法项，并补齐缺失的默认项，保持用户已经排好的相对顺序 */
QStringList sanitizedAgainst(const QStringList &raw, const QStringList &defaults)
{
    QStringList out;
    for (const QString &item : raw) {
        if (defaults.contains(item) && !out.contains(item))
            out << item;
    }
    for (const QString &item : defaults) {
        if (!out.contains(item))
            out << item;
    }
    return out;
}

bool canSwapVisible(const QStringList &visible, const QString &id, int delta)
{
    const int index = visible.indexOf(id);
    if (index < 0)
        return false;
    const int target = index + delta;
    return target >= 0 && target < visible.size();
}

} // namespace

UiLayoutStore *UiLayoutStore::instance()
{
    // 故意不析构：静态 QObject 若晚于 QApplication 析构，退出时可能踩到空的应用对象。
    // 这是一个只在进程内活着的轻量单例，进程结束由系统回收即可。
    static UiLayoutStore *store = new UiLayoutStore();
    return store;
}

QString UiLayoutStore::pluginEntryId(const QString &pluginId, const QString &entryId)
{
    return QStringLiteral("more:plugin:%1:%2").arg(pluginId, entryId);
}

QStringList UiLayoutStore::defaultSidebarOrder()
{
    return {
        QStringLiteral("home"),
        QStringLiteral("resources"),
        QStringLiteral("settings"),
        QStringLiteral("ai"),
        QStringLiteral("community"),
        QStringLiteral("publish"),
        QStringLiteral("more"),
        QStringLiteral("feedback"),
    };
}

QStringList UiLayoutStore::defaultMoreOrder()
{
    return {
        QStringLiteral("more:library"),
        QStringLiteral("more:skinStation"),
        QStringLiteral("more:seedMap"),
        QStringLiteral("more:projectionEditor"),
        QStringLiteral("more:transfer"),
        QStringLiteral("more:download"),
        QStringLiteral("more:memory"),
        QStringLiteral("more:migration"),
        QStringLiteral("more:onboarding"),
    };
}

QStringList UiLayoutStore::defaultTopbarOrder()
{
    return {
        QStringLiteral("back"),
        QStringLiteral("scrollTop"),
        QStringLiteral("refresh"),
        QStringLiteral("scan"),
    };
}

QStringList UiLayoutStore::defaultHomeCardOrder()
{
    // 轮播图也是首页的大卡片，默认排在第一张
    return {
        QStringLiteral("carousel"),
        QStringLiteral("quicklinks"),
        QStringLiteral("recent"),
        QStringLiteral("friends"),
        QStringLiteral("hotthreads"),
        QStringLiteral("news"),
        QStringLiteral("websites"),
        QStringLiteral("performance"),
    };
}

QStringList UiLayoutStore::homeSmallDefaultOrder(const QString &key)
{
    if (key == QLatin1String("quicklinks/java")) {
        return {
            QStringLiteral("java:install"), QStringLiteral("java:downloadModpack"),
            QStringLiteral("java:importModpack"), QStringLiteral("java:mods"),
            QStringLiteral("java:datapacks"), QStringLiteral("java:resourcepacks"),
            QStringLiteral("java:shaders"), QStringLiteral("java:worlds"),
        };
    }
    if (key == QLatin1String("quicklinks/bedrock")) {
        return {
            QStringLiteral("bedrock:install"), QStringLiteral("bedrock:resourcepacks"),
            QStringLiteral("bedrock:textures"), QStringLiteral("bedrock:worlds"),
            QStringLiteral("bedrock:scripts"),
        };
    }
    if (key == QLatin1String("quicklinks/rust")) {
        return {
            QStringLiteral("rust:install"), QStringLiteral("rust:downloadModpack"),
            QStringLiteral("rust:importModpack"), QStringLiteral("rust:mods"),
            QStringLiteral("rust:resourcepacks"), QStringLiteral("rust:shaders"),
            QStringLiteral("rust:datapacks"),
        };
    }
    if (key == QLatin1String("websites")) {
        return {
            QStringLiteral("site:minecraft"), QStringLiteral("site:wiki"),
            QStringLiteral("site:mcmod"), QStringLiteral("site:curseforge"),
            QStringLiteral("site:modrinth"), QStringLiteral("site:klpbbs"),
            QStringLiteral("site:minebbs"), QStringLiteral("site:chunkbase"),
        };
    }
    return {};
}

bool UiLayoutStore::isSidebarBaseId(const QString &id)
{
    return defaultSidebarOrder().contains(id);
}

bool UiLayoutStore::isBuiltinMoreId(const QString &id)
{
    return defaultMoreOrder().contains(id);
}

bool UiLayoutStore::isPluginMoreId(const QString &id)
{
    return id.startsWith(QLatin1String("more:plugin:"));
}

bool UiLayoutStore::isMoreEntryId(const QString &id)
{
    return isBuiltinMoreId(id) || isPluginMoreId(id);
}

void UiLayoutStore::ensureInOrder(QStringList &target, const QStringList &defaults,
                                  const QStringList &other, const QString &id)
{
    if (target.contains(id) || other.contains(id))
        return;

    const int defaultIndex = defaults.indexOf(id);
    if (defaultIndex < 0) {
        target.append(id);
        return;
    }

    int insertAt = 0;
    for (int i = defaultIndex - 1; i >= 0; --i) {
        const int pos = target.indexOf(defaults.at(i));
        if (pos >= 0) {
            insertAt = pos + 1;
            break;
        }
    }
    if (insertAt == 0) {
        for (int i = defaultIndex + 1; i < defaults.size(); ++i) {
            const int pos = target.indexOf(defaults.at(i));
            if (pos >= 0) {
                insertAt = pos;
                break;
            }
        }
    }
    target.insert(insertAt, id);
}

void UiLayoutStore::normalizeOrders(QStringList *sidebar, QStringList *more)
{
    if (!sidebar || !more)
        return;

    const QStringList base = defaultSidebarOrder();
    const QStringList builtinMore = defaultMoreOrder();

    auto valid = [&base, &builtinMore](const QString &id) {
        return base.contains(id) || builtinMore.contains(id) || isPluginMoreId(id);
    };

    QStringList s = deduped(*sidebar);
    QStringList m = deduped(*more);

    QStringList s2;
    for (const QString &id : s) {
        if (valid(id))
            s2 << id;
    }
    QStringList m2;
    for (const QString &id : m) {
        if (valid(id))
            m2 << id;
    }
    s = s2;
    m = m2;

    // 同一个元素只允许待在一个容器里；万一旧数据两边都有，以左栏为准
    for (const QString &id : s)
        m.removeAll(id);

    // 「更多」本身必须留在左栏，否则就再也进不去更多页了
    for (const QString &id : { QStringLiteral("more") }) {
        if (m.removeAll(id) > 0)
            ensureInOrder(s, base, m, id);
    }

    // 基础左栏项一个都不能丢：不在左栏就在更多页，两个都不在就补回默认位置
    for (const QString &id : base) {
        if (!s.contains(id) && !m.contains(id))
            ensureInOrder(s, base, m, id);
    }

    // 内置的更多页入口同理，迁移到左栏的项不算丢失
    for (const QString &id : builtinMore) {
        if (!s.contains(id) && !m.contains(id))
            ensureInOrder(m, builtinMore, s, id);
    }

    // 插件入口默认显示在更多页的「插件入口」区，不写进主列表；
    // 只有被搬到左栏时才保留在 sidebar 列表里
    for (int i = m.size() - 1; i >= 0; --i) {
        if (isPluginMoreId(m.at(i)))
            m.removeAt(i);
    }

    *sidebar = s;
    *more = m;
}

QStringList UiLayoutStore::normalizedSidebarOrder() const
{
    QStringList sidebar = SettingsManager::instance()->getProperty(kSidebarOrderKey).toStringList();
    QStringList more = SettingsManager::instance()->getProperty(kMoreOrderKey).toStringList();
    normalizeOrders(&sidebar, &more);
    return sidebar;
}

QStringList UiLayoutStore::normalizedMoreOrder() const
{
    QStringList sidebar = SettingsManager::instance()->getProperty(kSidebarOrderKey).toStringList();
    QStringList more = SettingsManager::instance()->getProperty(kMoreOrderKey).toStringList();
    normalizeOrders(&sidebar, &more);
    return more;
}

QStringList UiLayoutStore::sidebarOrder() const
{
    if (!m_sidebarCacheValid) {
        m_sidebarCache = normalizedSidebarOrder();
        m_sidebarCacheValid = true;
    }
    return m_sidebarCache;
}

QStringList UiLayoutStore::moreOrder() const
{
    if (!m_moreCacheValid) {
        m_moreCache = normalizedMoreOrder();
        m_moreCacheValid = true;
    }
    return m_moreCache;
}

QStringList UiLayoutStore::topbarOrder() const
{
    const QStringList raw = SettingsManager::instance()->getProperty(kTopbarOrderKey).toStringList();
    return sanitizedAgainst(raw, defaultTopbarOrder());
}

QStringList UiLayoutStore::homeCardOrder() const
{
    const QStringList raw = SettingsManager::instance()->getProperty(kHomeCardOrderKey).toStringList();
    const QStringList defaults = defaultHomeCardOrder();
    // 老版本保存的首页顺序里还没有「轮播图」这一项：升级后把它补在最上面，
    // 而不是按默认列表补到末尾，否则一升级轮播图就跑到页底了。
    const bool hadCarousel = raw.contains(QStringLiteral("carousel"));
    QStringList order = sanitizedAgainst(raw, defaults);
    if (!hadCarousel) {
        order.removeAll(QStringLiteral("carousel"));
        order.prepend(QStringLiteral("carousel"));
    }
    return order;
}

QStringList UiLayoutStore::homeSmallOrder(const QString &key) const
{
    const QStringList defaults = homeSmallDefaultOrder(key);
    if (defaults.isEmpty())
        return {};
    const QStringList raw =
        SettingsManager::instance()->getProperty(QString::fromLatin1(kHomeSmallPrefix) + key).toStringList();
    return sanitizedAgainst(raw, defaults);
}

void UiLayoutStore::setSubnavContext(const QString &parentId, const QString &mode,
                                     const QStringList &defaultOrder)
{
    m_subnavContextParent = parentId;
    m_subnavContextMode = mode;
    m_subnavContextDefaultOrder = defaultOrder;
}

QStringList UiLayoutStore::subnavOrder(const QString &parentId, const QString &mode,
                                       const QStringList &defaultOrder) const
{
    if (parentId.isEmpty() || mode.isEmpty() || defaultOrder.isEmpty())
        return defaultOrder;
    const QStringList raw =
        SettingsManager::instance()->getProperty(subnavOrderKey(parentId, mode)).toStringList();
    return sanitizedAgainst(raw, defaultOrder);
}

void UiLayoutStore::saveOrders(const QStringList &sidebar, const QStringList &more)
{
    QStringList s = sidebar;
    QStringList m = more;
    normalizeOrders(&s, &m);
    SettingsManager *settings = SettingsManager::instance();
    settings->setProperty(kSidebarOrderKey, s);
    settings->setProperty(kMoreOrderKey, m);
    m_sidebarCache = s;
    m_moreCache = m;
    m_sidebarCacheValid = true;
    m_moreCacheValid = true;
}

bool UiLayoutStore::isInSidebar(const QString &id) const
{
    return sidebarOrder().contains(id);
}

bool UiLayoutStore::isInMore(const QString &id) const
{
    if (isPluginMoreId(id))
        return !isInSidebar(id);
    if (isSidebarBaseId(id) || isBuiltinMoreId(id))
        return moreOrder().contains(id);
    return false;
}

bool UiLayoutStore::isSidebarItemHiddenBySettings(const QString &id) const
{
    SettingsManager *settings = SettingsManager::instance();
    if (id == QLatin1String("home"))
        return !settings->isHomeButtonVisible();
    if (id == QLatin1String("resources"))
        return !settings->isResourcesButtonVisible();
    if (id == QLatin1String("settings"))
        return !settings->isSettingsButtonVisible();
    return false;
}

bool UiLayoutStore::canMoveToMore(const QString &id) const
{
    if (!isInSidebar(id))
        return false;
    // 「更多」页是剩余入口的唯一入口，不允许把它自己搬走；首页可以搬
    if (id == QLatin1String("more"))
        return false;
    return isSidebarBaseId(id) || isMoreEntryId(id);
}

bool UiLayoutStore::canMoveToSidebar(const QString &id) const
{
    if (isInSidebar(id))
        return false;
    if (isPluginMoreId(id))
        return true;
    return moreOrder().contains(id);
}

bool UiLayoutStore::moveInList(QStringList *order, const QString &id, int delta,
                               const QStringList &visibleOrder)
{
    if (!order || !canSwapVisible(visibleOrder, id, delta))
        return false;

    const QString other = visibleOrder.at(visibleOrder.indexOf(id) + delta);
    const int a = order->indexOf(id);
    const int b = order->indexOf(other);
    if (a < 0 || b < 0)
        return false;
    std::swap((*order)[a], (*order)[b]);
    return true;
}

bool UiLayoutStore::canMoveSidebarItem(const QString &id, int delta) const
{
    const QStringList order = sidebarOrder();
    QStringList visible;
    for (const QString &item : order) {
        if (!isSidebarItemHiddenBySettings(item))
            visible << item;
    }
    return canSwapVisible(visible, id, delta);
}

bool UiLayoutStore::canMoveMoreItem(const QString &id, int delta) const
{
    return canSwapVisible(moreOrder(), id, delta);
}

void UiLayoutStore::moveSidebarItem(const QString &id, int delta)
{
    QStringList order = sidebarOrder();
    QStringList visible;
    for (const QString &item : order) {
        if (!isSidebarItemHiddenBySettings(item))
            visible << item;
    }
    if (!moveInList(&order, id, delta, visible))
        return;
    saveOrders(order, moreOrder());
    emit layoutChanged(QStringLiteral("sidebar"));
}

void UiLayoutStore::moveMoreItem(const QString &id, int delta)
{
    QStringList order = moreOrder();
    if (!moveInList(&order, id, delta, order))
        return;
    saveOrders(sidebarOrder(), order);
    emit layoutChanged(QStringLiteral("more"));
}

void UiLayoutStore::moveTopbarItem(const QString &id, int delta)
{
    QStringList order = topbarOrder();
    if (!canSwapVisible(order, id, delta))
        return;
    std::swap(order[order.indexOf(id)], order[order.indexOf(id) + delta]);
    SettingsManager::instance()->setProperty(kTopbarOrderKey, order);
    emit layoutChanged(QStringLiteral("topbar"));
}

void UiLayoutStore::moveHomeCard(const QString &cardType, int delta)
{
    QStringList order = homeCardOrder();
    if (!canSwapVisible(order, cardType, delta))
        return;
    std::swap(order[order.indexOf(cardType)], order[order.indexOf(cardType) + delta]);
    SettingsManager::instance()->setProperty(kHomeCardOrderKey, order);
    emit layoutChanged(QStringLiteral("homeCards"));
}

void UiLayoutStore::moveHomeSmallItem(const QString &key, const QString &id, int delta)
{
    QStringList order = homeSmallOrder(key);
    if (!canSwapVisible(order, id, delta))
        return;
    std::swap(order[order.indexOf(id)], order[order.indexOf(id) + delta]);
    SettingsManager::instance()->setProperty(
        QString::fromLatin1(kHomeSmallPrefix) + key, order);
    emit layoutChanged(QStringLiteral("homeSmall/") + key);
}

bool UiLayoutStore::canMoveSubnavItem(const QString &id, int delta) const
{
    if (m_subnavContextParent.isEmpty() || m_subnavContextDefaultOrder.isEmpty())
        return false;
    const QStringList order = subnavOrder(m_subnavContextParent, m_subnavContextMode,
                                          m_subnavContextDefaultOrder);
    return canSwapVisible(order, id, delta);
}

void UiLayoutStore::moveSubnavItem(const QString &id, int delta)
{
    if (m_subnavContextParent.isEmpty() || m_subnavContextDefaultOrder.isEmpty())
        return;
    QStringList order = subnavOrder(m_subnavContextParent, m_subnavContextMode,
                                    m_subnavContextDefaultOrder);
    if (!canSwapVisible(order, id, delta))
        return;
    std::swap(order[order.indexOf(id)], order[order.indexOf(id) + delta]);
    SettingsManager::instance()->setProperty(
        subnavOrderKey(m_subnavContextParent, m_subnavContextMode), order);
    emit layoutChanged(QStringLiteral("subnav"));
}

void UiLayoutStore::reorderItem(const QString &scope, const QString &key,
                                const QString &id, const QStringList &visible,
                                int targetInsertIndex)
{
    if (id.isEmpty() || !visible.contains(id) || targetInsertIndex < 0)
        return;

    QStringList full;
    bool validScope = true;
    if (scope == QLatin1String("sidebar"))
        full = sidebarOrder();
    else if (scope == QLatin1String("more"))
        full = moreOrder();
    else if (scope == QLatin1String("topbar"))
        full = topbarOrder();
    else if (scope == QLatin1String("homeCard"))
        full = homeCardOrder();
    else if (scope == QLatin1String("homeSmall"))
        full = homeSmallOrder(key);
    else if (scope == QLatin1String("subnav")) {
        if (m_subnavContextParent.isEmpty() || m_subnavContextDefaultOrder.isEmpty())
            validScope = false;
        else
            full = subnavOrder(m_subnavContextParent, m_subnavContextMode,
                               m_subnavContextDefaultOrder);
    }
    else
        validScope = false;

    if (!validScope || !full.contains(id))
        return;

    const int currentVisible = visible.indexOf(id);
    if (targetInsertIndex > currentVisible)
        --targetInsertIndex;

    QStringList visibleWithout = visible;
    visibleWithout.removeAll(id);
    const int oldIndex = full.indexOf(id);
    full.removeAt(oldIndex);

    if (targetInsertIndex < 0)
        targetInsertIndex = 0;
    if (targetInsertIndex > visibleWithout.size())
        targetInsertIndex = visibleWithout.size();

    int insertAt = full.size();
    if (!visibleWithout.isEmpty()) {
        if (targetInsertIndex < visibleWithout.size()) {
            const int beforePos = full.indexOf(visibleWithout.at(targetInsertIndex));
            if (beforePos >= 0)
                insertAt = beforePos;
        } else {
            const int lastPos = full.indexOf(visibleWithout.last());
            if (lastPos >= 0)
                insertAt = lastPos + 1;
        }
    } else {
        insertAt = qBound(0, oldIndex, full.size());
    }
    full.insert(insertAt, id);

    if (scope == QLatin1String("sidebar")) {
        saveOrders(full, moreOrder());
        emit layoutChanged(QStringLiteral("sidebar"));
    } else if (scope == QLatin1String("more")) {
        saveOrders(sidebarOrder(), full);
        emit layoutChanged(QStringLiteral("more"));
    } else if (scope == QLatin1String("topbar")) {
        SettingsManager::instance()->setProperty(kTopbarOrderKey, full);
        emit layoutChanged(QStringLiteral("topbar"));
    } else if (scope == QLatin1String("homeCard")) {
        SettingsManager::instance()->setProperty(kHomeCardOrderKey, full);
        emit layoutChanged(QStringLiteral("homeCards"));
    } else if (scope == QLatin1String("homeSmall")) {
        SettingsManager::instance()->setProperty(
            QString::fromLatin1(kHomeSmallPrefix) + key, full);
        emit layoutChanged(QStringLiteral("homeSmall/") + key);
    } else if (scope == QLatin1String("subnav")) {
        SettingsManager::instance()->setProperty(
            subnavOrderKey(m_subnavContextParent, m_subnavContextMode), full);
        emit layoutChanged(QStringLiteral("subnav"));
    }
}

void UiLayoutStore::moveToSidebarAt(const QString &id, const QStringList &visible,
                                    int targetInsertIndex)
{
    if (id.isEmpty() || targetInsertIndex < 0 || !canMoveToSidebar(id))
        return;

    QStringList sidebar = sidebarOrder();
    QStringList more = moreOrder();
    more.removeAll(id);
    sidebar.removeAll(id);
    if (targetInsertIndex > visible.size())
        targetInsertIndex = visible.size();

    int insertAt = sidebar.size();
    if (!visible.isEmpty()) {
        if (targetInsertIndex < visible.size()) {
            const int pos = sidebar.indexOf(visible.at(targetInsertIndex));
            if (pos >= 0)
                insertAt = pos;
        } else {
            const int pos = sidebar.indexOf(visible.last());
            if (pos >= 0)
                insertAt = pos + 1;
        }
    }
    sidebar.insert(insertAt, id);

    saveOrders(sidebar, more);
    clearSelection();
    emit layoutChanged(QStringLiteral("sidebar"));
    emit layoutChanged(QStringLiteral("more"));
}

void UiLayoutStore::moveToMoreAt(const QString &id, const QStringList &visible,
                                 int targetInsertIndex)
{
    if (id.isEmpty() || targetInsertIndex < 0 || !canMoveToMore(id))
        return;

    // 插件入口搬回更多页时回到「插件入口」区，不进入主入口列表，目标落点无意义
    if (isPluginMoreId(id)) {
        moveToMore(id);
        return;
    }

    QStringList sidebar = sidebarOrder();
    QStringList more = moreOrder();
    sidebar.removeAll(id);
    more.removeAll(id);
    if (targetInsertIndex > visible.size())
        targetInsertIndex = visible.size();

    int insertAt = more.size();
    if (!visible.isEmpty()) {
        if (targetInsertIndex < visible.size()) {
            const int pos = more.indexOf(visible.at(targetInsertIndex));
            if (pos >= 0)
                insertAt = pos;
        } else {
            const int pos = more.indexOf(visible.last());
            if (pos >= 0)
                insertAt = pos + 1;
        }
    }
    more.insert(insertAt, id);

    saveOrders(sidebar, more);
    clearSelection();
    emit layoutChanged(QStringLiteral("sidebar"));
    emit layoutChanged(QStringLiteral("more"));
}

void UiLayoutStore::moveToMore(const QString &id)
{
    if (!canMoveToMore(id))
        return;

    QStringList sidebar = sidebarOrder();
    QStringList more = moreOrder();
    sidebar.removeAll(id);

    // 插件入口搬回更多页时回到「插件入口」区，不进入内置入口主列表
    if (!isPluginMoreId(id)) {
        more.removeAll(id);
        more.append(id);
    }

    saveOrders(sidebar, more);
    clearSelection();
    emit layoutChanged(QStringLiteral("sidebar"));
    emit layoutChanged(QStringLiteral("more"));
}

void UiLayoutStore::moveToSidebar(const QString &id)
{
    if (!canMoveToSidebar(id))
        return;

    QStringList sidebar = sidebarOrder();
    QStringList more = moreOrder();
    more.removeAll(id);
    sidebar.removeAll(id);
    sidebar.append(id);

    saveOrders(sidebar, more);
    clearSelection();
    emit layoutChanged(QStringLiteral("sidebar"));
    emit layoutChanged(QStringLiteral("more"));
}

void UiLayoutStore::setEditMode(bool enabled)
{
    if (m_editMode == enabled)
        return;
    m_editMode = enabled;
    if (!enabled)
        clearSelection();
    emit editModeChanged(enabled);
}

void UiLayoutStore::select(const QString &kind, const QString &id,
                           const QString &parent, const QString &label)
{
    if (m_selectionKind == kind && m_selectionId == id
        && m_selectionParent == parent && m_selectionLabel == label)
        return;
    m_selectionKind = kind;
    m_selectionId = id;
    m_selectionParent = parent;
    m_selectionLabel = label;
    emit selectionChanged();
}

void UiLayoutStore::clearSelection()
{
    if (m_selectionKind.isEmpty() && m_selectionId.isEmpty()
        && m_selectionParent.isEmpty() && m_selectionLabel.isEmpty())
        return;
    m_selectionKind.clear();
    m_selectionId.clear();
    m_selectionParent.clear();
    m_selectionLabel.clear();
    emit selectionChanged();
}

bool UiLayoutStore::canMoveSelected(int delta) const
{
    if (m_selectionKind == QLatin1String("sidebar"))
        return canMoveSidebarItem(m_selectionId, delta);
    if (m_selectionKind == QLatin1String("more"))
        return canMoveMoreItem(m_selectionId, delta);
    if (m_selectionKind == QLatin1String("topbar")) {
        const QStringList order = topbarOrder();
        return canSwapVisible(order, m_selectionId, delta);
    }
    if (m_selectionKind == QLatin1String("homeCard")) {
        const QStringList order = homeCardOrder();
        return canSwapVisible(order, m_selectionId, delta);
    }
    if (m_selectionKind == QLatin1String("homeSmall")) {
        const QStringList order = homeSmallOrder(m_selectionParent);
        return canSwapVisible(order, m_selectionId, delta);
    }
    if (m_selectionKind == QLatin1String("subnav"))
        return canMoveSubnavItem(m_selectionId, delta);
    return false;
}

bool UiLayoutStore::canMoveSelectedToOtherContainer() const
{
    if (m_selectionKind == QLatin1String("sidebar"))
        return canMoveToMore(m_selectionId);
    if (m_selectionKind == QLatin1String("more"))
        return canMoveToSidebar(m_selectionId);
    return false;
}

QString UiLayoutStore::selectionLabel() const
{
    if (m_selectionKind.isEmpty())
        return QString();
    if (!m_selectionLabel.isEmpty())
        return m_selectionLabel;

    QString title = metaFor(m_selectionId).title;
    if (title.isEmpty())
        title = m_selectionId;

    if (m_selectionKind == QLatin1String("sidebar"))
        return tr("左栏 · %1").arg(title);
    if (m_selectionKind == QLatin1String("more")) {
        if (isPluginMoreId(m_selectionId))
            return tr("插件入口 · %1").arg(title);
        return tr("更多页 · %1").arg(title);
    }
    if (m_selectionKind == QLatin1String("topbar"))
        return tr("顶栏 · %1").arg(title);
    if (m_selectionKind == QLatin1String("homeCard"))
        return tr("首页 · %1").arg(title);
    if (m_selectionKind == QLatin1String("homeSmall"))
        return tr("首页 · %1 · %2").arg(homeSmallCardTitle(m_selectionParent), title);
    return title;
}

QStringList UiLayoutStore::hiddenItems(const QString &scopeKey) const
{
    if (scopeKey.isEmpty())
        return {};
    const QStringList raw =
        SettingsManager::instance()->getProperty(QString::fromLatin1(kHiddenPrefix) + scopeKey)
            .toStringList();
    return deduped(raw);
}

bool UiLayoutStore::isItemHidden(const QString &scopeKey, const QString &id) const
{
    if (scopeKey.isEmpty() || id.isEmpty())
        return false;
    return hiddenItems(scopeKey).contains(id);
}

void UiLayoutStore::setItemHidden(const QString &scopeKey, const QString &id, bool hidden)
{
    if (scopeKey.isEmpty() || id.isEmpty())
        return;
    QStringList list = hiddenItems(scopeKey);
    const bool contains = list.contains(id);
    if (hidden) {
        if (contains)
            return;
        list.append(id);
    } else {
        if (!contains)
            return;
        list.removeAll(id);
    }
    SettingsManager::instance()->setProperty(
        QString::fromLatin1(kHiddenPrefix) + scopeKey, list);
    emit layoutChanged(layoutScopeForHiddenKey(scopeKey));
}

QString UiLayoutStore::selectedHiddenScopeKey() const
{
    if (m_selectionKind == QLatin1String("sidebar"))
        return QStringLiteral("sidebar");
    if (m_selectionKind == QLatin1String("more"))
        return QStringLiteral("more");
    if (m_selectionKind == QLatin1String("topbar"))
        return QStringLiteral("topbar");
    if (m_selectionKind == QLatin1String("homeCard"))
        return QStringLiteral("homeCard");
    if (m_selectionKind == QLatin1String("homeSmall")) {
        if (m_selectionParent.isEmpty())
            return QString();
        return QStringLiteral("homeSmall/") + m_selectionParent;
    }
    if (m_selectionKind == QLatin1String("subnav")) {
        if (m_selectionId.startsWith(QLatin1String("section:"))
            || m_selectionParent.isEmpty() || m_subnavContextMode.isEmpty())
            return QString();
        return QStringLiteral("subnav/") + m_selectionParent + QLatin1Char('/')
               + m_subnavContextMode;
    }
    return QString();
}

QString UiLayoutStore::layoutScopeForHiddenKey(const QString &scopeKey)
{
    if (scopeKey == QLatin1String("sidebar") || scopeKey == QLatin1String("more")
        || scopeKey == QLatin1String("topbar"))
        return scopeKey;
    if (scopeKey == QLatin1String("homeCard"))
        return QStringLiteral("homeCards");
    if (scopeKey.startsWith(QLatin1String("homeSmall/")))
        return scopeKey;
    if (scopeKey.startsWith(QLatin1String("subnav/")))
        return QStringLiteral("subnav");
    return scopeKey;
}

bool UiLayoutStore::canToggleSelectedHidden() const
{
    if (m_selectionKind.isEmpty() || m_selectionId.isEmpty())
        return false;
    if (m_selectionKind == QLatin1String("subnav")
        && m_selectionId.startsWith(QLatin1String("section:")))
        return false;
    return !selectedHiddenScopeKey().isEmpty();
}

bool UiLayoutStore::isSelectedHidden() const
{
    const QString scopeKey = selectedHiddenScopeKey();
    return !scopeKey.isEmpty() && isItemHidden(scopeKey, m_selectionId);
}

void UiLayoutStore::setSelectedHidden(bool hidden)
{
    if (!canToggleSelectedHidden())
        return;
    setItemHidden(selectedHiddenScopeKey(), m_selectionId, hidden);
}

UiLayoutStore::Meta UiLayoutStore::metaFor(const QString &id) const
{
    Meta meta;
    meta.isMoreEntry = false;

    // 左栏基础入口
    if (id == QLatin1String("home")) {
        meta = { sideBarText("首页"), tr("回到首页"), QStringLiteral(":/Images/Icons/nav_home.svg"),
                 QStringLiteral("#10B981"), QStringLiteral("#047857"), false };
    } else if (id == QLatin1String("resources")) {
        meta = { sideBarText("资源"), tr("安装实例、下载整合包和各种资源"),
                 QStringLiteral(":/Images/Icons/nav_resources.svg"),
                 QStringLiteral("#10B981"), QStringLiteral("#047857"), false };
    } else if (id == QLatin1String("settings")) {
        meta = { sideBarText("设置"), tr("启动器、游戏、AI 等各项设置"),
                 QStringLiteral(":/Images/Icons/nav_settings.svg"),
                 QStringLiteral("#64748B"), QStringLiteral("#334155"), false };
    } else if (id == QLatin1String("ai")) {
        meta = { sideBarText("AI 助手"), tr("问问题、写代码、查资料"),
                 QStringLiteral(":/Images/Icons/nav_ai.svg"),
                 QStringLiteral("#8B5CF6"), QStringLiteral("#6D28D9"), false };
    } else if (id == QLatin1String("community")) {
        meta = { sideBarText("社区"), tr("方块盒子论坛与联机大厅"),
                 QStringLiteral(":/Images/Icons/nav_forum.svg"),
                 QStringLiteral("#0EA5E9"), QStringLiteral("#0369A1"), false };
    } else if (id == QLatin1String("publish")) {
        meta = { sideBarText("发布"), tr("发布资源和帖子"), QStringLiteral(":/Images/Icons/nav_publish.svg"),
                 QStringLiteral("#F59E0B"), QStringLiteral("#B45309"), false };
    } else if (id == QLatin1String("more")) {
        meta = { sideBarText("更多"), tr("更多功能入口"), QStringLiteral(":/Images/Icons/grid.svg"),
                 QStringLiteral("#6366F1"), QStringLiteral("#4338CA"), false };
    } else if (id == QLatin1String("feedback")) {
        meta = { sideBarText("反馈"), tr("反馈问题与查看大家的反馈"),
                 QStringLiteral(":/Images/Icons/feedback.svg"),
                 QStringLiteral("#F43F5E"), QStringLiteral("#BE123C"), false };
    }
    // 更多页内置入口
    else if (id == QLatin1String("more:library")) {
        meta = { morePageText("方块图书馆"), morePageText("使用教程、插件开发、开放平台 API 与 MCP 文档"),
                 QStringLiteral(":/Images/Icons/nav_library.svg"),
                 QStringLiteral("#0EA5E9"), QStringLiteral("#0369A1"), true };
    } else if (id == QLatin1String("more:skinStation")) {
        meta = { morePageText("方块皮肤站"), morePageText("衣柜、皮肤库与 3D 预览，换皮肤不用开网页"),
                 QStringLiteral(":/Images/Icons/nav_skins.svg"),
                 QStringLiteral("#8B5CF6"), QStringLiteral("#6D28D9"), true };
    } else if (id == QLatin1String("more:seedMap")) {
        meta = { morePageText("种子地图"), morePageText("填个种子就能看群系和地形，不用先有存档"),
                 QStringLiteral(":/Images/Icons/map.svg"),
                 QStringLiteral("#10B981"), QStringLiteral("#047857"), true };
    } else if (id == QLatin1String("more:projectionEditor")) {
        meta = { morePageText("投影编辑器"), morePageText("选一个投影文件，改元数据、转版本、拆方块"),
                 QStringLiteral(":/Images/Icons/brush.svg"),
                 QStringLiteral("#F59E0B"), QStringLiteral("#B45309"), true };
    } else if (id == QLatin1String("more:transfer")) {
        meta = { morePageText("文件传输"), morePageText("同一局域网直接互传，不在一个网络就组网后再传"),
                 QStringLiteral(":/Images/Icons/share.svg"),
                 QStringLiteral("#F43F5E"), QStringLiteral("#BE123C"), true };
    } else if (id == QLatin1String("more:download")) {
        meta = { morePageText("多线程下载"), morePageText("一条直链拆成几段同时下，大文件能快不少，还能暂停继续"),
                 QStringLiteral(":/Images/Icons/download.svg"),
                 QStringLiteral("#3B82F6"), QStringLiteral("#1D4ED8"), true };
    } else if (id == QLatin1String("more:memory")) {
        meta = { morePageText("内存优化"), morePageText("看清内存被谁占着，点一下把闲置的还给系统"),
                 QStringLiteral(":/Images/Icons/memory.svg"),
                 QStringLiteral("#06B6D4"), QStringLiteral("#0E7490"), true };
    } else if (id == QLatin1String("more:migration")) {
        meta = { morePageText("迁移向导"), morePageText("从 PCL / HMCL / BakaXL 搬实例，能只挑目录、账户和 Java"),
                 QStringLiteral(":/Images/Icons/nav_import.svg"),
                 QStringLiteral("#0EA5E9"), QStringLiteral("#0369A1"), true };
    } else if (id == QLatin1String("more:onboarding")) {
        meta = { morePageText("新手引导"), morePageText("第一次用启动器？从装 Java 到进游戏重新走一遍"),
                 QStringLiteral(":/Images/Icons/tip.svg"),
                 QStringLiteral("#14B8A6"), QStringLiteral("#0F766E"), true };
    }
    // 顶栏功能按钮
    else if (id == QLatin1String("back")) {
        meta.title = topBarText("返回上级");
    } else if (id == QLatin1String("scrollTop")) {
        meta.title = topBarText("回到顶部");
    } else if (id == QLatin1String("refresh")) {
        meta.title = topBarText("刷新页面");
    } else if (id == QLatin1String("scan")) {
        meta.title = topBarText("扫描");
    }
    // 首页大卡片
    else if (id == QLatin1String("carousel")) {
        meta.title = QCoreApplication::translate("ForumComposerPage", "轮播图");
    } else if (id == QLatin1String("quicklinks")) {
        meta.title = homePageText("资源下载");
    } else if (id == QLatin1String("recent")) {
        meta.title = homePageText("最近游玩");
    } else if (id == QLatin1String("friends")) {
        meta.title = homePageText("好友");
    } else if (id == QLatin1String("hotthreads")) {
        meta.title = homePageText("热门帖");
    } else if (id == QLatin1String("news")) {
        meta.title = homePageText("官方新闻");
    } else if (id == QLatin1String("websites")) {
        meta.title = homePageText("常用网站");
    } else if (id == QLatin1String("performance")) {
        meta.title = homePageText("性能监控");
    } else if (id == QLatin1String("instances")) {
        meta.title = homePageText("我的实例");
    }
    // 首页「资源下载」里的小按钮（按版本区分，标题随版本不同）
    else if (id.endsWith(QLatin1String(":install"))) {
        meta.title = homePageText("安装新实例");
    } else if (id.endsWith(QLatin1String(":downloadModpack"))) {
        meta.title = homePageText("下载整合包");
    } else if (id.endsWith(QLatin1String(":importModpack"))) {
        meta.title = homePageText("导入整合包");
    } else if (id.endsWith(QLatin1String(":mods"))) {
        meta.title = homePageText("模组");
    } else if (id.endsWith(QLatin1String(":datapacks"))) {
        meta.title = homePageText("数据包");
    } else if (id.endsWith(QLatin1String(":resourcepacks"))) {
        meta.title = homePageText("资源包");
    } else if (id.endsWith(QLatin1String(":shaders"))) {
        meta.title = homePageText("光影包");
    } else if (id.endsWith(QLatin1String(":textures"))) {
        meta.title = homePageText("材质包");
    } else if (id.endsWith(QLatin1String(":scripts"))) {
        meta.title = homePageText("脚本");
    } else if (id.endsWith(QLatin1String(":worlds"))) {
        meta.title = id.startsWith(QLatin1String("bedrock:")) ? homePageText("地图")
                                                             : homePageText("世界");
    }
    // 首页「常用网站」里的小按钮
    else if (id == QLatin1String("site:minecraft")) {
        meta.title = homePageText("Minecraft官网");
    } else if (id == QLatin1String("site:wiki")) {
        meta.title = QStringLiteral("Minecraft Wiki");
    } else if (id == QLatin1String("site:mcmod")) {
        meta.title = homePageText("MC百科");
    } else if (id == QLatin1String("site:curseforge")) {
        meta.title = QStringLiteral("CurseForge");
    } else if (id == QLatin1String("site:modrinth")) {
        meta.title = QStringLiteral("Modrinth");
    } else if (id == QLatin1String("site:klpbbs")) {
        meta.title = homePageText("苦力怕论坛");
    } else if (id == QLatin1String("site:minebbs")) {
        meta.title = QStringLiteral("MineBBS");
    } else if (id == QLatin1String("site:chunkbase")) {
        meta.title = QStringLiteral("Chunkbase");
    }

    // 插件入口：标题/说明/卡片配色都来自插件清单
    if (isPluginMoreId(id)) {
        const QString rest = id.mid(QStringLiteral("more:plugin:").size());
        const int sep = rest.indexOf(QLatin1Char(':'));
        if (sep > 0) {
            const QString pluginId = rest.left(sep);
            const QString entryId = rest.mid(sep + 1);
            PluginManager *pm = PluginManager::instance();
            const QList<PluginPageEntry> entries = pm->enabledMoreEntries();
            for (const PluginPageEntry &entry : entries) {
                if (entry.pluginId != pluginId || entry.id != entryId)
                    continue;
                const PluginInfo info = pm->pluginById(pluginId);
                meta.title = entry.title;
                meta.description = entry.description.isEmpty()
                                       ? morePageText("由插件「%1」提供").arg(info.name)
                                       : entry.description;
                meta.iconPath = pm->pluginEntryIconPath(info, entry);
                if (meta.iconPath.isEmpty())
                    meta.iconPath = QStringLiteral(":/Images/Icons/nav_plugin.svg");
                QColor color(entry.color);
                if (!color.isValid())
                    color = QColor(QStringLiteral("#6366F1"));
                meta.color1 = color.name();
                meta.color2 = color.darker(130).name();
                meta.isMoreEntry = true;
                break;
            }
        }
    }

    return meta;
}

QString UiLayoutStore::homeSmallCardTitle(const QString &key)
{
    if (key.startsWith(QLatin1String("quicklinks")))
        return homePageText("资源下载");
    if (key == QLatin1String("websites"))
        return homePageText("常用网站");
    return key;
}
