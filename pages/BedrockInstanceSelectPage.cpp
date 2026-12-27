/**
 * @file   BedrockInstanceSelectPage.cpp
 * @brief  基岩版实例选择页实现 — 布局/样式与 Java 版实例选择页一致
 * @author BlockBox Team
 */

#include "BedrockInstanceSelectPage.h"
#include "components/CardHoverReveal.h"
#include "components/CardMetaLabel.h"
#include "components/InstanceGroupHeader.h"

#include <algorithm>

#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QEvent>
#include <QFileInfo>
#include <QListWidgetItem>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <QScrollBar>
#include <QTimer>
#include <QUrl>
#include <QtConcurrent/QtConcurrentRun>

#include <QFileDialog>
#include "../components/AppInputDialog.h"
#include "../components/AppMessageBox.h"
#include "../components/MasonryContentCard.h"
#include "../components/NotificationManager.h"
#include "utils/BedrockLauncher.h"
#include "utils/IconHelper.h"
#include "utils/SettingsManager.h"
#include "utils/ThemeManager.h"
#include "platform.h"

namespace {
const QColor kBedrockAccent(31, 167, 143); // 基岩版青色
const char kGroupModeKey[] = "bedrock_instance_select/groupMode";
}

BedrockInstanceSelectPage::BedrockInstanceSelectPage(QWidget *parent)
    : QWidget(parent)
    , m_viewSwitch(nullptr)
{
    initUI();
    refresh();

    connect(&m_sizeWatcher, &QFutureWatcher<QMap<QString, qint64>>::finished,
            this, &BedrockInstanceSelectPage::onAsyncSizesCalculated);
    connect(BedrockInstanceManager::instance(), &BedrockInstanceManager::instancesChanged,
            this, &BedrockInstanceSelectPage::onManagerChanged);
}

void BedrockInstanceSelectPage::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (!m_shown) {
        m_shown = true;
        BedrockInstanceManager::instance()->ensureInitialized();
    }
    refresh();
}

void BedrockInstanceSelectPage::initUI()
{
    m_mainLayout = new QHBoxLayout(this);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);
    m_mainLayout->setSpacing(0);

    initRightMainBar();

    QWidget *rightWidget = new QWidget();
    rightWidget->setLayout(m_rightLayout);
    rightWidget->setMinimumWidth(600);

    m_mainLayout->addWidget(rightWidget, 1);
    m_mainLayout->setStretchFactor(rightWidget, 1);
}

