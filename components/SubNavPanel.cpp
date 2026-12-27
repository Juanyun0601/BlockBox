/**
 * @file   SubNavPanel.cpp
 * @brief  子导航卡片组面板组件实现
 * @author BlockBox Team
 * @date   2026-06-18
 */
#include "SubNavPanel.h"

#include "platform.h"

#include <QApplication>
#include <QDrag>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QEvent>
#include <QGraphicsDropShadowEffect>
#include <QHash>
#include <QIcon>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPalette>
#include <QPixmap>
#include <QPropertyAnimation>
#include <QScrollBar>
#include <QStyle>
#include <QTimer>

#include "utils/IconHelper.h"
#include "utils/ResourceManager.h"
#include "utils/ThemeManager.h"
#include "utils/TouchScroll.h"
#include "utils/UiDragDrop.h"
#include "utils/UiLayoutStore.h"

namespace {

/** 子导航面板里的一条可见项：分组标题或可点击按钮 */
struct SubNavEntryInfo
{
    QString id;
    QString explicitId;
    QString dataKey;
    QString text;
    QString sectionText;
    QString iconPath;
    bool iconIsSvg = true;
    bool isSection = false;
    bool opensSeparatePage = false;
    int childIndex = -1;
};

} // namespace

SubNavPanel::SubNavPanel(QWidget *parent)
    : QWidget(parent)
    , m_sideBar(nullptr)
    , m_currentParentIndex(-1)
    , m_currentChildIndex(-1)
    , m_iconNormalColor("#666666")
    , m_iconSelectedColor("#10B981")
{
    setObjectName("SubNavPanel");
    setAttribute(Qt::WA_StyledBackground);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);

    // 选中图标初始取当前主题主色（深色主题下自动提亮，保证深底上看得清）
    m_iconSelectedColor = ThemeManager::instance()->accentTextColor();

    // 未选中 SVG 图标默认灰度随明暗主题
    m_iconNormalColor = (ThemeManager::instance()->currentTheme() == ThemeManager::DarkTheme)
                            ? QColor(QStringLiteral("#9CA3AF"))
                            : QColor(QStringLiteral("#666666"));

    connect(ThemeManager::instance(), &ThemeManager::themeColorChanged, this, [this](const QString &) {
        m_iconSelectedColor = ThemeManager::instance()->accentTextColor();
        updateSearchChrome();
        if (isVisible())
            setSelectedChild(m_currentChildIndex);
    });

    // 明暗主题切换：搜索框图标、未选中导航 SVG 与占位提示的灰度都要重新取
    connect(ThemeManager::instance(), &ThemeManager::themeChanged, this, [this](ThemeManager::ThemeType) {
        ThemeManager *tm = ThemeManager::instance();
        m_iconNormalColor = (tm->currentTheme() == ThemeManager::DarkTheme)
                                ? QColor(QStringLiteral("#9CA3AF"))
                                : QColor(QStringLiteral("#666666"));
        m_iconSelectedColor = tm->accentTextColor();
        updateSearchChrome();
        if (isVisible())
            setSelectedChild(m_currentChildIndex);
    });

    // 悬浮气泡外阴影
    auto *shadow = new QGraphicsDropShadowEffect(this);
    shadow->setBlurRadius(20);
    shadow->setOffset(0, 4);
    shadow->setColor(QColor(0, 0, 0, 50));
    setGraphicsEffect(shadow);

    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);
    m_mainLayout->setSpacing(0);

    // 面板头部：标题 + 收起按钮（原型 .subnav-header）
    m_header = new QWidget(this);
    m_header->setObjectName("subNavHeader");
    QHBoxLayout *headerLayout = new QHBoxLayout(m_header);
    headerLayout->setContentsMargins(16, 12, 12, 12);
    headerLayout->setSpacing(4);

    m_headerTitle = new QLabel(tr("导航"), m_header);
    m_headerTitle->setObjectName("subNavHeaderTitle");

    m_collapseBtn = new QPushButton(m_header);
    m_collapseBtn->setObjectName("subNavCollapseBtn");
    m_collapseBtn->setIcon(ResourceManager::instance()->loadThemedIcon(":/Images/Icons/chevron_left.svg"));
    m_collapseBtn->setIconSize(QSize(16, 16));
    m_collapseBtn->setFixedSize(24, 24);
    m_collapseBtn->setCursor(Qt::PointingHandCursor);
    m_collapseBtn->setToolTip(tr("收起面板"));
    connect(m_collapseBtn, &QPushButton::clicked, this, &SubNavPanel::hidePanel);

    headerLayout->addWidget(m_headerTitle);
    headerLayout->addStretch();
    headerLayout->addWidget(m_collapseBtn);

    m_mainLayout->addWidget(m_header);

    // 顶部搜索框：过滤当前页面主内容区。
    // 外层 searchRow 只负责外边距，让胶囊四边都离气泡边缘留白；
    // 底色/描边/聚焦态全部交给 QSS（聚焦走 searchFocus 动态属性，Qt 没有 :focus-within）。
    m_searchRow = new QWidget(this);
    m_searchRow->setObjectName("subNavSearchRow");
    auto *rowLayout = new QHBoxLayout(m_searchRow);
    rowLayout->setContentsMargins(12, 0, 12, 12);
    rowLayout->setSpacing(0);

    m_searchContainer = new QWidget(m_searchRow);
    m_searchContainer->setObjectName("subNavSearchContainer");
    m_searchContainer->setAttribute(Qt::WA_Hover, true);
    m_searchContainer->setCursor(Qt::IBeamCursor);
    m_searchContainer->installEventFilter(this);
    QHBoxLayout *searchLayout = new QHBoxLayout(m_searchContainer);
    searchLayout->setContentsMargins(10, 0, 10, 0);
    searchLayout->setSpacing(6);

    m_searchIcon = new QLabel(m_searchContainer);
    m_searchIcon->setObjectName("subNavSearchIcon");
    m_searchIcon->setFixedSize(16, 16);
    m_searchIcon->setAlignment(Qt::AlignCenter);
    m_searchIcon->setAttribute(Qt::WA_TransparentForMouseEvents, true);

    m_searchEdit = new QLineEdit(m_searchContainer);
    m_searchEdit->setObjectName("subNavSearchEdit");
    m_searchEdit->setPlaceholderText(tr("搜索当前页面内容"));
    m_searchEdit->setClearButtonEnabled(true);
    // 焦点进出只改描边，不再由输入框自己画框
    m_searchEdit->installEventFilter(this);

    rowLayout->addWidget(m_searchContainer);
    searchLayout->addWidget(m_searchIcon);
    searchLayout->addWidget(m_searchEdit, 1);
    m_mainLayout->addWidget(m_searchRow);

    // 200ms 防抖后发出查询（ModelSelectDialog 同款节奏）
    m_searchDebounce = new QTimer(this);
    m_searchDebounce->setSingleShot(true);
    m_searchDebounce->setInterval(200);
    connect(m_searchDebounce, &QTimer::timeout, this, [this]()
    {
        if (m_searchEdit)
            emit searchQueryChanged(m_searchEdit->text().trimmed());
    });
    connect(m_searchEdit, &QLineEdit::textChanged, this, [this](const QString &)
    {
        // 有内容时图标点亮为主色（提示「过滤已生效」）
        updateSearchChrome();
        m_searchDebounce->start();
    });

    updateSearchChrome();

    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    m_scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scrollArea->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);

    // 手机端：子导航条目多到装不下时，手指直接上下拖动滚动（桌面端不受影响）
    TouchScroll::enableDragScroll(m_scrollArea);

    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);

    m_scrollContent = new QWidget(m_scrollArea);
    m_contentLayout = new QVBoxLayout(m_scrollContent);
    m_contentLayout->setContentsMargins(8, 12, 12, 16);
    m_contentLayout->setSpacing(2);

    m_scrollArea->setWidget(m_scrollContent);
    // 编辑模式下子导航的拖拽落点就在滚动内容上；没有这个过滤器，
    // 子导航项能拖起来但松手不会接收，顺序不会变。
    m_scrollContent->installEventFilter(this);
    m_mainLayout->addWidget(m_scrollArea);

    m_selectionHighlight = new QWidget(m_scrollContent);
    m_selectionHighlight->setObjectName("subNavHighlight");
    m_selectionHighlight->setVisible(false);
    m_selectionHighlight->lower();

    m_dropIndicator = new UiDropIndicator(m_scrollContent);
    m_dropIndicator->hideLine();

    UiLayoutStore *store = UiLayoutStore::instance();
    connect(store, &UiLayoutStore::editModeChanged, this, [this](bool) {
        if (m_currentParentIndex >= 0)
            rebuildSubnavContent();
        updateEditInteraction();
    });
    connect(store, &UiLayoutStore::selectionChanged, this, &SubNavPanel::applyEditSelection);
    connect(store, &UiLayoutStore::layoutChanged, this, [this](const QString &scope) {
        if (scope == QLatin1String("subnav") && m_currentParentIndex >= 0)
            rebuildSubnavContent();
    });

    updateEditInteraction();
    setVisible(false);
}

