#include "ContentDetailPage.h"
#include "utils/IconHelper.h"
#include "utils/McimHelper.h"
#include "utils/StyleKit.h"
#include "utils/ThemeManager.h"
#include "utils/FavoritesManager.h"
#include "utils/SettingsManager.h"
#include "utils/links/LinkRouter.h"
#include "utils/mod/CurseForgeAPI.h"
#include "utils/mod/ModrinthAPI.h"
#include "utils/mod/ModScanner.h"
#include "components/AutoHeightTextBrowser.h"
#include "components/ForumResourceVersionDialog.h"
#include "components/NotificationManager.h"
#include "components/ShareToFriendDialog.h"
#include "components/ScreenshotViewer.h"
#include "components/SourceSwitchBar.h"
#include "utils/ForumAccountService.h"
#include "utils/ForumContentService.h"
#include <QDesktopServices>
#include <QDialog>
#include <QEvent>
#include <QGraphicsDropShadowEffect>
#include <QMenu>
#include <QMouseEvent>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPainter>
#include <QPixmap>
#include <QScrollBar>
#include <QSpacerItem>
#include <QStyle>
#include <QTimer>
#include <QUrl>
#include <QBuffer>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QImageReader>
#include <QStandardPaths>
#include <QPixmapCache>
#include <QParallelAnimationGroup>
#include <QPropertyAnimation>
#include <QEasingCurve>
#include <QPointer>
#include <QSet>
#include <QSet>

static QNetworkAccessManager *s_detailNAM = nullptr;
static QNetworkDiskCache *s_detailDiskCache = nullptr;

static QNetworkAccessManager *sharedDetailNAM()
{
    if (!s_detailNAM) {
        s_detailNAM = new QNetworkAccessManager();
        s_detailDiskCache = new QNetworkDiskCache();
        QString cachePath = QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + "/detail_media";
        QDir().mkpath(cachePath);
        s_detailDiskCache->setCacheDirectory(cachePath);
        s_detailDiskCache->setMaximumCacheSize(50 * 1024 * 1024);
        s_detailNAM->setCache(s_detailDiskCache);
    }
    return s_detailNAM;
}

ContentDetailPage::ContentDetailPage(ContentType contentType, QWidget *parent)
    : QWidget(parent)
    , m_contentType(contentType)
    , m_scrollArea(nullptr)
    , m_contentWidget(nullptr)
    , m_contentLayout(nullptr)
    , m_sourceSwitchBar(nullptr)
    , m_headerWidget(nullptr)
    , m_iconLabel(nullptr)
    , m_chineseNameLabel(nullptr)
    , m_englishNameLabel(nullptr)
    , m_descriptionLabel(nullptr)
    , m_favoriteBtn(nullptr)
    , m_leftPanel(nullptr)
    , m_versionCombo(nullptr)
    , m_loaderCombo(nullptr)
    , m_versionTypeCombo(nullptr)
    , m_dependenciesContainer(nullptr)
    , m_dependenciesLayout(nullptr)
    , m_dependenciesSection(nullptr)
    , m_downloadContainer(nullptr)
    , m_downloadListLayout(nullptr)
    , m_linksContainer(nullptr)
    , m_linksLayout(nullptr)
    , m_tagsContainer(nullptr)
    , m_descriptionContainer(nullptr)
    , m_descriptionBrowser(nullptr)
    , m_screenshotSection(nullptr)
    , m_screenshotContainer(nullptr)
    , m_screenshotStack(nullptr)
    , m_screenshotLabel(nullptr)
    , m_screenshotOverlay(nullptr)
    , m_screenshotAnimating(false)
    , m_screenshotAnimGroup(nullptr)
    , m_prevScreenshotBtn(nullptr)
    , m_nextScreenshotBtn(nullptr)
    , m_thumbnailStrip(nullptr)
    , m_thumbScrollArea(nullptr)
    , m_thumbScrollLeftBtn(nullptr)
    , m_thumbScrollRightBtn(nullptr)
    , m_currentScreenshotIndex(-1)
    , m_carouselTimer(new QTimer(this))
    , m_carouselResumeTimer(new QTimer(this))
    , m_networkManager(new QNetworkAccessManager(this))
    , m_downloadCurrentPage(0)
    , m_downloadPaginationBar(nullptr)
    , m_downloadPrevBtn(nullptr)
    , m_downloadNextBtn(nullptr)
    , m_downloadPageLabel(nullptr)
    , m_downloadEmptyHint(nullptr)
    , m_loadingOverlay(nullptr)
{
    initAPI();
    initUI();
}

ContentDetailPage::~ContentDetailPage()
{
}

void ContentDetailPage::initAPI()
{
    // 详情页自行按 id/source 拉取完整信息（版本列表、前置资源都随详情返回）
    m_curseforgeAPI = new CurseForgeAPI(this);
    const QString cfKey = SettingsManager::instance()->property("curseforge_api_key").toString();
    if (!cfKey.isEmpty())
        m_curseforgeAPI->setApiKey(cfKey);
    m_curseforgeAPI->setClassId(ContentTypeConfig::getConfig(m_contentType).cfClassId);

    m_modrinthAPI = new ModrinthAPI(this);
    m_modrinthAPI->setProjectType(ContentTypeConfig::getConfig(m_contentType).mrProjectType);

    applyMCIMSetting();

    // 只接收「当前正在等待的那次拉取」的结果：换源后旧来源的响应到达时直接丢弃，
    // 否则旧来源的版本/前置会盖到新来源的页面上
    connect(m_curseforgeAPI, &CurseForgeAPI::modDetailReceived,
            this, [this](const ModInfo &detail) {
        if (m_pendingDetailSource != QStringLiteral("curseforge"))
            return;
        m_pendingDetailSource.clear();
        receiveDetail(detail);
    });
    connect(m_curseforgeAPI, &CurseForgeAPI::modDetailFailed,
            this, [this](const QString &error) {
        if (m_pendingDetailSource != QStringLiteral("curseforge"))
            return;
        m_pendingDetailSource.clear();
        onDetailFailed(error);
    });
    connect(m_modrinthAPI, &ModrinthAPI::modDetailReceived,
            this, [this](const ModInfo &detail) {
        if (m_pendingDetailSource != QStringLiteral("modrinth"))
            return;
        m_pendingDetailSource.clear();
        receiveDetail(detail);
    });
    connect(m_modrinthAPI, &ModrinthAPI::modDetailFailed,
            this, [this](const QString &error) {
        if (m_pendingDetailSource != QStringLiteral("modrinth"))
            return;
        m_pendingDetailSource.clear();
        onDetailFailed(error);
    });

    // 前置资源只知道 id：批量取一次名称与图标，卡片才有的显示、点击才跳得过去
    connect(m_curseforgeAPI, &CurseForgeAPI::modsResolved,
            this, &ContentDetailPage::onDependencyInfosResolved);
    connect(m_modrinthAPI, &ModrinthAPI::projectsResolved,
            this, &ContentDetailPage::onDependencyInfosResolved);
    connect(m_curseforgeAPI, &CurseForgeAPI::modsResolveFailed,
            this, [this](const QString &) { m_depResolvingIds.clear(); });
    connect(m_modrinthAPI, &ModrinthAPI::projectsResolveFailed,
            this, [this](const QString &) { m_depResolvingIds.clear(); });

    // 安装状态批量匹配结果回来后刷新下载列表三态
    connect(m_modrinthAPI, &ModrinthAPI::hashesMatched, this,
            [this](const QMap<QString, ModVersionFile> &versions) {
        m_hashMatches = versions;
        applyInstallStates();
    });
    connect(m_modrinthAPI, &ModrinthAPI::hashesMatchFailed, this, [this](const QString &) {
        m_hashMatches.clear();
        applyInstallStates();   // 匹配失败仍有本地精确比对可用（对号）
    });
    connect(m_curseforgeAPI, &CurseForgeAPI::fingerprintsCompleted, this,
            [this](const QMap<quint32, QString> &fingerprintToModId) {
        m_cfFingerprintModIds = fingerprintToModId;
        applyInstallStates();
    });
    connect(m_curseforgeAPI, &CurseForgeAPI::fingerprintsFailed, this, [this](const QString &) {
        m_cfFingerprintModIds.clear();
        applyInstallStates();
    });
}

void ContentDetailPage::applyMCIMSetting()
{
    const QVariant mcimValue = SettingsManager::instance()->property("use_mcim");
    const bool useMcim = mcimValue.isValid() ? mcimValue.toBool() : true;

    if (m_curseforgeAPI) {
        m_curseforgeAPI->setBaseUrl(useMcim
            ? QStringLiteral("https://mod.mcimirror.top/curseforge")
            : QStringLiteral("https://api.curseforge.com"));
    }
    if (m_modrinthAPI) {
        m_modrinthAPI->setBaseUrl(useMcim
            ? QStringLiteral("https://mod.mcimirror.top/modrinth")
            : QStringLiteral("https://api.modrinth.com"));
    }
}

void ContentDetailPage::fetchDetail()
{
    if (!m_curseforgeAPI || !m_modrinthAPI)
        return;

    const QString source = m_currentSource.isEmpty() ? m_modInfo.source : m_currentSource;
    const QString id = m_modInfo.id;
    const bool knownSource = (source == QStringLiteral("curseforge")
                              || source == QStringLiteral("modrinth")
                              || source == QStringLiteral("blockbox"));

    if (id.isEmpty() || !knownSource) {
        // 本地/无来源条目没有远端详情可拉
        hideLoading();
        return;
    }

    const QString key = source + ":" + id;
    if (key == m_detailFetchedKey) {
        hideLoading();
        return;
    }

    // 已经带着完整详情进来的（例如从模组详情页跳转）不必重复请求；
    // 方块盒子资源仍拉一次：要拿到作者 id 才能判断能不能上传新版本
    if (source != QStringLiteral("blockbox")
        && (!m_modInfo.versionFiles.isEmpty() || !m_modInfo.dependencies.isEmpty())) {
        m_detailFetchedKey = key;
        hideLoading();
        return;
    }

    m_detailFetchedKey = key;
    m_depResolved.clear();
    m_depResolvingIds.clear();

    // 记录本次等待的来源：换源后旧来源的响应会被丢弃
    m_pendingDetailSource = source;

    if (source == QStringLiteral("blockbox"))
    {
        // 方块盒子源：论坛资源接口一次给全版本 / 展示图 / 相关链接
        const int resourceId = id.toInt();
        ForumContentService::instance()->fetchForumResource(
            resourceId,
            [this](const ForumResourceInfo &resource) {
                if (m_pendingDetailSource != QStringLiteral("blockbox"))
                    return;
                applyForumResource(resource);
            },
            [this](const QString &error, int) {
                if (m_pendingDetailSource != QStringLiteral("blockbox"))
                    return;
                m_pendingDetailSource.clear();
                onDetailFailed(error);
            });
        return;
    }

    if (source == QStringLiteral("curseforge"))
        m_curseforgeAPI->fetchModDetail(id);
    else
        m_modrinthAPI->fetchModDetail(id);
}

void ContentDetailPage::applyForumResource(const ForumResourceInfo &resource)
{
    m_pendingDetailSource.clear();
    m_forumResourceId = resource.id;
    m_forumResourceKind = resource.kind;
    m_forumResourceName = resource.name;
    m_forumResourceAuthorId = resource.author.id;
    receiveDetail(forumResourceToModInfo(resource, true));
    updateAuthorBlock();
}

void ContentDetailPage::updateAuthorBlock()
{
    if (!m_authorSection)
        return;
    const QString source = m_currentSource.isEmpty() ? m_modInfo.source : m_currentSource;
    const auto *account = ForumAccountService::instance();
    const bool mine = source == QStringLiteral("blockbox") && m_forumResourceId > 0
                      && m_forumResourceAuthorId > 0 && account->isLoggedIn()
                      && account->user().id == m_forumResourceAuthorId;
    m_authorSection->setVisible(mine);
}

void ContentDetailPage::uploadNewResourceVersion()
{
    if (m_forumResourceId <= 0 || m_forumResourceKind.isEmpty())
        return;

    const bool rustEdition =
        SettingsManager::instance()->currentGameEdition() == GameEdition::Rust;
    ForumResourceVersionDialog dialog(m_forumResourceKind, m_forumResourceId, m_forumResourceName,
                                      rustEdition, this);
    if (dialog.exec() != QDialog::Accepted || !dialog.uploadedVersion().isValid())
        return;

    NotificationManager::showSuccess(this, tr("新版本已上传，资源详情会马上刷新"));
    // 重新拉一次资源详情：版本列表和筛选选项都换成最新的
    m_detailFetchedKey.clear();
    fetchDetail();
}

void ContentDetailPage::initUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // 顶部来源切换（跨源合并卡片显示；置于滚动区外固定不随内容滚动）
    mainLayout->addWidget(buildSourceSwitch());

    m_scrollArea = new QScrollArea();
    m_scrollArea->setObjectName("modDetailScrollArea");
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    m_contentWidget = new QWidget();
    m_contentWidget->setObjectName("modDetailContent");
    m_contentLayout = new QVBoxLayout(m_contentWidget);
    m_contentLayout->setContentsMargins(20, 20, 20, 20);
    m_contentLayout->setSpacing(16);

    m_scrollArea->setWidget(m_contentWidget);
    mainLayout->addWidget(m_scrollArea);

    // 右下角悬浮翻译切换卡片（先于加载遮罩创建，让遮罩始终盖在卡片之上）
    m_translateSwitch = new TranslateSwitchCard(this);
    connect(m_translateSwitch, &TranslateSwitchCard::modeChangeRequested,
            this, &ContentDetailPage::onTranslateModeChanged);

    m_loadingOverlay = new BlurLoadingOverlay(this);
    m_loadingOverlay->hide();

    connect(ThemeManager::instance(), &ThemeManager::themeColorChanged,
            this, [this]() {
        updateScreenshotNavStyle();
        // 一键安装按钮用的是内联样式，切换主题后需重新套用一次
        if (m_installBtn)
            m_installBtn->setStyleSheet(StyleKit::primaryButton());
    });

    // Carousel: advance every 5 seconds
    m_carouselTimer->setInterval(5000);
    connect(m_carouselTimer, &QTimer::timeout, this, [this]() {
        if (m_screenshotPixmaps.size() > 1 && m_currentScreenshotIndex >= 0) {
            int next = (m_currentScreenshotIndex + 1) % m_screenshotPixmaps.size();
            showScreenshot(next);
        }
    });

    // Resume carousel after 1 minute of inactivity
    m_carouselResumeTimer->setSingleShot(true);
    m_carouselResumeTimer->setInterval(60000);
    connect(m_carouselResumeTimer, &QTimer::timeout, this, [this]() {
        startCarousel();
    });

    connect(m_scrollArea->verticalScrollBar(), &QScrollBar::valueChanged, this, [this]() {
        stopCarousel();
        m_carouselResumeTimer->start();
    });
}