void BedrockInstanceSelectPage::initRightMainBar()
{
    m_rightLayout = new QVBoxLayout();
    m_rightLayout->setContentsMargins(10, 10, 10, 10);
    m_rightLayout->setSpacing(10);

    // ── 顶部工具条：视图切换 + 操作按钮（与 Java 版一致） ──
    m_topLayout = new QHBoxLayout();
    m_topLayout->setContentsMargins(0, 0, 0, 10);
    m_topLayout->setSpacing(10);

    m_viewSwitch = new ContentViewSwitch(this);
    m_viewSwitch->setViewMode(ContentViewSwitch::loadPersisted("bedrock_instance_select",
                                                               ContentViewSwitch::List));
    m_viewMode = static_cast<int>(m_viewSwitch->viewMode());
    connect(m_viewSwitch, &ContentViewSwitch::viewModeChanged,
            this, &BedrockInstanceSelectPage::onViewModeChanged);
    m_topLayout->addWidget(m_viewSwitch);

    // 分组方式：不分组 / 按游戏版本（与 Java 版同一套分组标题）
    m_groupCombo = new QComboBox(this);
    m_groupCombo->setObjectName("instanceGroupCombo");
    m_groupCombo->setFixedHeight(34);
    m_groupCombo->setMinimumWidth(112);
    m_groupCombo->setToolTip(tr("按游戏版本给基岩版实例分组"));
    m_groupCombo->addItem(tr("不分组"), GroupNone);
    m_groupCombo->addItem(tr("按游戏版本"), GroupVersion);
    const int savedGroupMode = SettingsManager::instance()
        ->getProperty(kGroupModeKey, static_cast<int>(GroupVersion)).toInt();
    m_groupMode = (savedGroupMode == GroupNone) ? GroupNone : GroupVersion;
    m_groupCombo->setCurrentIndex(m_groupCombo->findData(static_cast<int>(m_groupMode)));
    connect(m_groupCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &BedrockInstanceSelectPage::onGroupModeChanged);
    // 分组头只用于列表视图，瀑布流仍保持平铺卡片
    m_groupCombo->setVisible(m_viewMode == ContentViewSwitch::List);
    m_topLayout->addWidget(m_groupCombo);

    m_topLayout->addStretch();

    QPushButton *dataDirBtn = new QPushButton(tr("打开数据目录"));
    dataDirBtn->setObjectName("instanceBindFolderBtn");
    dataDirBtn->setCursor(Qt::PointingHandCursor);
    dataDirBtn->setToolTip(tr("打开基岩版实例数据目录"));
    QPushButton *newBtn = new QPushButton(tr("新建实例"));
    newBtn->setObjectName("instanceActionBtn");
    QPushButton *importBtn = new QPushButton(tr("导入游戏数据"));
    importBtn->setObjectName("instanceActionBtn");

    m_topLayout->addWidget(dataDirBtn);
    m_topLayout->addWidget(newBtn);
    m_topLayout->addWidget(importBtn);
    m_rightLayout->addLayout(m_topLayout);

    // 分隔线
    QFrame *separator = new QFrame();
    separator->setObjectName("instanceListSeparator");
    separator->setFrameShape(QFrame::HLine);
    separator->setFrameShadow(QFrame::Sunken);
    m_rightLayout->addWidget(separator);

    // ── 实例列表区（列表 / 瀑布流 / 空状态） ──
    m_instanceScrollArea = new QScrollArea();
    m_instanceScrollArea->setObjectName("instanceScrollArea");
    m_instanceScrollArea->setWidgetResizable(true);

    m_instanceContainer = new QWidget();
    m_instanceContainer->setObjectName("instanceContainer");

    m_instanceListWidget = new QListWidget();
    m_instanceListWidget->setObjectName("instanceListWidget");
    m_instanceListWidget->setProperty("flatContainer", true);
    m_instanceListWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    m_instanceListWidget->setAlternatingRowColors(false);
    // 分组标题与实例卡片高度不同，不能开启等高校验
    m_instanceListWidget->setUniformItemSizes(false);
    m_instanceListWidget->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_instanceListWidget->setMovement(QListView::Static);
    m_instanceListWidget->setViewMode(QListView::ListMode);
    m_instanceListWidget->setIconSize(QSize(48, 48));
    m_instanceListWidget->setSpacing(4);

    // 瀑布流容器（页 1）
    m_masonryContainer = new QWidget();
    m_masonryContainer->setObjectName("instanceMasonryContainer");
    m_masonryLayout = new MasonryLayout(m_masonryContainer, 0, 12, 12);
    m_masonryLayout->setContentsMargins(0, 0, 0, 0);

    // 空状态（页 2）
    m_emptyState = new QWidget();
    QVBoxLayout *emptyLayout = new QVBoxLayout(m_emptyState);
    emptyLayout->setContentsMargins(32, 48, 32, 48);
    QLabel *emptyLabel = new QLabel(tr("还没有基岩版实例\n点击「新建实例」开始，或「导入游戏数据」接入已有的游戏存档。"), m_emptyState);
    emptyLabel->setObjectName("sectionSubtitle");
    emptyLabel->setAlignment(Qt::AlignCenter);
    emptyLayout->addStretch();
    emptyLayout->addWidget(emptyLabel);
    emptyLayout->addStretch();

    // 双视图 + 空状态
    m_viewStack = new QStackedWidget();
    m_viewStack->addWidget(m_instanceListWidget);
    m_viewStack->addWidget(m_masonryContainer);
    m_viewStack->addWidget(m_emptyState);
    m_viewStack->setCurrentIndex(m_viewMode == ContentViewSwitch::Masonry ? 1 : 0);

    QVBoxLayout *scrollLayout = new QVBoxLayout(m_instanceContainer);
    scrollLayout->setContentsMargins(0, 0, 0, 0);
    scrollLayout->addWidget(m_viewStack);

    m_instanceScrollArea->setWidget(m_instanceContainer);
    m_rightLayout->addWidget(m_instanceScrollArea);

    // 信号连接
    connect(m_instanceListWidget, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
        const QString id = item->data(Qt::UserRole).toString();
        if (!id.isEmpty())
            launchInstance(id);
    });
    m_instanceListWidget->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_instanceListWidget, &QListWidget::customContextMenuRequested,
            this, [this](const QPoint &pos) {
        QListWidgetItem *item = m_instanceListWidget->itemAt(pos);
        if (!item)
            return;
        const QString id = item->data(Qt::UserRole).toString();
        if (id.isEmpty())
            return;

        QMenu menu(this);
        menu.setStyleSheet(m_instanceListWidget->styleSheet());
        QAction *launchAction = menu.addAction(tr("启动游戏"));
        menu.addSeparator();
        QAction *openAction = menu.addAction(tr("打开实例文件夹"));
        QAction *renameAction = menu.addAction(tr("重命名"));
        menu.addSeparator();
        QAction *deleteAction = menu.addAction(tr("删除实例"));
        deleteAction->setIcon(IconHelper::loadColoredIcon(":/Images/Icons/delete.svg", QColor("#F44336"), 16));

        QAction *chosen = menu.exec(m_instanceListWidget->mapToGlobal(pos));
        if (chosen == launchAction)
            launchInstance(id);
        else if (chosen == openAction)
            openInstanceFolder(id);
        else if (chosen == renameAction)
            renameInstance(id);
        else if (chosen == deleteAction)
            deleteInstance(id);
    });

    connect(dataDirBtn, &QPushButton::clicked, this, &BedrockInstanceSelectPage::onOpenDataDirClicked);
    connect(newBtn, &QPushButton::clicked, this, &BedrockInstanceSelectPage::onCreateInstanceClicked);
    connect(importBtn, &QPushButton::clicked, this, &BedrockInstanceSelectPage::onImportInstanceClicked);
}

