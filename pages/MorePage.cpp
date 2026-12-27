/**
 * @file   MorePage.cpp
 * @brief  更多功能页实现：图书馆 / 皮肤站 / 种子地图 / 投影编辑器 / 文件传输 / 多线程下载 / 内存优化 / 迁移向导 / 新手引导
 * @author BlockBox Team
 * @date   2026-11-26
 *
 * 除内置入口外，还会把已启用插件声明的「更多页入口」（manifest.ui.moreEntries）
 * 追加在下方「插件入口」区：卡片标题/说明/配色/图标都来自插件清单，
 * 点卡片后由主窗口按入口类型（url / script）执行。
 */

#include "MorePage.h"

#include <QApplication>
#include <QColor>
#include <QDrag>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QLabel>
#include <QLayoutItem>
#include <QMouseEvent>
#include <QMimeData>
#include <QScrollArea>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>

#include "components/ForumKit.h"
#include "components/MigrationWizardDialog.h"
#include "components/OutlinedLabel.h"
#include "components/PublishKit.h"
#include "layouts/FlowLayout.h"
#include "utils/UiDragDrop.h"
#include "utils/UiLayoutStore.h"
#include "utils/plugin/PluginManager.h"

namespace {

/** 插件入口卡片默认渐变配色（插件没写 color 时使用） */
const QColor kDefaultEntryColor1 = QColor(QStringLiteral("#6366F1"));
const QColor kDefaultEntryColor2 = QColor(QStringLiteral("#4338CA"));

/** 插件没提供图标时的兜底图标 */
const char *const kFallbackEntryIcon = ":/Images/Icons/nav_plugin.svg";

void clearFlow(FlowLayout *flow)
{
    if (!flow)
        return;
    while (flow->count() > 0) {
        QLayoutItem *item = flow->takeAt(0);
        if (!item)
            continue;
        if (QWidget *w = item->widget()) {
            flow->removeWidget(w);
            delete w;
        }
        delete item;
    }
}

} // namespace

MorePage::MorePage(QWidget *parent)
    : QWidget(parent)
{
    buildUi();

    UiLayoutStore *store = UiLayoutStore::instance();
    connect(store, &UiLayoutStore::layoutChanged, this, [this](const QString &scope) {
        if (scope == QLatin1String("more") || scope == QLatin1String("sidebar")) {
            rebuildEntryCards();
            rebuildPluginCards();
        }
    });
    connect(store, &UiLayoutStore::selectionChanged, this, &MorePage::applyEditHighlights);
    connect(store, &UiLayoutStore::editModeChanged, this, [this](bool enabled) {
        rebuildEntryCards();
        rebuildPluginCards();
        if (m_entryCardsHost)
            m_entryCardsHost->setAcceptDrops(enabled);
        if (!enabled) {
            m_dragPressCard = nullptr;
            if (m_dropIndicator)
                m_dropIndicator->hideLine();
        }
    });

    // 更多页是懒创建的：如果它第一次创建时编辑模式已经打开，也要直接允许拖放
    if (m_entryCardsHost)
        m_entryCardsHost->setAcceptDrops(store->isEditMode());
}

