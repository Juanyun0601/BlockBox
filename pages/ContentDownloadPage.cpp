#include "ContentDownloadPage.h"
#include "components/CardHoverReveal.h"
#include "components/CardMetaLabel.h"
#include "utils/ResourceMeta.h"

#include <QSignalBlocker>

#include "utils/horizon/HorizonAndroidApp.h"
#include "utils/horizon/HorizonHealth.h"
#include "utils/horizon/HorizonInstanceManager.h"
#include "utils/horizon/HorizonPaths.h"
#include "../layouts/FlowLayout.h"
#include "../layouts/MasonryLayout.h"
#include "../utils/McimHelper.h"
#include "components/BlurLoadingOverlay.h"
#include "components/ContentCategoryFilterDialog.h"
#include "components/ContentViewSwitch.h"
#include "components/MasonryContentCard.h"
#include "../layouts/MasonryLayout.h"
#include "components/FavoriteFolderDialog.h"
#include "components/NotificationManager.h"
#include "components/SearchSuggestPopup.h"
#include "components/ShareToFriendDialog.h"
#include "components/WebPageWindow.h"
#include "utils/ForumAccountService.h"
#include "utils/ForumContentService.h"
#include "utils/SettingsManager.h"
#include "utils/IconHelper.h"
#include "utils/ThemeManager.h"
#include "utils/FavoritesManager.h"
#include "utils/CartManager.h"
#include "utils/content/ContentListCache.h"
#include "utils/links/LinkRouter.h"
#include "utils/mod/MCModAPI.h"
#include "utils/mod/SearchQueryResolver.h"
#include "utils/RuntimeArchive.h"
#include "utils/Safety.h"
#include "utils/SearchSuggestSource.h"

#include <QApplication>
#include <QCursor>
#include <QClipboard>
#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QKeyEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QNetworkAccessManager>
#include <QNetworkDiskCache>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPixmap>
#include <QPixmapCache>
#include <QRegularExpression>
#include <QSet>
#include <QSpacerItem>
#include <QStandardPaths>
#include <QStyle>
#include <QTemporaryDir>
#include <QTimer>
#include <QUrl>
#include <QtConcurrent>

namespace {
/** 内容类型 → 中文搜索解析用的分类标记（用于识别「光影」这类分类词） */
QString categoryKeyForContent(ContentType type)
{
    switch (type) {
    case ContentType::Mod:          return QStringLiteral("mod");
    case ContentType::DataPack:     return QStringLiteral("datapack");
    case ContentType::ResourcePack: return QStringLiteral("resourcepack");
    case ContentType::ShaderPack:   return QStringLiteral("shader");
    case ContentType::World:        return QStringLiteral("world");
    case ContentType::Modpack:      return QStringLiteral("modpack");
    }
    return QStringLiteral("mod");
}

// ── MinecraftMaps 网页下载后的压缩包处理 ─────────────────────────────────
// 网页里下载的地图通常是 zip：解压出来找到带 level.dat 的目录，改成可玩的世界
// 文件夹放进 saves；普通文件保持原样。解压用的 RuntimeArchive 是进程内的，
// 不依赖机器上装没装 7z / unzip，Windows 和安卓行为一致。

enum class DownloadedArchiveKind { None, Supported, Unsupported };

DownloadedArchiveKind downloadedArchiveKind(const QString &filePath)
{
    const QString name = QFileInfo(filePath).fileName().toLower();
    if (name.endsWith(QLatin1String(".zip"))
        || name.endsWith(QLatin1String(".mcworld"))
        || name.endsWith(QLatin1String(".mcpack"))
        || name.endsWith(QLatin1String(".mctemplate"))
        || name.endsWith(QLatin1String(".tar.gz"))
        || name.endsWith(QLatin1String(".tgz"))) {
        return DownloadedArchiveKind::Supported;
    }
    if (name.endsWith(QLatin1String(".rar"))
        || name.endsWith(QLatin1String(".7z"))
        || name.endsWith(QLatin1String(".tar"))
        || name.endsWith(QLatin1String(".gz"))) {
        return DownloadedArchiveKind::Unsupported;
    }
    // 链接没带后缀时按文件头认一下；带后缀的 .jar 等文件不在这里猜
    if (QFileInfo(name).suffix().isEmpty()
        && RuntimeArchive::isSupportedArchive(filePath)) {
        return DownloadedArchiveKind::Supported;
    }
    return DownloadedArchiveKind::None;
}

QString archiveDisplayBase(const QString &filePath)
{
    QString name = QFileInfo(filePath).fileName();
    if (name.toLower().endsWith(QLatin1String(".tar.gz")))
        name.chop(7);
    else
        name = QFileInfo(name).completeBaseName();
    return Safety::safeFileName(name, QStringLiteral("world"));
}

bool isGenericWorldFolderName(const QString &name)
{
    static const QStringList generic = {
        QStringLiteral("world"), QStringLiteral("minecraft"),
        QStringLiteral("new world"), QStringLiteral("存档"), QStringLiteral("世界")
    };
    return generic.contains(name.trimmed(), Qt::CaseInsensitive);
}

QString uniqueWorldTarget(const QString &savesFolder, const QString &preferredName)
{
    const QString safeBase = Safety::safeFileName(preferredName, QStringLiteral("world"));
    QString name = safeBase;
    QString target = QDir(savesFolder).absoluteFilePath(name);
    int duplicate = 1;
    while (QFileInfo::exists(target)) {
        name = QStringLiteral("%1 (%2)").arg(safeBase).arg(++duplicate);
        target = QDir(savesFolder).absoluteFilePath(name);
    }
    if (!Safety::isPathInside(savesFolder, target)
        || QDir::cleanPath(target) == QDir::cleanPath(savesFolder)) {
        return QString();
    }
    return target;
}

struct ArchiveInstallResult
{
    bool isArchive = false;
    bool ok = false;
    QStringList worlds;
    QString error;
};

ArchiveInstallResult installDownloadedArchive(const QString &archivePath,
                                              const QString &savesFolder)
{
    const auto translate = [](const char *text) {
        return QCoreApplication::translate("ContentDownloadPage", text);
    };

    ArchiveInstallResult result;
    result.isArchive = true;

    const QString savesDir = QDir(savesFolder).absolutePath();
    if (!QDir().mkpath(savesDir)) {
        result.error = translate("无法创建存档文件夹");
        return result;
    }

    // 临时解压目录建在 saves 下面：和最终世界目录同一磁盘，后面移动是秒完成的改名
    QTemporaryDir tempDir(QDir(savesDir).filePath(QStringLiteral(".blockbox_map_XXXXXX")));
    if (!tempDir.isValid()) {
        result.error = translate("无法创建临时解压目录");
        return result;
    }

    QString extractError;
    if (!RuntimeArchive::extract(archivePath, tempDir.path(), &extractError)) {
        result.error = extractError.isEmpty() ? translate("解压压缩包失败") : extractError;
        return result;
    }

    const QString levelDatName = QStringLiteral("level.dat");
    const bool rootIsWorld =
        QFileInfo::exists(QDir(tempDir.path()).filePath(levelDatName));

    QStringList worldSources;
    if (rootIsWorld) {
        // 压缩包根目录本身就是世界（level.dat 在最外层）
        worldSources << tempDir.path();
    } else {
        // 常见结构：地图名/level.dat 或 地图名/世界名/level.dat；取最外层的世界目录
        QDirIterator it(tempDir.path(), QDir::Dirs | QDir::NoDotAndDotDot,
                        QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString dir = it.next();
            bool insideKnownWorld = false;
            for (const QString &known : worldSources) {
                if (Safety::isPathInside(known, dir)) {
                    insideKnownWorld = true;
                    break;
                }
            }
            if (!insideKnownWorld
                && QFileInfo::exists(QDir(dir).filePath(levelDatName))) {
                worldSources << dir;
            }
        }
    }

    if (worldSources.isEmpty()) {
        result.error = translate("压缩包里没有找到 Minecraft 存档（level.dat）");
        return result;
    }

    const QString archiveBase = archiveDisplayBase(archivePath);
    for (int i = 0; i < worldSources.size(); ++i) {
        const QString &source = worldSources.at(i);
        const bool rootWorld = rootIsWorld && i == 0;

        QString preferredName;
        if (rootWorld) {
            preferredName = archiveBase;
        } else if (worldSources.size() == 1) {
            // 只有一层包装目录时用包装目录名；跳过 saves / .minecraft 这层常见外壳，
            // 常见的 "world" 这类泛名改用压缩包文件名
            const QString relative = QDir(tempDir.path()).relativeFilePath(source);
            QStringList segments = relative.split(QLatin1Char('/'), Qt::SkipEmptyParts);
            static const QStringList wrappers = {
                QStringLiteral("saves"), QStringLiteral(".minecraft"),
                QStringLiteral("minecraft")
            };
            while (segments.size() > 1
                   && wrappers.contains(segments.first(), Qt::CaseInsensitive)) {
                segments.removeFirst();
            }
            preferredName = segments.isEmpty() ? archiveBase : segments.first();
            if (isGenericWorldFolderName(preferredName))
                preferredName = archiveBase;
        } else {
            preferredName = QFileInfo(source).fileName();
            if (isGenericWorldFolderName(preferredName))
                preferredName = archiveBase;
        }

        const QString target = uniqueWorldTarget(savesDir, preferredName);
        if (target.isEmpty()) {
            result.error = translate("无法在存档文件夹里创建世界目录");
            return result;
        }

        bool moved = false;
        if (rootWorld) {
            // 整个临时目录就是世界：把它整体改名成目标目录，不再逐个搬文件
            tempDir.setAutoRemove(false);
            moved = QDir().rename(tempDir.path(), target);
            if (!moved)
                tempDir.setAutoRemove(true);
        } else {
            moved = QDir().rename(source, target);
        }
        if (!moved) {
            result.error = translate("无法把解压出的世界移动到存档文件夹");
            return result;
        }
        result.worlds << QFileInfo(target).fileName();
    }

    // 世界已经安好，原压缩包留着只会占地方（与在线资源下载世界后删除临时包一致）
    QFile::remove(archivePath);
    result.ok = true;
    return result;
}

} // namespace

ContentDownloadPage::ContentDownloadPage(ContentType contentType, QWidget *parent)
    : QWidget(parent)
    , m_searchEdit(nullptr)
    , m_sourceCombo(nullptr)
    , m_instanceCombo(nullptr)
    , m_sortCombo(nullptr)
    , m_versionFilterCombo(nullptr)
    , m_loaderFilterCombo(nullptr)
    , m_versionFilterLabel(nullptr)
    , m_loaderFilterLabel(nullptr)
    , m_scrollArea(nullptr)
    , m_cardContainer(nullptr)
    , m_cardGridLayout(nullptr)
    , m_cardFlowLayout(nullptr)
    , m_viewSwitch(nullptr)
    , m_viewMode(ContentViewSwitch::Masonry)
    , m_loadingOverlay(nullptr)
    , m_paginationBar(nullptr)
    , m_firstPageBtn(nullptr)
    , m_prevPageBtn(nullptr)
    , m_pageLabel(nullptr)
    , m_nextPageBtn(nullptr)
    , m_lastPageBtn(nullptr)
    , m_curseforgeAPI(nullptr)
    , m_modrinthAPI(nullptr)
    , m_mcmodAPI(nullptr)
    , m_queryResolver(nullptr)
    , m_searchHint(nullptr)
    , m_queryToken(0)
    , m_currentSource(AllSources)
    , m_currentPage(0)
    , m_hasMore(false)
    , m_isLoading(false)
    , m_pendingCount(0)
    , m_totalHits(0)
    , m_contentType(contentType)
    , m_config(ContentTypeConfig::getConfig(contentType))
{
    initUI();
    initAPI();
    setupConnections();
    loadInstances();

    // 首次进入时主窗口通常会在建好页面后立刻调用 loadInitialMods()；
    // 这里延迟一拍再补一次，只给没有调用方的路径兜底，避免同一份列表加载两次。
    QTimer::singleShot(0, this, [this]() {
        if (!m_initialLoadRequested)
            loadInitialMods();
    });
}

ContentDownloadPage::~ContentDownloadPage()
{
}

