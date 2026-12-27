#include "TopBar.h"

#include <QApplication>
#include <QDrag>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QEvent>
#include <QLayoutItem>
#include <QMouseEvent>
#include <QMimeData>
#include <QPainter>
#include <QPainterPath>
#include <QScrollArea>
#include <QSpacerItem>
#include <QStyle>
#include <QFontMetrics>

#include "platform.h"
#include "utils/ResourceManager.h"
#include "utils/ThemeManager.h"
#include "utils/UiDragDrop.h"
#include "utils/UiLayoutStore.h"

TopBar::TopBar(QWidget *parent)
    : QWidget(parent)
    , m_mainLayout(nullptr)
    , m_topLayout(nullptr)
    , m_logoLabel(nullptr)
    , m_funcCardLayout(nullptr)
    , m_backButton(nullptr)
    , m_scrollToTopBtn(nullptr)
    , m_refreshBtn(nullptr)
    , m_editBtn(nullptr)
    , m_titleContainer(nullptr)
    , m_searchIcon(nullptr)
    , m_titleLabel(nullptr)
    , m_titleText()
    , m_titleRotateTimer(nullptr)
    , m_searchHint()
    , m_showingHint(false)
    , m_titleOpacityEffect(nullptr)
    , m_titleAnimating(false)
    , m_accountCard(nullptr)
    , m_accountAvatar(nullptr)
    , m_accountNameLabel(nullptr)
    , m_accountFullName(tr("未登录"))
    , m_gameCard(nullptr)
    , m_instanceNameLabel(nullptr)
    , m_instanceName()
    , m_instanceSelectBtn(nullptr)
    , m_instanceSettingsBtn(nullptr)
    , m_instanceAssistantBtn(nullptr)
    , m_launchGameBtn(nullptr)
    , m_minimizeBtn(nullptr)
    , m_maximizeBtn(nullptr)
    , m_closeBtn(nullptr)
{
    setAttribute(Qt::WA_StyledBackground);
    initUI();
}

TopBar::~TopBar()
{
}