void MorePage::buildUi()
{
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setStyleSheet(QStringLiteral("QScrollArea{background:transparent;}"));

    auto *content = new QWidget(scroll);
    content->setAttribute(Qt::WA_StyledBackground, false);
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 18, 28, 28);
    layout->setSpacing(10);

    auto *pageTitle = new OutlinedLabel(tr("更多功能"), content);
    pageTitle->setObjectName(QStringLiteral("resourcesPageTitle"));
    layout->addWidget(pageTitle);

    auto *subtitle = new QLabel(tr("侧边栏一列放不下的功能都收在这里，点卡片直接进"), content);
    subtitle->setObjectName(QStringLiteral("resourcesPageSubtitle"));
    layout->addWidget(subtitle);

    layout->addSpacing(10);
    layout->addWidget(PublishKit::makeSectionTitle(content, tr("全部入口")));

    m_entryCardsHost = new QWidget(content);
    m_entryCardsHost->setAttribute(Qt::WA_StyledBackground, false);
    m_entryCardsHost->setAcceptDrops(false);
    m_entryCardsHost->installEventFilter(this);
    m_entryFlow = new FlowLayout(m_entryCardsHost, 0, 12, 12);
    layout->addWidget(m_entryCardsHost);
    rebuildEntryCards();

    // ── 插件入口：只在有插件提供入口时出现（默认隐藏） ──
    m_pluginSection = new QWidget(content);
    m_pluginSection->setAttribute(Qt::WA_StyledBackground, false);
    auto *pluginSectionLayout = new QVBoxLayout(m_pluginSection);
    pluginSectionLayout->setContentsMargins(0, 6, 0, 0);
    pluginSectionLayout->setSpacing(10);
    pluginSectionLayout->addWidget(
        PublishKit::makeSectionTitle(m_pluginSection, tr("插件入口")));

    m_pluginCardsHost = new QWidget(m_pluginSection);
    m_pluginCardsHost->setAttribute(Qt::WA_StyledBackground, false);
    m_pluginFlow = new FlowLayout(m_pluginCardsHost, 0, 12, 12);
    pluginSectionLayout->addWidget(m_pluginCardsHost);

    m_pluginSection->setVisible(false);
    layout->addWidget(m_pluginSection);

    layout->addStretch(1);

    auto *hint = new QLabel(
        tr("没找到想要的功能？可以在「反馈」里告诉我们，"
           "或者到「社区」搜一搜别的玩家是怎么玩的。"),
        content);
    hint->setObjectName(QStringLiteral("forumMuted"));
    hint->setWordWrap(true);
    layout->addWidget(hint);

    scroll->setWidget(content);
    outer->addWidget(scroll);
}

void MorePage::rebuildEntryCards()
{
    if (!m_entryFlow || !m_entryCardsHost)
        return;

    clearFlow(m_entryFlow);

    UiLayoutStore *store = UiLayoutStore::instance();
    const bool editMode = store->isEditMode();
    for (const QString &id : store->moreOrder()) {
        const UiLayoutStore::Meta meta = store->metaFor(id);
        if (meta.title.isEmpty())
            continue;
        const bool userHidden = store->isItemHidden(QStringLiteral("more"), id);
        if (userHidden && !editMode)
            continue;

        QColor color1(meta.color1);
        QColor color2(meta.color2);
        if (!color1.isValid())
            color1 = kDefaultEntryColor1;
        if (!color2.isValid())
            color2 = color1.darker(130);
        QString iconPath = meta.iconPath;
        if (iconPath.isEmpty())
            iconPath = QString::fromLatin1(kFallbackEntryIcon);

        auto *card = PublishKit::makeChoiceCard(
            m_entryCardsHost, meta.title, meta.description, color1, color2, iconPath, 340, 126);
        card->setProperty("uiEditId", id);
        card->setProperty("editHidden", userHidden && editMode);
        card->installEventFilter(this);
        const QString cardId = id;
        card->onClick = [this, cardId]() {
            UiLayoutStore *layoutStore = UiLayoutStore::instance();
            if (layoutStore->isEditMode()) {
                layoutStore->select(QStringLiteral("more"), cardId);
                return;
            }
            if (cardId == QLatin1String("more:migration"))
                runMigrationEntry();
            else
                emit entryRequested(cardId);
        };
        m_entryFlow->addWidget(card);
    }

    applyEditHighlights();
}

void MorePage::runMigrationEntry()
{
    MigrationWizardDialog dialog(window());
    dialog.exec();
    emit migrationFinished(dialog.wantsOpenInstances());
}

void MorePage::setPluginEntries(const QList<PluginPageEntry> &entries)
{
    m_pluginEntries = entries;
    rebuildPluginCards();
}