void ContentDownloadPage::initUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 10, 20, 10);
    mainLayout->setSpacing(0);

    // 顶部搜索/筛选条：微透明玻璃态卡片
    QWidget *filterCard = new QWidget(this);
    filterCard->setObjectName("filterCard");
    QVBoxLayout *cardLayout = new QVBoxLayout(filterCard);
    cardLayout->setContentsMargins(14, 10, 14, 10);
    cardLayout->setSpacing(10);

    QHBoxLayout *searchLayout = new QHBoxLayout();
    searchLayout->setContentsMargins(0, 0, 0, 0);

    m_searchEdit = new QLineEdit();
    m_searchEdit->setObjectName("modSearchEdit");
    m_searchEdit->setPlaceholderText(tr(m_config.searchPlaceholder.toUtf8().constData()));
    m_searchEdit->setClearButtonEnabled(true);
    m_searchEdit->setFixedHeight(36);
    QColor themeColor(ThemeManager::instance()->currentThemeColor());
    m_searchEdit->addAction(IconHelper::loadColoredIcon(":/Images/Icons/search.svg", themeColor, 18), QLineEdit::LeadingPosition);
    searchLayout->addWidget(m_searchEdit);

    QPushButton *searchBtn = new QPushButton(tr("搜索"));
    searchBtn->setObjectName("modSearchBtn");
    searchBtn->setFixedHeight(36);
    searchBtn->setFixedWidth(80);
    searchLayout->addWidget(searchBtn);
    connect(searchBtn, &QPushButton::clicked, this, &ContentDownloadPage::onSearchTriggered);

    cardLayout->addLayout(searchLayout);

    // 联想词：一边打字一边在搜索框下面给候选（最近搜索 / 当前列表 / 名称表）
    setupSearchSuggestions();

    // 中文搜索提示：说明当前关键词被翻译成了哪个英文名
    m_searchHint = new QLabel(filterCard);
    m_searchHint->setObjectName("searchHintLabel");
    m_searchHint->setWordWrap(true);
    m_searchHint->hide();
    cardLayout->addWidget(m_searchHint);

    FlowLayout *filterLayout = new FlowLayout(nullptr, 0, 10, 8);

    auto createCombo = [this]() -> QComboBox* {
        QComboBox *combo = new QComboBox();
        combo->setFixedHeight(32);
        combo->setMinimumWidth(120);
        return combo;
    };

    QLabel *srcLabel = new QLabel(tr("下载源:"));
    srcLabel->setObjectName("filterLabel");
    m_sourceCombo = createCombo();
    m_sourceCombo->setObjectName("sourceCombo");
    if (m_config.mrProjectType.isEmpty()) {
        // 该分类只有 CurseForge 提供（例如世界存档），不放一个点了也查不到内容的 Modrinth 来源
        m_sourceCombo->addItem(tr("CurseForge"), CurseForge);
        srcLabel->hide();
        m_sourceCombo->hide();
    } else {
        m_sourceCombo->addItem(tr("全部来源"), AllSources);
        m_sourceCombo->addItem(tr("CurseForge"), CurseForge);
        m_sourceCombo->addItem(tr("Modrinth"), Modrinth);
        // 方块盒子论坛「资源分享」提供资源包 / 光影包 / 数据包（整合包与世界不在论坛发）
        if (m_contentType == ContentType::ResourcePack
            || m_contentType == ContentType::ShaderPack
            || m_contentType == ContentType::DataPack) {
            m_sourceCombo->addItem(tr("方块盒子"), BlockBox);
        }
    }
    filterLayout->addWidget(srcLabel);
    filterLayout->addWidget(m_sourceCombo);

    QLabel *instLabel = new QLabel(tr("下载实例:"));
    instLabel->setObjectName("filterLabel");
    m_instanceCombo = createCombo();
    m_instanceCombo->setObjectName("instanceCombo");
    filterLayout->addWidget(instLabel);
    filterLayout->addWidget(m_instanceCombo);

    m_versionFilterLabel = new QLabel(tr("版本筛选:"));
    m_versionFilterLabel->setObjectName("filterLabel");
    m_versionFilterCombo = createCombo();
    m_versionFilterCombo->setObjectName("filterCombo");
    m_versionFilterCombo->addItem(tr("全部版本"), QString());
    m_versionFilterLabel->hide();
    m_versionFilterCombo->hide();
    filterLayout->addWidget(m_versionFilterLabel);
    filterLayout->addWidget(m_versionFilterCombo);

    m_loaderFilterLabel = new QLabel(tr("加载器筛选:"));
    m_loaderFilterLabel->setObjectName("filterLabel");
    m_loaderFilterCombo = createCombo();
    m_loaderFilterCombo->setObjectName("filterCombo");
    m_loaderFilterCombo->addItem(tr("全部加载器"), QString());
    m_loaderFilterLabel->hide();
    m_loaderFilterCombo->hide();
    filterLayout->addWidget(m_loaderFilterLabel);
    filterLayout->addWidget(m_loaderFilterCombo);

    QLabel *sortLabel = new QLabel(tr("排序方式:"));
    sortLabel->setObjectName("filterLabel");
    m_sortCombo = createCombo();
    m_sortCombo->setObjectName("sortCombo");
    populateSortCombo(AllSources);
    filterLayout->addWidget(sortLabel);
    filterLayout->addWidget(m_sortCombo);

    // Java 版地图页：MinecraftMaps 入口（用方块盒子内置窗口浏览，下载直接进存档文件夹）
    m_minecraftMapsBtn = new QPushButton(tr("MinecraftMaps 地图站"));
    m_minecraftMapsBtn->setObjectName("minecraftMapsEntryBtn");
    m_minecraftMapsBtn->setFixedHeight(32);
    m_minecraftMapsBtn->setCursor(Qt::PointingHandCursor);
    m_minecraftMapsBtn->setToolTip(
        tr("在方块盒子内置窗口中打开 https://www.minecraftmaps.com/，"
           "网页里下载的地图会自动保存到当前存档文件夹，压缩包会自动解压成存档"));
    m_minecraftMapsBtn->setVisible(m_contentType == ContentType::World);
    filterLayout->addWidget(m_minecraftMapsBtn);
    connect(m_minecraftMapsBtn, &QPushButton::clicked,
            this, &ContentDownloadPage::openMinecraftMapsWindow);

    // 分类筛选按钮（居中弹窗，Modrinth / CurseForge 两栏）
    m_filterBtn = new QPushButton(tr("筛选"));
    m_filterBtn->setObjectName("contentFilterBtn");
    m_filterBtn->setFixedHeight(32);
    m_filterBtn->setCursor(Qt::PointingHandCursor);
    m_filterBtn->setToolTip(tr("按分类筛选在线资源（Modrinth / CurseForge）"));
    updateCategoryFilterButton();
    filterLayout->addWidget(m_filterBtn);
    connect(m_filterBtn, &QPushButton::clicked,
            this, &ContentDownloadPage::onCategoryFilterClicked);

    // 视图切换（列表式 / 瀑布流）
    m_viewSwitch = new ContentViewSwitch(this);
    m_viewSwitch->setViewMode(ContentViewSwitch::loadPersisted("content_download", ContentViewSwitch::Masonry));
    m_viewMode = static_cast<int>(m_viewSwitch->viewMode());
    filterLayout->addWidget(m_viewSwitch);

    cardLayout->addLayout(filterLayout);
    mainLayout->addWidget(filterCard);

    m_sortCombo->setEnabled(true);

    m_scrollArea = new QScrollArea();
    m_scrollArea->setObjectName("modScrollArea");
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);

    m_cardContainer = new QWidget();
    m_cardContainer->setObjectName("modCardContainer");
    if (m_viewMode == ContentViewSwitch::List) {
        m_cardGridLayout = new QGridLayout(m_cardContainer);
        m_cardGridLayout->setContentsMargins(14, 6, 14, 0);
        m_cardGridLayout->setSpacing(8);
    } else {
        m_cardFlowLayout = new MasonryLayout(m_cardContainer, 0, 10, 10);
        m_cardFlowLayout->setContentsMargins(14, 6, 14, 0);
    }

    m_scrollArea->setWidget(m_cardContainer);
    mainLayout->addWidget(m_scrollArea, 1);

    // 右下角悬浮翻译卡片（先于加载遮罩创建，遮罩始终盖在卡片之上）
    m_translateSwitch = new TranslateSwitchCard(this);
    connect(m_translateSwitch, &TranslateSwitchCard::modeChangeRequested,
            this, &ContentDownloadPage::onListTranslateModeChanged);

    m_translator = new CardListTranslator(this);
    connect(m_translator, &CardListTranslator::busyChanged,
            m_translateSwitch, &TranslateSwitchCard::setBusy);
    connect(m_translator, &CardListTranslator::finished,
            this, &ContentDownloadPage::applyListTranslation);
    connect(m_translator, &CardListTranslator::failed, this, [this](const QString &error) {
        if (m_translateSwitch) {
            m_translateSwitch->setBusy(false);
            m_translateSwitch->setChineseMode(false);
        }
        restoreListTranslation();
        NotificationManager::showError(this, tr("翻译失败：%1").arg(error));
    });

    m_loadingOverlay = new BlurLoadingOverlay(this);
    m_loadingOverlay->hide();

    m_paginationBar = new QWidget();
    m_paginationBar->setObjectName("modPaginationBar");
    QHBoxLayout *paginationLayout = new QHBoxLayout(m_paginationBar);
    paginationLayout->setContentsMargins(14, 8, 14, 8);
    paginationLayout->setSpacing(8);
    paginationLayout->addStretch();

    m_firstPageBtn = new QPushButton(tr("首页"));
    m_firstPageBtn->setObjectName("modPageBtn");
    m_firstPageBtn->setFixedHeight(32);
    m_firstPageBtn->setEnabled(false);
    paginationLayout->addWidget(m_firstPageBtn);

    m_prevPageBtn = new QPushButton(tr("上一页"));
    m_prevPageBtn->setObjectName("modPageBtn");
    m_prevPageBtn->setFixedHeight(32);
    m_prevPageBtn->setEnabled(false);
    paginationLayout->addWidget(m_prevPageBtn);

    m_pageLabel = new QLabel(tr("第 1 页"));
    m_pageLabel->setObjectName("modPageLabel");
    m_pageLabel->setFixedHeight(32);
    paginationLayout->addWidget(m_pageLabel);

    m_nextPageBtn = new QPushButton(tr("下一页"));
    m_nextPageBtn->setObjectName("modPageBtn");
    m_nextPageBtn->setFixedHeight(32);
    m_nextPageBtn->setEnabled(false);
    paginationLayout->addWidget(m_nextPageBtn);

    m_lastPageBtn = new QPushButton(tr("末页"));
    m_lastPageBtn->setObjectName("modPageBtn");
    m_lastPageBtn->setFixedHeight(32);
    m_lastPageBtn->setEnabled(false);
    paginationLayout->addWidget(m_lastPageBtn);

    paginationLayout->addStretch();
    m_paginationBar->hide();
    mainLayout->addWidget(m_paginationBar);
    connect(m_firstPageBtn, &QPushButton::clicked, this, &ContentDownloadPage::onFirstPage);
    connect(m_prevPageBtn, &QPushButton::clicked, this, &ContentDownloadPage::onPrevPage);
    connect(m_nextPageBtn, &QPushButton::clicked, this, &ContentDownloadPage::onNextPage);
    connect(m_lastPageBtn, &QPushButton::clicked, this, &ContentDownloadPage::onLastPage);
}

void ContentDownloadPage::initAPI()
{
    m_curseforgeAPI = new CurseForgeAPI(this);
    QString apiKey = SettingsManager::instance()->property("curseforge_api_key").toString();
    if (!apiKey.isEmpty())
        m_curseforgeAPI->setApiKey(apiKey);

    m_modrinthAPI = new ModrinthAPI(this);
    m_mcmodAPI = new MCModAPI(this);
    m_queryResolver = new SearchQueryResolver(this);

    applyMCIMSetting();
}

void ContentDownloadPage::applyMCIMSetting()
{
    QVariant mcimVal = SettingsManager::instance()->property("use_mcim");
    bool useMcim = mcimVal.isValid() ? mcimVal.toBool() : true;
    m_curseforgeAPI->setBaseUrl(useMcim ? QString(MCIM_BASE) + "/curseforge" : CF_BASE);
    m_modrinthAPI->setBaseUrl(useMcim ? QString(MCIM_BASE) + "/modrinth" : MODRINTH_BASE);
}