QWidget *ContentDetailPage::buildSourceSwitch()
{
    // 外层容器负责与内容区对齐的边距，避免分段控件轨道背景被拉满整行
    QWidget *row = new QWidget(this);
    QHBoxLayout *rowLayout = new QHBoxLayout(row);
    rowLayout->setContentsMargins(20, 12, 20, 0);
    rowLayout->setSpacing(0);

    m_sourceSwitchBar = new SourceSwitchBar(row);
    m_sourceSwitchBar->hide();
    connect(m_sourceSwitchBar, &SourceSwitchBar::sourceSelected,
            this, &ContentDetailPage::switchToSource);
    rowLayout->addWidget(m_sourceSwitchBar);
    rowLayout->addStretch();

    return row;
}

void ContentDetailPage::switchToSource(const QString &source)
{
    if (source == m_modInfo.source)
        return;

    ModInfo view = switchModInfoSource(m_modInfo);
    if (view.source != source)
        return;

    // 版本/截图/前置等详情数据随源失效；本页按卡片数据展示，直接置空重建
    view.versionFiles.clear();
    view.screenshots.clear();
    view.dependencies.clear();

    // setModInfo 仅在 m_currentSource 为空时才跟随 info.source，这里须显式换源
    m_currentSource = view.source;
    setModInfo(view);
    updateFavoriteButtonIcon();
}

void ContentDetailPage::clearContent()
{
    if (m_contentLayout) {
        while (QLayoutItem *item = m_contentLayout->takeAt(0)) {
            if (item->widget()) {
                item->widget()->setVisible(false);
                item->widget()->deleteLater();
            }
            delete item;
        }
    }
    m_headerWidget = nullptr;
    m_iconLabel = nullptr;
    m_chineseNameLabel = nullptr;
    m_englishNameLabel = nullptr;
    m_descriptionLabel = nullptr;
    m_leftPanel = nullptr;
    m_installBtn = nullptr;
    m_versionCombo = nullptr;
    m_loaderCombo = nullptr;
    m_versionTypeCombo = nullptr;
    m_dependenciesContainer = nullptr;
    m_dependenciesLayout = nullptr;
    m_dependenciesSection = nullptr;
    m_downloadContainer = nullptr;
    m_downloadListLayout = nullptr;
    m_linksContainer = nullptr;
    m_linksLayout = nullptr;
    m_tagsContainer = nullptr;
    m_descriptionContainer = nullptr;
    m_descriptionBrowser = nullptr;
    m_downloadCards.clear();
    m_canonicalProjectId.clear();
    m_downloadCurrentPage = 0;
    m_downloadPaginationBar = nullptr;
    m_downloadPrevBtn = nullptr;
    m_downloadNextBtn = nullptr;
    m_downloadPageLabel = nullptr;
    m_downloadEmptyHint = nullptr;
    m_instanceGameVersion.clear();
    m_instanceLoaderType.clear();
    m_screenshotSection = nullptr;
    m_screenshotContainer = nullptr;
    m_screenshotLabel = nullptr;
    m_prevScreenshotBtn = nullptr;
    m_nextScreenshotBtn = nullptr;
    m_thumbnailStrip = nullptr;
    m_thumbScrollArea = nullptr;
    m_thumbScrollLeftBtn = nullptr;
    m_thumbScrollRightBtn = nullptr;
    m_screenshotUrls.clear();
    m_screenshotPixmaps.clear();
    m_currentScreenshotIndex = -1;
    m_carouselTimer->stop();
    m_carouselResumeTimer->stop();
}

void ContentDetailPage::setModInfo(const ModInfo &info)
{
    m_modInfo = info;
    m_forumResourceId = 0;
    m_forumResourceAuthorId = 0;
    m_forumResourceKind.clear();
    m_forumResourceName.clear();
    resetTranslation();

    if (m_sourceSwitchBar) {
        m_sourceSwitchBar->setVisible(info.isCrossSourceMerged());
        m_sourceSwitchBar->setActiveSource(info.source);
    }

    // 初始化来源（CurseForge / Modrinth）
    if (m_currentSource.isEmpty() && !m_modInfo.source.isEmpty())
    {
        m_currentSource = m_modInfo.source;
    }
    if (!m_modInfo.id.isEmpty() && !m_currentSource.isEmpty())
    {
        m_currentItemId = m_currentSource + ":" + m_modInfo.id;
    }

    clearContent();
    buildHeader();
    buildLeftSidebar();
    buildRightMain();
    loadIcon();
    updateAuthorBlock();

    // 实例里已装情况可能变了，重新识别下载列表三态
    startInstallStateCheck();

    // 先把界面建完再显示加载遮罩：遮罩会截取主窗口画面，
    // 若在半成品 UI 上 grab 容易触发重入绘制导致闪退
    if (m_loadingOverlay) {
        auto config = ContentTypeConfig::getConfig(m_contentType);
        m_loadingOverlay->showOverlay(tr("正在获取%1详情...").arg(config.displayName));
    }

    // 左侧「前置资源」等内容来自远端详情，随页面数据一起拉取
    fetchDetail();
}

void ContentDetailPage::setInstanceFilter(const QString &gameVersion, const QString &loaderType)
{
    // 资源包/数据包/光影包/世界没有加载器概念：丢弃实例加载器，
    // 否则版本会被一个永远匹配不上的加载器筛掉，下载列表整块空白
    const QString effectiveLoader = supportsLoaderFilter() ? loaderType : QString();

    m_instanceGameVersion = gameVersion;
    m_instanceLoaderType = effectiveLoader;

    if (m_versionCombo) m_versionCombo->blockSignals(true);
    if (m_loaderCombo) m_loaderCombo->blockSignals(true);

    if (m_versionCombo && !gameVersion.isEmpty()) {
        int idx = m_versionCombo->findText(gameVersion);
        if (idx < 0) {
            for (int i = 1; i < m_versionCombo->count(); ++i) {
                if (m_versionCombo->itemText(i).contains(gameVersion, Qt::CaseInsensitive)
                    || gameVersion.contains(m_versionCombo->itemText(i), Qt::CaseInsensitive)) {
                    idx = i;
                    break;
                }
            }
        }
        // 资源本身没列出该版本时也补进下拉，保证筛选真实生效（结果为无匹配版本）
        if (idx < 0) {
            m_versionCombo->addItem(gameVersion);
            idx = m_versionCombo->count() - 1;
        }
        m_versionCombo->setCurrentIndex(idx);
    }
    if (m_loaderCombo && !effectiveLoader.isEmpty()) {
        QString lower = effectiveLoader.toLower();
        for (int i = 0; i < m_loaderCombo->count(); ++i) {
            if (m_loaderCombo->itemText(i).toLower().contains(lower)) {
                m_loaderCombo->setCurrentIndex(i);
                break;
            }
        }
    }

    if (m_versionCombo) m_versionCombo->blockSignals(false);
    if (m_loaderCombo) m_loaderCombo->blockSignals(false);

    // 立即按带入的实例筛选刷新下载列表
    if (!gameVersion.isEmpty() || !effectiveLoader.isEmpty()) {
        m_downloadCurrentPage = 0;
        applyDownloadFilter();
    }
}

void ContentDetailPage::setInstancePath(const QString &instancePath)
{
    if (m_instancePath == instancePath)
        return;
    m_instancePath = instancePath;
    startInstallStateCheck();
}

bool ContentDetailPage::supportsInstallStateCheck() const
{
    // 整合包/数据包/世界安装形态特殊（整个实例 / 存档子目录 / 解压文件夹），不做文件级比对
    return m_contentType == ContentType::Mod
           || m_contentType == ContentType::ResourcePack
           || m_contentType == ContentType::ShaderPack;
}

QString ContentDetailPage::installCheckFolder() const
{
    if (m_instancePath.isEmpty())
        return QString();
    return m_instancePath + "/" + ContentTypeConfig::getConfig(m_contentType).folderName;
}

QStringList ContentDetailPage::installCheckNameFilters() const
{
    if (m_contentType == ContentType::Mod)
        return QStringList() << QStringLiteral("*.jar") << QStringLiteral("*.jar.disabled");
    return QStringList() << QStringLiteral("*.zip");   // 资源包/光影包都是 zip 压缩包
}

QString ContentDetailPage::currentProjectId() const
{
    return m_canonicalProjectId.isEmpty() ? m_modInfo.id : m_canonicalProjectId;
}

void ContentDetailPage::startInstallStateCheck()
{
    // 未筛选实例时无从比对，保持普通下载按钮
    if (!supportsInstallStateCheck() || m_instancePath.isEmpty() || m_modInfo.id.isEmpty())
        return;

    // 同一实例已有扫描结果或扫描已在途：扫描数据与来源无关，可直接复用；
    // 但匹配数据分来源，换源后只需重发一次匹配
    if (m_checkInstancePath == m_instancePath
        && (m_scanRequested || !m_installedMods.mods.isEmpty())) {
        const QString source = m_currentSource.isEmpty() ? m_modInfo.source : m_currentSource;
        if (!m_scanRequested && m_matchedSource != source)
            issueProjectMatch();
        applyInstallStates();
        return;
    }

    ++m_checkGeneration;
    m_pendingScanGeneration = m_checkGeneration;
    m_checkInstancePath = m_instancePath;
    m_scanRequested = true;
    m_matchedSource.clear();
    m_installedMods = LocalModList();
    m_hashMatches.clear();
    m_cfFingerprintModIds.clear();

    if (!m_installScanner) {
        m_installScanner = new ModScanner(this);
        connect(m_installScanner, &ModScanner::scanCompleted,
                this, &ContentDetailPage::onInstallScanCompleted);
        connect(m_installScanner, &ModScanner::scanFailed, this, [this](const QString &) {
            m_scanRequested = false;
            // 扫描失败不打扰用户，按钮维持普通下载状态
        });
    }
    m_installScanner->scanFolderFingerprints(installCheckFolder(), installCheckNameFilters());
}

void ContentDetailPage::onInstallScanCompleted(const LocalModList &list)
{
    m_scanRequested = false;
    if (m_checkGeneration != m_pendingScanGeneration)
        return;   // 过期的扫描结果（实例或资源已切换）
    m_installedMods = list;

    if (list.mods.isEmpty()) {
        applyInstallStates();
        return;
    }

    issueProjectMatch();
}

void ContentDetailPage::issueProjectMatch()
{
    if (m_installedMods.mods.isEmpty())
        return;

    const QString source = m_currentSource.isEmpty() ? m_modInfo.source : m_currentSource;
    m_matchedSource = source;

    // 方块盒子源没有哈希 / 指纹匹配接口：只按本地文件名精确比对
    if (source == QLatin1String("blockbox")) {
        m_hashMatches.clear();
        m_cfFingerprintModIds.clear();
        applyInstallStates();
        return;
    }

    // 按当前来源批量匹配在线项目（Modrinth 走 SHA-1，CurseForge 走 MurmurHash2 指纹）
    if (source == QLatin1String("curseforge")) {
        m_hashMatches.clear();
        QList<quint32> fps;
        for (const ModInfo &mod : m_installedMods.mods)
            if (mod.curseforgeHash != 0)
                fps.append(mod.curseforgeHash);
        if (!fps.isEmpty())
            m_curseforgeAPI->fingerprintMods(fps);
        else
            applyInstallStates();
    } else {
        m_cfFingerprintModIds.clear();
        QStringList sha1s;
        for (const ModInfo &mod : m_installedMods.mods)
            if (!mod.sha1Hash.isEmpty())
                sha1s.append(mod.sha1Hash);
        if (!sha1s.isEmpty())
            m_modrinthAPI->matchHashes(sha1s);
        else
            applyInstallStates();
    }
}

void ContentDetailPage::setCardAction(DownloadCardEntry &entry, CardAction action,
                                      const QStringList &oldFilePaths)
{
    entry.action = action;
    entry.oldFilePaths = oldFilePaths;

    QPushButton *btn = entry.actionBtn;
    if (!btn)
        return;

    switch (action) {
    case ActionInstalled:
        btn->setEnabled(false);
        btn->setObjectName("modDetailInstalledBtn");
        btn->setIcon(IconHelper::loadColoredIcon(":/Images/Icons/check.svg", QColor("#ffffff"), 18));
        btn->setToolTip(tr("已安装"));
        btn->setCursor(Qt::ArrowCursor);
        break;
    case ActionConvert:
        btn->setEnabled(true);
        btn->setObjectName("modDetailDownloadBtn");
        btn->setIcon(IconHelper::loadColoredIcon(":/Images/Icons/convert.svg", QColor("#ffffff"), 18));
        btn->setToolTip(tr("已安装其他版本，点击转换到此版本"));
        btn->setCursor(Qt::PointingHandCursor);
        break;
    case ActionDownload:
    default:
        btn->setEnabled(true);
        btn->setObjectName("modDetailDownloadBtn");
        btn->setIcon(IconHelper::loadColoredIcon(":/Images/Icons/download.svg", QColor("#ffffff"), 18));
        btn->setToolTip(tr("下载"));
        btn->setCursor(Qt::PointingHandCursor);
        break;
    }

    // objectName 变了要让 QSS 重新生效
    btn->style()->unpolish(btn);
    btn->style()->polish(btn);
    btn->update();
}