void BedrockInstanceSelectPage::refresh()
{
    BedrockInstanceManager *mgr = BedrockInstanceManager::instance();
    mgr->ensureInitialized();

    // 安装状态仅首次查询，避免反复调用 PowerShell
    if (!m_versionResolved) {
        m_versionResolved = true;
        BedrockLauncher *bedrock = BedrockLauncher::instance();
        if (bedrock->isInstalled()) {
            const BedrockLauncher::BedrockInfo &info = bedrock->info();
            m_installedVersion = info.version.isEmpty() ? info.name : info.version;
        } else {
            m_installedVersion.clear();
        }
    }

    rebuildCards();
}

void BedrockInstanceSelectPage::onManagerChanged()
{
    if (isVisible())
        refresh();
}

void BedrockInstanceSelectPage::onViewModeChanged(ContentViewSwitch::ViewMode mode)
{
    m_viewMode = static_cast<int>(mode);
    ContentViewSwitch::savePersisted("bedrock_instance_select", mode);
    if (m_groupCombo)
        m_groupCombo->setVisible(mode == ContentViewSwitch::List);
    if (m_viewStack) {
        const bool empty = BedrockInstanceManager::instance()->instances().isEmpty();
        if (empty)
            m_viewStack->setCurrentIndex(2);
        else
            m_viewStack->setCurrentIndex(mode == ContentViewSwitch::List ? 0 : 1);
    }
    // 与 Java 版一致：切换到卡片视图时按当前容器宽度重建卡片，保证布局正确
    if (mode == ContentViewSwitch::Masonry)
        rebuildMasonry();
}