void MorePage::rebuildPluginCards()
{
    if (!m_pluginFlow || !m_pluginSection)
        return;

    clearFlow(m_pluginFlow);

    UiLayoutStore *store = UiLayoutStore::instance();
    PluginManager *pm = PluginManager::instance();
    const bool editMode = store->isEditMode();
    int visibleCount = 0;

    for (const PluginPageEntry &entry : m_pluginEntries) {
        const QString cardId = UiLayoutStore::pluginEntryId(entry.pluginId, entry.id);
        // 被搬到左栏的插件入口不再在这里重复显示
        if (store->isInSidebar(cardId))
            continue;
        const bool userHidden = store->isItemHidden(QStringLiteral("more"), cardId);
        if (userHidden && !editMode)
            continue;

        const PluginInfo info = pm->pluginById(entry.pluginId);

        QColor color1 = kDefaultEntryColor1;
        QColor color2 = kDefaultEntryColor2;
        const QColor custom(entry.color);
        if (custom.isValid()) {
            color1 = custom;
            color2 = custom.darker(130);
        }

        QString iconPath = pm->pluginEntryIconPath(info, entry);
        if (iconPath.isEmpty())
            iconPath = QString::fromLatin1(kFallbackEntryIcon);

        const QString desc = entry.description.isEmpty()
                                 ? tr("由插件「%1」提供").arg(info.name)
                                 : entry.description;

        auto *card = PublishKit::makeChoiceCard(
            m_pluginCardsHost, entry.title, desc, color1, color2, iconPath, 340, 126);
        card->setProperty("uiEditId", cardId);
        card->setProperty("editHidden", userHidden && editMode);
        const QString pluginId = entry.pluginId;
        const QString entryId = entry.id;
        card->onClick = [this, pluginId, entryId, cardId]() {
            UiLayoutStore *layoutStore = UiLayoutStore::instance();
            if (layoutStore->isEditMode()) {
                layoutStore->select(QStringLiteral("more"), cardId);
                return;
            }
            emit pluginEntryRequested(pluginId, entryId);
        };
        m_pluginFlow->addWidget(card);
        ++visibleCount;
    }

    m_pluginSection->setVisible(visibleCount > 0);
    applyEditHighlights();
}

void MorePage::applyEditHighlights()
{
    UiLayoutStore *store = UiLayoutStore::instance();
    const bool editing = store->isEditMode()
                         && store->selectionKind() == QLatin1String("more");
    const QString selected = editing ? store->selectionId() : QString();

    auto applyToFlow = [this, editing, &selected](FlowLayout *flow) {
        if (!flow)
            return;
        for (int i = 0; i < flow->count(); ++i) {
            QLayoutItem *item = flow->itemAt(i);
            QWidget *w = item ? item->widget() : nullptr;
            if (!w)
                continue;
            const bool on = editing && w->property("uiEditId").toString() == selected;
            if (w->property("editSelected").toBool() == on)
                continue;
            w->setProperty("editSelected", on);
            w->style()->unpolish(w);
            w->style()->polish(w);
        }
    };

    applyToFlow(m_entryFlow);
    applyToFlow(m_pluginFlow);
}

bool MorePage::eventFilter(QObject *watched, QEvent *event)
{
    UiLayoutStore *store = UiLayoutStore::instance();

    if (event->type() == QEvent::MouseButtonRelease && m_dragPressCard
        && watched == m_dragPressCard)
    {
        m_dragPressCard = nullptr;
    }

    if (store->isEditMode())
    {
        QWidget *card = qobject_cast<QWidget *>(watched);
        if (card && card->parentWidget() == m_entryCardsHost
            && card->property("uiEditId").isValid())
        {
            if (event->type() == QEvent::MouseButtonPress)
            {
                auto *mouse = static_cast<QMouseEvent *>(event);
                if (mouse->button() == Qt::LeftButton)
                {
                    m_dragPressCard = card;
                    m_dragPressPos = mouse->globalPosition().toPoint();
                }
            }
            else if (event->type() == QEvent::MouseMove && m_dragPressCard == card)
            {
                auto *mouse = static_cast<QMouseEvent *>(event);
                if (mouse->buttons() & Qt::LeftButton)
                {
                    const QPoint delta = mouse->globalPosition().toPoint() - m_dragPressPos;
                    if (delta.manhattanLength() >= QApplication::startDragDistance())
                    {
                        const QString id = card->property("uiEditId").toString();
                        if (id.isEmpty())
                            return false;
                        const QPoint hotSpot = card->mapFromGlobal(m_dragPressPos);
                        m_dragPressCard = nullptr;
                        store->select(QStringLiteral("more"), id);
                        UiDragDrop::startDrag(card, QStringLiteral("more"), id,
                                              QString(), hotSpot);
                        return true;
                    }
                }
            }
        }

        if (watched == m_entryCardsHost
            && (event->type() == QEvent::DragEnter
                || event->type() == QEvent::DragMove
                || event->type() == QEvent::DragLeave
                || event->type() == QEvent::Drop))
        {
            return handleCardsDrop(event);
        }
    }

    return QWidget::eventFilter(watched, event);
}