void ContentDetailPage::applyInstallStates()
{
    if (m_installedMods.mods.isEmpty() || m_checkInstancePath != m_instancePath)
        return;

    const QString source = m_currentSource.isEmpty() ? m_modInfo.source : m_currentSource;
    const bool isCurseforge = (source == QLatin1String("curseforge"));
    const QString projectId = currentProjectId();

    QSet<QString> localSha1s;
    QSet<quint32> localFps;
    QStringList installedFilesOfProject;   // 该项目在实例中已装的文件（转换时替换掉）
    for (const ModInfo &mod : m_installedMods.mods) {
        if (!mod.sha1Hash.isEmpty())
            localSha1s.insert(mod.sha1Hash.toLower());
        if (mod.curseforgeHash != 0)
            localFps.insert(mod.curseforgeHash);
        if (isCurseforge) {
            if (mod.curseforgeHash != 0 && m_cfFingerprintModIds.value(mod.curseforgeHash) == projectId)
                installedFilesOfProject << mod.filePath;
        } else {
            const ModVersionFile matched = m_hashMatches.value(mod.sha1Hash.toLower());
            if (!matched.projectId.isEmpty() && matched.projectId == projectId)
                installedFilesOfProject << mod.filePath;
        }
    }

    for (int i = 0; i < m_downloadCards.size(); ++i) {
        DownloadCardEntry &entry = m_downloadCards[i];
        const ModVersionFile &vf = entry.vf;

        // 精确匹配纯本地即可判断：哈希/指纹一致说明就是这个文件
        bool exactInstalled = false;
        if (isCurseforge) {
            exactInstalled = (!vf.sha1.isEmpty() && localSha1s.contains(vf.sha1.toLower()))
                             || (vf.murmur2 != 0 && localFps.contains(vf.murmur2));
        } else {
            exactInstalled = !vf.sha1.isEmpty() && localSha1s.contains(vf.sha1.toLower());
        }

        if (exactInstalled)
            setCardAction(entry, ActionInstalled);
        else if (!installedFilesOfProject.isEmpty())
            setCardAction(entry, ActionConvert, installedFilesOfProject);
        else
            setCardAction(entry, ActionDownload);
    }
}

void ContentDetailPage::setCurrentSource(const QString &source)
{
    m_currentSource = source;
    if (!m_modInfo.id.isEmpty() && !m_currentSource.isEmpty())
    {
        m_currentItemId = m_currentSource + ":" + m_modInfo.id;
    }
    updateFavoriteButtonIcon();
}

void ContentDetailPage::setReturnFolderId(const QString &folderId)
{
    m_returnFolderId = folderId;
}

void ContentDetailPage::refreshFavoriteState()
{
    updateFavoriteButtonIcon();
}

void ContentDetailPage::updateFavoriteButtonIcon()
{
    if (!m_favoriteBtn)
    {
        return;
    }

    if (m_modInfo.id.isEmpty() || m_currentSource.isEmpty())
    {
        m_currentItemId.clear();
    }
    else
    {
        m_currentItemId = m_currentSource + ":" + m_modInfo.id;
    }

    QList<QString> containingFolders = FavoritesManager::instance()->foldersContaining(m_currentItemId);
    bool isFav = !containingFolders.isEmpty();

    QColor iconColor = isFav ? QColor("#ffc107") : QColor("#888888");
    m_favoriteBtn->setIcon(IconHelper::loadColoredIcon(":/Images/Icons/star.svg", iconColor, 20));
    m_favoriteBtn->setToolTip(isFav ? tr("已收藏，点击管理") : tr("加入收藏夹"));
}

void ContentDetailPage::showFavoriteMenu()
{
    if (m_currentItemId.isEmpty() || m_modInfo.id.isEmpty())
    {
        NotificationManager::showInfo(this, tr("当前资源尚未加载完成，无法收藏"));
        return;
    }

    QList<FavoriteFolder> folders = FavoritesManager::instance()->folders();
    QList<QString> containingIds = FavoritesManager::instance()->foldersContaining(m_currentItemId);

    QMenu menu(this);
    menu.setWindowTitle(tr("收藏到分组"));

    if (folders.isEmpty())
    {
        menu.addAction(tr("暂无收藏夹"))->setEnabled(false);
    }
    else
    {
        for (const FavoriteFolder &f : folders)
        {
            bool contains = containingIds.contains(f.id);
            QString label = f.name + (contains ? QStringLiteral("  ✓") : QString());
            QAction *act = menu.addAction(label);
            act->setCheckable(true);
            act->setChecked(contains);
            act->setData(f.id);
        }
    }

    menu.addSeparator();
    QAction *newFolderAct = menu.addAction(tr("新建收藏夹..."));

    QAction *chosen = menu.exec(m_favoriteBtn->mapToGlobal(QPoint(0, m_favoriteBtn->height() + 4)));
    if (!chosen)
    {
        return;
    }

    if (chosen == newFolderAct)
    {
        // 复用 MainWindow 的对话框逻辑：触发信号让 MainWindow 弹窗
        emit addToFavoritesRequested(m_modInfo, m_contentType, m_currentSource);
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
        FavoritesManager::instance()->removeFavorite(folderId, m_currentItemId);
    }
    else
    {
        FavoritesManager::instance()->addFavorite(folderId, m_modInfo, m_contentType, m_currentSource);
    }
    updateFavoriteButtonIcon();
}

void ContentDetailPage::buildHeader()
{
    // 顶部信息区（大图标＋名称＋简介＋收藏按钮）包进卡片，内边距由布局给出
    m_headerWidget = new QWidget();
    m_headerWidget->setObjectName("modDetailHeader");
    QHBoxLayout *headerLayout = new QHBoxLayout(m_headerWidget);
    headerLayout->setContentsMargins(20, 20, 20, 20);
    headerLayout->setSpacing(20);

    m_iconLabel = new QLabel();
    m_iconLabel->setObjectName("modDetailIcon");
    m_iconLabel->setFixedSize(64, 64);
    m_iconLabel->setAlignment(Qt::AlignCenter);
    QPixmap placeholder(64, 64);
    placeholder.fill(QColor("#e8e8e8"));
    m_iconLabel->setPixmap(placeholder);
    headerLayout->addWidget(m_iconLabel);

    QWidget *nameWidget = new QWidget();
    QVBoxLayout *nameLayout = new QVBoxLayout(nameWidget);
    nameLayout->setContentsMargins(0, 0, 0, 0);
    nameLayout->setSpacing(4);

    QString displayName = m_modInfo.chineseName.isEmpty()
        ? m_modInfo.name
        : m_modInfo.chineseName;

    m_chineseNameLabel = new QLabel(displayName);
    m_chineseNameLabel->setObjectName("modDetailChineseName");
    nameLayout->addWidget(m_chineseNameLabel);

    QString engName = m_modInfo.englishName.isEmpty() ? m_modInfo.name : m_modInfo.englishName;
    if (!m_modInfo.chineseName.isEmpty() && engName == m_modInfo.name) {
        engName = m_modInfo.name;
    }
    m_englishNameLabel = new QLabel(engName);
    m_englishNameLabel->setObjectName("modDetailEnglishName");
    nameLayout->addWidget(m_englishNameLabel);

    m_descriptionLabel = new QLabel(m_modInfo.description);
    m_descriptionLabel->setObjectName("modDetailDesc");
    m_descriptionLabel->setWordWrap(true);
    nameLayout->addWidget(m_descriptionLabel);

    headerLayout->addWidget(nameWidget, 1);

    // 收藏按钮
    m_favoriteBtn = new QPushButton(m_headerWidget);
    m_favoriteBtn->setObjectName("contentFavoriteBtn");
    m_favoriteBtn->setCursor(Qt::PointingHandCursor);
    m_favoriteBtn->setToolTip(tr("加入收藏夹"));
    m_favoriteBtn->setFixedSize(40, 40);
    m_favoriteBtn->setIconSize(QSize(20, 20));
    // 颜色交给 style.qss 的 #contentFavoriteBtn（随明暗主题），不要再内联写死白底
    connect(m_favoriteBtn, &QPushButton::clicked, this, &ContentDetailPage::showFavoriteMenu);
    headerLayout->addWidget(m_favoriteBtn);

    m_contentLayout->addWidget(m_headerWidget);
    updateFavoriteButtonIcon();
}

void ContentDetailPage::buildLeftSidebar()
{
    m_leftPanel = new QWidget();
    m_leftPanel->setObjectName("modDetailLeftPanel");
    m_leftPanel->setAttribute(Qt::WA_StyledBackground);

    QVBoxLayout *leftLayout = new QVBoxLayout(m_leftPanel);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(16);

    // 一键安装放在筛选、版本列表之上：进详情页第一眼就能完成"装好能用"的操作
    buildInstallBlock(leftLayout);
    buildAuthorBlock(leftLayout);
    buildFilterBlock(leftLayout);
    buildDependenciesBlock(leftLayout);
    buildDownloadListBlock(leftLayout);
    leftLayout->addStretch();
}

void ContentDetailPage::buildInstallBlock(QVBoxLayout *parentLayout)
{
    auto config = ContentTypeConfig::getConfig(m_contentType);
    // 整合包不是往实例里塞文件：装了就是新建一个实例
    const bool isModpack = (m_contentType == ContentType::Modpack);

    QWidget *section = new QWidget();
    section->setObjectName("modDetailSection");
    QVBoxLayout *sectionLayout = new QVBoxLayout(section);
    sectionLayout->setContentsMargins(12, 12, 12, 12);
    sectionLayout->setSpacing(10);

    QLabel *title = new QLabel(tr("快捷安装"));
    title->setObjectName("modDetailSectionTitle");
    sectionLayout->addWidget(title);

    m_installBtn = new QPushButton(isModpack ? tr("一键安装最新版（新建实例）")
                                             : tr("一键安装最新正式版"));
    m_installBtn->setObjectName("modDetailInstallBtn");
    m_installBtn->setCursor(Qt::PointingHandCursor);
    m_installBtn->setMinimumHeight(42);
    m_installBtn->setStyleSheet(StyleKit::primaryButton());
    m_installBtn->setIcon(IconHelper::loadColoredIcon(
        ":/Images/Icons/download.svg", QColor("#ffffff"), 18));
    m_installBtn->setIconSize(QSize(18, 18));
    m_installBtn->setToolTip(isModpack
                                 ? tr("下载最新正式版并装成一个新实例（自带游戏版本、加载器与全部模组）")
                                 : tr("安装与当前实例匹配的最新正式版，并自动安装它必需的%1")
                                       .arg(config.displayName));
    connect(m_installBtn, &QPushButton::clicked, this, [this]() {
        // 短时间内避免连点造成两套安装流程并行
        m_installBtn->setEnabled(false);
        QPushButton *btn = m_installBtn;
        QTimer::singleShot(2500, btn, [btn]() { btn->setEnabled(true); });
        emit installLatestRequested(m_modInfo);
    });
    sectionLayout->addWidget(m_installBtn);

    QLabel *hint = new QLabel(isModpack
                                  ? tr("自动下载整合包并新建实例，不用先选实例；装好后在实例列表里启动")
                                  : tr("自动安装最新正式版及它必需的%1到当前实例")
                                        .arg(config.displayName));
    hint->setWordWrap(true);
    hint->setStyleSheet(StyleKit::mutedLabel());
    sectionLayout->addWidget(hint);

    parentLayout->addWidget(section);
}

void ContentDetailPage::buildAuthorBlock(QVBoxLayout *parentLayout)
{
    m_authorSection = new QWidget();
    m_authorSection->setObjectName("modDetailSection");
    auto *sectionLayout = new QVBoxLayout(m_authorSection);
    sectionLayout->setContentsMargins(12, 12, 12, 12);
    sectionLayout->setSpacing(8);

    auto *title = new QLabel(tr("作者操作"));
    title->setObjectName("modDetailSectionTitle");
    sectionLayout->addWidget(title);

    m_uploadVersionButton = new QPushButton(tr("上传新版本"), m_authorSection);
    m_uploadVersionButton->setObjectName("forumGhostButton");
    m_uploadVersionButton->setCursor(Qt::PointingHandCursor);
    m_uploadVersionButton->setMinimumHeight(36);
    connect(m_uploadVersionButton, &QPushButton::clicked,
            this, &ContentDetailPage::uploadNewResourceVersion);
    sectionLayout->addWidget(m_uploadVersionButton);

    auto *hint = new QLabel(tr("选好新版本文件并填好版本信息后，这里和资源列表会马上看到最新版"), m_authorSection);
    hint->setWordWrap(true);
    hint->setStyleSheet(StyleKit::mutedLabel());
    sectionLayout->addWidget(hint);

    m_authorSection->setVisible(false);
    parentLayout->addWidget(m_authorSection);
}

void ContentDetailPage::buildRightMain()
{
    QWidget *rightPanel = new QWidget();
    rightPanel->setObjectName("modDetailRightPanel");
    QVBoxLayout *rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(16);

    buildScreenshotBlock(rightLayout);
    buildLinksBlock(rightLayout);
    buildTagsBlock(rightLayout);
    buildDescriptionBlock(rightLayout);
    rightLayout->addStretch();

    QWidget *mainBody = new QWidget();
    mainBody->setObjectName("modDetailBody");
    QHBoxLayout *bodyLayout = new QHBoxLayout(mainBody);
    bodyLayout->setContentsMargins(0, 0, 0, 0);
    bodyLayout->setSpacing(16);

    bodyLayout->addWidget(m_leftPanel, 3);
    bodyLayout->addWidget(rightPanel, 7);

    m_contentLayout->addWidget(mainBody, 1);
}

/**
 * @brief 该类资源是否存在"加载器"概念
 *
 * 只有模组与整合包按加载器（forge/fabric/neoforge/quilt）区分版本；
 * 资源包、数据包、光影包、世界与加载器无关（Modrinth 侧其版本 loaders 为
 * "minecraft" 或为空），若仍显示加载器筛选并按实例加载器过滤，会把下载
 * 列表里的版本全部筛掉。
 */
bool ContentDetailPage::supportsLoaderFilter() const
{
    return m_contentType == ContentType::Mod || m_contentType == ContentType::Modpack;
}