void TopBar::initUI()
{
    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(10, 8, 10, 8);
    m_mainLayout->setSpacing(0);

    m_topLayout = new QHBoxLayout();
    m_topLayout->setContentsMargins(0, 0, 0, 0);
    m_topLayout->setSpacing(8);

    this->setFixedHeight(56);

#ifndef Q_OS_ANDROID
    // 安卓端没有「最小化 / 最大化 / 关闭」这回事（退出走系统返回键与手势），
    // 按钮连创建都不创建，顶栏右侧自然也不会留出空位；桌面端与鸿蒙保持原样。
    initWindowControls();
#endif

    // ---- Left section: function buttons (inside func card) ----
    m_backButton = new QPushButton();
    m_backButton->setObjectName("topBarBackBtn");
    m_backButton->setIcon(ResourceManager::instance()->loadThemedIcon(ResourceManager::IconType::Back));
    m_backButton->setIconSize(QSize(18, 18));
    m_backButton->setFixedSize(28, 28);
    m_backButton->setToolTip(tr("返回上级"));
    m_backButton->hide();

    m_scrollToTopBtn = new QPushButton();
    m_scrollToTopBtn->setObjectName("topBarScrollToTopBtn");
    m_scrollToTopBtn->setIcon(ResourceManager::instance()->loadThemedIcon(ResourceManager::IconType::ScrollToTop));
    m_scrollToTopBtn->setIconSize(QSize(18, 18));
    m_scrollToTopBtn->setFixedSize(28, 28);
    m_scrollToTopBtn->setToolTip(tr("回到顶部"));

    m_refreshBtn = new QPushButton();
    m_refreshBtn->setObjectName("topBarRefreshBtn");
    m_refreshBtn->setIcon(ResourceManager::instance()->loadThemedIcon(ResourceManager::IconType::Refresh));
    m_refreshBtn->setIconSize(QSize(18, 18));
    m_refreshBtn->setFixedSize(28, 28);
    m_refreshBtn->setToolTip(tr("刷新页面"));

    // 界面编辑开关：点一下进入编辑模式，再点一下退出（编辑条里也有「完成」）
    m_editBtn = new QPushButton();
    m_editBtn->setObjectName("topBarEditBtn");
    m_editBtn->setIcon(ResourceManager::instance()->loadThemedIcon(":/Images/Icons/edit.svg"));
    m_editBtn->setIconSize(QSize(18, 18));
    m_editBtn->setFixedSize(28, 28);
    m_editBtn->setCheckable(true);
    m_editBtn->setToolTip(tr("界面编辑：调整左栏、顶栏、更多页和首页卡片的顺序"));

    // ---- Leftmost section: app logo ----
    m_logoLabel = new QLabel(this);
    m_logoLabel->setObjectName("topBarLogo");
    const bool isDark = (ThemeManager::instance()->currentTheme() == ThemeManager::DarkTheme);
    const QString logoPath = isDark
        ? QStringLiteral(":/Images/blockbox_icon_dark.png")
        : QStringLiteral(":/Images/logo.png");
    QPixmap logoPix(logoPath);
    m_logoLabel->setPixmap(logoPix.scaled(QSize(80, 28), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    m_logoLabel->setFixedSize(80, 28);
    m_logoLabel->setAlignment(Qt::AlignCenter);

    m_funcCard = createFuncCard();
    m_editionCard = createEditionCard();
    m_windowControlCard = createWindowControlCard();

    // ---- Middle section: page title card with search icon inside ----
    m_titleContainer = new QWidget();
    m_titleContainer->setObjectName("titleCardContainer");
    m_titleContainer->setCursor(Qt::PointingHandCursor);
    m_titleContainer->installEventFilter(this);

    auto *titleLayout = new QHBoxLayout(m_titleContainer);
    titleLayout->setContentsMargins(10, 6, 10, 6);
    titleLayout->setSpacing(6);

    m_searchIcon = new QLabel();
    m_searchIcon->setObjectName("titleSearchIcon");
    m_searchIcon->setFixedSize(18, 18);

    m_titleLabel = new QLabel();
    m_titleLabel->setObjectName("titleLabel");
    m_titleLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_titleLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);

    // Opacity effect for fade in/out animation on title text switching
    m_titleOpacityEffect = new QGraphicsOpacityEffect(m_titleLabel);
    m_titleOpacityEffect->setOpacity(1.0);
    m_titleLabel->setGraphicsEffect(m_titleOpacityEffect);

    titleLayout->addWidget(m_searchIcon);
    titleLayout->addWidget(m_titleLabel, 1);

    // ---- Right section: account card（账户名 + 系统消息 / 聊天快捷图标）----
    m_accountCard = createAccountCard();

    // ---- Right section: game management card ----
    m_gameCard = createGameCard();

    // Add leftmost logo, then left section (func card + edition card)
    m_topLayout->addWidget(m_logoLabel);
    m_topLayout->addWidget(m_funcCard);
    m_topLayout->addWidget(m_editionCard);

    // Add title container (search icon + title) in the middle (stretch 1)
    m_topLayout->addWidget(m_titleContainer, 1);

    // Add right section
    m_topLayout->addWidget(m_accountCard);
    m_topLayout->addWidget(m_gameCard);

    // Window controls card (far right)
    // 安卓端 createWindowControlCard() 返回空，直接跳过（不留空位、不建按钮）
    if (m_windowControlCard)
        m_topLayout->addWidget(m_windowControlCard);

    // Load search icon into the title card
    {
        QPixmap searchPix = ResourceManager::instance()->loadThemedIcon(ResourceManager::IconType::Search).pixmap(18, 18);
        m_searchIcon->setPixmap(searchPix);
    }

    // Dynamic title text rotation timer (switches between page address and search hint every 5s)
    m_titleRotateTimer = new QTimer(this);
    m_titleRotateTimer->setInterval(5000);
    connect(m_titleRotateTimer, &QTimer::timeout, this, &TopBar::rotateTitleText);
    m_titleRotateTimer->start();

    m_mainLayout->addLayout(m_topLayout);

    // Connect signals：编辑模式下这些按钮先被「选中」用于排序，不执行原动作
    connect(m_backButton, &QPushButton::clicked, this,
            [this]() { handleFuncButtonClicked(QStringLiteral("back")); });
    connect(m_scrollToTopBtn, &QPushButton::clicked, this,
            [this]() { handleFuncButtonClicked(QStringLiteral("scrollTop")); });
    connect(m_refreshBtn, &QPushButton::clicked, this,
            [this]() { handleFuncButtonClicked(QStringLiteral("refresh")); });
    // 扫码按钮只在手机端存在（m_scanBtn 可能为空，桌面端直接跳过）
    if (m_scanBtn)
        connect(m_scanBtn, &QPushButton::clicked, this,
                [this]() { handleFuncButtonClicked(QStringLiteral("scan")); });
    connect(m_editBtn, &QPushButton::clicked, this, [this](bool checked) {
        UiLayoutStore::instance()->setEditMode(checked);
    });

    UiLayoutStore *layoutStore = UiLayoutStore::instance();
    connect(layoutStore, &UiLayoutStore::layoutChanged, this, [this](const QString &scope) {
        if (scope == QLatin1String("topbar"))
            applyButtonOrder();
    });
    connect(layoutStore, &UiLayoutStore::editModeChanged, this, [this](bool enabled) {
        updateEditButtonState();
        updateFuncButtonHighlight();
        applyEditLock(enabled);
        applyFunctionButtonVisibility();
        if (m_funcCard)
            m_funcCard->setAcceptDrops(enabled);
        if (!enabled) {
            m_dragPressBtn = nullptr;
            if (m_dropIndicator)
                m_dropIndicator->hideLine();
        }
    });
    connect(layoutStore, &UiLayoutStore::selectionChanged, this,
            &TopBar::updateFuncButtonHighlight);
    if (m_funcCard)
        m_funcCard->setAcceptDrops(layoutStore->isEditMode());
    applyEditLock(layoutStore->isEditMode());
    connect(m_instanceSelectBtn, &QPushButton::clicked, this, &TopBar::instanceSelectClicked);
    connect(m_instanceSettingsBtn, &QPushButton::clicked, this, &TopBar::instanceSettingsClicked);
    connect(m_instanceAssistantBtn, &QPushButton::clicked, this, &TopBar::instanceAssistantClicked);
    connect(m_launchGameBtn, &QPushButton::clicked, this, &TopBar::launchGameClicked);

    // Account card - click on avatar or name opens account management
    connect(m_accountAvatar, &QPushButton::clicked, this, &TopBar::accountManageClicked);
    connect(m_accountNameLabel, &QPushButton::clicked, this, &TopBar::accountManageClicked);

    // Forum quick card - 系统消息 / 聊天
    connect(m_forumNotifyBtn, &QPushButton::clicked, this, &TopBar::forumNotificationsClicked);
    connect(m_forumChatBtn, &QPushButton::clicked, this, &TopBar::forumChatClicked);

    // 安卓端这三枚按钮不存在，指针为空时直接跳过
    if (m_minimizeBtn)
        connect(m_minimizeBtn, &QPushButton::clicked, this, &TopBar::minimizeWindowRequested);
    if (m_maximizeBtn)
        connect(m_maximizeBtn, &QPushButton::clicked, this, &TopBar::maximizeWindowRequested);
    if (m_closeBtn)
        connect(m_closeBtn, &QPushButton::clicked, this, &TopBar::closeWindowRequested);

    // Refresh icons when theme text color changes
    connect(ThemeManager::instance(), &ThemeManager::textColorChanged, this, [this]() {
        QIcon themedBack = ResourceManager::instance()->loadThemedIcon(ResourceManager::IconType::Back);
        QIcon themedScroll = ResourceManager::instance()->loadThemedIcon(ResourceManager::IconType::ScrollToTop);
        QIcon themedRefresh = ResourceManager::instance()->loadThemedIcon(ResourceManager::IconType::Refresh);
        QIcon themedSelect = ResourceManager::instance()->loadThemedIcon(ResourceManager::IconType::InstanceSelect);
        QIcon themedSettings = ResourceManager::instance()->loadThemedIcon(ResourceManager::IconType::InstanceSettings);

        m_backButton->setIcon(themedBack);
        m_scrollToTopBtn->setIcon(themedScroll);
        m_refreshBtn->setIcon(themedRefresh);
        if (m_editBtn)
            m_editBtn->setIcon(ResourceManager::instance()->loadThemedIcon(":/Images/Icons/edit.svg"));
        // 扫码按钮只有手机端才有，图标同样要跟着主题文字色重画
        if (m_scanBtn)
            m_scanBtn->setIcon(ResourceManager::instance()->loadThemedIcon(":/Images/Icons/scan.svg"));
        updateEditionCard();
        m_instanceSelectBtn->setIcon(themedSelect);
        m_instanceSettingsBtn->setIcon(themedSettings);
    m_instanceAssistantBtn->setIcon(ResourceManager::instance()->loadThemedIcon(":/Images/Icons/instance_assistant.svg"));

        // 论坛快捷卡按钮图标随主题刷新
        m_forumNotifyBtn->setIcon(ResourceManager::instance()->loadThemedIcon(":/Images/Icons/topbar_notify.svg"));
        m_forumChatBtn->setIcon(ResourceManager::instance()->loadThemedIcon(":/Images/Icons/topbar_chat.svg"));

        // 窗口控制按钮图标也需要随主题刷新（安卓端没有这三枚按钮）
        if (m_minimizeBtn)
            m_minimizeBtn->setIcon(ResourceManager::instance()->loadThemedIcon(":/Images/Icons/window_minimize.svg"));
        if (m_maximizeBtn)
            m_maximizeBtn->setIcon(ResourceManager::instance()->loadThemedIcon(":/Images/Icons/window_maximize.svg"));
        if (m_closeBtn)
            m_closeBtn->setIcon(ResourceManager::instance()->loadThemedIcon(":/Images/Icons/window_close.svg"));

        QPixmap searchPix = ResourceManager::instance()->loadThemedIcon(ResourceManager::IconType::Search).pixmap(18, 18);
        m_searchIcon->setPixmap(searchPix);
    });
}

bool TopBar::eventFilter(QObject *watched, QEvent *event)
{
    UiLayoutStore *layoutStore = UiLayoutStore::instance();

    if (event->type() == QEvent::MouseButtonRelease && m_dragPressBtn
        && watched == m_dragPressBtn)
    {
        m_dragPressBtn = nullptr;
    }

    if (layoutStore->isEditMode())
    {
        QPushButton *button = qobject_cast<QPushButton *>(watched);
        if (button && !funcButtonId(button).isEmpty())
        {
            if (event->type() == QEvent::MouseButtonPress)
            {
                auto *mouse = static_cast<QMouseEvent *>(event);
                if (mouse->button() == Qt::LeftButton)
                {
                    m_dragPressBtn = button;
                    m_dragPressPos = mouse->globalPosition().toPoint();
                }
            }
            else if (event->type() == QEvent::MouseMove && m_dragPressBtn == button)
            {
                auto *mouse = static_cast<QMouseEvent *>(event);
                if (mouse->buttons() & Qt::LeftButton)
                {
                    const QPoint delta = mouse->globalPosition().toPoint() - m_dragPressPos;
                    if (delta.manhattanLength() >= QApplication::startDragDistance())
                    {
                        const QString id = funcButtonId(button);
                        const QPoint hotSpot = button->mapFromGlobal(m_dragPressPos);
                        m_dragPressBtn = nullptr;
                        button->setDown(false);
                        layoutStore->select(QStringLiteral("topbar"), id);
                        UiDragDrop::startDrag(button, QStringLiteral("topbar"), id,
                                              QString(), hotSpot);
                        return true;
                    }
                }
            }
        }

        if (watched == m_funcCard
            && (event->type() == QEvent::DragEnter
                || event->type() == QEvent::DragMove
                || event->type() == QEvent::DragLeave
                || event->type() == QEvent::Drop))
        {
            return handleFuncCardDrop(event);
        }
    }

    // 版本切换卡片：光晕层随卡片尺寸同步
    if (watched == m_editionCard && event->type() == QEvent::Resize) {
        QResizeEvent *re = static_cast<QResizeEvent *>(event);
        for (int i = 0; i < 3; ++i) {
            if (m_editionGlows[i])
                m_editionGlows[i]->setGeometry(0, 0, re->size().width(), re->size().height());
        }
        return false;
    }

    // 版本切换卡片：点击卡片任意区域（含子控件）弹出居中的版本选择窗口
    if (event->type() == QEvent::MouseButtonRelease && m_editionCard
        && (watched == m_editionCard
            || (watched->isWidgetType() && m_editionCard->isAncestorOf(static_cast<QWidget *>(watched))))) {
        if (UiLayoutStore::instance()->isEditMode())
            return true;
        emit editionSwitchRequested();
        return true;
    }

    if (watched == m_titleContainer && event->type() == QEvent::MouseButtonRelease)
    {
        if (UiLayoutStore::instance()->isEditMode())
            return true;
        emit searchClicked();
        return true;
    }
    return QWidget::eventFilter(watched, event);
}

QWidget* TopBar::createFuncCard()
{
    QWidget *card = new QWidget();
    card->setObjectName("funcCard");
    card->setFixedHeight(40);

    QHBoxLayout *layout = new QHBoxLayout(card);
    layout->setContentsMargins(6, 6, 6, 6);
    layout->setSpacing(2);
    m_funcCardLayout = layout;
    card->setAcceptDrops(false);
    card->installEventFilter(this);

    layout->addWidget(m_backButton);
    layout->addWidget(m_scrollToTopBtn);
    layout->addWidget(m_refreshBtn);

    // 扫码：只有手机端才有相机，也才用得上扫电脑上的登录二维码。
    // 桌面端连按钮都不创建（不是隐藏），所以左侧功能卡不会留下空位。
#if defined(BLOCKBOX_HAS_QR_CAMERA)
    if (Platform::isMobile()) {
        m_scanBtn = new QPushButton();
        m_scanBtn->setObjectName("topBarScanBtn");
        m_scanBtn->setIcon(ResourceManager::instance()->loadThemedIcon(":/Images/Icons/scan.svg"));
        m_scanBtn->setIconSize(QSize(18, 18));
        m_scanBtn->setFixedSize(28, 28);
        m_scanBtn->setToolTip(tr("扫描"));
        m_scanBtn->setAccessibleName(tr("扫描"));
        layout->addWidget(m_scanBtn);
    }
#endif

    // 编辑模式下这几个功能按钮可以拖拽排序（编辑开关本身不参与）
    const QList<QPushButton *> dragButtons = { m_backButton, m_scrollToTopBtn, m_refreshBtn };
    for (QPushButton *button : dragButtons) {
        if (button)
            button->installEventFilter(this);
    }
    if (m_scanBtn)
        m_scanBtn->installEventFilter(this);

    // 界面编辑开关固定在刷新按钮右边，由 applyButtonOrder 统一排入
    applyButtonOrder();

    return card;
}

void TopBar::applyButtonOrder()
{
    if (!m_funcCardLayout)
        return;

    const QStringList order = UiLayoutStore::instance()->topbarOrder();
    while (QLayoutItem *item = m_funcCardLayout->takeAt(0))
        delete item;

    auto addButton = [this](QPushButton *button) {
        if (button && m_funcCardLayout->indexOf(button) < 0)
            m_funcCardLayout->addWidget(button);
    };

    for (const QString &id : order) {
        if (id == QLatin1String("back"))
            addButton(m_backButton);
        else if (id == QLatin1String("scrollTop"))
            addButton(m_scrollToTopBtn);
        else if (id == QLatin1String("refresh"))
            addButton(m_refreshBtn);
        else if (id == QLatin1String("scan"))
            addButton(m_scanBtn);
    }

    // 旧配置可能没有某个按钮：补在末尾，别让按钮从界面上消失
    addButton(m_backButton);
    addButton(m_scrollToTopBtn);
    addButton(m_refreshBtn);
    addButton(m_scanBtn);

    // 编辑开关固定在刷新按钮右边；刷新按钮被挪走时它也跟着走
    if (m_editBtn) {
        const int refreshIndex = m_refreshBtn ? m_funcCardLayout->indexOf(m_refreshBtn) : -1;
        if (refreshIndex >= 0)
            m_funcCardLayout->insertWidget(refreshIndex + 1, m_editBtn);
        else
            m_funcCardLayout->addWidget(m_editBtn);
    }

    applyFunctionButtonVisibility();
}

void TopBar::applyFunctionButtonVisibility()
{
    UiLayoutStore *store = UiLayoutStore::instance();
    const bool editMode = store->isEditMode();
    auto apply = [store, editMode](QPushButton *button, const QString &id, bool normallyVisible) {
        if (!button)
            return;
        const bool hidden = store->isItemHidden(QStringLiteral("topbar"), id);
        button->setVisible(editMode || (!hidden && normallyVisible));
        const bool marker = hidden && editMode;
        if (button->property("editHidden").toBool() != marker) {
            button->setProperty("editHidden", marker);
            button->style()->unpolish(button);
            button->style()->polish(button);
        }
    };
    apply(m_backButton, QStringLiteral("back"), m_backButtonRequestedVisible);
    apply(m_scrollToTopBtn, QStringLiteral("scrollTop"), true);
    apply(m_refreshBtn, QStringLiteral("refresh"), true);
    apply(m_scanBtn, QStringLiteral("scan"), m_scanBtn != nullptr);
}

QString TopBar::funcButtonId(QPushButton *button) const
{
    if (!button)
        return QString();
    if (button == m_backButton)
        return QStringLiteral("back");
    if (button == m_scrollToTopBtn)
        return QStringLiteral("scrollTop");
    if (button == m_refreshBtn)
        return QStringLiteral("refresh");
    if (button == m_scanBtn)
        return QStringLiteral("scan");
    return QString();
}

bool TopBar::handleFuncCardDrop(QEvent *event)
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
        || payload.kind != QLatin1String("topbar"))
    {
        if (m_dropIndicator)
            m_dropIndicator->hideLine();
        return false;
    }

    QList<QWidget *> widgets;
    QStringList visibleIds;
    for (int i = 0; i < m_funcCardLayout->count(); ++i)
    {
        QLayoutItem *item = m_funcCardLayout->itemAt(i);
        QPushButton *button = item ? qobject_cast<QPushButton *>(item->widget()) : nullptr;
        if (!button || button == m_editBtn)
            continue;
        const QString id = funcButtonId(button);
        if (id.isEmpty() || button->isHidden())
            continue;
        widgets.append(button);
        visibleIds.append(id);
    }
    if (widgets.isEmpty())
    {
        if (m_dropIndicator)
            m_dropIndicator->hideLine();
        return false;
    }

    const UiDragDrop::FlowDropTarget target = UiDragDrop::flowDropTarget(widgets, pos);
    const int insertionIndex = UiDragDrop::flowInsertionIndex(target);

    if (event->type() == QEvent::DragEnter || event->type() == QEvent::DragMove)
    {
        if (!m_dropIndicator)
            m_dropIndicator = new UiDropIndicator(m_funcCard);
        m_dropIndicator->showLine(UiDragDrop::flowIndicatorRect(
            widgets, target, m_funcCard->rect()));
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
        QTimer::singleShot(0, this, [id, visibleIds, insertionIndex]() {
            UiLayoutStore::instance()->reorderItem(
                QStringLiteral("topbar"), QString(), id, visibleIds, insertionIndex);
        });
        return true;
    }

    return false;
}