SubNavPanel::~SubNavPanel()
{
}

void SubNavPanel::setSideBar(SideBar *sideBar)
{
    m_sideBar = sideBar;
}

/** 搜索框里的次要灰度（图标 / 占位提示）：文字色向面板底色靠，避免抢视线 */
QColor SubNavPanel::searchMutedColor() const
{
    QColor text(ThemeManager::instance()->currentTextColor());
    if (!text.isValid())
        text = QColor("#333333");

    const bool dark = ThemeManager::instance()->currentTheme() != ThemeManager::LightTheme;
    const QColor base = dark ? QColor("#2d2d2d") : QColor("#ffffff");
    constexpr qreal textWeight = 0.45;   // 偏底色，保证暗色主题下也够立体
    const qreal baseWeight = 1.0 - textWeight;

    return QColor(qRound(text.red() * textWeight + base.red() * baseWeight),
                  qRound(text.green() * textWeight + base.green() * baseWeight),
                  qRound(text.blue() * textWeight + base.blue() * baseWeight));
}

/** 按「聚焦 / 有内容 / 明暗主题」刷新搜索框图标与占位提示色 */
void SubNavPanel::updateSearchChrome()
{
    if (!m_searchEdit || !m_searchIcon)
        return;

    const bool active = m_searchEdit->hasFocus() || !m_searchEdit->text().isEmpty();
    const QColor iconColor = active ? m_iconSelectedColor : searchMutedColor();
    m_searchIcon->setPixmap(
        loadColoredIcon(QStringLiteral(":/Images/Icons/search.svg"), iconColor).pixmap(16, 16));

    // QSS 无法单独设置占位提示色，这里走调色板
    QPalette pal = m_searchEdit->palette();
    pal.setColor(QPalette::PlaceholderText, searchMutedColor());
    m_searchEdit->setPalette(pal);

    if (m_searchContainer)
    {
        m_searchContainer->style()->unpolish(m_searchContainer);
        m_searchContainer->style()->polish(m_searchContainer);
        m_searchContainer->update();
    }
}

