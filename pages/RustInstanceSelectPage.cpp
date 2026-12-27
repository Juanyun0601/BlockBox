/**
 * @file   RustInstanceSelectPage.cpp
 * @brief  Rust 版（Horizon）实例管理页实现
 * @author BlockBox Team
 * @date   2026-12-06
 */
#include "RustInstanceSelectPage.h"
#include "components/CardHoverReveal.h"
#include "components/CardMetaLabel.h"

#include <algorithm>

#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QEvent>
#include <QFile>
#include <QFileInfo>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QProgressBar>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpacerItem>
#include <QStackedWidget>
#include <QStyle>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

#include "components/AppInputDialog.h"
#include "components/AppMessageBox.h"
#include "components/MasonryContentCard.h"
#include "components/NotificationManager.h"
#include "layouts/FlowLayout.h"
#include "utils/IconHelper.h"
#include "utils/QuickLaunchManager.h"
#include "utils/SettingsManager.h"
#include "utils/ThemeManager.h"
#include "utils/horizon/HorizonAndroidApp.h"
#include "utils/horizon/HorizonHealth.h"
#include "utils/horizon/HorizonPaths.h"
#include "utils/horizon/HorizonSession.h"

namespace {
const QColor kRustAccent(QStringLiteral("#EA580C")); // 锈橙色，与版本入口一致
/** 「未分类」在内部用这个标记，避免和「全部实例」的空字符串撞车 */
const QString kUncategorized = QStringLiteral("__bb_uncategorized__");
const char kSortKey[] = "rust_instance_select/sortMode";

QVector<HorizonInstance> androidProfileInstances()
{
    QVector<HorizonInstance> result;
    if (!HorizonAndroidApp::isAndroidRuntime())
        return result;
    const QVector<HorizonAndroidApp::ProfileInfo> profiles = HorizonAndroidApp::profiles();
    for (const HorizonAndroidApp::ProfileInfo &profile : profiles) {
        HorizonInstance inst;
        inst.id = QString::number(profile.id);
        inst.name = profile.name;
        inst.tag = QStringLiteral("26.3");
        inst.minecraftDir = profile.dir;
        const QFileInfo info(profile.dir);
        if (info.exists()) {
            inst.createdAt = info.birthTime().isValid() ? info.birthTime() : info.lastModified();
            inst.lastPlayed = info.lastModified();
        }
        result.append(inst);
    }
    return result;
}
} // namespace

RustInstanceSelectPage::RustInstanceSelectPage(QWidget *parent)
    : QWidget(parent)
{
    m_sortMode = SettingsManager::instance()->property(kSortKey, SortRecent).toInt();
    if (m_sortMode < SortRecent || m_sortMode > SortSize)
        m_sortMode = SortRecent;

    initUI();
    refresh();

    connect(&m_sizeWatcher, &QFutureWatcher<QMap<QString, qint64>>::finished,
            this, &RustInstanceSelectPage::onAsyncSizesCalculated);
    connect(&m_copyWatcher, &QFutureWatcher<QString>::finished,
            this, &RustInstanceSelectPage::onCopyFinished);
    connect(&m_backupWatcher, &QFutureWatcher<QString>::finished,
            this, &RustInstanceSelectPage::onBackupFinished);
    connect(HorizonInstanceManager::instance(), &HorizonInstanceManager::changed,
            this, &RustInstanceSelectPage::onManagerChanged);

    // 游戏起停会影响卡片上的「运行中」与按钮状态
    connect(HorizonSession::instance(), &HorizonSession::gameStarted,
            this, &RustInstanceSelectPage::onGameStateChanged);
    connect(HorizonSession::instance(), &HorizonSession::gameStopped,
            this, &RustInstanceSelectPage::onGameStateChanged);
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
    QTimer::singleShot(0, this, [this]() { updateHighlight(); });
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
    m_leftLayout->setSpacing(4);

    QLabel *sectionTitle = new QLabel(tr("Rust 版实例"));
    sectionTitle->setObjectName("instanceSidebarSectionTitle");
    m_leftLayout->addWidget(sectionTitle);

    m_allCategoryBtn = new QPushButton(tr("全部实例"));
    m_allCategoryBtn->setObjectName("instanceFolderNavBtn");
    m_allCategoryBtn->setFixedHeight(34);
    m_allCategoryBtn->setCheckable(true);
    m_allCategoryBtn->setChecked(true);
    m_allCategoryBtn->setCursor(Qt::PointingHandCursor);
    m_allCategoryBtn->setIconSize(QSize(16, 16));
    m_allCategoryBtn->setIcon(
        IconHelper::loadColoredIcon(":/Images/Icons/edition_rust.svg", kRustAccent, 16));
    m_leftLayout->addWidget(m_allCategoryBtn);
    connect(m_allCategoryBtn, &QPushButton::clicked, this, [this]() { setCategoryFilter(QString()); });

    // ── 实例分类 ──
    QWidget *categoryHeaderRow = new QWidget();
    QHBoxLayout *categoryHeaderLayout = new QHBoxLayout(categoryHeaderRow);
    categoryHeaderLayout->setContentsMargins(0, 0, 0, 0);
    categoryHeaderLayout->setSpacing(4);

    QLabel *categoryTitle = new QLabel(tr("实例分类"));
    categoryTitle->setObjectName("instanceSidebarSectionTitle");
    categoryHeaderLayout->addWidget(categoryTitle);
    categoryHeaderLayout->addStretch();

    QPushButton *addCategoryBtn = new QPushButton(QStringLiteral("+"));
    addCategoryBtn->setObjectName("instanceSidebarAddBtn");
    addCategoryBtn->setFixedSize(18, 18);
    addCategoryBtn->setCursor(Qt::PointingHandCursor);
    addCategoryBtn->setToolTip(tr("新建分类"));
    addCategoryBtn->setFocusPolicy(Qt::NoFocus);
    categoryHeaderLayout->addWidget(addCategoryBtn);
    connect(addCategoryBtn, &QPushButton::clicked, this,
            &RustInstanceSelectPage::onAddCategoryClicked);

    m_leftLayout->addWidget(categoryHeaderRow);

    m_categoryButtonsWidget = new QWidget();
    m_categoryButtonsLayout = new QVBoxLayout(m_categoryButtonsWidget);
    m_categoryButtonsLayout->setContentsMargins(0, 0, 0, 0);
    m_categoryButtonsLayout->setSpacing(4);
    m_leftLayout->addWidget(m_categoryButtonsWidget);

    m_leftLayout->addItem(new QSpacerItem(0, 0, QSizePolicy::Fixed, QSizePolicy::Expanding));

    QFrame *bottomSeparator = new QFrame();
    bottomSeparator->setObjectName("instanceSidebarSeparator");
    bottomSeparator->setFixedHeight(1);
    m_leftLayout->addWidget(bottomSeparator);

    QPushButton *dataDirBtn = new QPushButton(tr("打开数据目录"));
    dataDirBtn->setObjectName("instanceBindFolderBtn");
    dataDirBtn->setFixedHeight(34);
    dataDirBtn->setIconSize(QSize(16, 16));
    dataDirBtn->setIcon(
        IconHelper::loadColoredIcon(":/Images/Icons/nav_folder.svg", QColor("#666666"), 16));
    dataDirBtn->setCursor(Qt::PointingHandCursor);
    m_leftLayout->addWidget(dataDirBtn);
    connect(dataDirBtn, &QPushButton::clicked, this, &RustInstanceSelectPage::onOpenDataDirClicked);
}

