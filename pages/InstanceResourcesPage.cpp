/**
 * @file   InstanceResourcesPage.cpp
 * @brief  实例助手 - 资源管理页面实现
 * @author BlockBox Team
 * @date   2026-07-21
 */
#include "InstanceResourcesPage.h"
#include "components/CardHoverReveal.h"
#include "components/CardMetaLabel.h"
#include "ResourcesPage.h"
#include "components/AppInputDialog.h"
#include "components/BlurLoadingOverlay.h"
#include "components/CardActionBar.h"
#include "components/LocalCategoryDialog.h"
#include "components/FavoriteFolderDialog.h"
#include "components/ProjectionBuildGuideDialog.h"
#include "utils/IconHelper.h"
#include "utils/ThemeManager.h"
#include "utils/LocalCategoryManager.h"
#include "utils/LocalFavoritesManager.h"
#include "utils/QuickLaunchManager.h"
#include "utils/Schematic/SchematicCoverRenderer.h"
#include "utils/mod/ModNameFetcher.h"
#include "utils/mod/ModScanner.h"

#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QContextMenuEvent>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QEasingCurve>
#include <QFile>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include "components/AppMessageBox.h"
#include <QMimeData>
#include <QMouseEvent>
#include <QPixmapCache>
#include <QPointer>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QShowEvent>
#include <QSpacerItem>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>

namespace {
/** 递归复制目录，用于存档粘贴 */
bool copyDir(const QString &srcPath, const QString &dstPath)
{
    QDir srcDir(srcPath);
    if (!srcDir.exists())
    {
        return false;
    }
    QDir dstDir(dstPath);
    if (!dstDir.exists())
    {
        dstDir.mkpath(QStringLiteral("."));
    }
    for (const QFileInfo &fi : srcDir.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot))
    {
        QString destPath = dstPath + QStringLiteral("/") + fi.fileName();
        if (fi.isDir())
        {
            if (!copyDir(fi.absoluteFilePath(), destPath))
            {
                return false;
            }
        }
        else
        {
            if (!QFile::copy(fi.absoluteFilePath(), destPath))
            {
                return false;
            }
        }
    }
    return true;
}

/** 递归统计目录总大小（存档等目录型资源用，供大小筛选/排序） */
static qint64 dirTotalSize(const QString &path)
{
    qint64 total = 0;
    QDirIterator it(path, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext())
    {
        it.next();
        total += it.fileInfo().size();
    }
    return total;
}
} // namespace

InstanceResourcesPage::InstanceResourcesPage(QWidget *parent)
    : QWidget(parent)
    , m_tabModsBtn(nullptr)
    , m_tabSavesBtn(nullptr)
    , m_tabScreenshotsBtn(nullptr)
    , m_tabResourcePacksBtn(nullptr)
    , m_tabShaderPacksBtn(nullptr)
    , m_tabProjectionsBtn(nullptr)
    , m_tabBar(nullptr)
    , m_tabHighlight(nullptr)
    , m_tabAnim(nullptr)
    , m_highlightPos(0)
    , m_tabIndicator(nullptr)
    , m_searchEdit(nullptr)
    , m_statsLabel(nullptr)
    , m_scrollArea(nullptr)
    , m_cardContainer(nullptr)
    , m_cardLayout(nullptr)
    , m_loadingOverlay(nullptr)
    , m_emptyLabel(nullptr)
    , m_categoryManager(nullptr)
    , m_categoryCombo(nullptr)
    , m_categoryManageBtn(nullptr)
    , m_statusCombo(nullptr)
    , m_timeCombo(nullptr)
    , m_sizeCombo(nullptr)
    , m_sortCombo(nullptr)
    , m_bottomBar(nullptr)
    , m_selectAllBtn(nullptr)
    , m_openFolderBtn(nullptr)
    , m_pasteBtn(nullptr)
    , m_detailBtn(nullptr)
    , m_currentType(TypeMods)
    , m_isLoading(false)
    , m_allSelected(false)
    , m_scanner(nullptr)
    , m_nameFetcher(nullptr)
{
    m_scanner = new ModScanner(this);
    m_nameFetcher = new ModNameFetcher(this);
    m_categoryManager = new LocalCategoryManager(this);
    initUI();
    setupConnections();

    // 指示条位移动画：通过 Q_PROPERTY(highlightPos) 驱动
    m_tabAnim = new QPropertyAnimation(this, "highlightPos", this);
    m_tabAnim->setDuration(220);
    m_tabAnim->setEasingCurve(QEasingCurve::OutCubic);

    // 应用主题色样式（按钮选中态、指示条颜色）
    applyTabThemeStyles();
}

InstanceResourcesPage::~InstanceResourcesPage()
{
}

void InstanceResourcesPage::initUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(8, 8, 8, 8);
    mainLayout->setSpacing(6);

    // ---- 顶部 Tab 切换条 ----
    // 容器使用相对布局，指示条 m_tabHighlight 作为子控件置于按钮下方，
    // 切换 Tab 时通过 QPropertyAnimation 平滑过渡其 X 坐标。
    m_tabBar = new QWidget(this);
    m_tabBar->setObjectName("resourcesTabBar");
    m_tabBar->setFixedHeight(38);

    QHBoxLayout *tabLayout = new QHBoxLayout(m_tabBar);
    tabLayout->setContentsMargins(0, 4, 0, 6);
    tabLayout->setSpacing(4);

    // 通过 createTabButton 统一创建，便于维护样式与索引映射
    m_tabModsBtn = createTabButton(tr("模组"), TypeMods);
    m_tabSavesBtn = createTabButton(tr("存档"), TypeSave);
    m_tabScreenshotsBtn = createTabButton(tr("截图"), TypeScreenshot);
    m_tabResourcePacksBtn = createTabButton(tr("资源包"), TypeResourcePack);
    m_tabShaderPacksBtn = createTabButton(tr("光影包"), TypeShaderPack);
    m_tabProjectionsBtn = createTabButton(tr("投影"), TypeProjection);

    m_tabButtons = {m_tabModsBtn, m_tabSavesBtn, m_tabScreenshotsBtn,
                    m_tabResourcePacksBtn, m_tabShaderPacksBtn, m_tabProjectionsBtn};

    for (QPushButton *btn : m_tabButtons)
    {
        tabLayout->addWidget(btn);
    }
    tabLayout->addStretch();

    // 选中指示条：默认宽度与首个按钮对齐，位于 Tab 栏底部
    m_tabHighlight = new QWidget(m_tabBar);
    m_tabHighlight->setObjectName("resourcesTabHighlight");
    m_tabHighlight->setFixedHeight(3);
    m_tabHighlight->raise();

    mainLayout->addWidget(m_tabBar);

    // ---- 搜索/分类条：微透明玻璃态卡片（顶部最多两行）----
    QWidget *filterCard = new QWidget(this);
    filterCard->setObjectName("filterCard");
    QVBoxLayout *cardLayout = new QVBoxLayout(filterCard);
    cardLayout->setContentsMargins(14, 10, 14, 10);
    cardLayout->setSpacing(8);

    auto makeFilterCombo = [this]() -> QComboBox * {
        QComboBox *combo = new QComboBox(this);
        combo->setObjectName("filterCombo");
        combo->setFixedHeight(28);
        combo->setMinimumWidth(80);   // 窄窗 406px：靠内容自适应，不锁 104
        return combo;
    };

    // ---- 行1：搜索 + 分类 + 管理分类 ----
    QHBoxLayout *categoryRow = new QHBoxLayout();
    categoryRow->setSpacing(6);

    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setObjectName("modSearchEdit");
    m_searchEdit->setPlaceholderText(tr("搜索模组名称..."));
    m_searchEdit->setFixedHeight(32);
    m_searchEdit->setClearButtonEnabled(true);
    m_searchEdit->setMinimumWidth(100);
    categoryRow->addWidget(m_searchEdit, 1);

    QLabel *categoryLabel = new QLabel(tr("分类:"), this);
    categoryLabel->setObjectName("filterLabel");
    categoryRow->addWidget(categoryLabel);

    m_categoryCombo = new QComboBox(this);
    m_categoryCombo->setObjectName("categoryCombo");
    m_categoryCombo->setFixedHeight(28);
    m_categoryCombo->setMinimumWidth(130);
    m_categoryCombo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_categoryCombo->setMinimumContentsLength(5);
    reloadCategoryCombo();
    categoryRow->addWidget(m_categoryCombo);

    m_categoryManageBtn = new QPushButton(tr("管理分类"), this);
    m_categoryManageBtn->setObjectName("categoryManageBtn");
    m_categoryManageBtn->setFixedHeight(28);
    m_categoryManageBtn->setCursor(Qt::PointingHandCursor);
    categoryRow->addWidget(m_categoryManageBtn);

    cardLayout->addLayout(categoryRow);

    // ---- 行2：状态 / 时间 / 大小 / 排序（窄窗放不下标签，去标签靠 tooltip 说明）----
    QHBoxLayout *filterRow = new QHBoxLayout();
    filterRow->setSpacing(6);

    m_statusCombo = makeFilterCombo();
    m_statusCombo->setToolTip(tr("状态筛选"));
    m_statusCombo->addItem(tr("全部"), 0);
    m_statusCombo->addItem(tr("已启用"), 1);
    m_statusCombo->addItem(tr("已禁用"), 2);
    filterRow->addWidget(m_statusCombo);

    m_timeCombo = makeFilterCombo();
    m_timeCombo->setToolTip(tr("时间筛选"));
    m_timeCombo->addItem(tr("全部时间"), 0);
    m_timeCombo->addItem(tr("最近 7 天"), 1);
    m_timeCombo->addItem(tr("最近 30 天"), 2);
    m_timeCombo->addItem(tr("最近一年"), 3);
    filterRow->addWidget(m_timeCombo);

    m_sizeCombo = makeFilterCombo();
    m_sizeCombo->setToolTip(tr("大小筛选"));
    m_sizeCombo->addItem(tr("全部大小"), 0);
    m_sizeCombo->addItem(tr("小于 10 MB"), 1);
    m_sizeCombo->addItem(tr("10 ~ 100 MB"), 2);
    m_sizeCombo->addItem(tr("大于 100 MB"), 3);
    filterRow->addWidget(m_sizeCombo);

    m_sortCombo = makeFilterCombo();
    m_sortCombo->setObjectName("searchSortCombo");
    m_sortCombo->setToolTip(tr("排序"));
    m_sortCombo->addItem(tr("名称 A→Z"), 0);
    m_sortCombo->addItem(tr("名称 Z→A"), 1);
    m_sortCombo->addItem(tr("大小 大→小"), 2);
    m_sortCombo->addItem(tr("大小 小→大"), 3);
    m_sortCombo->addItem(tr("时间 新→旧"), 4);
    m_sortCombo->addItem(tr("时间 旧→新"), 5);
    filterRow->addWidget(m_sortCombo);

    filterRow->addStretch();
    cardLayout->addLayout(filterRow);

    mainLayout->addWidget(filterCard);

    // ---- 卡片滚动区域 ----
    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);

    m_cardContainer = new QWidget(m_scrollArea);
    m_cardLayout = new QVBoxLayout(m_cardContainer);
    m_cardLayout->setContentsMargins(0, 0, 0, 0);
    m_cardLayout->setSpacing(6);
    m_cardLayout->addStretch(); // 默认占位 stretch，让卡片在顶部对齐
    m_scrollArea->setWidget(m_cardContainer);
    mainLayout->addWidget(m_scrollArea, 1);

    // 空提示放在列表区域内（无资源时显示在卡片本该出现的位置）
    m_emptyLabel = new QLabel(tr("暂无模组"), this);
    m_emptyLabel->setObjectName("modPlaceholderLabel");
    m_emptyLabel->setAlignment(Qt::AlignCenter);
    m_emptyLabel->hide();
    mainLayout->addWidget(m_emptyLabel, 1);

    // ---- 底部操作栏 ----
    m_bottomBar = new QWidget(this);
    m_bottomBar->setObjectName("modBottomBar");
    m_bottomBar->setFixedHeight(42);

    QHBoxLayout *bottomLayout = new QHBoxLayout(m_bottomBar);
    bottomLayout->setContentsMargins(4, 4, 4, 4);
    // 实测底栏按钮（含图标）约 238px：spacing 2 时统计文字（三位数计数）
    // 总宽约 432px，可完整放入 434px 的底栏宽度内
    bottomLayout->setSpacing(2);

    QColor themeColor(ThemeManager::instance()->currentThemeColor());

    m_selectAllBtn = new QPushButton(tr("全选"), m_bottomBar);
    m_selectAllBtn->setObjectName("bottomActionBtn");
    m_selectAllBtn->setCursor(Qt::PointingHandCursor);

    m_openFolderBtn = new QPushButton(tr("打开文件夹"), m_bottomBar);
    m_openFolderBtn->setObjectName("bottomActionBtn");
    m_openFolderBtn->setCursor(Qt::PointingHandCursor);
    m_openFolderBtn->setIcon(IconHelper::loadColoredIcon(":/Images/Icons/folder.svg", themeColor, 16));
    m_openFolderBtn->setIconSize(QSize(16, 16));

    m_pasteBtn = new QPushButton(tr("粘贴"), m_bottomBar);
    m_pasteBtn->setObjectName("bottomActionBtn");
    m_pasteBtn->setCursor(Qt::PointingHandCursor);
    m_pasteBtn->setIcon(IconHelper::loadColoredIcon(":/Images/Icons/nav_import.svg", themeColor, 16));
    m_pasteBtn->setIconSize(QSize(16, 16));

    m_detailBtn = new QPushButton(tr("详情"), m_bottomBar);
    m_detailBtn->setObjectName("bottomActionBtn");
    m_detailBtn->setCursor(Qt::PointingHandCursor);
    m_detailBtn->setIcon(IconHelper::loadColoredIcon(":/Images/Icons/list.svg", themeColor, 16));
    m_detailBtn->setIconSize(QSize(16, 16));
    m_detailBtn->hide();

    bottomLayout->addWidget(m_selectAllBtn);
    bottomLayout->addWidget(m_openFolderBtn);
    bottomLayout->addWidget(m_pasteBtn);
    bottomLayout->addWidget(m_detailBtn);

    // 统计标签从分类行移入底栏（顶部两行约束下 filterCard 放不下），
    // 插在 stretch 之前，仅改摆放位置，统计刷新逻辑不变
    m_statsLabel = new QLabel(this);
    m_statsLabel->setObjectName("statusLabel");
    m_statsLabel->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    bottomLayout->addWidget(m_statsLabel);
    bottomLayout->addStretch();
    mainLayout->addWidget(m_bottomBar);

    // ---- 加载遮罩 ----
    m_loadingOverlay = new BlurLoadingOverlay(this);
    m_loadingOverlay->hide();
}