void TopBar::applyEditLock(bool enabled)
{
    const bool interactive = !enabled;
    if (m_editionCard)
        m_editionCard->setEnabled(interactive);
    if (m_titleContainer)
        m_titleContainer->setEnabled(interactive);
    if (m_accountCard)
        m_accountCard->setEnabled(interactive);
    if (m_gameCard)
        m_gameCard->setEnabled(interactive);
}

void TopBar::handleFuncButtonClicked(const QString &id)
{
    UiLayoutStore *store = UiLayoutStore::instance();
    if (store->isEditMode()) {
        store->select(QStringLiteral("topbar"), id);
        return;
    }

    if (id == QLatin1String("back"))
        emit backClicked();
    else if (id == QLatin1String("scrollTop"))
        emit scrollToTopClicked();
    else if (id == QLatin1String("refresh"))
        emit refreshClicked();
    else if (id == QLatin1String("scan"))
        emit scanQrClicked();
}

void TopBar::updateFuncButtonHighlight()
{
    UiLayoutStore *store = UiLayoutStore::instance();
    const bool editing = store->isEditMode() && store->selectionKind() == QLatin1String("topbar");
    const QString selected = editing ? store->selectionId() : QString();

    struct FuncButton
    {
        const char *id;
        QPushButton *button;
    };
    const FuncButton buttons[] = {
        { "back", m_backButton },
        { "scrollTop", m_scrollToTopBtn },
        { "refresh", m_refreshBtn },
        { "scan", m_scanBtn },
    };

    for (const FuncButton &item : buttons) {
        if (!item.button)
            continue;
        const bool on = (selected == QLatin1String(item.id));
        if (item.button->property("editSelected").toBool() == on)
            continue;
        item.button->setProperty("editSelected", on);
        item.button->style()->unpolish(item.button);
        item.button->style()->polish(item.button);
    }
}