void ContentDownloadPage::setupConnections()
{
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &ContentDownloadPage::onSearchTriggered);
    connect(m_sourceCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ContentDownloadPage::onSourceChanged);
    connect(m_instanceCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ContentDownloadPage::onInstanceChanged);
    connect(m_versionFilterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ContentDownloadPage::onVersionFilterChanged);
    connect(m_loaderFilterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ContentDownloadPage::onLoaderFilterChanged);
    connect(m_sortCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ContentDownloadPage::onSortChanged);

    connect(m_viewSwitch, &ContentViewSwitch::viewModeChanged,
            this, &ContentDownloadPage::onViewModeChanged);

    connect(m_curseforgeAPI, &CurseForgeAPI::searchCompleted, this, &ContentDownloadPage::onSearchCompleted);
    connect(m_curseforgeAPI, &CurseForgeAPI::searchFailed, this, &ContentDownloadPage::onSearchFailed);
    connect(m_curseforgeAPI, &CurseForgeAPI::categoriesLoaded, this, &ContentDownloadPage::onCategoriesLoaded);
    connect(m_curseforgeAPI, &CurseForgeAPI::categoriesFailed, this, &ContentDownloadPage::onCategoriesFailed);

    connect(m_modrinthAPI, &ModrinthAPI::searchCompleted, this, &ContentDownloadPage::onSearchCompleted);
    connect(m_modrinthAPI, &ModrinthAPI::searchFailed, this, &ContentDownloadPage::onSearchFailed);
    connect(m_modrinthAPI, &ModrinthAPI::categoriesLoaded, this, &ContentDownloadPage::onCategoriesLoaded);
    connect(m_modrinthAPI, &ModrinthAPI::categoriesFailed, this, &ContentDownloadPage::onCategoriesFailed);
    connect(HorizonModsService::instance(), &HorizonModsService::searchFinished, this,
            &ContentDownloadPage::onRustSearchFinished);

    connect(m_mcmodAPI, &MCModAPI::nameResolved, this, &ContentDownloadPage::onChineseNameResolved);
    connect(m_queryResolver, &SearchQueryResolver::resolved,
            this, &ContentDownloadPage::onQueryResolved);
}

void ContentDownloadPage::setRustMode(bool rust)
{
    if (m_rustMode == rust)
        return;
    m_rustMode = rust;
    if (!rust)
        return;
    if (m_minecraftMapsBtn)
        m_minecraftMapsBtn->hide();

    // Rust 版：来源以 Horizon 官方注册表为主；资源包另外还能查 Modrinth，
    // 部分类型可以切到方块盒子论坛的资源分享。
    // 手机端没有官方启动器，Modrinth 源先不提供，Horizon 注册表则直接读官方索引
    const bool modrinthAvailable = !HorizonAndroidApp::isAndroidRuntime()
                                   && (m_contentType == ContentType::ResourcePack);
    // 论坛只有 模组 / 资源包 / 光影包 / 数据包，整合包没有对应资源帖
    const bool forumAvailable = (m_contentType != ContentType::Modpack
                                 && m_contentType != ContentType::World);
    if (m_sourceCombo) {
        QSignalBlocker blocker(m_sourceCombo);
        m_sourceCombo->clear();
        m_sourceCombo->addItem(QStringLiteral("Horizon"), int(Horizon));
        if (modrinthAvailable)
            m_sourceCombo->addItem(QStringLiteral("Modrinth"), int(Modrinth));
        if (forumAvailable)
            m_sourceCombo->addItem(tr("方块盒子"), int(BlockBox));
        m_sourceCombo->setEnabled(m_sourceCombo->count() > 1);
        m_sourceCombo->setCurrentIndex(0);
    }
    m_currentSource = Horizon;
    if (m_sortCombo)
        m_sortCombo->hide();
    if (m_versionFilterCombo)
        m_versionFilterCombo->hide();
    if (m_loaderFilterCombo)
        m_loaderFilterCombo->hide();
    if (m_versionFilterLabel)
        m_versionFilterLabel->hide();
    if (m_loaderFilterLabel)
        m_loaderFilterLabel->hide();
    if (m_filterBtn)
        m_filterBtn->hide();
    if (m_paginationBar)
        m_paginationBar->hide();

    if (m_searchEdit) {
        QStringList where;
        where << tr("Horizon 注册表");
        if (modrinthAvailable)
            where << QStringLiteral("Modrinth");
        if (forumAvailable)
            where << tr("方块盒子");
        m_searchEdit->setPlaceholderText(
            HorizonAndroidApp::isAndroidRuntime()
                ? tr("搜索%1（Horizon 资源点开后在内置窗口里查看）")
                      .arg(where.join(QStringLiteral(" / ")))
                : tr("搜索%1（由 Horizon 或方块盒子负责下载）")
                      .arg(where.join(QStringLiteral(" / "))));
    }
}

void ContentDownloadPage::setRustInstanceId(const QString &id)
{
    m_rustInstanceId = id;
    if (!m_rustMode || !m_instanceCombo)
        return;
    for (int i = 0; i < m_instanceCombo->count(); ++i) {
        if (m_instanceCombo->itemData(i).toString() == id) {
            QSignalBlocker blocker(m_instanceCombo);
            m_instanceCombo->setCurrentIndex(i);
            break;
        }
    }
}

void ContentDownloadPage::setCurrentInstancePath(const QString &path)
{
    m_currentInstancePath = path;
}

QString ContentDownloadPage::currentSavesFolder() const
{
    QString instancePath;
    if (m_instanceCombo) {
        const QVariant data = m_instanceCombo->currentData();
        if (data.toInt() >= 0 && !data.toString().isEmpty())
            instancePath = data.toString();
    }
    if (instancePath.isEmpty())
        instancePath = m_currentInstancePath;
    if (instancePath.isEmpty())
        return QString();
    return QDir(instancePath).filePath(QStringLiteral("saves"));
}

void ContentDownloadPage::openMinecraftMapsWindow()
{
    const QUrl siteUrl(QStringLiteral("https://www.minecraftmaps.com/"));
    const QString savesFolder = currentSavesFolder();
    if (savesFolder.isEmpty()) {
        NotificationManager::showInfo(
            this, tr("请先选择下载实例，地图会自动保存到该实例的存档文件夹"));
        return;
    }
    if (!WebPageWindow::isSupported()) {
        NotificationManager::showInfo(this, tr("当前平台暂不支持内置窗口，已用默认浏览器打开"));
        QDesktopServices::openUrl(siteUrl);
        return;
    }
    if (!QDir().mkpath(savesFolder)) {
        NotificationManager::showError(this, tr("无法创建存档文件夹：%1").arg(savesFolder));
        return;
    }

    if (!m_minecraftMapsWindow) {
        m_minecraftMapsWindow = new WebPageWindow(this);
        connect(m_minecraftMapsWindow, &WebPageWindow::failed, this, [this](const QString &) {
            QUrl fallback = QUrl(QStringLiteral("https://www.minecraftmaps.com/"));
            if (m_minecraftMapsWindow && m_minecraftMapsWindow->currentUrl().isValid())
                fallback = m_minecraftMapsWindow->currentUrl();
            NotificationManager::showInfo(this, tr("内置窗口打不开，已用默认浏览器打开"));
            QDesktopServices::openUrl(fallback);
        });
        connect(m_minecraftMapsWindow, &WebPageWindow::fileDownloadFinished, this,
                &ContentDownloadPage::handleMinecraftMapsDownload);
    }

    const QStringList siteHosts = QStringList() << QStringLiteral("minecraftmaps.com");
    m_minecraftMapsWindow->setDownloadDirectory(savesFolder, siteHosts);
    if (!m_minecraftMapsWindow->open(siteUrl, tr("MinecraftMaps 地图站"), this, siteHosts)) {
        NotificationManager::showInfo(this, tr("内置窗口打不开，已用默认浏览器打开"));
        QDesktopServices::openUrl(siteUrl);
        return;
    }
    m_minecraftMapsWindow->setDownloadStatus(
        tr("网页里的下载会自动保存到当前存档文件夹：%1；压缩包会自动解压成存档")
            .arg(QDir::toNativeSeparators(savesFolder)),
        false);
}

void ContentDownloadPage::handleMinecraftMapsDownload(const QUrl &, const QString &,
                                                      const QString &filePath, bool success)
{
    if (!success || filePath.isEmpty())
        return;

    const DownloadedArchiveKind kind = downloadedArchiveKind(filePath);
    if (kind == DownloadedArchiveKind::None)
        return;

    const QString archivePath = QFileInfo(filePath).absoluteFilePath();
    const auto showStatus = [this](const QString &text, bool busy) {
        if (m_minecraftMapsWindow && m_minecraftMapsWindow->isOpen()) {
            m_minecraftMapsWindow->setDownloadStatus(text, busy);
            return false;
        }
        return true;
    };

    if (kind == DownloadedArchiveKind::Unsupported) {
        const QString text =
            tr("压缩包已保存在存档文件夹，这种格式暂不支持自动解压，请手动处理：%1")
                .arg(QFileInfo(archivePath).fileName());
        if (showStatus(text, false))
            NotificationManager::showInfo(this, text);
        return;
    }

    showStatus(tr("正在解压压缩包：%1").arg(QFileInfo(archivePath).fileName()), true);
    auto *watcher = new QFutureWatcher<ArchiveInstallResult>(this);
    connect(watcher, &QFutureWatcher<ArchiveInstallResult>::finished, this,
            [this, watcher]() {
        const ArchiveInstallResult result = watcher->result();
        watcher->deleteLater();
        const QString text =
            result.ok
                ? tr("已解压到存档文件夹：%1").arg(result.worlds.join(QStringLiteral("、")))
                : (result.error.isEmpty()
                       ? tr("解压失败，压缩包已保留在存档文件夹")
                       : tr("解压失败，压缩包已保留：%1").arg(result.error));
        const bool windowOpen = m_minecraftMapsWindow && m_minecraftMapsWindow->isOpen();
        if (windowOpen) {
            m_minecraftMapsWindow->setDownloadStatus(text, false);
        } else if (result.ok) {
            NotificationManager::showSuccess(this, text);
        } else {
            NotificationManager::showError(this, text);
        }
    });
    const QString savesFolder = QFileInfo(archivePath).absolutePath();
    watcher->setFuture(QtConcurrent::run([archivePath, savesFolder]() {
        return installDownloadedArchive(archivePath, savesFolder);
    }));
}

void ContentDownloadPage::loadInstances()
{
    m_instanceCombo->blockSignals(true);
    m_instanceCombo->clear();
    m_instanceDataMap.clear();

    if (m_rustMode) {
        HorizonInstanceManager *manager = HorizonInstanceManager::instance();
        const QString active = m_rustInstanceId.isEmpty() ? manager->activeInstanceId()
                                                         : m_rustInstanceId;
        int select = 0;
        for (const HorizonInstance &instance : manager->instances()) {
            const QString label = instance.tag.isEmpty()
                                      ? instance.name
                                      : tr("%1（%2）").arg(instance.name, instance.tag);
            m_instanceCombo->addItem(label, instance.id);
            if (instance.id == active)
                select = m_instanceCombo->count() - 1;
        }
        m_instanceCombo->setCurrentIndex(select);
        if (m_instanceCombo->count() > 0)
            m_rustInstanceId = m_instanceCombo->currentData().toString();
        m_instanceCombo->blockSignals(false);
        setFilterCombosVisible(false);
        return;
    }

    m_instanceCombo->addItem(tr("任意"), InstanceAny);
    m_instanceCombo->addItem(tr("自定义"), InstanceCustom);

    QList<InstanceFolderInfo> folders = SettingsManager::instance()->getInstanceFolders();
    for (const InstanceFolderInfo &folder : folders) {
        QDir versionsDir(folder.path + "/versions");
        if (!versionsDir.exists())
            continue;

        QDirIterator it(versionsDir.path(), QDir::Dirs | QDir::NoDotAndDotDot, QDirIterator::NoIteratorFlags);
        while (it.hasNext()) {
            QString instancePath = it.next();
            QFileInfo instanceInfo(instancePath);
            QString instanceName = instanceInfo.fileName();

            if (instanceName.startsWith("."))
                continue;

            QFile versionJsonFile(instancePath + "/" + instanceName + ".json");
            if (!versionJsonFile.exists())
                continue;

            ContentInstanceFilterData data;
            data.instanceName = instanceName;
            data.gameVersion = instanceName;
            data.loaderType = QString();

            if (versionJsonFile.open(QIODevice::ReadOnly)) {
                QByteArray jsonData = versionJsonFile.readAll();
                QJsonParseError parseError;
                QJsonDocument jsonDoc = QJsonDocument::fromJson(jsonData, &parseError);
                if (parseError.error == QJsonParseError::NoError) {
                    QJsonObject rootObj = jsonDoc.object();

                    if (rootObj.contains("inheritsFrom"))
                        data.gameVersion = rootObj["inheritsFrom"].toString();
                    else if (rootObj.contains("clientVersion"))
                        data.gameVersion = rootObj["clientVersion"].toString();
                    else if (rootObj.contains("id"))
                        data.gameVersion = rootObj["id"].toString();

                    // Detect loader from JSON keys, values, and instance name
                    auto detectLoader = [](const QString &text) -> QString {
                        QString lower = text.toLower();
                        if (lower.contains("fabric")) return "Fabric";
                        if (lower.contains("forge")) return "Forge";
                        if (lower.contains("quilt")) return "Quilt";
                        if (lower.contains("neoforge")) return "NeoForge";
                        return QString();
                    };
                    // Scan all top-level keys
                    for (auto it = rootObj.constBegin(); it != rootObj.constEnd(); ++it) {
                        data.loaderType = detectLoader(it.key());
                        if (!data.loaderType.isEmpty()) break;
                        QJsonValue val = it.value();
                        if (val.isString()) {
                            data.loaderType = detectLoader(val.toString());
                            if (!data.loaderType.isEmpty()) break;
                        }
                    }
                    // Check common value fields
                    if (data.loaderType.isEmpty()) {
                        data.loaderType = detectLoader(rootObj["inheritsFrom"].toString());
                    }
                    if (data.loaderType.isEmpty()) {
                        data.loaderType = detectLoader(rootObj["id"].toString());
                    }
                }
                versionJsonFile.close();
            }

            // Fallback: detect loader from instance folder name or game version
            if (data.loaderType.isEmpty()) {
                QString check = instanceName + " " + data.gameVersion;
                QString lower = check.toLower();
                if (lower.contains("neoforge")) data.loaderType = "NeoForge";
                else if (lower.contains("forge")) data.loaderType = "Forge";
                else if (lower.contains("fabric")) data.loaderType = "Fabric";
                else if (lower.contains("quilt")) data.loaderType = "Quilt";
            }

            // 模组实例筛选只收能装模组的实例：没有 Forge/Fabric 等加载器的原版实例，
            // 模组装进去也不会生效，不放进「下载实例」下拉（资源包/光影包等无此限制）。
            if (m_contentType == ContentType::Mod && data.loaderType.isEmpty())
                continue;

            m_instanceDataMap.insert(instancePath, data);
            m_instanceCombo->addItem(instanceName, instancePath);
        }
    }

    int selectIndex = 0;
    if (!m_currentInstancePath.isEmpty()) {
        for (int i = 0; i < m_instanceCombo->count(); ++i) {
            if (m_instanceCombo->itemData(i).toString() == m_currentInstancePath) {
                selectIndex = i;
                break;
            }
        }
    }
    m_instanceCombo->setCurrentIndex(selectIndex);
    m_instanceCombo->blockSignals(false);

    setFilterCombosVisible(false);
    populateVersionLoaderFilter();
}

