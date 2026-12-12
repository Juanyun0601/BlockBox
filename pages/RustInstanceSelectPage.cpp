/**
 * @file   RustInstanceSelectPage.cpp
 * @brief  Rust 版（Horizon）实例选择页实现
 * @author BlockBox Team
 * @date   2026-12-06
 */
#include "RustInstanceSelectPage.h"

#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QEvent>
#include <QFileInfo>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QListWidgetItem>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QTimer>
#include <QUrl>
#include <QtConcurrent/QtConcurrentRun>

#include "components/AppInputDialog.h"
#include "components/AppMessageBox.h"
#include "components/MasonryContentCard.h"
#include "components/NotificationManager.h"
#include "utils/IconHelper.h"
#include "utils/ThemeManager.h"
#include "utils/horizon/HorizonHealth.h"
#include "utils/horizon/HorizonPaths.h"

namespace {
const QColor kRustAccent(QStringLiteral("#EA580C")); // 锈橙色，与版本入口一致
}

RustInstanceSelectPage::RustInstanceSelectPage(QWidget *parent)
    : QWidget(parent)
{
    initUI();
    refresh();

    connect(&m_sizeWatcher, &QFutureWatcher<QMap<QString, qint64>>::finished,
            this, &RustInstanceSelectPage::onAsyncSizesCalculated);
    connect(HorizonInstanceManager::instance(), &HorizonInstanceManager::changed,
            this, &RustInstanceSelectPage::onManagerChanged);
}

void RustInstanceSelectPage::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    refresh();
    QTimer::singleShot(0, this, [this]() { updateLeftBubbleGeometry(); });
}

void RustInstanceSelectPage::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    updateLeftBubbleGeometry();
}

void RustInstanceSelectPage::updateLeftBubbleGeometry()
{
    if (!m_leftWidget)
        return;
    const int x = kBubbleMargin;
    const int y = kBubbleMargin;
    const int h = qMax(120, height() - 2 * kBubbleMargin);
    m_leftWidget->setGeometry(x, y, kBubbleWidth, h);
    m_leftWidget->raise();
}

void RustInstanceSelectPage::initUI()
{
    m_mainLayout = new QHBoxLayout(this);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);
    m_mainLayout->setSpacing(0);

    initLeftSidebar();
    initRightMainBar();

    m_leftWidget = new QWidget(this);
    m_leftWidget->setObjectName("instanceLeftSidebar");
    m_leftWidget->setLayout(m_leftLayout);
    m_leftWidget->setAttribute(Qt::WA_StyledBackground);
    m_leftWidget->setFixedWidth(kBubbleWidth);

    auto *shadow = new QGraphicsDropShadowEffect(m_leftWidget);
    shadow->setBlurRadius(20);
    shadow->setOffset(0, 4);
    shadow->setColor(QColor(0, 0, 0, 50));
    m_leftWidget->setGraphicsEffect(shadow);

    m_mainLayout->setContentsMargins(kBubbleWidth + kBubbleMargin, 0, 0, 0);

    QWidget *rightWidget = new QWidget();
    rightWidget->setLayout(m_rightLayout);
    rightWidget->setMinimumWidth(600);
    m_mainLayout->addWidget(rightWidget, 1);
    m_mainLayout->setStretchFactor(rightWidget, 1);

    m_folderHighlight = new QWidget(m_leftWidget);
    m_folderHighlight->setObjectName("instanceFolderHighlight");
    m_folderHighlight->setVisible(false);
    m_folderHighlight->setAttribute(Qt::WA_TransparentForMouseEvents, true);
}