void BedrockInstanceSelectPage::onGroupModeChanged(int index)
{
    if (!m_groupCombo || index < 0)
        return;
    const int mode = m_groupCombo->itemData(index).toInt();
    if (mode != GroupNone && mode != GroupVersion)
        return;
    m_groupMode = static_cast<GroupMode>(mode);
    SettingsManager::instance()->setProperty(kGroupModeKey, mode);
    rebuildCards();
}

void BedrockInstanceSelectPage::addGroupHeader(const QString &groupKey,
                                                const QString &title, int count)
{
    const bool collapsed = m_collapsedGroups.contains(groupKey);
    InstanceGroupHeader::add(m_instanceListWidget, groupKey, title, count, collapsed,
                             [this, groupKey]() {
        // 列表重建会删掉当前按钮，延后到本次点击事件结束后再重建
        QTimer::singleShot(0, this, [this, groupKey]() {
            const int scrollPos = m_instanceListWidget->verticalScrollBar()->value();
            if (m_collapsedGroups.contains(groupKey))
                m_collapsedGroups.remove(groupKey);
            else
                m_collapsedGroups.insert(groupKey);
            rebuildCards();
            m_instanceListWidget->verticalScrollBar()->setValue(scrollPos);
        });
    }, tr("展开分组"), tr("收起分组"));
}

void BedrockInstanceSelectPage::clearMasonry()
{
    while (QLayoutItem *item = m_masonryLayout->takeAt(0))
        delete item;
}

void BedrockInstanceSelectPage::rebuildMasonry()
{
    clearMasonry();
    const QVector<BedrockInstance> list = BedrockInstanceManager::instance()->instances();
    for (const BedrockInstance &inst : list)
        addMasonryCard(inst);
    m_masonryContainer->updateGeometry();
    startAsyncSizeCalculation();
}

void BedrockInstanceSelectPage::rebuildCards()
{
    m_sizeLabels.clear();
    m_instanceListWidget->clear();
    clearMasonry();

    // 实例名按自然顺序排（「基岩 2」排在「基岩 10」前面）
    QVector<BedrockInstance> list = BedrockInstanceManager::instance()->instances();
    std::sort(list.begin(), list.end(), [](const BedrockInstance &a, const BedrockInstance &b) {
        if (a.name.compare(b.name, Qt::CaseInsensitive) == 0)
            return InstanceGroupHeader::naturalLess(a.id, b.id);
        return InstanceGroupHeader::naturalLess(a.name, b.name);
    });

    if (m_groupMode == GroupNone) {
        for (const BedrockInstance &inst : list)
            addListCard(inst, m_instanceListWidget);
    } else {
        QMap<QString, QList<BedrockInstance>> groups;
        QMap<QString, QString> groupTitles;
        const QString unknownVersion = tr("未知版本");
        for (const BedrockInstance &inst : list) {
            const QString label = inst.version.trimmed().isEmpty()
                ? unknownVersion : inst.version.trimmed();
            const QString key = QStringLiteral("version:") + label;
            groupTitles.insert(key, label);
            groups[key].append(inst);
        }

        QStringList keys = groups.keys();
        std::sort(keys.begin(), keys.end(), [&](const QString &a, const QString &b) {
            const QString left = groupTitles.value(a);
            const QString right = groupTitles.value(b);
            // 认不出版本的放最后，其余按版本号自然顺序排
            const bool leftUnknown = (left == unknownVersion);
            const bool rightUnknown = (right == unknownVersion);
            if (leftUnknown != rightUnknown)
                return !leftUnknown;
            return InstanceGroupHeader::naturalLess(left, right);
        });

        for (const QString &key : keys) {
            const QList<BedrockInstance> &entries = groups[key];
            addGroupHeader(key, groupTitles.value(key), entries.size());
            if (m_collapsedGroups.contains(key))
                continue;
            for (const BedrockInstance &inst : entries)
                addListCard(inst, m_instanceListWidget);
        }
    }

    // 卡片视图卡片仅在卡片视图下构建（与 Java 版一致，避免隐藏态零宽布局错乱）
    if (m_viewMode == ContentViewSwitch::Masonry) {
        for (const BedrockInstance &inst : list)
            addMasonryCard(inst);
    }

    // 空状态：强制显示提示页；否则切回当前视图
    if (list.isEmpty()) {
        m_viewStack->setCurrentIndex(2);
    } else {
        m_viewStack->setCurrentIndex(m_viewMode == ContentViewSwitch::List ? 0 : 1);
    }

    startAsyncSizeCalculation();
}