bool MorePage::handleCardsDrop(QEvent *event)
{
    if (event->type() == QEvent::DragLeave)
    {
        if (m_dropIndicator)
            m_dropIndicator->hideLine();
        event->ignore();
        return true;
    }

    const QMimeData *mime = nullptr;
    QPoint pos;
    if (event->type() == QEvent::Drop)
    {
        auto *drop = static_cast<QDropEvent *>(event);
        mime = drop->mimeData();
        pos = drop->position().toPoint();
    }
    else
    {
        auto *move = static_cast<QDragMoveEvent *>(event);
        mime = move->mimeData();
        pos = move->position().toPoint();
    }

    UiDragDrop::Payload payload;
    if (!UiDragDrop::parseMimeData(mime, &payload)
        || (payload.kind != QLatin1String("more")
            && payload.kind != QLatin1String("sidebar")))
    {
        if (m_dropIndicator)
            m_dropIndicator->hideLine();
        return false;
    }

    // 左栏里的插件入口 / 固定「更多」不能拖进更多页主入口列表
    if (payload.kind == QLatin1String("sidebar")
        && (payload.id == QLatin1String("more")
            || UiLayoutStore::isPluginMoreId(payload.id)))
    {
        if (m_dropIndicator)
            m_dropIndicator->hideLine();
        return false;
    }

    QList<QWidget *> cards;
    QStringList visibleIds;
    for (int i = 0; i < m_entryFlow->count(); ++i)
    {
        QLayoutItem *item = m_entryFlow->itemAt(i);
        QWidget *widget = item ? item->widget() : nullptr;
        if (!widget)
            continue;
        cards.append(widget);
        visibleIds.append(widget->property("uiEditId").toString());
    }
    if (cards.isEmpty())
    {
        if (m_dropIndicator)
            m_dropIndicator->hideLine();
        return false;
    }

    const UiDragDrop::FlowDropTarget target = UiDragDrop::flowDropTarget(cards, pos);
    const int insertionIndex = UiDragDrop::flowInsertionIndex(target);

    if (event->type() == QEvent::DragEnter || event->type() == QEvent::DragMove)
    {
        if (!m_dropIndicator)
            m_dropIndicator = new UiDropIndicator(m_entryCardsHost);
        m_dropIndicator->showLine(UiDragDrop::flowIndicatorRect(
            cards, target, m_entryCardsHost->rect()));
        auto *move = static_cast<QDragMoveEvent *>(event);
        move->setDropAction(Qt::MoveAction);
        move->accept();
        return true;
    }

    if (event->type() == QEvent::Drop)
    {
        if (m_dropIndicator)
            m_dropIndicator->hideLine();
        auto *drop = static_cast<QDropEvent *>(event);
        drop->setDropAction(Qt::MoveAction);
        drop->accept();
        const QString id = payload.id;
        const bool fromSidebar = payload.kind == QLatin1String("sidebar");
        QTimer::singleShot(0, this, [id, visibleIds, insertionIndex, fromSidebar]() {
            UiLayoutStore *store = UiLayoutStore::instance();
            if (fromSidebar)
                store->moveToMoreAt(id, visibleIds, insertionIndex);
            else
                store->reorderItem(QStringLiteral("more"), QString(), id,
                                   visibleIds, insertionIndex);
        });
        return true;
    }

    return false;
}