void ContentDownloadPage::populateVersionLoaderFilter()
{
    m_versionFilterCombo->blockSignals(true);
    m_loaderFilterCombo->blockSignals(true);

    QString currentVersion = m_versionFilterCombo->currentData().toString();
    QString currentLoader = m_loaderFilterCombo->currentData().toString();

    m_versionFilterCombo->clear();
    m_loaderFilterCombo->clear();
    m_versionFilterCombo->addItem(tr("全部版本"), QString());
    m_loaderFilterCombo->addItem(tr("全部加载器"), QString());

    QSet<QString> versions;
    QSet<QString> loaders;
    for (auto it = m_instanceDataMap.constBegin(); it != m_instanceDataMap.constEnd(); ++it) {
        if (!it.value().gameVersion.isEmpty())
            versions.insert(it.value().gameVersion);
        if (!it.value().loaderType.isEmpty())
            loaders.insert(it.value().loaderType);
    }

    for (const QString &v : versions)
        m_versionFilterCombo->addItem(v, v);
    for (const QString &l : loaders)
        m_loaderFilterCombo->addItem(l, l);

    int vIdx = m_versionFilterCombo->findData(currentVersion);
    if (vIdx >= 0)
        m_versionFilterCombo->setCurrentIndex(vIdx);
    int lIdx = m_loaderFilterCombo->findData(currentLoader);
    if (lIdx >= 0)
        m_loaderFilterCombo->setCurrentIndex(lIdx);

    m_versionFilterCombo->blockSignals(false);
    m_loaderFilterCombo->blockSignals(false);
}

void ContentDownloadPage::setFilterCombosVisible(bool visible)
{
    m_versionFilterLabel->setVisible(visible);
    m_versionFilterCombo->setVisible(visible);
    m_loaderFilterLabel->setVisible(visible);
    m_loaderFilterCombo->setVisible(visible);
}

QString ContentDownloadPage::selectedGameVersion() const
{
    int idx = m_instanceCombo->currentIndex();
    QVariant data = m_instanceCombo->itemData(idx);
    int typeVal = data.toInt();

    if (typeVal == InstanceCustom) {
        return m_versionFilterCombo->currentData().toString();
    } else if (typeVal >= 0) {
        QString instancePath = data.toString();
        if (m_instanceDataMap.contains(instancePath))
            return m_instanceDataMap[instancePath].gameVersion;
    }
    return QString();
}

QString ContentDownloadPage::selectedLoader() const
{
    int idx = m_instanceCombo->currentIndex();
    QVariant data = m_instanceCombo->itemData(idx);
    int typeVal = data.toInt();

    if (typeVal == InstanceCustom) {
        return m_loaderFilterCombo->currentData().toString();
    } else if (typeVal >= 0) {
        QString instancePath = data.toString();
        if (m_instanceDataMap.contains(instancePath))
            return m_instanceDataMap[instancePath].loaderType;
    }
    return QString();
}

void ContentDownloadPage::refreshCurrentSource()
{
    // Rust 版的来源由 searchRust / searchBlockBox 各自处理，不走分类接口
    if (m_rustMode)
        return;

    m_currentSource = m_sourceCombo->currentData().toInt();

    if (m_currentSource == BlockBox) {
        if (m_currentQuery.isEmpty() && m_allMods.isEmpty()) {
            m_currentPage = 0;
            performSearch(false);
        }
        return;
    }

    if (m_categoriesCache.contains(m_currentSource)) {
        // 缓存命中：仅保留「列表为空时自动补一次加载」的原有副作用，
        // 不再借道 onCategoriesLoaded（该方法现按发送方归类缓存）
        if (m_currentQuery.isEmpty() && m_allMods.isEmpty()) {
            m_currentPage = 0;
            performSearch(false);
        }
        return;
    }

    if (m_currentSource == CurseForge) {
        // 分类按 classId 返回，先对齐当前内容类型再请求
        m_curseforgeAPI->setClassId(m_config.cfClassId);
        m_curseforgeAPI->getCategories();
    } else {
        m_modrinthAPI->getCategories();
    }
}

void ContentDownloadPage::onSearchTriggered()
{
    m_currentQuery = m_searchEdit->text().trimmed();
    if (m_suggest)
        m_suggest->dismiss();
    if (!m_currentQuery.isEmpty())
        rememberSearchKeyword(m_currentQuery);
    m_currentPage = 0;
    m_allMods.clear();
    performSearch(false);
}

QString ContentDownloadPage::recentKeywordsKey() const
{
    // 每种内容类型各自记一份：模组页的最近搜索不该跑到光影包页去
    return QStringLiteral("content/searchRecent/") + categoryKeyForContent(m_contentType);
}

void ContentDownloadPage::rememberSearchKeyword(const QString &keyword)
{
    m_recentSearches = SearchSuggest::rememberKeyword(recentKeywordsKey(), keyword, 8);
}

void ContentDownloadPage::setupSearchSuggestions()
{
    if (!m_searchEdit || m_suggest)
        return;

    m_suggest = new SearchSuggestPopup(this);
    m_suggest->attachTo(m_searchEdit);
    connect(m_suggest, &SearchSuggestPopup::entryActivated, this, [this](const QString &text) {
        if (!m_searchEdit)
            return;
        m_searchEdit->setText(text);
        m_searchEdit->setFocus();
        onSearchTriggered();
    });
    // 点到搜索框（还没输入）时给「历史搜索 + 猜你想搜」
    connect(m_suggest, &SearchSuggestPopup::suggestionRequested, this,
            &ContentDownloadPage::refreshSearchSuggestions);

    m_suggestTimer = new QTimer(this);
    m_suggestTimer->setSingleShot(true);
    m_suggestTimer->setInterval(90);
    connect(m_suggestTimer, &QTimer::timeout, this, &ContentDownloadPage::refreshSearchSuggestions);
    connect(m_searchEdit, &QLineEdit::textEdited, this, [this](const QString &) {
        if (m_suggestTimer)
            m_suggestTimer->start();
    });

    // 输入框按键要先过联想词：↑↓ 选、回车 / Esc 由弹窗决定是否消费
    m_searchEdit->installEventFilter(this);
}

void ContentDownloadPage::refreshSearchSuggestions()
{
    if (!m_suggest || !m_searchEdit)
        return;

    const QString text = m_searchEdit->text().trimmed();
    if (!m_searchEdit->hasFocus()) {
        m_suggest->dismiss();
        return;
    }

    m_recentSearches = SearchSuggest::recentKeywords(recentKeywordsKey(), 8);

    // 还没输入：只展示历史搜索和猜你想搜，不因为空输入把弹窗关掉
    if (text.isEmpty()) {
        const QVector<SearchSuggestEntry> idle =
            SearchSuggest::buildIdleContentEntries(m_recentSearches,
                                                   categoryKeyForContent(m_contentType), 10);
        m_suggest->showEntries(idle, QString());
        return;
    }

    QStringList loadedTitles;
    loadedTitles.reserve(m_cardInfos.size());
    for (const ModInfo &info : m_cardInfos) {
        const QString title = info.chineseName.isEmpty() ? info.name : info.chineseName;
        if (!title.isEmpty())
            loadedTitles.append(title);
    }

    const QVector<SearchSuggestEntry> entries = SearchSuggest::buildContentEntries(
        text, m_recentSearches, loadedTitles, m_queryResolver, 8);
    m_suggest->showEntries(entries, text);
}

void ContentDownloadPage::setSearchText(const QString &text)
{
    if (text.isEmpty())
        return;
    m_searchEdit->setText(text);
    onSearchTriggered();
}

void ContentDownloadPage::onSourceChanged(int index)
{
    Q_UNUSED(index);
    m_currentSource = m_sourceCombo->currentData().toInt();

    // Rust 版：Horizon 注册表 / Modrinth（仅资源包）与方块盒子两种，切源就重新搜一次
    if (m_rustMode) {
        m_currentPage = 0;
        m_allMods.clear();
        m_cardInfos.clear();
        clearCards();
        if (m_searchHint)
            m_searchHint->hide();
        if (m_currentSource == BlockBox) {
            m_isLoading = true;
            showLoading(true);
            m_paginationBar->hide();
            searchBlockBox(m_currentQuery);
        } else {
            searchRust(m_currentQuery);
        }
        return;
    }

    m_pendingCount = 0;
    m_isLoading = false;

    populateSortCombo(m_currentSource);

    // 分类筛选弹窗只有 CurseForge / Modrinth 两栏，方块盒子源不显示
    if (m_filterBtn)
        m_filterBtn->setVisible(m_currentSource != BlockBox);

    if (m_currentSource != AllSources) {
        refreshCurrentSource();
    }

    // 无论有无搜索词都重新加载，避免切换下载源后残留上一来源的旧列表
    m_currentPage = 0;
    m_allMods.clear();
    performSearch(false);
}

void ContentDownloadPage::onInstanceChanged(int index)
{
    QVariant data = m_instanceCombo->itemData(index);
    if (m_rustMode) {
        m_rustInstanceId = data.toString();
        return;
    }
    int typeVal = data.toInt();

    if (typeVal == InstanceCustom) {
        setFilterCombosVisible(true);
    } else {
        setFilterCombosVisible(false);
    }

    if (typeVal >= 0)
        emit instanceSelectionChanged(data.toString());

    m_currentPage = 0;
    m_allMods.clear();
    performSearch(false);
}

void ContentDownloadPage::onVersionFilterChanged(int)
{
    int idx = m_instanceCombo->currentIndex();
    if (m_instanceCombo->itemData(idx).toInt() == InstanceCustom) {
        m_currentPage = 0;
        m_allMods.clear();
        performSearch(false);
    }
}

void ContentDownloadPage::onLoaderFilterChanged(int)
{
    int idx = m_instanceCombo->currentIndex();
    if (m_instanceCombo->itemData(idx).toInt() == InstanceCustom) {
        m_currentPage = 0;
        m_allMods.clear();
        performSearch(false);
    }
}