void ContentDetailPage::buildFilterBlock(QVBoxLayout *parentLayout)
{
    QWidget *section = new QWidget();
    section->setObjectName("modDetailSection");
    QVBoxLayout *sectionLayout = new QVBoxLayout(section);
    sectionLayout->setContentsMargins(12, 12, 12, 12);
    sectionLayout->setSpacing(10);

    QLabel *title = new QLabel(tr("筛选选项"));
    title->setObjectName("modDetailSectionTitle");
    sectionLayout->addWidget(title);

    m_versionCombo = new QComboBox();
    m_versionCombo->setObjectName("modDetailCombo");
    m_versionCombo->addItem(tr("全部版本"));
    for (const QString &v : m_modInfo.gameVersions)
        m_versionCombo->addItem(v);
    sectionLayout->addWidget(m_versionCombo);

    // 只有模组/整合包才显示加载器筛选：资源包等类型的版本没有加载器，
    // 显示出来只会把实例加载器（如 fabric）套上去，导致下载列表全被筛空
    if (supportsLoaderFilter()) {
        m_loaderCombo = new QComboBox();
        m_loaderCombo->setObjectName("modDetailCombo");
        m_loaderCombo->addItem(tr("全部加载器"));
        QStringList commonLoaders = {"forge", "fabric", "neoforge", "quilt"};
        for (const QString &l : commonLoaders)
            m_loaderCombo->addItem(l);
        sectionLayout->addWidget(m_loaderCombo);
    }

    m_versionTypeCombo = new QComboBox();
    m_versionTypeCombo->setObjectName("modDetailCombo");
    m_versionTypeCombo->addItem(tr("全部"));
    m_versionTypeCombo->addItem(tr("正式版"));
    m_versionTypeCombo->addItem(tr("测试版"));
    m_versionTypeCombo->addItem(tr("Alpha"));
    sectionLayout->addWidget(m_versionTypeCombo);

    connect(m_versionCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this]() { applyDownloadFilter(); });
    if (m_loaderCombo) {
        connect(m_loaderCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, [this]() { applyDownloadFilter(); });
    }
    connect(m_versionTypeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this]() { applyDownloadFilter(); });

    parentLayout->addWidget(section);
}

void ContentDetailPage::buildDependenciesBlock(QVBoxLayout *parentLayout)
{
    auto config = ContentTypeConfig::getConfig(m_contentType);

    m_dependenciesSection = new QWidget();
    m_dependenciesSection->setObjectName("modDetailSection");
    QVBoxLayout *sectionLayout = new QVBoxLayout(m_dependenciesSection);
    sectionLayout->setContentsMargins(12, 12, 12, 12);
    sectionLayout->setSpacing(8);

    QLabel *title = new QLabel(tr("前置%1").arg(config.displayName));
    title->setObjectName("modDetailSectionTitle");
    sectionLayout->addWidget(title);

    m_dependenciesContainer = new QWidget();
    m_dependenciesLayout = new QVBoxLayout(m_dependenciesContainer);
    m_dependenciesLayout->setContentsMargins(0, 0, 0, 0);
    m_dependenciesLayout->setSpacing(6);
    sectionLayout->addWidget(m_dependenciesContainer);

    parentLayout->addWidget(m_dependenciesSection);

    // 详情还没回来时整块隐藏（详情返回后由 refreshDependencies() 决定显示与否）
    refreshDependencies();
}

void ContentDetailPage::refreshDependencies()
{
    if (!m_dependenciesSection || !m_dependenciesLayout)
        return;

    while (QLayoutItem *item = m_dependenciesLayout->takeAt(0)) {
        if (QWidget *w = item->widget()) {
            w->setVisible(false);
            w->deleteLater();
        }
        delete item;
    }

    if (m_modInfo.dependencies.isEmpty()) {
        m_dependenciesSection->setVisible(false);
        return;
    }

    for (const ModDependency &dep : m_modInfo.dependencies) {
        const bool resolved = m_depResolved.contains(dep.name);
        const ModInfo depInfo = resolved ? m_depResolved.value(dep.name) : ModInfo();
        const bool clickable = resolved
                               && !depInfo.id.isEmpty()
                               && !depInfo.source.isEmpty();
        const QString displayName = (resolved && !depInfo.name.isEmpty())
                                        ? depInfo.name
                                        : dep.name;

        QWidget *depCard = new QWidget();
        depCard->setObjectName("modDetailDepCard");
        depCard->setProperty("depRequired", dep.isRequired);
        depCard->setAttribute(Qt::WA_StyledBackground);
        if (clickable) {
            // 点击卡片跳转到该前置资源的详情页
            depCard->setCursor(Qt::PointingHandCursor);
            depCard->setToolTip(tr("点击查看「%1」详情").arg(displayName));
            depCard->setProperty("depName", dep.name);
            depCard->installEventFilter(this);
        }

        QHBoxLayout *depLayout = new QHBoxLayout(depCard);
        depLayout->setContentsMargins(8, 6, 8, 6);
        depLayout->setSpacing(8);

        QLabel *iconLabel = new QLabel();
        iconLabel->setObjectName("modDetailDepIcon");
        iconLabel->setFixedSize(28, 28);
        iconLabel->setAlignment(Qt::AlignCenter);
        depLayout->addWidget(iconLabel);

        QVBoxLayout *textLayout = new QVBoxLayout();
        textLayout->setContentsMargins(0, 0, 0, 0);
        textLayout->setSpacing(2);

        QLabel *nameLabel = new QLabel(displayName);
        nameLabel->setObjectName("modDetailDepName");
        nameLabel->setToolTip(displayName);
        nameLabel->setWordWrap(true);
        textLayout->addWidget(nameLabel);

        if (resolved && !depInfo.source.isEmpty()) {
            QLabel *sourceLabel = new QLabel(depInfo.source == QStringLiteral("curseforge")
                                                 ? QStringLiteral("CurseForge")
                                                 : QStringLiteral("Modrinth"));
            sourceLabel->setObjectName("modDetailDepSource");
            textLayout->addWidget(sourceLabel);
        }

        depLayout->addLayout(textLayout, 1);

        QLabel *tagLabel = new QLabel(dep.isRequired ? tr("必备") : tr("可选"));
        tagLabel->setObjectName("modDetailDepTag");
        depLayout->addWidget(tagLabel, 0, Qt::AlignTop);

        if (resolved)
            loadDepIcon(iconLabel, depInfo.iconUrl);

        m_dependenciesLayout->addWidget(depCard);
    }

    m_dependenciesSection->setVisible(true);
}

void ContentDetailPage::loadDepIcon(QLabel *iconLabel, const QString &iconUrl)
{
    if (!iconLabel)
        return;

    const QString cacheKey = QString("dep_icon:%1").arg(iconUrl);
    QPixmap cached;
    if (!iconUrl.isEmpty() && QPixmapCache::find(cacheKey, &cached)) {
        iconLabel->setPixmap(cached);
        return;
    }

    // 统一走 McimHelper::loadImage：镜像把图片请求返回成网页时会自动换原始地址重试，
    // 实在拿不到（或本来就没有图标）才画一个圆角占位块
    McimHelper::loadImage(sharedDetailNAM(), iconLabel, iconUrl, QSize(28, 28),
                          iconUrl.isEmpty() ? QString() : cacheKey,
                          [](QLabel *label) {
        QPixmap placeholder(28, 28);
        placeholder.fill(Qt::transparent);
        QPainter painter(&placeholder);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0, 0, 0, 22));
        painter.drawRoundedRect(placeholder.rect(), 8, 8);
        painter.end();
        label->setPixmap(placeholder);
    });
}
void ContentDetailPage::resolveDependencyInfos()
{
    if (!m_curseforgeAPI || !m_modrinthAPI || m_modInfo.dependencies.isEmpty())
        return;

    const QString source = m_currentSource.isEmpty() ? m_modInfo.source : m_currentSource;
    const bool knownSource = (source == QStringLiteral("curseforge")
                              || source == QStringLiteral("modrinth"));
    if (!knownSource)
        return;

    QStringList ids;
    for (const ModDependency &dep : m_modInfo.dependencies) {
        if (dep.name.isEmpty() || m_depResolved.contains(dep.name)
            || m_depResolvingIds.contains(dep.name))
            continue;
        ids.append(dep.name);
    }
    if (ids.isEmpty())
        return;

    m_depResolvingIds = ids;
    if (source == QStringLiteral("curseforge"))
        m_curseforgeAPI->fetchModsByIds(ids);
    else
        m_modrinthAPI->fetchProjectsByIds(ids);
}

void ContentDetailPage::onDependencyInfosResolved(const QList<ModInfo> &infos)
{
    m_depResolvingIds.clear();
    if (infos.isEmpty())
        return;

    for (const ModInfo &info : infos) {
        if (!info.id.isEmpty())
            m_depResolved.insert(info.id, info);
    }
    refreshDependencies();
}

void ContentDetailPage::buildDownloadListBlock(QVBoxLayout *parentLayout)
{
    QWidget *section = new QWidget();
    section->setObjectName("modDetailSection");
    QVBoxLayout *sectionLayout = new QVBoxLayout(section);
    sectionLayout->setContentsMargins(12, 12, 12, 12);
    sectionLayout->setSpacing(8);

    auto config = ContentTypeConfig::getConfig(m_contentType);
    QLabel *title = new QLabel(config.downloadLabel);
    title->setObjectName("modDetailSectionTitle");
    sectionLayout->addWidget(title);

    m_downloadContainer = new QWidget();
    m_downloadListLayout = new QVBoxLayout(m_downloadContainer);
    m_downloadListLayout->setContentsMargins(0, 0, 0, 0);
    m_downloadListLayout->setSpacing(6);

    const bool hasAnyVersion = !m_modInfo.versionFiles.isEmpty()
                               || !m_modInfo.latestVersion.isEmpty()
                               || !m_modInfo.downloadUrl.isEmpty();
    if (hasAnyVersion) {
        if (m_modInfo.versionFiles.isEmpty()) {
            ModVersionFile vf;
            vf.version = m_modInfo.latestVersion;
            vf.gameVersions = m_modInfo.gameVersions;
            vf.loaders = m_modInfo.loaders;
            vf.downloadUrl = m_modInfo.downloadUrl;
            m_downloadListLayout->addWidget(createDownloadCard(vf));
        } else {
            for (const ModVersionFile &vf : m_modInfo.versionFiles)
                m_downloadListLayout->addWidget(createDownloadCard(vf));
        }
    }

    sectionLayout->addWidget(m_downloadContainer);

    m_downloadEmptyHint = new QLabel(tr("没有符合当前筛选条件的版本"));
    m_downloadEmptyHint->setObjectName("modDetailEmptyHint");
    m_downloadEmptyHint->setWordWrap(true);
    if (!hasAnyVersion) {
        m_downloadEmptyHint->setText(
            m_currentSource == QLatin1String("blockbox") ? tr("还没有可下载的版本，作者上传后这里会出现")
                                                         : tr("暂时没有可下载的版本"));
        m_downloadEmptyHint->show();
    } else {
        m_downloadEmptyHint->hide();
    }
    sectionLayout->addWidget(m_downloadEmptyHint);

    // 分页控制栏（微透明玻璃态卡片，与资源列表页底部翻页栏一致）
    m_downloadPaginationBar = new QWidget();
    m_downloadPaginationBar->setObjectName("modPaginationBar");
    QHBoxLayout *paginationLayout = new QHBoxLayout(m_downloadPaginationBar);
    paginationLayout->setContentsMargins(14, 8, 14, 8);
    paginationLayout->setSpacing(6);

    m_downloadPrevBtn = new QPushButton();
    m_downloadPrevBtn->setObjectName("modDetailPageBtn");
    m_downloadPrevBtn->setFixedSize(28, 28);
    m_downloadPrevBtn->setCursor(Qt::PointingHandCursor);
    m_downloadPrevBtn->setEnabled(false);
    connect(m_downloadPrevBtn, &QPushButton::clicked, this, &ContentDetailPage::onDownloadPrevPage);

    m_downloadPageLabel = new QLabel();
    m_downloadPageLabel->setObjectName("modDetailPageLabel");
    m_downloadPageLabel->setAlignment(Qt::AlignCenter);

    m_downloadNextBtn = new QPushButton();
    m_downloadNextBtn->setObjectName("modDetailPageBtn");
    m_downloadNextBtn->setFixedSize(28, 28);
    m_downloadNextBtn->setCursor(Qt::PointingHandCursor);
    m_downloadNextBtn->setEnabled(false);
    connect(m_downloadNextBtn, &QPushButton::clicked, this, &ContentDetailPage::onDownloadNextPage);

    paginationLayout->addStretch();
    paginationLayout->addWidget(m_downloadPrevBtn);
    paginationLayout->addWidget(m_downloadPageLabel);
    paginationLayout->addWidget(m_downloadNextBtn);
    paginationLayout->addStretch();

    m_downloadPaginationBar->hide();
    sectionLayout->addWidget(m_downloadPaginationBar);

    parentLayout->addWidget(section);
}