void TopBar::updateEditButtonState()
{
    if (!m_editBtn)
        return;
    const bool on = UiLayoutStore::instance()->isEditMode();
    if (m_editBtn->isChecked() == on)
        return;
    QSignalBlocker blocker(m_editBtn);
    m_editBtn->setChecked(on);
}

QWidget* TopBar::createEditionCard()
{
    QWidget *card = new QWidget();
    card->setObjectName("editionCard");
    card->setFixedHeight(40);
    card->setCursor(Qt::PointingHandCursor);
    card->setProperty("edition", GameEditionInfo::key(m_edition));
    card->setToolTip(tr("切换游戏版本（Java版 / 基岩版 / Rust版）"));
    card->setAccessibleName(tr("切换游戏版本"));
    card->installEventFilter(this);

    // 三种版本的主色光晕层（绝对定位铺满卡片，先创建 → 绘制于内容层之下）
    const char *glowNames[3] = { "editionGlowJava", "editionGlowBedrock", "editionGlowRust" };
    for (int i = 0; i < 3; ++i) {
        QLabel *glow = new QLabel(card);
        glow->setObjectName(QString::fromLatin1(glowNames[i]));
        glow->setAttribute(Qt::WA_TransparentForMouseEvents, true);
        glow->setGeometry(0, 0, 1, 1);
        auto *opacity = new QGraphicsOpacityEffect(glow);
        opacity->setOpacity(i == static_cast<int>(m_edition) ? 1.0 : 0.0);
        glow->setGraphicsEffect(opacity);
        m_editionGlows[i] = glow;
        m_editionGlowOpacities[i] = opacity;
    }

    QHBoxLayout *layout = new QHBoxLayout(card);
    layout->setContentsMargins(8, 4, 10, 4);
    layout->setSpacing(7);

    // 图标区：草方块 / 石块 / Horizon 官方图标三个图标叠放，切换时交叉淡入淡出
    QWidget *iconWrap = new QWidget(card);
    iconWrap->setObjectName("editionIconWrap");
    iconWrap->setFixedSize(18, 18);
    iconWrap->setAttribute(Qt::WA_TransparentForMouseEvents, true);

    const char *iconNames[3] = { "editionJavaIcon", "editionBedrockIcon", "editionRustIcon" };
    const GameEdition editions[3] = {
        GameEdition::Java, GameEdition::Bedrock, GameEdition::Rust
    };
    for (int i = 0; i < 3; ++i) {
        QLabel *icon = new QLabel(iconWrap);
        icon->setObjectName(QString::fromLatin1(iconNames[i]));
        icon->setFixedSize(18, 18);
        icon->setGeometry(0, 0, 18, 18);
        icon->setPixmap(ResourceManager::instance()
                            ->loadThemedIcon(GameEditionInfo::iconPath(editions[i]))
                            .pixmap(18, 18));
        icon->setAttribute(Qt::WA_TransparentForMouseEvents, true);
        auto *opacity = new QGraphicsOpacityEffect(icon);
        opacity->setOpacity(i == static_cast<int>(m_edition) ? 1.0 : 0.0);
        icon->setGraphicsEffect(opacity);
        m_editionIcons[i] = icon;
        m_editionIconOpacities[i] = opacity;
    }

    layout->addWidget(iconWrap);

    // 文字区：三个版本名纵向排列，用 52x20 的容器裁剪出「翻牌」效果
    m_editionTextWrap = new QWidget(card);
    m_editionTextWrap->setObjectName("editionTextWrap");
    m_editionTextWrap->setFixedSize(52, 20);
    m_editionTextWrap->setAttribute(Qt::WA_TransparentForMouseEvents, true);

    const char *textNames[3] = { "editionJavaText", "editionBedrockText", "editionRustText" };
    for (int i = 0; i < 3; ++i) {
        QLabel *text = new QLabel(GameEditionInfo::name(editions[i]), m_editionTextWrap);
        text->setObjectName(QString::fromLatin1(textNames[i]));
        text->setFixedSize(52, 20);
        text->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        text->setAttribute(Qt::WA_TransparentForMouseEvents, true);
        text->move(0, (i - static_cast<int>(m_edition)) * 20);
        m_editionTexts[i] = text;
    }

    layout->addWidget(m_editionTextWrap);

    // 状态圆点
    m_editionDot = new QLabel(card);
    m_editionDot->setObjectName("editionDot");
    m_editionDot->setFixedSize(8, 8);
    m_editionDot->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    m_editionDot->setProperty("edition", GameEditionInfo::key(m_edition));
    m_dotOpacity = new QGraphicsOpacityEffect(m_editionDot);
    m_dotOpacity->setOpacity(1.0);
    m_editionDot->setGraphicsEffect(m_dotOpacity);
    layout->addWidget(m_editionDot);

    layout->addStretch();

    return card;
}

void TopBar::updateEditionCard()
{
    applyEditionVisual(m_edition);
}