void ContentDownloadPage::onSortChanged(int index)
{
    Q_UNUSED(index);
    // 方块盒子源没有「初始热门列表」的说法，换排序就该重新拉一页
    if (!m_currentQuery.isEmpty() || m_currentSource == BlockBox) {
        m_currentPage = 0;
        m_allMods.clear();
        performSearch(false);
    }
}

void ContentDownloadPage::onFirstPage()
{
    if (!m_isLoading && m_currentPage > 0) {
        m_currentPage = 0;
        m_allMods.clear();
        if (m_pageCache.contains(m_currentPage)) {
            for (const ModInfo &info : m_pageCache[m_currentPage])
                addCard(info);
            m_isLoading = false;
            showLoading(false);
            placeCards();
            updatePaginationControls();
            m_loadingOverlay->clearError();
        } else {
            performSearch(false);
        }
    }
}

void ContentDownloadPage::onPrevPage()
{
    if (!m_isLoading && m_currentPage > 0) {
        m_currentPage--;
        m_allMods.clear();
        if (m_pageCache.contains(m_currentPage)) {
            for (const ModInfo &info : m_pageCache[m_currentPage])
                addCard(info);
            m_isLoading = false;
            showLoading(false);
            placeCards();
            updatePaginationControls();
            m_loadingOverlay->clearError();
        } else {
            performSearch(false);
        }
    }
}

void ContentDownloadPage::onNextPage()
{
    if (!m_isLoading && m_hasMore) {
        m_currentPage++;
        m_allMods.clear();
        if (m_pageCache.contains(m_currentPage)) {
            for (const ModInfo &info : m_pageCache[m_currentPage])
                addCard(info);
            m_isLoading = false;
            showLoading(false);
            placeCards();
            updatePaginationControls();
            m_loadingOverlay->clearError();
        } else {
            performSearch(false);
        }
    }
}

void ContentDownloadPage::onLastPage()
{
    if (!m_isLoading && m_hasMore && m_totalHits > 0 && m_currentSource != AllSources) {
        int pageSize = 20;
        int lastPage = qMax(0, (m_totalHits + pageSize - 1) / pageSize - 1);
        if (m_currentPage != lastPage) {
            m_currentPage = lastPage;
            m_allMods.clear();
            if (m_pageCache.contains(m_currentPage)) {
                for (const ModInfo &info : m_pageCache[m_currentPage])
                    addCard(info);
                m_isLoading = false;
                showLoading(false);
                placeCards();
                updatePaginationControls();
                m_loadingOverlay->clearError();
            } else {
                performSearch(false);
            }
        }
    }
}

void ContentDownloadPage::loadInitialMods()
{
    m_initialLoadRequested = true;
    if (m_rustMode) {
        m_currentQuery.clear();
        m_currentPage = 0;
        m_allMods.clear();
        m_cardInfos.clear();
        clearCards();
        m_currentSource = m_sourceCombo ? m_sourceCombo->currentData().toInt() : int(Horizon);
        if (m_currentSource == BlockBox)
            performSearch(false);
        else
            searchRust(QString());
        return;
    }
    applyMCIMSetting();
    m_currentQuery.clear();
    m_effectiveQuery.clear();
    m_currentPage = 0;
    m_allMods.clear();
    clearCards();
    m_isLoading = false;

    // 优先从磁盘缓存加载第一页列表（资源>整合包/资源包等）
    m_currentSource = m_sourceCombo->currentData().toInt();
    const QString cacheKey = ContentListCache::makeKey(
        m_contentType, m_currentSource,
        selectedGameVersion(), selectedLoader(),
        m_sortCombo->currentData().toString(), categoryFilterCacheKey(), 0);
    ModSearchResult cached;
    if (ContentListCache::instance()->load(cacheKey, cached) && !cached.mods.isEmpty()) {
        m_hasMore = cached.hasMore;
        m_totalHits = cached.totalHits;
        m_pageCache[0] = cached.mods;
        m_allMods = cached.mods;
        for (const ModInfo &info : cached.mods)
            addCard(info);
        m_isLoading = false;
        showLoading(false);
        placeCards();
        updatePaginationControls();
        m_loadingOverlay->clearError();
        return;
    }

    if (m_currentSource == AllSources) {
        performSearch(false);
    } else {
        refreshCurrentSource();
    }
}

void ContentDownloadPage::performSearch(bool append)
{
    if (m_isLoading) return;
    if (m_rustMode) {
        // Rust 版：Horizon 注册表 / Modrinth 走 Horizon 官方 CLI，方块盒子走论坛资源接口
        m_currentSource = m_sourceCombo->currentData().toInt();
        if (!append) {
            clearCards();
            m_allMods.clear();
            m_cardInfos.clear();
            m_totalHits = 0;
            m_hasMore = false;
        }
        if (m_searchHint)
            m_searchHint->hide();
        if (m_currentSource == BlockBox) {
            m_isLoading = true;
            showLoading(true);
            m_paginationBar->hide();
            searchBlockBox(m_currentQuery);
        } else {
            searchRust(m_currentQuery);
        }
        return;
    }
    if (!append) {
        clearCards();
        m_allMods.clear();
        m_bufferedMrResults.clear();
        m_bufferedCfResults.clear();
        m_totalHits = 0;
        m_hasMore = false;
        m_pageCache.clear();
    }
    showLoading(true);
    m_isLoading = true;
    m_paginationBar->hide();

    if (m_searchHint)
        m_searchHint->hide();

    // 方块盒子论坛的资源本来就是中文，不需要先解析成英文名
    if (m_currentSource == BlockBox)
    {
        issueSearchRequests(m_currentQuery);
        return;
    }

    // 中文关键词先解析成下载源能识别的英文名，解析完成后再发请求
    const quint64 token = ++m_queryToken;
    m_queryResolver->resolve(token, m_currentQuery, categoryKeyForContent(m_contentType));
}

void ContentDownloadPage::onQueryResolved(quint64 requestId, const QString &original,
                                          const QString &keyword, const QString &matchedName)
{
    if (requestId != m_queryToken)
        return;

    if (m_searchHint) {
        if (original.isEmpty()) {
            m_searchHint->hide();
        } else if (keyword.isEmpty()) {
            m_searchHint->setText(tr("「%1」是分类词，已为你浏览全部内容").arg(original));
            m_searchHint->show();
        } else if (keyword.compare(original, Qt::CaseInsensitive) != 0) {
            m_searchHint->setText(tr("已按中文名「%1」搜索：%2")
                                      .arg(matchedName.isEmpty() ? original : matchedName, keyword));
            m_searchHint->show();
        } else if (SearchQueryResolver::containsChinese(original)) {
            m_searchHint->setText(tr("没找到「%1」对应的英文名，已按原关键词搜索").arg(original));
            m_searchHint->show();
        } else {
            m_searchHint->hide();
        }
    }

    issueSearchRequests(keyword);
}

void ContentDownloadPage::issueSearchRequests(const QString &keyword)
{
    m_effectiveQuery = keyword;

    m_currentSource = m_sourceCombo->currentData().toInt();

    if (m_currentSource == BlockBox) {
        searchBlockBox(keyword);
        return;
    }

    // Modrinth 没有世界存档这种项目类型：这类分类只查 CurseForge，
    // 否则 Modrinth 会按 "mod" 返回一堆模组，被当成存档列出来
    const bool modrinthSupported = !m_config.mrProjectType.isEmpty();
    if (!modrinthSupported)
        m_currentSource = CurseForge;

    const bool allSources = (m_currentSource == AllSources);
    const bool useCurseForge = allSources || m_currentSource == CurseForge;
    const bool useModrinth = modrinthSupported && (allSources || m_currentSource == Modrinth);

    QString gameVersion = selectedGameVersion();

    QString cfSort = m_sortCombo->currentData().toString();
    QString mrSort = m_sortCombo->currentData().toString();

    if (allSources) {
        QString universalSort = m_sortCombo->currentData().toString();

        QMap<QString, QString> cfSortMap;
        cfSortMap["relevance"]      = "popularity";
        cfSortMap["popularity"]     = "popularity";
        cfSortMap["name"]           = "name";
        cfSortMap["last_updated"]   = "last_updated";
        cfSortMap["total_downloads"] = "total_downloads";
        cfSortMap["date_created"]   = "date_created";
        cfSortMap["author"]         = "author";

        QMap<QString, QString> modrinthSortMap;
        modrinthSortMap["relevance"]       = "relevance";
        modrinthSortMap["popularity"]      = "popularity";
        modrinthSortMap["name"]            = "name";
        modrinthSortMap["last_updated"]    = "last_updated";
        modrinthSortMap["total_downloads"] = "popularity";
        modrinthSortMap["date_created"]    = "date_created";
        modrinthSortMap["author"]          = "name";

        cfSort = cfSortMap.value(universalSort, "popularity");
        mrSort = modrinthSortMap.value(universalSort, "relevance");
    }

    m_pendingCount = (useCurseForge ? 1 : 0) + (useModrinth ? 1 : 0);
    if (m_pendingCount == 0)
        m_pendingCount = 1; // 兜底：不至于让页面永远停在加载中

    if (useCurseForge) {
        m_curseforgeAPI->setClassId(m_config.cfClassId);
        m_curseforgeAPI->searchMods(keyword, gameVersion, m_filterCfCategoryId,
                                     m_currentPage, 20, cfSort);
    }
    if (useModrinth) {
        m_modrinthAPI->setProjectType(m_config.mrProjectType);
        m_modrinthAPI->searchMods(keyword, gameVersion, m_filterMrCategoryId,
                                   m_currentPage, 20, mrSort);
    }
}

void ContentDownloadPage::searchBlockBox(const QString &keyword)
{
    QString forumSort = m_sortCombo->currentData().toString();
    if (forumSort == QLatin1String("popularity") || forumSort == QLatin1String("total_downloads"))
        forumSort = QStringLiteral("downloads");
    else if (forumSort == QLatin1String("last_updated"))
        forumSort = QStringLiteral("updated");
    else if (forumSort == QLatin1String("author") || forumSort == QLatin1String("name"))
        forumSort = QStringLiteral("name");
    else
        forumSort = QStringLiteral("latest");

    const QString kind = m_config.mrProjectType;   // datapack / resourcepack / shader / mod
    const int page = m_currentPage + 1;
    // Rust 版不显示分页控件：一次多拉一点，够一屏滚动
    const int perPage = m_rustMode ? 60 : 20;
    ForumContentService::instance()->searchForumResources(
        keyword, kind, selectedGameVersion(), selectedLoader(),
        forumSort, page, perPage,
        [this](const QVector<ForumResourceInfo> &resources, const ForumPagination &pagination) {
            ModSearchResult result;
            for (const ForumResourceInfo &resource : resources) {
                ModInfo info = forumResourceToModInfo(resource, false);
                if (m_rustMode) {
                    // 和 Horizon 自己的搜索结果保持同一套展示口径
                    if (info.gameVersions.isEmpty())
                        info.gameVersions << QStringLiteral("26.3");
                    if (info.loaders.isEmpty())
                        info.loaders << QStringLiteral("Horizon");
                }
                result.mods.append(info);
            }
            result.totalHits = pagination.total;
            result.offset = (pagination.page - 1) * pagination.perPage;
            result.hasMore = pagination.page < pagination.pages;
            onSearchCompleted(result);
        },
        [this](const QString &message, int status) {
            if (status == 403)
                onSearchFailed(tr("方块盒子论坛还没通过登录或人机验证：%1").arg(message));
            else
                onSearchFailed(message);
        });
}

void ContentDownloadPage::searchRust(const QString &keyword)
{
    HorizonModsService::Kind kind = HorizonModsService::Kind::Mod;
    switch (m_contentType) {
    case ContentType::Modpack:      kind = HorizonModsService::Kind::Modpack; break;
    case ContentType::Mod:          kind = HorizonModsService::Kind::Mod; break;
    case ContentType::ResourcePack: kind = HorizonModsService::Kind::ResourcePack; break;
    case ContentType::ShaderPack:   kind = HorizonModsService::Kind::ShaderPack; break;
    case ContentType::DataPack:     kind = HorizonModsService::Kind::DataPack; break;
    case ContentType::World:        kind = HorizonModsService::Kind::Modpack; break;
    }

    // 来源：Horizon 官方注册表，或（仅资源包）Modrinth
    const QString source = (m_currentSource == Modrinth) ? QStringLiteral("modrinth")
                                                         : QStringLiteral("horizon");
    m_rustSearchSource = source;

    m_isLoading = true;
    showLoading(true);
    if (m_loadingOverlay)
        m_loadingOverlay->clearError();
    if (m_paginationBar)
        m_paginationBar->hide();
    if (m_searchHint)
        m_searchHint->hide();

    HorizonModsService::instance()->search(kind, keyword.trimmed(), source);
}