void RustInstanceSelectPage::rebuildCategoryButtons()
{
    if (!m_categoryButtonsLayout)
        return;

    while (QLayoutItem *item = m_categoryButtonsLayout->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    m_categoryButtons.clear();

    m_allCategoryBtn->setChecked(m_currentCategory.isEmpty());

    const QStringList categories = HorizonInstanceManager::instance()->categories();
    auto addCategoryButton = [this](const QString &text, const QString &filterValue) {
        QPushButton *btn = new QPushButton(text);
        btn->setObjectName("instanceFolderNavBtn");
        btn->setFixedHeight(30);
        btn->setCheckable(true);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setProperty("categoryFilter", filterValue);
        btn->setChecked(m_currentCategory == filterValue);
        m_categoryButtonsLayout->addWidget(btn);
        connect(btn, &QPushButton::clicked, this,
                [this, filterValue]() { setCategoryFilter(filterValue); });
        if (filterValue != kUncategorized) {
            btn->setContextMenuPolicy(Qt::CustomContextMenu);
            const QString categoryName = filterValue;
            connect(btn, &QWidget::customContextMenuRequested, this,
                    [this, categoryName, btn](const QPoint &pos) {
                showCategoryMenu(categoryName, btn->mapToGlobal(pos));
            });
        }
        m_categoryButtons.append(btn);
        return btn;
    };

    for (const QString &category : categories)
        addCategoryButton(category, category);

    // 有分类之后，「未分类」才有意义：方便把还没归类的实例挑出来
    if (!categories.isEmpty()) {
        const HorizonInstanceManager *manager = HorizonInstanceManager::instance();
        bool hasUncategorized = false;
        for (const HorizonInstance &inst : manager->instances()) {
            if (inst.category.isEmpty()) {
                hasUncategorized = true;
                break;
            }
        }
        if (hasUncategorized || m_currentCategory == kUncategorized)
            addCategoryButton(tr("未分类"), kUncategorized);
    }

    QTimer::singleShot(0, this, [this]() { updateHighlight(); });
}

void RustInstanceSelectPage::setCategoryFilter(const QString &category)
{
    m_currentCategory = category;
    rebuildCategoryButtons();
    rebuildCards();
}

void RustInstanceSelectPage::onAddCategoryClicked()
{
    bool ok = false;
    const QString name = AppInputDialog::getText(this, tr("新建分类"), tr("分类名称"),
                                                 QLineEdit::Normal, QString(), &ok);
    if (!ok || name.trimmed().isEmpty())
        return;
    if (HorizonInstanceManager::instance()->addCategory(name.trimmed()))
        NotificationManager::showSuccess(this, tr("已新建分类：%1").arg(name.trimmed()));
    else
        NotificationManager::showInfo(this, tr("分类「%1」已经存在了。").arg(name.trimmed()));
}

void RustInstanceSelectPage::onRenameCategory(const QString &category)
{
    bool ok = false;
    const QString name = AppInputDialog::getText(this, tr("重命名分类"), tr("分类名称"),
                                                 QLineEdit::Normal, category, &ok);
    if (!ok || name.trimmed().isEmpty() || name.trimmed() == category)
        return;
    if (HorizonInstanceManager::instance()->renameCategory(category, name.trimmed())) {
        if (m_currentCategory == category)
            m_currentCategory = name.trimmed();
        rebuildCategoryButtons();
    } else {
        NotificationManager::showInfo(this, tr("分类「%1」已经存在了。").arg(name.trimmed()));
    }
}

void RustInstanceSelectPage::onDeleteCategory(const QString &category)
{
    const AppMessageBox::StandardButton reply = AppMessageBox::question(
        this, tr("删除分类"),
        tr("删除分类「%1」？\n分类里的实例会回到「未分类」，实例本身不会被删掉。").arg(category),
        AppMessageBox::Yes | AppMessageBox::No, AppMessageBox::No);
    if (reply != AppMessageBox::Yes)
        return;

    if (HorizonInstanceManager::instance()->removeCategory(category)) {
        if (m_currentCategory == category)
            m_currentCategory.clear();
        rebuildCategoryButtons();
        rebuildCards();
    }
}

void RustInstanceSelectPage::showCategoryMenu(const QString &category, QPoint globalPos)
{
    QMenu menu(this);
    QAction *renameAction = menu.addAction(tr("重命名分类"));
    QAction *deleteAction = menu.addAction(tr("删除分类"));
    QAction *chosen = menu.exec(globalPos);
    if (chosen == renameAction)
        onRenameCategory(category);
    else if (chosen == deleteAction)
        onDeleteCategory(category);
}

void RustInstanceSelectPage::updateHighlight()
{
    if (!m_folderHighlight)
        return;
    QPushButton *target = nullptr;
    if (m_currentCategory.isEmpty())
        target = m_allCategoryBtn;
    else {
        for (QPushButton *btn : m_categoryButtons) {
            if (btn->isChecked()) {
                target = btn;
                break;
            }
        }
    }
    if (!target) {
        m_folderHighlight->setVisible(false);
        return;
    }
    slideHighlightTo(target);
}

void RustInstanceSelectPage::slideHighlightTo(QPushButton *target)
{
    if (!target || !m_folderHighlight || !m_leftWidget)
        return;
    const QPoint topLeft = target->mapTo(m_leftWidget, QPoint(0, 0));
    const QRect endRect(topLeft, target->size());
    if (!endRect.isValid() || endRect.width() <= 0) {
        QTimer::singleShot(0, this, [this, target]() { slideHighlightTo(target); });
        return;
    }
    m_folderHighlight->setVisible(true);
    m_folderHighlight->setGeometry(endRect);
    m_folderHighlight->raise();
}

void RustInstanceSelectPage::initRightMainBar()
{
    m_rightLayout = new QVBoxLayout();
    m_rightLayout->setContentsMargins(10, 10, 10, 10);
    m_rightLayout->setSpacing(10);

    m_topLayout = new QHBoxLayout();
    m_topLayout->setContentsMargins(0, 0, 0, 0);
    m_topLayout->setSpacing(8);

    m_viewSwitch = new ContentViewSwitch(this);
    m_viewSwitch->setViewMode(ContentViewSwitch::loadPersisted("rust_instance_select",
                                                              ContentViewSwitch::List));
    m_viewMode = static_cast<int>(m_viewSwitch->viewMode());
    connect(m_viewSwitch, &ContentViewSwitch::viewModeChanged,
            this, &RustInstanceSelectPage::onViewModeChanged);
    m_topLayout->addWidget(m_viewSwitch);

    m_searchEdit = new QLineEdit();
    m_searchEdit->setObjectName("modSearchEdit");
    m_searchEdit->setPlaceholderText(tr("搜索实例名称或版本…"));
    m_searchEdit->setClearButtonEnabled(true);
    m_searchEdit->setFixedHeight(34);
    m_searchEdit->setMinimumWidth(140);
    m_searchEdit->setMaximumWidth(220);
    m_searchEdit->addAction(
        IconHelper::loadColoredIcon(":/Images/Icons/search.svg",
                                    QColor(ThemeManager::instance()->currentThemeColor()), 16),
        QLineEdit::LeadingPosition);
    connect(m_searchEdit, &QLineEdit::textChanged, this,
            &RustInstanceSelectPage::onSearchChanged);
    m_topLayout->addWidget(m_searchEdit);

    m_sortCombo = new QComboBox();
    m_sortCombo->setObjectName("sortCombo");
    m_sortCombo->setFixedHeight(34);
    m_sortCombo->setMinimumWidth(104);
    m_sortCombo->addItem(tr("最近游玩"), SortRecent);
    m_sortCombo->addItem(tr("名称"), SortName);
    m_sortCombo->addItem(tr("创建时间"), SortCreated);
    m_sortCombo->addItem(tr("占用空间"), SortSize);
    for (int i = 0; i < m_sortCombo->count(); ++i) {
        if (m_sortCombo->itemData(i).toInt() == m_sortMode) {
            m_sortCombo->setCurrentIndex(i);
            break;
        }
    }
    connect(m_sortCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            &RustInstanceSelectPage::onSortChanged);
    m_topLayout->addWidget(m_sortCombo);
    m_topLayout->addStretch();

    m_batchBtn = new QPushButton(tr("批量管理"));
    m_batchBtn->setObjectName("instanceActionBtn");
    m_batchBtn->setCheckable(true);
    m_batchBtn->setCursor(Qt::PointingHandCursor);
    connect(m_batchBtn, &QPushButton::toggled, this, &RustInstanceSelectPage::onBatchToggled);
    m_topLayout->addWidget(m_batchBtn);
    if (HorizonAndroidApp::isAndroidRuntime())
        m_batchBtn->hide();

    QPushButton *buildsBtn = new QPushButton(tr("版本与更新"));
    buildsBtn->setObjectName("instanceActionBtn");
    QPushButton *newBtn = new QPushButton(tr("新建实例"));
    newBtn->setObjectName("instanceActionBtn");
    m_topLayout->addWidget(buildsBtn);
    m_topLayout->addWidget(newBtn);
    m_rightLayout->addLayout(m_topLayout);

    connect(buildsBtn, &QPushButton::clicked, this, &RustInstanceSelectPage::manageBuildsRequested);
    connect(newBtn, &QPushButton::clicked, this, &RustInstanceSelectPage::onCreateInstanceClicked);

    // ── 顶部任务条：升级下载 / 复制实例 / 批量备份共用 ──
    m_taskBanner = new QWidget();
    m_taskBanner->setObjectName("instanceTaskBanner");
    QHBoxLayout *taskLayout = new QHBoxLayout(m_taskBanner);
    taskLayout->setContentsMargins(12, 8, 12, 8);
    taskLayout->setSpacing(12);
    m_taskLabel = new QLabel(m_taskBanner);
    m_taskLabel->setObjectName("instanceTaskLabel");
    m_taskLabel->setWordWrap(true);
    taskLayout->addWidget(m_taskLabel, 1);
    m_taskProgress = new QProgressBar(m_taskBanner);
    m_taskProgress->setFixedWidth(180);
    m_taskProgress->setTextVisible(false);
    taskLayout->addWidget(m_taskProgress);
    m_taskBanner->hide();
    m_rightLayout->addWidget(m_taskBanner);

    QFrame *separator = new QFrame();
    separator->setObjectName("instanceListSeparator");
    separator->setFrameShape(QFrame::HLine);
    separator->setFrameShadow(QFrame::Sunken);
    m_rightLayout->addWidget(separator);

    // ── 批量操作条 ──
    m_batchBar = new QWidget();
    m_batchBar->setObjectName("instanceBatchBar");
    QHBoxLayout *batchLayout = new QHBoxLayout(m_batchBar);
    batchLayout->setContentsMargins(12, 8, 12, 8);
    batchLayout->setSpacing(8);
    m_batchLabel = new QLabel(tr("已选 0 个实例"));
    m_batchLabel->setObjectName("instanceBatchLabel");
    batchLayout->addWidget(m_batchLabel);
    batchLayout->addStretch();

    auto makeBatchBtn = [this](const QString &text) {
        QPushButton *btn = new QPushButton(text);
        btn->setObjectName("instanceBatchBtn");
        btn->setCursor(Qt::PointingHandCursor);
        return btn;
    };
    QPushButton *selectAllBtn = makeBatchBtn(tr("全选"));
    QPushButton *clearBtn = makeBatchBtn(tr("清空"));
    m_batchBackupBtn = makeBatchBtn(tr("备份存档"));
    m_batchDeleteBtn = makeBatchBtn(tr("删除实例"));
    QPushButton *exitBtn = makeBatchBtn(tr("退出批量"));
    batchLayout->addWidget(selectAllBtn);
    batchLayout->addWidget(clearBtn);
    batchLayout->addWidget(m_batchBackupBtn);
    batchLayout->addWidget(m_batchDeleteBtn);
    batchLayout->addWidget(exitBtn);
    m_batchBar->hide();
    m_rightLayout->addWidget(m_batchBar);

    connect(selectAllBtn, &QPushButton::clicked, this, [this]() {
        m_instanceListWidget->selectAll();
    });
    connect(clearBtn, &QPushButton::clicked, this, [this]() {
        m_instanceListWidget->clearSelection();
    });
    connect(m_batchBackupBtn, &QPushButton::clicked, this, &RustInstanceSelectPage::batchBackup);
    connect(m_batchDeleteBtn, &QPushButton::clicked, this, &RustInstanceSelectPage::batchDelete);
    connect(exitBtn, &QPushButton::clicked, this, [this]() { m_batchBtn->setChecked(false); });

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
    emptyLayout->setSpacing(16);
    m_emptyLabel = new QLabel(
        tr("还没有 Rust 版实例\n先在「版本与更新」里装好运行时和游戏版本，再回来新建实例。"),
        m_emptyState);
    m_emptyLabel->setObjectName("sectionSubtitle");
    m_emptyLabel->setAlignment(Qt::AlignCenter);
    emptyLayout->addStretch();
    emptyLayout->addWidget(m_emptyLabel);
    QPushButton *emptyNewBtn = new QPushButton(tr("新建实例"));
    emptyNewBtn->setObjectName("instanceActionBtn");
    emptyNewBtn->setCursor(Qt::PointingHandCursor);
    emptyLayout->addWidget(emptyNewBtn, 0, Qt::AlignHCenter);
    emptyLayout->addStretch();
    connect(emptyNewBtn, &QPushButton::clicked, this, &RustInstanceSelectPage::onCreateInstanceClicked);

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
        if (m_batchMode)
            return; // 批量模式下单击只是勾选，不启动游戏
        const QString id = item->data(Qt::UserRole).toString();
        if (!id.isEmpty())
            launchInstance(id);
    });
    connect(m_instanceListWidget, &QListWidget::itemSelectionChanged, this,
            &RustInstanceSelectPage::onBatchSelectionChanged);
    if (HorizonAndroidApp::isAndroidRuntime()) {
        m_instanceListWidget->setContextMenuPolicy(Qt::NoContextMenu);
    } else {
        m_instanceListWidget->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(m_instanceListWidget, &QListWidget::customContextMenuRequested, this,
                [this](const QPoint &pos) {
            QListWidgetItem *item = m_instanceListWidget->itemAt(pos);
            if (!item)
                return;
            const QString id = item->data(Qt::UserRole).toString();
            if (!id.isEmpty())
                showInstanceMenu(id, m_instanceListWidget->mapToGlobal(pos));
        });
    }
}