void TopBar::applyEditionVisual(GameEdition edition)
{
    if (!m_editionCard)
        return;

    const int current = static_cast<int>(edition);

    // 卡片与圆点的版本属性（QSS 属性选择器刷新边框/背景/圆点颜色）
    m_editionCard->setProperty("edition", GameEditionInfo::key(edition));
    m_editionCard->style()->unpolish(m_editionCard);
    m_editionCard->style()->polish(m_editionCard);

    // 无动画的终态同步（外部直接调用时使用，动画由 animateEditionSwitch 接管）
    for (int i = 0; i < 3; ++i) {
        const double opacity = (i == current) ? 1.0 : 0.0;
        if (m_editionGlowOpacities[i]) m_editionGlowOpacities[i]->setOpacity(opacity);
        if (m_editionIconOpacities[i]) m_editionIconOpacities[i]->setOpacity(opacity);
        if (m_editionIcons[i]) m_editionIcons[i]->move(0, 0);
        if (m_editionTexts[i]) m_editionTexts[i]->move(0, (i - current) * 20);
    }

    if (m_editionDot) {
        m_editionDot->setProperty("edition", GameEditionInfo::key(edition));
        m_editionDot->style()->unpolish(m_editionDot);
        m_editionDot->style()->polish(m_editionDot);
    }
    if (m_dotOpacity)
        m_dotOpacity->setOpacity(1.0);

    m_editionCard->setToolTip(
        tr("当前：%1 · 点击切换游戏版本").arg(GameEditionInfo::name(edition)));
    m_editionCard->setAccessibleName(
        tr("切换游戏版本，当前为%1").arg(GameEditionInfo::name(edition)));
}

void TopBar::setEdition(GameEdition edition, bool animate)
{
    if (!m_editionCard) {
        m_edition = edition;
        return;
    }

    if (m_edition == edition) {
        applyEditionVisual(edition);
        updateGameCardForEdition();
        return;
    }

    const GameEdition from = m_edition;
    m_edition = edition;

    if (animate)
        animateEditionSwitch(from, edition);
    else
        applyEditionVisual(edition);

    updateGameCardForEdition();
}

void TopBar::setJavaEdition(bool java)
{
    setEdition(java ? GameEdition::Java : GameEdition::Bedrock);
}

void TopBar::toggleEdition()
{
    emit editionSwitchRequested();
}

void TopBar::setEditionSwitchVisible(bool visible)
{
    if (!m_editionCard)
        return;

    m_editionCard->setVisible(visible);
}

void TopBar::setGameCardVisible(bool visible)
{
    if (m_gameCard)
        m_gameCard->setVisible(visible);
}

void TopBar::setBackButtonVisible(bool visible)
{
    m_backButtonRequestedVisible = visible;
    applyFunctionButtonVisibility();
}

void TopBar::triggerBack()
{
    // 与点返回按钮发出的信号完全一致：安卓返回手势借此走到各页面自己的返回逻辑，
    // 而不是绕过它们直接回首页（安装页、任务页、论坛页的返回去处各不相同）
    emit backClicked();
}

bool TopBar::hasBackHandler() const
{
    // 信号有没有接收者：指针式 / 字符串式连接都算在信号的方法索引上，这里一并能看到
    return receivers(SIGNAL(backClicked())) > 0;
}

void TopBar::animateEditionSwitch(GameEdition from, GameEdition to)
{
    Q_UNUSED(from);
    if (!m_editionCard)
        return;

    stopEditionAnimation();

    const int target = static_cast<int>(to);
    auto *group = new QParallelAnimationGroup(this);
    group->setDirection(QAbstractAnimation::Forward);

    // 光晕与图标：交叉淡入淡出
    for (int i = 0; i < 3; ++i) {
        if (m_editionGlowOpacities[i]) {
            QPropertyAnimation *glow = new QPropertyAnimation(m_editionGlowOpacities[i], "opacity");
            glow->setDuration(240);
            glow->setStartValue(m_editionGlowOpacities[i]->opacity());
            glow->setEndValue(i == target ? 1.0 : 0.0);
            glow->setEasingCurve(QEasingCurve::OutCubic);
            group->addAnimation(glow);
        }
        if (m_editionIconOpacities[i]) {
            QPropertyAnimation *icon = new QPropertyAnimation(m_editionIconOpacities[i], "opacity");
            icon->setDuration(220);
            icon->setStartValue(m_editionIconOpacities[i]->opacity());
            icon->setEndValue(i == target ? 1.0 : 0.0);
            icon->setEasingCurve(i == target ? QEasingCurve::OutCubic : QEasingCurve::InQuad);
            group->addAnimation(icon);
        }
        // 文字：整体上下翻动，目标版本滑到裁剪窗口正中
        if (m_editionTexts[i]) {
            QPropertyAnimation *text = new QPropertyAnimation(m_editionTexts[i], "pos");
            text->setDuration(240);
            text->setStartValue(m_editionTexts[i]->pos());
            text->setEndValue(QPoint(0, (i - target) * 20));
            text->setEasingCurve(QEasingCurve::OutCubic);
            group->addAnimation(text);
        }
    }

    // 状态圆点：弹跳强调（颜色由 QSS 属性选择器即时切换）
    if (m_dotOpacity) {
        QPropertyAnimation *dot = new QPropertyAnimation(m_dotOpacity, "opacity");
        dot->setDuration(300);
        dot->setStartValue(0.35);
        dot->setEndValue(1.0);
        dot->setEasingCurve(QEasingCurve::OutBack);
        group->addAnimation(dot);
    }

    // 边框、圆点颜色即时切到目标版本
    m_editionCard->setProperty("edition", GameEditionInfo::key(to));
    m_editionCard->style()->unpolish(m_editionCard);
    m_editionCard->style()->polish(m_editionCard);
    if (m_editionDot) {
        m_editionDot->setProperty("edition", GameEditionInfo::key(to));
        m_editionDot->style()->unpolish(m_editionDot);
        m_editionDot->style()->polish(m_editionDot);
    }

    connect(group, &QParallelAnimationGroup::finished, this, [this]() {
        m_editionAnimating = false;
        m_editionAnimGroup = nullptr;
        applyEditionVisual(m_edition);
    });

    m_editionAnimGroup = group;
    m_editionAnimating = true;
    group->start(QAbstractAnimation::DeleteWhenStopped);
}

void TopBar::stopEditionAnimation()
{
    if (m_editionAnimGroup) {
        disconnect(m_editionAnimGroup.data(), &QParallelAnimationGroup::finished, this, nullptr);
        m_editionAnimGroup->stop();
        m_editionAnimGroup->deleteLater();
        m_editionAnimGroup = nullptr;
    }
    m_editionAnimating = false;
}

QWidget* TopBar::createAccountCard()
{
    QWidget *card = new QWidget();
    card->setObjectName("accountCard");
    card->setFixedHeight(40);

    QHBoxLayout *layout = new QHBoxLayout(card);
    layout->setContentsMargins(10, 6, 6, 6);
    layout->setSpacing(6);

    m_accountAvatar = new QPushButton();
    m_accountAvatar->setObjectName("accountAvatar");
    m_accountAvatar->setFixedSize(28, 28);
    m_accountAvatar->setIconSize(QSize(28, 28));
    m_accountAvatar->setCheckable(true);
    m_accountAvatar->setToolTip(tr("账户管理"));

    m_accountNameLabel = new QPushButton(tr("未登录"));
    m_accountNameLabel->setObjectName("accountNameLabel");
    m_accountNameLabel->setFlat(true);
    m_accountNameLabel->setCursor(Qt::PointingHandCursor);

    m_forumQuickSection = createForumQuickSection();

    layout->addWidget(m_accountAvatar);
    layout->addWidget(m_accountNameLabel);
    layout->addWidget(m_forumQuickSection);

    return card;
}