void ContentDownloadPage::onRustSearchFinished(bool ok, const QVector<HorizonModItem> &items,
                                               const QString &message)
{
    if (!m_rustMode)
        return;
    // 已经切到方块盒子论坛源时，旧的 Horizon 搜索结果不要再覆盖列表
    if (m_currentSource == BlockBox)
        return;

    m_isLoading = false;
    showLoading(false);

    if (!ok) {
        m_allMods.clear();
        m_cardInfos.clear();
        clearCards();
        if (m_loadingOverlay)
            m_loadingOverlay->showError(message.isEmpty() ? tr("搜索失败。") : message);
        return;
    }

    QList<ModInfo> mods;
    mods.reserve(items.size());
    for (const HorizonModItem &item : items) {
        ModInfo info;
        info.id = item.id;
        info.name = item.title;
        info.englishName = item.title;
        info.description = item.summary;
        info.author = item.author;
        info.pageUrl = item.page;
        // 记下这份结果出自哪个源：安装时要按同一个源去下
        info.source = item.source.isEmpty()
                          ? (m_rustSearchSource.isEmpty() ? QStringLiteral("horizon")
                                                          : m_rustSearchSource)
                          : item.source;
        info.downloadCount = item.downloads;
        info.contentKind = m_config.mrProjectType;
        info.gameVersions << QStringLiteral("26.3");
        info.loaders << QStringLiteral("Horizon");

        const QString support = HorizonModsService::supportText(item);
        if (!support.isEmpty() && support != tr("支持")) {
            QString note = tr("【Horizon 官方：%1】").arg(support);
            if (!item.reason.isEmpty())
                note += item.reason;
            info.description = note + QLatin1Char('\n') + info.description;
        }

        ModVersionFile versionFile;
        versionFile.version = tr("Horizon 最新");
        versionFile.projectId = item.id;
        versionFile.fileName = item.slug.isEmpty() ? item.id : item.slug;
        versionFile.fileName += m_contentType == ContentType::Modpack
                                    ? QStringLiteral(".mrpack")
                                    : QStringLiteral(".zip");
        versionFile.gameVersions << QStringLiteral("26.3");
        versionFile.loaders << QStringLiteral("Horizon");
        info.versionFiles << versionFile;
        info.latestVersion = versionFile.version;

        mods.append(info);
    }

    m_allMods = mods;
    m_cardInfos = mods;
    m_totalHits = mods.size();
    m_hasMore = false;
    m_currentPage = 0;
    m_paginationBar->hide();
    rebuildCards();
    updatePaginationControls();
    if (m_loadingOverlay)
        m_loadingOverlay->clearError();
}

void ContentDownloadPage::onSearchCompleted(const ModSearchResult &result)
{
    // Rust 版里走 Horizon 官方启动器/注册表的搜索不走这里；迟到的论坛结果别盖上来
    if (m_rustMode && m_currentSource != BlockBox)
        return;
    if (m_currentSource == AllSources) {
        // 全部来源模式：双源结果先缓冲，两源都返回后按名称合并同名资源再刷出卡片
        if (sender() == m_modrinthAPI)
            m_bufferedMrResults.append(result.mods);
        else
            m_bufferedCfResults.append(result.mods);
        m_hasMore = m_hasMore || result.hasMore;
        m_totalHits += result.totalHits;
        m_pendingCount--;
        if (m_pendingCount > 0)
            return;
        flushAllSourceResults();
        return;
    }

    m_pageCache[m_currentPage] = result.mods;
    m_allMods.append(result.mods);
    for (const ModInfo &info : result.mods)
        addCard(info);

    m_hasMore = result.hasMore;
    m_totalHits = result.totalHits;

    m_isLoading = false;
    showLoading(false);
    placeCards();

    updatePaginationControls();
    m_loadingOverlay->clearError();

    // 缓存第一页列表（仅当查询为空时，即各资源默认列表）
    if (m_currentPage == 0 && m_effectiveQuery.isEmpty()) {
        ModSearchResult firstPage;
        firstPage.mods = m_allMods;
        firstPage.totalHits = m_totalHits;
        firstPage.hasMore = m_hasMore;
        ContentListCache::instance()->save(
            ContentListCache::makeKey(
                m_contentType, m_currentSource,
                selectedGameVersion(), selectedLoader(),
                m_sortCombo->currentData().toString(), categoryFilterCacheKey(), 0),
            firstPage);
    }
}

void ContentDownloadPage::flushAllSourceResults()
{
    m_allMods = mergeCrossSourceResults(m_bufferedMrResults, m_bufferedCfResults);
    m_bufferedMrResults.clear();
    m_bufferedCfResults.clear();
    m_pageCache[m_currentPage] = m_allMods;

    for (const ModInfo &info : m_allMods)
        addCard(info);

    m_isLoading = false;
    showLoading(false);
    placeCards();

    updatePaginationControls();
    m_loadingOverlay->clearError();

    // 缓存合并后的第一页列表（仅当查询为空时）
    if (m_currentPage == 0 && m_effectiveQuery.isEmpty()) {
        ModSearchResult firstPage;
        firstPage.mods = m_allMods;
        firstPage.totalHits = m_totalHits;
        firstPage.hasMore = m_hasMore;
        ContentListCache::instance()->save(
            ContentListCache::makeKey(
                m_contentType, m_currentSource,
                selectedGameVersion(), selectedLoader(),
                m_sortCombo->currentData().toString(), categoryFilterCacheKey(), 0),
            firstPage);
    }
}

void ContentDownloadPage::onSearchFailed(const QString &error)
{
    if (m_rustMode && m_currentSource != BlockBox)
        return;
    // 这类内容只有 CurseForge 提供（如世界存档），失败时把来源说清楚，
    // 免得用户以为加载出来的是别的东西
    const QString message = m_config.mrProjectType.isEmpty()
        ? tr("%1内容只来自 CurseForge，Modrinth 没有这个分类。\n%2")
              .arg(m_config.displayName, error)
        : error;

    if (m_currentSource == AllSources) {
        m_pendingCount--;
        if (m_pendingCount > 0)
            return;
        // 两源均已返回（含单源失败）：另一源已有结果时仍然合并刷出
        if (!m_bufferedMrResults.isEmpty() || !m_bufferedCfResults.isEmpty()) {
            flushAllSourceResults();
            return;
        }
        m_isLoading = false;
        showLoading(false);
        m_loadingOverlay->showError(message);
        updatePaginationControls();
        return;
    }

    m_isLoading = false;
    showLoading(false);
    m_loadingOverlay->showError(message);
    updatePaginationControls();
}

void ContentDownloadPage::onCategoriesLoaded(const QList<ModCategory> &categories)
{
    m_categories = categories;
    // 筛选弹窗会同时请求两源分类，按发送方归类缓存（与当前来源下拉无关）
    const int sourceKey = (sender() == m_modrinthAPI) ? (int)Modrinth : (int)CurseForge;
    m_categoriesCache[sourceKey] = categories;

    // 弹窗开着就实时填充对应栏
    if (m_filterDialog && m_filterDialog->isVisible())
        fillFilterDialogCategories(sourceKey);

    if (m_currentSource != AllSources && m_currentQuery.isEmpty() && m_allMods.isEmpty()) {
        m_currentPage = 0;
        performSearch(false);
    }
}

void ContentDownloadPage::onCategoriesFailed(const QString &error)
{
    // 弹窗触发的分类请求失败：在弹窗对应栏提示，避免弹窗后面再叠一层页面报错
    const int sourceKey = (sender() == m_modrinthAPI) ? (int)Modrinth : (int)CurseForge;
    if (m_filterDialog && m_filterDialog->isVisible()) {
        if (sourceKey == (int)Modrinth)
            m_filterDialog->setModrinthFailed();
        else
            m_filterDialog->setCurseforgeFailed();
        return;
    }
    onSearchFailed(error);
}

void ContentDownloadPage::onCategoryFilterClicked()
{
    // Modrinth 没有的内容类型（如世界存档）弹窗里不放该栏
    const bool modrinthSupported = !m_config.mrProjectType.isEmpty();
    if (!m_filterDialog) {
        m_filterDialog = new ContentCategoryFilterDialog(modrinthSupported, this);
        connect(m_filterDialog, &ContentCategoryFilterDialog::filterApplied,
                this, &ContentDownloadPage::onCategoryFilterApplied);
    }

    m_filterDialog->setSelection(m_filterMrCategoryId, m_filterCfCategoryId);

    // 已缓存的栏直接填充；没缓存的先显示加载占位并去请求
    if (modrinthSupported) {
        fillFilterDialogCategories(Modrinth);
        if (!m_categoriesCache.contains(Modrinth)) {
            m_filterDialog->setModrinthLoading();
            fetchCategoriesForFilterDialog(Modrinth);
        }
    }
    fillFilterDialogCategories(CurseForge);
    if (!m_categoriesCache.contains(CurseForge)) {
        m_filterDialog->setCurseforgeLoading();
        fetchCategoriesForFilterDialog(CurseForge);
    }

    m_filterDialog->exec();
    m_filterDialog->deleteLater();
    m_filterDialog = nullptr;
}

void ContentDownloadPage::onCategoryFilterApplied(const QString &modrinthId, const QString &curseforgeId)
{
    if (modrinthId == m_filterMrCategoryId && curseforgeId == m_filterCfCategoryId)
        return;

    m_filterMrCategoryId = modrinthId;
    m_filterCfCategoryId = curseforgeId;
    updateCategoryFilterButton();

    m_currentPage = 0;
    m_allMods.clear();
    performSearch(false);
}

void ContentDownloadPage::fetchCategoriesForFilterDialog(int source)
{
    if (source == CurseForge) {
        // 分类按 classId 返回，先对齐当前内容类型再请求
        m_curseforgeAPI->setClassId(m_config.cfClassId);
        m_curseforgeAPI->getCategories();
    } else {
        m_modrinthAPI->getCategories();
    }
}

void ContentDownloadPage::fillFilterDialogCategories(int source)
{
    if (!m_filterDialog || !m_categoriesCache.contains(source))
        return;

    if (source == Modrinth) {
        // Modrinth 分类是全项目类型混着返回的，只留当前内容类型可用的
        QList<ModCategory> typedCategories;
        for (const ModCategory &cat : m_categoriesCache[source]) {
            if (cat.projectType == m_config.mrProjectType)
                typedCategories.append(cat);
        }
        m_filterDialog->setModrinthCategories(typedCategories);
    } else {
        m_filterDialog->setCurseforgeCategories(m_categoriesCache[source]);
    }
}

void ContentDownloadPage::updateCategoryFilterButton()
{
    const int active = (m_filterMrCategoryId.isEmpty() ? 0 : 1)
                     + (m_filterCfCategoryId.isEmpty() ? 0 : 1);
    m_filterBtn->setText(active > 0 ? tr("筛选 · %1").arg(active) : tr("筛选"));
    m_filterBtn->setProperty("active", active > 0);
    m_filterBtn->style()->unpolish(m_filterBtn);
    m_filterBtn->style()->polish(m_filterBtn);
}

QString ContentDownloadPage::categoryFilterCacheKey() const
{
    if (m_filterMrCategoryId.isEmpty() && m_filterCfCategoryId.isEmpty())
        return QString();
    return QStringLiteral("cat:mr=%1|cf=%2").arg(m_filterMrCategoryId, m_filterCfCategoryId);
}

void ContentDownloadPage::onChineseNameResolved(const QString &modId, const QString &chineseName, const QString &mcmodUrl)
{
    if (!mcmodUrl.isEmpty())
        m_mcmodUrls.insert(modId, mcmodUrl);

    QWidget *card = m_chineseNameLookups.value(modId);
    if (!card) return;

    QLabel *nameLabel = card->findChild<QLabel*>("modCardName");
    // 中文态下标题由 AI 翻译统一控制，避免「中文名 (英文原名)」把英文带回来
    const bool chineseMode = m_translateSwitch && m_translateSwitch->isChineseMode();
    if (nameLabel && !chineseMode) {
        QString currentText = nameLabel->text();
        nameLabel->setText(chineseName + QStringLiteral("  (") + currentText + QStringLiteral(")"));
    }

    emit modMcmodUrlResolved(modId, mcmodUrl);
}

void ContentDownloadPage::clearCards()
{
    for (QWidget *w : m_cardWidgets) {
        if (m_cardGridLayout)
            m_cardGridLayout->removeWidget(w);
        if (m_cardFlowLayout)
            m_cardFlowLayout->removeWidget(w);
        w->hide();
        w->deleteLater();
    }
    m_cardWidgets.clear();
    m_cardInfos.clear();
    m_chineseNameLookups.clear();
    m_mcmodUrls.clear();
}