void RustInstanceSelectPage::initLeftSidebar()
{
    m_leftLayout = new QVBoxLayout();
    m_leftLayout->setContentsMargins(8, 12, 8, 12);
    m_leftLayout->setSpacing(6);

    QLabel *sectionTitle = new QLabel(tr("Rust 版实例"));
    sectionTitle->setObjectName("instanceSidebarSectionTitle");
    m_leftLayout->addWidget(sectionTitle);

    QPushButton *allBtn = new QPushButton(tr("全部实例"));
    allBtn->setObjectName("instanceFolderNavBtn");
    allBtn->setFixedHeight(34);
    allBtn->setCheckable(true);
    allBtn->setChecked(true);
    allBtn->setCursor(Qt::PointingHandCursor);
    allBtn->setIconSize(QSize(16, 16));
    allBtn->setIcon(IconHelper::loadColoredIcon(":/Images/Icons/edition_rust.svg", kRustAccent, 16));
    m_leftLayout->addWidget(allBtn);

    m_leftLayout->addItem(new QSpacerItem(0, 0, QSizePolicy::Fixed, QSizePolicy::Expanding));

    QFrame *bottomSeparator = new QFrame();
    bottomSeparator->setObjectName("instanceSidebarSeparator");
    bottomSeparator->setFixedHeight(1);
    m_leftLayout->addWidget(bottomSeparator);

    QPushButton *dataDirBtn = new QPushButton(tr("打开数据目录"));
    dataDirBtn->setObjectName("instanceBindFolderBtn");
    dataDirBtn->setFixedHeight(34);
    dataDirBtn->setIconSize(QSize(16, 16));
    dataDirBtn->setIcon(IconHelper::loadColoredIcon(":/Images/Icons/nav_folder.svg", QColor("#666666"), 16));
    dataDirBtn->setCursor(Qt::PointingHandCursor);
    m_leftLayout->addWidget(dataDirBtn);
    connect(dataDirBtn, &QPushButton::clicked, this, &RustInstanceSelectPage::onOpenDataDirClicked);

    QTimer::singleShot(0, this, [this, allBtn]() { slideHighlightTo(allBtn); });
}

void RustInstanceSelectPage::slideHighlightTo(QPushButton *target)
{
    if (!target || !m_folderHighlight)
        return;
    const QRect endRect = target->geometry();
    if (!endRect.isValid() || endRect.width() <= 0) {
        QPushButton *btn = target;
        QTimer::singleShot(0, this, [this, btn]() { slideHighlightTo(btn); });
        return;
    }
    m_folderHighlight->setVisible(true);
    m_folderHighlight->setGeometry(endRect);
}