void RustInstanceSelectPage::refresh()
{
    rebuildCategoryButtons();
    rebuildCards();
    updateBatchBar();
}

void RustInstanceSelectPage::onManagerChanged()
{
    if (!isVisible())
        return;
    // 分类可能被删掉 / 改名：当前筛选值失效时退回「全部实例」
    const QStringList categories = HorizonInstanceManager::instance()->categories();
    if (!m_currentCategory.isEmpty() && m_currentCategory != kUncategorized
        && !categories.contains(m_currentCategory)) {
        m_currentCategory.clear();
    }
    refresh();
}

void RustInstanceSelectPage::onGameStateChanged()
{
    if (isVisible())
        refresh();
}

void RustInstanceSelectPage::onViewModeChanged(ContentViewSwitch::ViewMode mode)
{
    if (m_batchMode && mode == ContentViewSwitch::Masonry) {
        // 批量管理只在列表视图里选，切瀑布流时自动切回列表
        m_viewSwitch->setViewMode(ContentViewSwitch::List);
        return;
    }
    m_viewMode = static_cast<int>(mode);
    ContentViewSwitch::savePersisted("rust_instance_select", mode);
    rebuildCards();
}

void RustInstanceSelectPage::onSearchChanged(const QString &text)
{
    m_searchQuery = text.trimmed();
    rebuildCards();
}

void RustInstanceSelectPage::onSortChanged(int index)
{
    if (!m_sortCombo || index < 0)
        return;
    m_sortMode = m_sortCombo->itemData(index).toInt();
    SettingsManager::instance()->setProperty(kSortKey, m_sortMode);
    rebuildCards();
}

void RustInstanceSelectPage::clearMasonry()
{
    while (QLayoutItem *item = m_masonryLayout->takeAt(0))
        delete item;
}

bool RustInstanceSelectPage::matchesSearch(const HorizonInstance &inst, const QString &keyword) const
{
    const QString needle = keyword.trimmed();
    if (needle.isEmpty())
        return true;
    return inst.name.contains(needle, Qt::CaseInsensitive)
           || inst.tag.contains(needle, Qt::CaseInsensitive)
           || inst.category.contains(needle, Qt::CaseInsensitive)
           || inst.id.contains(needle, Qt::CaseInsensitive);
}