QWidget *ContentDetailPage::createDownloadCard(const ModVersionFile &vf)
{
    QWidget *card = new QWidget();
    card->setObjectName("modDetailDownloadCard");
    QHBoxLayout *cardLayout = new QHBoxLayout(card);
    cardLayout->setContentsMargins(10, 8, 10, 8);
    cardLayout->setSpacing(10);

    QWidget *infoWidget = new QWidget();
    QVBoxLayout *infoLayout = new QVBoxLayout(infoWidget);
    infoLayout->setContentsMargins(0, 0, 0, 0);
    infoLayout->setSpacing(4);

    QLabel *verLabel = new QLabel(vf.version.isEmpty() ? tr("最新版本") : vf.version);
    verLabel->setObjectName("modDetailDownloadVer");
    infoLayout->addWidget(verLabel);

    QWidget *chipRow = new QWidget();
    QHBoxLayout *chipLayout = new QHBoxLayout(chipRow);
    chipLayout->setContentsMargins(0, 0, 0, 0);
    chipLayout->setSpacing(4);
    if (!vf.releaseType.isEmpty()) {
        QLabel *typeBadge = new QLabel();
        if (vf.releaseType == "beta") {
            typeBadge->setText(tr("测试版"));
            typeBadge->setObjectName("modDetailVersionBadge-beta");
        } else if (vf.releaseType == "alpha") {
            typeBadge->setText("Alpha");
            typeBadge->setObjectName("modDetailVersionBadge-alpha");
        } else {
            typeBadge->setText(tr("正式版"));
            typeBadge->setObjectName("modDetailVersionBadge-release");
        }
        typeBadge->setProperty("cardRole", "chip");
        chipLayout->addWidget(typeBadge);
    }
    if (!vf.gameVersions.isEmpty())
        chipLayout->addWidget(createChip(vf.gameVersions.first()));
    if (!vf.loaders.isEmpty())
        chipLayout->addWidget(createChip(vf.loaders.first()));
    chipLayout->addStretch();
    infoLayout->addWidget(chipRow);

    cardLayout->addWidget(infoWidget, 1);

    QPushButton *dlBtn = new QPushButton();
    dlBtn->setObjectName("modDetailDownloadBtn");
    // 按钮底色就是主题色，图标必须用反白，否则与底色同色、看着像一块空白色块
    dlBtn->setIcon(IconHelper::loadColoredIcon(":/Images/Icons/download.svg",
                                               QColor("#ffffff"), 18));
    dlBtn->setIconSize(QSize(18, 18));
    dlBtn->setFixedSize(32, 32);
    // 整合包的下载动作其实是「装成一个新实例」，提示词跟实际行为对齐
    dlBtn->setToolTip(m_contentType == ContentType::Modpack ? tr("安装（新建实例）")
                                                            : tr("下载"));
    dlBtn->setCursor(Qt::PointingHandCursor);
    if (!vf.downloadUrl.isEmpty()) {
        // 点击时按最新安装状态分发（下载 / 转换 / 已安装不响应）
        const int entryIndex = m_downloadCards.size();
        connect(dlBtn, &QPushButton::clicked, this, [this, entryIndex, vf]() {
            if (entryIndex < 0 || entryIndex >= m_downloadCards.size())
                return;
            const DownloadCardEntry &entry = m_downloadCards.at(entryIndex);
            if (entry.action == ActionInstalled)
                return;
            if (entry.action == ActionConvert) {
                emit convertRequested(m_modInfo, entry.vf, entry.oldFilePaths);
                return;
            }
            emit downloadRequested(m_modInfo, vf);
        });
    }
    cardLayout->addWidget(dlBtn);

    DownloadCardEntry entry;
    entry.gameVersions = vf.gameVersions;
    entry.loaders = vf.loaders;
    entry.releaseType = vf.releaseType;
    entry.widget = card;
    entry.vf = vf;
    entry.actionBtn = dlBtn;
    m_downloadCards.append(entry);

    return card;
}

void ContentDetailPage::applyDownloadFilter()
{
    QString selectedVersion;
    QString selectedLoader;
    QString selectedType;
    if (m_versionCombo && m_versionCombo->currentIndex() > 0)
        selectedVersion = m_versionCombo->currentText();
    if (m_loaderCombo && m_loaderCombo->currentIndex() > 0)
        selectedLoader = m_loaderCombo->currentText();
    if (m_versionTypeCombo) {
        int typeIdx = m_versionTypeCombo->currentIndex();
        if (typeIdx == 1)
            selectedType = "release";
        else if (typeIdx == 2)
            selectedType = "beta";
        else if (typeIdx == 3)
            selectedType = "alpha";
    }

    // 先计算匹配的索引列表
    QList<int> matchedIndices;
    for (int i = 0; i < m_downloadCards.size(); ++i) {
        const DownloadCardEntry &entry = m_downloadCards[i];
        bool versionMatch = selectedVersion.isEmpty();
        if (!versionMatch) {
            for (const QString &gv : entry.gameVersions) {
                if (gv.contains(selectedVersion, Qt::CaseInsensitive)) {
                    versionMatch = true;
                    break;
                }
            }
        }
        bool loaderMatch = selectedLoader.isEmpty();
        if (!loaderMatch) {
            for (const QString &l : entry.loaders) {
                if (l.contains(selectedLoader, Qt::CaseInsensitive)) {
                    loaderMatch = true;
                    break;
                }
            }
        }
        bool typeMatch = selectedType.isEmpty() || entry.releaseType == selectedType;
        if (versionMatch && loaderMatch && typeMatch)
            matchedIndices.append(i);
    }

    // 分页：计算总页数并限制当前页
    int totalPages = (matchedIndices.size() + kDownloadPageSize - 1) / kDownloadPageSize;
    if (totalPages <= 0) totalPages = 1;
    if (m_downloadCurrentPage >= totalPages)
        m_downloadCurrentPage = totalPages - 1;
    if (m_downloadCurrentPage < 0)
        m_downloadCurrentPage = 0;

    int startIdx = m_downloadCurrentPage * kDownloadPageSize;
    int endIdx = qMin(startIdx + kDownloadPageSize, matchedIndices.size());

    // 构建当前页应显示的索引集合
    QSet<int> visibleSet;
    for (int i = startIdx; i < endIdx; ++i)
        visibleSet.insert(matchedIndices[i]);

    for (int i = 0; i < m_downloadCards.size(); ++i) {
        if (m_downloadCards[i].widget)
            m_downloadCards[i].widget->setVisible(visibleSet.contains(i));
    }

    if (m_downloadEmptyHint)
        m_downloadEmptyHint->setVisible(matchedIndices.isEmpty());

    updateDownloadPagination();
}

void ContentDetailPage::updateDownloadPagination()
{
    // 统计当前筛选后总条数
    QString selectedVersion;
    QString selectedLoader;
    QString selectedType;
    if (m_versionCombo && m_versionCombo->currentIndex() > 0)
        selectedVersion = m_versionCombo->currentText();
    if (m_loaderCombo && m_loaderCombo->currentIndex() > 0)
        selectedLoader = m_loaderCombo->currentText();
    if (m_versionTypeCombo) {
        int typeIdx = m_versionTypeCombo->currentIndex();
        if (typeIdx == 1) selectedType = "release";
        else if (typeIdx == 2) selectedType = "beta";
        else if (typeIdx == 3) selectedType = "alpha";
    }

    int totalMatched = 0;
    for (const DownloadCardEntry &entry : m_downloadCards) {
        bool vm = selectedVersion.isEmpty();
        if (!vm) {
            for (const QString &gv : entry.gameVersions) {
                if (gv.contains(selectedVersion, Qt::CaseInsensitive)) { vm = true; break; }
            }
        }
        bool lm = selectedLoader.isEmpty();
        if (!lm) {
            for (const QString &l : entry.loaders) {
                if (l.contains(selectedLoader, Qt::CaseInsensitive)) { lm = true; break; }
            }
        }
        bool tm = selectedType.isEmpty() || entry.releaseType == selectedType;
        if (vm && lm && tm) totalMatched++;
    }

    int totalPages = (totalMatched + kDownloadPageSize - 1) / kDownloadPageSize;
    if (totalPages <= 0) totalPages = 1;

    bool needPagination = totalPages > 1;
    if (m_downloadPaginationBar)
        m_downloadPaginationBar->setVisible(needPagination);

    if (!needPagination)
        return;

    if (m_downloadPageLabel)
        m_downloadPageLabel->setText(tr("第 %1 / %2 页").arg(m_downloadCurrentPage + 1).arg(totalPages));
    if (m_downloadPrevBtn)
        m_downloadPrevBtn->setEnabled(m_downloadCurrentPage > 0);
    if (m_downloadNextBtn)
        m_downloadNextBtn->setEnabled(m_downloadCurrentPage < totalPages - 1);

    // 更新上/下箭头图标
    QColor themeColor(ThemeManager::instance()->currentThemeColor());
    if (m_downloadPrevBtn) {
        m_downloadPrevBtn->setIcon(IconHelper::loadColoredIcon(":/Images/Icons/chevron_left.svg", themeColor, 14));
        m_downloadPrevBtn->setIconSize(QSize(14, 14));
    }
    if (m_downloadNextBtn) {
        m_downloadNextBtn->setIcon(IconHelper::loadColoredIcon(":/Images/Icons/chevron_right.svg", themeColor, 14));
        m_downloadNextBtn->setIconSize(QSize(14, 14));
    }
}

void ContentDetailPage::onDownloadPrevPage()
{
    if (m_downloadCurrentPage > 0) {
        m_downloadCurrentPage--;
        applyDownloadFilter();
    }
}

void ContentDetailPage::onDownloadNextPage()
{
    m_downloadCurrentPage++;
    applyDownloadFilter();
}

void ContentDetailPage::buildLinksBlock(QVBoxLayout *parentLayout)
{
    QWidget *section = new QWidget();
    section->setObjectName("modDetailSection");
    QVBoxLayout *sectionLayout = new QVBoxLayout(section);
    sectionLayout->setContentsMargins(12, 12, 12, 12);
    sectionLayout->setSpacing(10);

    QLabel *title = new QLabel(tr("相关链接"));
    title->setObjectName("modDetailSectionTitle");
    sectionLayout->addWidget(title);

    m_linksContainer = new QWidget();
    m_linksLayout = new QHBoxLayout(m_linksContainer);
    m_linksLayout->setContentsMargins(0, 0, 0, 0);
    m_linksLayout->setSpacing(8);

    sectionLayout->addWidget(m_linksContainer);
    parentLayout->addWidget(section);

    rebuildLinkButtons();
}

void ContentDetailPage::rebuildLinkButtons()
{
    if (!m_linksLayout)
        return;

    // 详情回包可能带来作者新设置的链接：清掉旧按钮（含两端 stretch）整行重建
    while (QLayoutItem *item = m_linksLayout->takeAt(0)) {
        if (item->widget())
            item->widget()->deleteLater();
        delete item;
    }
    m_linksLayout->addStretch();
    m_translationComposeBtn = nullptr;

    struct LinkInfo {
        QString label;
        QString url;
        bool alwaysShow;
    };

    QList<LinkInfo> links = {
        {tr("MC百科"), m_modInfo.mcmodUrl, false},
        {tr("CurseForge"), QString(), false},
        {tr("Modrinth"), QString(), false}
    };

    if (m_modInfo.source == "curseforge" || m_modInfo.pageUrl.contains("curseforge"))
        links[1].url = m_modInfo.pageUrl;
    if (m_modInfo.source == "modrinth" || m_modInfo.pageUrl.contains("modrinth"))
        links[2].url = m_modInfo.pageUrl;

    // 作者在下载源自行设置的链接（官网 / Wiki / 问题反馈 / 源代码 / Discord / 赞助），
    // 排在平台按钮之后、搜索按钮之前
    for (const ModExternalLink &link : m_modInfo.externalLinks)
        links.append({link.label, link.url, false});

    links.append({tr("必应搜索"), QString("https://www.bing.com/search?q=%1").arg(m_modInfo.name), true});
    links.append({tr("百度搜索"), QString("https://www.baidu.com/s?wd=%1").arg(m_modInfo.name), true});
    links.append({tr("分享给好友"), QString("shareFriend"), ForumAccountService::instance()->isLoggedIn()});
    links.append({tr("问问AI"), QString(), true});

    for (const LinkInfo &link : links) {
        if (!link.alwaysShow && link.url.isEmpty())
            continue;

        QPushButton *btn = new QPushButton(link.label);
        btn->setObjectName("modDetailLinkBtn");
        btn->setCursor(Qt::PointingHandCursor);
        if (link.label == tr("问问AI")) {
            // 问问AI：跳转 AI 助手并引用当前网络资源
            ContentType type = m_contentType;
            ModInfo info = m_modInfo;
            connect(btn, &QPushButton::clicked, this, [this, type, info]() {
                QString category;
                switch (type) {
                case ContentType::Mod: category = tr("网络模组"); break;
                case ContentType::ResourcePack: category = tr("网络资源包"); break;
                case ContentType::ShaderPack: category = tr("网络光影包"); break;
                case ContentType::DataPack: category = tr("网络数据包"); break;
                case ContentType::World: category = tr("网络存档"); break;
                case ContentType::Modpack: category = tr("网络整合包"); break;
                default: category = tr("网络资源"); break;
                }
                ResourceReference ref;
                ref.category = category;
                ref.name = info.name;
                ref.path = info.pageUrl;
                if (ref.path.isEmpty() && !info.id.isEmpty()) {
                    if (info.source == "modrinth" || info.source.isEmpty())
                        ref.path = QStringLiteral("https://modrinth.com/project/%1").arg(info.id);
                    else if (info.source == "curseforge")
                        ref.path = QStringLiteral("https://www.curseforge.com/minecraft/mc-mods/%1").arg(info.id);
                }
                if (!info.source.isEmpty())
                    ref.extra = tr("来源: %1").arg(info.source);
                emit askAiRequested(ref);
            });
        } else if (link.label == tr("分享给好友")) {
            connect(btn, &QPushButton::clicked, this, [this]() {
                QString category;
                switch (m_contentType) {
                case ContentType::Mod: category = tr("网络模组"); break;
                case ContentType::ResourcePack: category = tr("网络资源包"); break;
                case ContentType::ShaderPack: category = tr("网络光影包"); break;
                case ContentType::DataPack: category = tr("网络数据包"); break;
                case ContentType::World: category = tr("网络存档"); break;
                case ContentType::Modpack: category = tr("网络整合包"); break;
                default: category = tr("网络资源"); break;
                }
                ShareToFriendDialog::share(this, m_modInfo.name, m_modInfo.pageUrl, category);
            });
        } else if (!link.url.isEmpty()) {
            connect(btn, &QPushButton::clicked, this, [this, link]() {
                LinkRouter::instance()->open(QUrl(link.url), this, LinkRouter::OpenMode::Ask);
            });
        } else {
            btn->setEnabled(false);
        }
        m_linksLayout->addWidget(btn);
    }

    // 「创建翻译 / 完善翻译」：跳到翻译编辑页，译文审核通过后给所有人看
    m_translationComposeBtn = new QPushButton(translationComposeButtonLabel());
    m_translationComposeBtn->setObjectName("modDetailLinkBtn");
    m_translationComposeBtn->setCursor(Qt::PointingHandCursor);
    connect(m_translationComposeBtn, &QPushButton::clicked, this, [this]() {
        emit translationComposeRequested(m_modInfo);
    });
    m_linksLayout->addWidget(m_translationComposeBtn);
    // 方块盒子论坛资源本身就是中文，社区翻译接口也只收 CurseForge / Modrinth
    if (m_modInfo.source == QLatin1String("blockbox"))
        m_translationComposeBtn->hide();

    m_linksLayout->addStretch();
}