void RustInstanceSelectPage::initRightMainBar()
{
    m_rightLayout = new QVBoxLayout();
    m_rightLayout->setContentsMargins(10, 10, 10, 10);
    m_rightLayout->setSpacing(10);

    m_topLayout = new QHBoxLayout();
    m_topLayout->setContentsMargins(0, 0, 0, 10);
    m_topLayout->setSpacing(10);

    m_viewSwitch = new ContentViewSwitch(this);
    m_viewSwitch->setViewMode(ContentViewSwitch::loadPersisted("rust_instance_select",
                                                              ContentViewSwitch::List));
    m_viewMode = static_cast<int>(m_viewSwitch->viewMode());
    connect(m_viewSwitch, &ContentViewSwitch::viewModeChanged,
            this, &RustInstanceSelectPage::onViewModeChanged);
    m_topLayout->addWidget(m_viewSwitch);
    m_topLayout->addStretch();

    QPushButton *buildsBtn = new QPushButton(tr("版本与更新"));
    buildsBtn->setObjectName("instanceActionBtn");
    QPushButton *newBtn = new QPushButton(tr("新建实例"));
    newBtn->setObjectName("instanceActionBtn");
    m_topLayout->addWidget(buildsBtn);
    m_topLayout->addWidget(newBtn);
    m_rightLayout->addLayout(m_topLayout);

    connect(buildsBtn, &QPushButton::clicked, this, &RustInstanceSelectPage::manageBuildsRequested);
    connect(newBtn, &QPushButton::clicked, this, &RustInstanceSelectPage::onCreateInstanceClicked);

    QFrame *separator = new QFrame();
    separator->setObjectName("instanceListSeparator");
    separator->setFrameShape(QFrame::HLine);
    separator->setFrameShadow(QFrame::Sunken);
    m_rightLayout->addWidget(separator);

    QWidget *scrollContainer = new QWidget();
    scrollContainer->setObjectName("instanceContainer");

    m_instanceListWidget = new QListWidget();
    m_instanceListWidget->setObjectName("instanceListWidget");
    m_instanceListWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    m_instanceListWidget->setUniformItemSizes(true);
    m_instanceListWidget->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_instanceListWidget->setMovement(QListView::Static);
    m_instanceListWidget->setViewMode(QListView::ListMode);
    m_instanceListWidget->setSpacing(8);

    m_masonryContainer = new QWidget();
    m_masonryContainer->setObjectName("instanceMasonryContainer");
    m_masonryLayout = new MasonryLayout(m_masonryContainer, 0, 12, 12);
    m_masonryLayout->setContentsMargins(0, 0, 0, 0);

    m_emptyState = new QWidget();
    QVBoxLayout *emptyLayout = new QVBoxLayout(m_emptyState);
    emptyLayout->setContentsMargins(32, 48, 32, 48);
    QLabel *emptyLabel = new QLabel(
        tr("还没有 Rust 版实例\n先在「版本与更新」里装好运行时和游戏版本，再回来新建实例。"),
        m_emptyState);
    emptyLabel->setObjectName("sectionSubtitle");
    emptyLabel->setAlignment(Qt::AlignCenter);
    emptyLayout->addStretch();
    emptyLayout->addWidget(emptyLabel);
    emptyLayout->addStretch();

    m_viewStack = new QStackedWidget();
    m_viewStack->addWidget(m_instanceListWidget);
    m_viewStack->addWidget(m_masonryContainer);
    m_viewStack->addWidget(m_emptyState);
    m_viewStack->setCurrentIndex(m_viewMode == ContentViewSwitch::Masonry ? 1 : 0);

    QVBoxLayout *scrollLayout = new QVBoxLayout(scrollContainer);
    scrollLayout->setContentsMargins(0, 0, 0, 0);
    scrollLayout->addWidget(m_viewStack);
    m_rightLayout->addWidget(scrollContainer, 1);

    connect(m_instanceListWidget, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
        const QString id = item->data(Qt::UserRole).toString();
        if (!id.isEmpty())
            launchInstance(id);
    });
    m_instanceListWidget->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_instanceListWidget, &QListWidget::customContextMenuRequested, this,
            [this](const QPoint &pos) {
        QListWidgetItem *item = m_instanceListWidget->itemAt(pos);
        if (!item)
            return;
        const QString id = item->data(Qt::UserRole).toString();
        if (id.isEmpty())
            return;

        QMenu menu(this);
        QAction *launchAction = menu.addAction(tr("启动游戏"));
        QAction *healthAction = menu.addAction(tr("启动前体检"));
        QAction *settingsAction = menu.addAction(tr("实例设置"));
        menu.addSeparator();
        QAction *openAction = menu.addAction(tr("打开实例文件夹"));
        QAction *renameAction = menu.addAction(tr("重命名"));
        menu.addSeparator();
        QAction *deleteAction = menu.addAction(tr("删除实例"));

        QAction *chosen = menu.exec(m_instanceListWidget->mapToGlobal(pos));
        if (chosen == launchAction)
            launchInstance(id);
        else if (chosen == healthAction)
            emit healthCheckRequested(id);
        else if (chosen == settingsAction)
            emit settingsRequested(id);
        else if (chosen == openAction)
            openInstanceFolder(id);
        else if (chosen == renameAction)
            renameInstance(id);
        else if (chosen == deleteAction)
            deleteInstance(id);
    });
}

void RustInstanceSelectPage::refresh()
{
    rebuildCards();
}

void RustInstanceSelectPage::onManagerChanged()
{
    if (isVisible())
        refresh();
}

void RustInstanceSelectPage::onViewModeChanged(ContentViewSwitch::ViewMode mode)
{
    m_viewMode = static_cast<int>(mode);
    ContentViewSwitch::savePersisted("rust_instance_select", mode);
    if (m_viewStack)
        m_viewStack->setCurrentIndex(mode == ContentViewSwitch::List ? 0 : 1);
    if (mode == ContentViewSwitch::Masonry)
        rebuildMasonry();
}

void RustInstanceSelectPage::clearMasonry()
{
    while (QLayoutItem *item = m_masonryLayout->takeAt(0))
        delete item;
}