static QNetworkAccessManager *s_modIconNAM = nullptr;

void ContentDownloadPage::addCard(const ModInfo &info)
{
    m_cardInfos.append(info);
    if (m_viewMode == ContentViewSwitch::List)
        addListCard(info);
    else
        addMasonryCard(info);
}

void ContentDownloadPage::addListCard(const ModInfo &info)
{
    QWidget *card = new QWidget(m_cardContainer);
    card->setObjectName("modCardListItem");
    card->setProperty("cardRole", "container");
    card->setFixedHeight(76);
    card->setCursor(Qt::PointingHandCursor);
    card->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(card, &QWidget::customContextMenuRequested, this, &ContentDownloadPage::onCardContextMenu);

    QHBoxLayout *mainLayout = new QHBoxLayout(card);
    mainLayout->setContentsMargins(14, 12, 14, 12);
    mainLayout->setSpacing(14);

    QLabel *iconLabel = new QLabel();
    iconLabel->setObjectName("modCardIcon");
    iconLabel->setProperty("cardRole", "icon");
    iconLabel->setFixedSize(48, 48);
    iconLabel->setAlignment(Qt::AlignCenter);
    QPixmap placeholder(48, 48);
    placeholder.fill(ThemeManager::instance()->currentTheme() == ThemeManager::DarkTheme
                         ? QColor("#2d2d2d") : QColor("#e8e8e8"));
    iconLabel->setPixmap(placeholder);
    mainLayout->addWidget(iconLabel);

    QVBoxLayout *infoLayout = new QVBoxLayout();
    infoLayout->setSpacing(6);
    infoLayout->setContentsMargins(0, 0, 0, 0);

    QLabel *nameLabel = new QLabel(info.name);
    nameLabel->setObjectName("modCardName");
    nameLabel->setProperty("cardRole", "name");
    infoLayout->addWidget(nameLabel);

    QWidget *chipsWidget = new QWidget();
    QHBoxLayout *chipsLayout = new QHBoxLayout(chipsWidget);
    chipsLayout->setContentsMargins(0, 0, 0, 0);
    chipsLayout->setSpacing(18);

    auto addMetaTag = [&](const QString &iconPath, const QString &text) {
        if (text.trimmed().isEmpty())
            return;
        chipsLayout->addWidget(new CardMetaLabel(iconPath, text, chipsWidget));
    };
    addMetaTag(CardMetaIcons::loader(), ResourceMeta::loaderVersionText(info));
    if (!info.categories.isEmpty())
        addMetaTag(CardMetaIcons::category(), info.categories.first());
    addMetaTag(CardMetaIcons::download(), ResourceMeta::downloadCount(info.downloadCount));
    addMetaTag(CardMetaIcons::time(), ResourceMeta::relativeTime(info.dateModified));
    addMetaTag(CardMetaIcons::source(), ResourceMeta::sourceName(info));

    chipsLayout->addStretch();
    infoLayout->addWidget(chipsWidget);
    mainLayout->addLayout(infoLayout, 1);

    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(4);
    btnLayout->setContentsMargins(0, 0, 0, 0);

    QColor themeColor(ThemeManager::instance()->currentThemeColor());
    auto createBtn = [&](const QString &iconPath, const QString &tip) -> QPushButton* {
        QPushButton *btn = new QPushButton();
        btn->setObjectName("modCardActionBtn");
        btn->setProperty("cardRole", "actionBtn");
        btn->setFixedSize(32, 32);
        btn->setToolTip(tip);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setIcon(IconHelper::loadColoredIcon(iconPath, themeColor, 18));
        btn->setIconSize(QSize(18, 18));
        return btn;
    };



    QPushButton *favBtn = createBtn(":/Images/Icons/star.svg", tr("收藏"));
    favBtn->setProperty("cardRole", "favBtn");
    connect(favBtn, &QPushButton::clicked, this, [this, info, favBtn]() {
        if (info.id.isEmpty() || info.source.isEmpty())
        {
            NotificationManager::showInfo(this, tr("当前资源信息不完整，无法收藏"));
            return;
        }

        QString itemId = info.source + ":" + info.id;
        QList<FavoriteFolder> folders = FavoritesManager::instance()->folders();
        QList<QString> containingIds = FavoritesManager::instance()->foldersContaining(itemId);

        QMenu menu(this);
        menu.setWindowTitle(tr("收藏到分组"));

        QList<QAction *> folderActions;
        for (const FavoriteFolder &f : folders)
        {
            bool contains = containingIds.contains(f.id);
            QString label = f.name + (contains ? QStringLiteral("  ✓") : QString());
            QAction *act = menu.addAction(label);
            act->setCheckable(true);
            act->setChecked(contains);
            act->setData(f.id);
            folderActions.append(act);
        }

        menu.addSeparator();
        QAction *newFolderAct = menu.addAction(tr("新建收藏夹..."));

        QAction *chosen = menu.exec(favBtn->mapToGlobal(QPoint(0, favBtn->height() + 4)));
        if (!chosen)
        {
            return;
        }

        if (chosen == newFolderAct)
        {
            // 新建收藏夹并直接收藏当前资源
            FavoriteFolderDialog dlg(FavoriteFolderDialog::CreateMode, this);
            if (dlg.exec() == QDialog::Accepted)
            {
                QString newId = FavoritesManager::instance()->createFolder(dlg.folderName());
                if (!newId.isEmpty())
                {
                    FavoritesManager::instance()->addFavorite(newId, info, m_contentType, info.source);
                    NotificationManager::showSuccess(this, tr("已添加到新收藏夹“%1”").arg(dlg.folderName()));
                }
            }
            return;
        }

        QString folderId = chosen->data().toString();
        if (folderId.isEmpty())
        {
            return;
        }

        bool wasFav = containingIds.contains(folderId);
        if (wasFav)
        {
            FavoritesManager::instance()->removeFavorite(folderId, itemId);
            NotificationManager::showSuccess(this, tr("已从收藏夹移除"));
        }
        else
        {
            FavoritesManager::instance()->addFavorite(folderId, info, m_contentType, info.source);
            NotificationManager::showSuccess(this, tr("已添加到收藏夹"));
        }
    });
    btnLayout->addWidget(favBtn);

    if (!m_rustMode) {
        QPushButton *cartBtn = createBtn(":/Images/Icons/shopping_cart.svg",
                                         tr("加入购物车（可批量下载）"));
        connect(cartBtn, &QPushButton::clicked, this, [this, info]() { toggleCartItem(info); });
        btnLayout->addWidget(cartBtn);
    }

    QPushButton *saveBtn = createBtn(
        ":/Images/Icons/download.svg",
        m_rustMode
            ? (m_contentType == ContentType::Modpack ? tr("下载并导入整合包")
                                                     : tr("通过 Horizon 下载并安装"))
            : (m_contentType == ContentType::Modpack ? tr("一键安装最新版并新建实例")
                                                     : tr("一键下载最新版本及前置")));
    connect(saveBtn, &QPushButton::clicked, this, [this, info]() {
        emit cardDownloadRequested(info);
    });
    btnLayout->addWidget(saveBtn);

    mainLayout->addLayout(btnLayout);

    CardHoverReveal::attach(card);

    card->installEventFilter(this);
    m_cardWidgets.append(card);

    if (!info.iconUrl.isEmpty())
        loadCardIcon(iconLabel, info.iconUrl);

    // 方块盒子源的名称本来就是中文，不需要再去 MCMod 查中文名
    if (info.source != QLatin1String("blockbox"))
    {
        QString lookupKey = info.source + ":" + info.id;
        m_chineseNameLookups.insert(lookupKey, card);
        m_mcmodAPI->lookupChineseName(lookupKey, info.name);
    }
}

/* 瀑布流卡片操作配置（小卡片展开态与瀑布流共用） */
QList<MasonryContentCard::ActionSpec> ContentDownloadPage::buildMasonryActions(const ModInfo &info)
{
    QList<MasonryContentCard::ActionSpec> actions;
    Q_UNUSED(info)

    actions.append({ QStringLiteral(":/Images/Icons/star.svg"), tr("收藏"), QColor(), [this, info]() {
        if (info.id.isEmpty() || info.source.isEmpty())
        {
            NotificationManager::showInfo(this, tr("当前资源信息不完整，无法收藏"));
            return;
        }
        QString itemId = info.source + ":" + info.id;
        QList<FavoriteFolder> folders = FavoritesManager::instance()->folders();
        QList<QString> containingIds = FavoritesManager::instance()->foldersContaining(itemId);
        QMenu menu(this);
        menu.setWindowTitle(tr("收藏到分组"));
        for (const FavoriteFolder &f : folders)
        {
            bool contains = containingIds.contains(f.id);
            QString label = f.name + (contains ? QStringLiteral("  ✓") : QString());
            QAction *act = menu.addAction(label);
            act->setCheckable(true);
            act->setChecked(contains);
            act->setData(f.id);
        }
        menu.addSeparator();
        QAction *newFolderAct = menu.addAction(tr("新建收藏夹..."));
        QAction *chosen = menu.exec(QCursor::pos());
        if (!chosen)
            return;
        if (chosen == newFolderAct)
        {
            FavoriteFolderDialog dlg(FavoriteFolderDialog::CreateMode, this);
            if (dlg.exec() == QDialog::Accepted)
            {
                QString newId = FavoritesManager::instance()->createFolder(dlg.folderName());
                if (!newId.isEmpty())
                {
                    FavoritesManager::instance()->addFavorite(newId, info, m_contentType, info.source);
                    NotificationManager::showSuccess(this, tr("已添加到新收藏夹“%1”").arg(dlg.folderName()));
                }
            }
            return;
        }
        QString folderId = chosen->data().toString();
        if (folderId.isEmpty())
            return;
        if (containingIds.contains(folderId))
        {
            FavoritesManager::instance()->removeFavorite(folderId, itemId);
            NotificationManager::showSuccess(this, tr("已从收藏夹移除"));
        }
        else
        {
            FavoritesManager::instance()->addFavorite(folderId, info, m_contentType, info.source);
            NotificationManager::showSuccess(this, tr("已添加到收藏夹"));
        }
    }});
    actions.append({ QStringLiteral(":/Images/Icons/share.svg"), tr("分享给好友"), QColor(),
                     [this, info]() {
        if (!ForumAccountService::instance()->isLoggedIn())
        {
            NotificationManager::showInfo(this, tr("分享给好友需要先登录论坛账号"));
            return;
        }
        QString displayName = info.chineseName.isEmpty() ? info.name : info.chineseName;
        ShareToFriendDialog::share(this, displayName, info.pageUrl, m_config.displayName);
    }});

    if (!m_rustMode) {
        actions.append({ QStringLiteral(":/Images/Icons/shopping_cart.svg"),
                         tr("加入购物车（可批量下载）"), QColor(),
                         [this, info]() { toggleCartItem(info); } });
    }

    actions.append({ QStringLiteral(":/Images/Icons/download.svg"),
                     m_rustMode
                         ? (m_contentType == ContentType::Modpack ? tr("下载并导入整合包")
                                                                  : tr("通过 Horizon 下载并安装"))
                         : (m_contentType == ContentType::Modpack ? tr("一键安装最新版并新建实例")
                                                                  : tr("一键下载最新版本及前置")),
                     QColor(),
                     [this, info]() { emit cardDownloadRequested(info); } });

    return actions;
}

/* 瀑布流卡片（复用 MasonryContentCard 组件） */
void ContentDownloadPage::addMasonryCard(const ModInfo &info)
{
    QWidget *card = MasonryContentCard::build(info, m_cardContainer, buildMasonryActions(info));
    card->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(card, &QWidget::customContextMenuRequested, this, &ContentDownloadPage::onCardContextMenu);

    card->installEventFilter(this);
    m_cardWidgets.append(card);

    // 方块盒子源的名称本来就是中文，不需要再去 MCMod 查中文名
    if (info.source != QLatin1String("blockbox"))
    {
        QString lookupKey = info.source + ":" + info.id;
        m_chineseNameLookups.insert(lookupKey, card);
        m_mcmodAPI->lookupChineseName(lookupKey, info.name);
    }
}

/* 视图切换：重建卡片（保留当前页数据） */
void ContentDownloadPage::onViewModeChanged(ContentViewSwitch::ViewMode mode)
{
    m_viewMode = static_cast<int>(mode);
    ContentViewSwitch::savePersisted("content_download", mode);
    rebuildCards();
}