QVector<HorizonInstance> RustInstanceSelectPage::filteredInstances() const
{
    HorizonInstanceManager *manager = HorizonInstanceManager::instance();
    QVector<HorizonInstance> source =
        HorizonAndroidApp::isAndroidRuntime() ? androidProfileInstances() : manager->instances();
    QVector<HorizonInstance> result;
    for (const HorizonInstance &inst : source) {
        if (!HorizonAndroidApp::isAndroidRuntime()) {
            if (m_currentCategory == kUncategorized) {
                if (!inst.category.isEmpty())
                    continue;
            } else if (!m_currentCategory.isEmpty() && inst.category != m_currentCategory) {
                continue;
            }
        }
        if (!matchesSearch(inst, m_searchQuery))
            continue;
        result.append(inst);
    }

    const auto sizeOf = [this](const HorizonInstance &inst) {
        return m_sizes.value(inst.id, -1);
    };
    switch (m_sortMode) {
    case SortName:
        std::sort(result.begin(), result.end(), [](const HorizonInstance &a,
                                                   const HorizonInstance &b) {
            return QString::localeAwareCompare(a.name, b.name) < 0;
        });
        break;
    case SortCreated:
        std::sort(result.begin(), result.end(), [](const HorizonInstance &a,
                                                   const HorizonInstance &b) {
            if (a.createdAt == b.createdAt)
                return QString::localeAwareCompare(a.name, b.name) < 0;
            return a.createdAt > b.createdAt;
        });
        break;
    case SortSize:
        std::sort(result.begin(), result.end(), [&sizeOf](const HorizonInstance &a,
                                                          const HorizonInstance &b) {
            const qint64 sa = sizeOf(a);
            const qint64 sb = sizeOf(b);
            if (sa == sb)
                return QString::localeAwareCompare(a.name, b.name) < 0;
            if (sa < 0)
                return false;
            if (sb < 0)
                return true;
            return sa > sb;
        });
        break;
    case SortRecent:
    default:
        std::sort(result.begin(), result.end(), [](const HorizonInstance &a,
                                                   const HorizonInstance &b) {
            if (a.lastPlayed == b.lastPlayed)
                return QString::localeAwareCompare(a.name, b.name) < 0;
            return a.lastPlayed > b.lastPlayed;
        });
        break;
    }
    return result;
}

void RustInstanceSelectPage::rebuildMasonry(bool skipSizeCalculation)
{
    clearMasonry();
    for (const HorizonInstance &inst : filteredInstances())
        addMasonryCard(inst);
    m_masonryContainer->updateGeometry();
    if (!skipSizeCalculation)
        startAsyncSizeCalculation();
}

void RustInstanceSelectPage::rebuildCards(bool skipSizeCalculation)
{
    m_sizeLabels.clear();
    m_instanceListWidget->clear();
    clearMasonry();

    const bool showMasonry = (m_viewMode == ContentViewSwitch::Masonry) && !m_batchMode;
    const QVector<HorizonInstance> list = filteredInstances();
    for (const HorizonInstance &inst : list) {
        addListCard(inst, m_instanceListWidget);
        if (showMasonry)
            addMasonryCard(inst);
    }

    if (list.isEmpty()) {
        if (HorizonAndroidApp::isAndroidRuntime()) {
            m_emptyLabel->setText(tr("还没有可用的 Rust 版配置。\n点「版本与更新」里的打开启动器，或在上面新建一个配置。"));
        } else if (HorizonInstanceManager::instance()->instances().isEmpty()) {
            m_emptyLabel->setText(
                tr("还没有 Rust 版实例\n先在「版本与更新」里装好运行时和游戏版本，再回来新建实例。"));
        } else if (!m_searchQuery.isEmpty()) {
            m_emptyLabel->setText(tr("没有找到符合条件的实例\n换个关键词，或者切回「全部实例」看看。"));
        } else {
            m_emptyLabel->setText(tr("这个分类里还没有实例\n在实例卡片上点「更多」就能把实例归进来。"));
        }
        m_viewStack->setCurrentIndex(2);
    } else {
        m_viewStack->setCurrentIndex(showMasonry ? 1 : 0);
    }

    if (!skipSizeCalculation)
        startAsyncSizeCalculation();
    updateBatchBar();
}