void RustInstanceSelectPage::rebuildMasonry()
{
    clearMasonry();
    const QVector<HorizonInstance> list = HorizonInstanceManager::instance()->instances();
    for (const HorizonInstance &inst : list)
        addMasonryCard(inst);
    m_masonryContainer->updateGeometry();
    startAsyncSizeCalculation();
}

void RustInstanceSelectPage::rebuildCards()
{
    m_sizeLabels.clear();
    m_instanceListWidget->clear();
    clearMasonry();

    const QVector<HorizonInstance> list = HorizonInstanceManager::instance()->instances();
    for (const HorizonInstance &inst : list) {
        addListCard(inst, m_instanceListWidget);
        if (m_viewMode == ContentViewSwitch::Masonry)
            addMasonryCard(inst);
    }

    if (list.isEmpty()) {
        m_viewStack->setCurrentIndex(2);
    } else {
        m_viewStack->setCurrentIndex(m_viewMode == ContentViewSwitch::Masonry ? 1 : 0);
    }

    startAsyncSizeCalculation();
}

QString RustInstanceSelectPage::stateText(const HorizonInstance &inst) const
{
    if (inst.tag.isEmpty())
        return tr("未绑定版本");
    if (!HorizonPaths::isTagInstalled(inst.tag))
        return tr("版本未安装");
    if (!HorizonPaths::isTagPrepared(inst.tag))
        return tr("待准备资源");
    if (!HorizonPaths::hasTagSounds(inst.tag))
        return tr("缺音效");
    return tr("可启动");
}

