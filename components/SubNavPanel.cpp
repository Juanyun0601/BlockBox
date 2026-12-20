/**
 * @file   SubNavPanel.cpp
 * @brief  子导航卡片组面板组件实现
 * @author BlockBox Team
 * @date   2026-06-18
 */
#include "SubNavPanel.h"

#include "platform.h"

#include <QPainter>
#include <QEvent>
#include <QGraphicsDropShadowEffect>
#include <QIcon>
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
    m_mainLayout->addWidget(m_scrollArea);

    m_selectionHighlight = new QWidget(m_scrollContent);
    m_selectionHighlight->setObjectName("subNavHighlight");
    m_selectionHighlight->setVisible(false);
    m_selectionHighlight->lower();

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
    const int x = (m_sideBar ? m_sideBar->width() : 0) + kMargin;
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

    // 更新面板标题为父导航项名称
    if (m_headerTitle)
        m_headerTitle->setText(parent.text);

    // 切换到别的分组时清空搜索框与旧页面过滤（同分组刷新保留用户输入）
    if (parentIndex != m_currentParentIndex)
        clearSearch();

    // Clear previous content
    clearContent();

    m_currentParentIndex = parentIndex;
    int childGlobalIndex = 0;
    // 独立整页（插件页）不占设置内容堆栈的序号，等普通子项数完后统一给它们
    // 分配「设置内容页总数」这个序号，主窗口据此转到对应整页。
    QList<QPushButton *> separatePageButtons;

    for (const NavItem &section : parent.children)
    {
        if (section.isSectionLabel)
        {
            // Section label
            QLabel *label = new QLabel(section.text, m_scrollContent);
            label->setObjectName("subNavSectionLabel");
            label->setContentsMargins(0, 8, 0, 2);
            m_sectionLabels.append(label);
            m_contentLayout->addWidget(label);

            for (const NavItem &child : section.children)
            {
                QPushButton *button = new QPushButton(child.text, m_scrollContent);
                button->setObjectName("subNavButton");
                button->setFixedHeight(40);
                button->setCheckable(true);
                button->setProperty("parentIndex", parentIndex);
                button->setProperty("childIndex",
                                    child.opensSeparatePage ? -1 : childGlobalIndex);
                button->setProperty("iconPath", child.iconPath);
                button->setProperty("iconIsSvg", child.iconIsSvg);
                button->setIconSize(QSize(18, 18));

                if (!child.iconPath.isEmpty())
                {
                    button->setIcon(loadIcon(child.iconPath, child.iconIsSvg, m_iconNormalColor));
                }

                connect(button, &QPushButton::clicked, this, [this, button]()
                {
                    int pIdx = button->property("parentIndex").toInt();
                    int cIdx = button->property("childIndex").toInt();

                    setSelectedChild(cIdx);
                    emit childItemClicked(pIdx, cIdx);
                });

                m_buttons.append(button);
                m_contentLayout->addWidget(button);
                if (child.opensSeparatePage)
                    separatePageButtons.append(button);
                else
                    childGlobalIndex++;
            }
        }
        else
        {
            // Direct child (no section grouping, e.g., settings)
            QPushButton *button = new QPushButton(section.text, m_scrollContent);
            button->setObjectName("subNavButton");
            button->setFixedHeight(40);
            button->setCheckable(true);
            button->setProperty("parentIndex", parentIndex);
            button->setProperty("childIndex",
                                section.opensSeparatePage ? -1 : childGlobalIndex);
            button->setProperty("iconPath", section.iconPath);
            button->setProperty("iconIsSvg", section.iconIsSvg);
            button->setIconSize(QSize(18, 18));

            if (!section.iconPath.isEmpty())
            {
                button->setIcon(loadIcon(section.iconPath, section.iconIsSvg, m_iconNormalColor));
            }

            connect(button, &QPushButton::clicked, this, [this, button]()
            {
                int pIdx = button->property("parentIndex").toInt();
                int cIdx = button->property("childIndex").toInt();

                setSelectedChild(cIdx);
                emit childItemClicked(pIdx, cIdx);
            });

            m_buttons.append(button);
            m_contentLayout->addWidget(button);
            if (section.opensSeparatePage)
                separatePageButtons.append(button);
            else
                childGlobalIndex++;
        }
    }

    // 独立整页入口：序号等于设置内容页数量（例如插件页）
    for (QPushButton *button : separatePageButtons)
        button->setProperty("childIndex", childGlobalIndex);

    // Add spacer at bottom
    m_contentLayout->addStretch();

    // Reset scroll position to top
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

void SubNavPanel::hidePanel()
{
    m_currentParentIndex = -1;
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