QString RustInstanceSelectPage::stateText(const HorizonInstance &inst) const
{
    if (HorizonAndroidApp::isAndroidRuntime()) {
        if (!HorizonAndroidApp::resourcesReady())
            return tr("待准备资源");
        return tr("可启动");
    }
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

QString RustInstanceSelectPage::sizeText(const QString &id) const
{
    if (!m_sizes.contains(id))
        return tr("计算中...");
    const qint64 bytes = m_sizes.value(id);
    return bytes < 0 ? tr("未知") : HorizonPaths::humanSize(bytes);
}

bool RustInstanceSelectPage::isInstanceRunning(const QString &id) const
{
    HorizonSession *session = HorizonSession::instance();
    return session->isGameRunning() && session->runningInstanceId() == id;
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

    if (isInstanceRunning(inst.id)) {
        QLabel *runningChip = new QLabel(tr("运行中"));
        runningChip->setObjectName("modChip");
        runningChip->setProperty("cardRole", "chip");
        runningChip->setStyleSheet("color:#16A34A; font-weight:600;");
        nameLayout->addWidget(runningChip);
    } else if (inst.id == HorizonInstanceManager::instance()->activeInstanceId()) {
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
    chipsLayout->setSpacing(14);
    auto addChip = [&](const QString &iconPath, const QString &text) {
        if (text.trimmed().isEmpty())
            return;
        chipsLayout->addWidget(new CardMetaLabel(iconPath, text, chipsWidget));
    };
    auto addStatusChip = [&](const QString &text) {
        QLabel *chip = new QLabel(text, chipsWidget);
        chip->setObjectName("modChip");
        chip->setProperty("cardRole", "chip");
        chipsLayout->addWidget(chip);
    };

    addChip(CardMetaIcons::version(), inst.tag.isEmpty() ? tr("未绑定版本") : inst.tag);
    addStatusChip(stateText(inst));
    if (!inst.category.isEmpty())
        addChip(CardMetaIcons::category(), inst.category);
    addChip(CardMetaIcons::time(), inst.lastPlayed.isValid()
                ? inst.lastPlayed.toString(QStringLiteral("yyyy-MM-dd HH:mm"))
                : tr("从未游玩"));

    auto *sizeChip = new CardMetaLabel(CardMetaIcons::size(), sizeText(inst.id), chipsWidget);
    chipsLayout->addWidget(sizeChip);
    m_sizeLabels[inst.id].append(sizeChip);

    chipsLayout->addStretch();
    infoLayout->addWidget(chipsWidget);
    mainLayout->addLayout(infoLayout, 1);

    const bool running = isInstanceRunning(inst.id);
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
    if (running) {
        QPushButton *stopBtn = createBtn(":/Images/Icons/stop.svg", tr("停止游戏"),
                                         QColor(QStringLiteral("#DC2626")));
        connect(stopBtn, &QPushButton::clicked, this, []() {
            HorizonSession::instance()->stopGame();
        });
        btnLayout->addWidget(stopBtn);
    } else {
        QPushButton *playBtn = createBtn(":/Images/Icons/play.svg", tr("启动游戏"), themeColor);
        connect(playBtn, &QPushButton::clicked, this, [this, id]() { launchInstance(id); });
        btnLayout->addWidget(playBtn);
    }

    if (!HorizonAndroidApp::isAndroidRuntime()) {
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
    }

    if (HorizonAndroidApp::isAndroidRuntime()) {
        bool ok = false;
        const uint profile = id.toUInt(&ok);
        if (ok && profile != HorizonAndroidApp::activeProfileId()) {
            QPushButton *currentBtn =
                createBtn(":/Images/Icons/check.svg", tr("设为当前配置"), themeColor);
            connect(currentBtn, &QPushButton::clicked, this,
                    [this, id]() { setActiveProfile(id); });
            btnLayout->addWidget(currentBtn);
        }
    }

    if (HorizonAndroidApp::isAndroidRuntime()) {
        QPushButton *manageBtn =
            createBtn(":/Images/Icons/instance_settings.svg", tr("管理实例"), themeColor);
        connect(manageBtn, &QPushButton::clicked, this,
                [this, id]() { emit manageRequested(id); });
        btnLayout->addWidget(manageBtn);
    }

    QPushButton *folderBtn = createBtn(":/Images/Icons/folder.svg", tr("打开实例文件夹"),
                                       themeColor);
    connect(folderBtn, &QPushButton::clicked, this, [this, id]() { openInstanceFolder(id); });
    btnLayout->addWidget(folderBtn);

    if (!HorizonAndroidApp::isAndroidRuntime()) {
        QPushButton *renameBtn = createBtn(":/Images/Icons/modify.svg", tr("重命名"), themeColor);
        connect(renameBtn, &QPushButton::clicked, this, [this, id]() { renameInstance(id); });
        btnLayout->addWidget(renameBtn);
    }

    QPushButton *deleteBtn = createBtn(":/Images/Icons/delete.svg", tr("删除实例"),
                                       QColor("#F44336"));
    deleteBtn->setEnabled(!running);
    connect(deleteBtn, &QPushButton::clicked, this, [this, id]() { deleteInstance(id); });
    btnLayout->addWidget(deleteBtn);

    if (!HorizonAndroidApp::isAndroidRuntime()) {
        QPushButton *moreBtn = createBtn(":/Images/Icons/grid.svg", tr("更多"), themeColor);
        connect(moreBtn, &QPushButton::clicked, this, [this, id, moreBtn]() {
            showInstanceMenu(id, moreBtn->mapToGlobal(QPoint(0, moreBtn->height())));
        });
        btnLayout->addWidget(moreBtn);
    }

    mainLayout->addLayout(btnLayout);

    CardHoverReveal::attach(cardWidget);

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
    logo->raise();

    QWidget *body = new QWidget(card);
    QVBoxLayout *bv = new QVBoxLayout(body);
    bv->setContentsMargins(12, 12, 12, 10);
    bv->setSpacing(6);

    QLabel *nameLabel = new QLabel(inst.name, body);
    nameLabel->setObjectName("contentCardName");
    bv->addWidget(nameLabel);

    QWidget *chipsWidget = new QWidget(body);
    // 卡片只有 260 宽，几个小标签一行放不下：用流式布局自动折行，避免文字被截断
    FlowLayout *chipsLayout = new FlowLayout(nullptr, 0, 12, 6);
    chipsWidget->setLayout(chipsLayout);
    auto addMetaChip = [&](const QString &iconPath, const QString &text) {
        if (text.trimmed().isEmpty())
            return;
        chipsLayout->addWidget(
            CardMetaLabel::makeMasonryChip(iconPath, text, chipsWidget));
    };
    auto addStatusChip = [&](const QString &text, const QColor &color = QColor()) {
        QLabel *chip = new QLabel(text, chipsWidget);
        chip->setObjectName("contentChip");
        if (color.isValid())
            chip->setStyleSheet(QStringLiteral("color:%1;").arg(color.name()));
        chipsLayout->addWidget(chip);
    };
    if (isInstanceRunning(inst.id))
        addStatusChip(tr("运行中"), QColor(QStringLiteral("#16A34A")));
    addMetaChip(CardMetaIcons::version(), inst.tag.isEmpty() ? tr("未绑定版本") : inst.tag);
    addStatusChip(stateText(inst));

    auto *sizeChip = CardMetaLabel::makeMasonryChip(CardMetaIcons::size(),
                                                    sizeText(inst.id), chipsWidget);
    chipsLayout->addWidget(sizeChip);
    m_sizeLabels[inst.id].append(sizeChip);

    addMetaChip(CardMetaIcons::time(), inst.lastPlayed.isValid()
                ? inst.lastPlayed.toString(QStringLiteral("yyyy-MM-dd HH:mm"))
                : tr("从未游玩"));
    bv->addWidget(chipsWidget);

    const bool running = isInstanceRunning(inst.id);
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
    if (running) {
        QPushButton *stopBtn = createBtn(":/Images/Icons/stop.svg", tr("停止游戏"));
        stopBtn->setIcon(IconHelper::loadColoredIcon(":/Images/Icons/stop.svg",
                                                     QColor(QStringLiteral("#DC2626")), 17));
        connect(stopBtn, &QPushButton::clicked, this, []() {
            HorizonSession::instance()->stopGame();
        });
        btnLayout->addWidget(stopBtn);
    } else {
        QPushButton *playBtn = createBtn(":/Images/Icons/play.svg", tr("启动游戏"));
        connect(playBtn, &QPushButton::clicked, this, [this, id]() { launchInstance(id); });
        btnLayout->addWidget(playBtn);
    }

    if (!HorizonAndroidApp::isAndroidRuntime()) {
        QPushButton *settingsBtn = createBtn(":/Images/Icons/instance_settings.svg", tr("实例设置"));
        connect(settingsBtn, &QPushButton::clicked, this,
                [this, id]() { emit settingsRequested(id); });
        btnLayout->addWidget(settingsBtn);

        QPushButton *healthBtn = createBtn(":/Images/Icons/check.svg", tr("启动前体检"));
        connect(healthBtn, &QPushButton::clicked, this,
                [this, id]() { emit healthCheckRequested(id); });
        btnLayout->addWidget(healthBtn);
    }

    if (HorizonAndroidApp::isAndroidRuntime()) {
        bool ok = false;
        const uint profile = id.toUInt(&ok);
        if (ok && profile != HorizonAndroidApp::activeProfileId()) {
            QPushButton *currentBtn = createBtn(":/Images/Icons/check.svg", tr("设为当前配置"));
            connect(currentBtn, &QPushButton::clicked, this,
                    [this, id]() { setActiveProfile(id); });
            btnLayout->addWidget(currentBtn);
        }
    }

    if (HorizonAndroidApp::isAndroidRuntime()) {
        QPushButton *manageBtn =
            createBtn(":/Images/Icons/instance_settings.svg", tr("管理实例"));
        connect(manageBtn, &QPushButton::clicked, this,
                [this, id]() { emit manageRequested(id); });
        btnLayout->addWidget(manageBtn);
    }

    QPushButton *folderBtn = createBtn(":/Images/Icons/folder.svg", tr("打开实例文件夹"));
    connect(folderBtn, &QPushButton::clicked, this, [this, id]() { openInstanceFolder(id); });
    btnLayout->addWidget(folderBtn);

    if (!HorizonAndroidApp::isAndroidRuntime()) {
        QPushButton *moreBtn = createBtn(":/Images/Icons/grid.svg", tr("更多"));
        connect(moreBtn, &QPushButton::clicked, this, [this, id, moreBtn]() {
            showInstanceMenu(id, moreBtn->mapToGlobal(QPoint(0, moreBtn->height())));
        });
        btnLayout->addWidget(moreBtn);
    }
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
    if (isInstanceRunning(id)) {
        NotificationManager::showInfo(this, tr("这个实例正在运行，先退出游戏再启动。"));
        return;
    }
    emit launchRequested(id);
}

void RustInstanceSelectPage::renameInstance(const QString &id)
{
    if (HorizonAndroidApp::isAndroidRuntime()) {
        NotificationManager::showInfo(
            this, tr("Rust 版配置没有单独的名字，统一按 Profile 编号区分。"));
        return;
    }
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
    if (HorizonAndroidApp::isAndroidRuntime()) {
        bool ok = false;
        const uint profile = id.toUInt(&ok);
        if (!ok || profile == 0) {
            NotificationManager::showInfo(this, tr("默认配置不能删除。"));
            return;
        }
        const AppMessageBox::StandardButton reply = AppMessageBox::question(
            this, tr("删除配置"),
            tr("确定删除 Profile %1 吗？\n这个配置的存档、模组和资源包会一起删掉，不能恢复。")
                .arg(QString::number(profile + 1)),
            AppMessageBox::Yes | AppMessageBox::No, AppMessageBox::No);
        if (reply != AppMessageBox::Yes)
            return;
        QString error;
        if (!HorizonAndroidApp::deleteProfile(profile, &error)) {
            NotificationManager::showError(this, error);
            return;
        }
        NotificationManager::showSuccess(
            this, tr("已删除配置 Profile %1").arg(profile + 1));
        emit profileChanged();
        refresh();
        return;
    }
    HorizonInstanceManager *manager = HorizonInstanceManager::instance();
    const HorizonInstance inst = manager->instanceById(id);
    if (inst.id.isEmpty())
        return;
    if (isInstanceRunning(id)) {
        NotificationManager::showInfo(this, tr("这个实例正在运行，先退出游戏再删除。"));
        return;
    }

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
    if (HorizonAndroidApp::isAndroidRuntime()) {
        bool ok = false;
        const uint profile = id.toUInt(&ok);
        const QString dir = HorizonAndroidApp::profileDir(ok ? profile
                                                             : HorizonAndroidApp::activeProfileId());
        if (dir.isEmpty()) {
            NotificationManager::showError(this, tr("找不到这个配置的目录。"));
            return;
        }
        QDir().mkpath(dir);
        if (!QDesktopServices::openUrl(QUrl::fromLocalFile(dir))) {
            NotificationManager::showInfo(
                this, tr("请在文件管理器里打开：%1").arg(QDir::toNativeSeparators(dir)));
        }
        return;
    }
    const HorizonInstance inst = HorizonInstanceManager::instance()->instanceById(id);
    if (inst.id.isEmpty())
        return;
    QDesktopServices::openUrl(QUrl::fromLocalFile(HorizonPaths::instanceDir(id)));
}

void RustInstanceSelectPage::setActiveProfile(const QString &id)
{
    if (!HorizonAndroidApp::isAndroidRuntime())
        return;
    bool ok = false;
    const uint profile = id.toUInt(&ok);
    if (!ok)
        return;
    QString error;
    if (!HorizonAndroidApp::selectProfile(profile, &error)) {
        NotificationManager::showError(this, error);
        return;
    }
    NotificationManager::showSuccess(
        this, tr("已切换到配置 Profile %1").arg(profile + 1));
    emit profileChanged();
    refresh();
}

void RustInstanceSelectPage::duplicateInstance(const QString &id)
{
    HorizonInstanceManager *manager = HorizonInstanceManager::instance();
    const HorizonInstance inst = manager->instanceById(id);
    if (inst.id.isEmpty())
        return;
    if (m_busy) {
        NotificationManager::showInfo(this, tr("正在处理上一件事，稍等一下再复制。"));
        return;
    }
    if (isInstanceRunning(id)) {
        NotificationManager::showInfo(this, tr("这个实例正在运行，先退出游戏再复制。"));
        return;
    }

    bool ok = false;
    const QString defaultName = tr("%1 副本").arg(inst.name);
    const QString name = AppInputDialog::getText(this, tr("复制实例"), tr("新实例名称"),
                                                 QLineEdit::Normal, defaultName, &ok);
    if (!ok || name.trimmed().isEmpty())
        return;

    const HorizonInstance copy = manager->createInstance(name.trimmed(), inst.tag);
    if (copy.id.isEmpty()) {
        NotificationManager::showError(this, tr("复制失败：建不了新实例。"));
        return;
    }
    manager->copyInstanceSettings(id, copy.id);

    m_copyTargetId = copy.id;
    m_copyTargetName = copy.name;
    m_busy = true;
    updateBatchBar();
    showTaskBanner(tr("正在复制实例「%1」…").arg(copy.name), -1);
    m_copyWatcher.setFuture(QtConcurrent::run(copyInstanceDataStatic,
                                              HorizonPaths::instanceDir(id),
                                              HorizonPaths::instanceDir(copy.id)));
}

void RustInstanceSelectPage::backupInstance(const QString &id)
{
    const HorizonInstance inst = HorizonInstanceManager::instance()->instanceById(id);
    if (inst.id.isEmpty())
        return;
    if (m_busy) {
        NotificationManager::showInfo(this, tr("正在处理上一件事，稍等一下再备份。"));
        return;
    }

    const QStringList worlds = HorizonMaintenance::worldNames(id);
    if (worlds.isEmpty()) {
        NotificationManager::showInfo(this, tr("这个实例里还没有存档。"));
        return;
    }

    m_busy = true;
    m_backupDone = 0;
    updateBatchBar();
    showTaskBanner(tr("正在备份 %1 的 %2 个存档…").arg(inst.name).arg(worlds.size()), -1);
    m_backupWatcher.setFuture(QtConcurrent::run(backupInstancesStatic, QStringList{id},
                                                &m_backupDone));
}

void RustInstanceSelectPage::requestUpgrade(const QString &id)
{
    emit upgradeRequested(id);
}

void RustInstanceSelectPage::requestRollback(const QString &id)
{
    emit rollbackRequested(id);
}

void RustInstanceSelectPage::showInstanceMenu(const QString &id, const QPoint &globalPos)
{
    HorizonInstanceManager *manager = HorizonInstanceManager::instance();
    const HorizonInstance inst = manager->instanceById(id);
    if (inst.id.isEmpty())
        return;

    const bool running = isInstanceRunning(id);
    QMenu menu(this);

    QAction *manageAction = menu.addAction(tr("管理实例"));
    QAction *launchAction = menu.addAction(running ? tr("停止游戏") : tr("启动游戏"));
    QAction *healthAction = menu.addAction(tr("启动前体检"));
    healthAction->setEnabled(!running);
    QAction *settingsAction = menu.addAction(tr("实例设置"));
    QAction *logsAction = menu.addAction(tr("日志与诊断"));
    QAction *savesAction = menu.addAction(tr("存档与内容"));
    QAction *shortcutAction = menu.addAction(tr("发送快捷启动到桌面"));
    menu.addSeparator();

    // ── 版本 ──
    QAction *upgradeAction = menu.addAction(tr("升级到最新版"));
    upgradeAction->setEnabled(!running);
    QAction *rollbackAction = nullptr;
    if (!inst.previousTag.isEmpty()) {
        rollbackAction = menu.addAction(tr("回滚到 %1").arg(inst.previousTag));
        rollbackAction->setEnabled(!running && HorizonPaths::isTagInstalled(inst.previousTag));
    }
    QMenu *versionMenu = menu.addMenu(tr("切换到版本"));
    const QStringList installedTags = HorizonPaths::installedTags();
    versionMenu->setEnabled(!running && !installedTags.isEmpty());
    for (const QString &tag : installedTags) {
        QAction *tagAction = versionMenu->addAction(tag);
        tagAction->setCheckable(true);
        tagAction->setChecked(tag == inst.tag);
        tagAction->setData(tag);
        // 当前版本本身不用切；没准备资源也允许切，切完会提示去准备
        tagAction->setEnabled(!running && tag != inst.tag);
    }
    menu.addSeparator();

    // ── 复制 / 备份 / 分类 ──
    QAction *duplicateAction = menu.addAction(tr("复制实例"));
    duplicateAction->setEnabled(!running && !m_busy);
    QAction *backupAction = menu.addAction(tr("备份全部存档"));
    backupAction->setEnabled(!m_busy);

    QMenu *categoryMenu = menu.addMenu(tr("归入分类"));
    QAction *uncategorizedAction = categoryMenu->addAction(tr("未分类"));
    uncategorizedAction->setCheckable(true);
    uncategorizedAction->setChecked(inst.category.isEmpty());
    uncategorizedAction->setData(QString());
    categoryMenu->addSeparator();
    for (const QString &category : manager->categories()) {
        QAction *categoryAction = categoryMenu->addAction(category);
        categoryAction->setCheckable(true);
        categoryAction->setChecked(inst.category == category);
        categoryAction->setData(category);
    }
    categoryMenu->addSeparator();
    QAction *newCategoryAction = categoryMenu->addAction(tr("新建分类…"));
    menu.addSeparator();

    QAction *openAction = menu.addAction(tr("打开实例文件夹"));
    QAction *renameAction = menu.addAction(tr("重命名"));
    QAction *deleteAction = menu.addAction(tr("删除实例"));
    deleteAction->setEnabled(!running);

    QAction *chosen = menu.exec(globalPos);
    if (!chosen)
        return;

    if (chosen == manageAction) {
        emit manageRequested(id);
    } else if (chosen == launchAction) {
        if (running)
            HorizonSession::instance()->stopGame();
        else
            launchInstance(id);
    } else if (chosen == healthAction) {
        emit healthCheckRequested(id);
    } else if (chosen == settingsAction) {
        emit settingsRequested(id);
    } else if (chosen == logsAction) {
        emit logsRequested(id);
    } else if (chosen == savesAction) {
        emit savesRequested(id);
    } else if (chosen == shortcutAction) {
        QPixmap icon;
        if (!inst.iconPath.isEmpty() && QFile::exists(inst.iconPath))
            icon.load(inst.iconPath);
        if (icon.isNull())
            icon = IconHelper::loadColoredIcon(QStringLiteral(":/Images/Icons/edition_rust.svg"),
                                               kRustAccent, 192)
                       .pixmap(192, 192);
        QString message;
        if (QuickLaunchManager::createRustInstanceShortcut(
                inst.id, inst.name, HorizonPaths::instanceDir(inst.id), icon, &message)) {
            AppMessageBox::information(
                this, tr("已发送到桌面"),
                tr("桌面已生成「%1」快捷启动文件，双击它就会启动这个 Rust 版实例。")
                    .arg(inst.name));
        } else {
            AppMessageBox::warning(this, tr("发送失败"), message);
        }
    } else if (chosen == upgradeAction) {
        requestUpgrade(id);
    } else if (rollbackAction && chosen == rollbackAction) {
        requestRollback(id);
    } else if (chosen->data().isValid() && chosen->parent() == versionMenu) {
        emit switchVersionRequested(id, chosen->data().toString());
    } else if (chosen == duplicateAction) {
        duplicateInstance(id);
    } else if (chosen == backupAction) {
        backupInstance(id);
    } else if (chosen == newCategoryAction) {
        bool ok = false;
        const QString name = AppInputDialog::getText(this, tr("新建分类"), tr("分类名称"),
                                                     QLineEdit::Normal, QString(), &ok);
        if (ok && !name.trimmed().isEmpty()) {
            manager->setInstanceCategory(id, name.trimmed());
            NotificationManager::showSuccess(
                this, tr("已把「%1」归入分类「%2」").arg(inst.name, name.trimmed()));
        }
    } else if (chosen->parent() == categoryMenu && chosen->data().isValid()) {
        manager->setInstanceCategory(id, chosen->data().toString());
    } else if (chosen == uncategorizedAction) {
        manager->setInstanceCategory(id, QString());
    } else if (chosen == openAction) {
        openInstanceFolder(id);
    } else if (chosen == renameAction) {
        renameInstance(id);
    } else if (chosen == deleteAction) {
        deleteInstance(id);
    }
}

// ---------- 批量管理 ----------

void RustInstanceSelectPage::onBatchToggled(bool checked)
{
    setBatchMode(checked);
}

void RustInstanceSelectPage::setBatchMode(bool on)
{
    m_batchMode = on;

    if (on) {
        // 批量选择只在列表视图里做
        m_viewSwitch->setViewMode(ContentViewSwitch::List);
        m_instanceListWidget->setSelectionMode(QAbstractItemView::ExtendedSelection);
    } else {
        m_instanceListWidget->setSelectionMode(QAbstractItemView::SingleSelection);
        m_instanceListWidget->clearSelection();
    }
    m_batchBar->setVisible(on);
    // 批量模式下选中态交给卡片自己的边框，列表不再铺一层主色底
    m_instanceListWidget->setProperty("batchMode", on);
    m_instanceListWidget->style()->unpolish(m_instanceListWidget);
    m_instanceListWidget->style()->polish(m_instanceListWidget);
    {
        QSignalBlocker blocker(m_batchBtn);
        m_batchBtn->setChecked(on);
    }
    m_batchBtn->setText(on ? tr("退出批量") : tr("批量管理"));
    rebuildCards();
    updateBatchBar();
}

QStringList RustInstanceSelectPage::selectedInstanceIds() const
{
    QStringList ids;
    if (!m_instanceListWidget)
        return ids;
    for (QListWidgetItem *item : m_instanceListWidget->selectedItems()) {
        const QString id = item->data(Qt::UserRole).toString();
        if (!id.isEmpty())
            ids << id;
    }
    return ids;
}

void RustInstanceSelectPage::onBatchSelectionChanged()
{
    if (!m_batchMode)
        return;
    // 列表项是自绘卡片，选中态靠卡片自己的 kbSelected 属性
    for (int i = 0; i < m_instanceListWidget->count(); ++i) {
        QListWidgetItem *item = m_instanceListWidget->item(i);
        QWidget *card = m_instanceListWidget->itemWidget(item);
        if (!card)
            continue;
        const bool selected = item->isSelected();
        if (card->property("kbSelected").toBool() == selected)
            continue;
        card->setProperty("kbSelected", selected);
        card->style()->unpolish(card);
        card->style()->polish(card);
    }
    updateBatchBar();
}

void RustInstanceSelectPage::updateBatchBar()
{
    if (!m_batchBar)
        return;
    const int count = m_batchMode ? selectedInstanceIds().size() : 0;
    m_batchLabel->setText(tr("已选 %1 个实例").arg(count));
    const bool enabled = count > 0 && !m_busy;
    if (m_batchBackupBtn)
        m_batchBackupBtn->setEnabled(enabled);
    if (m_batchDeleteBtn)
        m_batchDeleteBtn->setEnabled(enabled);
}

void RustInstanceSelectPage::batchBackup()
{
    const QStringList ids = selectedInstanceIds();
    if (ids.isEmpty())
        return;
    if (m_busy) {
        NotificationManager::showInfo(this, tr("正在处理上一件事，稍等一下再备份。"));
        return;
    }

    int totalWorlds = 0;
    for (const QString &id : ids)
        totalWorlds += HorizonMaintenance::worldNames(id).size();
    if (totalWorlds == 0) {
        NotificationManager::showInfo(this, tr("选中的实例里还没有存档。"));
        return;
    }

    m_busy = true;
    m_backupDone = 0;
    updateBatchBar();
    showTaskBanner(tr("正在备份 %1 个实例的 %2 个存档…").arg(ids.size()).arg(totalWorlds), -1);
    m_backupWatcher.setFuture(QtConcurrent::run(backupInstancesStatic, ids, &m_backupDone));
}

void RustInstanceSelectPage::batchDelete()
{
    const QStringList ids = selectedInstanceIds();
    if (ids.isEmpty())
        return;
    if (m_busy) {
        NotificationManager::showInfo(this, tr("正在处理上一件事，稍等一下再删除。"));
        return;
    }

    HorizonInstanceManager *manager = HorizonInstanceManager::instance();
    QStringList names;
    for (const QString &id : ids) {
        if (isInstanceRunning(id)) {
            NotificationManager::showInfo(
                this, tr("「%1」正在运行，先退出游戏再批量删除。")
                          .arg(manager->instanceById(id).name));
            return;
        }
        names << manager->instanceById(id).name;
    }

    QString listText = names.mid(0, 8).join(QStringLiteral("\n"));
    if (names.size() > 8)
        listText += tr("\n…共 %1 个").arg(names.size());
    const AppMessageBox::StandardButton reply = AppMessageBox::question(
        this, tr("批量删除实例"),
        tr("确定删除这 %1 个 Rust 版实例吗？\n%2\n\n实例里的存档、备份与设置会一起删掉，不能恢复。")
            .arg(names.size())
            .arg(listText),
        AppMessageBox::Yes | AppMessageBox::No, AppMessageBox::No);
    if (reply != AppMessageBox::Yes)
        return;

    QStringList failed;
    for (const QString &id : ids) {
        if (!manager->removeInstance(id))
            failed << manager->instanceById(id).name;
    }
    if (failed.isEmpty())
        NotificationManager::showSuccess(this, tr("已删除 %1 个实例。").arg(ids.size()));
    else
        NotificationManager::showError(
            this, tr("有 %1 个实例没删掉：%2").arg(failed.size()).arg(failed.join(QStringLiteral("、"))));
    refresh();
}

// ---------- 顶部任务条 ----------

void RustInstanceSelectPage::showTaskBanner(const QString &stage, int percent)
{
    if (!m_taskBanner)
        return;
    m_taskBanner->show();
    if (percent < 0) {
        m_taskLabel->setText(stage);
        m_taskProgress->setRange(0, 0); // 不确定进度：走马灯
    } else {
        m_taskLabel->setText(tr("%1 … %2%").arg(stage).arg(percent));
        m_taskProgress->setRange(0, 100);
        m_taskProgress->setValue(qBound(0, percent, 100));
    }
}

void RustInstanceSelectPage::hideTaskBanner()
{
    if (m_taskBanner)
        m_taskBanner->hide();
}

void RustInstanceSelectPage::onInstanceUpgradeStarted(const QString &instanceId, const QString &tag)
{
    Q_UNUSED(instanceId);
    showTaskBanner(tag.isEmpty() ? tr("正在获取最新版本信息…")
                                 : tr("正在下载新版本 %1…").arg(tag),
                   -1);
}

void RustInstanceSelectPage::onInstanceUpgradeProgress(const QString &instanceId,
                                                       const QString &stage, int percent)
{
    Q_UNUSED(instanceId);
    showTaskBanner(stage, percent);
}

void RustInstanceSelectPage::onInstanceUpgradeFinished(const QString &instanceId, bool ok,
                                                       const QString &message)
{
    Q_UNUSED(instanceId);
    Q_UNUSED(ok);
    Q_UNUSED(message);
    hideTaskBanner();
    refresh();
}

void RustInstanceSelectPage::onCopyFinished()
{
    const QString error = m_copyWatcher.result();
    hideTaskBanner();
    m_busy = false;

    if (error.isEmpty()) {
        NotificationManager::showSuccess(this, tr("已复制实例「%1」。").arg(m_copyTargetName));
    } else {
        // 复制失败时把半成品删掉，避免列表里多出一个不完整的实例
        if (HorizonInstanceManager::instance()->contains(m_copyTargetId))
            HorizonInstanceManager::instance()->removeInstance(m_copyTargetId);
        NotificationManager::showError(this, tr("复制实例失败：%1").arg(error));
    }
    m_copyTargetId.clear();
    m_copyTargetName.clear();
    updateBatchBar();
    refresh();
}

void RustInstanceSelectPage::onBackupFinished()
{
    const QString error = m_backupWatcher.result();
    hideTaskBanner();
    m_busy = false;
    updateBatchBar();

    if (error.isEmpty())
        NotificationManager::showSuccess(this, tr("已备份 %1 个存档。").arg(m_backupDone));
    else
        NotificationManager::showError(
            this, tr("备份了 %1 个存档，下面这些没成功：\n%2").arg(m_backupDone).arg(error));
}

QString RustInstanceSelectPage::copyInstanceDataStatic(const QString &sourceDir,
                                                       const QString &targetDir)
{
    QDir source(sourceDir);
    if (!source.exists())
        return tr("源实例目录不存在。");

    if (!QDir().mkpath(targetDir))
        return tr("建不了目标目录：%1").arg(QDir::toNativeSeparators(targetDir));

    QDirIterator it(sourceDir, QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot | QDir::Hidden,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        const QFileInfo info = it.fileInfo();
        const QString relative = source.relativeFilePath(info.absoluteFilePath());
        const QString target = targetDir + QLatin1Char('/') + relative;
        if (info.isDir()) {
            if (!QDir().mkpath(target))
                return tr("建不了目录：%1").arg(QDir::toNativeSeparators(target));
            continue;
        }
        if (!QDir().mkpath(QFileInfo(target).absolutePath()))
            return tr("建不了目录：%1").arg(QDir::toNativeSeparators(target));
        if (QFile::exists(target) && !QFile::remove(target))
            return tr("覆盖不了文件：%1").arg(QDir::toNativeSeparators(target));
        if (!QFile::copy(info.absoluteFilePath(), target))
            return tr("复制不了文件：%1").arg(QDir::toNativeSeparators(info.absoluteFilePath()));
    }
    return QString();
}

QString RustInstanceSelectPage::backupInstancesStatic(const QStringList &instanceIds,
                                                      int *backedUpWorlds)
{
    int done = 0;
    QStringList errors;
    for (const QString &id : instanceIds) {
        const QStringList worlds = HorizonMaintenance::worldNames(id);
        for (const QString &world : worlds) {
            QString archivePath;
            QString error;
            if (HorizonMaintenance::backupWorld(id, world, tr("实例管理批量备份"), &archivePath,
                                                &error)) {
                ++done;
            } else {
                errors << QStringLiteral("%1 / %2：%3").arg(id, world, error);
            }
        }
    }
    if (backedUpWorlds)
        *backedUpWorlds = done;
    return errors.join(QLatin1Char('\n'));
}

void RustInstanceSelectPage::onCreateInstanceClicked()
{
    if (HorizonAndroidApp::isAndroidRuntime()) {
        quint32 newId = 0;
        QString error;
        if (!HorizonAndroidApp::createProfile(&newId, &error)) {
            NotificationManager::showError(this, error);
            return;
        }
        NotificationManager::showSuccess(
            this, tr("已创建配置 Profile %1").arg(newId + 1));
        emit profileChanged();
        refresh();
        return;
    }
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
    if (!m_currentCategory.isEmpty() && m_currentCategory != kUncategorized)
        HorizonInstanceManager::instance()->setInstanceCategory(instance.id, m_currentCategory);
    HorizonInstanceManager::instance()->setActiveInstanceId(instance.id);
    NotificationManager::showSuccess(this, tr("已创建实例：%1").arg(instance.name));
}

void RustInstanceSelectPage::onOpenDataDirClicked()
{
    const QString dir = HorizonAndroidApp::isAndroidRuntime()
                            ? HorizonAndroidApp::gameFolder()
                            : HorizonPaths::instancesRoot();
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
    if (HorizonAndroidApp::isAndroidRuntime()) {
        QStringList ids;
        for (const HorizonInstance &inst : androidProfileInstances())
            ids << inst.id;
        if (ids.isEmpty())
            return;
        m_sizeWatcher.setFuture(QtConcurrent::run([ids]() {
            QMap<QString, qint64> result;
            for (const QString &id : ids) {
                qint64 total = 0;
                QDirIterator it(HorizonAndroidApp::profileDir(id.toUInt()),
                                QDir::Files | QDir::NoDotAndDotDot | QDir::Hidden,
                                QDirIterator::Subdirectories);
                while (it.hasNext()) {
                    it.next();
                    total += it.fileInfo().size();
                }
                result[id] = total;
            }
            return result;
        }));
        return;
    }

    QStringList ids;
    for (const HorizonInstance &inst : HorizonInstanceManager::instance()->instances())
        ids << inst.id;
    if (ids.isEmpty())
        return;
    m_sizeWatcher.setFuture(QtConcurrent::run(calculateSizesStatic, ids));
}

void RustInstanceSelectPage::onAsyncSizesCalculated()
{
    m_sizes = m_sizeWatcher.future().result();
    for (auto it = m_sizeLabels.cbegin(); it != m_sizeLabels.cend(); ++it) {
        const QList<QLabel *> labels = it.value();
        for (QLabel *label : labels) {
            if (label)
                label->setText(sizeText(it.key()));
        }
    }
    // 按占用排序时，大小回来之后重新排一次（不再触发新一轮统计）
    // 批量选择期间不要重建列表，免得把已勾选的实例清掉
    if (m_sortMode == SortSize && !m_batchMode)
        rebuildCards(true);
}