QWidget* TopBar::createForumQuickSection()
{
    QWidget *section = new QWidget();
    section->setObjectName("forumQuickSection");
    section->setFixedHeight(28);

    QHBoxLayout *layout = new QHBoxLayout(section);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(2);

    // 顶栏只保留图标：文字仅作为悬停提示与无障碍名称，不再占按钮宽度
    m_forumNotifyBtn = new QPushButton(section);
    m_forumNotifyBtn->setObjectName("forumNotifyButton");
    m_forumNotifyBtn->setIcon(ResourceManager::instance()->loadThemedIcon(":/Images/Icons/topbar_notify.svg"));
    m_forumNotifyBtn->setIconSize(QSize(18, 18));
    m_forumNotifyBtn->setFixedSize(28, 28);
    m_forumNotifyBtn->setCursor(Qt::PointingHandCursor);
    m_forumNotifyBtn->setToolTip(tr("系统消息"));
    m_forumNotifyBtn->setAccessibleName(tr("系统消息"));
    m_forumNotifyBtn->setFlat(true);

    m_forumChatBtn = new QPushButton(section);
    m_forumChatBtn->setObjectName("forumChatButton");
    m_forumChatBtn->setIcon(ResourceManager::instance()->loadThemedIcon(":/Images/Icons/topbar_chat.svg"));
    m_forumChatBtn->setIconSize(QSize(18, 18));
    m_forumChatBtn->setFixedSize(28, 28);
    m_forumChatBtn->setCursor(Qt::PointingHandCursor);
    m_forumChatBtn->setToolTip(tr("好友与私信"));
    m_forumChatBtn->setAccessibleName(tr("聊天"));
    m_forumChatBtn->setFlat(true);

    layout->addWidget(m_forumNotifyBtn);
    layout->addWidget(m_forumChatBtn);

    return section;
}

QWidget* TopBar::createGameCard()
{
    QWidget *card = new QWidget();
    card->setObjectName("gameCard");
    card->setFixedHeight(40);

    QHBoxLayout *layout = new QHBoxLayout(card);
    layout->setContentsMargins(10, 4, 10, 4);
    layout->setSpacing(4);

    m_instanceName = tr("未选择实例");
    m_instanceNameLabel = new QLabel(m_instanceName);
    m_instanceNameLabel->setObjectName("instanceNameLabel");
    m_instanceNameLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_instanceNameLabel->setToolTip(m_instanceName);

    m_instanceSelectBtn = new QPushButton();
    m_instanceSelectBtn->setObjectName("instanceSelectBtn");
    m_instanceSelectBtn->setIcon(ResourceManager::instance()->loadThemedIcon(ResourceManager::IconType::InstanceSelect));
    m_instanceSelectBtn->setIconSize(QSize(16, 16));
    m_instanceSelectBtn->setFixedSize(24, 24);
    m_instanceSelectBtn->setCheckable(true);
    m_instanceSelectBtn->setToolTip(tr("选择实例"));

    m_instanceSettingsBtn = new QPushButton();
    m_instanceSettingsBtn->setObjectName("instanceSettingsBtn");
    m_instanceSettingsBtn->setIcon(ResourceManager::instance()->loadThemedIcon(ResourceManager::IconType::InstanceSettings));
    m_instanceSettingsBtn->setIconSize(QSize(16, 16));
    m_instanceSettingsBtn->setFixedSize(24, 24);
    m_instanceSettingsBtn->setCheckable(true);
    m_instanceSettingsBtn->setToolTip(tr("实例设置"));

    m_instanceAssistantBtn = new QPushButton();
    m_instanceAssistantBtn->setObjectName("instanceAssistantBtn");
    m_instanceAssistantBtn->setIcon(ResourceManager::instance()->loadThemedIcon(":/Images/Icons/instance_assistant.svg"));
    m_instanceAssistantBtn->setIconSize(QSize(16, 16));
    m_instanceAssistantBtn->setFixedSize(24, 24);
    m_instanceAssistantBtn->setCheckable(true);
    m_instanceAssistantBtn->setToolTip(tr("实例助手"));

#ifdef PLATFORM_ANDROID
    // 安卓版：顶栏不显示实例助手入口，改为游戏内悬浮图标（见 MainWindow 中的 GameFloatingIcon）
    m_instanceAssistantBtn->hide();
#endif

    m_launchGameBtn = new QPushButton(tr("启动游戏"));
    m_launchGameBtn->setObjectName("launchGameBtn");
    m_launchGameBtn->setFixedHeight(32);

    layout->addWidget(m_instanceNameLabel);
    layout->addWidget(m_instanceSelectBtn);
    layout->addWidget(m_instanceSettingsBtn);
    layout->addWidget(m_instanceAssistantBtn);
    layout->addWidget(m_launchGameBtn);

    return card;
}

QWidget* TopBar::createWindowControlCard()
{
#ifdef Q_OS_ANDROID
    // 安卓端直接不建：不建卡片、不建按钮，也不给主窗口留位置
    return nullptr;
#else
    QWidget *card = new QWidget();
    card->setObjectName("windowControlCard");
    card->setFixedHeight(40);

    QHBoxLayout *layout = new QHBoxLayout(card);
    layout->setContentsMargins(6, 6, 6, 6);
    layout->setSpacing(4);

    layout->addWidget(m_minimizeBtn);
    layout->addWidget(m_maximizeBtn);
    layout->addWidget(m_closeBtn);

    return card;
#endif
}

void TopBar::initWindowControls()
{
    m_minimizeBtn = new QPushButton();
    m_maximizeBtn = new QPushButton();
    m_closeBtn = new QPushButton();

    applyPlatformStyle();

    m_minimizeBtn->setToolTip(tr("最小化"));
    m_maximizeBtn->setToolTip(tr("最大化"));
    m_closeBtn->setToolTip(tr("关闭"));

    m_minimizeBtn->setFixedSize(28, 28);
    m_maximizeBtn->setFixedSize(28, 28);
    m_closeBtn->setFixedSize(28, 28);

    m_minimizeBtn->setIconSize(QSize(16, 16));
    m_maximizeBtn->setIconSize(QSize(16, 16));
    m_closeBtn->setIconSize(QSize(16, 16));
}

void TopBar::applyPlatformStyle()
{
    // 所有平台统一使用 SVG 图标，通过 loadThemedIcon 自动适配主题色
    QIcon minimizeIcon = ResourceManager::instance()->loadThemedIcon(":/Images/Icons/window_minimize.svg");
    QIcon maximizeIcon = ResourceManager::instance()->loadThemedIcon(":/Images/Icons/window_maximize.svg");
    QIcon closeIcon    = ResourceManager::instance()->loadThemedIcon(":/Images/Icons/window_close.svg");

#ifdef PLATFORM_WINDOWS
    {
        m_minimizeBtn->setObjectName("minimizeBtn");
        m_maximizeBtn->setObjectName("maximizeBtn");
        m_closeBtn->setObjectName("closeBtn");
    }
#elif defined(PLATFORM_MAC)
    {
        m_minimizeBtn->setObjectName("macMinimizeBtn");
        m_maximizeBtn->setObjectName("macMaximizeBtn");
        m_closeBtn->setObjectName("macCloseBtn");
    }
#elif defined(PLATFORM_LINUX)
    {
        m_minimizeBtn->setObjectName("linuxMinimizeBtn");
        m_maximizeBtn->setObjectName("linuxMaximizeBtn");
        m_closeBtn->setObjectName("linuxCloseBtn");
    }
#elif defined(PLATFORM_HARMONY)
    {
        m_minimizeBtn->setObjectName("harmonyMinimizeBtn");
        m_maximizeBtn->setObjectName("harmonyMaximizeBtn");
        m_closeBtn->setObjectName("harmonyCloseBtn");
    }
#else
    {
        m_minimizeBtn->setObjectName("defaultMinimizeBtn");
        m_maximizeBtn->setObjectName("defaultMaximizeBtn");
        m_closeBtn->setObjectName("defaultCloseBtn");
    }
#endif

    m_minimizeBtn->setIcon(minimizeIcon);
    m_maximizeBtn->setIcon(maximizeIcon);
    m_closeBtn->setIcon(closeIcon);
}