/* ── 列表式卡片（与 Java 版实例卡片一致） ── */
void BedrockInstanceSelectPage::addListCard(const BedrockInstance &inst, QListWidget *listWidget)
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

    // 图标：基岩版石块图标（白底青）
    QLabel *iconLabel = new QLabel();
    iconLabel->setObjectName("modCardIcon");
    iconLabel->setProperty("cardRole", "icon");
    iconLabel->setFixedSize(48, 48);
    iconLabel->setAlignment(Qt::AlignCenter);
    QPixmap iconPix(48, 48);
    iconPix.fill(kBedrockAccent.lighter(175));
    {
        QPainter painter(&iconPix);
        painter.setRenderHint(QPainter::Antialiasing);
        const QPixmap bed = IconHelper::loadColoredIcon(":/Images/Icons/edition_bedrock.svg",
                                                        QColor(Qt::white), 28).pixmap(28, 28);
        painter.drawPixmap((48 - 28) / 2, (48 - 28) / 2, bed);
        painter.end();
    }
    iconLabel->setPixmap(iconPix);
    mainLayout->addWidget(iconLabel);

    // 信息列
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

    if (inst.id == BedrockInstanceManager::instance()->activeInstanceId()) {
        QLabel *activeChip = new QLabel(tr("当前使用中"));
        activeChip->setObjectName("modChip");
        activeChip->setProperty("cardRole", "chip");
        activeChip->setStyleSheet("color:#1FA78F;");
        nameLayout->addWidget(activeChip);
    }
    nameLayout->addStretch();
    infoLayout->addWidget(nameRow);

    // 标签行
    QWidget *chipsWidget = new QWidget();
    QHBoxLayout *chipsLayout = new QHBoxLayout(chipsWidget);
    chipsLayout->setContentsMargins(0, 0, 0, 0);
    chipsLayout->setSpacing(14);

    auto addChip = [&](const QString &iconPath, const QString &text) {
        if (text.trimmed().isEmpty())
            return;
        chipsLayout->addWidget(new CardMetaLabel(iconPath, text, chipsWidget));
    };

    if (!inst.version.isEmpty())
        addChip(CardMetaIcons::version(), inst.version);

    const QString lastPlayedStr = inst.lastPlayed.isValid()
        ? inst.lastPlayed.toString(QStringLiteral("yyyy-MM-dd HH:mm"))
        : tr("从未游玩");
    addChip(CardMetaIcons::time(), lastPlayedStr);

    auto *sizeChip = new CardMetaLabel(CardMetaIcons::size(),
                                       tr("计算中..."), chipsWidget);
    chipsLayout->addWidget(sizeChip);
    m_sizeLabels[inst.id].append(sizeChip);

    chipsLayout->addStretch();
    infoLayout->addWidget(chipsWidget);
    mainLayout->addLayout(infoLayout, 1);

    // 操作按钮
    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(4);
    btnLayout->setContentsMargins(0, 0, 0, 0);

    QColor themeColor(ThemeManager::instance()->currentThemeColor());
    auto createBtn = [&](const QString &iconPath, const QString &tip, const QColor &color) -> QPushButton * {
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

    QPushButton *folderBtn = createBtn(":/Images/Icons/folder.svg", tr("打开实例文件夹"), themeColor);
    connect(folderBtn, &QPushButton::clicked, this, [this, id]() { openInstanceFolder(id); });
    btnLayout->addWidget(folderBtn);

    QPushButton *renameBtn = createBtn(":/Images/Icons/modify.svg", tr("重命名"), themeColor);
    connect(renameBtn, &QPushButton::clicked, this, [this, id]() { renameInstance(id); });
    btnLayout->addWidget(renameBtn);

    QPushButton *deleteBtn = createBtn(":/Images/Icons/delete.svg", tr("删除实例"), QColor("#F44336"));
    connect(deleteBtn, &QPushButton::clicked, this, [this, id]() { deleteInstance(id); });
    btnLayout->addWidget(deleteBtn);

    mainLayout->addLayout(btnLayout);

    CardHoverReveal::attach(cardWidget);

    listWidget->setItemWidget(item, cardWidget);
    item->setSizeHint(QSize(0, 76));
}