void ContentDetailPage::buildTagsBlock(QVBoxLayout *parentLayout)
{
    QWidget *section = new QWidget();
    section->setObjectName("modDetailSection");
    QVBoxLayout *sectionLayout = new QVBoxLayout(section);
    sectionLayout->setContentsMargins(12, 12, 12, 12);
    sectionLayout->setSpacing(10);

    QLabel *title = new QLabel(tr("标签信息"));
    title->setObjectName("modDetailSectionTitle");
    sectionLayout->addWidget(title);

    m_tagsContainer = new QWidget();
    QVBoxLayout *tagsLayout = new QVBoxLayout(m_tagsContainer);
    tagsLayout->setContentsMargins(0, 0, 0, 0);
    tagsLayout->setSpacing(6);

    auto addTagRow = [&](const QString &key, const QString &value) {
        if (value.isEmpty()) return;
        QWidget *row = new QWidget();
        QHBoxLayout *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        rowLayout->setSpacing(8);

        QLabel *keyLabel = new QLabel(key);
        keyLabel->setObjectName("modDetailTagKey");
        rowLayout->addWidget(keyLabel);

        QLabel *valueLabel = new QLabel(value);
        valueLabel->setObjectName("modDetailTagValue");
        valueLabel->setWordWrap(true);
        rowLayout->addWidget(valueLabel, 1);

        tagsLayout->addWidget(row);
    };

    addTagRow(tr("作者"), m_modInfo.author);
    if (m_modInfo.downloadCount > 0)
        addTagRow(tr("下载量"), QString::number(m_modInfo.downloadCount));
    if (m_modInfo.rank > 0)
        addTagRow(tr("排行"), QString::number(m_modInfo.rank));
    if (m_modInfo.dateModified.isValid())
        addTagRow(tr("更新时间"), m_modInfo.dateModified.toString("yyyy-MM-dd HH:mm"));
    if (m_modInfo.datePublished.isValid())
        addTagRow(tr("发布时间"), m_modInfo.datePublished.toString("yyyy-MM-dd HH:mm"));
    if (m_modInfo.followers > 0)
        addTagRow(tr("关注量"), QString::number(m_modInfo.followers));
    if (!m_modInfo.modType.isEmpty())
        addTagRow(tr("类型"), m_modInfo.modType);
    if (!m_modInfo.versionRange.isEmpty())
        addTagRow(tr("支持版本"), m_modInfo.versionRange);
    else if (!m_modInfo.gameVersions.isEmpty())
        addTagRow(tr("支持版本"), m_modInfo.gameVersions.first() + " - " + m_modInfo.gameVersions.last());
    if (!m_modInfo.loaders.isEmpty())
        addTagRow(tr("支持加载器"), m_modInfo.loaders.join(", "));

    sectionLayout->addWidget(m_tagsContainer);
    parentLayout->addWidget(section);
}

void ContentDetailPage::buildDescriptionBlock(QVBoxLayout *parentLayout)
{
    QString desc = m_modInfo.detailedDescription.isEmpty()
        ? m_modInfo.description
        : m_modInfo.detailedDescription;

    QWidget *section = new QWidget();
    section->setObjectName("modDetailSection");
    QVBoxLayout *sectionLayout = new QVBoxLayout(section);
    sectionLayout->setContentsMargins(12, 12, 12, 12);
    sectionLayout->setSpacing(10);

    QLabel *title = new QLabel(tr("详细信息"));
    title->setObjectName("modDetailSectionTitle");
    sectionLayout->addWidget(title);

    // 描述区不再限制高度：文字按完整内容向下排版，由页面整体滚动
    m_descriptionBrowser = new AutoHeightTextBrowser();
    m_descriptionBrowser->setObjectName("modDetailDescBrowser");
    // 描述正文里的链接：先问用方块盒子内置窗口还是默认浏览器打开
    LinkRouter::wireTextBrowser(m_descriptionBrowser, LinkRouter::OpenMode::Ask);
    m_descriptionBrowser->setReadOnly(true);
    m_descriptionBrowser->setHtml(desc);
    sectionLayout->addWidget(m_descriptionBrowser);

    // 列表接口可能不带简介/正文（例如方块盒子资源），先建好这一块并藏起来，
    // 等详情回包后再填内容、显示出来，避免详细信息整块缺席
    m_descriptionContainer = section;
    section->setVisible(!desc.isEmpty());
    parentLayout->addWidget(section);
}

void ContentDetailPage::buildScreenshotBlock(QVBoxLayout *parentLayout)
{
    m_screenshotSection = new QWidget();
    m_screenshotSection->setObjectName("modDetailSection");
    m_screenshotSection->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    QVBoxLayout *sectionLayout = new QVBoxLayout(m_screenshotSection);
    sectionLayout->setContentsMargins(12, 12, 12, 12);
    sectionLayout->setSpacing(10);

    QLabel *title = new QLabel(tr("游戏截图"));
    title->setObjectName("modDetailSectionTitle");
    title->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    sectionLayout->addWidget(title);

    // Screenshot display with navigation arrows overlaid
    m_screenshotContainer = new QWidget();
    m_screenshotContainer->setObjectName("modDetailScreenshotContainer");
    m_screenshotContainer->setStyleSheet("border: 1px solid #d0d0d0;");
    m_screenshotContainer->installEventFilter(this);
    QGridLayout *displayLayout = new QGridLayout(m_screenshotContainer);
    displayLayout->setContentsMargins(4, 0, 4, 0);
    displayLayout->setSpacing(0);

    // 双层叠加的工作区：底层旧图、上层新图，用于向左滚动切换
    m_screenshotStack = new QWidget(m_screenshotContainer);
    m_screenshotStack->setObjectName("modDetailScreenshotStack");
    m_screenshotStack->setStyleSheet("background: transparent;");
    m_screenshotStack->installEventFilter(this);

    m_screenshotLabel = new QLabel(m_screenshotStack);
    m_screenshotLabel->setObjectName("modDetailScreenshot");
    m_screenshotLabel->setAlignment(Qt::AlignCenter);
    m_screenshotLabel->setCursor(Qt::PointingHandCursor);
    m_screenshotLabel->setStyleSheet("background: transparent;");
    m_screenshotLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    m_screenshotLabel->installEventFilter(this);

    m_screenshotOverlay = new QLabel(m_screenshotStack);
    m_screenshotOverlay->setObjectName("modDetailScreenshotOverlay");
    m_screenshotOverlay->setAlignment(Qt::AlignCenter);
    m_screenshotOverlay->setStyleSheet("background: transparent;");
    m_screenshotOverlay->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    m_screenshotOverlay->hide();

    displayLayout->addWidget(m_screenshotStack, 0, 0, 1, 3);

    m_prevScreenshotBtn = new QPushButton();
    m_prevScreenshotBtn->setObjectName("modDetailScreenshotPrev");
    m_prevScreenshotBtn->setFixedSize(32, 32);
    m_prevScreenshotBtn->setCursor(Qt::PointingHandCursor);
    m_prevScreenshotBtn->setFlat(true);
    displayLayout->addWidget(m_prevScreenshotBtn, 0, 0, Qt::AlignLeft | Qt::AlignVCenter);

    m_nextScreenshotBtn = new QPushButton();
    m_nextScreenshotBtn->setObjectName("modDetailScreenshotNext");
    m_nextScreenshotBtn->setFixedSize(32, 32);
    m_nextScreenshotBtn->setCursor(Qt::PointingHandCursor);
    m_nextScreenshotBtn->setFlat(true);
    displayLayout->addWidget(m_nextScreenshotBtn, 0, 2, Qt::AlignRight | Qt::AlignVCenter);

    sectionLayout->addWidget(m_screenshotContainer);

    // Set arrow icons using current theme color
    updateScreenshotNavStyle();

    // Connect navigation
    connect(m_prevScreenshotBtn, &QPushButton::clicked, this, [this]() {
        if (m_currentScreenshotIndex > 0) {
            showScreenshot(m_currentScreenshotIndex - 1);
            onScreenshotInteraction();
        }
    });
    connect(m_nextScreenshotBtn, &QPushButton::clicked, this, [this]() {
        if (m_currentScreenshotIndex < m_screenshotPixmaps.size() - 1) {
            showScreenshot(m_currentScreenshotIndex + 1);
            onScreenshotInteraction();
        }
    });

    m_thumbnailStrip = new QWidget();
    m_thumbnailStrip->setObjectName("modDetailThumbStrip");
    m_thumbnailStrip->setFixedHeight(90);
    QHBoxLayout *stripLayout = new QHBoxLayout(m_thumbnailStrip);
    stripLayout->setContentsMargins(0, 0, 0, 0);
    stripLayout->setSpacing(4);

    QStringList urls;
    for (const ModScreenshot &s : m_modInfo.screenshots) {
        urls << s.url;
    }

    for (int i = 0; i < urls.size(); ++i) {
        QLabel *thumb = new QLabel();
        thumb->setObjectName("modDetailScreenshotThumb");
        thumb->setFixedSize(120, 80);
        thumb->setAlignment(Qt::AlignCenter);
        thumb->setCursor(Qt::PointingHandCursor);
        thumb->setStyleSheet("border: 1px solid #d0d0d0;");
        thumb->installEventFilter(this);
        thumb->setProperty("screenshotIndex", i);
        QPixmap placeholder(120, 80);
        placeholder.fill(Qt::white);
        thumb->setPixmap(placeholder);
        stripLayout->addWidget(thumb);
    }
    stripLayout->addStretch();

    // Scroll area wrapping thumbnails (no auto-resize, layout provides height)
    m_thumbScrollArea = new QScrollArea();
    m_thumbScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_thumbScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_thumbScrollArea->setFrameShape(QFrame::NoFrame);
    m_thumbScrollArea->setWidget(m_thumbnailStrip);
    // Pin strip width so viewport can scroll it horizontally
    // 无截图时不能传负数，否则布局可能异常甚至崩溃
    const int stripW = urls.isEmpty() ? 0 : urls.size() * 124 - 4;
    m_thumbnailStrip->setFixedWidth(qMax(0, stripW));

    // Scroll buttons
    QColor themeColor(ThemeManager::instance()->currentThemeColor());
    m_thumbScrollLeftBtn = new QPushButton();
    m_thumbScrollLeftBtn->setFixedSize(24, 80);
    m_thumbScrollLeftBtn->setCursor(Qt::PointingHandCursor);
    m_thumbScrollLeftBtn->setFlat(true);
    m_thumbScrollLeftBtn->setIcon(IconHelper::loadColoredIcon(":/Images/Icons/chevron_left.svg", themeColor, 18));
    m_thumbScrollLeftBtn->setIconSize(QSize(18, 18));

    m_thumbScrollRightBtn = new QPushButton();
    m_thumbScrollRightBtn->setFixedSize(24, 80);
    m_thumbScrollRightBtn->setCursor(Qt::PointingHandCursor);
    m_thumbScrollRightBtn->setFlat(true);
    m_thumbScrollRightBtn->setIcon(IconHelper::loadColoredIcon(":/Images/Icons/chevron_right.svg", themeColor, 18));
    m_thumbScrollRightBtn->setIconSize(QSize(18, 18));

    // Container: [leftBtn | scrollArea | rightBtn]
    QWidget *thumbContainer = new QWidget();
    thumbContainer->setFixedHeight(90);
    QHBoxLayout *containerLayout = new QHBoxLayout(thumbContainer);
    containerLayout->setContentsMargins(0, 0, 0, 0);
    containerLayout->setSpacing(2);
    containerLayout->addWidget(m_thumbScrollLeftBtn);
    containerLayout->addWidget(m_thumbScrollArea, 1);
    containerLayout->addWidget(m_thumbScrollRightBtn);

    sectionLayout->addWidget(thumbContainer);
    parentLayout->addWidget(m_screenshotSection);

    // Scroll by one thumbnail width + spacing
    connect(m_thumbScrollLeftBtn, &QPushButton::clicked, this, [this]() {
        if (!m_thumbScrollArea) return;
        QScrollBar *hbar = m_thumbScrollArea->horizontalScrollBar();
        hbar->setValue(qMax(0, hbar->value() - 124));
    });
    connect(m_thumbScrollRightBtn, &QPushButton::clicked, this, [this]() {
        if (!m_thumbScrollArea) return;
        QScrollBar *hbar = m_thumbScrollArea->horizontalScrollBar();
        hbar->setValue(qMin(hbar->maximum(), hbar->value() + 124));
    });

    // 无截图时隐藏整个轮播区，避免出现空白的「游戏截图」栏
    m_screenshotSection->setVisible(!urls.isEmpty());

    loadScreenshots(urls);
}