void TopBar::setStatusText(const QString &text)
{
    Q_UNUSED(text);
}

void TopBar::setInstanceName(const QString &name)
{
    m_instanceName = name;
    // Java 版实例名只在 Java 版下显示：基岩版 / Rust 版有自己的实例名，
    // 切版本后残留的 Java 实例赋值不能把当前版本的名字盖掉
    if (m_instanceNameLabel && m_edition == GameEdition::Java) {
        m_instanceNameLabel->setToolTip(name);
        updateInstanceNameElision();
    }
}

void TopBar::setBedrockInstanceName(const QString &name)
{
    m_bedrockInstanceName = name;
    if (m_edition == GameEdition::Bedrock)
        updateGameCardForEdition();
}

void TopBar::setRustInstanceName(const QString &name)
{
    m_rustInstanceName = name;
    if (m_edition == GameEdition::Rust)
        updateGameCardForEdition();
}

void TopBar::updateGameCardForEdition()
{
    if (!m_gameCard)
        return;

    const bool java = (m_edition == GameEdition::Java);
    const bool bedrock = (m_edition == GameEdition::Bedrock);
    const bool rust = (m_edition == GameEdition::Rust);

    if (m_instanceSelectBtn) {
        m_instanceSelectBtn->setVisible(java || bedrock || rust);
        m_instanceSelectBtn->setToolTip(java ? tr("选择实例")
                                             : (bedrock ? tr("选择基岩版实例")
                                                        : tr("选择 Rust 版实例")));
    }
    if (m_instanceSettingsBtn) {
        m_instanceSettingsBtn->setVisible(java || bedrock || rust);
        m_instanceSettingsBtn->setToolTip(java ? tr("实例设置")
                                               : (bedrock ? tr("基岩版实例设置")
                                                          : tr("Rust 版实例设置")));
    }
    if (m_launchGameBtn)
        m_launchGameBtn->setVisible(java || bedrock || rust);

    if (m_instanceAssistantBtn) {
#ifdef PLATFORM_ANDROID
        // 安卓：入口在游戏内悬浮图标上（见 MainWindow 中的 GameFloatingIcon）
        m_instanceAssistantBtn->setVisible(false);
#else
        // Java 版助手入口已挪到底部「启动游戏」任务卡上；基岩版没有启动任务卡，顶栏保留
        m_instanceAssistantBtn->setVisible(bedrock);
#endif
    }

    if (java) {
        if (m_instanceNameLabel) {
            m_instanceNameLabel->setToolTip(m_instanceName);
            updateInstanceNameElision();
        }
    } else if (bedrock) {
        // 基岩版：实例名显示当前激活的基岩版实例名，否则显示“基岩版”
        if (m_instanceNameLabel) {
            const QString text = m_bedrockInstanceName.isEmpty() ? tr("基岩版") : m_bedrockInstanceName;
            m_instanceNameLabel->setText(text);
            m_instanceNameLabel->setToolTip(text);
        }
    } else {
        // Rust 版：显示当前激活的 Rust 实例名，没有实例时退回版本名
        if (m_instanceNameLabel) {
            const QString text = m_rustInstanceName.isEmpty() ? tr("Rust 版") : m_rustInstanceName;
            m_instanceNameLabel->setText(text);
            m_instanceNameLabel->setToolTip(text);
        }
    }
}

void TopBar::setMainTitle()
{
    m_titleText = tr("方块盒子");
    m_searchHint = tr("搜索所有内容");
    m_showingHint = false;
    stopTitleAnimation();
    if (m_titleRotateTimer) m_titleRotateTimer->start();
    updateTitleElision();
    setBackButtonVisible(false);
}

void TopBar::setSettingsTitle()
{
    m_titleText = tr("方块盒子>设置");
    m_searchHint = tr("搜索设置项以及其他内容");
    m_showingHint = false;
    stopTitleAnimation();
    if (m_titleRotateTimer) m_titleRotateTimer->start();
    updateTitleElision();
    setBackButtonVisible(true);
}

void TopBar::setResourcesTitle()
{
    m_titleText = tr("方块盒子>资源");
    m_searchHint = tr("搜索资源以及其他内容");
    m_showingHint = false;
    stopTitleAnimation();
    if (m_titleRotateTimer) m_titleRotateTimer->start();
    updateTitleElision();
    setBackButtonVisible(true);
}

void TopBar::setInstanceSelectTitle()
{
    m_titleText = tr("方块盒子>选择实例");
    m_searchHint = tr("搜索实例以及其他内容");
    m_showingHint = false;
    stopTitleAnimation();
    if (m_titleRotateTimer) m_titleRotateTimer->start();
    updateTitleElision();
    setBackButtonVisible(true);
}

void TopBar::setAccountManageTitle()
{
    m_titleText = tr("方块盒子>账户管理");
    m_searchHint = tr("搜索账户以及其他内容");
    m_showingHint = false;
    stopTitleAnimation();
    if (m_titleRotateTimer) m_titleRotateTimer->start();
    updateTitleElision();
    setBackButtonVisible(true);
}

void TopBar::setAddAccountTitle()
{
    m_titleText = tr("方块盒子>账户管理>添加账户");
    m_searchHint = tr("搜索账户以及其他内容");
    m_showingHint = false;
    stopTitleAnimation();
    if (m_titleRotateTimer) m_titleRotateTimer->start();
    updateTitleElision();
    setBackButtonVisible(true);
}

void TopBar::setLaunchDetailsTitle()
{
    m_titleText = tr("方块盒子>启动详情");
    m_searchHint = tr("搜索启动详情以及其他内容");
    m_showingHint = false;
    stopTitleAnimation();
    if (m_titleRotateTimer) m_titleRotateTimer->start();
    updateTitleElision();
    setBackButtonVisible(true);
}

void TopBar::setTaskListTitle()
{
    m_titleText = tr("方块盒子>任务列表");
    m_searchHint = tr("搜索任务以及其他内容");
    m_showingHint = false;
    stopTitleAnimation();
    if (m_titleRotateTimer) m_titleRotateTimer->start();
    updateTitleElision();
    setBackButtonVisible(true);
}

void TopBar::setTitle(const QString &title)
{
    m_titleText = tr("方块盒子>%1").arg(title);
    setSearchHintForTitle(title);
    m_showingHint = false;
    stopTitleAnimation();
    if (m_titleRotateTimer) m_titleRotateTimer->start();
    updateTitleElision();
    setBackButtonVisible(true);
}

void TopBar::updateTitleElision()
{
    QString displayText = m_showingHint && !m_searchHint.isEmpty() ? m_searchHint : m_titleText;

    QFontMetrics fm(m_titleLabel->font());
    int availableWidth = m_titleLabel->width() - 32; // 16px padding on each side
    if (availableWidth < 10)
        availableWidth = 10;
    int textWidth = fm.horizontalAdvance(displayText);
    if (textWidth <= availableWidth) {
        m_titleLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        m_titleLabel->setText(displayText);
    } else {
        m_titleLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_titleLabel->setText(fm.elidedText(displayText, Qt::ElideLeft, availableWidth));
    }
}

void TopBar::rotateTitleText()
{
    if (m_searchHint.isEmpty())
        return;
    animateTitleSwitch();
}