void InstanceResourcesPage::setupConnections()
{
    // Tab 按钮统一连接到 switchTab，由其处理选中态、指示条动画与列表刷新
    connect(m_tabModsBtn, &QPushButton::clicked, this, [this]() { switchTab(TypeMods); });
    connect(m_tabSavesBtn, &QPushButton::clicked, this, [this]() { switchTab(TypeSave); });
    connect(m_tabScreenshotsBtn, &QPushButton::clicked, this, [this]() { switchTab(TypeScreenshot); });
    connect(m_tabResourcePacksBtn, &QPushButton::clicked, this, [this]() { switchTab(TypeResourcePack); });
    connect(m_tabShaderPacksBtn, &QPushButton::clicked, this, [this]() { switchTab(TypeShaderPack); });
    connect(m_tabProjectionsBtn, &QPushButton::clicked, this, [this]() { switchTab(TypeProjection); });

    connect(m_searchEdit, &QLineEdit::textChanged, this, &InstanceResourcesPage::onSearchTextChanged);
    connect(m_categoryCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &InstanceResourcesPage::onCategoryFilterChanged);
    connect(m_statusCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &InstanceResourcesPage::onStatusFilterChanged);
    connect(m_timeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &InstanceResourcesPage::onTimeFilterChanged);
    connect(m_sizeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &InstanceResourcesPage::onSizeFilterChanged);
    connect(m_sortCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &InstanceResourcesPage::onSortChanged);
    connect(m_categoryManageBtn, &QPushButton::clicked,
            this, &InstanceResourcesPage::onCategoryManageClicked);
    connect(m_categoryManager, &LocalCategoryManager::categoriesChanged,
            this, &InstanceResourcesPage::onCategoriesChanged);
    connect(m_categoryManager, &LocalCategoryManager::assignmentsChanged,
            this, &InstanceResourcesPage::onAssignmentsChanged);
    // 本地收藏增删（含账户页移除）：同步刷新卡片星标
    connect(LocalFavoritesManager::instance(), &LocalFavoritesManager::favoritesChanged,
            this, &InstanceResourcesPage::refreshCardFavButtons);
    connect(m_selectAllBtn, &QPushButton::clicked, this, &InstanceResourcesPage::onSelectAllClicked);
    connect(m_openFolderBtn, &QPushButton::clicked, this, &InstanceResourcesPage::onOpenFolderClicked);
    connect(m_pasteBtn, &QPushButton::clicked, this, &InstanceResourcesPage::onPasteFileClicked);
    connect(m_detailBtn, &QPushButton::clicked, this, [this]() {
        if (m_selectedIndices.isEmpty())
            return;
        int idx = *m_selectedIndices.begin();
        if (idx < 0)
            return;
        if (m_currentType == TypeMods && idx < m_modList.size())
        {
            emit modDetailRequested(m_modList.at(idx));
        }
        else if (idx < m_fileList.size())
        {
            const FileEntry &e = m_fileList.at(idx);
            QString info = tr("名称: %1\n路径: %2\n大小: %3\n修改时间: %4")
                               .arg(e.fileName)
                               .arg(e.filePath)
                               .arg(formatFileSize(e.fileSize))
                               .arg(e.lastModified.toString("yyyy-MM-dd hh:mm:ss"));
            AppMessageBox::information(this, tr("文件详情"), info);
        }
    });

    connect(m_scanner, &ModScanner::scanCompleted, this, &InstanceResourcesPage::onScanCompleted);
    connect(m_scanner, &ModScanner::scanFailed, this, &InstanceResourcesPage::onScanFailed);
    connect(m_nameFetcher, &ModNameFetcher::namesResolved, this, &InstanceResourcesPage::onModNameResolved);
    connect(m_nameFetcher, &ModNameFetcher::namesFetchFailed, this, &InstanceResourcesPage::onModNameFetchFailed);

    // 主题色变化 / 亮暗切换时重新应用 Tab 栏样式（按钮选中态、指示条颜色、底色）
    connect(ThemeManager::instance(), &ThemeManager::themeColorChanged, this, [this]() {
        applyTabThemeStyles();
    });
    connect(ThemeManager::instance(), &ThemeManager::themeChanged, this, [this]() {
        applyTabThemeStyles();
    });
}

void InstanceResourcesPage::setInstancePath(const QString &path)
{
    if (m_instancePath != path)
    {
        m_instancePath = path;
        m_categoryManager->setInstancePath(path);
        m_categoryManager->setResourceType(subDirName());
        m_currentCategoryId.clear();
        reloadCategoryCombo();
        if (!path.isEmpty())
        {
            refreshList();
        }
        else
        {
            clearCards();
            m_modList.clear();
            m_fileList.clear();
            updateStatsLabel();
            showEmptyHint(true);
        }
    }
}

void InstanceResourcesPage::refreshList()
{
    if (m_instancePath.isEmpty())
    {
        return;
    }
    m_isLoading = true;
    showLoading(true);
    showEmptyHint(false);
    clearCards();

    if (m_currentType == TypeMods)
    {
        m_searchEdit->setPlaceholderText(tr("搜索模组名称..."));
        m_scanner->scanMods(m_instancePath);
    }
    else
    {
        m_searchEdit->setPlaceholderText(tr("搜索%1名称...").arg(typeDisplayName()));
        scanFiles();
    }
}

QString InstanceResourcesPage::resolveResourceDir(const QString &subDir) const
{
    if (m_instancePath.isEmpty() || subDir.isEmpty())
    {
        return QString();
    }
    // 1. 版本隔离布局：资源在 versions/{ver}/{subDir}
    const QString isolated = m_instancePath + QStringLiteral("/") + subDir;
    if (QDir(isolated).exists())
    {
        return isolated;
    }
    // 2. 非隔离布局：资源在 .minecraft/{subDir}（即 versions/{ver}/../{subDir}）
    QDir parentDir(m_instancePath);
    parentDir.cdUp();
    const QString shared = parentDir.absoluteFilePath(subDir);
    if (QDir(shared).exists())
    {
        return shared;
    }
    // 3. 都不存在，返回隔离路径（后续显示"目录不存在"提示）
    return isolated;
}

QString InstanceResourcesPage::typeDisplayName() const
{
    switch (m_currentType)
    {
    case TypeMods:         return tr("模组");
    case TypeSave:         return tr("存档");
    case TypeScreenshot:   return tr("截图");
    case TypeResourcePack: return tr("资源包");
    case TypeShaderPack:   return tr("光影包");
    case TypeProjection:   return tr("投影");
    }
    return QString();
}

QString InstanceResourcesPage::subDirName() const
{
    switch (m_currentType)
    {
    case TypeMods:         return QStringLiteral("mods");
    case TypeSave:         return QStringLiteral("saves");
    case TypeScreenshot:   return QStringLiteral("screenshots");
    case TypeResourcePack: return QStringLiteral("resourcepacks");
    case TypeShaderPack:   return QStringLiteral("shaderpacks");
    case TypeProjection:   return QStringLiteral("schematics");
    }
    return QString();
}

void InstanceResourcesPage::onTabChanged(int index)
{
    // 已由 switchTab 完成选中态切换与指示条动画，这里仅处理数据刷新
    Q_UNUSED(index);

    // 切换资源类型：分类范围随之切换
    m_categoryManager->setResourceType(subDirName());
    m_currentCategoryId.clear();
    reloadCategoryCombo();

    // 清空搜索与选中
    m_searchEdit->clear();
    deselectAllCards();

    refreshList();
}

void InstanceResourcesPage::onSearchTextChanged(const QString &text)
{
    m_currentSearch = text.trimmed();
    applyFilterAndSearch();
}

void InstanceResourcesPage::onScanCompleted(const LocalModList &result)
{
    m_isLoading = false;
    showLoading(false);

    m_modList = result.mods;
    // 构建模组修改时间缓存（ModScanner 不提供 lastModified，供时间筛选/排序与「最近修改」智能项使用；
    // 启用/禁用 rename 会触发 refreshList 重扫并自动重建）
    m_mtimeCache.clear();
    for (const ModInfo &m : m_modList)
    {
        m_mtimeCache.insert(m.filePath, QFileInfo(m.filePath).lastModified());
    }
    clearCards();
    m_modIndexMap.clear();

    // 按当前排序模式重排数据列表（卡片尚未创建，仅重排数据 + 重建索引映射）
    applySortOrder();

    for (int i = 0; i < m_modList.size(); ++i)
    {
        const ModInfo &info = m_modList.at(i);
        QWidget *card = createModCard(info);
        m_cardWidgets.append(card);

        QString key = info.id.isEmpty() ? info.fileName : info.id;
        m_modIndexMap.insert(key, i);
    }

    placeCards();
    refreshCardCategoryChips();
    applyFilterAndSearch();
    updateStatsLabel();

    if (m_modList.isEmpty())
    {
        showEmptyHint(true);
    }

    // 异步获取模组中文名/英文名（仅对模组类型生效）
    if (!m_modList.isEmpty())
    {
        m_nameFetcher->fetchNamesBatch(m_modList);
    }
}

void InstanceResourcesPage::onScanFailed(const QString &error)
{
    m_isLoading = false;
    showLoading(false);
    showEmptyHint(true);
    m_statsLabel->setText(tr("扫描失败: %1").arg(error));
}

void InstanceResourcesPage::onModNameResolved(const ModInfo &info)
{
    QString key = info.id.isEmpty() ? info.fileName : info.id;
    if (!m_modIndexMap.contains(key))
    {
        return;
    }
    int idx = m_modIndexMap.value(key);
    if (idx < 0 || idx >= m_modList.size() || idx >= m_cardWidgets.size())
    {
        return;
    }

    // 更新数据
    m_modList[idx].chineseName = info.chineseName;
    m_modList[idx].englishName = info.englishName;
    m_modList[idx].mcmodUrl = info.mcmodUrl;

    // 更新卡片名称标签
    QWidget *card = m_cardWidgets.at(idx);
    QLabel *nameLabel = card->findChild<QLabel *>(QStringLiteral("cardNameLabel"));
    if (nameLabel)
    {
        QString titleText;
        if (!info.chineseName.isEmpty())
        {
            titleText = info.chineseName;
        }
        else if (!info.englishName.isEmpty())
        {
            titleText = info.englishName;
        }
        else
        {
            titleText = info.name.isEmpty() ? info.fileName : info.name;
        }
        nameLabel->setText(titleText);
    }
}

void InstanceResourcesPage::onModNameFetchFailed(const QString &modId, const QString &englishName)
{
    Q_UNUSED(modId);
    Q_UNUSED(englishName);
    // 名称获取失败时保持原文件名显示，无需特殊处理
}