void ContentDetailPage::loadScreenshots(const QStringList &urls)
{
    m_screenshotUrls = urls;
    m_screenshotPixmaps.resize(urls.size());

    if (urls.isEmpty())
        return;

    for (int i = 0; i < urls.size(); ++i) {
        QString urlStr = urls[i];
        if (urlStr.isEmpty())
            continue;

        QString cacheKey = QString("detail_screenshot:%1").arg(urlStr);
        QPixmap cached;
        if (QPixmapCache::find(cacheKey, &cached)) {
            m_screenshotPixmaps[i] = cached;
            if (m_currentScreenshotIndex < 0)
                m_currentScreenshotIndex = i;
            updateThumbnail(i);
            continue;
        }

        QUrl url(McimHelper::rewriteImageUrl(urlStr));
        QNetworkRequest request(url);
        request.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::PreferCache);
        QNetworkReply *reply = sharedDetailNAM()->get(request);

        int idx = i;
        connect(reply, &QNetworkReply::finished, this, [this, reply, idx, cacheKey]() {
            reply->deleteLater();

            if (reply->error() == QNetworkReply::NoError) {
                QByteArray data = reply->readAll();
                QPixmap pixmap;
                pixmap.loadFromData(data);
                if (!pixmap.isNull()) {
                    QPixmapCache::insert(cacheKey, pixmap);
                    if (idx < m_screenshotPixmaps.size())
                        m_screenshotPixmaps[idx] = pixmap;

                    if (m_currentScreenshotIndex < 0 && idx == 0)
                        m_currentScreenshotIndex = 0;

                    updateThumbnail(idx);
                }
            }
        });
    }

    // Show first screenshot if loaded
    if (m_currentScreenshotIndex < 0 && !m_screenshotPixmaps.isEmpty()) {
        for (int i = 0; i < m_screenshotPixmaps.size(); ++i) {
            if (!m_screenshotPixmaps[i].isNull()) {
                showScreenshot(i);
                break;
            }
        }
    }
    if (m_currentScreenshotIndex >= 0)
        showScreenshot(m_currentScreenshotIndex);

    // Start carousel if multiple screenshots
    if (m_screenshotPixmaps.size() > 1)
        startCarousel();
}

void ContentDetailPage::showScreenshot(int index)
{
    if (index < 0 || index >= m_screenshotPixmaps.size())
        return;
    if (m_screenshotPixmaps[index].isNull())
        return;
    if (!m_screenshotLabel)
        return;

    m_currentScreenshotIndex = index;
    QPixmap px = m_screenshotPixmaps[index];

    if (!m_screenshotStack || m_screenshotStack->width() <= 0) {
        m_screenshotLabel->setPixmap(scaledForDisplay(px));
        m_screenshotLabel->setGeometry(m_screenshotStack ? m_screenshotStack->rect()
                                                         : QRect(0, 0, 600, 338));
        updateScreenshotNavStyle();
        updateThumbnailHighlight();
        return;
    }

    const bool isFirst = m_screenshotLabel->pixmap().isNull();
    if (isFirst) {
        m_screenshotLabel->setGeometry(m_screenshotStack->rect());
        m_screenshotLabel->setPixmap(scaledForDisplay(px));
        updateScreenshotNavStyle();
        updateThumbnailHighlight();
        return;
    }

    if (!m_screenshotOverlay)
        return;

    if (m_screenshotAnimGroup) {
        m_screenshotAnimGroup->stop();
        m_screenshotAnimGroup->deleteLater();
        m_screenshotAnimGroup = nullptr;
    }
    m_screenshotAnimating = true;

    QRect base = m_screenshotStack->rect();
    int step = base.width();

    m_screenshotLabel->setGeometry(base);
    m_screenshotOverlay->setPixmap(scaledForDisplay(px));
    m_screenshotOverlay->setGeometry(base.translated(step, 0));
    m_screenshotOverlay->setScaledContents(false);
    m_screenshotOverlay->show();
    m_screenshotOverlay->raise();

    auto *group = new QParallelAnimationGroup(this);
    auto *oldAnim = new QPropertyAnimation(m_screenshotLabel, "geometry");
    oldAnim->setDuration(600);
    oldAnim->setStartValue(base);
    oldAnim->setEndValue(base.translated(-step, 0));
    oldAnim->setEasingCurve(QEasingCurve::InOutCubic);
    auto *newAnim = new QPropertyAnimation(m_screenshotOverlay, "geometry");
    newAnim->setDuration(600);
    newAnim->setStartValue(base.translated(step, 0));
    newAnim->setEndValue(base);
    newAnim->setEasingCurve(QEasingCurve::InOutCubic);
    group->addAnimation(oldAnim);
    group->addAnimation(newAnim);

    QObject::connect(group, &QParallelAnimationGroup::finished, this,
      [this, px, base]() {
        if (m_screenshotOverlay) {
            m_screenshotOverlay->hide();
            m_screenshotOverlay->setGeometry(base);
        }
        if (m_screenshotLabel) {
            // 动画结束后把播放层换成"显示尺寸"的图：直接塞原图会让 QLabel 每次重绘都自己缩放一遍
            m_screenshotLabel->setPixmap(scaledForDisplay(px));
            m_screenshotLabel->setGeometry(base);
        }
        m_screenshotAnimating = false;
        if (m_screenshotAnimGroup) {
            m_screenshotAnimGroup->deleteLater();
            m_screenshotAnimGroup = nullptr;
        }
      });

    m_screenshotAnimGroup = group;
    group->start();

    updateScreenshotNavStyle();
    updateThumbnailHighlight();
}