bool SubNavPanel::eventFilter(QObject *watched, QEvent *event)
{
    const bool edit = UiLayoutStore::instance()->isEditMode();

    if (edit)
    {
        if (watched == m_scrollContent
            && (event->type() == QEvent::DragEnter || event->type() == QEvent::DragMove
                || event->type() == QEvent::DragLeave || event->type() == QEvent::Drop))
        {
            if (handleSubnavDrop(event))
                return true;
        }

        QWidget *w = qobject_cast<QWidget *>(watched);
        if (w && w->property("editEntryId").isValid()
            && (event->type() == QEvent::MouseButtonPress
                || event->type() == QEvent::MouseMove
                || event->type() == QEvent::MouseButtonRelease
                || event->type() == QEvent::MouseButtonDblClick))
        {
            if (handleEntryMouse(w, event))
                return true;
        }
    }
    else if (watched == m_scrollContent && event->type() == QEvent::DragLeave)
    {
        if (m_dropIndicator)
            m_dropIndicator->hideLine();
    }

    if (!m_searchContainer || !m_searchEdit)
        return QWidget::eventFilter(watched, event);

    // 点胶囊的空白处（图标一侧 / 内边距）也把光标送进输入框，不用正好点中文字区域
    if (watched == m_searchContainer && event->type() == QEvent::MouseButtonPress)
    {
        m_searchEdit->setFocus(Qt::MouseFocusReason);
        return QWidget::eventFilter(watched, event);
    }

    // 输入框自身不画边框，焦点态由外层胶囊的 searchFocus 属性表达
    if (watched == m_searchEdit)
    {
        switch (event->type())
        {
        case QEvent::FocusIn:
            m_searchContainer->setProperty("searchFocus", true);
            updateSearchChrome();
            break;
        case QEvent::FocusOut:
            m_searchContainer->setProperty("searchFocus", false);
            updateSearchChrome();
            break;
        case QEvent::Enter:
        case QEvent::Leave:
            // 光标进出输入框时同步刷新胶囊 hover 描边，避免鼠标在胶囊内而描边不亮
            m_searchContainer->style()->unpolish(m_searchContainer);
            m_searchContainer->style()->polish(m_searchContainer);
            break;
        default:
            break;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void SubNavPanel::clearSearch()
{
    if (!m_searchEdit)
        return;
    m_searchDebounce->stop();
    if (m_searchEdit->text().isEmpty())
        return;
    // clear() 会触发 textChanged → 防抖计时器；这里直接同步发空查询，
    // 保证切页瞬间旧过滤被清掉，不残留 200ms。
    m_searchEdit->blockSignals(true);
    m_searchEdit->clear();
    m_searchEdit->blockSignals(false);
    emit searchQueryChanged(QString());
}

QString SubNavPanel::searchQuery() const
{
    return m_searchEdit ? m_searchEdit->text().trimmed() : QString();
}

void SubNavPanel::setSearchQuery(const QString &query)
{
    if (!m_searchEdit)
        return;
    const QString trimmed = query.trimmed();
    if (m_searchEdit->text().trimmed() == trimmed)
        return;

    m_searchDebounce->stop();
    // 与 clearSearch 同理：回填后立刻生效，不等 200ms 防抖
    m_searchEdit->blockSignals(true);
    m_searchEdit->setText(trimmed);
    m_searchEdit->blockSignals(false);
    updateSearchChrome();
    emit searchQueryChanged(trimmed);
}

/** 计算并应用悬浮气泡的几何矩形（贴靠侧边栏右缘） */
void SubNavPanel::updateFloatGeometry()
{
    QWidget *host = parentWidget();
    if (!host)
    {
        setGeometry(kMargin, kMargin, kWidth, 120);
        return;
    }
    const int x = (m_sideBar ? m_sideBar->sidebarWidth() : 0) + kMargin;
    const int y = kMargin;
    int h = host->height() - 2 * kMargin;
#if defined(Q_OS_ANDROID) || defined(HARMONY_OS)
    // 手机屏幕矮，不设最小高度：可用高度有多少就用多少，
    // 条目装不下时直接在面板里上下滚动，避免内容被挤出屏幕。
    // 鸿蒙电脑（2in1）按桌面规则保留最小高度。
    if (Platform::isMobile())
        h = qMax(h, 1);
    else
        h = qMax(120, h);
#else
    h = qMax(120, h);
#endif
    setGeometry(x, y, kWidth, h);
    raise();
}

void SubNavPanel::buildContentForParent(int parentIndex)
{
    if (!m_sideBar)
        return;

    const QVector<NavItem> &parents = m_sideBar->parentItems();
    if (parentIndex < 0 || parentIndex >= parents.size())
        return;

    const NavItem &parent = parents[parentIndex];

    clearContent();
    m_currentParentIndex = parentIndex;
    m_currentParentId = parent.id.isEmpty()
        ? QStringLiteral("parent:%1").arg(parentIndex)
        : parent.id;
    m_currentParentText = parent.text;
    if (m_headerTitle)
        m_headerTitle->setText(parent.text);

    QVector<SubNavEntryInfo> entries;
    QVector<int> separateEntryIndexes;
    int childGlobalIndex = 0;
    int topIndex = 0;

    auto addItemEntry = [&](const NavItem &item, const QString &sectionText) {
        SubNavEntryInfo e;
        e.explicitId = item.id;
        e.dataKey = item.data.toString();
        e.text = item.text;
        e.sectionText = sectionText;
        e.iconPath = item.iconPath;
        e.iconIsSvg = item.iconIsSvg;
        e.opensSeparatePage = item.opensSeparatePage;
        if (item.opensSeparatePage)
        {
            e.childIndex = -1;
            separateEntryIndexes.append(entries.size());
        }
        else
        {
            e.childIndex = childGlobalIndex++;
        }
        entries.append(e);
    };

    for (const NavItem &section : parent.children)
    {
        if (section.isSectionLabel)
        {
            SubNavEntryInfo e;
            e.isSection = true;
            e.explicitId = section.id;
            e.text = section.text;
            e.id = section.id.isEmpty()
                ? QStringLiteral("section:idx:%1").arg(topIndex)
                : QStringLiteral("section:id:%1").arg(section.id);
            entries.append(e);

            for (const NavItem &child : section.children)
                addItemEntry(child, section.text);
        }
        else
        {
            addItemEntry(section, QString());
        }
        ++topIndex;
    }

    // 独立整页入口的 childIndex 在普通子项之后统一编号。
    // 逻辑 childIndex 不随视觉顺序变化，真实页面跳转仍按它来。
    for (int idx : separateEntryIndexes)
    {
        if (idx >= 0 && idx < entries.size())
            entries[idx].childIndex = childGlobalIndex++;
    }

    for (SubNavEntryInfo &e : entries)
    {
        if (e.isSection)
            continue;
        if (!e.explicitId.isEmpty())
            e.id = QStringLiteral("item:id:%1").arg(e.explicitId);
        else if (!e.dataKey.isEmpty())
            e.id = QStringLiteral("item:data:%1").arg(e.dataKey);
        else
            e.id = QStringLiteral("item:idx:%1").arg(e.childIndex);
    }

    QStringList defaultIds;
    defaultIds.reserve(entries.size());
    for (const SubNavEntryInfo &e : entries)
        defaultIds << e.id;

    UiLayoutStore *store = UiLayoutStore::instance();
    const QString mode = modeKey();
    const QString hiddenScope = QStringLiteral("subnav/") + m_currentParentId
                                + QLatin1Char('/') + mode;
    const bool editMode = store->isEditMode();
    store->setSubnavContext(m_currentParentId, mode, defaultIds);
    const QStringList savedIds = store->subnavOrder(m_currentParentId, mode, defaultIds);

    QVector<SubNavEntryInfo> ordered;
    QHash<QString, int> byId;
    for (int i = 0; i < entries.size(); ++i)
        byId.insert(entries.at(i).id, i);
    QVector<bool> used(entries.size(), false);
    for (const QString &id : savedIds)
    {
        const int idx = byId.value(id, -1);
        if (idx >= 0 && !used[idx])
        {
            used[idx] = true;
            ordered.append(entries.at(idx));
        }
    }
    for (int i = 0; i < entries.size(); ++i)
    {
        if (!used[i])
            ordered.append(entries.at(i));
    }

    auto addSectionButton = [this](const SubNavEntryInfo &e) {
        QPushButton *button = new QPushButton(e.text, m_scrollContent);
        button->setObjectName(QStringLiteral("subNavSectionLabel"));
        button->setFlat(true);
        button->setCheckable(false);
        button->setFocusPolicy(Qt::NoFocus);
        button->setFixedHeight(28);
        button->setContentsMargins(0, 8, 0, 2);
        button->setProperty("editEntryId", e.id);
        button->setProperty("editEntryKind", QStringLiteral("section"));
        button->setProperty("editEntryText", e.text);
        button->installEventFilter(this);
        connect(button, &QPushButton::clicked, this, [this, button]() {
            if (m_suppressNextClick)
            {
                m_suppressNextClick = false;
                return;
            }
            handleEntryClicked(button);
        });
        m_sectionLabels.append(button);
        m_entryWidgets.append(button);
        m_contentLayout->addWidget(button);
    };

    auto addItemButton = [this, parentIndex](const SubNavEntryInfo &e, bool editHidden) {
        QPushButton *button = new QPushButton(e.text, m_scrollContent);
        button->setObjectName(QStringLiteral("subNavButton"));
        button->setFixedHeight(40);
        button->setCheckable(true);
        button->setProperty("parentIndex", parentIndex);
        button->setProperty("childIndex", e.childIndex);
        button->setProperty("iconPath", e.iconPath);
        button->setProperty("iconIsSvg", e.iconIsSvg);
        button->setProperty("editEntryId", e.id);
        button->setProperty("editHidden", editHidden);
        button->setProperty("editEntryKind", QStringLiteral("item"));
        button->setProperty("editEntryText", e.text);
        button->setProperty("editSectionText", e.sectionText);
        button->setIconSize(QSize(18, 18));
        if (!e.iconPath.isEmpty())
            button->setIcon(loadIcon(e.iconPath, e.iconIsSvg, m_iconNormalColor));
        button->installEventFilter(this);
        connect(button, &QPushButton::clicked, this, [this, button]() {
            if (m_suppressNextClick)
            {
                m_suppressNextClick = false;
                return;
            }
            handleEntryClicked(button);
        });
        m_buttons.append(button);
        m_entryWidgets.append(button);
        m_contentLayout->addWidget(button);
    };

    for (int oi = 0; oi < ordered.size(); ++oi)
    {
        const SubNavEntryInfo &e = ordered.at(oi);
        if (e.isSection)
        {
            if (!editMode)
            {
                // 普通模式下如果这个分组下的条目全被隐藏，分组标题也一起收起
                bool anyVisible = false;
                for (int j = oi + 1; j < ordered.size(); ++j)
                {
                    if (ordered.at(j).isSection)
                        break;
                    if (!store->isItemHidden(hiddenScope, ordered.at(j).id))
                    {
                        anyVisible = true;
                        break;
                    }
                }
                if (!anyVisible)
                    continue;
            }
            addSectionButton(e);
        }
        else
        {
            const bool hidden = store->isItemHidden(hiddenScope, e.id);
            if (hidden && !editMode)
                continue;
            addItemButton(e, hidden && editMode);
        }
    }

    m_contentLayout->addStretch();
    updateEditInteraction();
    applyEditSelection();

    // 重建后选中项的视觉分组可能变了，刷新一下编辑条上的上下文
    if (store->isEditMode() && store->selectionKind() == QLatin1String("subnav")
        && store->selectionParent() == m_currentParentId)
    {
        const QString selectedId = store->selectionId();
        for (QWidget *w : m_entryWidgets)
        {
            if (w && w->property("editEntryId").toString() == selectedId)
            {
                selectEntry(w);
                break;
            }
        }
    }
}

void SubNavPanel::showForParent(int parentIndex, bool selectFirst)
{
    if (!m_sideBar)
    {
        return;
    }

    const QVector<NavItem> &parents = m_sideBar->parentItems();
    if (parentIndex < 0 || parentIndex >= parents.size())
    {
        return;
    }

    const NavItem &parent = parents[parentIndex];
    if (parent.children.isEmpty())
    {
        hidePanel();
        return;
    }

    // 切换到别的分组时清空搜索框与旧页面过滤（同分组刷新保留用户输入）
    if (parentIndex != m_currentParentIndex)
    {
        clearSearch();
        UiLayoutStore *store = UiLayoutStore::instance();
        if (store->isEditMode() && store->selectionKind() == QLatin1String("subnav"))
            store->clearSelection();
    }

    buildContentForParent(parentIndex);

    // Reset scroll position to top
    if (m_scrollArea)
        m_scrollArea->verticalScrollBar()->setValue(0);

    // 重新计算悬浮几何（贴靠侧边栏），再显示
    updateFloatGeometry();
    setVisible(true);
    emit panelVisibilityChanged(true);

    // Select first child by default (if requested).
    // 延迟到下一次事件循环，确保按钮 geometry 已就绪以便高亮定位
    m_currentChildIndex = selectFirst ? 0 : -1;
    if (selectFirst && !m_buttons.isEmpty())
    {
        QTimer::singleShot(0, this, [this]()
        {
            if (!m_buttons.isEmpty())
                setSelectedChild(0);
        });
    }

    // Slide-in animation: 气泡从侧边栏边缘向右展开
    const QRect endRect = this->geometry();
    const QRect startRect = QRect(endRect.x(), endRect.y(), 0, endRect.height());
    auto *animation = new QPropertyAnimation(this, "geometry", this);
    animation->setDuration(160);
    animation->setStartValue(startRect);
    animation->setEndValue(endRect);
    animation->setEasingCurve(QEasingCurve::OutCubic);

    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

void SubNavPanel::rebuildSubnavContent()
{
    if (!m_sideBar || m_currentParentIndex < 0)
        return;

    const int savedChild = m_currentChildIndex;
    const int parentIndex = m_currentParentIndex;
    const int scroll = m_scrollArea ? m_scrollArea->verticalScrollBar()->value() : 0;

    buildContentForParent(parentIndex);
    setSelectedChild(savedChild >= 0 ? savedChild : -1);

    if (m_scrollArea)
    {
        QTimer::singleShot(0, this, [this, scroll]() {
            if (m_scrollArea)
                m_scrollArea->verticalScrollBar()->setValue(scroll);
        });
    }
    updateFloatGeometry();
}

QString SubNavPanel::modeKey() const
{
    if (m_sideBar && m_sideBar->isRustMode())
        return QStringLiteral("rust");
    if (m_sideBar && m_sideBar->isBedrockMode())
        return QStringLiteral("bedrock");
    return QStringLiteral("java");
}

QStringList SubNavPanel::currentEntryIds() const
{
    QStringList ids;
    ids.reserve(m_entryWidgets.size());
    for (QWidget *w : m_entryWidgets)
    {
        if (w)
            ids << w->property("editEntryId").toString();
    }
    return ids;
}

void SubNavPanel::updateEditInteraction()
{
    const bool edit = UiLayoutStore::instance()->isEditMode();
    if (m_searchContainer)
        m_searchContainer->setEnabled(!edit);
    if (m_searchEdit)
        m_searchEdit->setEnabled(!edit);
    if (m_collapseBtn)
        m_collapseBtn->setEnabled(!edit);
    if (m_scrollContent)
        m_scrollContent->setAcceptDrops(edit);
    if (!edit)
    {
        m_suppressNextClick = false;
        m_dragPressEntry = nullptr;
        if (m_dropIndicator)
            m_dropIndicator->hideLine();
    }
    for (QWidget *w : m_entryWidgets)
    {
        if (w)
            w->setCursor(edit ? Qt::PointingHandCursor : Qt::ArrowCursor);
    }
}

void SubNavPanel::applyEditSelection()
{
    UiLayoutStore *store = UiLayoutStore::instance();
    const bool isSubnav = store->isEditMode()
        && store->selectionKind() == QLatin1String("subnav")
        && store->selectionParent() == m_currentParentId;
    const QString selectedId = isSubnav ? store->selectionId() : QString();

    for (QWidget *w : m_entryWidgets)
    {
        if (!w)
            continue;
        const bool selected = !selectedId.isEmpty()
            && w->property("editEntryId").toString() == selectedId;
        if (w->property("editSelected").toBool() == selected)
            continue;
        w->setProperty("editSelected", selected);
        w->style()->unpolish(w);
        w->style()->polish(w);
        w->update();
    }
}

void SubNavPanel::selectEntry(QWidget *entry)
{
    if (!entry || m_currentParentId.isEmpty())
        return;

    UiLayoutStore *store = UiLayoutStore::instance();
    const QString entryId = entry->property("editEntryId").toString();
    if (entryId.isEmpty())
        return;

    const QString kind = entry->property("editEntryKind").toString();
    const QString text = entry->property("editEntryText").toString();
    QString label;
    if (kind == QLatin1String("section"))
    {
        label = tr("%1 · 子导航分组 · %2").arg(m_currentParentText, text);
    }
    else
    {
        QString section = entry->property("editSectionText").toString();
        // 按当前视觉位置取最近的分组标题，跨分组拖动后编辑条显示的上下文也不会错
        QString currentSection;
        for (QWidget *w : m_entryWidgets)
        {
            if (w == entry)
                break;
            if (w && w->property("editEntryKind").toString() == QLatin1String("section"))
                currentSection = w->property("editEntryText").toString();
        }
        if (!currentSection.isEmpty())
            section = currentSection;
        label = section.isEmpty()
            ? tr("%1 · 子导航 · %2").arg(m_currentParentText, text)
            : tr("%1 · %2 · %3").arg(m_currentParentText).arg(section).arg(text);
    }
    store->select(QStringLiteral("subnav"), entryId, m_currentParentId, label);
}

void SubNavPanel::handleEntryClicked(QWidget *entry)
{
    if (!entry)
        return;

    UiLayoutStore *store = UiLayoutStore::instance();
    if (store->isEditMode())
    {
        selectEntry(entry);
        // 按钮的 checked 会先被点击翻过去，恢复成当前页面真正选中的子项
        if (entry->property("editEntryKind").toString() == QLatin1String("item"))
            setSelectedChild(m_currentChildIndex);
        return;
    }

    if (entry->property("editEntryKind").toString() == QLatin1String("section"))
        return;

    const int pIdx = entry->property("parentIndex").toInt();
    const int cIdx = entry->property("childIndex").toInt();
    setSelectedChild(cIdx);
    emit childItemClicked(pIdx, cIdx);
}

bool SubNavPanel::handleEntryMouse(QWidget *entry, QEvent *event)
{
    if (!entry)
        return false;

    switch (event->type())
    {
    case QEvent::MouseButtonPress:
    {
        auto *mouse = static_cast<QMouseEvent *>(event);
        m_suppressNextClick = false;
        if (mouse->button() != Qt::LeftButton)
            return true;
        m_dragPressEntry = entry;
        m_dragPressGlobalPos = mouse->globalPosition().toPoint();
        return false;
    }
    case QEvent::MouseMove:
    {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (!m_dragPressEntry || m_dragPressEntry != entry)
            return false;
        if (!(mouse->buttons() & Qt::LeftButton))
        {
            m_dragPressEntry = nullptr;
            return false;
        }
        const QPoint global = mouse->globalPosition().toPoint();
        if ((global - m_dragPressGlobalPos).manhattanLength()
            < QApplication::startDragDistance())
            return false;

        const QString entryId = entry->property("editEntryId").toString();
        selectEntry(entry);
        if (entry->property("editEntryKind").toString() == QLatin1String("item"))
            setSelectedChild(m_currentChildIndex);
        m_dragPressEntry = nullptr;
        m_suppressNextClick = true;
        if (auto *button = qobject_cast<QPushButton *>(entry))
            button->setDown(false);
        const QPoint hotSpot = entry->mapFromGlobal(m_dragPressGlobalPos);
        UiDragDrop::startDrag(entry, QStringLiteral("subnav"), entryId,
                              m_currentParentId, hotSpot);
        return true;
    }
    case QEvent::MouseButtonRelease:
        m_dragPressEntry = nullptr;
        return false;
    case QEvent::MouseButtonDblClick:
        return true;
    default:
        return false;
    }
}

bool SubNavPanel::handleSubnavDrop(QEvent *event)
{
    const QMimeData *mime = nullptr;
    QPoint pos;
    if (event->type() == QEvent::DragEnter)
    {
        auto *e = static_cast<QDragEnterEvent *>(event);
        mime = e->mimeData();
        pos = e->position().toPoint();
    }
    else if (event->type() == QEvent::DragMove)
    {
        auto *e = static_cast<QDragMoveEvent *>(event);
        mime = e->mimeData();
        pos = e->position().toPoint();
    }
    else if (event->type() == QEvent::Drop)
    {
        auto *e = static_cast<QDropEvent *>(event);
        mime = e->mimeData();
        pos = e->position().toPoint();
    }
    else if (event->type() == QEvent::DragLeave)
    {
        if (m_dropIndicator)
            m_dropIndicator->hideLine();
        return false;
    }

    UiDragDrop::Payload payload;
    if (!UiDragDrop::parseMimeData(mime, &payload)
        || payload.kind != QLatin1String("subnav")
        || payload.parent != m_currentParentId)
    {
        if (m_dropIndicator)
            m_dropIndicator->hideLine();
        return false;
    }

    const int insertion = UiDragDrop::verticalInsertionIndex(m_entryWidgets, pos.y());
    if (!m_dropIndicator)
        m_dropIndicator = new UiDropIndicator(m_scrollContent);
    m_dropIndicator->showLine(
        UiDragDrop::verticalIndicatorRect(m_entryWidgets, insertion,
                                          m_scrollContent ? m_scrollContent->rect() : QRect()));

    if (event->type() != QEvent::Drop)
    {
        static_cast<QDragMoveEvent *>(event)->acceptProposedAction();
        return true;
    }

    auto *drop = static_cast<QDropEvent *>(event);
    m_dropIndicator->hideLine();
    drop->setDropAction(Qt::MoveAction);
    drop->accept();
    const QString id = payload.id;
    const QStringList ids = currentEntryIds();
    QTimer::singleShot(0, this, [id, ids, insertion]() {
        UiLayoutStore::instance()->reorderItem(
            QStringLiteral("subnav"), QString(), id, ids, insertion);
    });
    return true;
}

void SubNavPanel::hidePanel()
{
    m_currentParentIndex = -1;
    UiLayoutStore *store = UiLayoutStore::instance();
    if (store->isEditMode() && store->selectionKind() == QLatin1String("subnav"))
        store->clearSelection();
    clearSearch();

    // Slide-out animation: 气泡向侧边栏边缘收拢
    const QRect startRect = this->geometry();
    const QRect endRect = QRect(startRect.x(), startRect.y(), 0, startRect.height());
    auto *animation = new QPropertyAnimation(this, "geometry", this);
    animation->setDuration(140);
    animation->setStartValue(startRect);
    animation->setEndValue(endRect);
    animation->setEasingCurve(QEasingCurve::InCubic);
    connect(animation, &QPropertyAnimation::finished, this, [this]()
    {
        // 收起途中又被重新展开时，不要让旧的收起动画把新内容清掉/藏掉
        if (m_currentParentIndex >= 0)
            return;
        clearContent();
        setVisible(false);
        emit panelVisibilityChanged(false);
    });
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

QPushButton *SubNavPanel::findButtonByChildIndex(int childIndex) const
{
    for (QPushButton *btn : m_buttons)
    {
        if (btn->property("childIndex").toInt() == childIndex)
            return btn;
    }
    return nullptr;
}

void SubNavPanel::setSelectedChild(int childIndex)
{
    // 清除所有按钮的选中状态与图标颜色
    for (QPushButton *b : m_buttons)
    {
        b->setChecked(false);
        QString iconPath = b->property("iconPath").toString();
        bool isSvg = b->property("iconIsSvg").toBool();
        if (!iconPath.isEmpty())
        {
            b->setIcon(loadIcon(iconPath, isSvg, m_iconNormalColor));
        }
    }

    QPushButton *target = findButtonByChildIndex(childIndex);
    if (target)
    {
        target->setChecked(true);
        QString iconPath = target->property("iconPath").toString();
        bool isSvg = target->property("iconIsSvg").toBool();
        if (!iconPath.isEmpty())
        {
            target->setIcon(loadIcon(iconPath, isSvg, m_iconSelectedColor));
        }
        slideHighlightTo(childIndex);
    }
    else
    {
        m_selectionHighlight->setVisible(false);
        m_currentChildIndex = -1;
    }
}

void SubNavPanel::slideHighlightTo(int childIndex)
{
    QPushButton *target = findButtonByChildIndex(childIndex);
    if (!target) return;

    QRect endRect = target->geometry();
    // 按钮刚创建时 geometry 可能尚未就绪，延迟到下一次事件循环重试，
    // 确保高亮定位准确（调用方无需关心时序）。
    // 增加重试上限，避免 geometry 永不有效（如面板被隐藏/零尺寸）时无限递归。
    static constexpr int kMaxRetry = 20;
    if (!endRect.isValid() || endRect.width() <= 0)
    {
        if (m_highlightRetryCount < kMaxRetry)
        {
            ++m_highlightRetryCount;
            QTimer::singleShot(0, this, [this, childIndex]() { slideHighlightTo(childIndex); });
        }
        m_currentChildIndex = childIndex;
        return;
    }
    m_highlightRetryCount = 0;

    // 选中项在滚动区域外时（手机屏幕矮、条目多），自动滚到能看见的位置
    if (m_scrollArea)
        m_scrollArea->ensureWidgetVisible(target, 0, 8);

    m_selectionHighlight->setVisible(true);

    auto *anim = new QPropertyAnimation(m_selectionHighlight, "geometry");
    anim->setDuration(250);
    anim->setStartValue(m_selectionHighlight->geometry());
    anim->setEndValue(endRect);
    anim->setEasingCurve(QEasingCurve::OutCubic);
    anim->start(QAbstractAnimation::DeleteWhenStopped);

    m_currentChildIndex = childIndex;
}

void SubNavPanel::clearContent()
{
    m_selectionHighlight->setVisible(false);
    if (m_dropIndicator)
        m_dropIndicator->hideLine();
    m_currentChildIndex = -1;

    QLayoutItem *item;
    while ((item = m_contentLayout->takeAt(0)) != nullptr)
    {
        if (item->widget())
        {
            delete item->widget();
        }
        delete item;
    }
    m_buttons.clear();
    m_sectionLabels.clear();
    m_entryWidgets.clear();
    m_suppressNextClick = false;
    m_dragPressEntry = nullptr;
}

QIcon SubNavPanel::loadColoredIcon(const QString &path, const QColor &color) const
{
    QIcon baseIcon = IconHelper::loadColoredIcon(path, color, 18);
    if (baseIcon.isNull()) return QIcon();

    return baseIcon;
}

QIcon SubNavPanel::loadIcon(const QString &path, bool isSvg, const QColor &color) const
{
    if (!isSvg)
    {
        // 普通图片（如插件 PNG 图标）：按原图加载，不染色
        QPixmap pix(path);
        if (pix.isNull())
            return QIcon();
        return QIcon(pix.scaled(18, 18, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
    return loadColoredIcon(path, color);
}