void InstanceResourcesPage::scanFiles()
{
    m_fileList.clear();
    m_isLoading = true;
    showLoading(true);
    showEmptyHint(false);
    clearCards();

    QString dirPath = resolveResourceDir(subDirName());
    QDir dir(dirPath);
    if (!dir.exists())
    {
        m_isLoading = false;
        showLoading(false);
        showEmptyHint(true);
        m_statsLabel->setText(tr("%1目录不存在").arg(typeDisplayName()));
        return;
    }

    // 根据类型选择扫描方式：
    //  - 存档：扫描子目录（含 .disabled 禁用目录）
    //  - 截图：扫描图片文件
    //  - 资源包/光影包：扫描 .zip 文件（含 .zip.disabled 禁用文件）
    QFileInfoList entries;
    switch (m_currentType)
    {
    case TypeSave:
        entries = dir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
        break;
    case TypeScreenshot:
        entries = dir.entryInfoList(
            QStringList() << QStringLiteral("*.png") << QStringLiteral("*.jpg")
                          << QStringLiteral("*.jpeg") << QStringLiteral("*.webp"),
            QDir::Files, QDir::Name);
        break;
    case TypeResourcePack:
    case TypeShaderPack:
        entries = dir.entryInfoList(QStringList() << QStringLiteral("*.zip")
                                                  << QStringLiteral("*.zip.disabled"),
                                    QDir::Files, QDir::Name);
        break;
    case TypeProjection:
        entries = dir.entryInfoList(QStringList() << QStringLiteral("*.litematic")
                                                  << QStringLiteral("*.schematic")
                                                  << QStringLiteral("*.schem"),
                                    QDir::Files, QDir::Name);
        break;
    case TypeMods:
        // 模组走 ModScanner，不会进入此分支
        break;
    }

    for (const QFileInfo &fi : entries)
    {
        FileEntry entry;
        entry.filePath = fi.absoluteFilePath();
        entry.fileName = fi.fileName();
        entry.enabled = !entry.fileName.endsWith(QStringLiteral(".disabled"), Qt::CaseInsensitive);
        // 目录型（存档）递归统计大小，供大小筛选/排序使用；空目录为 0
        entry.fileSize = fi.isDir() ? dirTotalSize(fi.absoluteFilePath()) : fi.size();
        entry.lastModified = fi.lastModified();
        entry.isDir = fi.isDir();
        m_fileList.append(entry);
    }

    // 按当前排序模式重排数据列表（卡片尚未创建，仅重排数据）
    applySortOrder();

    m_isLoading = false;
    showLoading(false);

    for (int i = 0; i < m_fileList.size(); ++i)
    {
        const FileEntry &entry = m_fileList.at(i);
        QWidget *card = createFileCard(entry);
        m_cardWidgets.append(card);
    }

    placeCards();
    refreshCardCategoryChips();
    applyFilterAndSearch();
    updateStatsLabel();

    if (m_fileList.isEmpty())
    {
        showEmptyHint(true);
    }
}