void RustInstanceSelectPage::addListCard(const HorizonInstance &inst, QListWidget *listWidget)
{
    QListWidgetItem *item = new QListWidgetItem(listWidget);
    item->setData(Qt::UserRole, inst.id);

    QWidget *cardWidget = new QWidget();
    cardWidget->setObjectName("modCardListItem");
    cardWidget->setProperty("cardRole", "container");
    cardWidget->setFixedHeight(76);
    cardWidget->setCursor(Qt::PointingHandCursor);
    QHBoxLayout *mainLayout = new QHBoxLayout(cardWidget);
    mainLayout->setContentsMargins(14, 12, 14, 12);
    mainLayout->setSpacing(14);

    QLabel *iconLabel = new QLabel();
    iconLabel->setObjectName("modCardIcon");
    iconLabel->setProperty("cardRole", "icon");
    iconLabel->setFixedSize(48, 48);
    iconLabel->setAlignment(Qt::AlignCenter);
    // 实例设置里选过自定义图标就用它，没有才退回 Rust 徽标
    const QPixmap customIcon = inst.iconPath.isEmpty() ? QPixmap() : QPixmap(inst.iconPath);
    if (!customIcon.isNull())
    {
        iconLabel->setPixmap(
            customIcon.scaled(48, 48, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
    else
    {
        QPixmap iconPix(48, 48);
        iconPix.fill(kRustAccent.lighter(175));
        {
            QPainter painter(&iconPix);
            painter.setRenderHint(QPainter::Antialiasing);
            const QPixmap rust = IconHelper::loadColoredIcon(":/Images/Icons/edition_rust.svg",
                                                             QColor(Qt::white), 28).pixmap(28, 28);
            painter.drawPixmap((48 - 28) / 2, (48 - 28) / 2, rust);
        }
        iconLabel->setPixmap(iconPix);
    }
    mainLayout->addWidget(iconLabel);

    QVBoxLayout *infoLayout = new QVBoxLayout();
    infoLayout->setSpacing(6);
    infoLayout->setContentsMargins(0, 0, 0, 0);

    QWidget *nameRow = new QWidget();
    QHBoxLayout *nameLayout = new QHBoxLayout(nameRow);
    nameLayout->setContentsMargins(0, 0, 0, 0);
    nameLayout->setSpacing(8);

    QLabel *nameLabel = new QLabel(inst.name);
    nameLabel->setObjectName("modCardName");
    nameLabel->setProperty("cardRole", "name");
    nameLayout->addWidget(nameLabel);

    if (inst.id == HorizonInstanceManager::instance()->activeInstanceId()) {
        QLabel *activeChip = new QLabel(tr("当前使用中"));
        activeChip->setObjectName("modChip");
        activeChip->setProperty("cardRole", "chip");
        activeChip->setStyleSheet("color:#EA580C;");
        nameLayout->addWidget(activeChip);
    }
    nameLayout->addStretch();
    infoLayout->addWidget(nameRow);

    QWidget *chipsWidget = new QWidget();
    QHBoxLayout *chipsLayout = new QHBoxLayout(chipsWidget);
    chipsLayout->setContentsMargins(0, 0, 0, 0);
    chipsLayout->setSpacing(6);
    auto addChip = [&](const QString &text) {
        QLabel *chip = new QLabel(text);
        chip->setObjectName("modChip");
        chip->setProperty("cardRole", "chip");
        chipsLayout->addWidget(chip);
    };

    addChip(inst.tag.isEmpty() ? tr("未绑定版本") : inst.tag);
    addChip(stateText(inst));
    addChip(inst.lastPlayed.isValid()
                ? inst.lastPlayed.toString(QStringLiteral("yyyy-MM-dd HH:mm"))
                : tr("从未游玩"));

    QLabel *sizeChip = new QLabel(tr("计算中..."));
    sizeChip->setObjectName("modChip");
    sizeChip->setProperty("cardRole", "chip");
    chipsLayout->addWidget(sizeChip);
    m_sizeLabels[inst.id].append(sizeChip);

    chipsLayout->addStretch();
    infoLayout->addWidget(chipsWidget);
    mainLayout->addLayout(infoLayout, 1);

    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(4);
    btnLayout->setContentsMargins(0, 0, 0, 0);
    const QColor themeColor(ThemeManager::instance()->currentThemeColor());
    auto createBtn = [&](const QString &iconPath, const QString &tip, const QColor &color) {
        QPushButton *btn = new QPushButton();
        btn->setObjectName("modCardActionBtn");
        btn->setProperty("cardRole", "actionBtn");
        btn->setFixedSize(32, 32);
        btn->setToolTip(tip);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setIcon(IconHelper::loadColoredIcon(iconPath, color, 18));
        btn->setIconSize(QSize(18, 18));
        return btn;
    };

    const QString id = inst.id;
    QPushButton *playBtn = createBtn(":/Images/Icons/play.svg", tr("启动游戏"), themeColor);
    connect(playBtn, &QPushButton::clicked, this, [this, id]() { launchInstance(id); });
    btnLayout->addWidget(playBtn);

    QPushButton *settingsBtn = createBtn(":/Images/Icons/instance_settings.svg", tr("实例设置"),
                                        themeColor);
    connect(settingsBtn, &QPushButton::clicked, this,
            [this, id]() { emit settingsRequested(id); });
    btnLayout->addWidget(settingsBtn);

    QPushButton *healthBtn = createBtn(":/Images/Icons/check.svg", tr("启动前体检"),
                                       QColor(QStringLiteral("#0EA5E9")));
    if (healthBtn->icon().isNull())
        healthBtn->setText(tr("检"));
    connect(healthBtn, &QPushButton::clicked, this,
            [this, id]() { emit healthCheckRequested(id); });
    btnLayout->addWidget(healthBtn);

    QPushButton *folderBtn = createBtn(":/Images/Icons/folder.svg", tr("打开实例文件夹"), themeColor);
    connect(folderBtn, &QPushButton::clicked, this, [this, id]() { openInstanceFolder(id); });
    btnLayout->addWidget(folderBtn);

    QPushButton *renameBtn = createBtn(":/Images/Icons/modify.svg", tr("重命名"), themeColor);
    connect(renameBtn, &QPushButton::clicked, this, [this, id]() { renameInstance(id); });
    btnLayout->addWidget(renameBtn);

    QPushButton *deleteBtn = createBtn(":/Images/Icons/delete.svg", tr("删除实例"),
                                       QColor("#F44336"));
    connect(deleteBtn, &QPushButton::clicked, this, [this, id]() { deleteInstance(id); });
    btnLayout->addWidget(deleteBtn);

    QPushButton *moreBtn = createBtn(":/Images/Icons/grid.svg", tr("日志 / 存档"), themeColor);
    connect(moreBtn, &QPushButton::clicked, this, [this, id, moreBtn]() {
        showInstanceMenu(id, moreBtn);
    });
    btnLayout->addWidget(moreBtn);

    mainLayout->addLayout(btnLayout);
    listWidget->setItemWidget(item, cardWidget);
    item->setSizeHint(QSize(0, 76));
}

QWidget *RustInstanceSelectPage::buildMasonryCard(const HorizonInstance &inst, QWidget *parent)
{
    QColor c1 = kRustAccent;
    QColor c2 = kRustAccent.darker(130);
    MasonryContentCard::shapePairForTheme(c1, c2);

    // 实例设置里选过自定义图标：徽标与 banner 底色都跟着它走（和 Java 版实例卡一致）
    const QPixmap customIcon = inst.iconPath.isEmpty() ? QPixmap() : QPixmap(inst.iconPath);
    if (!customIcon.isNull())
        MasonryContentCard::paletteForIcon(customIcon, c1, c2);

    const int bannerH = 96;
    const int cardW = 260;
    QWidget *card = new QWidget(parent);
    card->setObjectName("contentCard");
    card->setFixedWidth(cardW);
    card->setCursor(Qt::PointingHandCursor);
    MasonryContentCard::applyShadow(card);

    QVBoxLayout *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(1, 1, 1, 1);
    cardLayout->setSpacing(0);

    QLabel *banner = new QLabel(card);
    banner->setObjectName("contentCardBanner");
    banner->setFixedHeight(bannerH);
    banner->setPixmap(MasonryContentCard::makeBannerPixmap(c1, c2, cardW - 2, bannerH));
    cardLayout->addWidget(banner);

    QLabel *logo = new QLabel(banner);
    logo->setObjectName("contentCardLogo");
    logo->setAlignment(Qt::AlignCenter);
    const int badgeSize = MasonryContentCard::logoSizeFor(true, bannerH);
    if (!customIcon.isNull())
    {
        // 非方图先垫成正方形，避免被拉伸
        QPixmap badge(badgeSize, badgeSize);
        badge.fill(Qt::transparent);
        const QPixmap glyph = customIcon.scaled(badgeSize, badgeSize, Qt::KeepAspectRatio,
                                               Qt::SmoothTransformation);
        QPainter painter(&badge);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        painter.drawPixmap((badgeSize - glyph.width()) / 2,
                           (badgeSize - glyph.height()) / 2, glyph);
        logo->setPixmap(badge);
    }
    else
    {
        logo->setPixmap(MasonryContentCard::makeLogoPixmap(c1, c2, QStringLiteral("R"), badgeSize));
    }
    MasonryContentCard::placeLogo(logo, true, cardW - 2, bannerH);
    auto *logoShadow = new QGraphicsDropShadowEffect(logo);
    logoShadow->setBlurRadius(4);
    logoShadow->setOffset(0, 1);
    logoShadow->setColor(QColor(0, 0, 0, 180));
    logo->setGraphicsEffect(logoShadow);
    logo->raise();

    QWidget *body = new QWidget(card);
    QVBoxLayout *bv = new QVBoxLayout(body);
    bv->setContentsMargins(12, 12, 12, 10);
    bv->setSpacing(6);

    QLabel *nameLabel = new QLabel(inst.name, body);
    nameLabel->setObjectName("contentCardName");
    bv->addWidget(nameLabel);

    QWidget *chipsWidget = new QWidget(body);
    QHBoxLayout *chipsLayout = new QHBoxLayout(chipsWidget);
    chipsLayout->setContentsMargins(0, 0, 0, 0);
    chipsLayout->setSpacing(6);
    auto addChip = [&](const QString &text) {
        QLabel *chip = new QLabel(text);
        chip->setObjectName("contentChip");
        chipsLayout->addWidget(chip);
    };
    addChip(inst.tag.isEmpty() ? tr("未绑定版本") : inst.tag);
    addChip(stateText(inst));

    QLabel *sizeChip = new QLabel(tr("计算中..."));
    sizeChip->setObjectName("contentChip");
    chipsLayout->addWidget(sizeChip);
    m_sizeLabels[inst.id].append(sizeChip);

    addChip(inst.lastPlayed.isValid()
                ? inst.lastPlayed.toString(QStringLiteral("yyyy-MM-dd HH:mm"))
                : tr("从未游玩"));
    chipsLayout->addStretch();
    bv->addWidget(chipsWidget);

    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(4);
    btnLayout->setContentsMargins(0, 4, 0, 0);
    const QColor themeColor(ThemeManager::instance()->currentThemeColor());
    auto createBtn = [&](const QString &iconPath, const QString &tip) {
        QPushButton *btn = new QPushButton();
        btn->setObjectName("contentCardActionBtn");
        btn->setFixedSize(30, 30);
        btn->setToolTip(tip);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setIcon(IconHelper::loadColoredIcon(iconPath, themeColor, 17));
        btn->setIconSize(QSize(17, 17));
        return btn;
    };

    const QString id = inst.id;
    QPushButton *playBtn = createBtn(":/Images/Icons/play.svg", tr("启动游戏"));
    connect(playBtn, &QPushButton::clicked, this, [this, id]() { launchInstance(id); });
    btnLayout->addWidget(playBtn);

    QPushButton *settingsBtn = createBtn(":/Images/Icons/instance_settings.svg", tr("实例设置"));
    connect(settingsBtn, &QPushButton::clicked, this,
            [this, id]() { emit settingsRequested(id); });
    btnLayout->addWidget(settingsBtn);

    QPushButton *healthBtn = createBtn(":/Images/Icons/check.svg", tr("启动前体检"));
    connect(healthBtn, &QPushButton::clicked, this,
            [this, id]() { emit healthCheckRequested(id); });
    btnLayout->addWidget(healthBtn);

    QPushButton *folderBtn = createBtn(":/Images/Icons/folder.svg", tr("打开实例文件夹"));
    connect(folderBtn, &QPushButton::clicked, this, [this, id]() { openInstanceFolder(id); });
    btnLayout->addWidget(folderBtn);

    QPushButton *deleteBtn = createBtn(":/Images/Icons/delete.svg", tr("删除实例"));
    deleteBtn->setIcon(IconHelper::loadColoredIcon(":/Images/Icons/delete.svg", QColor("#F44336"), 17));
    connect(deleteBtn, &QPushButton::clicked, this, [this, id]() { deleteInstance(id); });
    btnLayout->addWidget(deleteBtn);

    QPushButton *moreBtn = createBtn(":/Images/Icons/grid.svg", tr("日志 / 存档"));
    connect(moreBtn, &QPushButton::clicked, this, [this, id, moreBtn]() {
        showInstanceMenu(id, moreBtn);
    });
    btnLayout->addWidget(moreBtn);
    btnLayout->addStretch();
    bv->addLayout(btnLayout);

    cardLayout->addWidget(body);
    card->setProperty("instanceId", inst.id);
    card->installEventFilter(this);
    return card;
}

void RustInstanceSelectPage::addMasonryCard(const HorizonInstance &inst)
{
    m_masonryLayout->addWidget(buildMasonryCard(inst, m_masonryContainer));
}

bool RustInstanceSelectPage::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::MouseButtonRelease) {
        auto *mouseEvent = static_cast<QMouseEvent *>(event);
        if (mouseEvent->button() == Qt::LeftButton) {
            const QVariant idVar = watched->property("instanceId");
            if (idVar.isValid()) {
                launchInstance(idVar.toString());
                return true;
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}

void RustInstanceSelectPage::launchInstance(const QString &id)
{
    emit launchRequested(id);
}

void RustInstanceSelectPage::renameInstance(const QString &id)
{
    HorizonInstanceManager *manager = HorizonInstanceManager::instance();
    const HorizonInstance inst = manager->instanceById(id);
    if (inst.id.isEmpty())
        return;

    bool ok = false;
    const QString newName = AppInputDialog::getText(this, tr("重命名实例"), tr("实例名称"),
                                                    QLineEdit::Normal, inst.name, &ok);
    if (!ok || newName.trimmed().isEmpty() || newName.trimmed() == inst.name)
        return;

    if (manager->renameInstance(id, newName.trimmed()))
        NotificationManager::showSuccess(this, tr("实例已重命名"));
}

void RustInstanceSelectPage::deleteInstance(const QString &id)
{
    HorizonInstanceManager *manager = HorizonInstanceManager::instance();
    const HorizonInstance inst = manager->instanceById(id);
    if (inst.id.isEmpty())
        return;

    const AppMessageBox::StandardButton reply = AppMessageBox::question(
        this, tr("删除实例"),
        tr("确定删除 Rust 版实例「%1」吗？\n实例里的存档、备份与设置会一起删掉，不能恢复。")
            .arg(inst.name),
        AppMessageBox::Yes | AppMessageBox::No, AppMessageBox::No);
    if (reply != AppMessageBox::Yes)
        return;

    if (manager->removeInstance(id))
        NotificationManager::showSuccess(this, tr("实例已删除"));
    else
        NotificationManager::showError(this, tr("删除失败，可能正被游戏占用。"));
}

void RustInstanceSelectPage::openInstanceFolder(const QString &id)
{
    const HorizonInstance inst = HorizonInstanceManager::instance()->instanceById(id);
    if (inst.id.isEmpty())
        return;
    QDesktopServices::openUrl(QUrl::fromLocalFile(HorizonPaths::instanceDir(id)));
}

void RustInstanceSelectPage::showInstanceMenu(const QString &id, QWidget *anchor)
{
    if (!anchor)
        return;
    QMenu menu(this);
    QAction *settings = menu.addAction(tr("实例设置"));
    QAction *logs = menu.addAction(tr("日志与诊断"));
    QAction *saves = menu.addAction(tr("存档与内容"));
    QAction *picked = menu.exec(anchor->mapToGlobal(QPoint(0, anchor->height())));
    if (!picked)
        return;
    if (picked == settings)
        emit settingsRequested(id);
    else if (picked == logs)
        emit logsRequested(id);
    else if (picked == saves)
        emit savesRequested(id);
}

void RustInstanceSelectPage::onCreateInstanceClicked()
{
    const QStringList installed = HorizonPaths::installedTags();
    if (installed.isEmpty()) {
        NotificationManager::showInfo(this, tr("先安装一个 Rust 版游戏版本，再新建实例。"));
        emit manageBuildsRequested();
        return;
    }

    bool ok = false;
    const QString name = AppInputDialog::getText(
        this, tr("新建 Rust 版实例"), tr("实例名称"), QLineEdit::Normal,
        tr("Rust 版实例 %1").arg(HorizonInstanceManager::instance()->instances().size() + 1),
        &ok);
    if (!ok || name.trimmed().isEmpty())
        return;

    const HorizonInstance instance =
        HorizonInstanceManager::instance()->createInstance(name.trimmed(), installed.first());
    HorizonInstanceManager::instance()->setActiveInstanceId(instance.id);
    NotificationManager::showSuccess(this, tr("已创建实例：%1").arg(instance.name));
}

void RustInstanceSelectPage::onOpenDataDirClicked()
{
    const QString dir = HorizonPaths::instancesRoot();
    QDir().mkpath(dir);
    QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
}

// ---------- 异步大小计算 ----------

QMap<QString, qint64> RustInstanceSelectPage::calculateSizesStatic(const QStringList &instanceIds)
{
    QMap<QString, qint64> result;
    for (const QString &id : instanceIds)
        result[id] = HorizonMaintenance::instanceSize(id);
    return result;
}

void RustInstanceSelectPage::startAsyncSizeCalculation()
{
    QStringList ids;
    for (const HorizonInstance &inst : HorizonInstanceManager::instance()->instances())
        ids << inst.id;
    if (ids.isEmpty())
        return;
    m_sizeWatcher.setFuture(QtConcurrent::run(calculateSizesStatic, ids));
}

void RustInstanceSelectPage::onAsyncSizesCalculated()
{
    const QMap<QString, qint64> sizes = m_sizeWatcher.future().result();
    for (const HorizonInstance &inst : HorizonInstanceManager::instance()->instances()) {
        const qint64 bytes = sizes.value(inst.id, -1);
        if (bytes < 0)
            continue;
        const QString sizeStr = HorizonPaths::humanSize(bytes);
        const QList<QLabel *> labels = m_sizeLabels.value(inst.id);
        for (QLabel *label : labels) {
            if (label)
                label->setText(sizeStr);
        }
    }
}