void TopBar::animateTitleSwitch()
{
    if (m_titleAnimating || !m_titleOpacityEffect)
        return;
    m_titleAnimating = true;

    auto *group = new QSequentialAnimationGroup(this);

    // Phase 1: fade out current text (200ms)
    auto *fadeOut = new QPropertyAnimation(m_titleOpacityEffect, "opacity");
    fadeOut->setDuration(200);
    fadeOut->setStartValue(1.0);
    fadeOut->setEndValue(0.0);
    fadeOut->setEasingCurve(QEasingCurve::InQuad);
    group->addAnimation(fadeOut);

    // Switch the displayed text when opacity is at the lowest point
    connect(fadeOut, &QPropertyAnimation::finished, this, [this]() {
        m_showingHint = !m_showingHint;
        updateTitleElision();
    });

    // Phase 2: fade in the new text (300ms)
    auto *fadeIn = new QPropertyAnimation(m_titleOpacityEffect, "opacity");
    fadeIn->setDuration(300);
    fadeIn->setStartValue(0.0);
    fadeIn->setEndValue(1.0);
    fadeIn->setEasingCurve(QEasingCurve::OutQuad);
    group->addAnimation(fadeIn);

    connect(group, &QSequentialAnimationGroup::finished, this, [this]() {
        m_titleAnimating = false;
        m_titleAnimGroup = nullptr;
    });

    m_titleAnimGroup = group;
    group->start(QAbstractAnimation::DeleteWhenStopped);
}

void TopBar::stopTitleAnimation()
{
    if (m_titleAnimGroup) {
        disconnect(m_titleAnimGroup.data(), &QSequentialAnimationGroup::finished, this, nullptr);
        m_titleAnimGroup->stop();
        m_titleAnimGroup->deleteLater();
        m_titleAnimGroup = nullptr;
    }
    m_titleAnimating = false;
    if (m_titleOpacityEffect)
        m_titleOpacityEffect->setOpacity(1.0);
}

void TopBar::setSearchHintForTitle(const QString &title)
{
    // Infer search hint from the page title prefix
    if (title.contains(tr("设置")))
        m_searchHint = tr("搜索设置项以及其他内容");
    else if (title.contains(tr("资源")))
        m_searchHint = tr("搜索资源以及其他内容");
    else if (title.contains(tr("实例")))
        m_searchHint = tr("搜索实例以及其他内容");
    else if (title.contains(tr("账户")))
        m_searchHint = tr("搜索账户以及其他内容");
    else if (title.contains(tr("任务")))
        m_searchHint = tr("搜索任务以及其他内容");
    else if (title.contains(tr("AI"), Qt::CaseInsensitive))
        m_searchHint = tr("搜索AI助手以及其他内容");
    else if (title.contains(tr("启动")))
        m_searchHint = tr("搜索启动详情以及其他内容");
    else
        m_searchHint = tr("搜索相关内容");
}

void TopBar::updateInstanceNameElision()
{
    if (!m_instanceNameLabel)
        return;
    // 窗口缩放也会走到这里：基岩版 / Rust 版的名字由 updateGameCardForEdition
    // 按各自实例维护，不能拿 Java 的 m_instanceName 重新写一遍标签
    if (m_edition != GameEdition::Java)
        return;
    QFontMetrics fm(m_instanceNameLabel->font());
    int availableWidth = m_instanceNameLabel->width();
    if (availableWidth < 10)
        availableWidth = 10;
    m_instanceNameLabel->setText(fm.elidedText(m_instanceName, Qt::ElideRight, availableWidth));
}

void TopBar::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    updateTitleElision();
    updateInstanceNameElision();
}

void TopBar::setAccountName(const QString &name)
{
    m_accountFullName = name;
    if (!m_accountNameLabel) return;

    // 账户昵称可能很长，超出卡片宽度时省略，完整名字放在悬停提示里
    const QFontMetrics metrics(m_accountNameLabel->font());
    m_accountNameLabel->setText(metrics.elidedText(name, Qt::ElideRight, 180));
    m_accountNameLabel->setToolTip(name);
}

void TopBar::setAccountAvatarPlaceholder(const QString &name)
{
    if (!m_accountAvatar)
        return;

    constexpr int size = 28;

    // 品牌色打底 + 名称首字母：方块盒子账户没设置头像、或头像还在下载时先显示这个
    QColor background(ThemeManager::instance()->currentThemeColor());
    if (!background.isValid())
        background = QColor(QStringLiteral("#2e7d32"));

    QPixmap placeholder(size, size);
    placeholder.fill(Qt::transparent);

    QPainter painter(&placeholder);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(Qt::NoPen);
    painter.setBrush(background);
    painter.drawRoundedRect(QRectF(0, 0, size, size), 6, 6);

    const QString trimmed = name.trimmed();
    const QString letter = trimmed.isEmpty() ? QStringLiteral("?") : trimmed.left(1).toUpper();

    QFont font = m_accountAvatar->font();
    font.setPixelSize(15);
    font.setBold(true);
    painter.setFont(font);
    // 亮色底用深字、深色底用白字，保证首字母看得清
    painter.setPen(background.lightness() > 160 ? QColor(QStringLiteral("#10240f")) : QColor(Qt::white));
    painter.drawText(placeholder.rect(), Qt::AlignCenter, letter);
    painter.end();

    m_accountAvatar->setIcon(QIcon(placeholder));
    m_accountAvatar->setIconSize(QSize(size, size));
}

void TopBar::clearAccountAvatar()
{
    if (m_accountAvatar)
        m_accountAvatar->setIcon(QIcon());
}

void TopBar::setAccountToolTip(const QString &text)
{
    // 名称按钮的悬停提示保留完整账户名，这里只改头像按钮
    if (m_accountAvatar) m_accountAvatar->setToolTip(text);
}

QString TopBar::accountName() const
{
    return m_accountFullName;
}

void TopBar::setAccountAvatar(const QPixmap &pixmap)
{
    if (!m_accountAvatar || pixmap.isNull())
        return;

    const int size = 28;

    // 皮肤头像本身为正方形，铺满后按圆角路径裁剪出带圆角的头像
    QPixmap rounded(size, size);
    rounded.fill(Qt::transparent);

    QPainter painter(&rounded);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

    QPainterPath clipPath;
    clipPath.addRoundedRect(0, 0, size, size, 6, 6);
    painter.setClipPath(clipPath);
    painter.drawPixmap(rounded.rect(), pixmap.scaled(size, size, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation));
    painter.end();

    m_accountAvatar->setIcon(QIcon(rounded));
    m_accountAvatar->setIconSize(QSize(size, size));
}

void TopBar::setAccountCardVisible(bool visible)
{
    if (!m_accountCard) return;
    m_accountCard->setVisible(visible);
}

void TopBar::setWindowControlCardVisible(bool visible)
{
    // 安卓端压根没建这张卡片（见 createWindowControlCard），各页面的调用在这里
    // 自然变成空操作，不会再出现「某个页面又把按钮请回来」的情况
    if (!m_windowControlCard) return;
    m_windowControlCard->setVisible(visible);
}

void TopBar::setForumCardVisible(bool visible)
{
    if (m_forumQuickSection) m_forumQuickSection->setVisible(visible);
}

void TopBar::setInstanceSettingsSelected(bool selected)
{
    if (m_instanceSettingsBtn) m_instanceSettingsBtn->setChecked(selected);
}

void TopBar::setInstanceSelectSelected(bool selected)
{
    if (m_instanceSelectBtn) m_instanceSelectBtn->setChecked(selected);
}

void TopBar::setAccountSelected(bool selected)
{
    if (m_accountAvatar) m_accountAvatar->setChecked(selected);
    if (m_accountCard) {
        m_accountCard->setProperty("selected", selected);
        m_accountCard->style()->unpolish(m_accountCard);
        m_accountCard->style()->polish(m_accountCard);
    }
}