QPixmap ContentDetailPage::scaledForDisplay(const QPixmap &px)
{
    int stackW = m_screenshotStack ? m_screenshotStack->width() : 600;
    int stackH = m_screenshotStack ? m_screenshotStack->height() : 338;
    if (px.isNull() || stackW <= 0 || stackH <= 0)
        return px;

    const QSize target(stackW, stackH);
    if (m_scaledScreenshotCacheSize != target) {
        // 显示区域变了（窗口缩放 / 切到别的卡片），旧尺寸的缓存全部作废
        m_scaledScreenshotCache.clear();
        m_scaledScreenshotCacheSize = target;
    }
    const auto cached = m_scaledScreenshotCache.constFind(px.cacheKey());
    if (cached != m_scaledScreenshotCache.constEnd())
        return cached.value();

    const QPixmap scaled = px.scaled(target, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    if (m_scaledScreenshotCache.size() >= 8)
        m_scaledScreenshotCache.clear();
    m_scaledScreenshotCache.insert(px.cacheKey(), scaled);
    return scaled;
}

void ContentDetailPage::updateThumbnailHighlight()
{
    if (m_thumbnailStrip) {
        QList<QLabel*> thumbs = m_thumbnailStrip->findChildren<QLabel*>();
        for (int i = 0; i < thumbs.size(); ++i) {
            thumbs[i]->setStyleSheet(i == m_currentScreenshotIndex
                ? "border: 2px solid #409eff;"
                : "border: 1px solid #d0d0d0;");
        }
    }
}

void ContentDetailPage::updateThumbnail(int index)
{
    if (!m_thumbnailStrip || index < 0 || index >= m_screenshotPixmaps.size())
        return;
    QList<QLabel*> thumbs = m_thumbnailStrip->findChildren<QLabel*>();
    if (index < thumbs.size() && !m_screenshotPixmaps[index].isNull())
        thumbs[index]->setPixmap(m_screenshotPixmaps[index].scaled(120, 80, Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

void ContentDetailPage::updateScreenshotNavStyle()
{
    QColor themeColor(ThemeManager::instance()->currentThemeColor());
    QString btnStyle = QString(
        "QPushButton { background: rgba(0,0,0,40); border: none; border-radius: 16px; }"
        "QPushButton:hover { background: rgba(0,0,0,70); border-radius: 16px; }"
    );

    QIcon prevIcon = IconHelper::loadColoredIcon(":/Images/Icons/chevron_left.svg", themeColor, 20);
    QIcon nextIcon = IconHelper::loadColoredIcon(":/Images/Icons/chevron_right.svg", themeColor, 20);

    if (m_prevScreenshotBtn) {
        m_prevScreenshotBtn->setIcon(prevIcon);
        m_prevScreenshotBtn->setIconSize(QSize(20, 20));
        m_prevScreenshotBtn->setStyleSheet(btnStyle);
        m_prevScreenshotBtn->setVisible(m_currentScreenshotIndex > 0);
    }
    if (m_nextScreenshotBtn) {
        m_nextScreenshotBtn->setIcon(nextIcon);
        m_nextScreenshotBtn->setIconSize(QSize(20, 20));
        m_nextScreenshotBtn->setStyleSheet(btnStyle);
        m_nextScreenshotBtn->setVisible(m_currentScreenshotIndex < m_screenshotPixmaps.size() - 1);
    }
    if (m_thumbScrollLeftBtn) {
        m_thumbScrollLeftBtn->setIcon(IconHelper::loadColoredIcon(":/Images/Icons/chevron_left.svg", themeColor, 18));
        m_thumbScrollLeftBtn->setIconSize(QSize(18, 18));
    }
    if (m_thumbScrollRightBtn) {
        m_thumbScrollRightBtn->setIcon(IconHelper::loadColoredIcon(":/Images/Icons/chevron_right.svg", themeColor, 18));
        m_thumbScrollRightBtn->setIconSize(QSize(18, 18));
    }
}

void ContentDetailPage::startCarousel()
{
    if (m_screenshotPixmaps.size() > 1)
        m_carouselTimer->start();
}

void ContentDetailPage::stopCarousel()
{
    m_carouselTimer->stop();
}

void ContentDetailPage::onScreenshotInteraction()
{
    stopCarousel();
    m_carouselResumeTimer->start();
}

void ContentDetailPage::receiveDetail(const ModInfo &detail)
{
    resetTranslation();

    // 同步远端返回的 source（CurseForge / Modrinth）以更新收藏状态
    if (!detail.source.isEmpty() && m_currentSource != detail.source)
    {
        m_currentSource = detail.source;
    }
    if (!detail.id.isEmpty() && !m_currentSource.isEmpty())
    {
        m_currentItemId = m_currentSource + ":" + detail.id;
        m_modInfo.id = detail.id;
        m_canonicalProjectId = detail.id;
    }
    updateFavoriteButtonIcon();

    // 搜索接口可能没带游戏版本，详情到手后补齐「筛选选项」下拉（保留已选中的版本）
    if (!detail.gameVersions.isEmpty() && m_modInfo.gameVersions.isEmpty()) {
        m_modInfo.gameVersions = detail.gameVersions;
        if (m_versionCombo) {
            const QString currentVersion = m_versionCombo->currentText();
            m_versionCombo->blockSignals(true);
            m_versionCombo->clear();
            m_versionCombo->addItem(tr("全部版本"));
            for (const QString &v : detail.gameVersions)
                m_versionCombo->addItem(v);
            const int idx = m_versionCombo->findText(currentVersion);
            m_versionCombo->setCurrentIndex(idx >= 0 ? idx : 0);
            m_versionCombo->blockSignals(false);
        }
    }

    if (!detail.versionFiles.isEmpty()) {
        m_modInfo.versionFiles = detail.versionFiles;
    }

    // 左侧「前置资源」：详情返回的依赖项只有 id/名称，取一次名称与图标后重建卡片
    if (!detail.dependencies.isEmpty()) {
        m_modInfo.dependencies = detail.dependencies;
        resolveDependencyInfos();
        refreshDependencies();
    }

    if (!detail.versionFiles.isEmpty() && m_downloadListLayout) {
        while (QLayoutItem *item = m_downloadListLayout->takeAt(0)) {
            if (item->widget())
                item->widget()->deleteLater();
            delete item;
        }
        m_downloadCards.clear();
        m_downloadCurrentPage = 0;

        for (const ModVersionFile &vf : detail.versionFiles)
            m_downloadListLayout->addWidget(createDownloadCard(vf));

        if (m_downloadEmptyHint)
            m_downloadEmptyHint->setText(tr("没有符合当前筛选条件的版本"));
        applyDownloadFilter();

        // 详情回包后重新识别安装状态
        applyInstallStates();
        startInstallStateCheck();
    }

    // Update screenshots if API provides more
    if (!detail.screenshots.isEmpty()) {
        m_modInfo.screenshots = detail.screenshots;
        if (m_screenshotSection && m_thumbnailStrip && m_thumbnailStrip->layout()) {
            // 卡片数据没带截图时轮播区被隐藏了，详情带回截图后重新显示
            m_screenshotSection->setVisible(true);
            // Rebuild thumbnail strip
            QLayoutItem *child;
            while ((child = m_thumbnailStrip->layout()->takeAt(0)) != nullptr) {
                if (child->widget())
                    delete child->widget();
                delete child;
            }
            for (int i = 0; i < detail.screenshots.size(); ++i) {
                QLabel *thumb = new QLabel();
                thumb->setObjectName("modDetailScreenshotThumb");
                thumb->setFixedSize(120, 80);
                thumb->setAlignment(Qt::AlignCenter);
                thumb->setCursor(Qt::PointingHandCursor);
                thumb->setStyleSheet("border: 1px solid #d0d0d0;");
                thumb->installEventFilter(this);
                thumb->setProperty("screenshotIndex", i);
                QPixmap placeholder(120, 80);
                placeholder.fill(Qt::white);
                thumb->setPixmap(placeholder);
                m_thumbnailStrip->layout()->addWidget(thumb);
            }
            static_cast<QHBoxLayout*>(m_thumbnailStrip->layout())->addStretch();
            int totalW = detail.screenshots.size() * 124 - 4;
            m_thumbnailStrip->setFixedWidth(qMax(0, totalW));
            if (m_thumbScrollArea) {
                m_thumbScrollArea->horizontalScrollBar()->setValue(0);
            }
            m_currentScreenshotIndex = -1;
            QStringList urls;
            for (const ModScreenshot &s : detail.screenshots)
                urls << s.url;
            loadScreenshots(urls);
        }
    }

    // 简介 / 正文：列表卡片可能只有一句话简介，甚至简介和正文都为空
    // （方块盒子资源列表接口不带正文），详情回来后再把「详细信息」填上并显示。
    if (!detail.description.isEmpty() && m_modInfo.description.isEmpty()) {
        m_modInfo.description = detail.description;
        if (m_descriptionLabel && m_descriptionLabel->text().isEmpty())
            m_descriptionLabel->setText(detail.description);
    }
    QString detailHtml;
    if (!detail.detailedDescription.isEmpty()) {
        m_modInfo.detailedDescription = detail.detailedDescription;
        detailHtml = detail.detailedDescription;
    } else if (m_modInfo.detailedDescription.isEmpty()) {
        detailHtml = detail.description.isEmpty() ? m_modInfo.description : detail.description;
    }
    if (!detailHtml.isEmpty() && m_descriptionBrowser) {
        m_descriptionBrowser->setHtml(detailHtml);
        if (m_descriptionContainer)
            m_descriptionContainer->setVisible(true);
    }

    // 详情接口带来了作者设置的链接：合并进当前信息并刷新「相关链接」
    if (!detail.externalLinks.isEmpty()) {
        m_modInfo.externalLinks = detail.externalLinks;
        rebuildLinkButtons();
    }

    // 详情齐了再去服务器查这个资源有没有审核通过的社区翻译（有就自动切「中」覆盖显示）
    fetchCommunityTranslation();

    // Hide loading overlay
    if (m_loadingOverlay)
        m_loadingOverlay->hideOverlay();
}

void ContentDetailPage::hideLoading()
{
    if (m_loadingOverlay)
        m_loadingOverlay->hideOverlay();
}

void ContentDetailPage::onDetailFailed(const QString &error)
{
    hideLoading();
    if (!error.isEmpty())
        NotificationManager::showError(this, tr("获取详情失败：%1").arg(error));
}

void ContentDetailPage::setMcmodUrl(const QString &url)
{
    if (url.isEmpty())
        return;
    m_modInfo.mcmodUrl = url;
    if (!m_linksContainer)
        return;
    QList<QPushButton*> btns = m_linksContainer->findChildren<QPushButton*>();
    for (QPushButton *btn : btns) {
        if (btn->text() == tr("MC百科")) {
            btn->setEnabled(true);
            disconnect(btn, nullptr, nullptr, nullptr);
            QString urlCopy = url;
            connect(btn, &QPushButton::clicked, this, [this, urlCopy]() {
                LinkRouter::instance()->open(QUrl(urlCopy), this, LinkRouter::OpenMode::Ask);
            });
            break;
        }
    }
}

void ContentDetailPage::loadIcon()
{
    if (m_modInfo.iconUrl.isEmpty()) return;

    QString cacheKey = QString("detail_icon:%1").arg(m_modInfo.iconUrl);
    QPixmap cached;
    if (QPixmapCache::find(cacheKey, &cached)) {
        m_iconLabel->setPixmap(cached);
        return;
    }

    // 镜像图片不可用时会自动改用原始地址，不会因为镜像返回网页而一直空着
    McimHelper::loadImage(sharedDetailNAM(), m_iconLabel, m_modInfo.iconUrl,
                          QSize(60, 60), cacheKey);
}
QWidget *ContentDetailPage::createChip(const QString &text, const QColor &bgColor)
{
    Q_UNUSED(bgColor);
    QLabel *chip = new QLabel(text);
    chip->setObjectName("modDetailChip");
    chip->setProperty("cardRole", "chip");
    return chip;
}

bool ContentDetailPage::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::Resize && watched == m_screenshotContainer) {
        int targetH = m_screenshotContainer->width() * 9 / 16;
        targetH = qBound(180, targetH, 360);
        if (targetH > 0)
            m_screenshotContainer->setFixedHeight(targetH);
        return false;
    }

    if (event->type() == QEvent::Resize && watched == m_screenshotStack) {
        if (!m_screenshotAnimating && m_screenshotLabel) {
            m_screenshotLabel->setGeometry(m_screenshotStack->rect());
            if (m_screenshotOverlay)
                m_screenshotOverlay->setGeometry(m_screenshotStack->rect());
        }
        return false;
    }

    if (event->type() == QEvent::MouseButtonRelease) {
        // 点击左侧「前置资源」卡片 → 跳转到该资源的详情页
        QWidget *depCard = qobject_cast<QWidget*>(watched);
        if (depCard && depCard->objectName() == "modDetailDepCard"
            && static_cast<QMouseEvent*>(event)->button() == Qt::LeftButton) {
            const ModInfo depInfo = m_depResolved.value(depCard->property("depName").toString());
            if (!depInfo.id.isEmpty() && !depInfo.source.isEmpty()) {
                emit contentClicked(depInfo);
                return true;
            }
        }
    }

    if (event->type() == QEvent::MouseButtonPress) {
        // Click on main screenshot → open viewer
        if (watched == m_screenshotLabel && !m_screenshotPixmaps.isEmpty()) {
            ScreenshotViewer *viewer = new ScreenshotViewer(m_screenshotPixmaps, m_currentScreenshotIndex, this);
            viewer->setAttribute(Qt::WA_DeleteOnClose);
            viewer->show();
            return true;
        }

        // Click on thumbnail → switch to that screenshot
        QLabel *thumb = qobject_cast<QLabel*>(watched);
        if (thumb && thumb->objectName() == "modDetailScreenshotThumb") {
            bool ok;
            int idx = thumb->property("screenshotIndex").toInt(&ok);
            if (ok && idx >= 0 && idx < m_screenshotPixmaps.size() && idx != m_currentScreenshotIndex) {
                showScreenshot(idx);
                onScreenshotInteraction();
                return true;
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}

// ===========================================================================
// 右下角悬浮翻译卡片（EN 原文 / 中 AI 翻译当前页）
// ===========================================================================

namespace {

/// 文本里是否已含中文（含中文就不再送去翻译，避免重复请求）
bool containsChineseText(const QString &text)
{
    for (const QChar &ch : text) {
        if (ch.script() == QChar::Script_Han)
            return true;
    }
    return false;
}

} // namespace

void ContentDetailPage::onTranslateModeChanged(bool chinese)
{
    if (!m_translateSwitch)
        return;

    if (chinese) {
        m_translateSwitch->setChineseMode(true);
        if (m_translating)
            return;
        // 有社区翻译（其他用户提交并通过审核的）优先展示，没有才走 AI 翻译
        if (m_hasCommunityTranslation) {
            applyCommunityTranslation();
            return;
        }
        if (m_translated) {
            applyTranslatedTexts();
            return;
        }
        startPageTranslation();
        return;
    }

    // 切回 EN：取消进行中的翻译并还原原文
    if (m_translating) {
        if (m_translator)
            m_translator->cancelCurrentRequest();
        m_translating = false;
        setTranslateBusy(false);
    }
    m_translateSwitch->setChineseMode(false);
    restoreOriginalTexts();
}

void ContentDetailPage::startPageTranslation()
{
    if (!m_translator) {
        m_translator = new TranslationService(this);
        connect(m_translator, &TranslationService::translationFinished, this,
                [this](const QString &text) { onTranslateChunkFinished(text); });
        connect(m_translator, &TranslationService::translationError, this,
                [this](const QString &error) {
            m_translating = false;
            setTranslateBusy(false);
            if (m_translateSwitch)
                m_translateSwitch->setChineseMode(false);
            restoreOriginalTexts();
            NotificationManager::showError(this, tr("翻译失败：%1").arg(error));
        });
    }

    // 记录原文，供切回 EN 时还原
    m_origSummary = m_descriptionLabel ? m_descriptionLabel->text() : QString();
    m_origDetailHtml = m_modInfo.detailedDescription.isEmpty()
        ? m_modInfo.description
        : m_modInfo.detailedDescription;

    m_translateTexts.clear();
    m_translateKinds.clear();

    const bool summaryNeedsTranslation = !m_origSummary.isEmpty()
        && !containsChineseText(m_origSummary);
    const bool detailNeedsTranslation = !m_origDetailHtml.isEmpty()
        && !containsChineseText(m_origDetailHtml);

    if (summaryNeedsTranslation && detailNeedsTranslation
        && m_origSummary == m_origDetailHtml) {
        m_translateTexts << m_origSummary;
        m_translateKinds << TranslateSummaryAndDetail;
    } else {
        if (summaryNeedsTranslation) {
            m_translateTexts << m_origSummary;
            m_translateKinds << TranslateSummary;
        }
        if (detailNeedsTranslation) {
            m_translateTexts << m_origDetailHtml;
            m_translateKinds << TranslateDetail;
        }
    }

    if (m_translateTexts.isEmpty()) {
        NotificationManager::showInfo(this, tr("当前页面没有需要翻译的英文内容"));
        if (m_translateSwitch)
            m_translateSwitch->setChineseMode(false);
        return;
    }

    m_zhSummary.clear();
    m_zhDetailHtml.clear();
    m_translateChunkIndex = 0;
    m_translating = true;
    setTranslateBusy(true);
    translateNextChunk();
}

void ContentDetailPage::translateNextChunk()
{
    if (!m_translator || m_translateChunkIndex >= m_translateTexts.size())
        return;

    const TranslationConfig config = SettingsManager::instance()->getTranslationConfig();
    m_translator->translate(m_translateTexts.at(m_translateChunkIndex), config);
}

void ContentDetailPage::onTranslateChunkFinished(const QString &text)
{
    if (!m_translating || m_translateChunkIndex >= m_translateTexts.size())
        return;

    if (text.trimmed().isEmpty()) {
        m_translating = false;
        setTranslateBusy(false);
        if (m_translateSwitch)
            m_translateSwitch->setChineseMode(false);
        restoreOriginalTexts();
        NotificationManager::showError(this, tr("翻译失败：AI 返回了空结果"));
        return;
    }

    switch (m_translateKinds.at(m_translateChunkIndex)) {
    case TranslateSummary:
        m_zhSummary = text;
        break;
    case TranslateDetail:
        m_zhDetailHtml = text;
        break;
    case TranslateSummaryAndDetail:
        m_zhSummary = text;
        m_zhDetailHtml = text;
        break;
    }

    ++m_translateChunkIndex;
    if (m_translateChunkIndex < m_translateTexts.size()) {
        translateNextChunk();
        return;
    }

    m_translating = false;
    m_translated = true;
    setTranslateBusy(false);
    applyTranslatedTexts();
}

void ContentDetailPage::applyTranslatedTexts()
{
    if (!m_zhSummary.isEmpty() && m_descriptionLabel)
        m_descriptionLabel->setText(m_zhSummary);
    if (!m_zhDetailHtml.isEmpty() && m_descriptionBrowser)
        m_descriptionBrowser->setHtml(m_zhDetailHtml);
}

void ContentDetailPage::restoreOriginalTexts()
{
    if (!m_origSummary.isEmpty() && m_descriptionLabel)
        m_descriptionLabel->setText(m_origSummary);
    if (!m_origDetailHtml.isEmpty() && m_descriptionBrowser)
        m_descriptionBrowser->setHtml(m_origDetailHtml);
}

void ContentDetailPage::setTranslateBusy(bool busy)
{
    if (m_translateSwitch)
        m_translateSwitch->setBusy(busy);
}

void ContentDetailPage::resetTranslation()
{
    if (m_translating && m_translator)
        m_translator->cancelCurrentRequest();

    m_translating = false;
    m_translated = false;
    m_translateChunkIndex = 0;
    m_translateTexts.clear();
    m_translateKinds.clear();
    m_origSummary.clear();
    m_origDetailHtml.clear();
    m_zhSummary.clear();
    m_zhDetailHtml.clear();

    // 换了资源：上一个资源的社区翻译一并作废
    m_hasCommunityTranslation = false;
    m_hasMyTranslation = false;
    m_communitySummary.clear();
    m_communityDetailHtml.clear();
    m_translationFetchContext.clear();

    if (m_translateSwitch)
        m_translateSwitch->setChineseMode(false);
    setTranslateBusy(false);
}

// ===========================================================================
// 社区翻译（方块盒子服务器上其他用户提交的翻译，审核通过后自动覆盖显示）
// ===========================================================================

void ContentDetailPage::fetchCommunityTranslation()
{
    // 分享链接进入时 m_modInfo.id 可能是 slug，优先用详情回包带来的规范项目 id
    const QString projectId = currentProjectId();
    const QString source = m_currentSource.isEmpty() ? m_modInfo.source : m_currentSource;
    if (projectId.isEmpty() || source.isEmpty() || source == QLatin1String("blockbox"))
        return;

    // 记下发起时的资源标识，回包时比对：用户可能已经点了别的资源，别把旧译文串过来
    const QString context = source + QStringLiteral("|") + projectId;
    m_translationFetchContext = context;

    ContentTranslationService::instance()->fetchTranslation(
        source, projectId, ContentTranslationService::defaultTargetLang(),
        [this, context](const ContentTranslation &t) {
            if (m_translationFetchContext != context)
                return;
            if (t.summary.isEmpty() && t.detailHtml.isEmpty())
                return;
            m_hasCommunityTranslation = true;
            m_communitySummary = t.summary;
            m_communityDetailHtml = t.detailHtml;
            updateTranslationComposeButtonLabel();
            // 用户此刻还停在 EN 态（没在 AI 翻译中）就自动切到「中」展示社区翻译
            if (m_translateSwitch && !m_translateSwitch->isChineseMode()
                && !m_translateSwitch->isBusy())
                applyCommunityTranslation();
        },
        [this, context](const QString &, int) {
            Q_UNUSED(context);
            // 服务端还没有翻译接口 / 暂无翻译：静默忽略，详情页功能不受影响
        });
}

void ContentDetailPage::applyCommunityTranslation()
{
    if (m_communitySummary.isEmpty() && m_communityDetailHtml.isEmpty())
        return;

    // 记录原文供切回 EN 还原（AI 翻译流程没跑过时这里还没记）
    if (m_origSummary.isEmpty() && m_descriptionLabel)
        m_origSummary = m_descriptionLabel->text();
    if (m_origDetailHtml.isEmpty()) {
        m_origDetailHtml = m_modInfo.detailedDescription.isEmpty()
            ? m_modInfo.description
            : m_modInfo.detailedDescription;
    }

    if (!m_communitySummary.isEmpty() && m_descriptionLabel)
        m_descriptionLabel->setText(m_communitySummary);
    if (!m_communityDetailHtml.isEmpty() && m_descriptionBrowser)
        m_descriptionBrowser->setHtml(m_communityDetailHtml);
    if (m_translateSwitch)
        m_translateSwitch->setChineseMode(true);
}

QString ContentDetailPage::translationComposeButtonLabel() const
{
    return (m_hasCommunityTranslation || m_hasMyTranslation) ? tr("完善翻译") : tr("创建翻译");
}

void ContentDetailPage::updateTranslationComposeButtonLabel()
{
    if (m_translationComposeBtn)
        m_translationComposeBtn->setText(translationComposeButtonLabel());
}

void ContentDetailPage::notifyTranslationSubmitted()
{
    m_hasMyTranslation = true;
    updateTranslationComposeButtonLabel();
}