QWidget *InstanceResourcesPage::createModCard(const ModInfo &info)
{
    QWidget *card = new QWidget(m_cardContainer);
    card->setObjectName("modCardListItem");
    card->setProperty("cardRole", "container");
    card->setFixedHeight(64);
    card->setCursor(Qt::PointingHandCursor);

    // 存储索引到卡片属性，供点击事件使用
    QString key = info.id.isEmpty() ? info.fileName : info.id;
    card->setProperty("modKey", key);
    card->setProperty("modFilePath", info.filePath);
    card->setProperty("modFileName", info.fileName);
    card->setProperty("modEnabled", info.enabled);
    card->setContextMenuPolicy(Qt::CustomContextMenu);
    card->installEventFilter(this);
    // 排序会重排 m_cardWidgets，索引须在触发时实时查询（不能创建时捕获）
    connect(card, &QWidget::customContextMenuRequested, this, [this, card](const QPoint &pos) {
        onModContextMenu(pos, m_cardWidgets.indexOf(card));
    });

    QHBoxLayout *cardLayout = new QHBoxLayout(card);
    cardLayout->setContentsMargins(10, 8, 10, 8);
    cardLayout->setSpacing(10);

    // 图标
    QLabel *iconLabel = new QLabel(card);
    iconLabel->setObjectName("modCardIcon");
    iconLabel->setFixedSize(40, 40);
    iconLabel->setAlignment(Qt::AlignCenter);
    {
        QString realPath = info.filePath;
        if (realPath.endsWith(".disabled", Qt::CaseInsensitive))
        {
            realPath.chop(9);
        }
        QString cacheKey = QString("rp_icon:%1").arg(realPath);
        QPixmap icon;
        if (!QPixmapCache::find(cacheKey, &icon))
        {
            icon = ResourcesPage::extractModIcon(realPath);
            if (!icon.isNull())
            {
                QPixmapCache::insert(cacheKey, icon);
            }
        }
        if (!icon.isNull())
        {
            iconLabel->setPixmap(icon.scaled(36, 36, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        }
        else
        {
            QColor tc(ThemeManager::instance()->currentThemeColor());
            iconLabel->setPixmap(IconHelper::loadColoredIcon(":/Images/Icons/nav_mods.svg", tc, 32).pixmap(32, 32));
        }
    }
    cardLayout->addWidget(iconLabel);

    // 信息区域
    QVBoxLayout *infoLayout = new QVBoxLayout();
    infoLayout->setSpacing(2);
    infoLayout->setContentsMargins(0, 0, 0, 0);

    // 名称
    QString titleText;
    if (!info.chineseName.isEmpty())
    {
        titleText = info.chineseName;
    }
    else if (!info.englishName.isEmpty())
    {
        titleText = info.englishName;
    }
    else
    {
        titleText = info.name.isEmpty() ? info.fileName : info.name;
    }

    QLabel *nameLabel = new QLabel(titleText, card);
    nameLabel->setObjectName("cardNameLabel");
    // 禁用换行，过长省略
    nameLabel->setWordWrap(false);
    QFont nameFont = nameLabel->font();
    nameFont.setPointSize(10);
    nameFont.setBold(true);
    nameLabel->setFont(nameFont);
    infoLayout->addWidget(nameLabel);

    // 标签行
    QWidget *chipsWidget = new QWidget(card);
    QHBoxLayout *chipsLayout = new QHBoxLayout(chipsWidget);
    chipsLayout->setContentsMargins(0, 0, 0, 0);
    chipsLayout->setSpacing(14);

    if (!info.latestVersion.isEmpty())
    {
        auto *verChip = new CardMetaLabel(CardMetaIcons::version(),
                                          info.latestVersion, chipsWidget);
        chipsLayout->addWidget(verChip);
    }
    if (!info.loaderType.isEmpty())
    {
        auto *loaderChip = new CardMetaLabel(CardMetaIcons::loader(),
                                             info.loaderType, chipsWidget);
        chipsLayout->addWidget(loaderChip);
    }
    if (info.fileSize > 0)
    {
        auto *sizeChip = new CardMetaLabel(CardMetaIcons::size(),
                                           formatFileSize(info.fileSize), chipsWidget);
        chipsLayout->addWidget(sizeChip);
    }
    if (!info.enabled)
    {
        QLabel *disabledChip = new QLabel(tr("已禁用"), chipsWidget);
        disabledChip->setObjectName("modChip");
        disabledChip->setStyleSheet(QStringLiteral(
            "background-color: #9E9E9E; color: white; "
            "border-radius: 4px; padding: 1px 6px; font-size: 9pt;"));
        chipsLayout->addWidget(disabledChip);
    }
    // 分类标签（手动分类，默认隐藏，样式见 style.qss categoryChip="true"）
    auto *categoryChip = new CardMetaLabel(CardMetaIcons::category(), QString(), chipsWidget);
    categoryChip->setProperty("categoryChip", true);
    categoryChip->hide();
    chipsLayout->addWidget(categoryChip);
    chipsLayout->addStretch();
    infoLayout->addWidget(chipsWidget);

    cardLayout->addLayout(infoLayout, 1);

    // 操作按钮：最常用的 4 个直出，其余收进「更多」浮层
    QColor themeColor(ThemeManager::instance()->currentThemeColor());

    auto createBtn = [&](const QString &iconPath, const QString &tip, const QColor &color) -> QPushButton * {
        QPushButton *btn = new QPushButton(card);
        btn->setObjectName("modCardActionBtn");
        btn->setFixedSize(28, 28);
        btn->setToolTip(tip);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setIcon(IconHelper::loadColoredIcon(iconPath, color, 16));
        btn->setIconSize(QSize(16, 16));
        return btn;
    };

    auto *actionBar = new CardActionBar(card);
    actionBar->setActionButtonStyle(QStringLiteral("modCardActionBtn"));

    // 收藏星标按钮：金色 = 已收藏（状态由 localFavTag 属性标记，增删后统一刷新）
    {
        QPushButton *favBtn = createBtn(":/Images/Icons/star.svg", tr("收藏"), themeColor);
        favBtn->setProperty("localFavTag", LocalCategoryManager::normalizeFileName(info.fileName));
        setFavButtonVisual(favBtn, LocalFavoritesManager::instance()->isFavorite(
                                       m_instancePath, subDirName(), info.fileName));
        connect(favBtn, &QPushButton::clicked, this, [this, info]() {
            QString displayName = info.chineseName.isEmpty()
                ? (info.englishName.isEmpty() ? info.name : info.englishName)
                : info.chineseName;
            toggleFileFavorite(info.filePath, info.fileName, info.fileSize, displayName);
        });
        actionBar->addAction(favBtn);
    }

    // 问问AI 按钮：跳转 AI 助手并引用该本地资源
    {
        QPushButton *askAiBtn = createBtn(":/Images/Icons/nav_ai.svg", tr("问问AI"), themeColor);
        ResourceType resType = m_currentType;
        connect(askAiBtn, &QPushButton::clicked, this, [this, key, resType]() {
            int idx = m_modIndexMap.value(key, -1);
            if (idx < 0 || idx >= m_modList.size())
            {
                return;
            }
            ModInfo info = m_modList.at(idx);
            QString category;
            switch (resType)
            {
            case TypeMods: category = tr("本地模组"); break;
            case TypeResourcePack: category = tr("本地资源包"); break;
            case TypeShaderPack: category = tr("本地光影包"); break;
            case TypeSave: category = tr("本地存档"); break;
            default: category = tr("本地文件"); break;
            }
            QString displayName = info.chineseName.isEmpty()
                ? (info.englishName.isEmpty() ? info.name : info.englishName)
                : info.chineseName;
            if (displayName.isEmpty())
                displayName = info.fileName;
            ResourceReference ref;
            ref.category = category;
            ref.name = displayName;
            ref.path = info.filePath;
            ref.size = info.fileSize;
            emit askAiRequested(ref);
        });
        actionBar->addAction(askAiBtn);
    }

    // 启用/禁用切换按钮
    QPushButton *toggleBtn = createBtn(
        info.enabled ? ":/Images/Icons/toggle_on.svg" : ":/Images/Icons/toggle_off.svg",
        info.enabled ? tr("禁用") : tr("启用"),
        info.enabled ? QColor("#4CAF50") : QColor("#9E9E9E"));
    connect(toggleBtn, &QPushButton::clicked, this, [this, key]() {
        int idx = m_modIndexMap.value(key, -1);
        if (idx < 0 || idx >= m_modList.size())
        {
            return;
        }
        ModInfo info = m_modList.at(idx);
        QString oldPath = info.filePath;
        QString newPath;
        if (info.enabled)
        {
            newPath = oldPath + QStringLiteral(".disabled");
        }
        else
        {
            if (oldPath.endsWith(QStringLiteral(".disabled")))
            {
                newPath = oldPath.left(oldPath.length() - 9);
            }
            else
            {
                return;
            }
        }
        if (QFile::rename(oldPath, newPath))
        {
            refreshList();
        }
    });
    actionBar->addAction(toggleBtn);

    // 删除按钮
    QPushButton *deleteBtn = createBtn(":/Images/Icons/delete.svg", tr("删除"), QColor("#F44336"));
    connect(deleteBtn, &QPushButton::clicked, this, [this, key]() {
        int idx = m_modIndexMap.value(key, -1);
        if (idx < 0 || idx >= m_modList.size())
        {
            return;
        }
        ModInfo info = m_modList.at(idx);
        QString displayName = info.name.isEmpty() ? info.fileName : info.name;
        AppMessageBox::StandardButton reply = AppMessageBox::question(
            this,
            tr("删除模组"),
            tr("确定要删除模组 \"%1\" 吗？此操作不可撤销。").arg(displayName),
            AppMessageBox::Yes | AppMessageBox::No,
            AppMessageBox::No);
        if (reply == AppMessageBox::Yes)
        {
            QFile::remove(info.filePath);
            QString disabledPath = info.filePath + QStringLiteral(".disabled");
            if (QFile::exists(disabledPath))
            {
                QFile::remove(disabledPath);
            }
            refreshList();
        }
    });
    actionBar->addAction(deleteBtn);

    actionBar->finish();
    cardLayout->addWidget(actionBar);

    CardHoverReveal::attach(card);

    return card;
}

QWidget *InstanceResourcesPage::createFileCard(const FileEntry &entry)
{
    QWidget *card = new QWidget(m_cardContainer);
    card->setObjectName("modCardListItem");
    card->setProperty("cardRole", "container");
    card->setFixedHeight(64);
    card->setCursor(Qt::PointingHandCursor);
    card->setProperty("filePath", entry.filePath);
    card->setProperty("fileName", entry.fileName);
    card->installEventFilter(this);

    QHBoxLayout *cardLayout = new QHBoxLayout(card);
    cardLayout->setContentsMargins(10, 8, 10, 8);
    cardLayout->setSpacing(10);

    // 图标：根据类型从本地文件提取，失败回退到类型 SVG（禁用项去掉 .disabled 后缀提取）
    QLabel *iconLabel = new QLabel(card);
    iconLabel->setObjectName("modCardIcon");
    iconLabel->setFixedSize(40, 40);
    iconLabel->setAlignment(Qt::AlignCenter);
    {
        QString iconPath = entry.filePath;
        if (iconPath.endsWith(QStringLiteral(".disabled"), Qt::CaseInsensitive))
        {
            iconPath.chop(9);
        }
        QString cacheKey = QString("rp_icon:%1").arg(iconPath);
        QPixmap icon;
        if (!QPixmapCache::find(cacheKey, &icon))
        {
            switch (m_currentType)
            {
            case TypeResourcePack:
            case TypeShaderPack:
                icon = ResourcesPage::extractResourcePackIcon(iconPath);
                break;
            case TypeSave:
                icon = ResourcesPage::extractSaveIcon(iconPath);
                break;
            case TypeScreenshot:
                icon = ResourcesPage::loadImageThumbnail(iconPath);
                break;
            case TypeProjection:
                // 投影没有通用缩略图，先用类型图标占位，下面再异步渲染 3D 封面
                break;
            case TypeMods:
                // 不会进入此分支
                break;
            }
            if (!icon.isNull())
            {
                QPixmapCache::insert(cacheKey, icon);
            }
        }
        if (!icon.isNull())
        {
            iconLabel->setPixmap(icon.scaled(36, 36, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        }
        else
        {
            QColor tc(ThemeManager::instance()->currentThemeColor());
            QString fallbackIcon;
            switch (m_currentType)
            {
            case TypeResourcePack: fallbackIcon = ":/Images/Icons/nav_resourcepacks.svg"; break;
            case TypeShaderPack:   fallbackIcon = ":/Images/Icons/nav_shaders.svg"; break;
            case TypeSave:         fallbackIcon = ":/Images/Icons/nav_worlds.svg"; break;
            case TypeScreenshot:   fallbackIcon = ":/Images/Icons/screenshot.svg"; break;
            case TypeProjection:   fallbackIcon = ":/Images/Icons/nav_projection.svg"; break;
            case TypeMods:         fallbackIcon = ":/Images/Icons/nav_mods.svg"; break;
            }
            iconLabel->setPixmap(IconHelper::loadColoredIcon(fallbackIcon, tc, 32).pixmap(32, 32));
        }
    }
    cardLayout->addWidget(iconLabel);

    // 投影：后台渲染 3D 等距封面替换类型图标；失败保留类型图标
    if (m_currentType == TypeProjection)
    {
        QPointer<QLabel> iconGuard(iconLabel);
        SchematicCoverRenderer::instance()->request(
            entry.filePath, 72, 72,
            [iconGuard](const QString &, const QImage &img, bool /*textured*/) {
                if (!iconGuard || img.isNull())
                    return;
                iconGuard->setPixmap(QPixmap::fromImage(img).scaled(
                    36, 36, Qt::KeepAspectRatio, Qt::SmoothTransformation));
            });
    }

    // 信息区域
    QVBoxLayout *infoLayout = new QVBoxLayout();
    infoLayout->setSpacing(2);
    infoLayout->setContentsMargins(0, 0, 0, 0);

    // 文件名（禁用项去掉 .disabled 后缀显示，与 InstanceFilePage 一致）
    QString displayName = entry.fileName;
    if (displayName.endsWith(QStringLiteral(".disabled"), Qt::CaseInsensitive))
    {
        displayName.chop(9);
    }
    QLabel *nameLabel = new QLabel(displayName, card);
    nameLabel->setObjectName("cardNameLabel");
    nameLabel->setWordWrap(false);
    QFont nameFont = nameLabel->font();
    nameFont.setPointSize(10);
    nameFont.setBold(true);
    nameLabel->setFont(nameFont);
    infoLayout->addWidget(nameLabel);

    QWidget *chipsWidget = new QWidget(card);
    QHBoxLayout *chipsLayout = new QHBoxLayout(chipsWidget);
    chipsLayout->setContentsMargins(0, 0, 0, 0);
    chipsLayout->setSpacing(14);

    // 存档显示"文件夹"，其他显示文件大小
    if (entry.isDir)
    {
        auto *sizeChip = new CardMetaLabel(CardMetaIcons::category(),
                                           tr("文件夹"), chipsWidget);
        chipsLayout->addWidget(sizeChip);
    }
    else if (entry.fileSize > 0)
    {
        auto *sizeChip = new CardMetaLabel(CardMetaIcons::size(),
                                           formatFileSize(entry.fileSize), chipsWidget);
        chipsLayout->addWidget(sizeChip);
    }

    if (entry.lastModified.isValid())
    {
        auto *dateChip = new CardMetaLabel(
            CardMetaIcons::time(),
            entry.lastModified.toString("yyyy-MM-dd"), chipsWidget);
        chipsLayout->addWidget(dateChip);
    }
    // 已禁用芯片（.disabled 后缀项）
    if (!entry.enabled)
    {
        QLabel *disabledChip = new QLabel(tr("已禁用"), chipsWidget);
        disabledChip->setObjectName("modChip");
        disabledChip->setStyleSheet(QStringLiteral(
            "background-color: #9E9E9E; color: white; "
            "border-radius: 4px; padding: 1px 6px; font-size: 9pt;"));
        chipsLayout->addWidget(disabledChip);
    }
    // 分类标签（手动分类，默认隐藏，样式见 style.qss categoryChip="true"）
    auto *categoryChip = new CardMetaLabel(CardMetaIcons::category(), QString(), chipsWidget);
    categoryChip->setProperty("categoryChip", true);
    categoryChip->hide();
    chipsLayout->addWidget(categoryChip);
    chipsLayout->addStretch();
    infoLayout->addWidget(chipsWidget);

    cardLayout->addLayout(infoLayout, 1);

    // 右键菜单（设置分类/打开位置/复制路径等）
    // 排序会重排 m_cardWidgets，索引须在触发时实时查询（不能创建时捕获）
    card->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(card, &QWidget::customContextMenuRequested, this, [this, card](const QPoint &pos) {
        showFileContextMenu(pos, m_cardWidgets.indexOf(card));
    });

    // 操作按钮：最常用的 4 个直出，其余收进「更多」浮层
    QColor themeColor(ThemeManager::instance()->currentThemeColor());

    auto createBtn = [&](const QString &iconPath, const QString &tip, const QColor &color) -> QPushButton * {
        QPushButton *btn = new QPushButton(card);
        btn->setObjectName("modCardActionBtn");
        btn->setFixedSize(28, 28);
        btn->setToolTip(tip);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setIcon(IconHelper::loadColoredIcon(iconPath, color, 16));
        btn->setIconSize(QSize(16, 16));
        return btn;
    };

    auto *actionBar = new CardActionBar(card);
    actionBar->setActionButtonStyle(QStringLiteral("modCardActionBtn"));

    // 收藏星标按钮：金色 = 已收藏（状态由 localFavTag 属性标记，增删后统一刷新）
    {
        QPushButton *favBtn = createBtn(":/Images/Icons/star.svg", tr("收藏"), themeColor);
        favBtn->setProperty("localFavTag", LocalCategoryManager::normalizeFileName(entry.fileName));
        setFavButtonVisual(favBtn, LocalFavoritesManager::instance()->isFavorite(
                                       m_instancePath, subDirName(), entry.fileName));
        connect(favBtn, &QPushButton::clicked, this, [this, entry]() {
            toggleFileFavorite(entry.filePath, entry.fileName, entry.fileSize);
        });
        actionBar->addAction(favBtn);
    }

    // 快捷启动按钮（仅存档）：启动游戏并直接进入该存档
    if (m_currentType == TypeSave)
    {
        QPushButton *quickLaunchBtn = createBtn(":/Images/Icons/quick_launch.svg", tr("快捷启动"), themeColor);
        connect(quickLaunchBtn, &QPushButton::clicked, this, [this, entry]() {
            emit quickLaunchSaveRequested(entry.fileName);
        });
        actionBar->addAction(quickLaunchBtn);
    }

    // 学习搭建按钮（仅投影）：按层、按材料一步步教怎么搭
    if (m_currentType == TypeProjection)
    {
        QPushButton *buildBtn = createBtn(":/Images/Icons/grid.svg", tr("学习搭建"), themeColor);
        buildBtn->setToolTip(tr("学习搭建：先看最下面一层，按材料一步步搭，四边有格子刻度"));
        connect(buildBtn, &QPushButton::clicked, this, [this, entry]() {
            ProjectionBuildGuideDialog::open(this, entry.filePath, m_instancePath);
        });
        actionBar->addAction(buildBtn);
    }

    // 问问AI 按钮：跳转 AI 助手并引用该本地资源
    {
        QPushButton *askAiBtn = createBtn(":/Images/Icons/nav_ai.svg", tr("问问AI"), themeColor);
        ResourceType resType = m_currentType;
        connect(askAiBtn, &QPushButton::clicked, this, [this, entry, resType]() {
            QString category;
            switch (resType)
            {
            case TypeMods: category = tr("本地模组"); break;
            case TypeResourcePack: category = tr("本地资源包"); break;
            case TypeShaderPack: category = tr("本地光影包"); break;
            case TypeSave: category = tr("本地存档"); break;
            case TypeProjection: category = tr("本地投影"); break;
            default: category = tr("文件"); break;
            }
            ResourceReference ref;
            ref.category = category;
            ref.name = entry.fileName;
            ref.path = entry.filePath;
            ref.size = entry.fileSize;
            emit askAiRequested(ref);
        });
        actionBar->addAction(askAiBtn);
    }

    // 截图查看按钮（仅截图）：用系统默认程序打开图片
    if (m_currentType == TypeScreenshot)
    {
        QPushButton *viewBtn = createBtn(":/Images/Icons/screenshot.svg", tr("查看截图"), themeColor);
        connect(viewBtn, &QPushButton::clicked, this, [entry]() {
            QDesktopServices::openUrl(QUrl::fromLocalFile(entry.filePath));
        });
        actionBar->addAction(viewBtn);
    }

    // 打开文件位置
    QPushButton *folderBtn = createBtn(":/Images/Icons/folder.svg", tr("打开文件位置"), themeColor);
    connect(folderBtn, &QPushButton::clicked, this, [entry]() {
        QFileInfo fi(entry.filePath);
        // 存档是目录，直接打开；其他打开所在目录
        QString dirPath = fi.isDir() ? entry.filePath : fi.absolutePath();
        if (!dirPath.isEmpty())
        {
            QDesktopServices::openUrl(QUrl::fromLocalFile(dirPath));
        }
    });
    actionBar->addAction(folderBtn);

    // 删除按钮：存档递归删除目录，其他删除文件
    QPushButton *deleteBtn = createBtn(":/Images/Icons/delete.svg", tr("删除"), QColor("#F44336"));
    connect(deleteBtn, &QPushButton::clicked, this, [this, entry]() {
        AppMessageBox::StandardButton reply = AppMessageBox::question(
            this,
            tr("删除%1").arg(typeDisplayName()),
            tr("确定要删除 \"%1\" 吗？此操作不可撤销。").arg(entry.fileName),
            AppMessageBox::Yes | AppMessageBox::No,
            AppMessageBox::No);
        if (reply == AppMessageBox::Yes)
        {
            if (entry.isDir)
            {
                QDir(entry.filePath).removeRecursively();
            }
            else
            {
                QFile::remove(entry.filePath);
            }
            refreshList();
        }
    });
    actionBar->addAction(deleteBtn);

    actionBar->finish();
    cardLayout->addWidget(actionBar);

    CardHoverReveal::attach(card);

    return card;
}

bool InstanceResourcesPage::eventFilter(QObject *watched, QEvent *event)
{
    QWidget *card = qobject_cast<QWidget *>(watched);
    if (!card)
    {
        return QWidget::eventFilter(watched, event);
    }

    // 通过卡片在 m_cardWidgets 中的位置定位索引
    int idx = m_cardWidgets.indexOf(card);
    if (idx < 0)
    {
        return QWidget::eventFilter(watched, event);
    }

    if (event->type() == QEvent::MouseButtonDblClick)
    {
        // 双击行为：
        //  - 模组：打开详情
        //  - 存档：打开存档目录
        //  - 截图：用系统默认程序打开图片
        //  - 资源包/光影包：打开所在目录
        if (m_currentType == TypeMods && idx < m_modList.size())
        {
            emit modDetailRequested(m_modList.at(idx));
        }
        else if (idx < m_fileList.size())
        {
            const FileEntry &e = m_fileList.at(idx);
            if (m_currentType == TypeScreenshot)
            {
                QDesktopServices::openUrl(QUrl::fromLocalFile(e.filePath));
            }
            else if (m_currentType == TypeSave)
            {
                QDesktopServices::openUrl(QUrl::fromLocalFile(e.filePath));
            }
            else
            {
                QFileInfo fi(e.filePath);
                QDesktopServices::openUrl(QUrl::fromLocalFile(fi.absolutePath()));
            }
        }
        return true;
    }

    if (event->type() == QEvent::MouseButtonPress)
    {
        QMouseEvent *mouseEvent = static_cast<QMouseEvent *>(event);
        if (mouseEvent->button() == Qt::LeftButton)
        {
            toggleCardSelection(idx);
            return true;
        }
    }

    return QWidget::eventFilter(watched, event);
}

void InstanceResourcesPage::clearCards()
{
    for (QWidget *w : m_cardWidgets)
    {
        m_cardLayout->removeWidget(w);
        w->hide();
        w->deleteLater();
    }
    m_cardWidgets.clear();
    m_selectedIndices.clear();
    m_allSelected = false;
    m_selectAllBtn->setText(tr("全选"));
    updateBottomBarState();
}

void InstanceResourcesPage::placeCards()
{
    // 移除已有的卡片项（保留末尾的占位 stretch）
    while (m_cardLayout->count() > 1)
    {
        QLayoutItem *item = m_cardLayout->takeAt(0);
        delete item;
    }

    // 在 stretch 之前依次插入卡片
    for (int i = 0; i < m_cardWidgets.size(); ++i)
    {
        m_cardLayout->insertWidget(i, m_cardWidgets.at(i));
    }
}

void InstanceResourcesPage::showLoading(bool show)
{
    if (show)
    {
        m_loadingOverlay->showOverlay(tr("正在扫描%1...").arg(typeDisplayName()));
    }
    else
    {
        m_loadingOverlay->hideOverlay();
    }
}

void InstanceResourcesPage::showEmptyHint(bool show)
{
    m_emptyLabel->setText(tr("暂无%1").arg(typeDisplayName()));
    m_emptyLabel->setVisible(show);
    // 空态时隐藏列表滚动区，让提示文字占据列表区域
    m_scrollArea->setVisible(!show);
}

void InstanceResourcesPage::updateBottomBarState()
{
    bool hasSelection = !m_selectedIndices.isEmpty();
    m_detailBtn->setVisible(hasSelection && m_currentType == TypeMods);
    // 选中时隐藏粘贴按钮，避免误操作
    m_pasteBtn->setVisible(!hasSelection);
}

void InstanceResourcesPage::toggleCardSelection(int idx)
{
    if (idx < 0 || idx >= m_cardWidgets.size())
    {
        return;
    }

    if (m_allSelected)
    {
        m_allSelected = false;
        m_selectAllBtn->setText(tr("全选"));
    }

    if (m_selectedIndices.contains(idx))
    {
        m_selectedIndices.remove(idx);
        m_cardWidgets[idx]->setStyleSheet(QString());
    }
    else
    {
        m_selectedIndices.insert(idx);
        m_cardWidgets[idx]->setStyleSheet(selectedCardStyle());
    }

    updateBottomBarState();
}

void InstanceResourcesPage::deselectAllCards()
{
    for (int idx : m_selectedIndices)
    {
        if (idx >= 0 && idx < m_cardWidgets.size())
        {
            m_cardWidgets[idx]->setStyleSheet(QString());
        }
    }
    m_selectedIndices.clear();
    m_allSelected = false;
    m_selectAllBtn->setText(tr("全选"));
    updateBottomBarState();
}

QString InstanceResourcesPage::selectedCardStyle() const
{
    QString color = ThemeManager::instance()->currentThemeColor();
    return QString("#modCardListItem { border: 2px solid %1; }").arg(color);
}

void InstanceResourcesPage::applyFilterAndSearch()
{
    int visibleCount = 0;
    const QDateTime now = QDateTime::currentDateTime();
    // 时间筛选截止点（0 = 不启用）
    QDateTime timeCutoff;
    if (m_timeFilter == 1)
        timeCutoff = now.addDays(-7);
    else if (m_timeFilter == 2)
        timeCutoff = now.addDays(-30);
    else if (m_timeFilter == 3)
        timeCutoff = now.addDays(-365);

    const qint64 k10MB = 10LL * 1024 * 1024;
    const qint64 k100MB = 100LL * 1024 * 1024;

    for (int i = 0; i < m_cardWidgets.size(); ++i)
    {
        bool visible = true;

        if (m_currentType == TypeMods && i < m_modList.size())
        {
            const ModInfo &info = m_modList.at(i);
            if (!m_currentSearch.isEmpty())
            {
                QString searchLower = m_currentSearch.toLower();
                visible = info.name.toLower().contains(searchLower)
                          || info.fileName.toLower().contains(searchLower)
                          || info.chineseName.toLower().contains(searchLower)
                          || info.englishName.toLower().contains(searchLower);
            }
            // 状态筛选
            if (visible && m_statusFilter == 1 && !info.enabled)
                visible = false;
            else if (visible && m_statusFilter == 2 && info.enabled)
                visible = false;
            // 时间筛选（模组无 lastModified，用扫描后构建的 mtime 缓存）
            if (visible && timeCutoff.isValid()
                && m_mtimeCache.value(info.filePath) < timeCutoff)
                visible = false;
            // 大小筛选
            if (visible && m_sizeFilter > 0)
            {
                if (m_sizeFilter == 1 && info.fileSize >= k10MB)
                    visible = false;
                else if (m_sizeFilter == 2
                         && (info.fileSize < k10MB || info.fileSize > k100MB))
                    visible = false;
                else if (m_sizeFilter == 3 && info.fileSize <= k100MB)
                    visible = false;
            }
            // 分类筛选（手动分类 + 智能筛选哨兵值）
            if (visible && !m_currentCategoryId.isEmpty())
            {
                const QString modCategory = m_categoryManager->categoryOf(info.fileName);
                if (m_currentCategoryId == QStringLiteral("__uncategorized__"))
                    visible = modCategory.isEmpty();
                else if (m_currentCategoryId == QStringLiteral("__recent__"))
                    visible = m_mtimeCache.value(info.filePath) >= now.addDays(-7);
                else if (m_currentCategoryId == QStringLiteral("__large__"))
                    visible = info.fileSize > k100MB;
                else
                    visible = (modCategory == m_currentCategoryId);
            }
        }
        else if (i < m_fileList.size())
        {
            const FileEntry &entry = m_fileList.at(i);
            if (!m_currentSearch.isEmpty())
            {
                visible = entry.fileName.toLower().contains(m_currentSearch.toLower());
            }
            // 状态筛选（截图等无禁用概念的类型恒为 enabled，筛选自然显示全部）
            if (visible && m_statusFilter == 1 && !entry.enabled)
                visible = false;
            else if (visible && m_statusFilter == 2 && entry.enabled)
                visible = false;
            // 时间筛选
            if (visible && timeCutoff.isValid() && entry.lastModified < timeCutoff)
                visible = false;
            // 大小筛选（存档为递归统计的目录大小）
            if (visible && m_sizeFilter > 0)
            {
                if (m_sizeFilter == 1 && entry.fileSize >= k10MB)
                    visible = false;
                else if (m_sizeFilter == 2
                         && (entry.fileSize < k10MB || entry.fileSize > k100MB))
                    visible = false;
                else if (m_sizeFilter == 3 && entry.fileSize <= k100MB)
                    visible = false;
            }
            // 分类筛选（手动分类 + 智能筛选哨兵值）
            if (visible && !m_currentCategoryId.isEmpty())
            {
                const QString entryCategory = m_categoryManager->categoryOf(entry.fileName);
                if (m_currentCategoryId == QStringLiteral("__uncategorized__"))
                    visible = entryCategory.isEmpty();
                else if (m_currentCategoryId == QStringLiteral("__recent__"))
                    visible = entry.lastModified >= now.addDays(-7);
                else if (m_currentCategoryId == QStringLiteral("__large__"))
                    visible = entry.fileSize > k100MB;
                else
                    visible = (entryCategory == m_currentCategoryId);
            }
        }

        m_cardWidgets[i]->setVisible(visible);
        if (visible)
        {
            ++visibleCount;
        }
    }

    // 筛选后无可见项且列表非空：显示空态提示并隐藏列表；恢复可见则清除
    const int total = (m_currentType == TypeMods) ? m_modList.size() : m_fileList.size();
    if (visibleCount == 0 && total > 0)
    {
        m_emptyLabel->setText(tr("没有符合筛选条件的%1").arg(typeDisplayName()));
        m_emptyLabel->setVisible(true);
        m_scrollArea->setVisible(false);
    }
    else if (total > 0)
    {
        m_emptyLabel->setVisible(false);
        m_scrollArea->setVisible(true);
    }
}

void InstanceResourcesPage::updateStatsLabel()
{
    const int total = (m_currentType == TypeMods) ? m_modList.size() : m_fileList.size();

    // 新增筛选（状态/时间/大小）生效时显示筛选后的数量与总数
    if (m_statusFilter != 0 || m_timeFilter != 0 || m_sizeFilter != 0)
    {
        int visibleCount = 0;
        for (QWidget *w : m_cardWidgets)
        {
            if (w->isVisible())
            {
                ++visibleCount;
            }
        }
        m_statsLabel->setText(tr("显示 %1 个%2 (共 %3 个)")
                                  .arg(visibleCount).arg(typeDisplayName()).arg(total));
        return;
    }

    // 分类筛选生效时显示筛选后的数量
    if (!m_currentCategoryId.isEmpty())
    {
        int visibleCount = 0;
        for (QWidget *w : m_cardWidgets)
        {
            if (w->isVisible())
            {
                ++visibleCount;
            }
        }
        m_statsLabel->setText(tr("显示 %1 个%2").arg(visibleCount).arg(typeDisplayName()));
        return;
    }

    if (m_currentType == TypeMods)
    {
        int enabled = 0;
        int disabled = 0;
        for (const ModInfo &m : m_modList)
        {
            if (m.enabled)
            {
                ++enabled;
            }
            else
            {
                ++disabled;
            }
        }
        m_statsLabel->setText(tr("共 %1 个模组 (%2 启用, %3 禁用)")
                                  .arg(m_modList.size())
                                  .arg(enabled)
                                  .arg(disabled));
    }
    else
    {
        m_statsLabel->setText(tr("共 %1 个%2").arg(m_fileList.size()).arg(typeDisplayName()));
    }
}

/* 按当前排序模式重排当前数据列表与卡片（保持索引对齐），并刷新过滤/统计 */
void InstanceResourcesPage::applySortOrder()
{
    const int mode = m_sortMode;
    const bool isMods = (m_currentType == TypeMods);
    const int count = isMods ? m_modList.size() : m_fileList.size();
    if (count == 0)
    {
        return;
    }

    // 名称比较忽略 .disabled 后缀，禁用项与本体排在一起
    auto displayName = [](const QString &name0) {
        QString n = name0;
        if (n.endsWith(QStringLiteral(".disabled"), Qt::CaseInsensitive))
            n.chop(9);
        return n;
    };

    QList<int> order(count);
    for (int i = 0; i < count; ++i)
    {
        order[i] = i;
    }
    std::sort(order.begin(), order.end(), [mode, isMods, this, &displayName](int ia, int ib) {
        if (isMods)
        {
            const ModInfo &a = m_modList.at(ia);
            const ModInfo &b = m_modList.at(ib);
            switch (mode)
            {
            case 1:  // 名称 Z→A
                return QString::compare(displayName(a.fileName), displayName(b.fileName), Qt::CaseInsensitive) > 0;
            case 2:  // 大小 大→小
                return a.fileSize > b.fileSize;
            case 3:  // 大小 小→大
                return a.fileSize < b.fileSize;
            case 4:  // 时间 新→旧
                return m_mtimeCache.value(a.filePath) > m_mtimeCache.value(b.filePath);
            case 5:  // 时间 旧→新
                return m_mtimeCache.value(a.filePath) < m_mtimeCache.value(b.filePath);
            default: // 名称 A→Z
                return QString::compare(displayName(a.fileName), displayName(b.fileName), Qt::CaseInsensitive) < 0;
            }
        }
        const FileEntry &a = m_fileList.at(ia);
        const FileEntry &b = m_fileList.at(ib);
        switch (mode)
        {
        case 1:  // 名称 Z→A
            return QString::compare(displayName(a.fileName), displayName(b.fileName), Qt::CaseInsensitive) > 0;
        case 2:  // 大小 大→小
            return a.fileSize > b.fileSize;
        case 3:  // 大小 小→大
            return a.fileSize < b.fileSize;
        case 4:  // 时间 新→旧
            return a.lastModified > b.lastModified;
        case 5:  // 时间 旧→新
            return a.lastModified < b.lastModified;
        default: // 名称 A→Z
            return QString::compare(displayName(a.fileName), displayName(b.fileName), Qt::CaseInsensitive) < 0;
        }
    });

    // 应用重排：数据列表 + （若有）索引映射
    if (isMods)
    {
        QList<ModInfo> sortedMods;
        sortedMods.reserve(count);
        for (int idx : order)
        {
            sortedMods.append(m_modList.at(idx));
        }
        m_modList = sortedMods;

        m_modIndexMap.clear();
        for (int i = 0; i < m_modList.size(); ++i)
        {
            const ModInfo &info = m_modList.at(i);
            m_modIndexMap.insert(info.id.isEmpty() ? info.fileName : info.id, i);
        }
    }
    else
    {
        QList<FileEntry> sortedFiles;
        sortedFiles.reserve(count);
        for (int idx : order)
        {
            sortedFiles.append(m_fileList.at(idx));
        }
        m_fileList = sortedFiles;
    }

    // 同步重排卡片（扫描后建卡前 m_cardWidgets 为空，此时仅重排数据列表）
    if (m_cardWidgets.size() == count)
    {
        QList<QWidget *> sortedCards;
        sortedCards.reserve(count);
        for (int idx : order)
        {
            sortedCards.append(m_cardWidgets.at(idx));
        }
        m_cardWidgets = sortedCards;

        // 索引已变化，清除选中态避免错位
        deselectAllCards();
        placeCards();
        applyFilterAndSearch();
        updateStatsLabel();
    }
}

QString InstanceResourcesPage::formatFileSize(qint64 bytes) const
{
    if (bytes < 1024)
    {
        return QString::number(bytes) + QStringLiteral(" B");
    }
    if (bytes < 1024 * 1024)
    {
        return QString::number(bytes / 1024.0, 'f', 1) + QStringLiteral(" KB");
    }
    if (bytes < 1024 * 1024 * 1024)
    {
        return QString::number(bytes / (1024.0 * 1024.0), 'f', 1) + QStringLiteral(" MB");
    }
    return QString::number(bytes / (1024.0 * 1024.0 * 1024.0), 'f', 2) + QStringLiteral(" GB");
}

void InstanceResourcesPage::onSelectAllClicked()
{
    m_allSelected = !m_allSelected;
    m_selectAllBtn->setText(m_allSelected ? tr("取消全选") : tr("全选"));

    m_selectedIndices.clear();

    if (m_allSelected)
    {
        for (int i = 0; i < m_cardWidgets.size(); ++i)
        {
            if (m_cardWidgets[i]->isVisible())
            {
                m_selectedIndices.insert(i);
                m_cardWidgets[i]->setStyleSheet(selectedCardStyle());
            }
        }
    }
    else
    {
        for (int i = 0; i < m_cardWidgets.size(); ++i)
        {
            m_cardWidgets[i]->setStyleSheet(QString());
        }
    }

    updateBottomBarState();
}

void InstanceResourcesPage::onOpenFolderClicked()
{
    if (m_instancePath.isEmpty())
    {
        return;
    }

    QString dirPath = resolveResourceDir(subDirName());
    QDir dir(dirPath);
    if (dir.exists())
    {
        QDesktopServices::openUrl(QUrl::fromLocalFile(dir.absolutePath()));
    }
    else
    {
        AppMessageBox::information(this, tr("提示"),
            tr("%1目录不存在: %2").arg(typeDisplayName()).arg(dirPath));
    }
}

void InstanceResourcesPage::onPasteFileClicked()
{
    if (m_instancePath.isEmpty())
    {
        return;
    }

    const QClipboard *clipboard = QApplication::clipboard();
    const QMimeData *mimeData = clipboard->mimeData();

    if (!mimeData->hasUrls())
    {
        AppMessageBox::information(this, tr("粘贴%1").arg(typeDisplayName()),
            tr("剪贴板中没有文件，请先复制文件。"));
        return;
    }

    QString targetDir = resolveResourceDir(subDirName());
    QDir dir(targetDir);
    if (!dir.exists())
    {
        dir.mkpath(QStringLiteral("."));
    }

    // 根据类型确定有效后缀；存档类型粘贴整个目录
    QStringList validSuffixes;
    bool pasteAsDir = false;
    switch (m_currentType)
    {
    case TypeMods:
        validSuffixes = { QStringLiteral(".jar"), QStringLiteral(".disabled") };
        break;
    case TypeResourcePack:
    case TypeShaderPack:
        validSuffixes = { QStringLiteral(".zip") };
        break;
    case TypeScreenshot:
        validSuffixes = { QStringLiteral(".png"), QStringLiteral(".jpg"),
                          QStringLiteral(".jpeg"), QStringLiteral(".webp") };
        break;
    case TypeSave:
        pasteAsDir = true; // 存档是目录，复制整个文件夹
        break;
    case TypeProjection:
        validSuffixes = { QStringLiteral(".litematic"), QStringLiteral(".schematic"),
                          QStringLiteral(".schem") };
        break;
    }

    int copiedCount = 0;
    for (const QUrl &url : mimeData->urls())
    {
        QString srcPath = url.toLocalFile();
        if (srcPath.isEmpty())
        {
            continue;
        }
        QFileInfo fi(srcPath);

        if (pasteAsDir)
        {
            // 存档：仅接受目录
            if (!fi.isDir())
            {
                continue;
            }
            QString destPath = targetDir + QStringLiteral("/") + fi.fileName();
            if (QDir(destPath).exists())
            {
                int ret = AppMessageBox::question(this, tr("目录已存在"),
                    tr("存档 \"%1\" 已存在，是否覆盖？").arg(fi.fileName()),
                    AppMessageBox::Yes | AppMessageBox::No | AppMessageBox::Cancel);
                if (ret == AppMessageBox::Cancel)
                {
                    break;
                }
                if (ret == AppMessageBox::No)
                {
                    continue;
                }
                QDir(destPath).removeRecursively();
            }
            if (copyDir(srcPath, destPath))
            {
                ++copiedCount;
            }
            else
            {
                AppMessageBox::warning(this, tr("粘贴失败"),
                    tr("无法复制存档 \"%1\"").arg(fi.fileName()));
            }
        }
        else
        {
            // 文件型：检查后缀
            if (!fi.isFile())
            {
                continue;
            }
            bool isValid = false;
            for (const QString &suf : validSuffixes)
            {
                if (fi.fileName().endsWith(suf, Qt::CaseInsensitive))
                {
                    isValid = true;
                    break;
                }
            }
            if (!isValid)
            {
                continue;
            }

            QString destPath = targetDir + QStringLiteral("/") + fi.fileName();
            if (QFile::exists(destPath))
            {
                int ret = AppMessageBox::question(this, tr("文件已存在"),
                    tr("文件 \"%1\" 已存在，是否覆盖？").arg(fi.fileName()),
                    AppMessageBox::Yes | AppMessageBox::No | AppMessageBox::Cancel);
                if (ret == AppMessageBox::Cancel)
                {
                    break;
                }
                if (ret == AppMessageBox::No)
                {
                    continue;
                }
                QFile::remove(destPath);
            }

            if (QFile::copy(srcPath, destPath))
            {
                ++copiedCount;
            }
            else
            {
                AppMessageBox::warning(this, tr("粘贴失败"),
                    tr("无法复制文件 \"%1\"").arg(fi.fileName()));
            }
        }
    }

    if (copiedCount > 0)
    {
        refreshList();
    }
}

void InstanceResourcesPage::onModContextMenu(const QPoint &pos, int idx)
{
    if (idx < 0 || idx >= m_modList.size())
    {
        return;
    }
    const ModInfo &info = m_modList.at(idx);
    QWidget *card = m_cardWidgets.value(idx);
    if (!card)
    {
        return;
    }

    QMenu menu(this);

    const QColor themeColor(ThemeManager::instance()->currentThemeColor());
    auto icon = [&](const QString &path, const QColor &color = QColor()) {
        return IconHelper::loadColoredIcon(path, color.isValid() ? color : themeColor, 16);
    };

    QAction *toggleAction = menu.addAction(icon(info.enabled ? ":/Images/Icons/toggle_off.svg"
                                                             : ":/Images/Icons/toggle_on.svg"),
                                           info.enabled ? tr("禁用模组") : tr("启用模组"));

    // 收藏 / 取消收藏（本地收藏，账户页「我的收藏 → 本地收藏」可见）
    const bool fav = LocalFavoritesManager::instance()->isFavorite(
        m_instancePath, subDirName(), info.fileName);
    QAction *favAction = menu.addAction(icon(":/Images/Icons/star.svg"),
                                       fav ? tr("取消收藏") : tr("收藏"));

    menu.addSeparator();

    // ── 打开位置 ──
    QMenu *openMenu = menu.addMenu(icon(":/Images/Icons/folder.svg"), tr("打开位置"));
    QAction *openFolderAction = openMenu->addAction(tr("模组文件所在位置"));
    QAction *openModsDirAction = nullptr;
    {
        const QString modsDir = QDir(m_instancePath).filePath(QStringLiteral("mods"));
        if (QDir(modsDir).exists()
            && QFileInfo(info.filePath).absolutePath() != QDir(modsDir).absolutePath())
        {
            openModsDirAction = openMenu->addAction(tr("实例模组文件夹"));
        }
    }

    // ── 复制 ──
    QMenu *copyMenu = menu.addMenu(icon(":/Images/Icons/copy.svg"), tr("复制"));
    QAction *copyNameAction = copyMenu->addAction(tr("模组文件名"));
    QAction *copyPathAction = copyMenu->addAction(tr("文件完整路径"));

    QAction *renameAction = menu.addAction(icon(":/Images/Icons/modify.svg"), tr("重命名…"));
    renameAction->setShortcut(QKeySequence(Qt::Key_F2));

    // ── 设置分类子菜单 ──
    QMenu *categoryMenu = menu.addMenu(tr("设置分类"));
    {
        const QString currentCat = m_categoryManager->categoryOf(info.fileName);
        const QList<LocalResourceCategory> cats = m_categoryManager->categories();
        for (const LocalResourceCategory &c : cats)
        {
            QAction *action = categoryMenu->addAction(c.name);
            action->setCheckable(true);
            action->setChecked(currentCat == c.id);
            QObject::connect(action, &QAction::triggered, this,
                [this, fileName = info.fileName, categoryId = c.id]() {
                    m_categoryManager->assignCategory(fileName, categoryId);
                });
        }
        if (cats.isEmpty())
        {
            QAction *emptyAction = categoryMenu->addAction(tr("暂无分类"));
            emptyAction->setEnabled(false);
        }
        QAction *clearAction = categoryMenu->addAction(tr("清除分类"));
        clearAction->setEnabled(!currentCat.isEmpty());
        QObject::connect(clearAction, &QAction::triggered, this,
            [this, fileName = info.fileName]() {
                m_categoryManager->assignCategory(fileName, QString());
            });
        categoryMenu->addSeparator();
        QAction *newCatAction = categoryMenu->addAction(tr("新建分类…"));
        QObject::connect(newCatAction, &QAction::triggered, this,
            [this, fileName = info.fileName]() {
                FavoriteFolderDialog dialog(FavoriteFolderDialog::CreateMode, this);
                dialog.setWindowTitle(tr("新建分类"));
                dialog.setPresets(LocalCategoryManager::suggestedNames(m_categoryManager->resourceType()));
                if (dialog.exec() != QDialog::Accepted)
                    return;
                const QString name = dialog.folderName();
                if (name.isEmpty())
                    return;
                const QString newId = m_categoryManager->addCategory(name);
                m_categoryManager->assignCategory(fileName, newId);
            });
    }

    menu.addSeparator();
    QAction *detailAction = menu.addAction(icon(":/Images/Icons/list.svg"), tr("查看详情"));
    menu.addSeparator();
    QAction *deleteAction = menu.addAction(icon(":/Images/Icons/delete.svg", QColor("#F44336")),
                                           tr("删除模组"));
    deleteAction->setShortcut(QKeySequence(Qt::Key_Delete));

    QAction *chosen = menu.exec(card->mapToGlobal(pos));
    if (chosen == toggleAction)
    {
        QString oldPath = info.filePath;
        QString newPath;
        if (info.enabled)
        {
            newPath = oldPath + QStringLiteral(".disabled");
        }
        else
        {
            if (oldPath.endsWith(QStringLiteral(".disabled")))
            {
                newPath = oldPath.left(oldPath.length() - 9);
            }
            else
            {
                return;
            }
        }
        if (QFile::rename(oldPath, newPath))
        {
            refreshList();
        }
    }
    else if (chosen == favAction)
    {
        QString displayName = info.chineseName.isEmpty()
            ? (info.englishName.isEmpty() ? info.name : info.englishName)
            : info.chineseName;
        toggleFileFavorite(info.filePath, info.fileName, info.fileSize, displayName);
    }
    else if (chosen == detailAction)
    {
        emit modDetailRequested(info);
    }
    else if (chosen == openFolderAction)
    {
        QFileInfo fi(info.filePath);
        QDesktopServices::openUrl(QUrl::fromLocalFile(fi.absolutePath()));
    }
    else if (chosen == openModsDirAction)
    {
        QDesktopServices::openUrl(QUrl::fromLocalFile(
            QDir(m_instancePath).filePath(QStringLiteral("mods"))));
    }
    else if (chosen == copyNameAction)
    {
        QApplication::clipboard()->setText(QFileInfo(info.filePath).fileName());
    }
    else if (chosen == copyPathAction)
    {
        QApplication::clipboard()->setText(QDir::toNativeSeparators(info.filePath));
    }
    else if (chosen == renameAction)
    {
        // 禁用状态的文件名带 .disabled，改名时保留后缀，避免顺手把模组启用了
        const QString filePath = info.filePath;
        const bool disabled = filePath.endsWith(QStringLiteral(".disabled"), Qt::CaseInsensitive);
        const QString realPath = disabled ? filePath.left(filePath.size() - 9) : filePath;
        const QFileInfo realInfo(realPath);
        const QString oldBase = realInfo.completeBaseName();

        bool ok = false;
        const QString newBase = AppInputDialog::getText(
            this, tr("重命名模组"), tr("新的文件名（不含扩展名）"), QLineEdit::Normal, oldBase, &ok).trimmed();
        if (!ok || newBase.isEmpty() || newBase == oldBase)
            return;

        static const QString invalidChars = QStringLiteral("\\/:*?\"<>|");
        for (const QChar ch : newBase)
        {
            if (invalidChars.contains(ch))
            {
                AppMessageBox::warning(this, tr("重命名模组"),
                                       tr("文件名不能包含 \\ / : * ? \" < > | 这些字符。"));
                return;
            }
        }

        const QString suffix = realInfo.suffix();
        const QString newName = newBase + (suffix.isEmpty() ? QString()
                                                            : QStringLiteral(".") + suffix)
                                + (disabled ? QStringLiteral(".disabled") : QString());
        const QString newPath = realInfo.absolutePath() + QStringLiteral("/") + newName;
        if (QFileInfo::exists(newPath))
        {
            AppMessageBox::warning(this, tr("重命名模组"),
                                   tr("同一目录下已经有文件「%1」了。").arg(newName));
            return;
        }
        if (!QFile::rename(filePath, newPath))
        {
            AppMessageBox::warning(this, tr("重命名模组"),
                                   tr("重命名失败，文件可能正被游戏或其它程序占用。"));
            return;
        }

        const QString oldName = QFileInfo(filePath).fileName();
        const QString catId = m_categoryManager->categoryOf(oldName);
        if (!catId.isEmpty())
        {
            m_categoryManager->assignCategory(oldName, QString());
            m_categoryManager->assignCategory(newName, catId);
        }
        LocalFavoritesManager::instance()->renameFavorite(
            m_instancePath, QStringLiteral("mods"), oldName, newName, newPath);
        refreshList();
    }
    else if (chosen == deleteAction)
    {
        QString displayName = info.name.isEmpty() ? info.fileName : info.name;
        AppMessageBox::StandardButton reply = AppMessageBox::question(
            this,
            tr("删除模组"),
            tr("确定要删除模组 \"%1\" 吗？此操作不可撤销。").arg(displayName),
            AppMessageBox::Yes | AppMessageBox::No,
            AppMessageBox::No);
        if (reply == AppMessageBox::Yes)
        {
            QFile::remove(info.filePath);
            QString disabledPath = info.filePath + QStringLiteral(".disabled");
            if (QFile::exists(disabledPath))
            {
                QFile::remove(disabledPath);
            }
            refreshList();
        }
    }
}

// ============================
// 本地资源分类（模组/资源包/光影包/存档/截图）
// ============================

void InstanceResourcesPage::showFileContextMenu(const QPoint &pos, int idx)
{
    if (idx < 0 || idx >= m_fileList.size())
    {
        return;
    }
    const FileEntry &entry = m_fileList.at(idx);
    QWidget *card = m_cardWidgets.value(idx);
    if (!card)
    {
        return;
    }

    QMenu menu(this);

    const QColor themeColor(ThemeManager::instance()->currentThemeColor());
    auto icon = [&](const QString &path, const QColor &color = QColor()) {
        return IconHelper::loadColoredIcon(path, color.isValid() ? color : themeColor, 16);
    };

    // 存档支持直接从菜单快捷启动，不用先去找卡片上的按钮；
    // 也可以把这张存档做成桌面 .blockbox 文件，双击就启动游戏并进存档
    QAction *quickLaunchAction = nullptr;
    QAction *desktopShortcutAction = nullptr;
    if (m_currentType == TypeSave)
    {
        quickLaunchAction = menu.addAction(icon(":/Images/Icons/quick_launch.svg"), tr("快捷启动"));
        desktopShortcutAction = menu.addAction(icon(":/Images/Icons/export.svg"),
                                               tr("发送快捷启动到桌面"));
    }
    if (quickLaunchAction)
        menu.addSeparator();

    // 收藏 / 取消收藏（本地收藏，账户页「我的收藏 → 本地收藏」可见）
    const bool fav = LocalFavoritesManager::instance()->isFavorite(
        m_instancePath, subDirName(), entry.fileName);
    QAction *favAction = menu.addAction(icon(":/Images/Icons/star.svg"),
                                       fav ? tr("取消收藏") : tr("收藏"));
    menu.addSeparator();

    // ── 打开位置 ──
    QMenu *openMenu = menu.addMenu(icon(":/Images/Icons/folder.svg"), tr("打开位置"));
    QAction *openFolderAction = openMenu->addAction(
        entry.isDir ? tr("打开此文件夹") : tr("文件所在位置"));

    // ── 复制 ──
    QMenu *copyMenu = menu.addMenu(icon(":/Images/Icons/copy.svg"), tr("复制"));
    QAction *copyNameAction = copyMenu->addAction(entry.isDir ? tr("文件夹名称") : tr("文件名"));
    QAction *copyPathAction = copyMenu->addAction(tr("完整路径"));

    QAction *renameAction = menu.addAction(icon(":/Images/Icons/modify.svg"), tr("重命名…"));
    renameAction->setShortcut(QKeySequence(Qt::Key_F2));

    // ── 设置分类子菜单 ──
    QMenu *categoryMenu = menu.addMenu(tr("设置分类"));
    {
        const QString currentCat = m_categoryManager->categoryOf(entry.fileName);
        const QList<LocalResourceCategory> cats = m_categoryManager->categories();
        for (const LocalResourceCategory &c : cats)
        {
            QAction *action = categoryMenu->addAction(c.name);
            action->setCheckable(true);
            action->setChecked(currentCat == c.id);
            QObject::connect(action, &QAction::triggered, this,
                [this, fileName = entry.fileName, categoryId = c.id]() {
                    m_categoryManager->assignCategory(fileName, categoryId);
                });
        }
        if (cats.isEmpty())
        {
            QAction *emptyAction = categoryMenu->addAction(tr("暂无分类"));
            emptyAction->setEnabled(false);
        }
        QAction *clearAction = categoryMenu->addAction(tr("清除分类"));
        clearAction->setEnabled(!currentCat.isEmpty());
        QObject::connect(clearAction, &QAction::triggered, this,
            [this, fileName = entry.fileName]() {
                m_categoryManager->assignCategory(fileName, QString());
            });
        categoryMenu->addSeparator();
        QAction *newCatAction = categoryMenu->addAction(tr("新建分类…"));
        QObject::connect(newCatAction, &QAction::triggered, this,
            [this, fileName = entry.fileName]() {
                FavoriteFolderDialog dialog(FavoriteFolderDialog::CreateMode, this);
                dialog.setWindowTitle(tr("新建分类"));
                dialog.setPresets(LocalCategoryManager::suggestedNames(m_categoryManager->resourceType()));
                if (dialog.exec() != QDialog::Accepted)
                    return;
                const QString name = dialog.folderName();
                if (name.isEmpty())
                    return;
                const QString newId = m_categoryManager->addCategory(name);
                m_categoryManager->assignCategory(fileName, newId);
            });
    }

    menu.addSeparator();
    QAction *deleteAction = menu.addAction(icon(":/Images/Icons/delete.svg", QColor("#F44336")),
                                           tr("删除%1").arg(typeDisplayName()));
    deleteAction->setShortcut(QKeySequence(Qt::Key_Delete));

    QAction *chosen = menu.exec(card->mapToGlobal(pos));
    // 菜单被 Esc/点空白关掉时 exec 返回空：不能拿空指针去和未创建的动作比较
    if (!chosen)
        return;
    if (quickLaunchAction && chosen == quickLaunchAction)
    {
        emit quickLaunchSaveRequested(entry.fileName);
    }
    else if (desktopShortcutAction && chosen == desktopShortcutAction)
    {
        QString message;
        if (QuickLaunchManager::createSaveShortcut(m_instancePath, entry.fileName, &message))
        {
            // 安卓走系统快捷方式（还要过一次系统确认框），Windows 才是 .blockbox 文件，文案分开
            if (QuickLaunchManager::usesHomeScreenShortcuts())
            {
                AppMessageBox::information(
                    this, tr("已发送到桌面"),
                    tr("请在系统弹窗中点「添加」，手机桌面就会出现「%1」，点它直接启动游戏并进入这个存档。")
                        .arg(entry.fileName));
            }
            else
            {
                AppMessageBox::information(
                    this, tr("已发送到桌面"),
                    tr("桌面已生成「%1」快捷启动文件，双击它就会启动游戏并直接进入这个存档。")
                        .arg(entry.fileName));
            }
        }
        else
        {
            AppMessageBox::warning(this, tr("发送失败"), message);
        }
    }
    else if (chosen == favAction)
    {
        toggleFileFavorite(entry.filePath, entry.fileName, entry.fileSize);
    }
    else if (chosen == openFolderAction)
    {
        QFileInfo fi(entry.filePath);
        QString dirPath = fi.isDir() ? entry.filePath : fi.absolutePath();
        QDesktopServices::openUrl(QUrl::fromLocalFile(dirPath));
    }
    else if (chosen == copyNameAction)
    {
        QApplication::clipboard()->setText(entry.fileName);
    }
    else if (chosen == copyPathAction)
    {
        QApplication::clipboard()->setText(QDir::toNativeSeparators(entry.filePath));
    }
    else if (chosen == renameAction)
    {
        // 禁用文件（*.disabled）改名时保留后缀；存档是文件夹，直接改文件夹名
        const bool disabled = entry.fileName.endsWith(QStringLiteral(".disabled"), Qt::CaseInsensitive);
        const QString realName = disabled ? entry.fileName.left(entry.fileName.size() - 9)
                                          : entry.fileName;
        const QFileInfo realInfo(QFileInfo(entry.filePath).absolutePath() + QStringLiteral("/") + realName);

        const QString oldBase = entry.isDir ? realName : realInfo.completeBaseName();
        bool ok = false;
        const QString newBase = AppInputDialog::getText(
            this, tr("重命名%1").arg(typeDisplayName()),
            entry.isDir ? tr("新的文件夹名") : tr("新的文件名（不含扩展名）"),
            QLineEdit::Normal, oldBase, &ok).trimmed();
        if (!ok || newBase.isEmpty() || newBase == oldBase)
            return;

        static const QString invalidChars = QStringLiteral("\\/:*?\"<>|");
        for (const QChar ch : newBase)
        {
            if (invalidChars.contains(ch))
            {
                AppMessageBox::warning(this, tr("重命名%1").arg(typeDisplayName()),
                                       tr("名称不能包含 \\ / : * ? \" < > | 这些字符。"));
                return;
            }
        }

        QString newName;
        if (entry.isDir)
        {
            newName = newBase;
        }
        else
        {
            const QString suffix = realInfo.suffix();
            newName = newBase + (suffix.isEmpty() ? QString() : QStringLiteral(".") + suffix)
                      + (disabled ? QStringLiteral(".disabled") : QString());
        }
        const QString newPath = realInfo.absolutePath() + QStringLiteral("/") + newName;
        if (QFileInfo::exists(newPath))
        {
            AppMessageBox::warning(this, tr("重命名%1").arg(typeDisplayName()),
                                   tr("同一目录下已经有「%1」了。").arg(newName));
            return;
        }
        const bool renamed = entry.isDir ? QDir().rename(entry.filePath, newPath)
                                         : QFile::rename(entry.filePath, newPath);
        if (!renamed)
        {
            AppMessageBox::warning(this, tr("重命名%1").arg(typeDisplayName()),
                                   tr("重命名失败，文件可能正被游戏或其它程序占用。"));
            return;
        }

        // 分类和收藏跟着改名走
        const QString catId = m_categoryManager->categoryOf(entry.fileName);
        if (!catId.isEmpty())
        {
            m_categoryManager->assignCategory(entry.fileName, QString());
            m_categoryManager->assignCategory(newName, catId);
        }
        LocalFavoritesManager::instance()->renameFavorite(
            m_instancePath, subDirName(), entry.fileName, newName, newPath);
        refreshList();
    }
    else if (chosen == deleteAction)
    {
        AppMessageBox::StandardButton reply = AppMessageBox::question(
            this,
            tr("删除%1").arg(typeDisplayName()),
            tr("确定要删除 \"%1\" 吗？此操作不可撤销。").arg(entry.fileName),
            AppMessageBox::Yes | AppMessageBox::No,
            AppMessageBox::No);
        if (reply == AppMessageBox::Yes)
        {
            if (entry.isDir)
            {
                QDir(entry.filePath).removeRecursively();
            }
            else
            {
                QFile::remove(entry.filePath);
            }
            refreshList();
        }
    }
}

void InstanceResourcesPage::reloadCategoryCombo()
{
    if (!m_categoryCombo)
    {
        return;
    }

    m_categoryCombo->blockSignals(true);
    m_categoryCombo->clear();
    m_categoryCombo->addItem(tr("全部"), QString());

    // 智能筛选：由文件属性直接判定，无需手动归类（本页无更新检查，不加「可更新」）
    m_categoryCombo->addItem(tr("最近修改"), QStringLiteral("__recent__"));
    m_categoryCombo->addItem(tr("大文件"), QStringLiteral("__large__"));
    m_categoryCombo->insertSeparator(m_categoryCombo->count());

    const QList<LocalResourceCategory> cats = m_categoryManager->categories();
    for (const LocalResourceCategory &c : cats)
    {
        m_categoryCombo->addItem(c.name, c.id);
    }
    m_categoryCombo->addItem(tr("未分类"), QStringLiteral("__uncategorized__"));

    // 尝试恢复之前选中的分类（可能已被删除，回退到“全部”）
    int restore = 0;
    if (!m_currentCategoryId.isEmpty())
    {
        for (int i = 0; i < m_categoryCombo->count(); ++i)
        {
            if (m_categoryCombo->itemData(i).toString() == m_currentCategoryId)
            {
                restore = i;
                break;
            }
        }
    }
    m_categoryCombo->setCurrentIndex(restore);
    m_currentCategoryId = m_categoryCombo->itemData(restore).toString();
    m_categoryCombo->blockSignals(false);
}

void InstanceResourcesPage::onCategoryFilterChanged(int index)
{
    if (!m_categoryCombo)
    {
        return;
    }
    m_currentCategoryId = m_categoryCombo->itemData(index).toString();
    applyFilterAndSearch();
    updateStatsLabel();
}

void InstanceResourcesPage::onStatusFilterChanged(int index)
{
    if (!m_statusCombo)
    {
        return;
    }
    m_statusFilter = m_statusCombo->itemData(index).toInt();
    applyFilterAndSearch();
    updateStatsLabel();
}

void InstanceResourcesPage::onTimeFilterChanged(int index)
{
    if (!m_timeCombo)
    {
        return;
    }
    m_timeFilter = m_timeCombo->itemData(index).toInt();
    applyFilterAndSearch();
    updateStatsLabel();
}

void InstanceResourcesPage::onSizeFilterChanged(int index)
{
    if (!m_sizeCombo)
    {
        return;
    }
    m_sizeFilter = m_sizeCombo->itemData(index).toInt();
    applyFilterAndSearch();
    updateStatsLabel();
}

void InstanceResourcesPage::onSortChanged(int index)
{
    if (!m_sortCombo)
    {
        return;
    }
    const int newMode = m_sortCombo->itemData(index).toInt();
    if (newMode == m_sortMode)
    {
        return;
    }
    m_sortMode = newMode;
    applySortOrder();
}

void InstanceResourcesPage::onCategoryManageClicked()
{
    LocalCategoryDialog dialog(m_categoryManager, this);
    dialog.exec();
}

void InstanceResourcesPage::onCategoriesChanged()
{
    reloadCategoryCombo();
    refreshCardCategoryChips();
    applyFilterAndSearch();
    updateStatsLabel();
}

void InstanceResourcesPage::onAssignmentsChanged()
{
    refreshCardCategoryChips();
    applyFilterAndSearch();
    updateStatsLabel();
}

// ── 本地资源收藏 ──────────────────────────────────────────────

void InstanceResourcesPage::toggleFileFavorite(const QString &filePath, const QString &fileName,
                                               qint64 fileSize, const QString &displayName)
{
    LocalFavoriteEntry entry;
    entry.instancePath = m_instancePath;
    entry.resourceType = subDirName();
    entry.fileName = fileName;
    if (!displayName.isEmpty())
    {
        entry.displayName = displayName;
    }
    else
    {
        QString derived = fileName;
        if (derived.endsWith(QStringLiteral(".disabled"), Qt::CaseInsensitive))
            derived.chop(9);
        entry.displayName = derived;
    }
    entry.filePath = filePath;
    entry.fileSize = fileSize;

    auto *mgr = LocalFavoritesManager::instance();
    const bool fav = mgr->isFavorite(m_instancePath, subDirName(), fileName);
    mgr->setFavorite(entry, !fav);
}

void InstanceResourcesPage::setFavButtonVisual(QPushButton *btn, bool fav)
{
    if (!btn)
        return;
    if (fav)
    {
        btn->setIcon(IconHelper::loadColoredIcon(":/Images/Icons/star.svg", QColor("#FFB300"), 16));
        btn->setToolTip(tr("取消收藏"));
    }
    else
    {
        btn->setIcon(IconHelper::loadColoredIcon(
            ":/Images/Icons/star.svg", ThemeManager::instance()->currentThemeColor(), 16));
        btn->setToolTip(tr("收藏"));
    }
}

void InstanceResourcesPage::refreshCardFavButtons()
{
    auto *mgr = LocalFavoritesManager::instance();
    for (QWidget *card : m_cardWidgets)
    {
        const QList<QPushButton *> btns = card->findChildren<QPushButton *>();
        for (QPushButton *btn : btns)
        {
            const QVariant tag = btn->property("localFavTag");
            if (!tag.isValid() || tag.toString().isEmpty())
                continue;
            setFavButtonVisual(btn, mgr->isFavorite(m_instancePath, subDirName(), tag.toString()));
        }
    }
}

void InstanceResourcesPage::refreshCardCategoryChips()
{
    for (int i = 0; i < m_cardWidgets.size(); ++i)
    {
        QWidget *card = m_cardWidgets.at(i);
        QString catName;

        if (m_currentType == TypeMods && i < m_modList.size())
        {
            catName = m_categoryManager->categoryNameOf(m_modList.at(i).fileName);
        }
        else if (i < m_fileList.size())
        {
            catName = m_categoryManager->categoryNameOf(m_fileList.at(i).fileName);
        }

        const QList<QLabel *> labels = card->findChildren<QLabel *>();
        for (QLabel *chip : labels)
        {
            if (!chip->property("categoryChip").toBool())
            {
                continue;
            }
            if (catName.isEmpty())
            {
                chip->clear();
                chip->hide();
            }
            else
            {
                chip->setText(catName);
                chip->show();
            }
        }
    }
}

// ============================
// Tab 栏样式与动画
// ============================

QPushButton *InstanceResourcesPage::createTabButton(const QString &text, int index)
{
    QPushButton *btn = new QPushButton(text, m_tabBar);
    btn->setObjectName("resourcesTabBtn");
    btn->setCheckable(true);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setFixedHeight(28);
    // 记录索引，便于在样式表中识别（也可用于点击响应）
    btn->setProperty("tabIndex", index);
    return btn;
}

void InstanceResourcesPage::applyTabThemeStyles()
{
    if (!m_tabBar)
    {
        return;
    }

    QString themeColor = ThemeManager::instance()->currentThemeColor();
    QString textColor = ThemeManager::instance()->currentTextColor();
    QString borderColor = ThemeManager::instance()->currentBorderColor();

    QColor tc(themeColor);
    // 半透明悬停背景：基于主题色 12% 透明度
    QString hoverBg = QString("rgba(%1, %2, %3, 0.12)")
                          .arg(tc.red()).arg(tc.green()).arg(tc.blue());
    // 选中态浅色背景：基于主题色 18% 透明度
    QString checkedBg = QString("rgba(%1, %2, %3, 0.18)")
                            .arg(tc.red()).arg(tc.green()).arg(tc.blue());

    // Tab 栏容器样式：底部 1px 分隔线，营造层次感
    m_tabBar->setStyleSheet(ThemeManager::instance()->resolveTokens(QString(
        "#resourcesTabBar {"
        "  background: @BG_BASE@;"
        "  border-bottom: 1px solid %1;"
        "}"
    ).arg(borderColor)));

    // 指示条样式：主题色，圆角
    if (m_tabHighlight)
    {
        m_tabHighlight->setStyleSheet(QString(
            "#resourcesTabHighlight {"
            "  background: %1;"
            "  border-radius: 2px;"
            "}"
        ).arg(themeColor));
    }

    // 按钮样式：默认透明文字色，悬停半透明背景，选中态主题色文字+浅色背景
    QString btnStyle = QString(
        "QPushButton#resourcesTabBtn {"
        "  border: none;"
        "  border-radius: 6px;"
        "  padding: 2px 12px;"
        "  font-size: 12px;"
        "  font-weight: 500;"
        "  color: %1;"
        "  background: transparent;"
        "}"
        "QPushButton#resourcesTabBtn:hover {"
        "  background: %2;"
        "}"
        "QPushButton#resourcesTabBtn:checked {"
        "  color: %3;"
        "  background: %4;"
        "}"
        "QPushButton#resourcesTabBtn:pressed {"
        "  background: %5;"
        "}"
    ).arg(textColor, hoverBg, themeColor, checkedBg, hoverBg);

    for (QPushButton *btn : m_tabButtons)
    {
        if (btn)
        {
            btn->setStyleSheet(btnStyle);
        }
    }
}

void InstanceResourcesPage::switchTab(int index)
{
    if (index == m_currentType || index < 0 || index >= m_tabButtons.size())
    {
        return;
    }
    m_currentType = static_cast<ResourceType>(index);

    // 更新按钮选中态
    for (int i = 0; i < m_tabButtons.size(); ++i)
    {
        if (m_tabButtons[i])
        {
            m_tabButtons[i]->setChecked(i == index);
        }
    }

    // 触发指示条位移动画
    if (m_tabAnim && m_tabHighlight && m_tabButtons[index])
    {
        QPushButton *targetBtn = m_tabButtons[index];
        int barWidth = targetBtn->width() - 8; // 比按钮略窄，视觉更精致
        if (barWidth < 20)
        {
            barWidth = 20;
        }
        m_tabHighlight->setFixedWidth(barWidth);

        int targetX = targetBtn->x() + (targetBtn->width() - barWidth) / 2;
        int y = m_tabBar->height() - 6; // 距底部 6px（与 Tab 栏底部边距对应）

        if (m_tabAnim->state() == QPropertyAnimation::Running)
        {
            m_tabAnim->stop();
        }
        m_tabAnim->setStartValue(m_highlightPos);
        m_tabAnim->setEndValue(targetX);
        // 动画过程中同步 Y 坐标（防止窗口未显示时 Y 未设置）
        m_tabHighlight->move(m_highlightPos, y);
        m_tabAnim->start();
    }

    // 处理数据刷新（原 onTabChanged 逻辑）
    onTabChanged(index);
}

void InstanceResourcesPage::updateHighlightGeometry()
{
    if (!m_tabHighlight || m_tabButtons.isEmpty() || m_currentType < 0
        || m_currentType >= m_tabButtons.size() || !m_tabButtons[m_currentType])
    {
        return;
    }

    QPushButton *btn = m_tabButtons[m_currentType];
    int barWidth = btn->width() - 8;
    if (barWidth < 20)
    {
        barWidth = 20;
    }
    m_tabHighlight->setFixedWidth(barWidth);

    int x = btn->x() + (btn->width() - barWidth) / 2;
    int y = m_tabBar->height() - 6;
    m_tabHighlight->move(x, y);
    m_highlightPos = x;
}

void InstanceResourcesPage::setHighlightPos(int pos)
{
    m_highlightPos = pos;
    if (m_tabHighlight && m_tabBar)
    {
        int y = m_tabBar->height() - 6;
        m_tabHighlight->move(pos, y);
    }
}

void InstanceResourcesPage::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    // 窗口尺寸变化时同步指示条位置（无动画）
    updateHighlightGeometry();
}

void InstanceResourcesPage::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    // 首次显示时按钮几何已确定，初始化指示条位置
    updateHighlightGeometry();
}