/* ── 瀑布流卡片（与 Java 版 contentCard 样式一致） ── */
QWidget *BedrockInstanceSelectPage::buildMasonryCard(const BedrockInstance &inst, QWidget *parent)
{
    QColor c1 = kBedrockAccent;
    QColor c2 = kBedrockAccent.darker(130);
    // 浅色模式偏亮 / 深色模式偏暗（banner 与字母徽标同取这对色）
    MasonryContentCard::shapePairForTheme(c1, c2);

    const int bannerH = 96;
    const int kCardW = 260;
    QWidget *card = new QWidget(parent);
    card->setObjectName("contentCard");
    card->setFixedWidth(kCardW);
    card->setCursor(Qt::PointingHandCursor);
    MasonryContentCard::applyShadow(card);

    QVBoxLayout *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(1, 1, 1, 1);   // banner 内缩，露出卡片边框
    cardLayout->setSpacing(0);

    QLabel *banner = new QLabel(card);
    banner->setObjectName("contentCardBanner");
    banner->setFixedHeight(bannerH);
    banner->setPixmap(MasonryContentCard::makeBannerPixmap(c1, c2, kCardW - 2, bannerH));
    cardLayout->addWidget(banner);

    // 徽标：实例卡没有封面 → 首字母徽标在封面区正中放大（四周留空）
    QLabel *logo = new QLabel(banner);
    logo->setObjectName("contentCardLogo");
    logo->setAlignment(Qt::AlignCenter);
    const int badgeSize = MasonryContentCard::logoSizeFor(true, bannerH);
    logo->setPixmap(MasonryContentCard::makeLogoPixmap(c1, c2, QStringLiteral("B"), badgeSize));
    MasonryContentCard::placeLogo(logo, true, kCardW - 2, bannerH);
    logo->raise();

    QWidget *body = new QWidget(card);
    QVBoxLayout *bv = new QVBoxLayout(body);
    bv->setContentsMargins(12, 12, 12, 10);
    bv->setSpacing(6);

    QLabel *nameLabel = new QLabel(inst.name, body);
    nameLabel->setObjectName("contentCardName");
    bv->addWidget(nameLabel);

    // chips：版本 / 大小 / 上次游玩
    QWidget *chipsWidget = new QWidget(body);
    QHBoxLayout *chipsLayout = new QHBoxLayout(chipsWidget);
    chipsLayout->setContentsMargins(0, 0, 0, 0);
    chipsLayout->setSpacing(12);
    auto addChip = [&](const QString &iconPath, const QString &text) {
        if (text.trimmed().isEmpty())
            return;
        chipsLayout->addWidget(
            CardMetaLabel::makeMasonryChip(iconPath, text, chipsWidget));
    };
    addChip(CardMetaIcons::version(), inst.version);

    auto *sizeChip = CardMetaLabel::makeMasonryChip(
        CardMetaIcons::size(), tr("计算中..."), chipsWidget);
    m_sizeLabels[inst.id].append(sizeChip);
    chipsLayout->addWidget(sizeChip);

    const QString lastPlayedStr = inst.lastPlayed.isValid()
        ? inst.lastPlayed.toString(QStringLiteral("yyyy-MM-dd HH:mm"))
        : tr("从未游玩");
    addChip(CardMetaIcons::time(), lastPlayedStr);
    chipsLayout->addStretch();
    bv->addWidget(chipsWidget);

    // 操作按钮
    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(4);
    btnLayout->setContentsMargins(0, 4, 0, 0);
    QColor themeColor(ThemeManager::instance()->currentThemeColor());
    auto createBtn = [&](const QString &iconPath, const QString &tip) -> QPushButton * {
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

    QPushButton *folderBtn = createBtn(":/Images/Icons/folder.svg", tr("打开实例文件夹"));
    connect(folderBtn, &QPushButton::clicked, this, [this, id]() { openInstanceFolder(id); });
    btnLayout->addWidget(folderBtn);

    QPushButton *renameBtn = createBtn(":/Images/Icons/modify.svg", tr("重命名"));
    connect(renameBtn, &QPushButton::clicked, this, [this, id]() { renameInstance(id); });
    btnLayout->addWidget(renameBtn);

    QPushButton *deleteBtn = createBtn(":/Images/Icons/delete.svg", tr("删除实例"));
    deleteBtn->setIcon(IconHelper::loadColoredIcon(":/Images/Icons/delete.svg", QColor("#F44336"), 17));
    connect(deleteBtn, &QPushButton::clicked, this, [this, id]() { deleteInstance(id); });
    btnLayout->addWidget(deleteBtn);
    btnLayout->addStretch();
    bv->addLayout(btnLayout);

    cardLayout->addWidget(body);

    // 点击卡片 → 启动
    card->setProperty("instanceId", inst.id);
    card->installEventFilter(this);

    return card;
}

void BedrockInstanceSelectPage::addMasonryCard(const BedrockInstance &inst)
{
    m_masonryLayout->addWidget(buildMasonryCard(inst, m_masonryContainer));
}

bool BedrockInstanceSelectPage::eventFilter(QObject *watched, QEvent *event)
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

void BedrockInstanceSelectPage::launchInstance(const QString &id)
{
    emit launchRequested(id);
}

void BedrockInstanceSelectPage::renameInstance(const QString &id)
{
    BedrockInstanceManager *mgr = BedrockInstanceManager::instance();
    const BedrockInstance inst = mgr->instanceById(id);
    if (inst.id.isEmpty())
        return;

    bool ok = false;
    const QString newName = AppInputDialog::getText(this, tr("重命名实例"),
                                                    tr("实例名称"), QLineEdit::Normal,
                                                    inst.name, &ok);
    if (!ok || newName.trimmed().isEmpty() || newName.trimmed() == inst.name)
        return;

    if (mgr->renameInstance(id, newName.trimmed()))
        NotificationManager::showSuccess(this, tr("实例已重命名"));
}

void BedrockInstanceSelectPage::deleteInstance(const QString &id)
{
    BedrockInstanceManager *mgr = BedrockInstanceManager::instance();
    const BedrockInstance inst = mgr->instanceById(id);
    if (inst.id.isEmpty())
        return;

    if (inst.id == mgr->activeInstanceId()) {
        NotificationManager::showError(this, tr("当前实例正在使用中，请先切换到其他实例再删除"));
        return;
    }

    AppMessageBox::StandardButton reply = AppMessageBox::question(this, tr("删除实例"),
        tr("确定要删除基岩版实例「%1」吗？\n其实例内所有游戏数据（存档、资源包等）将被删除，且不可恢复。")
            .arg(inst.name),
        AppMessageBox::Yes | AppMessageBox::No);
    if (reply != AppMessageBox::Yes)
        return;

    if (mgr->removeInstance(id))
        NotificationManager::showSuccess(this, tr("实例已删除"));
    else
        NotificationManager::showError(this, tr("删除实例失败"));
}

void BedrockInstanceSelectPage::openInstanceFolder(const QString &id)
{
    BedrockInstanceManager *mgr = BedrockInstanceManager::instance();
    const BedrockInstance inst = mgr->instanceById(id);
    if (inst.id.isEmpty())
        return;
    QDesktopServices::openUrl(QUrl::fromLocalFile(inst.dataDir));
}

void BedrockInstanceSelectPage::onCreateInstanceClicked()
{
    bool ok = false;
    const QString name = AppInputDialog::getText(this, tr("新建实例"),
                                                 tr("实例名称"), QLineEdit::Normal,
                                                 QString(), &ok);
    if (!ok || name.trimmed().isEmpty())
        return;

    BedrockInstanceManager::instance()->createInstance(name.trimmed());
    NotificationManager::showSuccess(this, tr("实例已创建，可在实例卡上点击「启动」开始使用"));
}

void BedrockInstanceSelectPage::onImportInstanceClicked()
{
    const QString srcDir = QFileDialog::getExistingDirectory(this, tr("选择要导入的基岩版游戏数据目录"));
    if (srcDir.isEmpty())
        return;

    QDir src(srcDir);
    if (!src.exists()) {
        NotificationManager::showError(this, tr("所选目录不存在"));
        return;
    }

    bool ok = false;
    const QString name = AppInputDialog::getText(this, tr("导入游戏数据"),
                                                 tr("实例名称"), QLineEdit::Normal,
                                                 srcDir.split("/").last(), &ok);
    if (!ok || name.trimmed().isEmpty())
        return;

    BedrockInstanceManager::instance()->createInstance(name.trimmed(), srcDir);
    NotificationManager::showSuccess(this, tr("游戏数据已导入为新实例"));
}

void BedrockInstanceSelectPage::onOpenDataDirClicked()
{
    const QString dir = Platform::getBedrockDataDirectory() + QStringLiteral("/instances");
    QDir().mkpath(dir);
    QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
}

// ---------- 异步大小计算 ----------

QMap<QString, qint64> BedrockInstanceSelectPage::calculateSizesStatic(const QStringList &dirs)
{
    QMap<QString, qint64> result;
    for (const QString &path : dirs) {
        qint64 total = 0;
        QDirIterator it(path, QDir::Files | QDir::NoDotAndDotDot | QDir::Hidden,
                        QDirIterator::Subdirectories);
        while (it.hasNext()) {
            it.next();
            total += it.fileInfo().size();
        }
        result[path] = total;
    }
    return result;
}

void BedrockInstanceSelectPage::startAsyncSizeCalculation()
{
    const QVector<BedrockInstance> list = BedrockInstanceManager::instance()->instances();
    QStringList dirs;
    for (const BedrockInstance &inst : list) {
        if (QDir(inst.dataDir + QStringLiteral("/com.mojang")).exists())
            dirs << inst.dataDir;
    }
    if (dirs.isEmpty())
        return;
    m_sizeWatcher.setFuture(QtConcurrent::run(calculateSizesStatic, dirs));
}

void BedrockInstanceSelectPage::onAsyncSizesCalculated()
{
    const QMap<QString, qint64> sizes = m_sizeWatcher.future().result();
    const QVector<BedrockInstance> list = BedrockInstanceManager::instance()->instances();
    for (const BedrockInstance &inst : list) {
        const qint64 bytes = sizes.value(inst.dataDir, -1);
        if (bytes < 0)
            continue;
        QString sizeStr;
        if (bytes >= 1024 * 1024)
            sizeStr = QString("%1 MB").arg(bytes / (1024 * 1024));
        else if (bytes >= 1024)
            sizeStr = QString("%1 KB").arg(bytes / 1024);
        else
            sizeStr = QString("%1 B").arg(bytes);

        const QList<QLabel *> labels = m_sizeLabels.value(inst.id);
        for (QLabel *label : labels) {
            if (label)
                label->setText(sizeStr);
        }
    }
}