void ContentDownloadPage::rebuildCards()
{
    const QList<ModInfo> infos = m_cardInfos;
    clearCards();

    if (m_cardGridLayout) { delete m_cardGridLayout; m_cardGridLayout = nullptr; }
    if (m_cardFlowLayout) { delete m_cardFlowLayout; m_cardFlowLayout = nullptr; }
    if (m_viewMode == ContentViewSwitch::List) {
        m_cardGridLayout = new QGridLayout(m_cardContainer);
        m_cardGridLayout->setContentsMargins(14, 6, 14, 0);
        m_cardGridLayout->setSpacing(8);
    } else {
        m_cardFlowLayout = new MasonryLayout(m_cardContainer, 0, 10, 10);
        m_cardFlowLayout->setContentsMargins(14, 6, 14, 0);
    }

    for (const ModInfo &info : infos)
        addCard(info);
    placeCards();
}



/* ============================================================
 * 右下角翻译卡片：EN 原文 / 中 AI 翻译（名称 + 简介）
 * ============================================================ */

void ContentDownloadPage::onListTranslateModeChanged(bool chinese)
{
    if (!m_translateSwitch || !m_translator)
        return;

    if (chinese) {
        if (m_cardInfos.isEmpty()) {
            // 还没有卡片（首次加载 / 空结果）：不进入中文态
            m_translateSwitch->setChineseMode(false);
            return;
        }
        if (m_translator->isBusy())
            return;
        if (m_translator->hasCache()) {
            applyListTranslation();
            return;
        }
        m_translator->start(m_cardInfos);   // busy 态由 busyChanged 驱动卡片
        return;
    }

    // 切回 EN：取消进行中的请求并还原英文原文
    m_translator->cancel();
    m_translateSwitch->setChineseMode(false);
    restoreListTranslation();
}

void ContentDownloadPage::applyListTranslation()
{
    if (!m_translator || !m_translator->hasCache())
        return;
    if (m_translator->originals().size() != m_cardInfos.size())
        return;   // 批次已经变了，丢弃这次结果

    const QList<ModInfo> translated = m_translator->translated();
    if (translated.size() != m_cardInfos.size())
        return;

    m_applyingListTranslation = true;
    m_cardInfos = translated;
    rebuildCards();
    m_applyingListTranslation = false;
    m_translator->setApplied(true);

    if (m_translateSwitch) {
        m_translateSwitch->setBusy(false);
        m_translateSwitch->setChineseMode(true);
    }
}

void ContentDownloadPage::restoreListTranslation()
{
    if (!m_translator || !m_translator->isApplied())
        return;

    m_translator->setApplied(false);
    m_applyingListTranslation = true;
    m_cardInfos = m_translator->originals();
    rebuildCards();
    m_applyingListTranslation = false;
}

/* 卡片集合换了一批（翻页 / 重新搜索 / 追加加载）→ 翻译结果作废并回到英文态 */
void ContentDownloadPage::syncTranslateStateWithCards()
{
    if (!m_translateSwitch || !m_translator || m_applyingListTranslation)
        return;
    if (!m_translator->syncBatch(m_cardInfos))
        m_translateSwitch->setChineseMode(false);
}

void ContentDownloadPage::loadCardIcon(QLabel *iconLabel, const QString &iconUrl)
{
    QString cacheKey = QString("mod_icon:%1").arg(iconUrl);
    QPixmap cached;
    if (QPixmapCache::find(cacheKey, &cached)) {
        iconLabel->setPixmap(cached);
        return;
    }

    if (!s_modIconNAM) {
        s_modIconNAM = new QNetworkAccessManager();
        QNetworkDiskCache *diskCache = new QNetworkDiskCache();
        QString cachePath = QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + "/mod_icons";
        QDir().mkpath(cachePath);
        diskCache->setCacheDirectory(cachePath);
        diskCache->setMaximumCacheSize(50 * 1024 * 1024);
        s_modIconNAM->setCache(diskCache);
    }

    // 镜像把图片请求返回成网页时会自动改用原始地址重试，不会一直空白
    McimHelper::loadImage(s_modIconNAM, iconLabel, iconUrl, QSize(44, 44), cacheKey);
}

bool ContentDownloadPage::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_searchEdit && event->type() == QEvent::KeyPress) {
        // 联想词弹窗开着时，方向键 / 回车 / Esc 先归它处理
        if (m_suggest && m_suggest->handleKeyPress(static_cast<QKeyEvent *>(event)))
            return true;
        return QWidget::eventFilter(watched, event);
    }

    if (event->type() == QEvent::MouseButtonPress) {
        QMouseEvent *mouseEvent = static_cast<QMouseEvent *>(event);
        if (mouseEvent->button() != Qt::LeftButton)
            return QWidget::eventFilter(watched, event);

        QWidget *card = qobject_cast<QWidget*>(watched);
        if (card && m_cardWidgets.contains(card)) {
            for (QWidget *w : m_cardWidgets) {
                bool selected = (w == card);
                w->setProperty("selected", selected);
                w->style()->polish(w);
            }
            int idx = m_cardWidgets.indexOf(card);
            if (idx >= 0 && idx < m_allMods.size()) {
                emit contentClicked(m_allMods[idx]);
                return true;
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}

void ContentDownloadPage::onCardContextMenu(const QPoint &pos)
{
    QWidget *card = qobject_cast<QWidget *>(sender());
    if (!card || !m_cardWidgets.contains(card))
    {
        return;
    }

    int idx = m_cardWidgets.indexOf(card);
    if (idx < 0 || idx >= m_allMods.size())
    {
        return;
    }

    const ModInfo &info = m_allMods[idx];
    QString contentTypeName = m_config.displayName;

    QMenu menu(this);

    QAction *detailAction = menu.addAction(tr("查看详情"));
    menu.addSeparator();
    QAction *shareAction = nullptr;
    if (ForumAccountService::instance()->isLoggedIn())
    {
        shareAction = menu.addAction(tr("分享给好友"));
    }
    QAction *copyNameAction = menu.addAction(tr("复制%1名称").arg(contentTypeName));
    QAction *copyLinkAction = nullptr;
    if (!info.pageUrl.isEmpty())
    {
        copyLinkAction = menu.addAction(tr("复制%1链接").arg(contentTypeName));
    }
    menu.addSeparator();
    QAction *openPageAction = nullptr;
    if (!info.pageUrl.isEmpty())
    {
        openPageAction = menu.addAction(tr("在浏览器中打开"));
    }

    QAction *chosen = menu.exec(card->mapToGlobal(pos));

    if (chosen == detailAction)
    {
        emit contentClicked(info);
    }
    else if (chosen == shareAction)
    {
        QString displayName = info.chineseName.isEmpty() ? info.name : info.chineseName;
        ShareToFriendDialog::share(this, displayName, info.pageUrl, contentTypeName);
    }
    else if (chosen == copyNameAction)
    {
        QString displayName = info.chineseName.isEmpty() ? info.name : info.chineseName;
        QApplication::clipboard()->setText(displayName);
    }
    else if (chosen == copyLinkAction)
    {
        QApplication::clipboard()->setText(info.pageUrl);
    }
    else if (chosen == openPageAction)
    {
        // Rust 版的 Horizon 项目页放进方块盒子内置窗口，页面里点下载会装进当前实例
        if (m_rustMode && info.source == QStringLiteral("horizon"))
            LinkRouter::instance()->openInAppWindow(QUrl(info.pageUrl), info.name, this,
                                                    m_config.mrProjectType);
        else
            QDesktopServices::openUrl(QUrl(info.pageUrl));
    }
}

void ContentDownloadPage::placeCards()
{
    if (m_viewMode == ContentViewSwitch::List && m_cardGridLayout) {
        while (QLayoutItem *item = m_cardGridLayout->takeAt(0))
            delete item;

        int row = 0;
        for (int i = 0; i < m_cardWidgets.size(); ++i) {
            m_cardGridLayout->addWidget(m_cardWidgets[i], row, 0);
            row++;
        }

        if (m_cardWidgets.isEmpty()) {
            QSpacerItem *spacer = new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding);
            m_cardGridLayout->addItem(spacer, 0, 0);
        }
        syncTranslateStateWithCards();
        applyLocalCardFilter();
        return;
    }

    if (m_cardFlowLayout) {
        while (QLayoutItem *item = m_cardFlowLayout->takeAt(0))
            delete item;

        for (QWidget *w : m_cardWidgets)
            m_cardFlowLayout->addWidget(w);

        if (m_cardWidgets.isEmpty()) {
            QSpacerItem *spacer = new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding);
            m_cardFlowLayout->addItem(spacer);
        }
        syncTranslateStateWithCards();
        applyLocalCardFilter();
    }
}

void ContentDownloadPage::applyPageFilter(const QString &query)
{
    m_pageFilterQuery = query;
    applyLocalCardFilter();
}

void ContentDownloadPage::applyLocalCardFilter()
{
    if (m_pageFilterQuery.isEmpty()) {
        m_pageFilter.clear();
        return;
    }
    // 按卡片可见文本（名称/作者/标签等）匹配，不依赖卡片与数据的下标平行
    for (QWidget *card : std::as_const(m_cardWidgets))
        m_pageFilter.setShow(card, PageFilter::matches(PageFilter::collectText(card), m_pageFilterQuery));
}

void ContentDownloadPage::toggleCartItem(const ModInfo &info)
{
    switch (CartManager::instance()->toggleItem(info, m_contentType))
    {
    case CartManager::ToggleResult::Added:
        NotificationManager::showSuccess(
            this, tr("已加入购物车（共 %1 件）：到账户页打开购物车就能批量下载")
                      .arg(CartManager::instance()->count()));
        break;
    case CartManager::ToggleResult::Removed:
        NotificationManager::showInfo(this, tr("已从购物车移除"));
        break;
    case CartManager::ToggleResult::Invalid:
        NotificationManager::showInfo(this, tr("当前资源信息不完整，无法加入购物车"));
        break;
    }
}

void ContentDownloadPage::updatePaginationControls()
{
    // Rust 版由 Horizon/方块盒子一次给一页，不显示分页控件
    if (m_rustMode) {
        m_paginationBar->hide();
        return;
    }
    bool hasCards = !m_cardWidgets.isEmpty();
    if (!hasCards) {
        m_paginationBar->hide();
        return;
    }

    int pageSize = 20;
    int pageNum = m_currentPage + 1;
    int totalPages = 0;
    bool knownTotal = false;

    if (m_currentSource != AllSources && m_totalHits > 0) {
        totalPages = (m_totalHits + pageSize - 1) / pageSize;
        knownTotal = true;
    }

    if (knownTotal && totalPages <= 1) {
        m_paginationBar->hide();
        return;
    }

    QString pageText = knownTotal
        ? tr("第 %1/%2 页").arg(pageNum).arg(totalPages)
        : tr("第 %1 页").arg(pageNum);
    m_pageLabel->setText(pageText);

    m_paginationBar->show();
    m_firstPageBtn->setEnabled(m_currentPage > 0);
    m_prevPageBtn->setEnabled(m_currentPage > 0);
    m_nextPageBtn->setEnabled(m_hasMore);
    m_lastPageBtn->setEnabled(knownTotal && m_currentPage < totalPages - 1);
}

int ContentDownloadPage::columnCount() const
{
    return 1;
}

void ContentDownloadPage::showLoading(bool show)
{
    if (show) {
        QString status = m_currentQuery.isEmpty()
            ? tr("正在加载%1列表...").arg(m_config.displayName)
            : tr("正在搜索: %1").arg(m_currentQuery);
        m_loadingOverlay->showOverlay(status);
    } else {
        m_loadingOverlay->hideOverlay();
    }
}

void ContentDownloadPage::populateSortCombo(int source)
{
    m_sortCombo->clear();
    if (source == BlockBox)
    {
        m_sortCombo->addItem(tr("最近发布"), "relevance");
        m_sortCombo->addItem(tr("下载量"), "total_downloads");
        m_sortCombo->addItem(tr("最近更新"), "last_updated");
        m_sortCombo->addItem(tr("名称"), "name");
        return;
    }
    m_sortCombo->addItem(tr("相关度"), "relevance");
    m_sortCombo->addItem(tr("热门/下载量"), "popularity");
    m_sortCombo->addItem(tr("名称"), "name");
    m_sortCombo->addItem(tr("最近更新"), "last_updated");
    m_sortCombo->addItem(tr("总下载量"), "total_downloads");
    m_sortCombo->addItem(tr("创建日期"), "date_created");
    m_sortCombo->addItem(tr("作者"), "author");
}