/**
 * @file   mainwindow.cpp
 * @brief  涓荤獥鍙ｇ被瀹炵幇
 * @author BlockBox Team
 * @date   2026-05-09
 */

#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QLabel>
#include <QPushButton>
#include <QGroupBox>
#include <QApplication>
#include <QClipboard>
#include <QMenu>
#include <QCursor>
#include "components/AppMessageBox.h"
#include <QFileDialog>
#include "utils/Safety.h"
#include <QMouseEvent>
#include <QPropertyAnimation>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QShortcut>
#include <QTimer>
#include <QFrame>
#include <QSplitter>
#include <QVBoxLayout>
#include <QFileInfo>
#include <QFile>
#include <QTextStream>
#include <QDir>
#include <QDirIterator>
#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonParseError>
#include <QRegularExpression>
#include <QMessageBox>
#include <QDesktopServices>
#include <QInputMethod>
#include <QUrl>
#include <QUuid>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QStandardPaths>

#include "components/BackgroundWidget.h"
#include "components/AppDialogBase.h"
#include "components/EditionSwitchDialog.h"
#include "components/NotificationManager.h"
#include "components/SideBar.h"
#include "components/InterfaceEditBar.h"
#include "components/SubNavPanel.h"
#include "components/TaskBar.h"
#include "components/InstanceAssistantWindow.h"
#include "components/GameFloatingIcon.h"
#include "components/TouchControlOverlay.h"
#include "components/TopBar.h"
#include "components/UpdateProgressButton.h"
#include "components/FileDropOverlay.h"
#include "components/HumanCheckDialog.h"
#include "components/SystemTray.h"
#include "components/LobbyJoinPrepDialog.h"
#include "components/ResourceSyncListWindow.h"
#include "utils/ResourceVersionSyncer.h"
#include "utils/UiLayoutStore.h"
#include "utils/Schematic/SchematicDownloadTarget.h"
#include "utils/mcp/McpServer.h"
#include "utils/browserbridge/BrowserBridgeServer.h"
#include "utils/AiService.h"
#include "utils/Lobby/LobbyInstanceMatcher.h"
#include "utils/Lobby/LobbyShareLink.h"
#include "utils/BackgroundManager.h"
#include "utils/BingWallpaperManager.h"
#include "utils/CrashReporter.h"
#include "utils/PanoramaThemeManager.h"
#include "utils/Telemetry.h"
#include "utils/ThemeManager.h"
#include "pages/CreationCenterPage.h"
#include "pages/ForumAccountPage.h"
#include "pages/ForumThreadDetailPage.h"
#include "pages/AddAccountPage.h"
#include "pages/ForgeVersionListPage.h"
#include "pages/GameLaunchPage.h"
#include "pages/HomePage.h"
#include "pages/InstallInstancePage.h"
#include "pages/InstanceSelectPage.h"
#include "pages/LaunchDetailsPage.h"
#include "pages/LoaderDetailPage.h"
#include "pages/ResourcesPage.h"
#include "pages/RustEditionPage.h"
#include "pages/RustInstanceSelectPage.h"
#include "pages/RustInstanceWorkspacePage.h"
#include "pages/RustResourcesPage.h"
#include "pages/settings/StarlingSkinsPage.h"
#include "utils/horizon/HorizonAndroidApp.h"
#include "components/AppInputDialog.h"
#include "utils/AndroidBridge.h"
#include "utils/horizon/HorizonDownload.h"
#include "utils/horizon/HorizonHealth.h"
#include "utils/horizon/HorizonInstanceManager.h"
#include "utils/horizon/HorizonPaths.h"
#include "utils/horizon/HorizonModsService.h"
#include "utils/horizon/HorizonSession.h"
#include "pages/SettingsPage.h"
#include "pages/TaskDetailPage.h"
#include "pages/ModDownloadPage.h"
#include "pages/ModpackImportPage.h"
#include "pages/ModpackExportPage.h"
#include "pages/TaskListPage.h"
#include "pages/ContentDownloadPage.h"
#include "pages/ContentDetailPage.h"
#include "pages/ContentListPage.h"
#include "pages/BedrockContentPage.h"
#include "pages/BedrockContentDetailPage.h"
#include "pages/BedrockDownloadPage.h"
#include "pages/BedrockVersionDetailPage.h"
#include "pages/BedrockInstanceSelectPage.h"
#include "components/BedrockInstanceAssistantWindow.h"
#include "components/RustInstanceAssistantWindow.h"
#include "utils/BedrockLauncher.h"
#include "utils/bedrock/BedrockInstanceManager.h"
#include "pages/settings/BedrockInstanceSettingsPage.h"
#include "utils/bedrock/BedrockContentInstaller.h"
#include "pages/InstanceManagePage.h"
#include "pages/InstanceLogPage.h"
#include "pages/SearchPage.h"
#include "pages/AiChatPage.h"
#include "pages/FavoritesPage.h"
#include "pages/SkinEditorPage.h"
#include "pages/CommunitySkinDetailPage.h"
#include "pages/PluginPage.h"
#include "pages/ForumSchematicListPage.h"
#include "pages/CommunityForumPage.h"
#include "utils/ForumAccountService.h"
#include "utils/ForumContentService.h"
#include "utils/ForumImageStore.h"
#include "components/CreatePluginDialog.h"
#include "utils/plugin/PluginManager.h"
#include "utils/plugin/PluginMixinRuntime.h"
#include "utils/plugin/PluginSafetyGuard.h"
#include "components/FavoriteFolderDialog.h"
#include "components/ContentCartDialog.h"
#include "utils/GameLauncher.h"
#include "utils/GameAchievementService.h"
#include "utils/PlaytimeStats.h"
#include "utils/WorldBackupManager.h"
#include "utils/LanguageManager.h"
#include "utils/PerformanceMonitor.h"
#include "platform.h"
#include "utils/SettingsManager.h"
#include "utils/McimHelper.h"
#include "utils/SkinDownloader.h"
#include "utils/TouchScroll.h"
#include "utils/net/NetJob.h"
#include "utils/net/Download.h"
#include "utils/net/ChecksumValidator.h"
#include "utils/net/NetworkAccess.h"
#include "utils/content/ContentDownloader.h"
#include "utils/modpack/ModpackDetector.h"
#include "utils/modpack/ModpackImporter.h"
#include "utils/ClipboardMonitor.h"
#include "utils/links/LinkRouter.h"
#include "utils/PageTransitionAnimator.h"
#include "utils/ContentAnimator.h"
#include "utils/UpdateChecker.h"
#include "utils/trust/BuildChannel.h"
#include "utils/Terracotta/TerracottaClient.h"
#include "utils/MobileControlSettings.h"

#ifdef Q_OS_WIN
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#endif

#include <QPainter>
#include <QCloseEvent>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDragLeaveEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QPointer>

#include <memory>

namespace {
// 定义在文件后半段（一键安装挑选最新正式版）：Rust 版安装方块盒子资源也要用
ModVersionFile pickLatestRelease(const QList<ModVersionFile> &files, const QString &gameVersion,
                                 const QString &loader, bool *fallbackNonRelease);

// MultiMC net 层：单文件资源下载（镜像回退 + SHA1 校验 + .part 原子落盘）
void startResourceDownload(QObject *context, const QStringList &candidateUrls,
                           const QString &destPath, const QString &expectedSha1,
                           const std::function<void(bool)> &onDone,
                           const std::function<void(qint64, qint64)> &onProgress)
{
    auto dl = Net::Download::makeFile(QUrl(candidateUrls.first()), destPath);
    for (int i = 1; i < candidateUrls.size(); ++i)
        dl->addUrlFallback(QUrl(candidateUrls.at(i)));
    if (!expectedSha1.isEmpty())
    {
        dl->addValidator(new Net::ChecksumValidator(
            QCryptographicHash::Sha1, QByteArray::fromHex(expectedSha1.toLatin1())));
    }

    auto job = NetJob::Ptr(new NetJob(QFileInfo(destPath).fileName(),
                                      Net::networkAccessManager()));
    job->addNetAction(dl);

    if (onProgress)
    {
        QObject::connect(dl.get(), &NetAction::netActionProgress, context,
                         [onProgress](int, qint64 received, qint64 total) { onProgress(received, total); });
    }
    QObject::connect(job.get(), &Task::finished, context, [job, onDone]() {
        if (onDone)
            onDone(job->wasSuccessful());
    }, Qt::SingleShotConnection);
    job->start();
}

/**
 * @brief 在线整合包里「下载压缩包」在整条任务进度上占多少
 *
 * 一次安装只挂一条任务，压缩包只是前段，后面还要装游戏版本、加载器与模组，
 * 剩下的百分比留给安装阶段接着走。
 */
constexpr int kModpackDownloadPercent = 15;

/**
 * @brief 为在线整合包挑一个没被占用的实例名
 *
 * 实例列表只认 <游戏根>/versions/<实例名>/<实例名>.json，重名会直接装不进去，
 * 所以重名时依次追加 (2)、(3)…，让同一个整合包装多份也能成功。
 */
QString uniqueInstanceName(const QString &gameRoot, const QString &preferred)
{
    QString base = Safety::safeFileName(preferred.trimmed(), QString());
    if (base.isEmpty())
        base = QStringLiteral("整合包");

    const QString versionsDir = gameRoot + QStringLiteral("/versions");
    QString candidate = base;
    int suffix = 2;
    while (QFile::exists(versionsDir + QLatin1Char('/') + candidate
                         + QLatin1Char('/') + candidate + QStringLiteral(".json"))) {
        candidate = QStringLiteral("%1 (%2)").arg(base).arg(suffix++);
        if (suffix > 999)
            break;
    }
    return candidate;
}

// 联机大厅地址（host:port / http(s)://host:port）→ host + 端口，默认 25565
bool parseLobbyAddress(const QString &text, QString *host, quint16 *port)
{
    QString value = text.trimmed();
    if (value.isEmpty())
        return false;
    if (value.startsWith(QStringLiteral("http://")))
        value.remove(0, 7);
    else if (value.startsWith(QStringLiteral("https://")))
        value.remove(0, 8);
    while (value.endsWith(QLatin1Char('/')))
        value.chop(1);

    quint16 parsedPort = 25565;
    QString parsedHost = value;
    const int colon = value.lastIndexOf(QLatin1Char(':'));
    if (colon > 0 && value.indexOf(QLatin1Char(':')) == colon)
    {
        bool ok = false;
        const int candidate = value.mid(colon + 1).toInt(&ok);
        if (ok && candidate > 0 && candidate <= 65535)
        {
            parsedPort = quint16(candidate);
            parsedHost = value.left(colon);
        }
    }

    if (parsedHost.isEmpty())
        return false;
    if (host)
        *host = parsedHost;
    if (port)
        *port = parsedPort;
    return true;
}
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_instanceSelectPage(nullptr)
    , m_overlayAssistantWindow(nullptr)
    , m_launchDetailsPage(nullptr)
    , m_installInstancePage(nullptr)
    , m_loaderDetailPage(nullptr)
    , m_forgeVersionListPage(nullptr)
    , m_taskListPage(nullptr)
    , m_taskDetailPage(nullptr)
    , m_modDownloadPage(nullptr)
    , m_modDetailPage(nullptr)
    , m_localModDetailPage(nullptr)
    , m_modpackImportPage(nullptr)
    , m_modpackExportPage(nullptr)
    , m_searchPage(nullptr)
    , m_contentDownloadPage(nullptr)
    , m_contentDetailPage(nullptr)
    , m_contentListPage(nullptr)
    , m_resourcesPage(nullptr)
    , m_instanceManagePage(nullptr)
    , m_aiChatPage(nullptr)
    , m_javaDownloadPage(nullptr)
    , m_skinEditorPage(nullptr)
    , m_clipboardMonitor(nullptr)
    , m_backgroundWidget(nullptr)
    , m_gameLauncher(nullptr)
    , m_pageAnimator(nullptr)
    , m_contentAnimator(nullptr)
    , m_previousPage(PageIndex::HomePage)
    , m_hasPreviousPage(false)
    , m_lastSidebarIndex(0)
    , m_lastChildSidebarIndex{-1, -1, -1, -1, -1, -1, -1, -1, -1, -1}
{
    ui->setupUi(this);

    // 接受外部拖入的方块盒子更新安装包（setup/portable 等），松开即走安装流程
    setAcceptDrops(true);

    // Rust 版资源安装由官方启动器执行：全局给一次结果提示
    connect(HorizonModsService::instance(), &HorizonModsService::installFinished, this,
            [this](bool ok, const QString &message) {
        if (m_horizonWebDownloadActive) {
            const QString title = m_horizonWebDownloadTitle;
            m_horizonWebDownloadActive = false;
            m_horizonWebDownloadTitle.clear();
            QString firstLine = message.section(QLatin1Char('\n'), 0, 0).trimmed();
            if (firstLine.size() > 80)
                firstLine = firstLine.left(79) + QChar(0x2026);
            LinkRouter::instance()->setWebPageDownloadStatus(
                ok ? tr("已下载并安装：%1").arg(title)
                   : tr("下载失败：%1").arg(firstLine),
                false);
        }
        if (ok)
            NotificationManager::showSuccess(this, message);
        else
            NotificationManager::showError(this, message);
    });

    // 初始化页面初始化状态跟踪
    m_pageInitialized[PageIndex::InstanceSelectPage] = false;
    m_pageInitialized[PageIndex::AccountManagePage] = false;
    m_pageInitialized[PageIndex::LaunchDetailsPage] = false;
    m_pageInitialized[PageIndex::InstallInstancePage] = false;
    m_pageInitialized[PageIndex::LoaderDetailPage] = false;
    m_pageInitialized[PageIndex::ForgeVersionListPage] = false;
    m_pageInitialized[PageIndex::TaskListPage] = false;
    m_pageInitialized[PageIndex::TaskDetailPage] = false;
    m_pageInitialized[PageIndex::ModDownloadPage] = false;
    m_pageInitialized[PageIndex::ModDetailPage] = false;
    m_pageInitialized[PageIndex::ModpackImportPage] = false;
    m_pageInitialized[PageIndex::SearchPage] = false;
    m_pageInitialized[PageIndex::ContentDownloadPage] = false;
    m_pageInitialized[PageIndex::ContentDetailPage] = false;
    m_pageInitialized[PageIndex::ContentListPage] = false;
    m_pageInitialized[PageIndex::InstanceManagePage] = false;
    m_pageInitialized[PageIndex::ModpackExportPageIndex] = false;
    m_pageInitialized[PageIndex::AiChatPage] = false;
    m_pageInitialized[PageIndex::SkinEditorPage] = false;
    m_pageInitialized[PageIndex::CommunityPage] = false;

    initUI();
    initPages();
    initGameLauncher();

    // Set initial page title
    m_topBar->setMainTitle();
    
    // Connect window control signals from top bar
    connect(m_topBar, &TopBar::minimizeWindowRequested, this, &MainWindow::showMinimized);
    connect(m_topBar, &TopBar::maximizeWindowRequested, this, &MainWindow::toggleMaximized);
    connect(m_topBar, &TopBar::closeWindowRequested, this, &MainWindow::close);
    // Connect back button signal
    connect(m_topBar, &TopBar::backClicked, this, &MainWindow::onTopBarBackClicked);
    // Connect scroll to top and refresh signals
    connect(m_topBar, &TopBar::scrollToTopClicked, this, &MainWindow::onScrollToTop);
    connect(m_topBar, &TopBar::refreshClicked, this, &MainWindow::onRefreshClicked);
    // Connect instance select signal
    connect(m_topBar, &TopBar::instanceSelectClicked, this, &MainWindow::onInstanceSelectClicked);
    // Connect instance settings signal
    connect(m_topBar, &TopBar::instanceSettingsClicked, this, &MainWindow::onInstanceSettingsClicked);
    // Connect instance assistant signal
    connect(m_topBar, &TopBar::instanceAssistantClicked, this, &MainWindow::openInstanceAssistant);
    
    // Connect account manage signal
    connect(m_topBar, &TopBar::accountManageClicked, this, &MainWindow::onAccountManageClicked);
    connect(m_topBar, &TopBar::launchGameClicked, this, qOverload<>(&MainWindow::onLaunchGameClicked));
    connect(m_topBar, &TopBar::searchClicked, this, &MainWindow::onSearchClicked);
    // 手机端「扫描」：打开扫码登录电脑端的整页扫码界面（桌面端顶栏没有这枚按钮）
    connect(m_topBar, &TopBar::scanQrClicked, this, &MainWindow::showQrScanPage);
    // 顶栏「系统消息 / 聊天」快捷卡：社区为常驻功能，始终显示
    m_topBar->setForumCardVisible(true);
    connect(m_topBar, &TopBar::forumNotificationsClicked, this, &MainWindow::onForumNotificationsClicked);
    connect(m_topBar, &TopBar::forumChatClicked, this, &MainWindow::onForumChatClicked);
    // Connect game edition switch (Java版 / 基岩版 / Rust版)
    // 顶栏版本入口常驻：点一下弹出居中的版本选择窗口，三版都在里面选
    connect(m_topBar, &TopBar::editionSwitchRequested, this, &MainWindow::openEditionSwitchDialog);
    connect(m_taskBar, &TaskBar::showTaskListPageRequested, this, &MainWindow::onShowTaskListPageRequested);
    connect(m_taskBar, &TaskBar::taskDetailRequested, this, &MainWindow::onTaskDetailRequested);

    // 桌面端系统托盘：关窗收进托盘、托盘里也能打开设置或彻底退出
    setupSystemTray();

    connect(LanguageManager::instance(), &LanguageManager::languageChanged, this, [this]() {
        ui->retranslateUi(this);
        m_topBar->setMainTitle();
    });

    connect(BackgroundManager::instance(), &BackgroundManager::backgroundChanged, this, [this]() {
        updateBackgroundWidget();
        ThemeManager::instance()->applyThemeColor();
    });

    // 深色主题下给壁纸叠暗纱，切换主题时立即跟随
    auto syncDarkScrim = [this]() {
        if (!m_backgroundWidget)
            return;
        m_backgroundWidget->setDarkScrimEnabled(
            ThemeManager::instance()->currentTheme() == ThemeManager::DarkTheme);
    };
    connect(ThemeManager::instance(), &ThemeManager::themeChanged, this,
            [syncDarkScrim](ThemeManager::ThemeType) { syncDarkScrim(); });
    syncDarkScrim();

    // 转速只是天空盒的内部参数，单独响应即可，不必重建整套样式表
    connect(BackgroundManager::instance(), &BackgroundManager::rotatingSpeedChanged, this,
            [this](int percent) {
                m_backgroundWidget->setRotatingSpeed(percent);
            });

    updateBackgroundWidget();

    // 旋转背景素材按需下载：当前主题六张图下完后立刻换成实景
    connect(PanoramaThemeManager::instance(), &PanoramaThemeManager::themeReady, this,
            [this](const QString &themeId) {
        BackgroundManager *bg = BackgroundManager::instance();
        if (!m_backgroundWidget || bg->currentMode() != BackgroundManager::Rotating
            || effectiveRotatingScene() != themeId) {
            return;
        }
        m_backgroundWidget->setPanoramaSource(themeId, PanoramaThemeManager::themeDir(themeId));
    });
    connect(PanoramaThemeManager::instance(), &PanoramaThemeManager::themeFailed, this,
            [this](const QString &themeId, const QString &reason) {
        BackgroundManager *bg = BackgroundManager::instance();
        if (bg->currentMode() == BackgroundManager::Rotating
            && effectiveRotatingScene() == themeId) {
            NotificationManager::showErrorWithNetworkCheck(this, tr("旋转背景下载失败：%1").arg(reason));
        }
    });

    // 方块盒子账户 ⇄ 顶栏账户卡片：登录后顶栏展示社区账户的头像与昵称
    auto *forumAccount = ForumAccountService::instance();
    connect(forumAccount, &ForumAccountService::userChanged, this,
            [this](const ForumUser &) { syncTopBarAccount(); });
    // 第三方登录在后台等到结果时提示一句：多半是安卓上切成浏览器 / 微信授权时进程被
    // 系统回收，重开软件把那次授权接回来才登上的。账号页还没建出来时由这里说话，
    // 已经建出来时账号页自己会提示，别弹两条。
    connect(forumAccount, &ForumAccountService::oauthLoginSucceeded, this,
            [this](const ForumUser &user) {
                if (m_forumAccountPage)
                    return;
                NotificationManager::showSuccess(
                    this, tr("已登录方块盒子论坛：%1").arg(user.displayName));
            });
    connect(forumAccount, &ForumAccountService::sessionExpired, this,
            [this]() { syncTopBarAccount(); });
    // 论坛开了人机验证：请求被拦下来就弹滑块，验完再继续
    connect(forumAccount, &ForumAccountService::humanCheckRequired, this,
            &MainWindow::onHumanCheckRequired);

    // Rust 版的启动身份可能是 Horizon 里登录的微软账号（角色页选中的正版角色）：
    // 账号是异步读出来的，读完 / 换了账号后顶栏跟着对上
    connect(HorizonSession::instance(), &HorizonSession::accountChanged, this, [this]() {
        if (m_edition == GameEdition::Rust)
            restoreDefaultAccount();
    });

    // 自动登录：从保存的账户文件中恢复默认账户
    restoreDefaultAccount();

    // 上次登录过方块盒子账户的话，启动后先用本地会话静默恢复登录：
    // 令牌还有效就继续用（顺带刷新昵称、头像和未读通知），
    // 已经失效交给 sessionExpired 把界面退回未登录；
    // 断网时保留上次的登录状态，不弹错误打扰用户。
    if (forumAccount->hasSession())
        forumAccount->refreshProfile();

    // 加载保存的实例路径
    loadCurrentInstancePath();

    // 上次停在哪个游戏版本就按哪个版本起来：安卓上进程经常被系统回收，
    // 只在内存里记着版本的话，重开就退回 Java 版，用户会以为「切不过去」。
    restoreGameEdition(SettingsManager::instance()->currentGameEdition());

    // 初始化剪贴板监听
    m_clipboardMonitor = new ClipboardMonitor(this);
    connect(m_clipboardMonitor, &ClipboardMonitor::linkDetected,
            this, &MainWindow::onClipboardLinkDetected);

    // 详情页里点到方块盒子能解析的链接（帖子、一键加入、CF / Modrinth 资源页）
    // 都在软件内打开：具体跳哪个页面由这里统一登记
    setupLinkRouter();

// 初始化快捷键
    reloadShortcuts();

    // ── 本地 MCP 服务器（外部 AI 客户端接入）──
    // 默认关闭；设置页打开后才监听。工具复用 AI 助手页的 AiService，
    // 这样下载 / 改版本这类靠信号驱动的工具也能正常工作。
    m_mcpServer = new McpServer(this);
    m_mcpServer->setAiServiceProvider([this]() -> AiService * {
        ensurePageInitialized(PageIndex::AiChatPage);
        return m_aiChatPage ? m_aiChatPage->aiService() : nullptr;
    });
    connect(m_mcpServer, &McpServer::statusChanged, this,
            [this](bool running, quint16 port, const QString &detail) {
        m_mcpRunning = running;
        m_mcpRunningPort = running ? port : 0;
        m_mcpStatusDetail = detail;
        syncMcpStatusToSettingsPage();
    });
    applyMcpServerSettings();

    // ── 浏览器扩展本地桥接（Chrome / Edge 扩展把下载交回启动器）──
    // 同样默认关闭：设置页里勾选并生成连接码后才监听，扩展那边填同一个连接码。
    m_browserBridge = new BrowserBridgeServer(this);
    m_browserBridge->setMainWindow(this);
    connect(m_browserBridge, &BrowserBridgeServer::statusChanged, this,
            [this](bool running, quint16 port, const QString &detail) {
        m_browserBridgeRunning = running;
        m_browserBridgeRunningPort = running ? port : 0;
        m_browserBridgeStatusDetail = detail;
        syncBrowserBridgeStatusToSettingsPage();
    });
    applyBrowserBridgeSettings();

    // 非官方构建：主窗口真正显示后提示一次风险（非阻塞，同一个进程只提示一次）。
    // 主窗口是在异步初始化结束后才 show() 的，固定延时可能早于显示，
    // 所以用短间隔定时器等 isVisible() 变真就停，提示条才会落在主窗口上。
    if (!BuildChannel::isOfficialBuild())
    {
        auto *noticeTimer = new QTimer(this);
        noticeTimer->setInterval(500);
        connect(noticeTimer, &QTimer::timeout, this, [this, noticeTimer]() {
            static bool shown = false; // 同一进程只弹一次
            if (shown || !isVisible())
                return;
            shown = true;
            noticeTimer->stop();
            noticeTimer->deleteLater();
            NotificationManager::showInfo(this, BuildChannel::riskNoticeText(), 12000);
        });
        noticeTimer->start();
    }

    // 语言包按需下载：上次选的是不随安装包内置的语言、本机又还没下好语言包时，
    // 启动后先在后台补一次，下好提示重启即可切回；失败只提示一句，不打断使用。
    // 软件升级后同一套逻辑也会把旧版本的语言包换成新版（缺的新文案才不会退回中文）。
    LanguageManager *languagePacks = LanguageManager::instance();
    LanguageManager::Language packToFetch = LanguageManager::Chinese;
    bool needPackFetch = false;
    bool isPackRefresh = false;
    if (languagePacks->hasPendingLanguagePack()) {
        packToFetch = languagePacks->pendingLanguagePack();
        needPackFetch = true;
    } else {
        const LanguageManager::Language current = languagePacks->currentLanguage();
        if (LanguageManager::needsLanguagePackRefresh(current)) {
            packToFetch = current;
            needPackFetch = true;
            isPackRefresh = true;
        }
    }
    if (needPackFetch)
    {
        const QString packName = LanguageManager::nativeName(packToFetch);

        connect(languagePacks, &LanguageManager::languagePackDownloadFinished, this,
                [this, packToFetch, packName](LanguageManager::Language lang) {
            if (lang != packToFetch)
                return;
            NotificationManager::showSuccess(this,
                tr("「%1」语言包已下载完成，重启方块盒子后即可切换。").arg(packName), 10000);
        });
        connect(languagePacks, &LanguageManager::languagePackDownloadFailed, this,
                [this, packToFetch](LanguageManager::Language lang, const QString &error) {
            if (lang != packToFetch)
                return;
            NotificationManager::showInfo(this,
                tr("语言包下载失败：%1，可在「设置 → 界面设置 → 语言」里重试。").arg(error), 10000);
        });
        languagePacks->downloadLanguagePack(packToFetch, isPackRefresh);
    }
}

void MainWindow::setupSystemTray()
{
    // 手机 / 平板没有系统托盘；个别精简 Linux 桌面也没有托盘服务，
    // 这两种情况不建托盘，关窗行为保持「直接退出」
    if (Platform::isMobile() || !SystemTray::isAvailable())
        return;

    m_systemTray = new SystemTray(this);
    connect(m_systemTray, &SystemTray::showWindowRequested, this, &MainWindow::showFromTray);
    connect(m_systemTray, &SystemTray::openSettingsRequested, this, &MainWindow::openSettingsFromTray);
    connect(m_systemTray, &SystemTray::quitRequested, this, &MainWindow::quitFromTray);

    // 快捷菜单里的常用入口：先把窗口叫回来，再走原来的页面入口，
    // 这样侧边栏、顶栏标题和页面初始化的状态都跟从前门点进来一致。
    connect(m_systemTray, &SystemTray::launchGameRequested, this, [this]() {
        showFromTray();
        onLaunchGameClicked();
    });
    connect(m_systemTray, &SystemTray::openInstanceManagerRequested, this, [this]() {
        showFromTray();
        onInstanceSelectClicked();
    });
    connect(m_systemTray, &SystemTray::openResourcesRequested, this, [this]() {
        showFromTray();
        setSideBarVisible(true);
        m_topBar->setAccountCardVisible(true);
        m_topBar->setWindowControlCardVisible(true);
        m_sideBar->setSelectedIndex(1);
        onParentNavClicked(1);
    });
    connect(m_systemTray, &SystemTray::openTaskListRequested, this, [this]() {
        showFromTray();
        onShowTaskListPageRequested();
    });
    connect(m_systemTray, &SystemTray::openAiRequested, this, [this]() {
        showFromTray();
        setSideBarVisible(true);
        m_topBar->setAccountCardVisible(true);
        m_topBar->setWindowControlCardVisible(true);
        m_sideBar->setSelectedIndex(3);
        onParentNavClicked(3);
    });
    connect(m_systemTray, &SystemTray::openMemoryOptimizeRequested, this, [this]() {
        showFromTray();
        showMemoryOptimizePage();
    });
    connect(m_systemTray, &SystemTray::checkUpdatesRequested, this, [this]() {
        showFromTray();
        UpdateChecker::instance()->checkForUpdates(this, false);
    });

    // 托盘菜单是系统级菜单，不会收到 QWidget 的 LanguageChange，语言切换后单独刷一次文案
    connect(LanguageManager::instance(), &LanguageManager::languageChanged,
            m_systemTray, &SystemTray::retranslateUi);
    // 托盘里的「当前实例 / 版本」是主窗口组织好的句子，语言切换后也要跟着重算
    connect(LanguageManager::instance(), &LanguageManager::languageChanged,
            this, [this]() { refreshTrayInfo(); });

    refreshTrayInfo();
    m_systemTray->show();
}

void MainWindow::refreshTrayInfo()
{
    if (!m_systemTray)
        return;

    m_systemTray->setEditionLabel(GameEditionInfo::name(m_edition));

    QString hint;
    switch (m_edition) {
    case GameEdition::Java:
        hint = m_currentInstancePath.isEmpty()
                   ? tr("还没有选择实例，点击这里去挑选")
                   : tr("当前实例：%1").arg(instanceDisplayName(m_currentInstancePath));
        break;
    case GameEdition::Bedrock:
        hint = tr("启动当前基岩版实例");
        break;
    case GameEdition::Rust:
        hint = tr("启动当前 Rust 版实例");
        break;
    }
    m_systemTray->setLaunchHint(hint);
}

void MainWindow::showFromTray()
{
    // 最小化状态和「已经收进托盘」都要照顾到：先还原窗口状态，再提到前台
    if (isMinimized())
        setWindowState((windowState() & ~Qt::WindowMinimized) | Qt::WindowActive);

    show();
    raise();
    activateWindow();
}

void MainWindow::hideToTray()
{
    if (!m_systemTray)
        return;

    // 第一次收进托盘时说明一下，免得用户以为软件已经关掉、又去点图标开第二个
    SettingsManager *settings = SettingsManager::instance();
    if (!settings->getProperty(QStringLiteral("tray/hintShown"), false).toBool())
    {
        settings->setProperty(QStringLiteral("tray/hintShown"), true);
        m_systemTray->showBalloon(
            tr("方块盒子已最小化到系统托盘"),
            tr("软件仍在后台运行，点托盘图标可以重新打开窗口；右键托盘图标选「退出方块盒子」才是彻底退出。"),
            6000);
    }

    // 主窗口的弹窗 / 覆盖层都挂在它下面，跟着一起收起来
    hide();
}

void MainWindow::openSettingsFromTray()
{
    showFromTray();

    // 与点击侧边栏「设置」一致：恢复侧边栏与顶栏后切到设置页（默认落在「常规设置」，
    // 托盘开关就在这一页的「启动行为」里）
    m_topBar->setAccountCardVisible(true);
    m_topBar->setWindowControlCardVisible(true);
    setSideBarVisible(true);
    onSideBarItemClicked(2);
}

void MainWindow::quitFromTray()
{
    // 用户明确要退出：先撤托盘图标（避免进程结束后托盘里留个点不动的残影）
    m_quitConfirmed = true;
    if (m_systemTray)
        m_systemTray->hide();

    // 走正常关窗路径；窗口正收在托盘里时个别平台不会派发关闭事件，
    // 再用 quit() 兜底结束事件循环（析构清理照常执行）
    close();
    QTimer::singleShot(0, qApp, []() { QCoreApplication::quit(); });
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    // 桌面端「关闭」只是把窗口收进托盘：进程继续在后台跑，真正退出走托盘菜单。
    // 用户明确点了退出、系统没有托盘，或者设置里关掉了这个行为时，按老规矩关窗退出。
    const bool closeToTray = !m_quitConfirmed
        && m_systemTray && m_systemTray->isVisible()
        && SettingsManager::instance()->isCloseToTrayEnabled();

    if (!closeToTray)
    {
        event->accept();
        return;
    }

    event->ignore();
    hideToTray();
}

void MainWindow::applyMcpServerSettings()
{
    if (!m_mcpServer)
    {
        return;
    }

    SettingsManager *settings = SettingsManager::instance();
    const bool enabled = settings->getProperty(QStringLiteral("mcp/enabled"), false).toBool();
    const int portValue = settings->getProperty(QStringLiteral("mcp/port"), 17890).toInt();
    const bool allowWrite = settings->getProperty(QStringLiteral("mcp/allowWrite"), false).toBool();

    QString token = settings->getProperty(QStringLiteral("mcp/token"), QString()).toString().trimmed();
    if (token.isEmpty())
    {
        token = QUuid::createUuid().toString(QUuid::WithoutBraces).remove('-');
        settings->setProperty(QStringLiteral("mcp/token"), token);
    }

    if (!enabled)
    {
        m_mcpServer->stop();
        m_mcpRunning = false;
        m_mcpRunningPort = 0;
        m_mcpStatusDetail.clear();
        syncMcpStatusToSettingsPage();
        return;
    }

    const quint16 port = static_cast<quint16>(qBound(1024, portValue, 65535));
    if (m_mcpServer->isRunning() && m_mcpServer->port() == port)
    {
        // 只改了令牌 / 写权限：原地生效，不用断开已连接的客户端
        m_mcpServer->setToken(token);
        m_mcpServer->setAllowWrite(allowWrite);
        m_mcpRunning = true;
        m_mcpRunningPort = port;
        m_mcpStatusDetail.clear();
        syncMcpStatusToSettingsPage();
        return;
    }

    QString error;
    if (!m_mcpServer->start(port, token, allowWrite, &error))
    {
        m_mcpRunning = false;
        m_mcpRunningPort = 0;
        m_mcpStatusDetail = error;
        syncMcpStatusToSettingsPage();
    }
}

void MainWindow::syncMcpStatusToSettingsPage()
{
    if (!m_stackedWidget)
    {
        return;
    }
    QScrollArea *area = qobject_cast<QScrollArea *>(
        m_stackedWidget->widget(static_cast<int>(PageIndex::SettingsPage)));
    if (!area)
    {
        return;
    }
    SettingsPage *page = qobject_cast<SettingsPage *>(area->widget());
    if (page)
    {
        page->setMcpServerStatus(m_mcpRunning, m_mcpRunningPort, m_mcpStatusDetail);
    }
}

void MainWindow::applyBrowserBridgeSettings()
{
    if (!m_browserBridge)
    {
        return;
    }

    SettingsManager *settings = SettingsManager::instance();
    const bool enabled =
        settings->getProperty(QStringLiteral("browserBridge/enabled"), false).toBool();
    const int portValue =
        settings->getProperty(QStringLiteral("browserBridge/port"), 17892).toInt();

    QString token =
        settings->getProperty(QStringLiteral("browserBridge/token"), QString()).toString().trimmed();
    if (token.isEmpty())
    {
        token = QUuid::createUuid().toString(QUuid::WithoutBraces).remove('-');
        settings->setProperty(QStringLiteral("browserBridge/token"), token);
    }

    m_browserBridge->setDefaultThreadCount(settings->getDownloadThreadCount());

    if (!enabled)
    {
        m_browserBridge->stop();
        m_browserBridgeRunning = false;
        m_browserBridgeRunningPort = 0;
        m_browserBridgeStatusDetail.clear();
        syncBrowserBridgeStatusToSettingsPage();
        return;
    }

    const quint16 port = static_cast<quint16>(qBound(1024, portValue, 65535));
    m_browserBridge->setToken(token);
    if (m_browserBridge->isRunning() && m_browserBridge->port() == port)
    {
        m_browserBridgeRunning = true;
        m_browserBridgeRunningPort = port;
        m_browserBridgeStatusDetail.clear();
        syncBrowserBridgeStatusToSettingsPage();
        return;
    }

    QString error;
    if (!m_browserBridge->start(port, token, &error))
    {
        m_browserBridgeRunning = false;
        m_browserBridgeRunningPort = 0;
        m_browserBridgeStatusDetail = error;
        syncBrowserBridgeStatusToSettingsPage();
    }
}

void MainWindow::syncBrowserBridgeStatusToSettingsPage()
{
    if (!m_stackedWidget)
    {
        return;
    }
    QScrollArea *area = qobject_cast<QScrollArea *>(
        m_stackedWidget->widget(static_cast<int>(PageIndex::SettingsPage)));
    if (!area)
    {
        return;
    }
    SettingsPage *page = qobject_cast<SettingsPage *>(area->widget());
    if (page)
    {
        page->setBrowserBridgeStatus(m_browserBridgeRunning, m_browserBridgeRunningPort,
                                     m_browserBridgeStatusDetail);
    }
}

void MainWindow::setupLinkRouter()
{
    LinkRouter::Handlers handlers;
    handlers.openForumThread = [this](int threadId) {
        if (threadId > 0)
            showForumThread(threadId);
    };
    handlers.openForumBoard = [this](const QString &slug, const QString &boardName) {
        if (!slug.isEmpty())
            showForumBoard(slug, boardName);
    };
    handlers.handleJoinLink = [this](const QString &url) { handleExternalJoinUrl(url); };
    handlers.openContentDetail = [this](const ModInfo &info, ContentType type) {
        if (type == ContentType::Mod)
            showModDetailPage(info, m_currentInstanceVersion, m_currentInstanceLoader);
        else
            // 通过链接直接打开资源详情：保留侧边栏但不展开子导航
            showContentDetailPage(info, type, QString(), QString(), true);
    };
    handlers.handleHorizonDownload = [this](const QUrl &url, const QString &fileName,
                                            const QUrl &pageUrl, const QString &kindKey) {
        handleHorizonWebDownload(url, fileName, pageUrl, kindKey);
    };
    LinkRouter::instance()->setHandlers(handlers);
}

MainWindow::~MainWindow()
{
    // 本地 MCP 服务器：先停掉再断开状态信号，避免子对象析构时回调到已析构的成员
    if (m_mcpServer)
    {
        m_mcpServer->disconnect(this);
        m_mcpServer->stop();
    }

    // 浏览器扩展桥接：先摘掉主窗口，停任务时不会再往半析构的界面弹通知
    if (m_browserBridge)
    {
        m_browserBridge->disconnect(this);
        m_browserBridge->setMainWindow(nullptr);
        m_browserBridge->stop();
    }

    // 关软件时把「正在游玩」的记录撤掉（尽力而为，断网时服务端 2 分钟后自动清）
    stopLobbyPlayReport();

    // 关软件时如果游戏还在跑，也把这段游玩时长结算掉（下次启动不会少算）
    PlaytimeStatsService::instance()->endSession();

    // 实例助手是独立顶层窗口，不挂在主窗口下，退出时这里手动释放（多开：逐个释放）
    qDeleteAll(m_assistantWindows);
    m_assistantWindows.clear();
    delete m_overlayAssistantWindow;
    m_overlayAssistantWindow = nullptr;
    delete m_bedrockInstanceAssistantWindow;
    m_bedrockInstanceAssistantWindow = nullptr;
    delete m_rustInstanceAssistantWindow;
    m_rustInstanceAssistantWindow = nullptr;

    // Windows 的屏幕触屏控件是独立的顶层悬浮窗（没有父对象），退出时手动释放；
    // 手机 / 鸿蒙的悬浮层是主窗口子控件，交给 Qt 随父窗口一起销毁。
    if (m_touchControlOverlay && !m_touchControlOverlay->parent()) {
        m_touchControlOverlay->hide();
        delete m_touchControlOverlay;
        m_touchControlOverlay = nullptr;
    }
    delete ui;
}

void MainWindow::initUI()
{
    // 开始测量UI初始化时间
    PerformanceMonitor::instance()->startMeasurement("界面初始化");

    // Set window properties
    setWindowTitle(tr(""));
    // 非官方构建（打包脚本没传 BLOCKBOX_OFFICIAL_BUILD）：标题追加显式水印，
    // 任务栏 / Alt-Tab 里也能一眼看出这不是官方发布。官方构建标题保持不变
    // （自绘标题栏原本就是空标题，这里不额外加应用名）。
    if (!BuildChannel::isOfficialBuild())
        setWindowTitle(tr("方块盒子") + BuildChannel::windowTitleSuffix());
#if defined(Q_OS_ANDROID) || defined(HARMONY_OS)
    if (Platform::isMobile()) {
        // 移动端：不限制最小尺寸——任何最小高度都可能比屏幕高，把底部内容挤出屏幕。
        // 窗口直接按当前屏幕可用区域给尺寸，之后完全跟随系统给的窗口大小。
        // （此前只有安卓生效，鸿蒙手机同样存在该问题；鸿蒙电脑仍走桌面分支）
        setMinimumSize(1, 1);
        if (QScreen *screen = QGuiApplication::primaryScreen())
            resize(screen->availableSize());
    } else
#endif
    {
        setMinimumSize(1200, 800);
    }
    
    // Remove system title bar and use custom title bar
    setWindowFlags(Qt::FramelessWindowHint);

    // Create central widget and main layout
    QWidget *centralWidget = new QWidget(this);
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // Create top bar
    m_topBar = new TopBar(this);
    mainLayout->addWidget(m_topBar);

    // 顶部标题栏与内容区之间的分割线
    QFrame *topBarSeparator = new QFrame();
    topBarSeparator->setObjectName("topBarSeparator");
    topBarSeparator->setFrameShape(QFrame::HLine);
    topBarSeparator->setFrameShadow(QFrame::Plain);
    mainLayout->addWidget(topBarSeparator);

    // Create content area layout (sidebar + main content)
    QWidget *contentArea = new QWidget();
    QHBoxLayout *contentLayout = new QHBoxLayout(contentArea);
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->setSpacing(0);

    // Create sidebar
    m_sideBar = new SideBar(this);
    contentLayout->addWidget(m_sideBar);

    // 应用内更新：下载开始后侧边栏底部出现圆形进度按钮（完成变绿，点击重启安装）
    UpdateProgressButton *updateProgressButton = new UpdateProgressButton(m_sideBar);
    m_sideBar->setUpdateButton(updateProgressButton);

    // 子导航面板：悬浮气泡，不占用布局空间，贴靠侧边栏绘制
    m_subNavPanel = new SubNavPanel(contentArea);
    m_subNavPanel->setSideBar(m_sideBar);
    m_subNavPanel->setVisible(false);
    connect(m_sideBar, &SideBar::sidebarWidthChanged, this, [this](int) {
        if (m_subNavPanel)
            m_subNavPanel->updateFloatGeometry();
    });
    contentArea->installEventFilter(this);
    m_mainContentArea = contentArea;

    // Vertical separator between sidebar and content area：加宽命中区，支持左右拖拽调宽
    m_sideSeparator = new QFrame();
    m_sideSeparator->setObjectName("sideSeparator");
    m_sideSeparator->setFrameShape(QFrame::NoFrame);
    m_sideSeparator->setFrameShadow(QFrame::Plain);
    m_sideSeparator->setFixedWidth(5);
    m_sideSeparator->setCursor(Qt::SplitHCursor);
    m_sideSeparator->setToolTip(tr("拖动调整左栏宽度"));
    m_sideSeparator->installEventFilter(this);
    contentLayout->addWidget(m_sideSeparator);

    // Create a wrapper to center the stacked widget with a max width
    QWidget *contentWrapper = new QWidget();
    contentWrapper->setObjectName("contentWrapper");
    contentWrapper->installEventFilter(this);
    QHBoxLayout *wrapperLayout = new QHBoxLayout(contentWrapper);
    wrapperLayout->setContentsMargins(0, 0, 0, 0);
    m_wrapperLayout = wrapperLayout;

    // 背景层铺满整个主窗口（含顶栏与左侧导航栏，不止 contentWrapper）：
    // 必应壁纸/旋转/流光等模式由 BackgroundWidget 绘制背景，若只覆盖内容区，
    // 透明顶栏/侧边栏会透出 QMainWindow 的深色底色（#0F172A），导致对应区域变黑。
    centralWidget->installEventFilter(this);
    m_backgroundWidget = new BackgroundWidget(centralWidget);
    m_backgroundWidget->lower();

    // Create stacked widget for pages
    m_stackedWidget = new QStackedWidget(this);
    wrapperLayout->addWidget(m_stackedWidget, 1);

    // Initialize page transition animator
    m_pageAnimator = new PageTransitionAnimator(m_stackedWidget, this);
    m_pageAnimator->setTransitionType(PageTransitionAnimator::FadeSlideUp);
    m_pageAnimator->setDuration(350);

    // Initialize content entrance animator
    m_contentAnimator = new ContentAnimator(this);

    // After transition, animate content entrance
    connect(m_pageAnimator, &PageTransitionAnimator::transitionFinished, this, [this]()
    {
        QWidget *current = m_stackedWidget->currentWidget();
        if (current)
        {
            // 账户管理页是论坛账户 / 经典两个界面的容器，入场动画要作用在内层页面上
            QWidget *contentPage = current;
            if (m_accountUiStack && current == m_accountUiStack && m_accountUiStack->currentWidget())
                contentPage = m_accountUiStack->currentWidget();

            animateContentEntrance(contentPage);
            // 页面切换动画结束后，强制刷新含 Skin3DWidget 的页面的 3D 皮肤控件
            // 原因：PageTransitionAnimator 的 FadeSlideUp 动画期间会给页面应用 QGraphicsOpacityEffect，
            // 该 effect 会破坏其子 QOpenGLWidget (Skin3DWidget) 的 GL 渲染。
            // 动画结束后 effect 被移除，但 Skin3DWidget 不会自动重绘，需手动触发。
            if (current == m_skinEditorPage && m_skinEditorPage)
            {
                m_skinEditorPage->refreshSkin3DPreview();
            }
            // 皮肤库作品详情页同样带 3D 预览：动画结束后重绘一次
            if (current == m_communitySkinDetailPage && m_communitySkinDetailPage)
            {
                m_communitySkinDetailPage->refreshPreviewAfterTransition();
            }
        }
    });

    contentLayout->addWidget(contentWrapper, 1);

    // Add content area to main layout
    mainLayout->addWidget(contentArea, 1);

    // 任务栏：悬浮叠在内容区底部（不占布局空间），有任务时滑入
    m_taskBar = new TaskBar(contentArea);
    m_taskBar->updateFloatGeometry();

    // 界面编辑悬浮条：只有进入编辑模式后才显示，平时不占位置
    m_uiEditBar = new InterfaceEditBar(contentArea);
    m_uiEditBar->hide();

#if defined(Q_OS_ANDROID) || defined(HARMONY_OS) || defined(Q_OS_WIN)
    // 游戏内触屏键位悬浮层（布局取「操作设置」保存的触屏布局）：
    // 手机 / 鸿蒙电脑铺在主窗口里；Windows 的游戏是独立窗口，
    // 做成不抢焦点的独立悬浮窗，由带定时器的 updateDesktopTouchOverlay 跟着游戏窗口。
#if defined(Q_OS_WIN)
    m_touchControlOverlay = new TouchControlOverlay(nullptr);
    m_touchControlOverlay->setFloatingOverlay(true);
#else
    m_touchControlOverlay = new TouchControlOverlay(this);
#endif
    m_touchControlOverlay->hide();
    connect(m_touchControlOverlay, &TouchControlOverlay::moveVectorChanged, this,
            [this](qreal x, qreal y) { onTouchControlInput(QStringLiteral("move"), x, y, true); });
    connect(m_touchControlOverlay, &TouchControlOverlay::lookDelta, this,
            [this](int dx, int dy) { onTouchControlInput(QStringLiteral("look"), dx, dy, true); });
    connect(m_touchControlOverlay, &TouchControlOverlay::actionPressed, this,
            [this](const QString &action) { onTouchControlInput(action, 0, 0, true); });
    connect(m_touchControlOverlay, &TouchControlOverlay::actionReleased, this,
            [this](const QString &action) { onTouchControlInput(action, 0, 0, false); });
    connect(m_touchControlOverlay, &TouchControlOverlay::keysPressed, this,
            [this](const QStringList &keys) {
                GameLauncher *target = m_touchInputSession ? m_touchInputSession : m_gameLauncher;
                if (target)
                    target->sendTouchInputKeys(keys, true);
            });
    connect(m_touchControlOverlay, &TouchControlOverlay::keysReleased, this,
            [this](const QStringList &keys) {
                GameLauncher *target = m_touchInputSession ? m_touchInputSession : m_gameLauncher;
                if (target)
                    target->sendTouchInputKeys(keys, false);
            });
#endif

#ifdef Q_OS_ANDROID
    // 安卓版：游戏内悬浮的方块盒子图标，点击弹出/收起实例助手侧栏；
    // 图标 showEvent 里会自动 raise，盖在键位悬浮层之上
    m_gameFloatingIcon = new GameFloatingIcon(this);
    const bool floatingIconDark = (ThemeManager::instance()->currentTheme() == ThemeManager::DarkTheme);
    m_gameFloatingIcon->setIconPixmap(QPixmap(floatingIconDark
        ? QStringLiteral(":/Images/blockbox_icon_dark.png")
        : QStringLiteral(":/Images/logo.png")));
    m_gameFloatingIcon->hide();
    connect(m_gameFloatingIcon, &GameFloatingIcon::assistantToggleRequested,
            this, &MainWindow::toggleGameAssistantOverlay);
#endif

#if defined(Q_OS_WIN) || defined(HARMONY_OS)
    // 电脑端：轮询游戏窗口 / 运行状态，按「电脑触屏控件」开关显示或收起悬浮按键
    m_desktopTouchOverlayTimer = new QTimer(this);
    m_desktopTouchOverlayTimer->setInterval(120);
    connect(m_desktopTouchOverlayTimer, &QTimer::timeout, this, [this]() {
        updateDesktopTouchOverlay();
    });
#endif

    // Set central widget
    setCentralWidget(centralWidget);

    // Connect signals and slots
    connect(m_sideBar, &SideBar::parentItemClicked, this, &MainWindow::onParentNavClicked);
    connect(m_sideBar, &SideBar::childItemClicked, this, &MainWindow::onChildNavClicked);
    connect(m_subNavPanel, &SubNavPanel::childItemClicked, this, &MainWindow::onChildNavClicked);

    // 子导航顶部搜索框：200ms 防抖后过滤当前页面主内容区
    connect(m_subNavPanel, &SubNavPanel::searchQueryChanged, this, &MainWindow::onSubNavSearchQueryChanged);
    // 页面切换后：把当前查询重新应用到新页面（新页实现 applyPageFilter 时生效）
    connect(m_stackedWidget, &QStackedWidget::currentChanged, this, [this](int index)
    {
        // 手机端：新页面的内容滚动区统一支持手指拖动滚动（懒加载页在切换时补挂）
        QWidget *currentPage = m_stackedWidget->currentWidget();
        if (currentPage)
            TouchScroll::enablePageDragScroll(currentPage);
        if (m_subNavPanel)
            onSubNavSearchQueryChanged(m_subNavPanel->searchQuery());

        // 插件 Mixin：页面切换完成后广播，脚本可在这里给懒加载的页面补界面
        if (currentPage) {
            QVariantMap pageCtx;
            pageCtx.insert(QStringLiteral("index"), index);
            pageCtx.insert(QStringLiteral("pageName"), currentPage->objectName());
            pageCtx.insert(QStringLiteral("className"),
                           QString::fromLatin1(currentPage->metaObject()->className()));
            PluginMixinRuntime::instance()->publish(QStringLiteral("ui.page.shown"), pageCtx);
        }
    });

    // 气泡展开时主内容区左侧留出空隙，收起时恢复
    connect(m_subNavPanel, &SubNavPanel::panelVisibilityChanged, this, [this](bool visible)
    {
        if (!m_wrapperLayout) return;
        const int gap = visible ? SubNavPanel::kWidth + SubNavPanel::kMargin : 0;
        m_wrapperLayout->setContentsMargins(gap, 0, 0, 0);
    });

    // 收藏夹分组变化时刷新侧边栏
    connect(FavoritesManager::instance(), &FavoritesManager::foldersChanged,
            this, &MainWindow::onFavoritesChanged);

    // 界面编辑模式：锁住会触发正常交互的页面，只留首页/更多页的选中与拖拽
    connect(UiLayoutStore::instance(), &UiLayoutStore::editModeChanged,
            this, &MainWindow::applyEditModeLock);
    applyEditModeLock(UiLayoutStore::instance()->isEditMode());

    // 结束测量UI初始化时间
    PerformanceMonitor::instance()->endMeasurement("界面初始化");
}

namespace {

/// Rust 版启动任务在任务栏里的卡片键：实例 ID 前加 rust: 前缀。
/// Java / 基岩版的启动卡片直接用实例目录当键，点击卡片进的是启动详情页；
/// Rust 版凭这个前缀改去它的运行日志分区。
QString rustLaunchTaskKey(const QString &instanceId)
{
    return QStringLiteral("rust:") + instanceId;
}

/// 页面 → 匿名统计 / 崩溃现场用的短标识（只描述页面，不带实例名、账号等内容）
QString pageDiagnosticKey(PageIndex index)
{
    switch (index) {
    case PageIndex::HomePage: return QStringLiteral("home");
    case PageIndex::ResourcesPage: return QStringLiteral("resources");
    case PageIndex::SettingsPage: return QStringLiteral("settings");
    case PageIndex::InstanceSelectPage: return QStringLiteral("instances");
    case PageIndex::AccountManagePage: return QStringLiteral("account");
    case PageIndex::LaunchDetailsPage: return QStringLiteral("launch_details");
    case PageIndex::InstallInstancePage: return QStringLiteral("install_instance");
    case PageIndex::LoaderDetailPage: return QStringLiteral("loader_detail");
    case PageIndex::ForgeVersionListPage: return QStringLiteral("version_list");
    case PageIndex::TaskListPage: return QStringLiteral("tasks");
    case PageIndex::TaskDetailPage: return QStringLiteral("task_detail");
    case PageIndex::ModDownloadPage: return QStringLiteral("mod_download");
    case PageIndex::ModDetailPage: return QStringLiteral("mod_detail");
    case PageIndex::ModpackImportPage: return QStringLiteral("modpack_import");
    case PageIndex::SearchPage: return QStringLiteral("search");
    case PageIndex::ContentDownloadPage: return QStringLiteral("content_download");
    case PageIndex::ContentDetailPage: return QStringLiteral("content_detail");
    case PageIndex::ContentListPage: return QStringLiteral("content_list");
    case PageIndex::InstanceManagePage: return QStringLiteral("instance_manage");
    case PageIndex::ModpackExportPageIndex: return QStringLiteral("modpack_export");
    case PageIndex::LocalModDetailPageIndex: return QStringLiteral("local_mod_detail");
    case PageIndex::AiChatPage: return QStringLiteral("ai_chat");
    case PageIndex::JavaDownloadPage: return QStringLiteral("java_download");
    case PageIndex::FavoritesPage: return QStringLiteral("favorites");
    case PageIndex::SkinEditorPage: return QStringLiteral("skin_editor");
    case PageIndex::PluginPage: return QStringLiteral("plugins");
    case PageIndex::NewsPage: return QStringLiteral("news");
    case PageIndex::CommunityPage: return QStringLiteral("community");
    case PageIndex::ForumThreadDetailPage: return QStringLiteral("forum_thread");
    case PageIndex::ForumThreadListPage: return QStringLiteral("forum_threads");
    case PageIndex::ForumComposerPage: return QStringLiteral("forum_composer");
    case PageIndex::ForumUserProfilePage: return QStringLiteral("forum_profile");
    case PageIndex::FeedbackPage: return QStringLiteral("feedback");
    case PageIndex::ForumFriendsPage: return QStringLiteral("forum_friends");
    case PageIndex::FeedbackComposePage: return QStringLiteral("feedback_compose");
    case PageIndex::ForumPluginListPage: return QStringLiteral("forum_plugins");
    case PageIndex::PublishPage: return QStringLiteral("publish");
    case PageIndex::PublishResourcePage: return QStringLiteral("publish_resource");
    case PageIndex::PublishPlatformPage: return QStringLiteral("publish_platform");
    case PageIndex::PublishBoardPage: return QStringLiteral("publish_board");
    case PageIndex::OnboardingPage: return QStringLiteral("onboarding");
    case PageIndex::PromoSharePage: return QStringLiteral("promo_share");
    case PageIndex::ForumReportPage: return QStringLiteral("forum_report");
    case PageIndex::ForumSchematicListPage: return QStringLiteral("forum_schematics");
    case PageIndex::GameLaunchPage: return QStringLiteral("game_launch");
    case PageIndex::FeedbackDetailPage: return QStringLiteral("feedback_detail");
    case PageIndex::TranslationComposePage: return QStringLiteral("translation_compose");
    case PageIndex::CommunitySkinPage: return QStringLiteral("community_skins");
    case PageIndex::SkinStationPage: return QStringLiteral("skin_station");
    case PageIndex::AnnualReportPage: return QStringLiteral("annual_report");
    case PageIndex::CommunitySkinDetailPage: return QStringLiteral("community_skin_detail");
    case PageIndex::QrScanPage: return QStringLiteral("qr_scan");
    case PageIndex::LibraryPageIndex: return QStringLiteral("library");
    case PageIndex::MorePageIndex: return QStringLiteral("more");
    case PageIndex::SeedMapPage: return QStringLiteral("seed_map");
    case PageIndex::ProjectionEditPageIndex: return QStringLiteral("projection_editor");
    case PageIndex::LanTransferPageIndex: return QStringLiteral("lan_transfer");
    case PageIndex::MemoryOptimizePageIndex: return QStringLiteral("memory_optimize");
    case PageIndex::MultiThreadDownloadPageIndex: return QStringLiteral("multi_thread_download");
    case PageIndex::ShimuPostDetailPage: return QStringLiteral("shimu_post_detail");
    case PageIndex::ExternalSchematicDetailPageIndex:
        return QStringLiteral("external_schematic_detail");
    }
    return QStringLiteral("page_%1").arg(static_cast<int>(index));
}

} // namespace

void MainWindow::trackPageForDiagnostics(PageIndex index)
{
    const QString key = pageDiagnosticKey(index);
    CrashReporter::instance()->setCurrentPage(key);
    Telemetry::pageView(key);
}

void MainWindow::animatedSwitchToPage(PageIndex index)
{
    // 换页了，之前那次「再按一次退出」的提示就不算数了
    m_lastBackExitPromptMs = 0;
    trackPageForDiagnostics(index);
    if (m_pageAnimator)
    {
        m_pageAnimator->animateToIndex(static_cast<int>(index));
        // Reset to default after transition
        QTimer::singleShot(400, this, [this]()
        {
            if (m_pageAnimator)
                m_pageAnimator->setTransitionType(PageTransitionAnimator::FadeSlideUp);
        });
    }
    else
    {
        m_stackedWidget->setCurrentIndex(static_cast<int>(index));
    }
}

void MainWindow::animatedSwitchToPageDirectional(PageIndex index, int fromSidebarIndex, int toSidebarIndex)
{
    // 换页了，之前那次「再按一次退出」的提示就不算数了
    m_lastBackExitPromptMs = 0;
    trackPageForDiagnostics(index);
    if (!m_pageAnimator)
    {
        m_stackedWidget->setCurrentIndex(static_cast<int>(index));
        return;
    }

    if (fromSidebarIndex >= 0 && qAbs(toSidebarIndex - fromSidebarIndex) <= 3)
    {
        if (toSidebarIndex > fromSidebarIndex)
            m_pageAnimator->setTransitionType(PageTransitionAnimator::SlideUp);
        else if (toSidebarIndex < fromSidebarIndex)
            m_pageAnimator->setTransitionType(PageTransitionAnimator::SlideDown);
        else
            m_pageAnimator->setTransitionType(PageTransitionAnimator::FadeSlideUp);
    }
    else
    {
        m_pageAnimator->setTransitionType(PageTransitionAnimator::FadeSlideUp);
    }

    m_pageAnimator->animateToIndex(static_cast<int>(index));
}

void MainWindow::animateContentEntrance(QWidget *page)
{
    if (!page || !m_contentAnimator)
        return;

    // SearchPage dynamically manages its own result cards; skip entrance animation
    // to avoid applying opacity:0 to existing search results.
    if (page == m_searchPage)
        return;

    // 只对顶层容器（QGroupBox 和命名包含 Group/Card/Section 的 QFrame）做入场动画。
    // 避免对每个按钮/标签单独设置 QGraphicsOpacityEffect，原因有二：
    //   1. targets 过多时，顺序动画会让靠后的控件长时间保持 opacity=0，表现为"未显示"。
    //   2. QGraphicsOpacityEffect 会破坏 QSS 基于 objectName 的子控件样式渲染。
    QVector<QWidget*> targets;
    for (auto *child : page->findChildren<QWidget*>(QString(), Qt::FindDirectChildrenOnly))
    {
        if (!child->isWidgetType() || child->isHidden())
            continue;

        if (qobject_cast<QGroupBox*>(child))
        {
            targets.append(child);
            continue;
        }

        if (child->inherits("QFrame"))
        {
            QString objName = child->objectName();
            if (objName.contains("Card") || objName.contains("Section") ||
                objName.contains("Group"))
            {
                targets.append(child);
            }
        }
    }

    if (!targets.isEmpty())
    {
        m_contentAnimator->animateStaggered(targets, 60, 300);
    }
}

void MainWindow::setSideBarVisible(bool visible)
{
    m_sideBar->setVisible(visible);
    m_sideSeparator->setVisible(visible);
    if (!visible)
    {
        m_subNavPanel->hidePanel();
    }
}

void MainWindow::restoreSideBarWithSubNav(int parentIndex, int childIndex)
{
    setSideBarVisible(true);

    if (!m_sideBar || !m_subNavPanel || parentIndex < 0)
        return;

    const QVector<NavItem> &parents = m_sideBar->parentItems();
    if (parentIndex >= parents.size())
        return;

    // "实例管理"等不在侧边栏渲染的分组保持无选中高亮，避免出现指向空处的选中态
    if (parents[parentIndex].hideInSidebar)
        m_sideBar->clearSelection();
    else
        m_sideBar->setSelectedIndex(parentIndex);
    m_lastSidebarIndex = parentIndex;

    m_subNavPanel->showForParent(parentIndex, false);
    if (childIndex >= 0)
        m_subNavPanel->setSelectedChild(childIndex);
}

void MainWindow::onSideBarItemClicked(int parentIndex)
{
    // Reset back button to main
    disconnect(m_topBar, &TopBar::backClicked, this, nullptr);
    connect(m_topBar, &TopBar::backClicked, this, &MainWindow::onBackToMain);
    
    // Deselect all top bar options
    m_topBar->setInstanceSelectSelected(false);
    m_topBar->setInstanceSettingsSelected(false);
    m_topBar->setAccountSelected(false);
    
    if (parentIndex == 0) { // HomePage
        animatedSwitchToPageDirectional(PageIndex::HomePage, m_lastSidebarIndex, parentIndex);
        m_topBar->setMainTitle();
    } else if (parentIndex == 1) { // Resources
        m_topBar->setResourcesTitle();
        m_subNavPanel->showForParent(1);
        ensurePageInitialized(PageIndex::InstallInstancePage);
        onChildNavClicked(1, 0);
    } else if (parentIndex == 2) { // Settings
        m_topBar->setSettingsTitle();
        m_subNavPanel->showForParent(2);
        ensurePageInitialized(PageIndex::SettingsPage);
        animatedSwitchToPageDirectional(PageIndex::SettingsPage, m_lastSidebarIndex, parentIndex);
        onChildNavClicked(2, 0);
    } else if (parentIndex == 5) { // 社区（方块盒子论坛）
        m_subNavPanel->hidePanel();
        ensurePageInitialized(PageIndex::CommunityPage);
        animatedSwitchToPageDirectional(PageIndex::CommunityPage, m_lastSidebarIndex, parentIndex);
        m_topBar->setTitle(tr("社区"));
        m_topBar->setAccountCardVisible(true);
        m_topBar->setWindowControlCardVisible(true);
        // 人机验证交给社区页自己的请求去触发（被 403 拦下 → 弹滑块 → 验完重发），
        // 不在这里提前弹：点侧边栏的这一下会被刚弹出的弹窗当成「点遮罩」关掉
        if (m_communityPage) {
            m_communityPage->closeLobbyIfVisible();
            m_communityPage->refresh();
        }
    } else if (parentIndex == FeedbackNavIndex) { // 反馈（侧边栏底部入口）
        showFeedbackPage();
    }

    m_lastSidebarIndex = parentIndex;
}

void MainWindow::openInterfaceSettings()
{
    // 与点击侧边栏「设置」保持一致：切换页面、展开设置子导航，再定位到「界面设置」
    disconnect(m_topBar, &TopBar::backClicked, this, nullptr);
    connect(m_topBar, &TopBar::backClicked, this, &MainWindow::onBackToMain);

    m_topBar->setInstanceSelectSelected(false);
    m_topBar->setInstanceSettingsSelected(false);
    m_topBar->setAccountSelected(false);
    m_topBar->setSettingsTitle();

    m_sideBar->setSelectedIndex(2);
    m_subNavPanel->showForParent(2, false);
    ensurePageInitialized(PageIndex::SettingsPage);
    animatedSwitchToPageDirectional(PageIndex::SettingsPage, m_lastSidebarIndex, 2);
    m_lastSidebarIndex = 2;
    onChildNavClicked(2, 1);
    m_subNavPanel->setSelectedChild(1);
}

void MainWindow::onParentNavClicked(int parentIndex)
{
    // 界面编辑里从「更多」搬到左栏的入口：逻辑索引在主窗口靠后，按稳定 id 路由
    if (m_sideBar)
    {
        const QVector<NavItem> &parents = m_sideBar->parentItems();
        if (parentIndex >= 0 && parentIndex < parents.size()
            && parents.at(parentIndex).id.startsWith(QLatin1String("more:")))
        {
            openSidebarEntryById(parents.at(parentIndex).id);
            return;
        }
    }

    // Rust 版：首页与资源走 Rust 自己的数据，设置、社区这些启动器级页面保持原样。
    if (m_edition == GameEdition::Rust) {
        if (parentIndex == 0) {
            // 从搜索 / 新闻 / AI 助手等整页回首页时，左栏可能被那些页面收起来了；
            // 和 Java 版一样，回首页一定把左栏放回来
            setSideBarVisible(true);
            // 首页与 Java 版一致：同一套首页，只把实例卡片与快捷入口换成 Rust 版
            m_subNavPanel->hidePanel();
            m_sideBar->setSelectedIndex(0);
            disconnect(m_topBar, &TopBar::backClicked, this, nullptr);
            connect(m_topBar, &TopBar::backClicked, this, &MainWindow::onBackToMain);
            if (m_homePage) {
                m_homePage->setRustMode(true);
                refreshRustTopBar();
                m_homePage->refresh();
            }
            animatedSwitchToPageDirectional(PageIndex::HomePage, m_lastSidebarIndex, parentIndex);
            m_topBar->setMainTitle();
            m_topBar->setBackButtonVisible(false);
            m_topBar->setAccountCardVisible(true);
            m_topBar->setWindowControlCardVisible(true);
            m_lastSidebarIndex = parentIndex;
            return;
        }
        if (parentIndex == 1) {
            m_sideBar->setSelectedIndex(1);
            showContentDownloadPage(ContentType::Modpack);
            m_subNavPanel->showForParent(1, false);
            m_topBar->setTitle(tr("资源"));
            m_lastSidebarIndex = parentIndex;
            return;
        }
        if (parentIndex == 4) {
            m_subNavPanel->hidePanel();
            showRustInstanceSelectPage();
            m_lastSidebarIndex = parentIndex;
            return;
        }
    }

    // Reset back button to main
    disconnect(m_topBar, &TopBar::backClicked, this, nullptr);
    connect(m_topBar, &TopBar::backClicked, this, &MainWindow::onBackToMain);
    
    if (parentIndex == 0) { // HomePage
        m_subNavPanel->hidePanel();
        animatedSwitchToPageDirectional(PageIndex::HomePage, m_lastSidebarIndex, parentIndex);
        m_topBar->setMainTitle();
        m_topBar->setAccountCardVisible(true);
        m_topBar->setWindowControlCardVisible(true);
    } else if (parentIndex == 1) { // Resources
        // 进入资源主页（ResourcesPage），该页不对应任何子项，故不默认选中子导航
        m_subNavPanel->showForParent(1, false);
        m_topBar->setResourcesTitle();
        if (m_resourcesPage) {
            m_resourcesPage->setInstancePath(m_currentInstancePath);
        }
        animatedSwitchToPageDirectional(PageIndex::ResourcesPage, m_lastSidebarIndex, parentIndex);
    } else if (parentIndex == 2) { // Settings
        m_subNavPanel->showForParent(2);
        m_topBar->setSettingsTitle();
        ensurePageInitialized(PageIndex::SettingsPage);
        animatedSwitchToPageDirectional(PageIndex::SettingsPage, m_lastSidebarIndex, parentIndex);
        // Trigger default child navigation
        onChildNavClicked(2, 0);
    } else if (parentIndex == 3) { // AI 助手
        m_subNavPanel->hidePanel();
        ensurePageInitialized(PageIndex::AiChatPage);
        animatedSwitchToPageDirectional(PageIndex::AiChatPage, m_lastSidebarIndex, parentIndex);
        m_topBar->setTitle(tr("AI 助手"));
        m_topBar->setAccountCardVisible(true);
        m_topBar->setWindowControlCardVisible(true);
    } else if (parentIndex == 5) { // 社区（方块盒子论坛）
        m_subNavPanel->hidePanel();
        ensurePageInitialized(PageIndex::CommunityPage);
        animatedSwitchToPageDirectional(PageIndex::CommunityPage, m_lastSidebarIndex, parentIndex);
        m_topBar->setTitle(tr("社区"));
        m_topBar->setAccountCardVisible(true);
        m_topBar->setWindowControlCardVisible(true);
        // 论坛开了人机验证的话，交给社区页自己的请求去触发滑块：被 403 拦下时
        // 会弹验证框、验完把请求原样重发。不在这里提前弹——点侧边栏的这一下
        // 会被刚弹出来的弹窗当成「点遮罩」，滑块一闪就没了
        if (m_communityPage) {
            m_communityPage->closeLobbyIfVisible();
            m_communityPage->refresh();
        }
    } else if (parentIndex == PublishNavIndex) { // 发布中心（资源 / 帖子）
        showPublishPage();
    } else if (parentIndex == MoreNavIndex) { // 更多（图书馆 / 皮肤站 / 种子地图 / 投影编辑器 / 文件传输 / 内存优化 / 迁移向导 / 新手引导）
        showMorePage();
    } else if (parentIndex == FeedbackNavIndex) { // 反馈（侧边栏底部入口）
        showFeedbackPage();
    }

    m_lastSidebarIndex = parentIndex;
}

void MainWindow::onChildNavClicked(int parentIndex, int childIndex)
{
    // Direction-aware transition for same-level child navigation (Resources only)
    if (parentIndex == 1 && m_pageAnimator)
    {
        int &lastChild = m_lastChildSidebarIndex[parentIndex];
        if (lastChild >= 0 && childIndex != lastChild)
        {
            m_pageAnimator->setTransitionType(
                childIndex > lastChild ? PageTransitionAnimator::SlideUp
                                       : PageTransitionAnimator::SlideDown);
        }
        else if (lastChild < 0)
        {
            m_pageAnimator->setTransitionType(PageTransitionAnimator::FadeSlideUp);
        }
        lastChild = childIndex;
    }

    if (parentIndex == 1) { // Resources child
        // ── Rust 版子导航：0版本与更新 / 1实例管理 / 2账号与登录 / 3日志与诊断 / 4存档与内容 ──
        if (m_edition == GameEdition::Rust) {
            // 与侧边栏顺序一致：0 安装新实例 / 1 下载整合包 / 2 导入整合包 /
            // 3 模组 / 4 资源包 / 5 光影包 / 6 数据包
            const QStringList titles = {
                HorizonAndroidApp::isAndroidRuntime() ? tr("资源>版本与资源")
                                                      : tr("资源>安装新实例"),
                tr("资源>下载整合包"), tr("资源>导入整合包"),
                tr("资源>模组"), tr("资源>资源包"), tr("资源>光影包"), tr("资源>数据包")
            };
            if (childIndex >= 0 && childIndex < titles.size())
                m_topBar->setTitle(titles[childIndex]);

            // 收藏夹：0~6 是上面的资源入口，7 是「新建收藏夹」，8 起是各个收藏夹
            if (childIndex == 7) {
                onCreateFavoriteFolderRequested();
                return;
            }
            if (childIndex >= 8) {
                QList<FavoriteFolder> folders = FavoritesManager::instance()->folders();
                const int folderIdx = childIndex - 8;
                if (folderIdx >= 0 && folderIdx < folders.size())
                    showFavoritesPage(folders[folderIdx].id);
                return;
            }

            if (childIndex == 0) {
                // 安装新实例：先进「版本与更新」（运行时 / 版本安装 / 准备资源），
                // 装完在实例管理里新建实例
                restoreSideBarWithSubNav(1, 0);
                showRustEditionPage();
                m_rustEditionPage->showSection(RustEditionPage::Section::Builds);
                m_topBar->setTitle(HorizonAndroidApp::isAndroidRuntime()
                                       ? tr("资源>版本与资源") : tr("资源>安装新实例"));
                m_topBar->setBackButtonVisible(false);
                return;
            }

            ContentType content = ContentType::Mod;
            switch (childIndex) {
            case 1: content = ContentType::Modpack; break;
            case 3: content = ContentType::Mod; break;
            case 4: content = ContentType::ResourcePack; break;
            case 5: content = ContentType::ShaderPack; break;
            case 6: content = ContentType::DataPack; break;
            default: break;
            }

            if (childIndex == 2) {
                showRustResourcesPage(static_cast<int>(RustResourcesPage::Category::Modpacks));
                restoreSideBarWithSubNav(1, childIndex);
                if (m_rustResourcesPage)
                    m_rustResourcesPage->openModpackImport();
                return;
            }

            showContentDownloadPage(content);
            return;
        }

        // ── 基岩版子导航：0安装新实例 / 1资源包 / 2材质包 / 3地图 / 4脚本 / 5附加包 / 6新建收藏夹 / 7+收藏夹
        //    （childIndex 10 兼容资源主页「附加包」分组卡入口） ──
        if (FavoritesManager::instance()->isBedrockMode()) {
            if (childIndex == 0) {
                // 基岩版安装入口 → 基岩版本下载页（mcappx/mcapks/bbk 多源列表）
                showBedrockDownloadPage();
            } else if (childIndex >= 1 && childIndex <= 4) {
                restoreSideBarWithSubNav(1, childIndex);
                showBedrockContentPage(bedrockClassIdForChildIndex(childIndex));
                // 子导航标题：资源包/材质包/地图/脚本（材质包与资源包同库但标题区分入口）
                const QStringList bedrockTitles = {
                    tr("资源>资源包"), tr("资源>材质包"), tr("资源>地图"), tr("资源>脚本")
                };
                if (childIndex - 1 >= 0 && childIndex - 1 < bedrockTitles.size())
                    m_topBar->setTitle(bedrockTitles[childIndex - 1]);
            } else if (childIndex == 5 || childIndex == 10) {
                // 「附加包」：侧边栏第 5 项，或资源主页「附加包」分组卡（childIndex 10）
                restoreSideBarWithSubNav(1, childIndex == 5 ? 5 : -1);
                showBedrockContentPage(bedrockClassIdForChildIndex(10));
                m_topBar->setTitle(tr("资源>附加包"));
            } else if (childIndex == 6) {
                onCreateFavoriteFolderRequested();
            } else {
                // childIndex >= 7: 收藏夹列表
                QList<FavoriteFolder> folders = FavoritesManager::instance()->folders();
                int folderIdx = childIndex - 7;
                if (folderIdx >= 0 && folderIdx < folders.size())
                    showFavoritesPage(folders[folderIdx].id);
            }
        }
        else if (childIndex == 0) {
            ensurePageInitialized(PageIndex::InstallInstancePage);
            setSideBarVisible(true);
            m_topBar->setTitle(tr("资源>安装新实例"));
            animatedSwitchToPage(PageIndex::InstallInstancePage);
        } else if (childIndex == 1) {
            showContentDownloadPage(ContentType::Modpack);
        } else if (childIndex == 2) {
            showModpackImportPage();
        } else if (childIndex == 3) {
            ensurePageInitialized(PageIndex::ModDownloadPage);
            setSideBarVisible(true);
            m_topBar->setTitle(tr("资源>模组"));
            animatedSwitchToPage(PageIndex::ModDownloadPage);
            if (m_modDownloadPage) {
                m_modDownloadPage->setCurrentInstancePath(m_currentInstancePath);
                m_modDownloadPage->loadInstances();
                m_modDownloadPage->loadInitialMods();
            }
        } else if (childIndex == 4) {
            showContentDownloadPage(ContentType::DataPack);
        } else if (childIndex == 5) {
            showContentDownloadPage(ContentType::ResourcePack);
        } else if (childIndex == 6) {
            showContentDownloadPage(ContentType::ShaderPack);
        } else if (childIndex == 7) {
            showContentDownloadPage(ContentType::World);
        } else if (childIndex == 8) {
            // 方块皮肤站皮肤库（资源页「皮肤」子项）
            showCommunitySkinPage();
        } else if (childIndex == 9) {
            // 论坛投影分享列表（资源页「投影」子项）
            showForumSchematicListPage();
        } else if (childIndex == 10) {
            // 论坛插件列表（资源页「插件」子项）
            showForumPluginListPage();
        } else if (childIndex == 11) {
            // 新建收藏夹
            onCreateFavoriteFolderRequested();
        } else {
            // childIndex >= 12: 收藏夹列表
            QList<FavoriteFolder> folders = FavoritesManager::instance()->folders();
            int folderIdx = childIndex - 12;
            if (folderIdx >= 0 && folderIdx < folders.size())
            {
                showFavoritesPage(folders[folderIdx].id);
            }
            else
            {
                // 标题兜底
                QStringList resourceTitles = {
                    tr("资源>安装新实例"), tr("资源>下载整合包"), tr("资源>导入整合包"),
                    tr("资源>模组"), tr("资源>数据包"), tr("资源>资源包"),
                    tr("资源>光影包"), tr("资源>世界"), tr("资源>皮肤"),
                    tr("资源>投影"), tr("资源>插件"), tr("资源>新建收藏夹")
                };
                if (childIndex >= 0 && childIndex < resourceTitles.size()) {
                    m_topBar->setTitle(resourceTitles[childIndex]);
                }
            }
        }
    } else if (parentIndex == 2) { // Settings child
        // 设置页为按需创建，切到设置子项前先确保已初始化
        ensurePageInitialized(PageIndex::SettingsPage);
        SettingsPage *settingsPage = nullptr;
        QScrollArea *scrollArea = qobject_cast<QScrollArea*>(m_stackedWidget->widget(2));
        if (scrollArea)
            settingsPage = qobject_cast<SettingsPage*>(scrollArea->widget());

        // 「插件」是挂在设置子导航「启动器」分组里的独立整页（设置内容页里没有这一页）
        if (settingsPage && settingsPage->isPluginManageTab(childIndex)) {
            showPluginManagePage(childIndex);
            return;
        }

        // 从插件管理整页切回设置内容页：把侧边栏、顶栏和页面状态恢复成「设置」
        if (m_stackedWidget->currentIndex() != static_cast<int>(PageIndex::SettingsPage)) {
            setSideBarVisible(true);
            if (m_sideBar) {
                m_sideBar->setSelectedIndex(2);
                m_sideBar->setExpandButtonVisible(false);
            }
            if (m_subNavPanel && m_subNavPanel->currentParentIndex() != 2)
                m_subNavPanel->showForParent(2, false);
            m_lastSidebarIndex = 2;
            m_topBar->setAccountCardVisible(true);
            m_topBar->setWindowControlCardVisible(true);
            m_topBar->setAccountSelected(false);
            m_topBar->setInstanceSelectSelected(false);
            m_topBar->setInstanceSettingsSelected(false);
            disconnect(m_topBar, &TopBar::backClicked, this, nullptr);
            connect(m_topBar, &TopBar::backClicked, this, &MainWindow::onBackToMain);
            animatedSwitchToPage(PageIndex::SettingsPage);
        }

        if (settingsPage) {
            settingsPage->setCurrentSettingsTab(childIndex);
            // 标题由设置页按实际子页给出：Java / 基岩版与移动端多出的子页不会错位
            const QString title = settingsPage->tabTitle(childIndex);
            if (!title.isEmpty())
                m_topBar->setTitle(title);
            else
                m_topBar->setSettingsTitle();
        } else {
            m_topBar->setSettingsTitle();
        }
    } else if (parentIndex == 4) { // Instance Manage child
        if (m_edition == GameEdition::Rust) {
            // Rust 版实例子导航：0 概览 / 1 设置 / 2 存档 / 3 模组 / 4 资源包 / 5 光影包 / 6 数据包 / 7 日志
            const QStringList rustTitles = {
                tr("实例管理>概览"), tr("实例管理>设置"), tr("实例管理>存档"),
                tr("实例管理>模组"), tr("实例管理>资源包"), tr("实例管理>光影包"),
                tr("实例管理>数据包"), tr("实例管理>截图"), tr("实例管理>日志")
            };
            if (childIndex >= 0 && childIndex < rustTitles.size())
                m_topBar->setTitle(rustTitles[childIndex]);
            if (childIndex >= 0 && childIndex < RustInstanceWorkspacePage::TabCount)
                showRustInstanceWorkspace(QString(), childIndex);
            return;
        }
        // "修改"子项已改为直接前往安装新实例页进入修改模式，不再对应本页标签
        if (childIndex == 2) {
            if (m_currentInstancePath.isEmpty()) {
                NotificationManager::showInfo(this, tr("请先在顶部实例卡片中选择一个要修改的实例"));
                return;
            }
            ensurePageInitialized(PageIndex::InstallInstancePage);
            setSideBarVisible(true);
            m_topBar->setTitle(tr("实例管理>修改"));
            disconnect(m_topBar, &TopBar::backClicked, this, nullptr);
            connect(m_topBar, &TopBar::backClicked, this, &MainWindow::onBackToMain);
            QString instanceName = QFileInfo(m_currentInstancePath).fileName();
            if (instanceName.isEmpty())
                instanceName = m_currentInstanceVersion;
            if (m_installInstancePage)
                m_installInstancePage->enterModifyMode(m_currentInstancePath, instanceName,
                                                        m_currentInstanceVersion, m_currentInstanceLoader);
            m_subNavPanel->setSelectedChild(2);
            animatedSwitchToPage(PageIndex::InstallInstancePage);
            return;
        }
        QStringList instanceTitles = {
            tr("实例管理>概览"),
            tr("实例管理>设置"),
            tr("实例管理>修改"),
            tr("实例管理>导出整合包"),
            tr("实例管理>文件传输"),
            tr("实例管理>存档"),
            tr("实例管理>服务器"),
            tr("实例管理>投影"),
            tr("实例管理>截图"),
            tr("实例管理>录像"),
            tr("实例管理>模组"),
            tr("实例管理>资源包"),
            tr("实例管理>光影包"),
            tr("实例管理>数据包"),
            tr("实例管理>日志")
        };
        if (childIndex >= 0 && childIndex < instanceTitles.size()) {
            m_topBar->setTitle(instanceTitles[childIndex]);
        }
        // 实例管理页是懒加载的：从侧边栏直接进来时先把它建出来
        ensurePageInitialized(PageIndex::InstanceManagePage);
        if (m_instanceManagePage) {
            // 直连侧边栏进入时也要先把当前实例同步过去，否则子页拿到的是旧/空实例
            syncInstanceManagePageContext();
            m_instanceManagePage->setCurrentTab(childIndex);
        }
        // 若当前正处于"修改"进入的安装新实例页，点击其他子项应切回实例管理页
        if (m_stackedWidget->currentIndex() != static_cast<int>(PageIndex::InstanceManagePage))
            animatedSwitchToPage(PageIndex::InstanceManagePage);
    } else if (parentIndex == MoreNavIndex) { // 更多分类（子导航 / 落地页卡片共用）
        openMoreFeature(childIndex);
    }
}

void MainWindow::onImportPluginRequested()
{
    ensurePageInitialized(PageIndex::PluginPage);
    // 批量导入：支持多选 .BlockBox 文件
    const QStringList files = QFileDialog::getOpenFileNames(
        this, tr("批量导入插件"), PluginManager::instance()->pluginsDir(),
        tr("BlockBox 插件 (*.BlockBox)"));
    if (files.isEmpty())
        return;

    importPluginsWithTrust(files);
    m_topBar->setTitle(tr("设置>插件管理"));
}

void MainWindow::onCreatePluginRequested()
{
    ensurePageInitialized(PageIndex::PluginPage);
    CreatePluginDialog dialog(this);

    // 弹窗里的「开发文档」：记下来，关掉弹窗后跳到内置图书馆的插件开发卷
    bool docsRequested = false;
    connect(&dialog, &CreatePluginDialog::openDocsRequested, this, [&dialog, &docsRequested]() {
        docsRequested = true;
        dialog.reject();
    });

    dialog.exec();

    // 生成模板或打包后，插件列表可能已变化
    refreshPluginNav();
    if (m_pluginPage) m_pluginPage->showOverview();

    if (docsRequested)
        openLibraryDoc(QStringLiteral("plugin"), QStringLiteral("plugin-manifest"));
}

void MainWindow::onRemovePluginRequested(const QString &id)
{
    PluginInfo target;
    const QList<PluginInfo> plugins = PluginManager::instance()->plugins();
    for (const PluginInfo &p : plugins) {
        if (p.id == id) { target = p; break; }
    }
    if (target.filePath.isEmpty())
        return;

    const AppMessageBox::StandardButton choice = AppMessageBox::question(
        this, tr("删除插件"),
        tr("确定要删除插件「%1」吗？\n\n文件将被删除：\n%2").arg(target.name, target.filePath),
        AppMessageBox::Yes | AppMessageBox::No, AppMessageBox::No);
    if (choice != AppMessageBox::Yes)
        return;

    QString error;
    if (!PluginManager::instance()->removePlugin(id, &error)) {
        AppMessageBox::warning(this, tr("删除失败"), error);
        return;
    }

    refreshPluginNav();
    if (m_pluginPage) m_pluginPage->showOverview();
    m_topBar->setTitle(tr("设置>插件管理"));
}

void MainWindow::onOpenPluginsDirRequested()
{
    QDir dir(PluginManager::instance()->pluginsDir());
    if (!dir.exists())
        dir.mkpath(PluginManager::instance()->pluginsDir());
    QDesktopServices::openUrl(QUrl::fromLocalFile(PluginManager::instance()->pluginsDir()));
}

void MainWindow::refreshPluginNav()
{
    // 插件管理的入口在「设置」子导航里，入口数量不随插件增减变化：
    // 这里只把侧边栏结构按最新状态重建，插件页自己会监听 PluginManager::pluginsChanged 刷新列表
    m_sideBar->refreshNavStructure();
}

void MainWindow::onSettingsNavItemClicked(int index)
{
    // 设置页为按需创建，切设置子页前先确保已初始化
    ensurePageInitialized(PageIndex::SettingsPage);

    // Get the scroll area containing the settings page
    SettingsPage *settingsPage = nullptr;
    QScrollArea *scrollArea = qobject_cast<QScrollArea*>(m_stackedWidget->widget(2));
    if (scrollArea)
        settingsPage = qobject_cast<SettingsPage*>(scrollArea->widget());

    // 「插件」是设置子导航里的独立整页，内容仍是插件页
    if (settingsPage && settingsPage->isPluginManageTab(index)) {
        showPluginManagePage(index);
        return;
    }

    if (settingsPage) {
        // Switch to the selected settings tab
        settingsPage->setCurrentSettingsTab(index);
        const QString title = settingsPage->tabTitle(index);
        if (!title.isEmpty())
            m_topBar->setTitle(title);
        else
            m_topBar->setSettingsTitle();
    } else {
        m_topBar->setSettingsTitle();
    }
}

void MainWindow::onResourcesNavItemClicked(int index)
{
    // Handle resources navigation item clicks
    qDebug() << "[MainWindow]" << "资源导航项已点击：" << index;
    
    if (index == 0) { // Install new instance
        ensurePageInitialized(PageIndex::InstallInstancePage);
        setSideBarVisible(true);
        m_topBar->setTitle(tr("资源>安装新实例"));
        animatedSwitchToPage(PageIndex::InstallInstancePage);
    } else if (index == 1) { // Download modpack
        showContentDownloadPage(ContentType::Modpack);
    } else if (index == 2) { // Import modpack
        showModpackImportPage();
    } else if (index == 3) { // Mod download page
        ensurePageInitialized(PageIndex::ModDownloadPage);
        setSideBarVisible(true);
        m_topBar->setTitle(tr("资源>模组"));
        animatedSwitchToPage(PageIndex::ModDownloadPage);
        if (m_modDownloadPage) {
            m_modDownloadPage->setCurrentInstancePath(m_currentInstancePath);
            m_modDownloadPage->loadInstances();
            m_modDownloadPage->loadInitialMods();
        }
    } else if (index == 4) { // DataPack
        showContentDownloadPage(ContentType::DataPack);
    } else if (index == 5) { // ResourcePack
        showContentDownloadPage(ContentType::ResourcePack);
    } else if (index == 6) { // ShaderPack
        showContentDownloadPage(ContentType::ShaderPack);
    } else if (index == 7) { // World
        showContentDownloadPage(ContentType::World);
    } else {
        QStringList resourceTitles = {
            tr("资源>安装新实例"),     // 0
            tr("资源>下载整合包"),     // 1
            tr("资源>导入整合包"),     // 2
            tr("资源>模组"),           // 3
            tr("资源>数据包"),         // 4
            tr("资源>资源包"),         // 5
            tr("资源>光影包"),         // 6
            tr("资源>世界"),           // 7
            tr("资源>投影"),           // 8
            tr("资源>插件"),           // 9
            tr("资源>新建收藏夹"),     // 10
            tr("资源>默认收藏夹"),     // 11
            tr("资源>示例收藏夹")      // 12
        };
        if (index >= 0 && index < resourceTitles.size()) {
            m_topBar->setTitle(resourceTitles[index]);
        }
    }
}

void MainWindow::onBackToMain()
{
    // Rust 版：返回键回首页（和 Java 版一样，不是回控制台）
    if (m_edition == GameEdition::Rust) {
        onParentNavClicked(0);
        return;
    }

    // 社区页里还开着联机大厅子页面：顶栏返回先退回房间列表 / 社区，而不是直接回主页
    if (m_communityPage && m_stackedWidget
        && m_stackedWidget->currentWidget() == m_communityPage)
    {
        if (m_communityPage->closeLobbyDetailIfVisible())
            return;
        if (m_communityPage->closeLobbyIfVisible())
            return;
    }

    // 放弃修改现有实例流程：回到主页时复位安装/加载器页的修改模式状态
    if (m_installInstancePage)
        m_installInstancePage->exitModifyMode();
    if (m_loaderDetailPage)
        m_loaderDetailPage->exitModifyMode();

    // Hide sub-navigation panel
    m_subNavPanel->hidePanel();
    
    // Select home in sidebar
    m_sideBar->setSelectedIndex(0);
    
    // Show sidebar again
    setSideBarVisible(true);
    
    // Change top bar title back
    m_topBar->setMainTitle();
    
    // Restore account card and window control card visibility
    m_topBar->setAccountCardVisible(true);
    m_topBar->setWindowControlCardVisible(true);
    
    // Deselect all top bar options
    m_topBar->setInstanceSettingsSelected(false);
    m_topBar->setInstanceSelectSelected(false);
    m_topBar->setAccountSelected(false);
    
    // Switch back to homepage
    animatedSwitchToPage(PageIndex::HomePage);
}

void MainWindow::onGameLaunchPageBackRequested()
{
    if (!m_gameLaunchPage)
        return;

    // 启动中离开 = 取消启动：先弹确认，防止误触把启动悄悄杀掉
    if (m_gameLauncher && m_gameLauncher->status() == GameLauncher::Launching) {
        const AppMessageBox::StandardButton answer = AppMessageBox::question(
            this, tr("取消启动"),
            tr("游戏正在启动，确定要取消本次启动吗？"),
            AppMessageBox::Yes | AppMessageBox::No, AppMessageBox::No);
        if (answer != AppMessageBox::Yes)
            return;
        m_gameLauncher->stopGame();
    }

    // 清掉"来路页面"记录，避免回主页后按返回键又跳回启动页来路
    m_hasPreviousPage = false;
    onBackToMain();
}

void MainWindow::onInstanceSelectClicked()
{
    // Rust 版：进 Rust 实例列表（卡片式，和 Java / 基岩版实例页同一套布局）
    if (m_edition == GameEdition::Rust) {
        m_topBar->setAccountSelected(false);
        m_topBar->setInstanceSettingsSelected(false);
        m_topBar->setInstanceSelectSelected(true);
        showRustInstanceSelectPage();
        return;
    }

    m_topBar->setAccountSelected(false);
    m_topBar->setInstanceSettingsSelected(false);
    m_topBar->setInstanceSelectSelected(true);
    // 基岩版模式：进基岩版实例管理页（Java 实例列表对基岩版无意义）
    if (m_bedrockEdition) {
        showBedrockInstanceSelectPage();
        return;
    }
    showInstanceSelectPage();
}

void MainWindow::openInstanceAssistant()
{
    // Rust 版：桌面端打开 Rust 实例助手窗口；安卓端实例归内置启动器管，仍进控制台日志分区
    if (m_edition == GameEdition::Rust) {
        if (HorizonAndroidApp::isAndroidRuntime()) {
            showRustInstanceConsole(HorizonInstanceManager::instance()->activeInstanceId(),
                                    static_cast<int>(RustEditionPage::Section::Logs));
            return;
        }
        openRustInstanceAssistantFor(HorizonInstanceManager::instance()->activeInstanceId());
        return;
    }

    // 基岩版模式：打开基岩版实例助手（首页/AI/快捷指令/联机/资源管理/设置）
    if (m_bedrockEdition) {
        BedrockInstanceManager *mgr = BedrockInstanceManager::instance();
        mgr->ensureInitialized();
        if (mgr->activeInstanceId().isEmpty()) {
            NotificationManager::showInfo(this,
                tr("还没有基岩版实例，请先在「资源>安装新实例」中安装基岩版并创建实例。"));
            showBedrockDownloadPage();
            return;
        }
        if (!m_bedrockInstanceAssistantWindow) {
            m_bedrockInstanceAssistantWindow = new BedrockInstanceAssistantWindow(this);
            connect(m_bedrockInstanceAssistantWindow,
                    &BedrockInstanceAssistantWindow::launchGameRequestedFor,
                    this, [this](const QString &instanceId) {
                // 助手窗口首页「启动游戏」：同样走统一基岩版启动入口
                launchBedrockGame(instanceId);
            });
        }
        m_bedrockInstanceAssistantWindow->setInstanceId(mgr->activeInstanceId());
        m_bedrockInstanceAssistantWindow->show();
        m_bedrockInstanceAssistantWindow->raise();
        m_bedrockInstanceAssistantWindow->activateWindow();
        return;
    }

    // Java 版：打开当前实例的助手窗口（多开：每个实例一个独立窗口）
    openInstanceAssistantFor(m_currentInstancePath);
}

void MainWindow::openInstanceAssistantFor(const QString &instancePath)
{
    if (instancePath.isEmpty()) {
        NotificationManager::showInfo(this, tr("还没有选择实例，请先在「实例」页选择或安装一个实例。"));
        showInstanceSelectPage();
        return;
    }

    InstanceAssistantWindow *window = m_assistantWindows.value(instancePath, nullptr);
    if (!window) {
        window = new InstanceAssistantWindow(this);
        // 助手窗口的快捷进存档启动的是「这个窗口所属实例」，
        // 多开时各窗口互不干扰；论坛登录是全局入口，共用即可
        connect(window, &InstanceAssistantWindow::quickLaunchSaveRequested,
                this, [this, instancePath](const QString &saveName) {
                    onQuickLaunchSaveClickedFor(instancePath, saveName);
                });
        connect(window, &InstanceAssistantWindow::forumLoginRequested,
                this, &MainWindow::openForumAccountLogin);
        // 「开服」页的「用这个实例进游戏」：带 --server/--port 启动该实例，进游戏直接连本地服
        connect(window, &InstanceAssistantWindow::launchLocalServerGameRequested,
                this, [this, instancePath](const QString &address, int port) {
                    onQuickLaunchServerClickedFor(instancePath, address,
                                                  static_cast<quint16>(qBound(1, port, 65535)));
                });
        // 「开服」页的「发布到社区服务器导航」：打开发帖页并预填好，地址优先用隧道地址
        connect(window, &InstanceAssistantWindow::publishServerAdRequested, this,
                [this](const QString &title, const QString &content, const QStringList &tags,
                       const QString &address) {
                    // 本机 / 局域网地址别人连不上，提醒一句免得白发一帖
                    const auto localOnlyAddress = [](const QString &value) {
                        const QString host =
                            value.section(QLatin1Char(':'), 0, 0).trimmed().toLower();
                        if (host.isEmpty() || host == QStringLiteral("localhost")
                            || host == QStringLiteral("0.0.0.0"))
                            return true;
                        if (host.startsWith(QStringLiteral("127."))
                            || host.startsWith(QStringLiteral("192.168."))
                            || host.startsWith(QStringLiteral("10.")))
                            return true;
                        if (host.startsWith(QStringLiteral("172."))) {
                            const int second = host.section(QLatin1Char('.'), 1, 1).toInt();
                            return second >= 16 && second <= 31;
                        }
                        return false;
                    };

                    if (!ForumAccountService::instance()->isLoggedIn()) {
                        NotificationManager::showInfo(
                            this, tr("发布到社区服务器导航要先登录方块盒子账号。"));
                        openForumAccountLogin();
                    } else {
                        showPublishServerNavigationCompose(title, content, tags, address);
                        if (localOnlyAddress(address)) {
                            NotificationManager::showInfo(
                                this, tr("这地址是本机/局域网的，别人连不上：先在「联机」页做隧道，"
                                         "或把地址改成公网 IP / 域名再发布。"));
                        }
                    }
                    if (isMinimized())
                        showNormal();
                    else if (!isVisible())
                        show();   // 缩到托盘时也要把主窗口叫回来，不然发布页看不到
                    raise();
                    activateWindow();
                });
        m_assistantWindows.insert(instancePath, window);
    }
    // 注入该实例上下文（路径、版本、loader）
    window->setInstanceContext(instancePath,
                               instanceVersionOf(instancePath),
                               instanceLoaderOf(instancePath));
    window->setWindowTitle(tr("实例助手 · %1").arg(instanceDisplayName(instancePath)));
    window->show();
    window->raise();
    window->activateWindow();
}

void MainWindow::openRustInstanceAssistantFor(const QString &instanceId)
{
    HorizonInstanceManager *manager = HorizonInstanceManager::instance();
    QString target = instanceId;
    if (target.isEmpty())
        target = manager->activeInstanceId();
    if (target.isEmpty() || !manager->contains(target))
        target = manager->mostRecent().id;
    if (target.isEmpty()) {
        NotificationManager::showInfo(
            this, tr("还没有 Rust 版实例，请先在「资源 > 安装新实例」里新建一个。"));
        showRustInstanceSelectPage();
        return;
    }

    manager->setActiveInstanceId(target);

    if (!m_rustInstanceAssistantWindow) {
        m_rustInstanceAssistantWindow = new RustInstanceAssistantWindow(this);
        connect(m_rustInstanceAssistantWindow, &RustInstanceAssistantWindow::launchRequested,
                this, [this](const QString &id) { launchRustInstance(id); });
        connect(m_rustInstanceAssistantWindow,
                &RustInstanceAssistantWindow::healthCheckRequested, this,
                [this](const QString &id) {
                    ensureRustEditionPage();
                    if (m_rustEditionPage)
                        m_rustEditionPage->runHealthCheck(id);
                });
        connect(m_rustInstanceAssistantWindow, &RustInstanceAssistantWindow::upgradeRequested,
                this, [this](const QString &id) {
                    ensureRustEditionPage();
                    if (m_rustEditionPage)
                        m_rustEditionPage->upgradeInstance(id);
                });
        connect(m_rustInstanceAssistantWindow, &RustInstanceAssistantWindow::rollbackRequested,
                this, [this](const QString &id) {
                    ensureRustEditionPage();
                    if (m_rustEditionPage)
                        m_rustEditionPage->rollbackInstance(id);
                });
        connect(m_rustInstanceAssistantWindow, &RustInstanceAssistantWindow::prepareRequested,
                this, [this](const QString &id) {
                    ensureRustEditionPage();
                    if (m_rustEditionPage)
                        m_rustEditionPage->prepareInstance(id);
                });
        connect(m_rustInstanceAssistantWindow,
                &RustInstanceAssistantWindow::manageBuildsRequested, this,
                [this](const QString &id) {
                    showRustInstanceConsole(id,
                                            static_cast<int>(RustEditionPage::Section::Builds));
                });
        connect(m_rustInstanceAssistantWindow, &RustInstanceAssistantWindow::accountRequested,
                this, &MainWindow::showRustAccountPage);
        connect(m_rustInstanceAssistantWindow, &RustInstanceAssistantWindow::instanceRemoved,
                this, [this](const QString &) {
                    if (m_rustInstanceAssistantWindow)
                        m_rustInstanceAssistantWindow->close();
                    showRustInstanceSelectPage();
                });
        connect(m_rustInstanceAssistantWindow,
                &RustInstanceAssistantWindow::browseResourcesRequested, this,
                [this](int category) { showRustResourcesPage(category); });
    }

    m_rustInstanceAssistantWindow->setInstanceId(target);
    m_rustInstanceAssistantWindow->show();
    m_rustInstanceAssistantWindow->raise();
    m_rustInstanceAssistantWindow->activateWindow();
}

void MainWindow::syncInstanceManagePageContext()
{
    if (!m_instanceManagePage)
        return;
    if (m_instanceManagePage->currentInstancePath() == m_currentInstancePath)
        return;

    m_instanceManagePage->setCurrentInstancePath(m_currentInstancePath);

    QString instanceName;
    if (!m_currentInstancePath.isEmpty())
        instanceName = QFileInfo(m_currentInstancePath).fileName();
    m_instanceManagePage->setInstanceName(instanceName);
    m_instanceManagePage->setGameVersion(m_currentInstanceVersion);
    m_instanceManagePage->setLoaderInfo(m_currentInstanceLoader);
}

void MainWindow::onInstanceSettingsClicked()
{
    // Rust 版：进控制台的「实例设置」分区（与 Java 版同一套实例设置界面）
    if (m_edition == GameEdition::Rust) {
        HorizonInstanceManager *manager = HorizonInstanceManager::instance();
        const QString targetId = manager->activeInstanceId();
        if (targetId.isEmpty() || !manager->contains(targetId)) {
            NotificationManager::showInfo(
                this,
                HorizonAndroidApp::isAndroidRuntime()
                    ? tr("Rust 版的实例由内置启动器自己管理；先到「资源 → 安装新实例」打开 Rust 版。")
                    : tr("还没有 Rust 版实例，先在「实例管理」里新建一个。"));
            showRustInstanceSelectPage();
            return;
        }
        showRustInstanceConsole(targetId, static_cast<int>(RustEditionPage::Section::Settings));
        return;
    }

    // 基岩版模式：进基岩版实例助手的「设置」标签（实例专属启动设置与数据统计）
    if (m_bedrockEdition) {
        BedrockInstanceManager *mgr = BedrockInstanceManager::instance();
        mgr->ensureInitialized();
        if (mgr->activeInstanceId().isEmpty()) {
            NotificationManager::showInfo(this,
                tr("还没有基岩版实例，请先在「资源>安装新实例」中安装基岩版并创建实例。"));
            return;
        }
        if (!m_bedrockInstanceAssistantWindow) {
            m_bedrockInstanceAssistantWindow = new BedrockInstanceAssistantWindow(this);
            connect(m_bedrockInstanceAssistantWindow,
                    &BedrockInstanceAssistantWindow::launchGameRequestedFor,
                    this, [this](const QString &instanceId) {
                // 助手窗口首页「启动游戏」：同样走统一基岩版启动入口
                launchBedrockGame(instanceId);
            });
        }
        m_bedrockInstanceAssistantWindow->setInstanceId(mgr->activeInstanceId());
        m_bedrockInstanceAssistantWindow->switchToTab(5);
        m_bedrockInstanceAssistantWindow->show();
        m_bedrockInstanceAssistantWindow->raise();
        m_bedrockInstanceAssistantWindow->activateWindow();
        return;
    }

    if (m_currentInstancePath.isEmpty()) {
        NotificationManager::showError(this, tr("请先选择实例"));
        return;
    }

    disconnect(m_topBar, &TopBar::backClicked, this, nullptr);
    connect(m_topBar, &TopBar::backClicked, this, &MainWindow::onBackToMain);

    m_subNavPanel->showForParent(4, false);
    m_sideBar->clearSelection();
    setSideBarVisible(true);
    m_topBar->setAccountSelected(false);
    m_topBar->setInstanceSelectSelected(false);
    m_topBar->setInstanceSettingsSelected(true);
    m_topBar->setTitle(tr("实例管理"));
    ensurePageInitialized(PageIndex::InstanceManagePage);

    if (m_instanceManagePage)
    {
        syncInstanceManagePageContext();
        m_instanceManagePage->setCurrentTab(0);
    }
    m_subNavPanel->setSelectedChild(0);

    animatedSwitchToPage(PageIndex::InstanceManagePage);
}

void MainWindow::onInstanceSelected(const QString &instancePath)
{
    updateCurrentInstance(instancePath);
}

void MainWindow::onInstanceInstalled(const QString &instancePath)
{
    updateCurrentInstance(instancePath);
    NotificationManager::showSuccess(this, tr("实例安装成功！"));
}

void MainWindow::updateCurrentInstance(const QString &instancePath)
{
    applyInstanceContext(instancePath);

    setSideBarVisible(true);

    animatedSwitchToPage(PageIndex::HomePage);

    m_topBar->setMainTitle();
}

void MainWindow::applyInstanceContext(const QString &instancePath)
{
    m_currentInstancePath = instancePath;
    QString instanceName = instancePath.split("/").last();

    m_currentInstanceVersion = instanceName;
    m_currentInstanceLoader.clear();

    QFile versionJsonFile(instancePath + "/" + instanceName + ".json");
    if (versionJsonFile.open(QIODevice::ReadOnly)) {
        QByteArray jsonData = versionJsonFile.readAll();
        QJsonParseError parseError;
        QJsonDocument jsonDoc = QJsonDocument::fromJson(jsonData, &parseError);
        if (parseError.error == QJsonParseError::NoError) {
            QJsonObject rootObj = jsonDoc.object();
            if (rootObj.contains("inheritsFrom"))
                m_currentInstanceVersion = rootObj["inheritsFrom"].toString();
            else if (rootObj.contains("clientVersion"))
                m_currentInstanceVersion = rootObj["clientVersion"].toString();
            else if (rootObj.contains("id"))
                m_currentInstanceVersion = rootObj["id"].toString();

            // Detect loader from JSON keys and values
            auto detectLoader = [](const QString &text) -> QString {
                QString lower = text.toLower();
                if (lower.contains("fabric")) return "Fabric";
                if (lower.contains("forge")) return "Forge";
                if (lower.contains("quilt")) return "Quilt";
                if (lower.contains("neoforge")) return "NeoForge";
                return QString();
            };
            for (auto it = rootObj.constBegin(); it != rootObj.constEnd(); ++it) {
                m_currentInstanceLoader = detectLoader(it.key());
                if (!m_currentInstanceLoader.isEmpty()) break;
                QJsonValue val = it.value();
                if (val.isString()) {
                    m_currentInstanceLoader = detectLoader(val.toString());
                    if (!m_currentInstanceLoader.isEmpty()) break;
                }
            }
            if (m_currentInstanceLoader.isEmpty())
                m_currentInstanceLoader = detectLoader(rootObj["inheritsFrom"].toString());
            if (m_currentInstanceLoader.isEmpty())
                m_currentInstanceLoader = detectLoader(rootObj["id"].toString());
        }
        versionJsonFile.close();
    }

    // Fallback: detect loader from instance folder name or version
    if (m_currentInstanceLoader.isEmpty()) {
        QString check = instanceName + " " + m_currentInstanceVersion;
        QString lower = check.toLower();
        if (lower.contains("neoforge")) m_currentInstanceLoader = "NeoForge";
        else if (lower.contains("forge")) m_currentInstanceLoader = "Forge";
        else if (lower.contains("fabric")) m_currentInstanceLoader = "Fabric";
        else if (lower.contains("quilt")) m_currentInstanceLoader = "Quilt";
    }

    m_topBar->setInstanceName(instanceName);

    // 同步到首页经典模式皮肤面板：只在 Java 版下换这个名字，
    // 基岩版 / Rust 版的首页实例名由各自版本维护，不能被残留的 Java 上下文盖掉
    if (m_homePage && m_edition == GameEdition::Java) {
        m_homePage->setCurrentInstanceName(instanceName);
    }

    saveCurrentInstancePath();

    if (m_resourcesPage) {
        m_resourcesPage->setInstancePath(m_currentInstancePath);
    }

    // 资源页「投影」子页：下载落点跟着当前实例走
    if (m_forumSchematicListPage) {
        m_forumSchematicListPage->setInstancePath(m_currentInstancePath);
    }

    // 投影帖详情页的「投影预览」也按当前实例取材质
    if (m_forumThreadDetailPage) {
        m_forumThreadDetailPage->setInstancePath(m_currentInstancePath);
    }

    // 同步实例上下文到主侧边栏 AI 页（若已初始化），保持资源引用功能可用
    if (m_aiChatPage) {
        m_aiChatPage->setInstanceContext(m_currentInstancePath,
                                         m_currentInstanceVersion,
                                         m_currentInstanceLoader);
    }

    // 托盘快捷菜单里「启动游戏」下面那行提示跟着当前实例走
    refreshTrayInfo();
}

QString MainWindow::findFirstVersionInGameRoot(const QString &gameRootPath) const
{
    // 在游戏根目录的 versions/ 下查找第一个有效版本目录
    QDir versionsDir(gameRootPath + "/versions");
    if (!versionsDir.exists())
    {
        return QString();
    }

    QDirIterator it(versionsDir.path(), QDir::Dirs | QDir::NoDotAndDotDot, QDirIterator::NoIteratorFlags);
    while (it.hasNext())
    {
        QString versionPath = it.next();
        QString versionName = QFileInfo(versionPath).fileName();
        // 检查是否存在版本 JSON 文件
        if (QFile::exists(versionPath + "/" + versionName + ".json"))
        {
            return versionPath;
        }
    }
    return QString();
}

void MainWindow::onShowDetailsPage(const QString &instancePath)
{
    // Rust 版启动卡片：点开看的是这次启动的运行日志，不是 Java 版的启动详情页
    if (instancePath.startsWith(QStringLiteral("rust:"))) {
        const QString instanceId = instancePath.mid(QStringLiteral("rust:").size());
        // 在别的版本里点 Rust 的启动卡片：先把界面切到 Rust 版，再进它的日志分区
        if (m_edition != GameEdition::Rust)
            switchEdition(GameEdition::Rust);
        showRustInstanceConsole(instanceId, static_cast<int>(RustEditionPage::Section::Logs));
        return;
    }
    // 启动卡片点击：详情页聚焦到该卡片所属实例的启动会话
    if (!instancePath.isEmpty())
        m_focusedLaunchSession = instancePath;
    showLaunchDetailsPage();
}

void MainWindow::onDetailsPageBack()
{
    onTopBarBackClicked();
}

void MainWindow::toggleMaximized()
{
    if (isMaximized()) {
        showNormal();
    } else {
        showMaximized();
    }
}

void MainWindow::onAccountManageClicked()
{
    m_topBar->setInstanceSelectSelected(false);
    m_topBar->setInstanceSettingsSelected(false);
    m_topBar->setAccountSelected(true);
    // 账户管理页与 Java 版一致；Rust 模式只是把角色页过滤成正版卡片
    showAccountManagePage();
}

void MainWindow::onSkinEditorClicked()
{
    m_topBar->setInstanceSelectSelected(false);
    m_topBar->setInstanceSettingsSelected(false);
    m_topBar->setAccountSelected(false);
    showSkinEditorPage();
}

void MainWindow::onForumNotificationsClicked()
{
    m_topBar->setInstanceSelectSelected(false);
    m_topBar->setInstanceSettingsSelected(false);
    m_topBar->setAccountSelected(false);
    showAccountManagePage();
    if (m_forumAccountPage)
        m_forumAccountPage->openNotificationsTab();
}

void MainWindow::onForumChatClicked()
{
    m_topBar->setInstanceSelectSelected(false);
    m_topBar->setInstanceSettingsSelected(false);
    m_topBar->setAccountSelected(false);
    // 从顶栏进来没有「上一个论坛页」可回，返回键回主页
    m_forumReturnAction = [this]() { onBackToMain(); };
    showForumFriends();
}

void MainWindow::onSearchClicked()
{
    showSearchPage();
}

void MainWindow::mousePressEvent(QMouseEvent *event)
{
    // Enable dragging of the window when clicking on the top bar
    if (event->button() == Qt::LeftButton && 
        event->position().y() <= m_topBar->height()) {
        m_dragPosition = event->globalPosition().toPoint() - frameGeometry().topLeft();
        event->accept();
    }
}

void MainWindow::mouseMoveEvent(QMouseEvent *event)
{
    // Enable dragging of the window when clicking on the top bar
    if (event->buttons() & Qt::LeftButton && 
        event->position().y() <= m_topBar->height()) {
        move(event->globalPosition().toPoint() - m_dragPosition);
        event->accept();
    }
}

void MainWindow::updateBackgroundWidget()
{
    BackgroundManager *bg = BackgroundManager::instance();
    m_backgroundWidget->setMode(static_cast<BackgroundWidget::Mode>(bg->currentMode()));
    m_backgroundWidget->setBlurRadius(bg->blurRadius());
    m_backgroundWidget->setRotatingSpeed(bg->rotatingSpeed());
    if (bg->currentMode() == BackgroundManager::Rotating) {
        applyRotatingPanorama(effectiveRotatingScene());
    } else {
        // 非旋转模式只记住场景名；切回旋转模式时会重新解析本地目录
        m_backgroundWidget->setPanoramaScene(bg->panoramaScene());
    }
    if (bg->currentMode() == BackgroundManager::SolidColor) {
        m_backgroundWidget->setSolidColor(QColor(bg->solidColor()));
    } else if (bg->currentMode() == BackgroundManager::Image
               || bg->currentMode() == BackgroundManager::Rotating) {
        m_backgroundWidget->setImage(bg->imagePath());
    } else if (bg->currentMode() == BackgroundManager::Bing) {
        // 先显示上次缓存的壁纸（可能为空），再由必应壁纸管理器异步补齐最新图片
        m_backgroundWidget->setImage(bg->bingImagePath());
        BingWallpaperManager::instance()->ensureLoaded();
    }
}

void MainWindow::applyRotatingPanorama(const QString &scene)
{
    if (!m_backgroundWidget)
        return;

    if (scene.isEmpty()) {
        m_backgroundWidget->setPanoramaSource(QString(), QString());
        return;
    }

    PanoramaThemeManager *themes = PanoramaThemeManager::instance();
    if (PanoramaThemeManager::isThemeReady(scene)) {
        m_backgroundWidget->setPanoramaSource(scene, PanoramaThemeManager::themeDir(scene));
    } else {
        // 素材尚未下载：先不切换画面（深色/自定义图兜底），下载完成后由 themeReady 换上
        m_backgroundWidget->setPanoramaSource(scene, QString());
        themes->ensureTheme(scene);
    }
}

QString MainWindow::effectiveRotatingScene() const
{
    BackgroundManager *bg = BackgroundManager::instance();
    QString scene = bg->panoramaScene();
    if (scene.isEmpty()
        && (bg->imagePath().isEmpty() || !QFileInfo::exists(bg->imagePath()))) {
        // 选「自定义图片」但没指定可用图片：沿用旧版的「主世界」兜底，避免整屏黑底
        scene = PanoramaThemeManager::defaultThemeId();
    }
    return scene;
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (m_backgroundWidget && watched == m_backgroundWidget->parentWidget()
        && event->type() == QEvent::Resize) {
        m_backgroundWidget->setGeometry(m_backgroundWidget->parentWidget()->rect());
    }

    // 左栏与中间的分界线：按住左右拖动，调左栏宽度
    if (watched == m_sideSeparator && m_sideSeparator) {
        if (event->type() == QEvent::MouseButtonPress) {
            auto *mouse = static_cast<QMouseEvent *>(event);
            if (mouse->button() == Qt::LeftButton && m_sideBar) {
                m_sideResizeActive = true;
                m_sideResizeStartGlobalX = mouse->globalPosition().toPoint().x();
                m_sideResizeStartWidth = m_sideBar->sidebarWidth();
                m_sideSeparator->grabMouse();
                return true;
            }
        } else if (event->type() == QEvent::MouseMove && m_sideResizeActive) {
            auto *mouse = static_cast<QMouseEvent *>(event);
            const int dx = mouse->globalPosition().toPoint().x() - m_sideResizeStartGlobalX;
            if (m_sideBar)
                m_sideBar->setSidebarWidth(m_sideResizeStartWidth + dx);
            return true;
        } else if (event->type() == QEvent::MouseButtonRelease && m_sideResizeActive) {
            m_sideResizeActive = false;
            m_sideSeparator->releaseMouse();
            return true;
        }
    }

    // 主内容区尺寸变化时，同步悬浮子导航气泡与底部任务栏的位置
    if (watched == m_mainContentArea && event->type() == QEvent::Resize) {
        if (m_subNavPanel && m_subNavPanel->isVisible()) {
            m_subNavPanel->updateFloatGeometry();
        }
        if (m_taskBar && m_taskBar->isVisible()) {
            m_taskBar->updateFloatGeometry();
        }
        if (m_uiEditBar && m_uiEditBar->isVisible()) {
            m_uiEditBar->updateFloatGeometry();
        }
    }

    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::installDroppedBedrockPacks(const QStringList &files)
{
    BedrockInstanceManager *mgr = BedrockInstanceManager::instance();
    mgr->ensureInitialized();
    const BedrockInstance inst = mgr->activeInstance();
    const QString comMojangDir = inst.dataDir.isEmpty()
                                     ? QString()
                                     : inst.dataDir + QStringLiteral("/com.mojang");
    if (comMojangDir.isEmpty()) {
        NotificationManager::showInfo(this,
            tr("还没有可安装的基岩版实例，请先在「资源>安装新实例」中安装基岩版并创建实例。"));
        return;
    }

    int okCount = 0;
    QString firstErr;
    QApplication::setOverrideCursor(Qt::WaitCursor);
    for (const QString &file : files) {
        QString err;
        if (BedrockContentInstaller::installPack(file, comMojangDir, &err)) {
            ++okCount;
        } else if (firstErr.isEmpty()) {
            firstErr = err;
        }
    }
    QApplication::restoreOverrideCursor();

    if (okCount == files.size()) {
        NotificationManager::showSuccess(this,
            files.size() == 1
                ? tr("%1 安装成功，启动基岩版后即可在游戏中使用。")
                      .arg(QFileInfo(files.first()).fileName())
                : tr("已成功安装 %1 个基岩版资源。").arg(okCount),
            7000);
    } else if (okCount > 0) {
        NotificationManager::showInfo(this,
            tr("已安装 %1 个资源，其余安装失败：%2").arg(okCount).arg(firstErr), 7000);
    } else {
        NotificationManager::showError(this,
            tr("基岩版资源安装失败: %1").arg(firstErr));
    }
}

bool MainWindow::installBedrockPacksFromBridge(const QStringList &files)
{
    BedrockInstanceManager *mgr = BedrockInstanceManager::instance();
    mgr->ensureInitialized();
    const BedrockInstance inst = mgr->activeInstance();
    if (inst.dataDir.isEmpty())
        return false;

    const QString comMojangDir = inst.dataDir + QStringLiteral("/com.mojang");
    for (const QString &file : files) {
        QString error;
        if (!BedrockContentInstaller::installPack(file, comMojangDir, &error))
            return false;
    }
    return true;
}

// 万能拖的 dragEnter / dragMove / dragLeave / drop 统一实现在 MainWindowDrop.cpp

void MainWindow::onAccountManagePageOpened()
{
    if (m_topBar)
    {
        m_topBar->setAccountManageTitle();
    }
}

void MainWindow::onTopBarBackClicked()
{
    // 安卓整页启动界面：返回键/顶栏返回走启动页自己的逻辑（启动中先确认是否取消）
    if (m_stackedWidget && m_gameLaunchPage &&
        m_stackedWidget->currentWidget() == m_gameLaunchPage)
    {
        onGameLaunchPageBackRequested();
        return;
    }

    // 创作中心内部的作品详情子页：返回先退回作品列表，不离开创作中心
    if (m_creationCenterPage && m_accountUiStack && m_stackedWidget &&
        m_accountUiStack->currentWidget() == m_creationCenterPage &&
        m_stackedWidget->currentIndex() == static_cast<int>(PageIndex::AccountManagePage) &&
        m_creationCenterPage->returnToWorkList())
    {
        return;
    }

    // 添加角色页是账户页内层的一页：返回先退回角色页，不离开页面
    if (m_addAccountPage && m_forumAccountPage && m_accountUiStack && m_stackedWidget &&
        m_accountUiStack->currentWidget() == m_addAccountPage &&
        m_stackedWidget->currentIndex() == static_cast<int>(PageIndex::AccountManagePage))
    {
        m_accountUiStack->setCurrentWidget(m_forumAccountPage);
        m_topBar->setAccountManageTitle();
        return;
    }

    // 创作中心是账户页内层的第二页：返回先退回账户总览，不离开页面
    if (m_creationCenterPage && m_forumAccountPage && m_accountUiStack &&
        m_accountUiStack->currentWidget() == m_creationCenterPage && m_stackedWidget &&
        m_stackedWidget->currentIndex() == static_cast<int>(PageIndex::AccountManagePage))
    {
        m_accountUiStack->setCurrentWidget(m_forumAccountPage);
        m_topBar->setAccountManageTitle();
        return;
    }

    // 论坛账户界面的登录 / 注册子视图：先退回账户总览，不离开页面
    if (m_forumAccountPage && m_accountUiStack &&
        m_accountUiStack->currentWidget() == m_forumAccountPage && m_stackedWidget &&
        m_stackedWidget->currentIndex() == static_cast<int>(PageIndex::AccountManagePage) &&
        m_forumAccountPage->returnToOverview())
    {
        return;
    }

    // 皮肤库作品详情页：返回先回皮肤库列表，不离开资源页
    if (m_stackedWidget &&
        m_stackedWidget->currentIndex() == static_cast<int>(PageIndex::CommunitySkinDetailPage))
    {
        returnToCommunitySkinList();
        return;
    }

    // 我的 MC 年度报告页：返回先回账户管理页的「游玩」页签
    if (m_stackedWidget &&
        m_stackedWidget->currentIndex() == static_cast<int>(PageIndex::AnnualReportPage))
    {
        showAccountManagePage();
        if (m_forumAccountPage)
            m_forumAccountPage->openPlaytimeTab();
        return;
    }

    // 皮肤站整页：返回先回账户管理页，不离开软件
    if (m_stackedWidget &&
        m_stackedWidget->currentIndex() == static_cast<int>(PageIndex::SkinStationPage))
    {
        showAccountManagePage();
        return;
    }

    if (m_hasPreviousPage) {
        PageIndex target = m_previousPage;
        m_hasPreviousPage = false;
        setSideBarVisible(true);
        m_topBar->setMainTitle();
        m_subNavPanel->hidePanel();
        m_sideBar->setSelectedIndex(0);
        m_topBar->setInstanceSelectSelected(false);
        m_topBar->setInstanceSettingsSelected(false);
        m_topBar->setAccountSelected(false);
        animatedSwitchToPage(target);
        return;
    }
    onBackToMain();
}

bool MainWindow::handleAndroidBack()
{
    // 主窗口还没显示（启动阶段）：返回键交给系统，按默认行为处理
    if (!isVisible())
        return false;

    // 1. 应用内弹窗（AppDialogBase 覆盖层，含 AppMessageBox）：关最上层一个
    if (AppDialogBase *dialog = AppDialogBase::topMostVisibleDialog()) {
        dialog->reject();
        return true;
    }

    // 2. 游戏内实例助手侧栏（安卓 overlay 模式专用窗口）
    if (m_overlayAssistantWindow && m_overlayAssistantWindow->isVisible()) {
        m_overlayAssistantWindow->hide();
        return true;
    }

    // 3. 子导航气泡面板
    if (m_subNavPanel && m_subNavPanel->isVisible()) {
        m_subNavPanel->hidePanel();
        return true;
    }

    // 4. 软键盘开着：先收键盘
    QInputMethod *inputMethod = QGuiApplication::inputMethod();
    if (inputMethod && inputMethod->isVisible()) {
        inputMethod->hide();
        return true;
    }

    // 5. 有可返回的页面层级（历史上一页 / 论坛账户登录注册子视图 / 创作中心 / 添加角色页 / 皮肤站整页）
    const bool forumSubviewOpen = m_forumAccountPage && m_accountUiStack && m_stackedWidget &&
        m_stackedWidget->currentIndex() == static_cast<int>(PageIndex::AccountManagePage) &&
        (m_accountUiStack->currentWidget() == m_forumAccountPage ||
         m_accountUiStack->currentWidget() == m_creationCenterPage ||
         m_accountUiStack->currentWidget() == m_addAccountPage);
    const bool skinStationOpen = m_stackedWidget &&
        m_stackedWidget->currentIndex() == static_cast<int>(PageIndex::SkinStationPage);
    const bool skinDetailOpen = m_stackedWidget &&
        m_stackedWidget->currentIndex() == static_cast<int>(PageIndex::CommunitySkinDetailPage);
    if (m_hasPreviousPage || forumSubviewOpen || skinStationOpen || skinDetailOpen) {
        onTopBarBackClicked();
        return true;
    }

    // 6. 不在首页：按一次返回等于点一下顶栏返回键，交给当前页面自己的返回逻辑
    //    （安装页回安装页、任务页回任务列表、论坛页回社区……各页不一样）。
    //    以前这里直接问「确定退出吗」，跟顶栏返回键的行为对不上，也让人以为软件要关了。
    //    极少数页面把返回键藏起来、也没接返回逻辑（例如 Rust 版预览页），就回首页兜底。
    if (m_stackedWidget && m_topBar
        && m_stackedWidget->currentIndex() != static_cast<int>(PageIndex::HomePage))
    {
        if (m_topBar->hasBackHandler())
            m_topBar->triggerBack();
        else
            onBackToMain();
        return true;
    }

    // 7. 已在首页：第一次只提示，2 秒内再按一次才退出。
    //    手机上从屏幕边缘往内滑就是返回，误触太常见；弹窗确认要抬手去点按钮，
    //    手势返回时反而不顺手，换成「再按一次」的轻提示，滑错一下就没事了。
    static constexpr qint64 kBackExitWindowMs = 2000;
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    if (m_lastBackExitPromptMs > 0 && nowMs - m_lastBackExitPromptMs <= kBackExitWindowMs)
    {
        QCoreApplication::quit();
        return true;
    }

    m_lastBackExitPromptMs = nowMs;
    NotificationManager::showInfo(this, tr("再按一次返回退出方块盒子"), 2000);
    return true;
}

void MainWindow::animateScrollToTop(QScrollBar *scrollBar)
{
    int currentValue = scrollBar->value();
    if (currentValue == 0)
        return;

    auto *animation = new QPropertyAnimation(scrollBar, "value");
    animation->setDuration(300);
    animation->setStartValue(currentValue);
    animation->setEndValue(0);
    animation->setEasingCurve(QEasingCurve::OutCubic);
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

void MainWindow::onScrollToTop()
{
    QWidget *currentPage = m_stackedWidget->currentWidget();
    if (!currentPage)
        return;

    QScrollArea *scrollArea = qobject_cast<QScrollArea*>(currentPage);
    if (!scrollArea)
        scrollArea = currentPage->findChild<QScrollArea*>();
    if (scrollArea && scrollArea->isVisible() && scrollArea->verticalScrollBar()) {
        QScrollBar *bar = scrollArea->verticalScrollBar();
        if (bar->maximum() > 0) {
            animateScrollToTop(bar);
            return;
        }
    }

    // Fallback: find any visible scrollable vertical scrollbar in the page
    QList<QScrollBar*> allBars = currentPage->findChildren<QScrollBar*>();
    for (QScrollBar *bar : allBars) {
        if (bar->orientation() == Qt::Vertical && bar->maximum() > 0) {
            animateScrollToTop(bar);
            return;
        }
    }
}

void MainWindow::onRefreshClicked()
{
    QWidget *currentPage = m_stackedWidget ? m_stackedWidget->currentWidget() : nullptr;
    if (!currentPage)
        return;

    // 页面外层可能还包着容器：账户管理页在 QStackedWidget 里（论坛账户界面），
    // 首页 / 设置页在 QScrollArea 里。一路往下收集候选，先试页面本身再试里面那层，
    // 让整页级的刷新槽（refreshAccount 等）优先于内层内容列表
    QList<QWidget *> candidates;
    candidates.append(currentPage);
    for (int guard = 0; guard < 4 && currentPage; ++guard)
    {
        QWidget *inner = nullptr;
        if (auto *stack = qobject_cast<QStackedWidget *>(currentPage))
            inner = stack->currentWidget();
        else if (auto *scrollArea = qobject_cast<QScrollArea *>(currentPage))
            inner = scrollArea->widget();
        else if (auto *stack = currentPage->findChild<QStackedWidget *>())
            inner = stack->currentWidget();

        if (!inner || candidates.contains(inner))
            break;
        candidates.append(inner);
        currentPage = inner;
    }

    // 各页的刷新槽名字不统一，按「越通用越靠前」逐个试，命中一个就停
    static const char *const refreshMethods[] = {
        "onRefreshVersions",   // 版本列表页
        "refresh",             // 实例管理 / 世界地图 / 社区等
        "refreshAccount",      // 账户管理（论坛资料 + 角色卡片）
        "onRefreshClicked",    // 内容列表 / 收藏 / 联机大厅
        "refreshPage",         // 联机页
        "refreshList",         // 插件 / 资源 / 实例资源
        "refreshContentList",  // 资源列表
        "refreshModList",      // 模组列表
        "refreshFileList",     // 实例文件 / 录像
        "refreshRecentPlays",  // 首页最近游玩
        "reloadCharacters",    // 角色页兜底
        "reload"               // 好友 / 帖子详情
    };

    for (QWidget *candidate : candidates)
    {
        for (const char *method : refreshMethods)
        {
            // 先查一次元对象，避免对没有该槽的页面刷一堆「No such method」警告
            const QByteArray signature = QByteArray(method) + "()";
            if (candidate->metaObject()->indexOfMethod(signature.constData()) < 0)
                continue;

            QMetaObject::invokeMethod(candidate, method, Qt::DirectConnection);
            NotificationManager::showSuccess(this, tr("已刷新"));
            return;
        }
    }

    NotificationManager::showInfo(this, tr("当前页面没有可刷新的内容"));
}

// ── 子导航搜索框 → 当前页内容过滤 ─────────────────────────────────────────

QWidget *MainWindow::resolveCurrentFilterPage() const
{
    if (!m_stackedWidget)
        return nullptr;
    QWidget *page = m_stackedWidget->currentWidget();
    // HomePage / SettingsPage 外层包了 QScrollArea
    if (auto *scrollArea = qobject_cast<QScrollArea *>(page))
        page = scrollArea->widget();
    return page;
}

void MainWindow::dispatchPageFilter(const QString &query)
{
    m_subNavFilterQuery = query;

    // 先恢复上一次被过滤的页面（页面可能已切换，不能再找「当前页」）
    if (m_lastFilteredPage)
    {
        QMetaObject::invokeMethod(m_lastFilteredPage, "applyPageFilter",
                                  Q_ARG(QString, QString()));
        m_lastFilteredPage = nullptr;
    }

    if (query.isEmpty())
        return;

    QWidget *page = resolveCurrentFilterPage();
    if (!page)
        return;

    // 仅当页面实现了 Q_INVOKABLE applyPageFilter(const QString &) 时分发
    if (page->metaObject()->indexOfMethod("applyPageFilter(QString)") < 0)
        return;

    QMetaObject::invokeMethod(page, "applyPageFilter", Q_ARG(QString, query));
    m_lastFilteredPage = page;
}

void MainWindow::onSubNavSearchQueryChanged(const QString &query)
{
    dispatchPageFilter(query);
}

void MainWindow::saveCurrentInstancePath()
{
    QString filePath = Platform::getDataDirectory() + "/current_instance.txt";
    QFile file(filePath);
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QTextStream stream(&file);
        stream << m_currentInstancePath;
        file.close();
    }
}

void MainWindow::loadCurrentInstancePath()
{
    QString filePath = Platform::getDataDirectory() + "/current_instance.txt";
    QFile file(filePath);
    if (file.open(QIODevice::ReadOnly)) {
        QTextStream stream(&file);
        QString instancePath = stream.readAll().trimmed();
        file.close();
        if (!instancePath.isEmpty()) {
            QDir dir(instancePath);
            if (dir.exists()) {
                updateCurrentInstance(instancePath);
            }
        }
    }
}

bool MainWindow::ensureHumanCheck(bool force)
{
    ForumAccountService *service = ForumAccountService::instance();
    // force：服务端已经明确拦下来了，本地那份令牌可能早被它作废，
    // 这时候再拿本地到期时间当托词跳过滑块，被拦的请求就会一直挂着
    if (!force && service->humanCheckSatisfied())
        return true;

    // 已经在弹了就别叠第二个（页面刷新时会并发好几个请求，每个都会触发一次；
    // AI 助手工作模式也可能提前弹了一道，同样按「已在验证」处理）
    if (m_humanCheckRunning || HumanCheckDialog::isChecking())
        return false;

    m_humanCheckRunning = true;
    const bool passed = HumanCheckDialog::verify(this);
    m_humanCheckRunning = false;
    return passed;
}

void MainWindow::onHumanCheckRequired()
{
    // 服务端不认令牌时才会走到这里：本地那份已经被服务当作废了
    // AI 助手工作模式可能已经提前弹着验证框，这时直接等它验完，别叠窗也别放掉排队请求
    if (m_humanCheckRunning || HumanCheckDialog::isChecking())
        return;

    if (!ensureHumanCheck(true))
    {
        // 用户没验就关掉了滑块：把被拦下的请求放掉，页面给出「需要人机验证」
        // 的提示，而不是永远停在「正在连接论坛…」
        ForumAccountService::instance()->abortHumanCheck();
    }
}

void MainWindow::restoreDefaultAccount()
{
    m_gameAccountName.clear();
    m_gameAccountAvatar = QPixmap();

    // Rust 版把角色页的「正版角色」选成了启动身份：顶栏显示 Horizon 里的微软账号，
    // 它不在游戏账户列表里，不能拿默认账户顶上
    if (m_edition == GameEdition::Rust)
    {
        HorizonSession *session = HorizonSession::instance();
        if (HorizonIdentity::authenticRoleSelected() && !session->accountName().isEmpty())
        {
            m_gameAccountName = session->accountName();
            const QImage skin =
                SkinDownloader::loadSkinForAccount(m_gameAccountName, session->accountUuid());
            const QImage head = SkinDownloader::cropHeadPortrait(skin);
            if (!head.isNull())
                m_gameAccountAvatar = QPixmap::fromImage(head);
            syncTopBarAccount();
            return;
        }
    }

    AccountInfo defaultAccount = SettingsManager::instance()->getDefaultAccount();
    if (!defaultAccount.username.isEmpty())
    {
        m_gameAccountName = defaultAccount.username;
        // 顶栏头像：截取默认账户皮肤头部正面（圆角由 TopBar 内部处理）
        const QImage skin = SkinDownloader::loadSkinForAccount(defaultAccount.username, defaultAccount.uuid);
        const QImage head = SkinDownloader::cropHeadPortrait(skin);
        if (!head.isNull())
        {
            m_gameAccountAvatar = QPixmap::fromImage(head);
        }
    }

    syncTopBarAccount();
}

void MainWindow::syncTopBarAccount()
{
    if (!m_topBar)
        return;

    ForumAccountService *forum = ForumAccountService::instance();

    // 已登录方块盒子账户：顶栏账户卡片展示社区身份（昵称 + 头像）
    QString forumName;
    if (forum->isLoggedIn())
    {
        const ForumUser user = forum->user();
        forumName = user.displayName.trimmed();
        if (forumName.isEmpty())
            forumName = user.username.trimmed();
    }

    if (!forumName.isEmpty())
    {
        m_topBar->setAccountName(forumName);
        m_topBar->setAccountToolTip(tr("方块盒子账户"));
        // 头像下载完成前先用首字母占位，避免卡片空一块
        m_topBar->setAccountAvatarPlaceholder(forumName);
        loadTopBarForumAvatar(forum->user().avatar);
        return;
    }

    // 未登录方块盒子账户：保持原来的游戏账户展示
    m_topBar->setAccountName(m_gameAccountName.isEmpty() ? tr("未登录") : m_gameAccountName);
    m_topBar->setAccountToolTip(tr("账户管理"));
    if (m_gameAccountAvatar.isNull())
        m_topBar->clearAccountAvatar();
    else
        m_topBar->setAccountAvatar(m_gameAccountAvatar);
}

void MainWindow::loadTopBarForumAvatar(const QString &avatarPath)
{
    if (avatarPath.trimmed().isEmpty())
        return;

    ForumAccountService *service = ForumAccountService::instance();
    const int userId = service->user().id;
    const QString url = service->absoluteUrl(avatarPath);
    if (url.isEmpty())
        return;

    // 上次可能因为断网失败被记成“不再重试”，登录 / 刷新时重新给一次机会
    ForumImageStore::instance()->clearFailures();
    ForumImageStore::instance()->requestImage(url, [this, userId](const QImage &image) {
        ForumAccountService *current = ForumAccountService::instance();
        // 下载期间换了账户或退出了，别把旧头像盖到新账户上
        if (!current->isLoggedIn() || current->user().id != userId)
            return;
        if (image.isNull())
            return; // 失败时保留首字母占位
        m_topBar->setAccountAvatar(QPixmap::fromImage(image));
    });
}

void MainWindow::initGameLauncher()
{
    // Initialize game launcher
    m_gameLauncher = GameLauncher::instance();

    // 主单例作为「第一个启动会话」复用：单例会被反复用于不同实例的启动，
    // 路径不能在连接时捕获死，改为信号触发时从会话自身解析当前实例路径。
    // 并行启动的额外会话（GameLauncher::createSession）由 connectSessionSignals
    // 按固定路径逐个接线。
    connect(m_gameLauncher, &GameLauncher::launchStatusChanged, this, [this](GameLauncher::LaunchStatus status) {
        onSessionLaunchStatusChanged(m_gameLauncher->currentInstancePath(), status);
    });
    connect(m_gameLauncher, &GameLauncher::gameStarted, this, [this]() {
        onSessionGameStarted(m_gameLauncher->currentInstancePath());
    });
    connect(m_gameLauncher, &GameLauncher::gameStopped, this, [this](int exitCode) {
        onSessionGameStopped(m_gameLauncher->currentInstancePath(), exitCode);
    });
    connect(m_gameLauncher, &GameLauncher::gameCrashed, this, [this](const QString &error) {
        onSessionGameCrashed(m_gameLauncher->currentInstancePath(), error);
    });
    connect(m_gameLauncher, &GameLauncher::launchProgressChanged, this, [this](int progress, const QString &message) {
        onSessionLaunchProgressChanged(m_gameLauncher->currentInstancePath(), progress, message);
    });
    connect(m_gameLauncher, &GameLauncher::launchDetailAdded, this, [this](const QString &detail) {
        onSessionLaunchDetailAdded(m_gameLauncher->currentInstancePath(), detail);
    });
    connect(m_gameLauncher, &GameLauncher::errorReportGenerated, this, [this](const QString &report) {
        onSessionErrorReportGenerated(m_gameLauncher->currentInstancePath(), report);
    });
    connect(m_gameLauncher, &GameLauncher::fileCompletionProgress, this, [this](int completed, int total, const QString &currentFile) {
        onSessionFileCompletionProgress(m_gameLauncher->currentInstancePath(), completed, total, currentFile);
    });
    connect(m_gameLauncher, &GameLauncher::fileCompletionFinished, this, [this](bool success) {
        onSessionFileCompletionFinished(m_gameLauncher->currentInstancePath(), success);
    });
    // 第三方账户注入 authlib-injector 失败：只提示，不打断启动
    connect(m_gameLauncher, &GameLauncher::thirdPartyInjectWarning, this,
            [this](const QString &message) { NotificationManager::showInfo(this, message, 9000); });

    // 启动前自动备份存档：备份期间把进度显示在对应实例的启动任务卡 / 安卓启动页上，
    // 备份结束（含未启用、无需备份）后才真正启动游戏。
    // 备份管理器是全局单例，同一时间只有一份备份在进行，按 m_backupPendingPath 路由。
    connect(WorldBackupManager::instance(), &WorldBackupManager::backupProgress, this,
            [this](int percent, const QString &message) {
                const QString path = m_backupPendingPath;
                if (path.isEmpty())
                    return;
                if (m_taskBar) {
                    if (percent >= 0)
                        m_taskBar->updateLaunchCardProgress(path, qBound(0, percent, 100));
                    if (!message.isEmpty())
                        m_taskBar->updateLaunchCardMessage(path, message);
                }
                if (m_taskListPage) {
                    m_taskListPage->setLaunchTaskInfo(instanceDisplayName(path), LaunchTaskCard::Launching,
                                                      qMax(0, percent), message);
                }
                if (m_gameLaunchPage) {
                    m_gameLaunchPage->appendLog(message);
                    m_gameLaunchPage->setProgress(qMax(0, percent), message);
                }
            });
    connect(WorldBackupManager::instance(), &WorldBackupManager::autoBackupBatchFinished, this,
            [this](int backed, int failed) {
                const QString path = m_backupPendingPath;
                m_backupPendingPath.clear();
                if (path.isEmpty())
                    return;
                LaunchSessionUiState *state = sessionState(path);
                if (!state)
                    return;
                state->backupPending = false;
                std::function<void()> action = std::move(state->launchAfterBackup);
                state->launchAfterBackup = nullptr;
                // 备份失败不拦启动：玩家进游戏比留备份更重要
                if (failed > 0) {
                    NotificationManager::showError(
                        this, tr("自动备份存档失败 %1 份，本次直接启动游戏（不影响游玩）").arg(failed));
                } else if (backed > 0) {
                    NotificationManager::showInfo(this, tr("已自动备份 %1 个存档").arg(backed));
                }
                if (action)
                    action();
            });

    // 游戏成就同步：不依赖实例助手，游戏启动后一直在后台跑
    m_gameAchievements = new GameAchievementService(this, this);

    // Connect launch task card signals via task bar
    if (m_taskBar) {
        connect(m_taskBar, &TaskBar::launchTaskCardClicked, this, &MainWindow::onShowDetailsPage);
        // 启动任务卡右下的助手入口：入口只在任务卡上，按卡片所属实例开助手
        connect(m_taskBar, &TaskBar::launchCardAssistantRequested, this,
                [this](const QString &instancePath) {
            // 基岩版 / Rust 版没有实例级的助手窗口，走各自入口
            if (m_bedrockEdition || m_edition == GameEdition::Rust) {
                openInstanceAssistant();
                return;
            }
            openInstanceAssistantFor(instancePath);
        });
    }

    // 联机大厅「正在游玩」上报：进游戏后每 40 秒续一次，2 分钟没上报服务端就当人已经走了
    m_lobbyPresenceTimer = new QTimer(this);
    m_lobbyPresenceTimer->setInterval(40000);
    connect(m_lobbyPresenceTimer, &QTimer::timeout, this, [this]() {
        if (m_lobbyPlayRoomId <= 0)
            return;
        ForumLobbyService::instance()->sendPresence(
            m_lobbyPlayRoomId, nullptr, [this](const QString &, int status) {
                // 房间已经下架 / 过期：本地也不用再报了
                if (status == 404)
                    stopLobbyPlayReport();
            });
    });
}

void MainWindow::startLobbyPlayReport(int roomId)
{
    if (roomId <= 0)
        return;
    // 没登录论坛账号就没有可显示的身份，服务端也会拒收，干脆不报
    if (!ForumAccountService::instance()->isLoggedIn())
        return;

    // 从大厅换到另一个房间：先把旧房间的记录撤掉，不要一个人挂在两个房间里
    if (m_lobbyPlayRoomId > 0 && m_lobbyPlayRoomId != roomId)
        ForumLobbyService::instance()->clearPresence(m_lobbyPlayRoomId, nullptr, nullptr);

    m_lobbyPlayRoomId = roomId;
    ForumLobbyService::instance()->sendPresence(roomId, nullptr, nullptr);
    if (m_lobbyPresenceTimer && !m_lobbyPresenceTimer->isActive())
        m_lobbyPresenceTimer->start();
}

void MainWindow::stopLobbyPlayReport()
{
    if (m_lobbyPresenceTimer)
        m_lobbyPresenceTimer->stop();

    const int roomId = m_lobbyPlayRoomId;
    m_lobbyPlayRoomId = 0;
    if (roomId > 0)
        ForumLobbyService::instance()->clearPresence(roomId, nullptr, nullptr);
}

void MainWindow::onSessionLaunchStatusChanged(const QString &instancePath, GameLauncher::LaunchStatus status)
{
    qDebug() << "[MainWindow]" << "启动状态已变更：" << instancePath << int(status);

    // 启动就没起来：这次大厅房间其实没进去，别把人算进「正在游玩」
    if (status == GameLauncher::Failed) {
        if (LaunchSessionUiState *state = sessionState(instancePath)) {
            if (state->lobbyRoomId > 0) {
                state->lobbyRoomId = 0;
                stopLobbyPlayReport();
            }
            state->pendingLobbyRoomId = 0;
        }
    }

    // 安卓整页启动界面同步状态（桌面端 m_gameLaunchPage 恒为空）
    if (m_gameLaunchPage) {
        m_gameLaunchPage->setLaunchStatus(status);
    }

    LaunchTaskCard::LaunchStatus ls = LaunchTaskCard::Idle;
    switch (status) {
    case GameLauncher::Idle:     ls = LaunchTaskCard::Idle; break;
    case GameLauncher::Launching: ls = LaunchTaskCard::Launching; break;
    case GameLauncher::Running:  ls = LaunchTaskCard::Running; break;
    case GameLauncher::Failed:   ls = LaunchTaskCard::Failed; break;
    case GameLauncher::Stopped:  ls = LaunchTaskCard::Stopped; break;
    }
    if (m_taskBar) {
        m_taskBar->updateLaunchCardStatus(instancePath, ls);
    }
    if (m_taskListPage) {
        m_taskListPage->setLaunchTaskInfo(instanceDisplayName(instancePath), ls, 0);
    }
    if (m_launchDetailsPage && instancePath == m_focusedLaunchSession) {
        switch (status) {
        case GameLauncher::Idle:
            m_launchDetailsPage->setLaunchStatus("启动日志", false);
            break;
        case GameLauncher::Launching:
            m_launchDetailsPage->setLaunchStatus("正在启动...", true);
            break;
        case GameLauncher::Running:
            m_launchDetailsPage->setLaunchStatus("游戏运行中", true);
            break;
        case GameLauncher::Failed:
            m_launchDetailsPage->setLaunchStatus("启动失败", false);
            break;
        case GameLauncher::Stopped:
            m_launchDetailsPage->setLaunchStatus("游戏已停止", false);
            break;
        }
    }
}

void MainWindow::onSessionLaunchProgressChanged(const QString &instancePath, int progress, const QString& message)
{
    // 安卓整页启动界面同步进度（桌面端 m_gameLaunchPage 恒为空；安卓单会话）
    if (m_gameLaunchPage) {
        m_gameLaunchPage->setProgress(progress, message);
    }
    if (m_taskBar) {
        m_taskBar->updateLaunchCardProgress(instancePath, progress);
        m_taskBar->updateLaunchCardMessage(instancePath, message);
    }
    if (m_taskListPage) {
        m_taskListPage->setLaunchTaskInfo(instanceDisplayName(instancePath), LaunchTaskCard::Launching, progress, message);
    }
}

void MainWindow::onSessionLaunchDetailAdded(const QString &instancePath, const QString& detail)
{
    // 安卓整页启动界面缓存日志（供「查看日志」弹窗展示）
    if (m_gameLaunchPage) {
        m_gameLaunchPage->appendLog(detail);
    }
    if (m_taskBar) {
        m_taskBar->addLaunchCardDetail(instancePath, detail);
    }
    // 详情页只显示当前聚焦会话（点哪张启动卡片就看谁的日志）
    if (m_launchDetailsPage && instancePath == m_focusedLaunchSession) {
        m_launchDetailsPage->addDetail(detail);
    }
    // 实例日志页跟随当前实例
    if (instancePath == m_currentInstancePath) {
        if (m_instanceManagePage && m_instanceManagePage->instanceLogPage())
            m_instanceManagePage->instanceLogPage()->addLauncherLog(detail);
        else
            // 页面还是懒加载状态、没建出来：先记下来，建好后一次性补进启动日志
            InstanceManagePage::queuePendingLauncherLog(detail);
    }
    // 成就日志解析跟随最新启动的会话，多开时不把两个游戏的日志混在一起
    if (m_gameAchievements && instancePath == m_focusedLaunchSession) {
        m_gameAchievements->onGameLogLine(detail);
    }
}

void MainWindow::onSessionFileCompletionProgress(const QString &instancePath, int completed, int total, const QString &currentFile)
{
    // 文件补全进度统一显示在该实例的启动任务卡片上（35%~50% 区间）
    if (m_taskBar) {
        if (total > 0) {
            // 将文件补全进度映射到启动整体进度的 35%~50% 区间
            int filePercent = qBound(0, completed * 100 / total, 100);
            int overall = 35 + filePercent * 15 / 100;
            m_taskBar->updateLaunchCardProgress(instancePath, overall);
        }
        if (!currentFile.isEmpty()) {
            m_taskBar->updateLaunchCardMessage(instancePath, tr("补全文件: %1").arg(currentFile));
        }
    }
    if (m_taskListPage && total > 0) {
        int filePercent = qBound(0, completed * 100 / total, 100);
        int overall = 35 + filePercent * 15 / 100;
        QString msg = currentFile.isEmpty() ? tr("补全文件中...") : tr("补全文件: %1").arg(currentFile);
        m_taskListPage->setLaunchTaskInfo(instanceDisplayName(instancePath), LaunchTaskCard::Launching, overall, msg);
    }
    // 安卓整页启动界面：同样映射到 35%~50% 区间
    if (m_gameLaunchPage && total > 0) {
        int filePercent = qBound(0, completed * 100 / total, 100);
        int overall = 35 + filePercent * 15 / 100;
        QString msg = currentFile.isEmpty() ? tr("补全文件中...") : tr("补全文件: %1").arg(currentFile);
        m_gameLaunchPage->setProgress(overall, msg);
    }
}

void MainWindow::onSessionFileCompletionFinished(const QString &instancePath, bool success)
{
    // 文件补全只是启动流程的一个中间步骤，仅更新启动卡片消息
    // 任务由后续 onSessionGameStarted/onSessionGameCrashed 统一收尾
    if (m_gameLaunchPage) {
        if (success) {
            m_gameLaunchPage->setProgress(50, tr("文件补全完成，继续启动游戏..."));
        } else {
            m_gameLaunchPage->setProgress(50, tr("文件补全失败"));
        }
    }
    if (m_taskBar) {
        if (success) {
            m_taskBar->updateLaunchCardMessage(instancePath, tr("文件补全完成，继续启动游戏..."));
        } else {
            m_taskBar->updateLaunchCardStatus(instancePath, LaunchTaskCard::Failed);
            m_taskBar->updateLaunchCardMessage(instancePath, tr("文件补全失败"));
        }
    }
    if (m_taskListPage) {
        if (success) {
            m_taskListPage->setLaunchTaskInfo(instanceDisplayName(instancePath), LaunchTaskCard::Launching, 50, tr("文件补全完成，继续启动游戏..."));
        } else {
            m_taskListPage->setLaunchTaskInfo(instanceDisplayName(instancePath), LaunchTaskCard::Failed, 50, tr("文件补全失败"));
        }
    }
}

void MainWindow::onSessionErrorReportGenerated(const QString &instancePath, const QString& report)
{
    qDebug() << "[MainWindow]" << "已生成错误报告：" << report;
    // Show error report in a message box or add to launch details
    if (m_taskBar) {
        m_taskBar->addLaunchCardDetail(instancePath, tr("错误分析报告:"));
        m_taskBar->addLaunchCardDetail(instancePath, report);
    }
    // Optionally show a message box with the error report
    AppMessageBox::information(this, tr("错误分析"), report);
}

#ifdef Q_OS_ANDROID
void MainWindow::toggleGameAssistantOverlay()
{
    // 安卓游戏内侧栏助手是独立于桌面多开助手窗口的单例窗口
    if (!m_overlayAssistantWindow) {
        m_overlayAssistantWindow = new InstanceAssistantWindow(this);
        // 安卓游戏内使用侧栏形态：贴屏幕右侧四分之一、半透明
        m_overlayAssistantWindow->setOverlayMode(true);
        // 转发资源管理页的存档快捷启动信号到主窗口处理
        connect(m_overlayAssistantWindow, &InstanceAssistantWindow::quickLaunchSaveRequested,
                this, &MainWindow::onQuickLaunchSaveClicked);
        connect(m_overlayAssistantWindow, &InstanceAssistantWindow::forumLoginRequested,
                this, &MainWindow::openForumAccountLogin);
    }
    // 再次点击悬浮图标收起侧栏
    if (m_overlayAssistantWindow->isVisible()) {
        m_overlayAssistantWindow->hide();
        return;
    }

    // 注入当前实例上下文（路径、版本、loader）
    m_overlayAssistantWindow->setInstanceContext(
        m_currentInstancePath,
        m_currentInstanceVersion,
        m_currentInstanceLoader);
    m_overlayAssistantWindow->show();
    m_overlayAssistantWindow->raise();
    m_overlayAssistantWindow->activateWindow();
}
#endif

bool MainWindow::shouldShowTouchControls() const
{
#if defined(Q_OS_ANDROID)
    return true;
#elif defined(HARMONY_OS)
    // 鸿蒙手机维持原样；鸿蒙电脑（2in1）按「电脑触屏控件」开关决定
    return !Platform::isMobile() && MobileControlSettings::desktopTouchControls();
#elif defined(Q_OS_WIN)
    return MobileControlSettings::desktopTouchControls();
#else
    return false;
#endif
}

void MainWindow::onTouchControlInput(const QString &action, qreal x, qreal y, bool pressed)
{
    // 游戏内触屏键位 → 游戏输入桥：统一走 GameLauncher 写进游戏进程 stdin
    // （鸿蒙走注入、安卓走图形层），没开游戏时内部直接忽略。
    // 桌面多开时输入跟着前台游戏窗口所属的会话走。
    GameLauncher *target = m_touchInputSession ? m_touchInputSession : m_gameLauncher;
    if (target)
        target->sendTouchInput(action, x, y, pressed);
}

#if defined(Q_OS_WIN) || defined(HARMONY_OS)
void MainWindow::startDesktopTouchOverlay()
{
    // 只有电脑端（非手机形态）才用桌面悬浮定时器
    if (Platform::isMobile() || !Platform::supportsDesktopTouchControls())
        return;
    if (!m_desktopTouchOverlayTimer) {
        m_desktopTouchOverlayTimer = new QTimer(this);
        m_desktopTouchOverlayTimer->setInterval(120);
        connect(m_desktopTouchOverlayTimer, &QTimer::timeout, this, [this]() {
            updateDesktopTouchOverlay();
        });
    }
    if (!m_desktopTouchOverlayTimer->isActive())
        m_desktopTouchOverlayTimer->start();
    updateDesktopTouchOverlay();
}

void MainWindow::stopDesktopTouchOverlay()
{
    if (m_desktopTouchOverlayTimer)
        m_desktopTouchOverlayTimer->stop();
    if (m_touchControlOverlay)
        m_touchControlOverlay->hide(); // 隐藏时会把按住的按钮 / 摇杆松开
    if (m_touchInputSession)
        m_touchInputSession->setTouchControlsActive(false);
    m_touchInputSession = nullptr;
}

void MainWindow::updateDesktopTouchOverlay()
{
    if (!m_touchControlOverlay)
        return;
    if (Platform::isMobile() || !shouldShowTouchControls()) {
        if (m_touchControlOverlay->isVisible())
            m_touchControlOverlay->hide();
        if (m_touchInputSession)
            m_touchInputSession->setTouchControlsActive(false);
        m_touchInputSession = nullptr;
        return;
    }
    if (!GameLauncher::anySessionBusy()) {
        stopDesktopTouchOverlay();
        return;
    }

#ifdef Q_OS_WIN
    // Windows：游戏在独立进程的窗口里，悬浮层要跟着前台游戏窗口的位置和大小走
    HWND foreground = GetForegroundWindow();
    if (foreground) {
        foreground = GetAncestor(foreground, GA_ROOT);
        // 悬浮层不抢焦点；万一焦点落在悬浮层自己身上，仍按上一个游戏窗口算
        if (foreground == reinterpret_cast<HWND>(m_touchControlOverlay->winId())
            && m_touchInputSession && m_touchInputSession->isGameRunning()) {
            foreground = reinterpret_cast<HWND>(m_touchInputSession->gameWindowId());
        }
    }

    GameLauncher *target = nullptr;
    HWND targetWindow = nullptr;
    const auto checkSession = [&](GameLauncher *session) {
        if (!session || targetWindow)
            return;
        const HWND gameWindow = reinterpret_cast<HWND>(session->gameWindowId());
        if (gameWindow && gameWindow == foreground) {
            target = session;
            targetWindow = gameWindow;
        }
    };
    for (GameLauncher *session : m_launchSessions)
        checkSession(session);
    checkSession(m_gameLauncher);

    if (!targetWindow) {
        // 前台不是游戏（切回方块盒子 / 桌面）：收起悬浮层，保留按状态在隐藏时已松开
        if (m_touchControlOverlay->isVisible())
            m_touchControlOverlay->hide();
        m_touchInputSession = nullptr;
        return;
    }

    if (m_touchInputSession && m_touchInputSession != target)
        m_touchControlOverlay->releaseAllInput();
    m_touchInputSession = target;

    RECT client{};
    if (!GetClientRect(targetWindow, &client)) {
        m_touchControlOverlay->hide();
        m_touchInputSession = nullptr;
        return;
    }
    POINT topLeft{0, 0};
    POINT bottomRight{client.right, client.bottom};
    ClientToScreen(targetWindow, &topLeft);
    ClientToScreen(targetWindow, &bottomRight);
    const int width = bottomRight.x - topLeft.x;
    const int height = bottomRight.y - topLeft.y;
    if (width <= 0 || height <= 0) {
        m_touchControlOverlay->hide();
        m_touchInputSession = nullptr;
        return;
    }

    const bool wasVisible = m_touchControlOverlay->isVisible();
    if (!wasVisible) {
        // 先建好原生窗口并加上「不抢焦点 / 不进任务栏」样式，再显示，
        // 避免第一帧把游戏窗口的键盘焦点抢走
        if (HWND overlayWindow = reinterpret_cast<HWND>(m_touchControlOverlay->winId())) {
            LONG_PTR style = GetWindowLongPtr(overlayWindow, GWL_EXSTYLE);
            style |= WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW;
            SetWindowLongPtr(overlayWindow, GWL_EXSTYLE, style);
        }
        m_touchControlOverlay->show();
        if (HWND overlayWindow = reinterpret_cast<HWND>(m_touchControlOverlay->winId())) {
            LONG_PTR style = GetWindowLongPtr(overlayWindow, GWL_EXSTYLE);
            style |= WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_TOPMOST;
            SetWindowLongPtr(overlayWindow, GWL_EXSTYLE, style);
        }
    }
    const quintptr targetWindowId = reinterpret_cast<quintptr>(targetWindow);
    const bool geometryChanged = !wasVisible
        || m_desktopOverlayWindow != targetWindowId
        || m_desktopOverlayX != topLeft.x || m_desktopOverlayY != topLeft.y
        || m_desktopOverlayWidth != width || m_desktopOverlayHeight != height;
    if (geometryChanged) {
        if (HWND overlayWindow = reinterpret_cast<HWND>(m_touchControlOverlay->winId())) {
            // 用原生像素设置位置：多屏 / 不同缩放比例下也不需要自己做坐标换算
            SetWindowPos(overlayWindow, HWND_TOPMOST,
                         topLeft.x, topLeft.y, width, height,
                         SWP_NOACTIVATE | SWP_SHOWWINDOW);
        }
        m_desktopOverlayWindow = targetWindowId;
        m_desktopOverlayX = topLeft.x;
        m_desktopOverlayY = topLeft.y;
        m_desktopOverlayWidth = width;
        m_desktopOverlayHeight = height;
    }
#else
    // 鸿蒙电脑：游戏画在启动器自己的窗口上，悬浮层作为子控件铺满主窗口
    GameLauncher *target = nullptr;
    if (m_launchSessions.contains(m_focusedLaunchSession))
        target = m_launchSessions.value(m_focusedLaunchSession);
    if (!target || !target->isGameRunning()) {
        target = nullptr;
        for (GameLauncher *session : m_launchSessions) {
            if (session && session->isGameRunning()) {
                target = session;
                break;
            }
        }
        if (!target && m_gameLauncher && m_gameLauncher->isGameRunning())
            target = m_gameLauncher;
    }
    if (!target) {
        if (m_touchControlOverlay->isVisible())
            m_touchControlOverlay->hide();
        if (m_touchInputSession)
            m_touchInputSession->setTouchControlsActive(false);
        m_touchInputSession = nullptr;
        return;
    }
    if (m_touchInputSession && m_touchInputSession != target) {
        m_touchControlOverlay->releaseAllInput();
        m_touchInputSession->setTouchControlsActive(false);
    }
    m_touchInputSession = target;
    // 悬浮按键铺开后，原始触屏 / 鼠标不再直接转发给游戏，避免点按键时游戏也响应一次
    target->setTouchControlsActive(true);
    if (!m_touchControlOverlay->isVisible())
        m_touchControlOverlay->show();
#endif
}
#endif

void MainWindow::onSessionGameStarted(const QString &instancePath)
{
    qDebug() << "[MainWindow]" << "游戏已成功启动：" << instancePath;
    // 匿名统计：只记「启动了一次游戏」，不带实例名、路径或版本
    Telemetry::recordEvent(QStringLiteral("game_start"));

    GameLauncher *session = m_launchSessions.value(instancePath, m_gameLauncher);
    const bool secondarySession = session && session != m_gameLauncher;
    LaunchSessionUiState *state = sessionState(instancePath);

    // 从联机大厅「一键加入」进来的：游戏真跑起来了，开始在大厅里显示「正在游玩」
    const bool fromLobby = (state && (state->pendingLobbyRoomId > 0 || state->lobbyRoomId > 0))
        || m_lobbyPlayRoomId > 0
        || (m_gameAchievements && m_gameAchievements->hasLobbyContext());
    if (state && state->pendingLobbyRoomId > 0) {
        startLobbyPlayReport(state->pendingLobbyRoomId);
        state->lobbyRoomId = state->pendingLobbyRoomId;
        state->pendingLobbyRoomId = 0;
    }

    // 游戏成就同步：单机读存档；方块盒子联机读游戏日志（房间上下文在加入时已记下）。
    // 多开时成就跟随最新启动的会话，日志路由（onSessionLaunchDetailAdded）会按
    // m_focusedLaunchSession 过滤，不会把两个游戏的日志混在一起
    if (m_gameAchievements) {
        if (!fromLobby)
            m_gameAchievements->setLobbyContext(0, QString());
        QString playerName = m_gameAccountName;
        if (playerName.isEmpty())
            playerName = SettingsManager::instance()->getDefaultAccount().username;
        m_gameAchievements->setSessionContext(instancePath, instanceVersionOf(instancePath),
                                             playerName);
        m_gameAchievements->startSession();
    }

    // 游玩时长统计：服务只支持一次记一个会话，由第一个跑起来的游戏「认领」；
    // 认领的游戏退出时结算，其余并行游戏的时长统计到下一次认领为止
    if (m_playtimeSessionPath.isEmpty()) {
        PlaytimeStatsService::instance()->beginSession(
            instancePath, QFileInfo(instancePath).fileName(),
            instanceVersionOf(instancePath), instanceLoaderOf(instancePath),
            (state && state->lobbyRoomId > 0) ? state->lobbyRoomId : m_lobbyPlayRoomId);
        m_playtimeSessionPath = instancePath;
    }
#if defined(Q_OS_WIN) || defined(HARMONY_OS)
    // 电脑端：按「电脑触屏控件」开关显示（Windows 的游戏窗口另有定时器跟随）
    if (!Platform::isMobile()) {
        startDesktopTouchOverlay();
    }
#endif
#ifdef Q_OS_ANDROID
    Q_UNUSED(secondarySession);
    // 安卓：游戏启动成功先铺触屏键位悬浮层（读「操作设置」布局），再亮出
    // 方块盒子悬浮图标（showEvent 自动 raise，保持在键位层之上）
    // 安卓：in-process 模式下 Qt 和游戏共用进程里的 EGL 上下文，游戏跑起来后再让
    // Qt 重绘会触发 QOpenGLContext::makeCurrent 的 qFatal。起游戏后先停掉 Qt 的
    // 界面刷新（键位浮层/悬浮球也先不显示），退出游戏再恢复。
    setUpdatesEnabled(false);
    if (m_touchControlOverlay) {
        m_touchControlOverlay->hide();
    }
    if (m_gameFloatingIcon) {
        m_gameFloatingIcon->hide();
    }
    // 整页启动界面同步为运行状态（随后 onBackToMain 切回主页，启动页随之消失，
    // 游戏画面 + 键位 + 悬浮图标成为用户看到的内容）
    if (m_gameLaunchPage) {
        m_gameLaunchPage->setLaunchStatus(GameLauncher::Running);
        // 清掉启动页记录的"来路页面"，避免回主页后返回键行为错乱
        m_hasPreviousPage = false;
    }
#endif
    // 游戏窗口已出现，该实例的启动任务卡片切换为"运行中"状态
    if (m_taskBar) {
        m_taskBar->updateLaunchCardStatus(instancePath, LaunchTaskCard::Running);
        m_taskBar->updateLaunchCardProgress(instancePath, 100);
        m_taskBar->updateLaunchCardMessage(instancePath, tr("游戏运行中"));
    }
    if (m_taskListPage) {
        m_taskListPage->setLaunchTaskInfo(instanceDisplayName(instancePath), LaunchTaskCard::Running, 100, tr("游戏运行中"));
    }
    if (m_launchDetailsPage && instancePath == m_focusedLaunchSession) {
        m_launchDetailsPage->setLaunchStatus("游戏运行中", true);
    }

    // 并行启动的会话：提示一声即可，不打断用户当前所在的页面
    if (secondarySession) {
        NotificationManager::showSuccess(this,
            tr("%1 已成功启动").arg(instanceDisplayName(instancePath)));
        return;
    }

    onBackToMain();
}

void MainWindow::onSessionGameStopped(const QString &instancePath, int exitCode)
{
    qDebug() << "[MainWindow]" << "游戏已停止，退出码：" << exitCode << instancePath;

    GameLauncher *session = m_launchSessions.value(instancePath, m_gameLauncher);
    const bool secondarySession = session && session != m_gameLauncher;
    LaunchSessionUiState *state = sessionState(instancePath);
    const QString instanceName = instanceDisplayName(instancePath);

    // 成就：还有别的游戏在跑就继续同步（跟随最新启动的会话），全停了才结束
    if (m_gameAchievements && !GameLauncher::anySessionBusy())
        m_gameAchievements->stopSession();

    // 游玩时长统计：认领本会话统计的游戏退出时结算
    if (m_playtimeSessionPath == instancePath) {
        PlaytimeStatsService::instance()->endSession();
        m_playtimeSessionPath.clear();
    }

    // 游戏退出 = 不在这个房间里玩了：大厅里的头像马上撤掉
    if (state) {
        state->pendingLobbyRoomId = 0;
        if (state->lobbyRoomId > 0) {
            state->lobbyRoomId = 0;
            stopLobbyPlayReport();
        }
    }

    if (session)
        session->setTouchControlsActive(false);
#if defined(Q_OS_WIN) || defined(HARMONY_OS)
    if (m_touchControlOverlay && !Platform::isMobile()) {
        // 退出的正好是悬浮层当前的输入目标：先收起，避免之后按到已结束的会话；
        // 电脑端多开时还有别的游戏在跑就交给定时器继续跟随前台游戏窗口，
        // 全部退出了再停掉定时器
        if (m_touchInputSession == session) {
            m_touchControlOverlay->hide();
            m_touchInputSession = nullptr;
        }
        if (!GameLauncher::anySessionBusy())
            stopDesktopTouchOverlay();
    }
#endif
#ifdef Q_OS_ANDROID
    // 安卓：游戏退出，隐藏触屏键位、悬浮图标与实例助手侧栏，并恢复 Qt 界面刷新
    setUpdatesEnabled(true);
    if (m_touchControlOverlay) {
        m_touchControlOverlay->hide();
        if (m_touchInputSession == session)
            m_touchInputSession = nullptr;
    }
    if (m_gameFloatingIcon) {
        m_gameFloatingIcon->hide();
    }
    if (m_overlayAssistantWindow && m_overlayAssistantWindow->isVisible()) {
        m_overlayAssistantWindow->hide();
    }
#endif

    // 用户手动取消启动: 不显示错误信息，直接清除启动任务卡片
    if (session && session->wasUserCancelled()) {
        if (m_taskBar) {
            m_taskBar->removeLaunchCard(instancePath);
        }
        if (m_taskListPage) {
            m_taskListPage->setLaunchTaskInfo(instanceName, LaunchTaskCard::Idle, 0);
        }
        if (m_launchDetailsPage && instancePath == m_focusedLaunchSession) {
            m_launchDetailsPage->setLaunchStatus(tr("启动日志"), false);
        }
        finishLaunchSession(instancePath);
        return;
    }

    // 游戏正常退出（exitCode == 0）: 显示"游戏已正常退出"提示，并删除当前启动任务
    if (exitCode == 0) {
        NotificationManager::showSuccess(this, secondarySession
            ? tr("%1 已正常退出").arg(instanceName) : tr("游戏已正常退出"));
        if (m_taskBar) {
            m_taskBar->removeLaunchCard(instancePath);
        }
        if (m_taskListPage) {
            m_taskListPage->setLaunchTaskInfo(instanceName, LaunchTaskCard::Idle, 0);
        }
        if (m_launchDetailsPage && instancePath == m_focusedLaunchSession) {
            m_launchDetailsPage->setLaunchStatus(tr("游戏已停止"), false);
        }
        // 刷新首页最近游玩区域（游戏退出后 level.dat 的 LastPlayed 已更新）
        if (m_homePage) {
            m_homePage->refreshRecentPlays();
        }
        finishLaunchSession(instancePath);
        return;
    }

    // 游戏异常退出（exitCode != 0 且非用户取消）: 保留任务卡片显示异常退出信息
    if (m_taskBar) {
        m_taskBar->updateLaunchCardStatus(instancePath, LaunchTaskCard::Stopped);
        m_taskBar->updateLaunchCardMessage(instancePath, tr("游戏异常退出: %1").arg(exitCode));
    }
    if (m_taskListPage) {
        m_taskListPage->setLaunchTaskInfo(instanceName, LaunchTaskCard::Stopped, 100, tr("游戏异常退出: %1").arg(exitCode));
    }
    if (m_launchDetailsPage && instancePath == m_focusedLaunchSession) {
        m_launchDetailsPage->setLaunchStatus(tr("游戏已停止"), false);
    }
    if (secondarySession) {
        NotificationManager::showError(this,
            tr("%1 异常退出（代码 %2）").arg(instanceName).arg(exitCode));
    }
    finishLaunchSession(instancePath);
}

void MainWindow::onSessionGameCrashed(const QString &instancePath, const QString &error)
{
    qDebug() << "[MainWindow]" << "游戏崩溃：" << error << instancePath;
    // 匿名统计：只记「游戏崩了一次」，不上传任何日志、报错原文或实例信息
    Telemetry::recordEvent(QStringLiteral("game_crash"));

    GameLauncher *session = m_launchSessions.value(instancePath, m_gameLauncher);
    LaunchSessionUiState *state = sessionState(instancePath);
    const QString instanceName = instanceDisplayName(instancePath);

    // 崩溃也算这次进房结束：先把「正在游玩」撤掉；启动期崩溃会自动重启，起来后接着报
    int crashedLobbyRoomId = 0;
    if (state) {
        crashedLobbyRoomId = state->pendingLobbyRoomId > 0 ? state->pendingLobbyRoomId
                                                           : state->lobbyRoomId;
        state->pendingLobbyRoomId = 0;
        state->lobbyRoomId = 0;
        if (crashedLobbyRoomId > 0)
            stopLobbyPlayReport();
    }

    if (session)
        session->setTouchControlsActive(false);
#if defined(Q_OS_WIN) || defined(HARMONY_OS)
    if (m_touchControlOverlay && !Platform::isMobile()) {
        if (m_touchInputSession == session) {
            m_touchControlOverlay->hide();
            m_touchInputSession = nullptr;
        }
        if (!GameLauncher::anySessionBusy())
            stopDesktopTouchOverlay();
    }
#endif
#ifdef Q_OS_ANDROID
    // 安卓：游戏崩溃，隐藏触屏键位、悬浮图标与实例助手侧栏，并恢复 Qt 界面刷新
    setUpdatesEnabled(true);
    if (m_touchControlOverlay) {
        m_touchControlOverlay->hide();
        if (m_touchInputSession == session)
            m_touchInputSession = nullptr;
    }
    if (m_gameFloatingIcon) {
        m_gameFloatingIcon->hide();
    }
    if (m_overlayAssistantWindow && m_overlayAssistantWindow->isVisible()) {
        m_overlayAssistantWindow->hide();
    }
#endif

    // 重试已调度但尚未执行时，忽略重复的 gameCrashed 信号
    // （QProcess 崩溃时 onProcessError 和 onProcessFinished 都会触发 gameCrashed）
    if (state && state->retryPending) {
        qDebug() << "[MainWindow]" << "重试已在等待中，忽略重复的 gameCrashed 信号";
        return;
    }

    // 仅在"启动期崩溃"（游戏窗口尚未出现）且尚未重试时，自动检查文件完整性并重新启动
    // 运行期崩溃（游戏已成功运行后崩溃）不触发自动重试，交由错误分析器处理；
    // Java 缺失自救失败也不触发——自救已经查找并尝试过安装，补文件没有意义
    if (session && state && !state->retryAttempted && !session->wasGameStartedSuccessfully()
        && !session->wasJavaRescueAttempted()) {
        state->retryAttempted = true;
        state->retryPending = true;
        qDebug() << "[MainWindow]" << "检测到启动期崩溃，正在补全文件并重试...";

        NotificationManager::showInfo(this, tr("游戏启动失败，正在检查文件完整性并重新启动..."));

        // 延迟到下一个事件循环执行重试，确保当前 onProcessFinished/onProcessError
        // 中的 cleanup() 已执行完毕，避免与新启动的进程冲突
        QTimer::singleShot(0, this, [this, instancePath, error, crashedLobbyRoomId, session]() {
            LaunchSessionUiState *st = sessionState(instancePath);
            if (!st)
                return;
            st->retryPending = false;
            // 上次是从联机大厅「一键加入」进来的：重启的进程起来后接着在大厅里显示「正在游玩」
            if (crashedLobbyRoomId > 0)
                st->pendingLobbyRoomId = crashedLobbyRoomId;

            GameLauncher::LaunchConfig config;
            config.instancePath = instancePath;
            config.accountName = m_gameAccountName.isEmpty() ? "Player" : m_gameAccountName;

            SettingsManager *settings = SettingsManager::instance();
            config.javaPath = settings->getJavaPath();
            config.maxMemory = SettingsManager::DEFAULT_MAX_MEMORY_MB;
            config.minMemory = SettingsManager::DEFAULT_MIN_MEMORY_MB;

            // 重试进度显示在该实例的启动任务卡片上，不创建下载任务
            if (m_taskBar) {
                m_taskBar->updateLaunchCardStatus(instancePath, LaunchTaskCard::Launching);
                m_taskBar->updateLaunchCardProgress(instancePath, 35);
                m_taskBar->updateLaunchCardMessage(instancePath, tr("检查并补全文件..."));
            }
            if (m_taskListPage) {
                m_taskListPage->setLaunchTaskInfo(instanceDisplayName(instancePath), LaunchTaskCard::Launching, 35, tr("检查并补全文件..."));
            }

            // 重试: skipFileCompletion=false，执行文件完整性检查并补全缺失文件
            if (!session->launchGame(config, false)) {
                QString failMsg = session->errorMessage().isEmpty()
                    ? tr("重新启动失败") : session->errorMessage();
                if (m_taskBar) {
                    m_taskBar->updateLaunchCardStatus(instancePath, LaunchTaskCard::Failed);
                    m_taskBar->updateLaunchCardMessage(instancePath, failMsg);
                }
                if (m_taskListPage) {
                    m_taskListPage->setLaunchTaskInfo(instanceDisplayName(instancePath), LaunchTaskCard::Failed, 0, failMsg);
                }
                NotificationManager::showError(this,
                    tr("重新启动失败: ") +
                    (session->errorMessage().isEmpty() ? error : session->errorMessage()));
            }
        });
        return;
    }

    // 非启动期崩溃，或已重试过: 更新启动任务卡片为失败状态（错误分析由 ErrorAnalyzer 处理）
    QString failMsg = error.isEmpty() ? tr("游戏崩溃") : error;
    if (m_taskBar) {
        m_taskBar->updateLaunchCardStatus(instancePath, LaunchTaskCard::Failed);
        m_taskBar->updateLaunchCardMessage(instancePath, failMsg);
    }
    if (m_taskListPage) {
        m_taskListPage->setLaunchTaskInfo(instanceName, LaunchTaskCard::Failed, 0, failMsg);
    }
    GameLauncher *crashedSession = m_launchSessions.value(instancePath, nullptr);
    if (crashedSession && crashedSession != m_gameLauncher) {
        NotificationManager::showError(this,
            tr("%1 启动失败：%2").arg(instanceName, failMsg));
        finishLaunchSession(instancePath);
    }
}

void MainWindow::onLaunchTaskCardClicked()
{
    qDebug() << "[MainWindow]" << "启动任务卡片已点击";
    // Here you can add additional functionality when the task card is clicked
    // For example, show more detailed information or open a separate window
}

bool MainWindow::ensureLaunchPrerequisites()
{
    // 启动前置校验：账户没就绪就直说并带用户去补，而不是进启动流程后
    // 让预检失败（旧流程会把配置错误当崩溃处理，连发多条错误通知）。
    if (SettingsManager::instance()->getDefaultAccount().username.isEmpty()) {
        // 调试/自动化（仅自编测试包，正式包里这段代码不存在）：数据目录里放
        // offline_launch.flag 时自动建一个离线账户继续启动，用于验证启动链路。
#if !defined(BLOCKBOX_OFFICIAL_BUILD)
        const QString offlineFlag = Platform::getDataDirectory()
                                    + QStringLiteral("/offline_launch.flag");
        if (QFileInfo::exists(offlineFlag)) {
            SettingsManager::instance()->addAccount(QStringLiteral("DebugPlayer"),
                                                    QStringLiteral("offline"), QString(), true);
            qWarning() << "[AndroidLaunch] 已按 offline_launch.flag 创建离线账户";
            return true;
        }
#endif
        NotificationManager::showInfo(this, tr("尚未登录账户，请先添加账户后再启动游戏"));
        // 没有账户就是来加账户的：直接进「添加角色」页，加好再回来启动
        openAddAccountPage();
        return false;
    }
    return true;
}

void MainWindow::onLaunchGameClicked()
{
    // Rust 版：直接启动当前激活实例；没有实例时回实例列表
    if (m_edition == GameEdition::Rust) {
        launchRustInstance();
        return;
    }

    // 基岩版模式：走基岩版统一启动入口（不要求 Java 账户）
    if (m_bedrockEdition) {
        launchBedrockGame();
        return;
    }

    if (m_currentInstancePath.isEmpty()) {
        showInstanceSelectPage();
        return;
    }

    // 普通启动：清掉上一次可能残留的大厅房间上下文，单机成就走存档监听
    if (m_gameAchievements)
        m_gameAchievements->setLobbyContext(0, QString());

    startInstanceLaunch(m_currentInstancePath);
}

void MainWindow::onLaunchGameClicked(const QString &instancePath)
{
    // 来自 InstanceSelectPage 的启动请求：使用指定的实例路径
    // 先更新当前实例，再复用统一启动入口
    if (!instancePath.isEmpty()) {
        updateCurrentInstance(instancePath);
    }
    onLaunchGameClicked();
}

void MainWindow::debugLaunchInstance(const QString &instancePath)
{
    if (instancePath.isEmpty()) {
        return;
    }
    updateCurrentInstance(instancePath);
    startInstanceLaunch(instancePath);
}

QString MainWindow::instanceDisplayName(const QString &instancePath)
{
    const QString name = QFileInfo(instancePath).fileName();
    return name.isEmpty() ? QObject::tr("游戏") : name;
}

QString MainWindow::instanceVersionOf(const QString &instancePath)
{
    // 与 applyInstanceContext 的版本解析规则一致：优先版本 JSON 里声明的
    // inheritsFrom / clientVersion / id，读不到就用目录名兜底
    const QString instanceName = QFileInfo(instancePath).fileName();
    QFile versionJsonFile(instancePath + "/" + instanceName + ".json");
    if (versionJsonFile.open(QIODevice::ReadOnly)) {
        const QJsonObject rootObj = QJsonDocument::fromJson(versionJsonFile.readAll()).object();
        for (const QString &key : { QStringLiteral("inheritsFrom"),
                                    QStringLiteral("clientVersion"),
                                    QStringLiteral("id") }) {
            const QString v = rootObj.value(key).toString();
            if (!v.isEmpty())
                return v;
        }
    }
    return instanceName;
}

QString MainWindow::instanceLoaderOf(const QString &instancePath)
{
    // 与 applyInstanceContext 的加载器检测规则一致：扫版本 JSON 的键值文本
    const QString instanceName = QFileInfo(instancePath).fileName();
    QFile versionJsonFile(instancePath + "/" + instanceName + ".json");
    if (versionJsonFile.open(QIODevice::ReadOnly)) {
        const QString text = QString::fromUtf8(versionJsonFile.readAll()).toLower();
        if (text.contains("neoforge")) return QStringLiteral("NeoForge");
        if (text.contains("quilt"))    return QStringLiteral("Quilt");
        if (text.contains("fabric"))   return QStringLiteral("Fabric");
        if (text.contains("forge"))    return QStringLiteral("Forge");
    }
    return QString();
}

bool MainWindow::startInstanceLaunch(const QString &instancePath, const QStringList &extraGameArgs)
{
    if (instancePath.isEmpty()) {
        showInstanceSelectPage();
        return false;
    }

    // 插件 Mixin：启动前钩子，可追加/修改游戏参数，也可以取消本次启动
    QStringList launchGameArgs = extraGameArgs;
    if (PluginMixinRuntime::instance()->hasHandlers(QStringLiteral("launch.before"))) {
        QVariantMap launchCtx;
        launchCtx.insert(QStringLiteral("instancePath"), instancePath);
        launchCtx.insert(QStringLiteral("extraGameArgs"), launchGameArgs);
        launchCtx = PluginMixinRuntime::instance()->call(QStringLiteral("launch.before"),
                                                         launchCtx);
        if (PluginMixinRuntime::isCancelled(launchCtx)) {
            const QString reason = PluginMixinRuntime::cancelReason(launchCtx);
            if (!reason.isEmpty())
                NotificationManager::showInfo(this,
                    tr("插件取消了本次启动：%1").arg(reason));
            return false;
        }
        launchGameArgs = PluginMixinRuntime::listFromVariant(
            launchCtx.value(QStringLiteral("extraGameArgs")));
    }

#ifdef Q_OS_ANDROID
    // 安卓：整页启动界面与触屏键位/悬浮图标都按单游戏设计，保持一次只启动一个
    if (GameLauncher::anySessionBusy()) {
        NotificationManager::showError(this, tr("游戏已经在运行或正在启动中"));
        return false;
    }
#else
    // 同一实例不允许并行开两个（存档/配置会互相踩）；不同实例桌面端可以多开
    if (GameLauncher::sessionForInstance(instancePath)) {
        NotificationManager::showError(this,
            tr("%1 已经在运行或正在启动中").arg(instanceDisplayName(instancePath)));
        return false;
    }
#endif

    if (!ensureLaunchPrerequisites())
        return false;

#if defined(Q_OS_ANDROID)
    // 安卓：起游戏前先释放首页的 3D 皮肤预览控件。
    // 它是个 QOpenGLWidget，游戏起来后在同一个进程里各自操作 GL 上下文，
    // 真机/模拟器上都出现过 QOpenGLContext::makeCurrent 里的空指针崩溃。
    if (m_homePage) {
        m_homePage->releaseSkinGlPreview();
        QCoreApplication::processEvents();
    }
#endif

    // 选会话对象：主单例空闲则复用（既有信号接线与行为保持不变），
    // 否则为并行启动新造一个会话对象，按实例路径接线
    GameLauncher *session = nullptr;
    const bool reusePrimary = m_gameLauncher
        && m_gameLauncher->status() != GameLauncher::Running
        && m_gameLauncher->status() != GameLauncher::Launching;
    if (reusePrimary) {
        session = m_gameLauncher;
    } else {
        session = GameLauncher::createSession();
        connectSessionSignals(session, instancePath);
    }

    // 该实例旧的已结束会话对象：直接回收，避免反复启动堆积
    if (GameLauncher *stale = m_launchSessions.value(instancePath, nullptr)) {
        if (stale != m_gameLauncher && stale != session
            && stale->status() != GameLauncher::Running
            && stale->status() != GameLauncher::Launching) {
            m_launchSessions.remove(instancePath);
            stale->deleteLater();
        }
    }
    m_launchSessions.insert(instancePath, session);

    // 重置该实例本次启动的会话状态（重试/备份/大厅待上报）
    m_launchSessionStates.insert(instancePath, LaunchSessionUiState());
    // 大厅/好友房间「一键加入」：房间号跟着这次启动走进会话状态
    if (LaunchSessionUiState *st = sessionState(instancePath); st && m_nextLaunchLobbyRoomId > 0) {
        st->pendingLobbyRoomId = m_nextLaunchLobbyRoomId;
        m_nextLaunchLobbyRoomId = 0;
    }
    // 启动详情页/成就日志跟随最新启动的会话
    m_focusedLaunchSession = instancePath;

    SettingsManager *settings = SettingsManager::instance();
    // 统计该实例的启动次数（概览页「启动次数」卡片展示）
    const QString launchCountKey = "instance/" + instancePath + "/launchCount";
    settings->setProperty(launchCountKey,
                          settings->getProperty(launchCountKey, 0).toInt() + 1);

    GameLauncher::LaunchConfig config;
    config.instancePath = instancePath;
    config.accountName = m_gameAccountName.isEmpty() ? "Player" : m_gameAccountName;
    config.javaPath = settings->getJavaPath();
    config.maxMemory = SettingsManager::DEFAULT_MAX_MEMORY_MB;
    config.minMemory = SettingsManager::DEFAULT_MIN_MEMORY_MB;
    if (!launchGameArgs.isEmpty())
        config.gameArgs = launchGameArgs;

    const QString instanceName = instanceDisplayName(instancePath);

#ifdef Q_OS_ANDROID
    // 安卓：不用底部任务卡形式，进入整页启动界面展示进度
    showGameLaunchPage();
    if (m_gameLaunchPage)
        m_gameLaunchPage->beginLaunch();
#else
    // 启动进度统一通过该实例自己的启动任务卡片显示，不创建下载任务
    if (m_taskBar) {
        m_taskBar->ensureLaunchCard(instancePath, instanceName);
        m_taskBar->showLaunchCard(instancePath, true);
        m_taskBar->updateLaunchCardStatus(instancePath, LaunchTaskCard::Idle);
        m_taskBar->updateLaunchCardProgress(instancePath, 0);
        m_taskBar->updateLaunchCardMessage(instancePath, tr("准备启动游戏..."));
    }
    if (m_taskListPage) {
        m_taskListPage->setLaunchTaskInfo(instanceName, LaunchTaskCard::Idle, 0);
    }
#endif

    // 首次启动: skipFileCompletion=true，跳过文件完整性检查与补全，
    // 若启动崩溃再自动重试时启用补全（见 onSessionGameCrashed）
    // 开了「启动前自动备份」时先等备份跑完再启动（备份失败也照常启动）
    launchWithAutoBackup(instancePath, [this, session, config, instancePath]() {
        if (!session->launchGame(config, true)) {
            const QString failMsg = session->errorMessage().isEmpty()
                ? tr("启动失败") : session->errorMessage();
            if (m_taskBar) {
                m_taskBar->updateLaunchCardStatus(instancePath, LaunchTaskCard::Failed);
                m_taskBar->updateLaunchCardMessage(instancePath, failMsg);
            }
            if (m_taskListPage) {
                m_taskListPage->setLaunchTaskInfo(instanceDisplayName(instancePath),
                    LaunchTaskCard::Failed, 0, failMsg);
            }
            if (!session->errorMessage().isEmpty()) {
                NotificationManager::showError(this, session->errorMessage());
            }
        }
    });
    return true;
}

void MainWindow::connectSessionSignals(GameLauncher *session, const QString &instancePath)
{
    // 并行启动会话的信号接线：捕获会话所属实例路径，路由到会话感知处理器。
    // 主单例的接线在 initGameLauncher 里（路径在信号触发时动态解析），不走这里
    connect(session, &GameLauncher::launchStatusChanged, this, [this, instancePath](GameLauncher::LaunchStatus status) {
        onSessionLaunchStatusChanged(instancePath, status);
    });
    connect(session, &GameLauncher::gameStarted, this, [this, instancePath]() {
        onSessionGameStarted(instancePath);
    });
    connect(session, &GameLauncher::gameStopped, this, [this, instancePath](int exitCode) {
        onSessionGameStopped(instancePath, exitCode);
    });
    connect(session, &GameLauncher::gameCrashed, this, [this, instancePath](const QString &error) {
        onSessionGameCrashed(instancePath, error);
    });
    connect(session, &GameLauncher::launchProgressChanged, this, [this, instancePath](int progress, const QString &message) {
        onSessionLaunchProgressChanged(instancePath, progress, message);
    });
    connect(session, &GameLauncher::launchDetailAdded, this, [this, instancePath](const QString &detail) {
        onSessionLaunchDetailAdded(instancePath, detail);
    });
    connect(session, &GameLauncher::errorReportGenerated, this, [this, instancePath](const QString &report) {
        onSessionErrorReportGenerated(instancePath, report);
    });
    connect(session, &GameLauncher::fileCompletionProgress, this, [this, instancePath](int completed, int total, const QString &currentFile) {
        onSessionFileCompletionProgress(instancePath, completed, total, currentFile);
    });
    connect(session, &GameLauncher::fileCompletionFinished, this, [this, instancePath](bool success) {
        onSessionFileCompletionFinished(instancePath, success);
    });
    connect(session, &GameLauncher::thirdPartyInjectWarning, this, [this](const QString &message) {
        NotificationManager::showInfo(this, message, 9000);
    });
}

void MainWindow::finishLaunchSession(const QString &instancePath)
{
    // 会话结束：移出会话表；主单例是长期复用的对象不销毁，
    // 并行会话对象此时游戏进程已退出，安全回收
    GameLauncher *session = m_launchSessions.take(instancePath);
    if (session && session != m_gameLauncher)
        session->deleteLater();
    m_launchSessionStates.remove(instancePath);
}

MainWindow::LaunchSessionUiState *MainWindow::sessionState(const QString &instancePath)
{
    if (instancePath.isEmpty())
        return nullptr;
    return &m_launchSessionStates[instancePath];
}

void MainWindow::launchGameWithExtraArgs(const QStringList &extraGameArgs)
{
    if (m_currentInstancePath.isEmpty()) {
        showInstanceSelectPage();
        return;
    }
    // 快捷启动（存档 / 服务器 / 大厅）走统一启动入口
    startInstanceLaunch(m_currentInstancePath, extraGameArgs);
}

void MainWindow::launchWithAutoBackup(const QString &instancePath, const std::function<void()> &launchAction)
{
    if (!launchAction)
        return;

    LaunchSessionUiState *state = sessionState(instancePath);
    if (!state)
        return;

    // 该实例上一轮自动备份还没结束（连点启动）：忽略新的请求
    if (state->backupPending)
        return;

    // 另一个实例的启动前备份还在跑：备份管理器一次只处理一份，请稍后再启动
    if (!m_backupPendingPath.isEmpty() && m_backupPendingPath != instancePath) {
        NotificationManager::showInfo(this, tr("另一个实例的启动前备份还在进行，请稍后再启动"));
        return;
    }

    // 没开自动备份：零延迟直接启动，不打断原来的启动节奏
    if (!WorldBackupManager::autoBackupEnabled()) {
        launchAction();
        return;
    }

    state->backupPending = true;
    state->launchAfterBackup = launchAction;
    m_backupPendingPath = instancePath;

    // 备份期间先把该实例的启动任务卡切成「启动中」，告诉玩家为什么还没进游戏
    const QString instanceName = instanceDisplayName(instancePath);
    if (m_taskBar) {
        m_taskBar->ensureLaunchCard(instancePath, instanceName);
        m_taskBar->showLaunchCard(instancePath, true);
        m_taskBar->updateLaunchCardStatus(instancePath, LaunchTaskCard::Launching);
        m_taskBar->updateLaunchCardProgress(instancePath, 0);
        m_taskBar->updateLaunchCardMessage(instancePath, tr("正在自动备份存档..."));
    }
    if (m_taskListPage) {
        m_taskListPage->setLaunchTaskInfo(instanceName, LaunchTaskCard::Launching, 0,
                                          tr("正在自动备份存档..."));
    }
    if (m_gameLaunchPage) {
        m_gameLaunchPage->appendLog(tr("正在自动备份存档..."));
        m_gameLaunchPage->setProgress(0, tr("正在自动备份存档..."));
    }

    WorldBackupManager::instance()->startAutoBackupBeforeLaunch(instancePath);
}

void MainWindow::onQuickLaunchSaveClicked(const QString &saveName)
{
    // 实例助手（当前实例）触发的快捷进存档
    onQuickLaunchSaveClickedFor(m_currentInstancePath, saveName);
}

void MainWindow::onQuickLaunchSaveClickedFor(const QString &instancePath, const QString &saveName)
{
    if (instancePath.isEmpty()) {
        showInstanceSelectPage();
        return;
    }
    // 使用 --quickPlaySingleplayer 直接进入指定存档（Minecraft 1.21+ 支持）
    // 旧版本会忽略此参数，游戏正常启动后由用户在菜单选择存档
    QStringList extraArgs;
    if (!saveName.isEmpty()) {
        extraArgs << "--quickPlaySingleplayer" << saveName;
    }
    startInstanceLaunch(instancePath, extraArgs);
}

void MainWindow::onQuickLaunchServerClicked(const QString &address, quint16 port)
{
    // 目标实例已经在跑时明确提示，避免「一键启动 / 一键加入」点了没反应；
    // 其他实例在运行不影响本次加入（多实例并行启动）
    if (GameLauncher::sessionForInstance(m_currentInstancePath)) {
        NotificationManager::showError(this,
            tr("%1 已经在运行了，先关掉它再加入服务器。").arg(instanceDisplayName(m_currentInstancePath)));
        return;
    }

    // 使用 --server 和 --port 启动游戏并自动连接到服务器
    QStringList extraArgs;
    extraArgs << "--server" << address << "--port" << QString::number(port);
    startInstanceLaunch(m_currentInstancePath, extraArgs);
}

void MainWindow::onQuickLaunchServerClickedFor(const QString &instancePath, const QString &address,
                                               quint16 port)
{
    // 实例助手「开服」页用：窗口可能属于非当前实例，按窗口所属实例启动
    if (instancePath.isEmpty()) {
        showInstanceSelectPage();
        return;
    }
    if (GameLauncher::sessionForInstance(instancePath)) {
        NotificationManager::showError(
            this, tr("%1 已经在运行了，先关掉它再加入服务器。").arg(instanceDisplayName(instancePath)));
        return;
    }

    QStringList extraArgs;
    extraArgs << "--server" << address << "--port" << QString::number(port);
    startInstanceLaunch(instancePath, extraArgs);
}

void MainWindow::onLobbyJoinRequested(const ForumLobbyRoom &room, const QString &address,
                                      quint16 port)
{
    if (m_gameLauncher->status() == GameLauncher::Running
        || m_gameLauncher->status() == GameLauncher::Launching) {
        NotificationManager::showError(this, tr("游戏已经在运行了，先关掉游戏再加入大厅房间。"));
        return;
    }

    if (m_currentInstancePath.isEmpty() && LobbyInstanceMatcher::scanInstances().isEmpty()) {
        NotificationManager::showError(this, tr("本机还没有安装任何实例，请先安装一个游戏实例。"));
        return;
    }

    // 房间要求：带「辅助」标签的模组不算门槛，资源包 / 光影包只做可选补装
    const LobbyInstanceMatcher::Requirement requirement = LobbyInstanceMatcher::requirementFor(
        room.gameVersion, room.loader, room.requiredMods(), room.auxMods, room.resourcePacks,
        room.shaderPacks);

    // 匹配器带扫描缓存：房间列表已经预热过，这里基本不读盘
    const LobbyInstanceMatcher::JoinPlan plan = LobbyInstanceMatcher::makePlan(requirement);

    QString instancePath = plan.best.instance.path;
    int failedFetches = 0;

    // 什么都不缺时一步进房；缺实例或缺内容才弹准备对话框
    if (!plan.found || plan.best.hasAnythingToFetch()) {
        LobbyJoinPrepDialog dlg(this);
        dlg.setPlan(plan, room.title, room.joinTarget(), room.description);
        const int result = dlg.exec();
        if (result == LobbyJoinPrepDialog::kResultInstall) {
            openLobbyInstallFlow(room.gameVersion, room.loader);
            return;
        }
        if (result != QDialog::Accepted)
            return;
        instancePath = dlg.selectedInstancePath();
        failedFetches = dlg.failedCount();
        if (instancePath.isEmpty())
            return;
    }

    if (instancePath.isEmpty()) {
        NotificationManager::showError(
            this, plan.installHint.trimmed().isEmpty()
                      ? tr("没有找到合适的实例，装一个对应版本后再加入大厅房间。")
                      : plan.installHint);
        return;
    }

    if (instancePath != m_currentInstancePath) {
        // 切到匹配的实例（同时刷新顶栏、AI 页等上下文）
        updateCurrentInstance(instancePath);
    }

    // 刚才可能刚补装过模组 / 资源包，让匹配器的实例缓存重扫一遍
    LobbyInstanceMatcher::invalidateCache();

    QString tip = tr("正在用实例「%1」加入联机房间").arg(QDir(instancePath).dirName());
    if (failedFetches > 0)
        tip += tr("（还有 %1 个文件没装上，进房后可能和房主不完全一样）").arg(failedFetches);
    NotificationManager::showSuccess(this, tip);

    // 记下这次进的是哪个大厅房间：游戏真正跑起来（onSessionGameStarted）才开始上报「正在游玩」；
    // 房间号由统一启动入口 startInstanceLaunch 消费进对应会话的状态
    m_nextLaunchLobbyRoomId = room.id > 0 ? room.id : 0;
    if (m_gameAchievements)
    {
        // 分享链接进来的房间可能没有 id，用标题 + 地址生成一个稳定的房间标识
        int achievementRoomId = room.id;
        if (achievementRoomId <= 0)
        {
            achievementRoomId =
                static_cast<int>(qHash(room.title + QLatin1Char('|') + address) & 0x7fffffff) | 1;
        }
        m_gameAchievements->setLobbyContext(achievementRoomId, room.title);
    }
    onQuickLaunchServerClicked(address, port);
}

void MainWindow::openLobbyInstallFlow(const QString &gameVersion, const QString &loader)
{
    const QString version = gameVersion.trimmed();
    if (version.isEmpty()) {
        NotificationManager::showInfo(
            this, tr("这个房间没限定版本，先在「资源 > 安装新实例」里装一个实例再回来加入。"));
        ensurePageInitialized(PageIndex::InstallInstancePage);
        setSideBarVisible(true);
        m_topBar->setTitle(tr("资源>安装新实例"));
        animatedSwitchToPage(PageIndex::InstallInstancePage);
        return;
    }

    // 直接进这个版本的详情页：选加载器、点安装，装好回大厅再点一次「一键加入」
    m_currentVersionId = version;
    onVersionSelected(version, QStringLiteral("release"));
    NotificationManager::showInfo(
        this, tr("先装好 %1%2 的实例，再回大厅点「一键加入」就会自动进房。")
                  .arg(version, loader.trimmed().isEmpty() ? QString() 
                                                           : QStringLiteral(" + ") + loader));
}

void MainWindow::handleExternalJoinUrl(const QString &url)
{
    // blockbox://oauth/callback?code=…&state=… ：拾木空间账号绑定的浏览器回调
    if (url.startsWith(QStringLiteral("blockbox://oauth/"), Qt::CaseInsensitive))
    {
        handleShimuOAuthCallback(url);
        return;
    }

    // blockbox://login/… 、blockbox://app/…：只是把软件从浏览器 / 微信那边叫回前台。
    // 第三方登录本身靠设备码轮询收尾，这里不用再做别的（窗口已经由调用方拉到前面）。
    // 这类地址不是联机链接，别往下走解析、弹「链接无效」。
    if (url.startsWith(QStringLiteral("blockbox://login"), Qt::CaseInsensitive)
        || url.startsWith(QStringLiteral("blockbox://app"), Qt::CaseInsensitive))
        return;

    LobbyShareLink::LinkTarget target;
    QString error;
    if (!LobbyShareLink::parseLink(url, &target, &error))
    {
        NotificationManager::showError(this, error);
        return;
    }

    // 老式链接：房间信息就压缩在链接里，直接走加入流程
    if (target.legacy)
    {
        onFriendRoomJoinRequested(target.room);
        return;
    }

    // 新式短链接：链接里只有房间号，房间信息得回论坛取；
    // 房主结束联机后服务端已经把它删掉了，这时提示「联机可能已经结束」
    NotificationManager::showInfo(this, tr("正在打开联机分享链接…"));
    ForumLobbyService::instance()->fetchShare(
        target.token,
        [this](const ForumLobbyRoom &room) { onFriendRoomJoinRequested(room); },
        [this](const QString &message, int status) {
            if (status == 404)
            {
                AppMessageBox::information(
                    this, tr("联机可能已经结束"),
                    tr("这个分享链接对应的房间已经不在了：房主可能已经结束联机，"
                       "或者这条链接放太久失效了。\n请让房主重新创建一条分享链接。"));
                return;
            }
            NotificationManager::showError(this, message);
        });
}

void MainWindow::handleExternalQuickLaunchFile(const QString &filePath)
{
    showFromTray();

    QuickLaunchManager::Target target;
    QString error;
    if (!QuickLaunchManager::parseQuickLaunchFile(filePath, &target, &error))
    {
        // .blockbox 同时也是整合包的导出格式：内容不是快捷启动载荷时按整合包导入，
        // 让双击整合包也能直接进导入页，而不是只弹一句「不是有效文件」
        bool isZip = false;
        QFile probe(filePath);
        if (probe.open(QIODevice::ReadOnly))
        {
            isZip = probe.read(2) == QByteArrayLiteral("PK");
            probe.close();
        }
        if (isZip)
        {
            showModpackImportPage();
            if (m_modpackImportPage)
                m_modpackImportPage->loadModpackFile(filePath);
            return;
        }
        NotificationManager::showError(this, error);
        return;
    }

    launchValidatedQuickLaunchTarget(target);
}

void MainWindow::handleExternalQuickLaunchPayload(const QString &payloadJson)
{
    showFromTray();

    // 冷启动 pending 与热启动 onNewIntent 极端情况下会先后送来同一份载荷：
    // 10 秒内的重复载荷只处理一次，避免游戏被拉起两次
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (payloadJson == m_lastQuickLaunchPayload && now - m_lastQuickLaunchPayloadMs < 10000)
        return;
    m_lastQuickLaunchPayload = payloadJson;
    m_lastQuickLaunchPayloadMs = now;

    QuickLaunchManager::Target target;
    QString error;
    if (!QuickLaunchManager::parseQuickLaunchPayload(payloadJson, &target, &error))
    {
        NotificationManager::showError(this, error);
        return;
    }

    launchValidatedQuickLaunchTarget(target);
}

void MainWindow::launchValidatedQuickLaunchTarget(const QuickLaunchManager::Target &target)
{
    if (target.edition == QuickLaunchManager::Edition::Rust)
    {
        launchValidatedRustQuickLaunchTarget(target);
        return;
    }

    if (!QDir(target.instancePath).exists())
    {
        NotificationManager::showError(
            this, tr("快捷启动指向的实例不存在：%1")
                      .arg(QDir::toNativeSeparators(target.instancePath)));
        return;
    }

    // 存档可能已经被删掉或改名：先确认还在，再启动游戏，避免进游戏后空等
    if (target.kind == QuickLaunchManager::Kind::Save)
    {
        const QString savePath = target.instancePath + QStringLiteral("/saves/") + target.saveName;
        if (!QDir(savePath).exists())
        {
            NotificationManager::showError(
                this, tr("存档「%1」已经不在了，可能被删除或改名了。").arg(target.saveName));
            return;
        }
    }

    if (target.instancePath != m_currentInstancePath)
    {
        updateCurrentInstance(target.instancePath);
        // 换实例带有页面过渡动画：稍等一下再启动，避免启动卡片和切页动画互相抢焦点
        QTimer::singleShot(150, this, [this, target]() {
            launchQuickLaunchTarget(target.instancePath, target);
        });
        return;
    }

    launchQuickLaunchTarget(target.instancePath, target);
}

void MainWindow::launchValidatedRustQuickLaunchTarget(const QuickLaunchManager::Target &target)
{
#ifdef Q_OS_ANDROID
    Q_UNUSED(target);
    // 手机端 Rust 版的「实例」在内置启动器里：快捷方式只负责把它拉起来
    QString error;
    if (!HorizonAndroidAppService::instance()->launch(&error))
        NotificationManager::showError(this, error);
    return;
#else
    const QString instanceId = target.instanceId.isEmpty()
        ? QFileInfo(QDir::fromNativeSeparators(target.instancePath)).fileName()
        : target.instanceId;
    HorizonInstanceManager *manager = HorizonInstanceManager::instance();
    if (instanceId.isEmpty() || !manager->contains(instanceId)
        || !QDir(target.instancePath).exists())
    {
        NotificationManager::showError(
            this, tr("快捷启动指向的 Rust 版实例不存在：%1")
                      .arg(QDir::toNativeSeparators(target.instancePath)));
        return;
    }

    // 和 Java 版一样：目标存档可能已经被删掉或改名，先确认还在再启动
    if (target.kind == QuickLaunchManager::Kind::Save)
    {
        const QString savePath = HorizonPaths::savesDir(instanceId) + QLatin1Char('/')
                                 + target.saveName;
        if (!QDir(savePath).exists())
        {
            NotificationManager::showError(
                this, tr("存档「%1」已经不在了，可能被删除或改名了。").arg(target.saveName));
            return;
        }
    }

    if (m_edition != GameEdition::Rust)
        switchEdition(GameEdition::Rust);
    ensureRustEditionPage();
    manager->setActiveInstanceId(instanceId);
    if (m_rustEditionPage)
        m_rustEditionPage->setActiveInstance(instanceId);
    refreshRustTopBar();

    QString saveName;
    QString serverAddress;
    if (target.kind == QuickLaunchManager::Kind::Save)
    {
        saveName = target.saveName;
    }
    else if (target.kind == QuickLaunchManager::Kind::Server)
    {
        serverAddress = target.serverAddress.trimmed();
        if (target.serverPort != 25565)
            serverAddress += QStringLiteral(":%1").arg(target.serverPort);
    }

    if (m_rustEditionPage)
        m_rustEditionPage->launchInstance(instanceId, saveName, serverAddress);
#endif
}

void MainWindow::launchQuickLaunchTarget(const QString &instancePath,
                                         const QuickLaunchManager::Target &target)
{
    switch (target.kind)
    {
    case QuickLaunchManager::Kind::Save:
        // 与存档卡片上的「快捷启动」一致：启动游戏并直接进入该存档
        onQuickLaunchSaveClickedFor(instancePath, target.saveName);
        break;
    case QuickLaunchManager::Kind::Server:
        // 与服务器卡片上的「快捷启动并连接」一致：启动游戏并自动进服
        onQuickLaunchServerClickedFor(instancePath, target.serverAddress, target.serverPort);
        break;
    case QuickLaunchManager::Kind::Instance:
    default:
        startInstanceLaunch(instancePath);
        break;
    }
}

void MainWindow::onFriendRoomJoinRequested(const ForumLobbyRoom &room)
{
    if (!room.isOnline())
    {
        // 加入房间只走左下角通知，不弹窗挡住详情页
        NotificationManager::showInfo(this, tr("这个好友的房间已经下架，首页好友列表稍后会自动刷新。"));
        return;
    }

    if (m_friendRoomJoinPending)
    {
        NotificationManager::showInfo(this, tr("正在加入好友的联机房间，请稍候…"));
        return;
    }

    if (m_gameLauncher->status() == GameLauncher::Running
        || m_gameLauncher->status() == GameLauncher::Launching)
    {
        NotificationManager::showError(this, tr("游戏已经在运行了，先关掉游戏再加入好友的房间。"));
        return;
    }

    if (m_currentInstancePath.isEmpty() && LobbyInstanceMatcher::scanInstances().isEmpty())
    {
        NotificationManager::showError(this, tr("本机还没有安装任何实例，请先安装一个游戏实例。"));
        return;
    }

    // 名字依次兜底：好友昵称 → 房间名（分享链接进来的房间没有 host 信息）→ 「好友」
    QString friendName = room.host.displayName.trimmed();
    if (friendName.isEmpty())
        friendName = room.title.trimmed();
    if (friendName.isEmpty())
        friendName = tr("好友");

    if (room.isTerracotta())
    {
        const QString code = room.inviteCode.trimmed();
        if (code.isEmpty())
        {
            NotificationManager::showError(
                this, tr("这个房间没有可用的邀请码，请让房主重新发布。"));
            return;
        }

        TerracottaClient *terracotta = TerracottaClient::instance();
        // 只在真的要点「一起玩」时才拉起联机核心；首次使用时补上状态回调
        connect(terracotta, &TerracottaClient::stateChanged, this,
                &MainWindow::onFriendRoomJoinStateChanged, Qt::UniqueConnection);
        if (terracotta->installedVersion().isEmpty())
        {
            NotificationManager::showError(
                this, tr("这是陶瓦联机的房间，需要先在实例助手的联机页安装陶瓦联机核心。"));
            openInstanceAssistant();
            return;
        }
        if (terracotta->isInRoom())
        {
            NotificationManager::showInfo(
                this, tr("你已经在陶瓦联机的房间里了，先离开当前房间再加入好友的房间。"));
            return;
        }
        if (terracotta->state() == TerracottaClient::State::Exception
            || terracotta->state() == TerracottaClient::State::Fatal)
        {
            NotificationManager::showInfo(
                this, tr("联机核心状态异常，先到实例助手的联机页点一次「重试」再来加入。"));
            openInstanceAssistant();
            return;
        }

        m_friendRoomJoinPending = true;
        m_friendRoomJoinWaitingCore = false;
        m_friendRoomJoinCode = code;
        m_friendRoomJoinRoom = room;
        ForumLobbyService::instance()->recordJoin(room.id, nullptr, nullptr);

        QString playerName = ForumAccountService::instance()->playerName();
        if (playerName.isEmpty())
            playerName = tr("BlockBox 玩家");

        if (terracotta->state() == TerracottaClient::State::Waiting)
        {
            if (!terracotta->joinRoom(code, playerName))
            {
                m_friendRoomJoinPending = false;
                NotificationManager::showError(this, tr("无法加入好友的房间，请稍后再试。"));
                return;
            }
            NotificationManager::showInfo(
                this, tr("正在连接好友「%1」的联机房间…").arg(friendName));
        }
        else
        {
            m_friendRoomJoinWaitingCore = true;
            terracotta->start();
            NotificationManager::showInfo(
                this, tr("正在启动联机核心，连上后会自动进入好友的房间…"));
        }
        return;
    }

    // 红石 / frp / 直连：地址本身就能启动游戏
    QString host;
    quint16 port = 0;
    if (!parseLobbyAddress(room.address, &host, &port))
    {
        NotificationManager::showError(
            this, tr("这个房间没有可用的连接地址，请让房主重新发布。"));
        return;
    }

    ForumLobbyService::instance()->recordJoin(room.id, nullptr, nullptr);
    onLobbyJoinRequested(room, host, port);
}

void MainWindow::onFriendRoomJoinStateChanged()
{
    if (!m_friendRoomJoinPending)
        return;

    TerracottaClient *terracotta = TerracottaClient::instance();
    const auto state = terracotta->state();

    if (state == TerracottaClient::State::Exception
        || state == TerracottaClient::State::Fatal)
    {
        m_friendRoomJoinPending = false;
        m_friendRoomJoinWaitingCore = false;
        const QString detail = terracotta->errorMessage().trimmed().isEmpty()
                                   ? tr("请稍后再试。")
                                   : terracotta->errorMessage();
        NotificationManager::showError(this, tr("连不上好友的房间：%1").arg(detail));
        return;
    }

    if (m_friendRoomJoinWaitingCore && state == TerracottaClient::State::Waiting)
    {
        m_friendRoomJoinWaitingCore = false;
        QString playerName = ForumAccountService::instance()->playerName();
        if (playerName.isEmpty())
            playerName = tr("BlockBox 玩家");

        if (!terracotta->joinRoom(m_friendRoomJoinCode, playerName))
        {
            m_friendRoomJoinPending = false;
            NotificationManager::showError(this, tr("无法加入好友的房间，请稍后再试。"));
            return;
        }
        NotificationManager::showInfo(this, tr("正在连接好友的联机房间…"));
        return;
    }

    if (state != TerracottaClient::State::GuestOk)
        return;

    QString host;
    quint16 port = 0;
    if (!parseLobbyAddress(terracotta->serverUrl(), &host, &port))
    {
        m_friendRoomJoinPending = false;
        NotificationManager::showError(this, tr("联机核心没有返回可用的服务器地址。"));
        return;
    }

    const ForumLobbyRoom room = m_friendRoomJoinRoom;
    m_friendRoomJoinPending = false;
    m_friendRoomJoinWaitingCore = false;
    onLobbyJoinRequested(room, host, port);
}

void MainWindow::onSaveSettingsOpened()
{
    // 进入存档设置子页面：复用 TopBar 的返回按钮与标题
    m_topBar->setTitle(tr("实例管理>存档设置"));

    // 断开所有 backClicked 信号连接
    disconnect(m_topBar, &TopBar::backClicked, this, nullptr);

    connect(m_topBar, &TopBar::backClicked, this, [this]() {
        // 返回存档列表
        if (m_instanceManagePage)
            m_instanceManagePage->setCurrentTab(5);
        m_topBar->setTitle(tr("实例管理>存档"));
        // 恢复主流程返回行为
        disconnect(m_topBar, &TopBar::backClicked, this, nullptr);
        connect(m_topBar, &TopBar::backClicked, this, &MainWindow::onBackToMain);
    });
}

void MainWindow::onSaveMapOpened()
{
    // 进入存档地表地图子页面：复用 TopBar 的返回按钮与标题
    m_topBar->setTitle(tr("实例管理>存档地图"));

    // 断开所有 backClicked 信号连接
    disconnect(m_topBar, &TopBar::backClicked, this, nullptr);

    connect(m_topBar, &TopBar::backClicked, this, [this]() {
        // 返回存档列表
        if (m_instanceManagePage)
            m_instanceManagePage->setCurrentTab(5);
        m_topBar->setTitle(tr("实例管理>存档"));
        // 恢复主流程返回行为
        disconnect(m_topBar, &TopBar::backClicked, this, nullptr);
        connect(m_topBar, &TopBar::backClicked, this, &MainWindow::onBackToMain);
    });
}

void MainWindow::onShaderSettingsOpened()
{
    // 进入光影设置子页面：复用 TopBar 的返回按钮与标题
    m_topBar->setTitle(tr("实例管理>光影设置"));

    // 断开所有 backClicked 信号连接
    disconnect(m_topBar, &TopBar::backClicked, this, nullptr);

    connect(m_topBar, &TopBar::backClicked, this, [this]() {
        // 返回光影包列表
        if (m_instanceManagePage)
            m_instanceManagePage->setCurrentTab(12);
        m_topBar->setTitle(tr("实例管理>光影包"));
        // 恢复主流程返回行为
        disconnect(m_topBar, &TopBar::backClicked, this, nullptr);
        connect(m_topBar, &TopBar::backClicked, this, &MainWindow::onBackToMain);
    });
}

void MainWindow::onProjectionEditOpened()
{
    // 进入投影编辑子页面：复用 TopBar 的返回按钮与标题
    m_topBar->setTitle(tr("实例管理>投影编辑"));

    // 断开所有 backClicked 信号连接
    disconnect(m_topBar, &TopBar::backClicked, this, nullptr);

    connect(m_topBar, &TopBar::backClicked, this, [this]() {
        // 返回投影列表
        if (m_instanceManagePage)
            m_instanceManagePage->setCurrentTab(7);
        m_topBar->setTitle(tr("实例管理>蓝图"));
        // 恢复主流程返回行为
        disconnect(m_topBar, &TopBar::backClicked, this, nullptr);
        connect(m_topBar, &TopBar::backClicked, this, &MainWindow::onBackToMain);
    });
}

void MainWindow::onModifyVersionSelected(const QString &versionId, const QString &versionType,
                                         const QString &instancePath, const QString &instanceName)
{
    ensurePageInitialized(PageIndex::LoaderDetailPage);

    setSideBarVisible(false);
    m_currentVersionId = versionId;
    m_currentVersionType = versionType;
    m_topBar->setTitle(tr("资源>修改实例%1版本详情").arg(versionId));

    disconnect(m_topBar, &TopBar::backClicked, this, nullptr);
    connect(m_topBar, &TopBar::backClicked, this, &MainWindow::onBackToInstallPage);

    if (m_loaderDetailPage) {
        m_loaderDetailPage->exitModifyMode();
        m_loaderDetailPage->setVersionInfo(versionId);
        m_loaderDetailPage->setVersionType(versionType);
        m_loaderDetailPage->enterModifyMode(instancePath, instanceName,
                                             m_currentInstanceVersion, m_currentInstanceLoader);
    }

    animatedSwitchToPage(PageIndex::LoaderDetailPage);
}

void MainWindow::onInstanceModified(const QString &instancePath)
{
    if (instancePath.isEmpty())
        return;
    // 修改前的版本：LoaderDetailPage 进入修改模式时记录的版本（此处尚未退出修改模式）
    const QString oldVersion = m_loaderDetailPage && m_loaderDetailPage->modifyMode()
        ? m_loaderDetailPage->modifyOldVersion() : m_currentInstanceVersion;

    updateCurrentInstance(instancePath);
    const QString newVersion = m_currentInstanceVersion;
    NotificationManager::showSuccess(this, tr("实例修改成功！"));

    if (m_installInstancePage) {
        m_installInstancePage->exitModifyMode();
    }
    if (m_loaderDetailPage) {
        m_loaderDetailPage->exitModifyMode();
    }

    // 返回实例选择页，刷新实例列表
    ensurePageInitialized(PageIndex::InstanceSelectPage);
    if (m_instanceSelectPage) {
        m_instanceSelectPage->loadInstances();
        m_instanceSelectPage->updateInstanceList();
    }
    setSideBarVisible(true);
    m_topBar->setInstanceSelectTitle();
    disconnect(m_topBar, &TopBar::backClicked, this, nullptr);
    connect(m_topBar, &TopBar::backClicked, this, &MainWindow::onBackToMain);
    animatedSwitchToPage(PageIndex::InstanceSelectPage);

    // 版本有变化：自动把模组 / 资源包 / 光影包同步到新版本
    if (!newVersion.isEmpty() && (oldVersion.isEmpty() || oldVersion != newVersion))
        startResourceVersionSync(instancePath, oldVersion, newVersion);
}

void MainWindow::startResourceVersionSync(const QString &instancePath,
                                          const QString &oldVersion, const QString &newVersion)
{
    if (!m_resourceVersionSyncer)
    {
        m_resourceVersionSyncer = new ResourceVersionSyncer(this);
        connect(m_resourceVersionSyncer, &ResourceVersionSyncer::finished,
                this, &MainWindow::onResourceSyncFinished);
        connect(m_resourceVersionSyncer, &ResourceVersionSyncer::checkFailed,
                this, &MainWindow::onResourceSyncCheckFailed);
    }
    if (m_resourceVersionSyncer->isRunning())
        return;

    m_syncOldVersion = oldVersion;
    m_syncNewVersion = newVersion;
    NotificationManager::showInfo(this,
        tr("正在自动同步模组、资源包与光影包到 %1，完成后会提示处理结果").arg(newVersion));
    m_resourceVersionSyncer->start(instancePath, oldVersion, newVersion);
}

void MainWindow::onResourceSyncFinished(const QList<ResourceSyncItem> &converted,
                                        const QList<ResourceSyncItem> &pending)
{
    if (!converted.isEmpty())
    {
        NotificationManager::showSuccess(this,
            tr("已把 %1 个资源的版本同步到 %2").arg(converted.size()).arg(m_syncNewVersion));
    }
    if (!pending.isEmpty())
        showResourceSyncPendingDialog(pending);
}

void MainWindow::onResourceSyncCheckFailed(const QString &error)
{
    NotificationManager::showError(this,
        tr("检查资源版本失败，所有资源保持原样：%1").arg(error));
}

void MainWindow::showResourceSyncPendingDialog(const QList<ResourceSyncItem> &pending)
{
    if (pending.isEmpty())
        return;

    // 弹窗正文只点名前几个资源，完整清单交给悬浮窗展示
    QStringList names;
    for (const ResourceSyncItem &item : pending)
        names << item.displayName;
    constexpr int kPreviewCount = 6;
    QString preview = names.mid(0, kPreviewCount).join(QStringLiteral("、"));
    if (names.size() > kPreviewCount)
        preview += tr(" 等 %1 个资源").arg(names.size());

    AppMessageBox box(this);
    box.setWindowTitle(tr("部分资源未适配新版本"));
    box.setText(tr("以下 %1 个资源在资源站上没有支持 %2 的版本：")
                    .arg(pending.size()).arg(m_syncNewVersion));
    box.setInformativeText(preview);
    QPushButton *deleteBtn = box.addButton(tr("删除这些资源"), AppMessageBox::DestructiveRole);
    QPushButton *keepBtn = box.addButton(tr("保留"), AppMessageBox::AcceptRole);
    QPushButton *aiBtn = box.addButton(tr("让 AI 找替代"), AppMessageBox::ActionRole);
    QPushButton *listBtn = box.addButton(tr("悬浮窗查看清单"), AppMessageBox::ActionRole);
    box.setDefaultButton(keepBtn);
    box.exec();

    if (box.clickedButton() == deleteBtn)
    {
        // 删除属不可逆操作，与本地资源页一致再做一次确认
        if (AppMessageBox::question(this, tr("批量删除"),
                tr("确定要删除这 %1 个未适配新版本的资源吗？此操作不可撤销。")
                    .arg(pending.size()),
                AppMessageBox::Yes | AppMessageBox::No, AppMessageBox::No) == AppMessageBox::Yes)
        {
            for (const ResourceSyncItem &item : pending)
                QFile::remove(item.filePath);
            NotificationManager::showInfo(this,
                tr("已删除 %1 个未适配新版本的资源").arg(pending.size()));
        }
        else
        {
            // 用户临时反悔：别丢掉清单，转到悬浮窗继续处理
            showResourceSyncListWindow(pending);
        }
    }
    else if (box.clickedButton() == aiBtn)
    {
        openAiFindReplacement(pending);
    }
    else if (box.clickedButton() == listBtn)
    {
        showResourceSyncListWindow(pending);
    }
    // 保留 / 关闭：什么都不动
}

void MainWindow::showResourceSyncListWindow(const QList<ResourceSyncItem> &items)
{
    if (items.isEmpty())
        return;
    if (!m_resourceSyncListWindow)
    {
        m_resourceSyncListWindow = new ResourceSyncListWindow(this);
        connect(m_resourceSyncListWindow, &ResourceSyncListWindow::findReplacementRequested,
                this, [this](const QList<ResourceSyncItem> &items)
        {
            openAiFindReplacement(items);
        });
    }
    m_resourceSyncListWindow->setItems(items, m_syncNewVersion);
    m_resourceSyncListWindow->show();
    m_resourceSyncListWindow->raise();
    m_resourceSyncListWindow->activateWindow();
}

void MainWindow::openAiFindReplacement(const QList<ResourceSyncItem> &items)
{
    if (items.isEmpty())
        return;
    ensurePageInitialized(PageIndex::AiChatPage);

    // 每个未适配资源一条引用，AI 能看到文件本身与它原来支持的版本
    QList<ResourceReference> refs;
    for (const ResourceSyncItem &item : items)
    {
        ResourceReference ref;
        ref.category = ContentTypeConfig::getConfig(item.type).displayName;
        ref.name = item.displayName;
        ref.path = item.filePath;
        ref.size = QFileInfo(item.filePath).size();
        QStringList gv = item.gameVersions;
        if (gv.size() > 6)
        {
            gv = gv.mid(0, 6);
            gv << QStringLiteral("...");
        }
        ref.extra = tr("当前版本: %1；支持的游戏版本: %2")
            .arg(item.installedVersion.isEmpty() ? tr("未知") : item.installedVersion,
                 gv.isEmpty() ? tr("未知") : gv.join(QStringLiteral(", ")));
        refs.append(ref);
    }

    const QString prompt = tr(
        "我的实例刚从 %1 升级到 %2，附上的 %3 个资源都没有支持 %2 的版本。"
        "请逐个了解它们的用途，推荐功能相近、支持 %2 的替代资源（给出来源），"
        "我确认后再帮我下载替换。")
        .arg(m_syncOldVersion.isEmpty() ? tr("旧版本") : m_syncOldVersion,
             m_syncNewVersion, QString::number(items.size()));

    setSideBarVisible(false);
    m_topBar->setTitle(tr("AI 助手"));
    disconnect(m_topBar, &TopBar::backClicked, this, nullptr);
    connect(m_topBar, &TopBar::backClicked, this, &MainWindow::onBackToMain);
    if (m_aiChatPage)
        m_aiChatPage->addExternalPrompt(refs, prompt);
    m_pageAnimator->animateToIndex(static_cast<int>(PageIndex::AiChatPage));
}

void MainWindow::onVersionSelected(const QString &versionId, const QString &versionType)
{
    // 纭?繚椤甸潰宸插垵濮嬪寲
    ensurePageInitialized(PageIndex::LoaderDetailPage);
    
    setSideBarVisible(false);
    m_currentVersionId = versionId;
    m_currentVersionType = versionType;
    m_topBar->setTitle(tr("资源>安装新实例%1版本详情").arg(versionId));
    
    // 断开所有backClicked信号连接
    disconnect(m_topBar, &TopBar::backClicked, this, nullptr);
    
    connect(m_topBar, &TopBar::backClicked, this, &MainWindow::onBackToInstallPage);
    
    if (m_loaderDetailPage) {
        m_loaderDetailPage->setVersionInfo(versionId);
        m_loaderDetailPage->setVersionType(versionType);
    }
    
    animatedSwitchToPage(PageIndex::LoaderDetailPage);
}

void MainWindow::onBackToInstallPage()
{
    qDebug() << "[MainWindow]" << "返回安装页面";
    
    ensurePageInitialized(PageIndex::InstallInstancePage);
    
    // 从版本详情页返回时补回子导航：该页可由"资源>安装新实例"进入，
    // 也可由"实例管理>修改"进入，按当前是否为修改模式恢复对应分组
    if (m_loaderDetailPage && m_loaderDetailPage->modifyMode())
        restoreSideBarWithSubNav(4, 2);
    else
        restoreSideBarWithSubNav(1, 0);
    m_topBar->setResourcesTitle();
    animatedSwitchToPage(PageIndex::InstallInstancePage);
    
    // 重置返回按钮到主页面，避免再次点击时仍在同一页
    disconnect(m_topBar, &TopBar::backClicked, this, nullptr);
    connect(m_topBar, &TopBar::backClicked, this, &MainWindow::onBackToMain);
}

void MainWindow::onViewAllVersions(const QString &loaderName, const QString &minecraftVersion)
{
    // 纭?繚椤甸潰宸插垵濮嬪寲
    ensurePageInitialized(PageIndex::ForgeVersionListPage);
    
    setSideBarVisible(false);
    QString prefix = (m_loaderDetailPage && m_loaderDetailPage->modifyMode())
                         ? tr("修改实例") : tr("安装新实例");
    m_topBar->setTitle(tr("资源>%1%2版本详情>%3版本详情").arg(prefix).arg(minecraftVersion, loaderName));
    
    // 断开所有backClicked信号连接
    disconnect(m_topBar, &TopBar::backClicked, this, nullptr);
    
    connect(m_topBar, &TopBar::backClicked, this, &MainWindow::onBackToLoaderDetail);
    
    if (m_forgeVersionListPage) {
        m_forgeVersionListPage->setLoaderName(loaderName);
        m_forgeVersionListPage->setMinecraftVersion(minecraftVersion);
    }

    animatedSwitchToPage(PageIndex::ForgeVersionListPage);
}

void MainWindow::onBackToLoaderDetail()
{
    qDebug() << "[MainWindow]" << "返回加载器详情页";
    
    // 纭?繚椤甸潰宸插垵濮嬪寲
    ensurePageInitialized(PageIndex::LoaderDetailPage);
    
    // Hide sidebar
    setSideBarVisible(false);
    
    // Restore breadcrumb using stored version info
    QString prefix = (m_loaderDetailPage && m_loaderDetailPage->modifyMode())
                         ? tr("修改实例") : tr("安装新实例");
    m_topBar->setTitle(tr("资源>%1%2版本详情").arg(prefix).arg(m_currentVersionId));
    
    // 断开所有backClicked信号连接
    disconnect(m_topBar, &TopBar::backClicked, this, nullptr);
    
    // Connect top bar back signal to return to install page
    connect(m_topBar, &TopBar::backClicked, this, &MainWindow::onBackToInstallPage);
    
    // Show loader detail page
    animatedSwitchToPage(PageIndex::LoaderDetailPage);
}

void MainWindow::onForgeVersionSelected(const QString &loaderName, const QString & /* mcVersion */, const QString &forgeVersion)
{
    // 纭?繚椤甸潰宸插垵濮嬪寲
    ensurePageInitialized(PageIndex::LoaderDetailPage);
    
    if (m_loaderDetailPage) {
        m_loaderDetailPage->addSelectedLoader(loaderName, forgeVersion);
    }
    
    onBackToLoaderDetail();
}

void MainWindow::onShowTaskListPageRequested()
{
    showTaskListPage();
}

void MainWindow::onTaskListPageBack()
{
    onBackToMain();
}

void MainWindow::onTaskDetailRequested(const QString &taskId)
{
    showTaskDetailPage(taskId);
}

void MainWindow::onTaskDetailPageBack()
{
    showTaskListPage();
}

void MainWindow::onTaskCancelled(const QString &taskId)
{
    Q_UNUSED(taskId);
    showTaskListPage();
}

void MainWindow::onModDownloadRequested(const ModInfo &modInfo, const ModVersionFile &versionFile)
{
    QString instancePath = m_currentInstancePath;
    if (instancePath.isEmpty()) {
        NotificationManager::showError(this, tr("请先选择一个实例"));
        return;
    }

    QString fileName = versionFile.fileName;
    if (fileName.isEmpty()) {
        QUrl url(versionFile.downloadUrl);
        fileName = url.fileName();
        if (fileName.isEmpty() || fileName.contains('?')) {
            QString safeName = modInfo.name;
            safeName.replace(QRegularExpression("[\\\\/:*?\"<>|]"), "_");
            QString ver = versionFile.version.isEmpty() ? modInfo.latestVersion : versionFile.version;
            if (!ver.isEmpty())
                safeName += "-" + ver;
            fileName = safeName + ".jar";
        }
    }

    QString destDir = instancePath + "/mods";
    QString destPath = destDir + "/" + fileName;

    QDir().mkpath(destDir);

    QString instanceName = QFileInfo(instancePath).fileName();
    // 资源下载走独立的任务类型：任务栏与详情页显示「模组 · 资源名」，
    // 不再套用安装新实例的阶段与文案
    QString taskId = DownloadTaskManager::instance()->addContentTask(
        instanceName, instancePath, tr("模组"), modInfo.name, fileName);

    startResourceDownload(this, {versionFile.downloadUrl}, destPath, QString(),
        [this, taskId, fileName, modInfo](bool success) {
            if (success) {
                DownloadTaskManager::instance()->updateTaskStage(taskId, DownloadStage::Completed, 100);
                DownloadTaskManager::instance()->updateTaskProgressPercent(taskId, 100);
                DownloadTaskManager::instance()->updateTaskStatus(
                    taskId, DownloadTaskStatus::Completed, tr("下载完成"));
                NotificationManager::showSuccess(this, tr("模组 \"%1\" 下载完成").arg(modInfo.name));
            } else {
                DownloadTaskManager::instance()->updateTaskStatus(
                    taskId, DownloadTaskStatus::Failed, tr("下载失败"));
                NotificationManager::showErrorWithNetworkCheck(this, tr("模组 \"%1\" 下载失败").arg(modInfo.name));
            }
        },
        [this, taskId, fileName](qint64 received, qint64 total) {
            DownloadTaskManager::instance()->updateTaskFileProgress(taskId, fileName, received, total);
            if (total > 0) {
                int pct = qBound(0, static_cast<int>(received * 100 / total), 100);
                DownloadTaskManager::instance()->updateTaskProgressPercent(taskId, pct);
            }
        });
}

void MainWindow::onModConvertRequested(const ModInfo &modInfo, const ModVersionFile &versionFile,
                                       const QStringList &oldFilePaths)
{
    QString instancePath = m_currentInstancePath;
    if (instancePath.isEmpty()) {
        NotificationManager::showError(this, tr("请先选择一个实例"));
        return;
    }

    QString fileName = versionFile.fileName;
    if (fileName.isEmpty()) {
        QUrl url(versionFile.downloadUrl);
        fileName = url.fileName();
        if (fileName.isEmpty() || fileName.contains('?')) {
            QString safeName = modInfo.name;
            safeName.replace(QRegularExpression("[\\\\/:*?\"<>|]"), "_");
            QString ver = versionFile.version.isEmpty() ? modInfo.latestVersion : versionFile.version;
            if (!ver.isEmpty())
                safeName += "-" + ver;
            fileName = safeName + ".jar";
        }
    }

    QString destDir = instancePath + "/mods";
    QString destPath = destDir + "/" + fileName;

    QDir().mkpath(destDir);

    QString instanceName = QFileInfo(instancePath).fileName();
    QString taskId = DownloadTaskManager::instance()->addContentTask(
        instanceName, instancePath, tr("模组"), modInfo.name, fileName);
    DownloadTaskManager::instance()->updateTaskStatus(
        taskId, DownloadTaskStatus::Downloading, tr("转换模组: ") + modInfo.name);

    // 下载完成后删掉旧版本文件（含 .disabled 残留），完成版本转换
    auto removeOldFiles = [destPath](const QStringList &oldFiles) {
        const QString newAbs = QFileInfo(destPath).absoluteFilePath();
        for (const QString &p : oldFiles) {
            if (p.isEmpty())
                continue;
            const QString abs = QFileInfo(p).absoluteFilePath();
            if (abs == newAbs)
                continue;
            if (QFile::exists(abs))
                QFile::remove(abs);
            if (QFile::exists(abs + ".disabled"))
                QFile::remove(abs + ".disabled");
        }
    };

    // 镜像优先下载，失败自动回退官方源
    const QString requestUrl = McimHelper::rewriteFileUrl(versionFile.downloadUrl);
    QStringList candidateUrls;
    if (requestUrl != versionFile.downloadUrl)
        candidateUrls << requestUrl;
    candidateUrls << versionFile.downloadUrl;

    startResourceDownload(this, candidateUrls, destPath, versionFile.sha1,
        [this, taskId, fileName, modInfo, oldFilePaths, removeOldFiles](bool success) {
            if (success) {
                removeOldFiles(oldFilePaths);
                DownloadTaskManager::instance()->updateTaskStage(taskId, DownloadStage::Completed, 100);
                DownloadTaskManager::instance()->updateTaskProgressPercent(taskId, 100);
                DownloadTaskManager::instance()->updateTaskStatus(
                    taskId, DownloadTaskStatus::Completed, tr("转换完成"));
                NotificationManager::showSuccess(this, tr("模组 \"%1\" 已转换到所选版本").arg(modInfo.name));
            } else {
                DownloadTaskManager::instance()->updateTaskStatus(
                    taskId, DownloadTaskStatus::Failed, tr("转换失败"));
                NotificationManager::showError(this, tr("模组 \"%1\" 转换失败").arg(modInfo.name));
            }
        },
        [this, taskId, fileName](qint64 received, qint64 total) {
            DownloadTaskManager::instance()->updateTaskFileProgress(taskId, fileName, received, total);
            if (total > 0) {
                int pct = qBound(0, static_cast<int>(received * 100 / total), 100);
                DownloadTaskManager::instance()->updateTaskProgressPercent(taskId, pct);
            }
        });
}

void MainWindow::initContentDownloadPage(ContentType type)
{
    Q_UNUSED(type);
    // ContentDownloadPage is created fresh each time in showContentDownloadPage
    m_pageInitialized[PageIndex::ContentDownloadPage] = true;
}

void MainWindow::initContentDetailPage(ContentType type)
{
    Q_UNUSED(type);
    // ContentDetailPage is created fresh each time in showContentDetailPage
    m_pageInitialized[PageIndex::ContentDetailPage] = true;
}

void MainWindow::initContentListPage(ContentType type)
{
    Q_UNUSED(type);
    // ContentListPage is created fresh each time in showContentListPage
    m_pageInitialized[PageIndex::ContentListPage] = true;
}

/** 资源分组子项索引：0安装新实例/1下载整合包/2导入整合包/3模组/4数据包/5资源包/6光影包/7世界/8投影/9插件/10新建收藏夹/11+收藏夹 */
static int resourcesChildIndexForContentType(ContentType type)
{
    switch (type)
    {
    case ContentType::Modpack:      return 1;
    case ContentType::Mod:          return 3;
    case ContentType::DataPack:     return 4;
    case ContentType::ResourcePack: return 5;
    case ContentType::ShaderPack:   return 6;
    case ContentType::World:        return 7;
    }
    return -1;
}

/** 基岩版子导航 childIndex → CurseForge classId：1资源包/2材质包/3地图/4脚本/10附加包，0=分类不限 */
int MainWindow::bedrockClassIdForChildIndex(int childIndex)
{
    switch (childIndex)
    {
    case 1:  return 6929;   // 资源包 Texture Packs
    case 2:  return 6929;   // 材质包（与资源包同库，CurseForge 混用两个入口词）
    case 3:  return 6913;   // 地图 Maps
    case 4:  return 6940;   // 脚本 Scripts
    case 10: return 4984;   // 附加包 Addons
    }
    return 0;
}

void MainWindow::applyBedrockEdition(bool bedrock)
{
    m_bedrockEdition = bedrock;
    // 收藏夹跟着当前版本走：Java / 基岩版 / Rust 版各用一份独立存储
    const FavoritesManager::EditionMode favMode =
        bedrock ? FavoritesManager::EditionMode::Bedrock
                : (m_edition == GameEdition::Rust ? FavoritesManager::EditionMode::Rust
                                                  : FavoritesManager::EditionMode::Java);
    if (FavoritesManager::instance()->editionMode() == favMode)
        return;

    // 收藏夹先切（favorites.json / favorites_bedrock.json / favorites_rust.json 独立存储），
    // SideBar 与 ResourcesPage 重建时读到的就是新版本的收藏夹列表
    FavoritesManager::instance()->setEditionMode(favMode);
    m_sideBar->setBedrockMode(bedrock);
    if (m_homePage) {
        m_homePage->setBedrockMode(bedrock);
        // 首页启动卡片上的实例名跟随版本模式：基岩版显示激活的基岩实例，
        // 切回 Java 版恢复当前 Java 实例名
        if (bedrock) {
            BedrockInstanceManager *mgr = BedrockInstanceManager::instance();
            mgr->ensureInitialized();
            const BedrockInstance inst = mgr->instanceById(mgr->activeInstanceId());
            m_homePage->setCurrentInstanceName(inst.id.isEmpty()
                ? tr("基岩版") : inst.name);
        } else if (!m_currentInstancePath.isEmpty()) {
            m_homePage->setCurrentInstanceName(instanceDisplayName(m_currentInstancePath));
        }
    }
    if (m_resourcesPage)
        m_resourcesPage->setBedrockMode(bedrock);
    // 设置页已经建出来时要跟着换模式（子页顺序会重排），同时把新的设置项索引
    // 重新交给搜索页，避免顶栏搜索把「内存分配」这类项定位到错误的设置子页
    if (SettingsPage *settingsPage = settingsPageWidget()) {
        settingsPage->setBedrockMode(bedrock);
        refreshSearchSettingsRows();
    }
}

void MainWindow::openEditionSwitchDialog()
{
    // 已有一个弹窗时不叠第二个：安卓返回键只认最上层那一个
    if (AppDialogBase::topMostVisibleDialog())
        return;

    GameEdition selected = m_edition;
    if (!EditionSwitchDialog::choose(this, m_edition, &selected))
        return;
    switchEdition(selected);
}

void MainWindow::switchEdition(GameEdition edition)
{
    if (edition == m_edition)
        return;

    // 基岩版 / Rust 版仍属实验性内容，但不再需要在设置页手动开启，顶栏选完即切
    applyEdition(edition);
    // 记住这个版本：下次启动直接按它起来（安卓进程随时可能被回收）
    SettingsManager::instance()->setCurrentGameEdition(edition);

    switch (edition) {
    case GameEdition::Java:
        NotificationManager::showInfo(this, tr("已切换到 Java 版"));
        break;
    case GameEdition::Bedrock:
        NotificationManager::showInfo(this, tr("已切换到基岩版（实验性功能）"));
        break;
    case GameEdition::Rust:
        NotificationManager::showInfo(this, tr("已切换到 Rust 版（实验性预览）"));
        break;
    }
}

void MainWindow::restoreGameEdition(GameEdition edition)
{
    if (edition == GameEdition::Java || edition == m_edition)
        return;

    // 基岩版 / Rust 版直接恢复，不需要在设置页提前开启实验开关
    // 只把界面切到该版本，不跳页、不弹「已切换到…」：启动时用户还在首页
    applyEdition(edition, false);
}

void MainWindow::applyEdition(GameEdition edition, bool navigate)
{
    const GameEdition previous = m_edition;
    if (previous == edition)
        return;

    m_edition = edition;
    m_bedrockEdition = (edition == GameEdition::Bedrock);
    m_topBar->setEdition(edition);

    if (edition == GameEdition::Rust) {
        // Rust 版已经是完整的一版：保留侧边栏、实例卡与启动按钮，
        // 资源子导航换成 Rust 专用入口（版本 / 实例 / 账号 / 日志 / 存档）。
        applyBedrockEdition(false);
        m_bedrockEdition = false;
        if (SettingsPage *settingsPage = settingsPageWidget()) {
            settingsPage->setRustMode(true);
            refreshSearchSettingsRows();
        }
        m_sideBar->setRustMode(true);
        setSideBarVisible(true);
        m_topBar->setGameCardVisible(true);
        m_topBar->updateGameCardForEdition();
        // 首页与 Java 版一致：同一个首页，实例卡片 / 快捷入口 / 启动面板换成 Rust 版
        if (m_homePage) {
            m_homePage->setRustMode(true);
            refreshRustTopBar();
        }
        // 角色页上的「当前正版角色」跟着版本走：Rust 版把 Horizon 的微软账号摆出来
        if (m_forumAccountPage) {
            m_forumAccountPage->setRustMode(true);
            HorizonSession::instance()->refreshAccount();
        }
        // 顶栏显示这次真的拿来启动的身份（选中的正版角色或默认游戏账户）
        restoreDefaultAccount();
        if (navigate) {
            m_sideBar->setSelectedIndex(0);
            onParentNavClicked(0);
        }
        return;
    }

    // Java / 基岩版：沿用原来的导航、收藏夹、资源主页与设置页重建
    m_sideBar->setRustMode(false);
    if (m_homePage) {
        // 从 Rust 版切回来：首页恢复 Java 版入口与 Java 实例名
        m_homePage->setRustMode(false);
        m_homePage->setCurrentInstanceName(
            m_currentInstancePath.isEmpty() ? QString() : instanceDisplayName(m_currentInstancePath));
    }
    // 角色页的正版角色卡片退回「登录记录」的样子，不再标成当前
    if (m_forumAccountPage)
        m_forumAccountPage->setRustMode(false);
    // 离开 Rust 版：顶栏换回 Java / 基岩版实际在用的那个游戏账户
    restoreDefaultAccount();
    if (SettingsPage *settingsPage = settingsPageWidget()) {
        settingsPage->setRustMode(false);
        refreshSearchSettingsRows();
    }
    applyBedrockEdition(m_bedrockEdition);

    m_topBar->setGameCardVisible(true);
    m_topBar->updateGameCardForEdition();

    // 从 Rust 预览回来：把侧边栏放回，并从首页重新开始
    if (navigate && previous == GameEdition::Rust) {
        setSideBarVisible(true);
        onParentNavClicked(0);
    }

    // 托盘快捷菜单顶部版本名与启动提示跟着版本切换
    refreshTrayInfo();
}

namespace {
QString rustSectionTitle(RustEditionPage::Section section)
{
    switch (section) {
    case RustEditionPage::Section::Builds:
        return HorizonAndroidApp::isAndroidRuntime() ? QObject::tr("Rust 版>版本与资源")
                                                    : QObject::tr("Rust 版>安装新实例");
    case RustEditionPage::Section::Account:
        return HorizonAndroidApp::isAndroidRuntime() ? QObject::tr("Rust 版>账户管理")
                                                    : QObject::tr("Rust 版>账号");
    case RustEditionPage::Section::Logs:    return QObject::tr("Rust 版>日志");
    case RustEditionPage::Section::Content: return QObject::tr("Rust 版>存档");
    case RustEditionPage::Section::Settings:return QObject::tr("Rust 版>实例设置");
    case RustEditionPage::Section::Overview:
    default:                                return QObject::tr("Rust 版");
    }
}
} // namespace

void MainWindow::ensureRustEditionPage()
{
    if (m_rustEditionPage)
        return;
    m_rustEditionPage = new RustEditionPage(this);
    m_stackedWidget->addWidget(m_rustEditionPage);
    connect(m_rustEditionPage, &RustEditionPage::backToJavaRequested, this, [this]() {
        switchEdition(GameEdition::Java);
    });
    connect(m_rustEditionPage, &RustEditionPage::instanceListRequested, this,
            &MainWindow::showRustInstanceSelectPage);
    connect(m_rustEditionPage, &RustEditionPage::accountManagementRequested, this,
            &MainWindow::showAccountManagePage);
    connect(m_rustEditionPage, &RustEditionPage::instanceWorkspaceRequested, this,
            [this](const QString &instanceId, int tab) {
        showRustInstanceWorkspace(instanceId, tab);
    });
    connect(m_rustEditionPage, &RustEditionPage::instanceChanged, this,
            [this](const QString &) { refreshRustTopBar(); });
    // 实例设置了「启动后自动关闭启动器」：游戏真正跑起来后再退出发送器（与基岩版一致）
    connect(m_rustEditionPage, &RustEditionPage::closeLauncherRequested, this, []() {
        QTimer::singleShot(0, qApp, &QApplication::quit);
    });
    connect(m_rustEditionPage, &RustEditionPage::sectionChanged, this, [this](int section) {
        const auto rustSection = static_cast<RustEditionPage::Section>(section);
        m_topBar->setTitle(rustSectionTitle(rustSection));
        // 控制台各分区都是独立入口：返回键直接回首页（和 Java 版一致）
        disconnect(m_topBar, &TopBar::backClicked, this, nullptr);
        connect(m_topBar, &TopBar::backClicked, this, &MainWindow::onBackToMain);
        m_topBar->setBackButtonVisible(rustSection != RustEditionPage::Section::Overview);
    });

    // ── 启动任务：启动 Rust 版时在任务栏挂一张卡片、任务列表里加一条 ──
    // 和 Java 版一致：启动中 → 游戏运行中 → 退出/失败；卡片点开去这次启动的日志
    connect(m_rustEditionPage, &RustEditionPage::launchTaskStarted, this,
            [this](const QString &instanceId, const QString &instanceName) {
        const QString key = rustLaunchTaskKey(instanceId);
        if (m_taskBar) {
            m_taskBar->ensureLaunchCard(key, instanceName);
            m_taskBar->showLaunchCard(key, true);
            m_taskBar->updateLaunchCardStatus(key, LaunchTaskCard::Launching);
            m_taskBar->updateLaunchCardProgress(key, 15);
            m_taskBar->updateLaunchCardMessage(key, tr("准备启动游戏..."));
        }
        if (m_taskListPage) {
            m_taskListPage->setLaunchTaskInfo(instanceName, LaunchTaskCard::Launching, 15,
                                              tr("准备启动游戏..."));
        }
    });
    connect(m_rustEditionPage, &RustEditionPage::launchTaskRunning, this,
            [this](const QString &instanceId, const QString &instanceName) {
        const QString key = rustLaunchTaskKey(instanceId);
        if (m_taskBar) {
            m_taskBar->ensureLaunchCard(key, instanceName);
            m_taskBar->showLaunchCard(key, true);
            m_taskBar->updateLaunchCardStatus(key, LaunchTaskCard::Running);
            m_taskBar->updateLaunchCardProgress(key, 100);
            m_taskBar->updateLaunchCardMessage(key, tr("游戏运行中"));
        }
        if (m_taskListPage) {
            m_taskListPage->setLaunchTaskInfo(instanceName, LaunchTaskCard::Running, 100,
                                              tr("游戏运行中"));
        }
    });
    connect(m_rustEditionPage, &RustEditionPage::launchTaskFailed, this,
            [this](const QString &instanceId, const QString &instanceName,
                   const QString &message) {
        const QString key = rustLaunchTaskKey(instanceId);
        if (m_taskBar) {
            m_taskBar->ensureLaunchCard(key, instanceName);
            m_taskBar->showLaunchCard(key, true);
            m_taskBar->updateLaunchCardStatus(key, LaunchTaskCard::Failed);
            m_taskBar->updateLaunchCardProgress(key, 100);
            m_taskBar->updateLaunchCardMessage(key, message);
        }
        if (m_taskListPage) {
            m_taskListPage->setLaunchTaskInfo(instanceName, LaunchTaskCard::Failed, 100, message);
        }
    });
    connect(m_rustEditionPage, &RustEditionPage::launchTaskStopped, this,
            [this](const QString &instanceId, const QString &instanceName,
                   const QString &message) {
        // 正常退出 / 玩家手动停止：卡片先报一句终态，过一会儿自动收起；
        // 任务列表里那条直接清掉，不留一堆「游戏已停止」
        const QString key = rustLaunchTaskKey(instanceId);
        if (m_taskBar) {
            m_taskBar->updateLaunchCardStatus(key, LaunchTaskCard::Stopped);
            m_taskBar->updateLaunchCardProgress(key, 100);
            m_taskBar->updateLaunchCardMessage(key, message);
        }
        if (m_taskListPage) {
            m_taskListPage->setLaunchTaskInfo(instanceName, LaunchTaskCard::Idle, 0);
        }
    });
    // 实例被重命名 / 删除 / 切换后，顶栏游戏卡上的名字跟着变
    connect(HorizonInstanceManager::instance(), &HorizonInstanceManager::changed,
            this, [this]() {
        if (m_edition == GameEdition::Rust)
            refreshRustTopBar();
    });
}

void MainWindow::showRustInstanceConsole(const QString &instanceId, int section)
{
    // 设置 / 存档 / 日志都收进实例工作区：左侧有和 Java 版一样的实例子导航
    const auto rustSection = static_cast<RustEditionPage::Section>(section);
    if (rustSection == RustEditionPage::Section::Settings) {
        showRustInstanceWorkspace(instanceId, RustInstanceWorkspacePage::Settings);
        return;
    }
    if (rustSection == RustEditionPage::Section::Content) {
        showRustInstanceWorkspace(instanceId, RustInstanceWorkspacePage::Saves);
        return;
    }
    if (rustSection == RustEditionPage::Section::Logs) {
        showRustInstanceWorkspace(instanceId, RustInstanceWorkspacePage::Logs);
        return;
    }
    ensureRustEditionPage();
    if (!instanceId.isEmpty())
        m_rustEditionPage->setActiveInstance(instanceId);
    showRustEditionPage();
    m_rustEditionPage->showSection(static_cast<RustEditionPage::Section>(section));
}

void MainWindow::showRustInstanceWorkspace(const QString &instanceId, int tab)
{
    ensureRustEditionPage();

    if (!m_rustInstanceWorkspacePage) {
        m_rustInstanceWorkspacePage = new RustInstanceWorkspacePage(this);
        m_stackedWidget->addWidget(m_rustInstanceWorkspacePage);
        connect(m_rustInstanceWorkspacePage, &RustInstanceWorkspacePage::launchRequested, this,
                [this](const QString &id) { launchRustInstance(id); });
        connect(m_rustInstanceWorkspacePage, &RustInstanceWorkspacePage::healthCheckRequested,
                this, [this](const QString &id) {
            if (m_rustEditionPage)
                m_rustEditionPage->runHealthCheck(id);
        });
        connect(m_rustInstanceWorkspacePage, &RustInstanceWorkspacePage::upgradeRequested, this,
                [this](const QString &id) {
            if (m_rustEditionPage)
                m_rustEditionPage->upgradeInstance(id);
        });
        connect(m_rustInstanceWorkspacePage, &RustInstanceWorkspacePage::rollbackRequested, this,
                [this](const QString &id) {
            if (m_rustEditionPage)
                m_rustEditionPage->rollbackInstance(id);
        });
        connect(m_rustInstanceWorkspacePage, &RustInstanceWorkspacePage::prepareRequested, this,
                [this](const QString &id) {
            if (m_rustEditionPage)
                m_rustEditionPage->prepareInstance(id);
        });
        connect(m_rustInstanceWorkspacePage, &RustInstanceWorkspacePage::accountRequested, this,
                [this]() { showRustAccountPage(); });
        connect(m_rustInstanceWorkspacePage, &RustInstanceWorkspacePage::skinsRequested, this,
                &MainWindow::showStarlingSkinsPage);
        connect(m_rustInstanceWorkspacePage, &RustInstanceWorkspacePage::instanceRemoved, this,
                [this](const QString &) { showRustInstanceSelectPage(); });
        connect(m_rustInstanceWorkspacePage,
                &RustInstanceWorkspacePage::browseResourcesRequested, this,
                [this](int category) { showRustResourcesPage(category); });
        connect(m_rustInstanceWorkspacePage, &RustInstanceWorkspacePage::askAiRequested, this,
                &MainWindow::openAiChatWithReference);
    } else if (m_stackedWidget->indexOf(m_rustInstanceWorkspacePage) < 0) {
        m_stackedWidget->addWidget(m_rustInstanceWorkspacePage);
    }

    QString target = instanceId;
    if (target.isEmpty() && HorizonAndroidApp::isAndroidRuntime())
        target = QString::number(HorizonAndroidApp::activeProfileId());
    if (target.isEmpty())
        target = HorizonInstanceManager::instance()->activeInstanceId();
    if (target.isEmpty() && m_rustEditionPage)
        target = m_rustEditionPage->activeInstanceId();
    if (target.isEmpty()) {
        // 还没有任何实例：先回实例列表，别停在一个空的工作区里
        showRustInstanceSelectPage();
        return;
    }

    if (!target.isEmpty()) {
        // 安卓端的实例是内置 Starling 配置，不写进 Horizon 自己的实例注册表。
        if (!HorizonAndroidApp::isAndroidRuntime()) {
            HorizonInstanceManager::instance()->setActiveInstanceId(target);
            if (m_rustEditionPage)
                m_rustEditionPage->setActiveInstance(target);
        }
        m_rustInstanceWorkspacePage->setInstanceId(target);
    }

    if (tab < 0 || tab >= RustInstanceWorkspacePage::TabCount)
        tab = RustInstanceWorkspacePage::Overview;
    m_rustInstanceWorkspacePage->setTab(tab);

    setSideBarVisible(true);
    m_topBar->setGameCardVisible(true);
    // 和 Java 版一样：实例管理子导航走左侧悬浮面板（SideBar 里的 Rust 版实例分组）
    if (m_subNavPanel && m_subNavPanel->isVisible()
        && m_subNavPanel->currentParentIndex() == 4) {
        // 面板已经开在实例子导航上：只切换选中项，不重建按钮、不丢搜索框内容
        if (m_sideBar)
            m_sideBar->clearSelection();
        m_subNavPanel->setSelectedChild(tab);
    } else {
        restoreSideBarWithSubNav(4, tab);
    }
    m_topBar->setTitle(tr("实例管理>%1").arg(RustInstanceWorkspacePage::tabTitle(tab)));
    m_topBar->setBackButtonVisible(true);
    disconnect(m_topBar, &TopBar::backClicked, this, nullptr);
    connect(m_topBar, &TopBar::backClicked, this, &MainWindow::onBackToMain);

    if (m_pageAnimator)
        m_pageAnimator->animateToWidget(m_rustInstanceWorkspacePage);
    else
        m_stackedWidget->setCurrentWidget(m_rustInstanceWorkspacePage);
    refreshRustTopBar();
}

void MainWindow::showRustBuildsPage()
{
    showRustInstanceConsole(QString(),
                            static_cast<int>(RustEditionPage::Section::Builds));
}

void MainWindow::showRustAccountPage()
{
    // 安卓端直接使用电脑端同一套账户管理页（ForumAccountPage）。
    if (HorizonAndroidApp::isAndroidRuntime()) {
        showAccountManagePage();
        return;
    }
    m_subNavPanel->hidePanel();
    showRustInstanceConsole(QString(),
                            static_cast<int>(RustEditionPage::Section::Account));
}

void MainWindow::showRustEditionPage()
{
    ensureRustEditionPage();

    setSideBarVisible(true);
    m_topBar->setGameCardVisible(true);
    m_rustEditionPage->refresh();

    if (m_pageAnimator)
        m_pageAnimator->animateToWidget(m_rustEditionPage);
    else
        m_stackedWidget->setCurrentWidget(m_rustEditionPage);

    m_topBar->setTitle(tr("Rust 版"));
    m_topBar->setBackButtonVisible(false);
    refreshRustTopBar();
}



void MainWindow::showRustInstanceSelectPage()
{
    ensureRustEditionPage(); // 实例升级 / 回滚由 Rust 版控制台执行，这里要有它的实例

    if (!m_rustInstanceSelectPage) {
        m_rustInstanceSelectPage = new RustInstanceSelectPage(this);
        m_stackedWidget->addWidget(m_rustInstanceSelectPage);
        connect(m_rustInstanceSelectPage, &RustInstanceSelectPage::launchRequested, this,
                [this](const QString &instanceId) { launchRustInstance(instanceId); });
        connect(m_rustInstanceSelectPage, &RustInstanceSelectPage::profileChanged, this, [this]() {
            refreshRustTopBar();
            if (m_rustEditionPage)
                m_rustEditionPage->refresh();
        });
        connect(m_rustInstanceSelectPage, &RustInstanceSelectPage::manageBuildsRequested,
                this, &MainWindow::showRustBuildsPage);
        connect(m_rustInstanceSelectPage, &RustInstanceSelectPage::healthCheckRequested, this,
                [this](const QString &instanceId) {
            if (m_rustEditionPage) {
                m_rustEditionPage->runHealthCheck(instanceId);
            } else {
                showRustEditionPage();
                m_rustEditionPage->runHealthCheck(instanceId);
            }
        });
        connect(m_rustInstanceSelectPage, &RustInstanceSelectPage::logsRequested, this,
                [this](const QString &instanceId) {
            showRustInstanceConsole(instanceId, static_cast<int>(RustEditionPage::Section::Logs));
        });
        connect(m_rustInstanceSelectPage, &RustInstanceSelectPage::savesRequested, this,
                [this](const QString &instanceId) {
            showRustInstanceConsole(instanceId, static_cast<int>(RustEditionPage::Section::Content));
        });
        connect(m_rustInstanceSelectPage, &RustInstanceSelectPage::settingsRequested, this,
                [this](const QString &instanceId) {
            showRustInstanceConsole(instanceId,
                                    static_cast<int>(RustEditionPage::Section::Settings));
        });
        connect(m_rustInstanceSelectPage, &RustInstanceSelectPage::manageRequested, this,
                [this](const QString &instanceId) {
            showRustInstanceWorkspace(instanceId, RustInstanceWorkspacePage::Overview);
        });
        // 单个实例的版本管理：统一交给 Rust 版控制台（下载、准备资源都在那边）
        connect(m_rustInstanceSelectPage, &RustInstanceSelectPage::upgradeRequested, this,
                [this](const QString &instanceId) {
            m_rustEditionPage->upgradeInstance(instanceId);
        });
        connect(m_rustInstanceSelectPage, &RustInstanceSelectPage::rollbackRequested, this,
                [this](const QString &instanceId) {
            m_rustEditionPage->rollbackInstance(instanceId);
        });
        connect(m_rustInstanceSelectPage, &RustInstanceSelectPage::switchVersionRequested, this,
                [this](const QString &instanceId, const QString &tag) {
            m_rustEditionPage->switchInstanceVersion(instanceId, tag);
        });
        // 升级进度回到实例管理页顶部的任务条上
        connect(m_rustEditionPage, &RustEditionPage::instanceUpgradeStarted,
                m_rustInstanceSelectPage, &RustInstanceSelectPage::onInstanceUpgradeStarted);
        connect(m_rustEditionPage, &RustEditionPage::instanceUpgradeProgress,
                m_rustInstanceSelectPage, &RustInstanceSelectPage::onInstanceUpgradeProgress);
        connect(m_rustEditionPage, &RustEditionPage::instanceUpgradeFinished,
                m_rustInstanceSelectPage, &RustInstanceSelectPage::onInstanceUpgradeFinished);
    } else if (m_stackedWidget->indexOf(m_rustInstanceSelectPage) < 0) {
        m_stackedWidget->addWidget(m_rustInstanceSelectPage);
    }

    setSideBarVisible(true);
    // 实例管理是独立入口：收起资源 / 设置的子导航面板
    m_subNavPanel->hidePanel();
    if (m_sideBar) {
        m_sideBar->clearSelection();
        m_sideBar->setExpandButtonVisible(false);
    }
    m_topBar->setTitle(tr("实例管理"));
    disconnect(m_topBar, &TopBar::backClicked, this, nullptr);
    connect(m_topBar, &TopBar::backClicked, this, &MainWindow::onBackToMain);

    if (m_pageAnimator)
        m_pageAnimator->animateToWidget(m_rustInstanceSelectPage);
    else
        m_stackedWidget->setCurrentWidget(m_rustInstanceSelectPage);
    m_rustInstanceSelectPage->refresh();
}

void MainWindow::showStarlingSkinsPage()
{
    if (!m_starlingSkinsPage) {
        m_starlingSkinsPage = new StarlingSkinsPage(this);
        m_stackedWidget->addWidget(m_starlingSkinsPage);
    } else if (m_stackedWidget->indexOf(m_starlingSkinsPage) < 0) {
        m_stackedWidget->addWidget(m_starlingSkinsPage);
    }

    setSideBarVisible(true);
    if (m_sideBar) {
        m_sideBar->clearSelection();
        m_sideBar->setExpandButtonVisible(false);
    }
    m_subNavPanel->hidePanel();
    m_topBar->setTitle(tr("Rust 版皮肤"));
    m_topBar->setBackButtonVisible(true);
    disconnect(m_topBar, &TopBar::backClicked, this, nullptr);
    connect(m_topBar, &TopBar::backClicked, this, &MainWindow::onBackToMain);

    if (m_pageAnimator)
        m_pageAnimator->animateToWidget(m_starlingSkinsPage);
    else
        m_stackedWidget->setCurrentWidget(m_starlingSkinsPage);
    m_starlingSkinsPage->refresh();
}

void MainWindow::showRustResourcesPage(int category)
{
    if (!m_rustResourcesPage) {
        m_rustResourcesPage = new RustResourcesPage(this);
        m_stackedWidget->addWidget(m_rustResourcesPage);
    } else if (m_stackedWidget->indexOf(m_rustResourcesPage) < 0) {
        m_stackedWidget->addWidget(m_rustResourcesPage);
    }

    setSideBarVisible(true);
    if (m_sideBar) {
        m_sideBar->setSelectedIndex(1);
        m_sideBar->setExpandButtonVisible(false);
    }
    m_subNavPanel->hidePanel();

    const auto kind = static_cast<RustResourcesPage::Category>(category);
    QString title;
    switch (kind) {
    case RustResourcesPage::Category::Modpacks:     title = tr("资源>整合包"); break;
    case RustResourcesPage::Category::Mods:         title = tr("资源>模组"); break;
    case RustResourcesPage::Category::ResourcePacks:title = tr("资源>资源包"); break;
    case RustResourcesPage::Category::ShaderPacks:  title = tr("资源>光影包"); break;
    case RustResourcesPage::Category::DataPacks:    title = tr("资源>数据包"); break;
    }
    m_topBar->setTitle(title);
    disconnect(m_topBar, &TopBar::backClicked, this, nullptr);
    connect(m_topBar, &TopBar::backClicked, this, &MainWindow::onBackToMain);

    m_rustResourcesPage->setCategory(kind);
    m_rustResourcesPage->refresh();

    if (m_pageAnimator)
        m_pageAnimator->animateToWidget(m_rustResourcesPage);
    else
        m_stackedWidget->setCurrentWidget(m_rustResourcesPage);
}

void MainWindow::launchRustInstance(const QString &instanceId)
{
    // 控制在后台当启动引擎用：首页点启动时不再把用户拽到控制台页面，
    // 体检不通过 / 启动失败的对话框由控制台页面弹出，日志也留在那里可回看
    ensureRustEditionPage();

#ifdef Q_OS_ANDROID
    // 手机端 Rust 版的「实例」都在内置启动器里：有配置 id 就启动那个配置，否则启动当前配置
    if (m_rustEditionPage)
        m_rustEditionPage->launchInstance(instanceId);
    refreshRustTopBar();
    return;
#endif

    QString target = instanceId;
    if (target.isEmpty()) {
        target = HorizonInstanceManager::instance()->activeInstanceId();
        if (target.isEmpty())
            target = m_rustEditionPage ? m_rustEditionPage->activeInstanceId() : QString();
    }
    if (target.isEmpty()) {
        NotificationManager::showInfo(this, tr("还没有 Rust 版实例，先新建一个。"));
        showRustInstanceSelectPage();
        return;
    }

    m_rustEditionPage->launchInstance(target);
    refreshRustTopBar();
}

void MainWindow::refreshRustTopBar()
{
    if (!m_topBar)
        return;
#ifdef Q_OS_ANDROID
    // 手机端没有方块盒子托管的实例：顶栏和首页显示内置 Rust 版的当前配置
    const QString name = tr("Rust 版") + QStringLiteral(" · Profile ")
                         + QString::number(HorizonAndroidApp::activeProfileId() + 1);
    m_topBar->setRustInstanceName(name);
    if (m_homePage)
        m_homePage->setCurrentInstanceName(name);
#else
    HorizonInstanceManager *manager = HorizonInstanceManager::instance();
    const HorizonInstance instance = manager->instanceById(manager->activeInstanceId());
    m_topBar->setRustInstanceName(instance.id.isEmpty() ? QString() : instance.name);
    // 首页启动卡片上的实例名跟着 Rust 实例走
    if (m_homePage)
        m_homePage->setCurrentInstanceName(instance.id.isEmpty() ? QString() : instance.name);
#endif
}

void MainWindow::showBedrockContentPage(int classId)
{
    if (!m_bedrockContentPage)
    {
        m_bedrockContentPage = new BedrockContentPage(this);
        m_stackedWidget->addWidget(m_bedrockContentPage);
        // 卡片点击进入基岩版详情页
        connect(m_bedrockContentPage, &BedrockContentPage::contentDetailRequested, this,
                [this](const ModInfo &info, int bedrockClassId) {
            showBedrockContentDetailPage(info, bedrockClassId);
        });
        // 记住「下载到实例」选择，进详情页时透传给安装目标
        connect(m_bedrockContentPage, &BedrockContentPage::targetInstanceChanged, this,
                [this](const QString &instanceId) {
            m_bedrockDownloadTargetInstanceId = instanceId;
        });
    }

    if (m_pageAnimator)
        m_pageAnimator->animateToWidget(m_bedrockContentPage);
    else
        m_stackedWidget->setCurrentWidget(m_bedrockContentPage);

    setSideBarVisible(true);
    // 顶栏返回键回资源主页
    disconnect(m_topBar, &TopBar::backClicked, this, nullptr);
    connect(m_topBar, &TopBar::backClicked, this, &MainWindow::onBackToMain);
    if (classId > 0)
        m_bedrockContentPage->setCategory(classId);
}

void MainWindow::showBedrockContentDetailPage(const ModInfo &info, int bedrockClassId)
{
    if (m_bedrockContentDetailPage)
    {
        m_stackedWidget->removeWidget(m_bedrockContentDetailPage);
        m_bedrockContentDetailPage->deleteLater();
        m_bedrockContentDetailPage = nullptr;
    }

    m_bedrockContentDetailPage = new BedrockContentDetailPage(this);
    m_stackedWidget->addWidget(m_bedrockContentDetailPage);
    m_stackedWidget->setCurrentWidget(m_bedrockContentDetailPage);

    // 从浏览页进入详情页时保持资源子导航可见
    setSideBarVisible(true);
    const QString category = FavoritesManager::bedrockClassIdToCategoryName(bedrockClassId);
    m_topBar->setTitle(tr("资源>%1>%2").arg(category, info.name));

    m_bedrockContentDetailPage->setBedrockClassId(bedrockClassId);
    m_bedrockContentDetailPage->setBedrockCategory(category);
    m_bedrockContentDetailPage->setTargetInstanceId(m_bedrockDownloadTargetInstanceId);
    m_bedrockContentDetailPage->setModInfo(info);

    // 详情页返回键回到资源主页
    disconnect(m_topBar, &TopBar::backClicked, this, nullptr);
    connect(m_topBar, &TopBar::backClicked, this, [this]() {
        // 不带子项高亮（入口可能是子导航 1~4，也可能是主页「附加包」卡）
        restoreSideBarWithSubNav(1, -1);
        m_topBar->setTitle(tr("资源>社区资源"));
        if (m_bedrockContentPage)
        {
            if (m_pageAnimator)
                m_pageAnimator->animateToWidget(m_bedrockContentPage);
            else
                m_stackedWidget->setCurrentWidget(m_bedrockContentPage);
        }
        else
        {
            onBackToMain();
        }
    });

    // 用户在详情页点「新建收藏夹...」时，弹出对话框并直接收藏到新分组
    connect(m_bedrockContentDetailPage, &BedrockContentDetailPage::addToFavoritesRequested,
            this, [this](const ModInfo &modInfo, ContentType type, const QString &source,
                         int classId, const QString &categoryName)
    {
        FavoriteFolderDialog dlg(FavoriteFolderDialog::CreateMode, this);
        if (dlg.exec() != QDialog::Accepted)
            return;
        QString newId = FavoritesManager::instance()->createFolder(dlg.folderName());
        if (!newId.isEmpty())
        {
            // 收藏条目带上基岩分类（classId/分类名随详情页传入）
            FavoritesManager::instance()->addFavorite(newId, modInfo, type, source,
                                                      classId, categoryName);
            NotificationManager::showSuccess(this, tr("已添加到新收藏夹“%1”").arg(dlg.folderName()));
            if (m_bedrockContentDetailPage)
                m_bedrockContentDetailPage->refreshFavoriteState();
        }
    });
}

void MainWindow::showBedrockDownloadPage()
{
    // 手机端与电脑端一致：使用原生版本列表 / 详情页，数据直接取自 mcapks.net 接口，
    // 详情页里选网盘后交给系统浏览器打开，不再走内置网页窗口。
    if (!m_bedrockDownloadPage)
    {
        // 注册页面（懒创建）：versionDetailRequested 由列表页翻卡时发出
        m_bedrockDownloadPage = new BedrockDownloadPage(this);
        m_stackedWidget->addWidget(m_bedrockDownloadPage);
        connect(m_bedrockDownloadPage, &BedrockDownloadPage::versionDetailRequested,
                this, &MainWindow::showBedrockVersionDetailPage);
    }
    else
    {
        if (m_stackedWidget->indexOf(m_bedrockDownloadPage) < 0)
            m_stackedWidget->addWidget(m_bedrockDownloadPage);
        connect(m_bedrockDownloadPage, &BedrockDownloadPage::versionDetailRequested,
                this, &MainWindow::showBedrockVersionDetailPage, Qt::UniqueConnection);
    }

    setSideBarVisible(true);
    m_topBar->setTitle(tr("资源>安装新实例"));
    // 顶栏返回键回资源主页
    disconnect(m_topBar, &TopBar::backClicked, this, nullptr);
    connect(m_topBar, &TopBar::backClicked, this, &MainWindow::onBackToMain);
    // 版本列表由页面首次显示时自行加载，重复进入不重新拉取（与 Java 版安装实例页一致）；
    // 需要最新列表时点页面上的「刷新」。
    if (m_pageAnimator)
        m_pageAnimator->animateToWidget(m_bedrockDownloadPage);
    else
        m_stackedWidget->setCurrentWidget(m_bedrockDownloadPage);
}

void MainWindow::showBedrockVersionDetailPage(const BedrockVersionEntry &entry)
{
    if (!m_bedrockVersionDetailPage)
    {
        m_bedrockVersionDetailPage = new BedrockVersionDetailPage(this);
        m_stackedWidget->addWidget(m_bedrockVersionDetailPage);
        // 安装完成并建好实例后，直接带到实例管理页，不用再让用户自己找
        connect(m_bedrockVersionDetailPage, &BedrockVersionDetailPage::instanceCreateRequested,
                this, &MainWindow::showBedrockInstanceSelectPage);
    }

    setSideBarVisible(true);
    m_topBar->setTitle(tr("资源>安装新实例>%1").arg(entry.version));
    // 顶栏返回键回版本列表
    disconnect(m_topBar, &TopBar::backClicked, this, nullptr);
    connect(m_topBar, &TopBar::backClicked, this, [this]() {
        if (m_bedrockDownloadPage)
            showBedrockDownloadPage();
        else
            onBackToMain();
    });

    m_bedrockVersionDetailPage->setVersionEntry(entry);
    if (m_pageAnimator)
        m_pageAnimator->animateToWidget(m_bedrockVersionDetailPage);
    else
        m_stackedWidget->setCurrentWidget(m_bedrockVersionDetailPage);
}

void MainWindow::showBedrockInstanceSelectPage()
{
    if (!m_bedrockInstanceSelectPage) {
        m_bedrockInstanceSelectPage = new BedrockInstanceSelectPage(this);
        m_stackedWidget->addWidget(m_bedrockInstanceSelectPage);
        connect(m_bedrockInstanceSelectPage, &BedrockInstanceSelectPage::backRequested,
                this, &MainWindow::onBackToMain);
        connect(m_bedrockInstanceSelectPage, &BedrockInstanceSelectPage::launchRequested,
                this, [this](const QString &instanceId) {
            // 统一启动入口：激活实例、按实例设置启动、成功后记录游玩时间
            launchBedrockGame(instanceId);
            m_bedrockInstanceSelectPage->refresh();
        });
    }
    else if (m_stackedWidget->indexOf(m_bedrockInstanceSelectPage) < 0) {
        m_stackedWidget->addWidget(m_bedrockInstanceSelectPage);
    }

    setSideBarVisible(true);
    m_topBar->setTitle(tr("实例管理"));
    disconnect(m_topBar, &TopBar::backClicked, this, nullptr);
    connect(m_topBar, &TopBar::backClicked, this, &MainWindow::onBackToMain);
    if (m_pageAnimator)
        m_pageAnimator->animateToWidget(m_bedrockInstanceSelectPage);
    else
        m_stackedWidget->setCurrentWidget(m_bedrockInstanceSelectPage);
    m_bedrockInstanceSelectPage->refresh();
}

bool MainWindow::launchBedrockGame(const QString &instanceId)
{
    // 基岩版统一启动入口：不要求 Java 账户（商店版游戏用系统 Xbox 身份）
    BedrockInstanceManager *mgr = BedrockInstanceManager::instance();
    mgr->ensureInitialized();

    BedrockLauncher *bedrock = BedrockLauncher::instance();
    if (!bedrock->isInstalled()) {
        NotificationManager::showError(this,
            bedrock->errorMessage().isEmpty()
                ? tr("未检测到已安装的基岩版，请先在微软商店中安装 Minecraft")
                : bedrock->errorMessage());
        return false;
    }

    // 目标实例：显式指定 > 当前激活实例；还没有实例也允许直接启动（用游戏默认数据目录）
    const QString targetId = instanceId.isEmpty() ? mgr->activeInstanceId() : instanceId;
    if (!targetId.isEmpty()) {
        QString err;
        if (!mgr->activateInstance(targetId, &err)) {
            NotificationManager::showError(this, tr("切换实例失败：%1").arg(err));
            return false;
        }
    }

    // 按实例设置启动（实例级「优先启动预览版」覆盖全局，未设置时回退全局值）
    const bool preferPreview = BedrockInstanceSettingsPage::preferPreviewSetting(targetId);
    if (!bedrock->launchGame(preferPreview, true)) {
        NotificationManager::showError(this,
            bedrock->errorMessage().isEmpty()
                ? tr("基岩版启动失败，请确认游戏已从商店安装。")
                : bedrock->errorMessage());
        return false;
    }

    // 启动成功：刷新实例版本号与上次游玩时间；基岩模式下首页同步显示实例名
    if (!targetId.isEmpty()) {
        mgr->refreshVersionInfo(targetId, bedrock->info().version);
        mgr->markLaunched(targetId);
    }
    if (m_bedrockEdition && m_homePage) {
        const BedrockInstance inst = mgr->instanceById(targetId);
        m_homePage->setCurrentInstanceName(inst.id.isEmpty()
            ? tr("基岩版") : inst.name);
    }

    // 实例级「启动后自动关闭启动器」：启动成功才按设置退出（失败时上面已提示原因，保持打开）
    if (!targetId.isEmpty() && BedrockInstanceSettingsPage::closeLauncherSetting(targetId)) {
        QTimer::singleShot(0, qApp, &QApplication::quit);
        return true;
    }

    NotificationManager::showSuccess(this,
        bedrock->info().version.isEmpty()
            ? tr("基岩版已启动") : tr("基岩版 %1 已启动").arg(bedrock->info().version));
    return true;
}

void MainWindow::showContentDownloadPage(ContentType type)
{
    ContentTypeConfig config = ContentTypeConfig::getConfig(type);

    if (m_edition == GameEdition::Rust) {
        if (m_contentDownloadPage) {
            m_stackedWidget->removeWidget(m_contentDownloadPage);
            m_contentDownloadPage->deleteLater();
            m_contentDownloadPage = nullptr;
        }

        m_contentDownloadPage = new ContentDownloadPage(type, this);
        m_contentDownloadPage->setRustMode(true);
        m_stackedWidget->addWidget(m_contentDownloadPage);
        if (m_pageAnimator)
            m_pageAnimator->animateToWidget(m_contentDownloadPage);
        else
            m_stackedWidget->setCurrentWidget(m_contentDownloadPage);

        int childIndex = 3; // Mods
        switch (type) {
        case ContentType::Modpack:      childIndex = 1; break;
        case ContentType::Mod:          childIndex = 3; break;
        case ContentType::ResourcePack: childIndex = 4; break;
        case ContentType::ShaderPack:   childIndex = 5; break;
        case ContentType::DataPack:     childIndex = 6; break;
        case ContentType::World:        childIndex = 1; break;
        }
        restoreSideBarWithSubNav(1, childIndex);
        m_topBar->setTitle(tr("资源>%1").arg(config.displayName));

        m_contentDownloadPage->loadInstances();
        m_contentDownloadPage->setRustInstanceId(
            HorizonInstanceManager::instance()->activeInstanceId());
        m_contentDownloadPage->loadInitialMods();

        connect(m_contentDownloadPage, &ContentDownloadPage::contentClicked, this,
                [this, type](const ModInfo &info) {
            // 方块盒子资源有完整详情页（和 Java 版资源详情同一套版面）；
            // Modrinth 结果仍交给 Horizon 官网看
            if (info.source == QStringLiteral("blockbox")) {
                showRustContentDetailPage(info, type);
                return;
            }
            if (!info.pageUrl.isEmpty()) {
                // Horizon 来源的项目页放进方块盒子的内置窗口，页面里点下载直接装进当前实例；
                // Modrinth 来源仍交给系统浏览器
                if (info.source == QStringLiteral("horizon"))
                    openHorizonResourcePage(QUrl(info.pageUrl), info.name,
                                            ContentTypeConfig::getConfig(type).mrProjectType);
                else
                    QDesktopServices::openUrl(QUrl(info.pageUrl));
            }
        });
        connect(m_contentDownloadPage, &ContentDownloadPage::cardDownloadRequested, this,
                [this, type](const ModInfo &info) { installRustContent(info, type); });
        return;
    }

    // Create or reuse the content download page
    if (m_contentDownloadPage)
    {
        m_stackedWidget->removeWidget(m_contentDownloadPage);
        m_contentDownloadPage->deleteLater();
        m_contentDownloadPage = nullptr;
    }

    m_contentDownloadPage = new ContentDownloadPage(type, this);
    m_stackedWidget->addWidget(m_contentDownloadPage);
    if (m_pageAnimator)
        m_pageAnimator->animateToWidget(m_contentDownloadPage);
    else
        m_stackedWidget->setCurrentWidget(m_contentDownloadPage);

    // 恢复资源子导航并选中对应的内容类型（从搜索页/实例页等入口进入时子导航此前会缺失）
    restoreSideBarWithSubNav(1, resourcesChildIndexForContentType(type));
    m_topBar->setTitle(tr("资源>%1").arg(config.displayName));

    m_contentDownloadPage->setCurrentInstancePath(m_currentInstancePath);
    m_contentDownloadPage->loadInstances();
    m_contentDownloadPage->loadInitialMods();

    connect(m_contentDownloadPage, &ContentDownloadPage::contentClicked, this, [this, type](const ModInfo &info)
    {
        // 列表页选中的实例版本/加载器带入详情页左侧筛选，保证详情页结果与列表一致
        showContentDetailPage(info, type,
                              m_contentDownloadPage ? m_contentDownloadPage->selectedGameVersion() : QString(),
                              m_contentDownloadPage ? m_contentDownloadPage->selectedLoader() : QString());
    });

    // 页面内"下载实例"下拉：切换后资源（含前置）应下载到该实例，
    // 同步顶栏与各页上下文，避免下载落到别的实例
    connect(m_contentDownloadPage, &ContentDownloadPage::instanceSelectionChanged,
            this, &MainWindow::applyInstanceContext);

    connect(m_contentDownloadPage, &ContentDownloadPage::cardDownloadRequested, this, [this, type](const ModInfo &info)
    {
        // 卡片下载图标与详情页「一键安装」同一套流程：按列表选中的实例版本/加载器挑正式版
        const QString gameVersion = m_contentDownloadPage ? m_contentDownloadPage->selectedGameVersion() : QString();
        const QString loader = m_contentDownloadPage ? m_contentDownloadPage->selectedLoader() : QString();
        onCardDownloadRequested(info, type, 0, gameVersion, loader);
    });
}

void MainWindow::installRustContent(const ModInfo &info, ContentType type,
                                    const QString &instanceIdOverride)
{
    if (HorizonAndroidApp::isAndroidRuntime()) {
        // 手机端的 Horizon 资源在项目页里点下载，下载完会自动导入内置 Rust 版
        if (info.source == QStringLiteral("horizon") && !info.pageUrl.isEmpty()) {
            openHorizonResourcePage(QUrl(info.pageUrl), info.name,
                                    ContentTypeConfig::getConfig(type).mrProjectType);
            return;
        }
        // 方块盒子论坛的资源继续走下面的详情补全 + installRustBlockBoxVersion，
        // 那个函数在安卓上会直接下载并导入内置引擎。
        if (info.source != QStringLiteral("blockbox")) {
            if (!info.downloadUrl.isEmpty()) {
                installHorizonDownloadOnAndroid(QUrl(info.downloadUrl), QString(), info, type);
                return;
            }
            NotificationManager::showInfo(
                this, tr("这个资源没有可直接下载的地址；请打开项目页，在内置窗口里点下载。"));
            return;
        }
    }
    if (info.id.isEmpty()) {
        NotificationManager::showError(this, tr("这个资源没有可安装的项目 ID。"));
        return;
    }

    // 方块盒子资源不在 Modrinth：先补全论坛详情拿到文件地址，再下载后交给 Horizon 本地安装
    if (info.source == QStringLiteral("blockbox")) {
        if (!info.versionFiles.isEmpty()) {
            bool fallback = false;
            const ModVersionFile latest = pickLatestRelease(info.versionFiles, QString(), QString(), &fallback);
            installRustBlockBoxVersion(info, latest, type);
            return;
        }
        ForumContentService::instance()->fetchForumResource(
            info.id.toInt(),
            [this, info, type](const ForumResourceInfo &resource) {
                ModInfo detail = forumResourceToModInfo(resource, true);
                if (detail.versionFiles.isEmpty()) {
                    NotificationManager::showError(
                        this, tr("%1 暂无可安装的版本").arg(info.name));
                    return;
                }
                bool fallback = false;
                const ModVersionFile latest =
                    pickLatestRelease(detail.versionFiles, QString(), QString(), &fallback);
                installRustBlockBoxVersion(detail, latest, type);
            },
            [this, info](const QString &error, int) {
                NotificationManager::showError(
                    this, tr("获取 %1 详情失败：%2").arg(info.name, error));
            });
        return;
    }

    HorizonInstanceManager *manager = HorizonInstanceManager::instance();
    QString instanceId = instanceIdOverride;
    if (instanceId.isEmpty() && m_contentDownloadPage && m_contentDownloadPage->isRustMode())
        instanceId = m_contentDownloadPage->rustInstanceId();
    if (instanceId.isEmpty())
        instanceId = manager->activeInstanceId();
    if (instanceId.isEmpty()) {
        NotificationManager::showInfo(this, tr("先在实例管理里选择一个 Rust 实例。"));
        return;
    }

    HorizonModsService::Kind kind = HorizonModsService::Kind::Mod;
    switch (type) {
    case ContentType::Modpack:      kind = HorizonModsService::Kind::Modpack; break;
    case ContentType::Mod:          kind = HorizonModsService::Kind::Mod; break;
    case ContentType::ResourcePack: kind = HorizonModsService::Kind::ResourcePack; break;
    case ContentType::ShaderPack:   kind = HorizonModsService::Kind::ShaderPack; break;
    case ContentType::DataPack:     kind = HorizonModsService::Kind::DataPack; break;
    case ContentType::World:        kind = HorizonModsService::Kind::Modpack; break;
    }

    QString world;
    if (kind == HorizonModsService::Kind::DataPack) {
        const QStringList worlds = HorizonMaintenance::worldNames(instanceId);
        if (worlds.isEmpty()) {
            NotificationManager::showInfo(
                this, tr("这个实例还没有存档；先创建一个世界再装数据包。"));
            return;
        }
        bool ok = false;
        world = AppInputDialog::getItem(this, tr("安装数据包"), tr("装进哪个存档"),
                                        worlds, 0, false, &ok);
        if (!ok || world.isEmpty())
            return;
    }

    HorizonModItem item;
    item.id = info.id;
    item.title = info.name;
    item.summary = info.description;
    item.author = info.author;
    item.page = info.pageUrl;
    item.fileUrl = info.downloadUrl;
    item.downloads = info.downloadCount;
    // Horizon 注册表与 Modrinth 的项目 ID 不通用，安装要用搜索时的同一个源
    item.source = (info.source == QStringLiteral("horizon")) ? QStringLiteral("horizon")
                                                             : QStringLiteral("modrinth");

    NotificationManager::showInfo(
        this, kind == HorizonModsService::Kind::Modpack
                  ? tr("正在通过 Horizon 官方启动器下载整合包…")
                  : tr("正在通过 Horizon 官方启动器下载并安装…"));
    HorizonModsService::instance()->install(item, kind, instanceId, world, item.source);
}

namespace {

/// Horizon 项目页地址（https://playhorizon.dev/mods/<slug>）里的项目名
QString horizonSlugFromPageUrl(const QUrl &url)
{
    const QString host = url.host().toLower();
    if (host != QLatin1String("playhorizon.dev")
        && !host.endsWith(QLatin1String(".playhorizon.dev"))) {
        return QString();
    }
    const QString path = url.path();
    if (!path.startsWith(QLatin1String("/mods/")))
        return QString();
    const QStringList parts = path.split(QLatin1Char('/'), Qt::SkipEmptyParts);
    if (parts.size() < 2 || parts.at(1) == QLatin1String("releases"))
        return QString();
    return QUrl::fromPercentEncoding(parts.at(1).toUtf8());
}

/// 下载地址（/mods/releases/<slug>-<版本>/...）兜底解析出项目名
QString horizonSlugFromDownloadUrl(const QUrl &url)
{
    const QStringList parts = url.path().split(QLatin1Char('/'), Qt::SkipEmptyParts);
    const int releases = parts.indexOf(QStringLiteral("releases"));
    if (releases <= 0 || releases + 1 >= parts.size()
        || parts.at(releases - 1) != QLatin1String("mods")) {
        return QString();
    }
    QString folder = parts.at(releases + 1);
    static const QRegularExpression versionSuffix(QStringLiteral("-v?\\d+(?:\\.\\d+)*$"));
    folder.remove(versionSuffix);
    return QUrl::fromPercentEncoding(folder.toUtf8());
}

ContentType horizonTypeForDownload(const QString &fileName, const QUrl &url,
                                   const QString &kindKey)
{
    QString suffix = QFileInfo(fileName).suffix().toLower();
    if (suffix.isEmpty())
        suffix = QFileInfo(url.path()).suffix().toLower();
    if (suffix == QLatin1String("hmod"))
        return ContentType::Mod;
    if (suffix == QLatin1String("hshader"))
        return ContentType::ShaderPack;
    if (suffix == QLatin1String("mrpack"))
        return ContentType::Modpack;
    // .zip 可能是资源包 / 光影包 / 数据包 / 整合包，优先用列表里点开时的类型
    if (kindKey == QLatin1String("mod"))
        return ContentType::Mod;
    if (kindKey == QLatin1String("resourcepack"))
        return ContentType::ResourcePack;
    if (kindKey == QLatin1String("shader"))
        return ContentType::ShaderPack;
    if (kindKey == QLatin1String("datapack"))
        return ContentType::DataPack;
    if (kindKey == QLatin1String("modpack"))
        return ContentType::Modpack;
    return ContentType::ResourcePack;
}

} // namespace

void MainWindow::openHorizonResourcePage(const QUrl &pageUrl, const QString &title,
                                         const QString &kindKey)
{
    if (!pageUrl.isValid() || pageUrl.isEmpty())
        return;
    if (LinkRouter::instance()->openInAppWindow(pageUrl, title, this, kindKey))
        return;
    QDesktopServices::openUrl(pageUrl);
}

void MainWindow::handleHorizonWebDownload(const QUrl &url, const QString &fileName,
                                          const QUrl &pageUrl, const QString &kindKey)
{
    // 不是 Rust 版时，网页里的下载照旧交给系统浏览器，不去碰 Rust 实例
    if (m_edition != GameEdition::Rust) {
        QDesktopServices::openUrl(url);
        return;
    }

    QString slug = horizonSlugFromDownloadUrl(url);
    if (slug.isEmpty())
        slug = horizonSlugFromPageUrl(pageUrl);
    if (slug.isEmpty()) {
        NotificationManager::showError(this, tr("没能从网页里认出要下载的资源。"));
        return;
    }

    ModInfo info;
    info.id = slug;
    info.name = slug;
    info.pageUrl = pageUrl.isValid() ? pageUrl.toString() : url.toString();
    info.downloadUrl = url.toString();
    info.source = QStringLiteral("horizon");
    const ContentType type = horizonTypeForDownload(fileName, url, kindKey);

    if (HorizonAndroidApp::isAndroidRuntime()) {
        installHorizonDownloadOnAndroid(url, fileName, info, type);
        return;
    }

    QString instanceId;
    if (m_contentDownloadPage && m_contentDownloadPage->isRustMode()
        && m_contentDownloadPage->isVisible()) {
        instanceId = m_contentDownloadPage->rustInstanceId();
    }
    if (instanceId.isEmpty())
        instanceId = HorizonInstanceManager::instance()->activeInstanceId();
    if (instanceId.isEmpty()) {
        LinkRouter::instance()->setWebPageDownloadStatus(
            tr("下载失败：请先在实例管理里选择一个 Rust 实例"), false);
        installRustContent(info, type, instanceId);
        return;
    }

    const bool wasInstalling = HorizonModsService::instance()->isInstalling();
    installRustContent(info, type, instanceId);
    if (!wasInstalling && HorizonModsService::instance()->isInstalling()) {
        // 方块盒子内嵌窗口里发起的安装：任务栏有任务，浏览器窗口底部也显示下载中
        m_horizonWebDownloadActive = true;
        m_horizonWebDownloadTitle = info.name;
        LinkRouter::instance()->setWebPageDownloadStatus(
            tr("正在下载：%1…").arg(info.name), true);
    }
}

void MainWindow::installHorizonDownloadOnAndroid(const QUrl &url, const QString &fileName,
                                                 const ModInfo &info, ContentType type)
{
    const HorizonAndroidApp::InstalledInfo installed = HorizonAndroidApp::installed();
    if (!installed.installed) {
        LinkRouter::instance()->setWebPageDownloadStatus(
            tr("下载失败：内置 Rust 版没有准备好"), false);
        NotificationManager::showInfo(
            this, tr("方块盒子安装包里没有内置 Rust 版，请重新安装方块盒子。"));
        return;
    }
    if (!url.isValid()) {
        LinkRouter::instance()->setWebPageDownloadStatus(
            tr("下载失败：这个下载地址用不了"), false);
        NotificationManager::showError(this, tr("这个下载地址用不了。"));
        return;
    }
    if (m_horizonWebDownload && m_horizonWebDownload->isRunning()) {
        NotificationManager::showInfo(this, tr("正在下载另一个资源，请稍候。"));
        return;
    }

    QString name = QFileInfo(fileName).fileName().trimmed();
    if (name.isEmpty())
        name = url.fileName();
    if (name.isEmpty())
        name = info.id + (type == ContentType::Mod ? QStringLiteral(".hmod")
                        : type == ContentType::ShaderPack ? QStringLiteral(".hshader")
                                                          : QStringLiteral(".zip"));
    name = Safety::safeFileName(name, QStringLiteral("resource.hmod"));

    QString base = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    if (base.isEmpty())
        base = QDir::tempPath() + QStringLiteral("/BlockBox");
    const QString dir = base + QStringLiteral("/horizon-web");
    if (!QDir().mkpath(dir)) {
        LinkRouter::instance()->setWebPageDownloadStatus(
            tr("下载失败：无法创建临时下载目录"), false);
        NotificationManager::showError(this, tr("无法创建临时下载目录。"));
        return;
    }
    const QString dest = dir + QLatin1Char('/') + name;

    LinkRouter::instance()->setWebPageDownloadStatus(
        tr("正在下载：%1…").arg(info.name), true);
    NotificationManager::showInfo(
        this, tr("正在下载 %1，完成后会自动导入内置 Rust 版…").arg(info.name));

    DownloadTaskManager *taskManager = DownloadTaskManager::instance();
    const QString taskId = taskManager->addContentTask(
        tr("Rust 版（内置）"), dir,
        ContentTypeConfig::getConfig(type).displayName, info.name, name);
    taskManager->updateTaskStatus(taskId, DownloadTaskStatus::Downloading,
                                  tr("正在下载：%1").arg(info.name));
    taskManager->updateTaskStep(taskId, tr("正在下载：%1").arg(info.name));
    taskManager->updateTaskProgressPercent(taskId, 1);

    auto *download = new HorizonDownload(this);
    m_horizonWebDownload = download;
    connect(download, &HorizonDownload::progress, this,
            [taskId, name](qint64 received, qint64 total) {
                DownloadTaskManager *manager = DownloadTaskManager::instance();
                manager->updateTaskFileProgress(taskId, name, received, total);
                if (total > 0) {
                    const int pct =
                        qBound(1, static_cast<int>(received * 100 / total), 100);
                    manager->updateTaskProgress(taskId, pct, received, total);
                }
            });
    taskManager->bindTaskController(
        taskId, this, [this, download, taskId, info](TaskControlAction action) {
            if (action != TaskControlAction::Cancel)
                return false;
            if (!download || !download->isRunning())
                return false;
            download->abort();
            if (m_horizonWebDownload == download)
                m_horizonWebDownload = nullptr;
            DownloadTaskManager *manager = DownloadTaskManager::instance();
            manager->updateTaskStep(taskId, tr("已取消"));
            manager->updateTaskStatus(taskId, DownloadTaskStatus::Cancelled, tr("已取消"));
            manager->unbindTaskController(taskId);
            LinkRouter::instance()->setWebPageDownloadStatus(
                tr("已取消下载：%1").arg(info.name), false);
            download->deleteLater();
            return true;
        });
    connect(download, &HorizonDownload::finished, this,
            [this, download, installed, taskId, info](bool ok, const QString &error,
                                                       const QString &path) {
                if (m_horizonWebDownload == download)
                    m_horizonWebDownload = nullptr;
                download->deleteLater();
                DownloadTaskManager *manager = DownloadTaskManager::instance();
                manager->unbindTaskController(taskId);
                if (!ok) {
                    manager->updateTaskStep(taskId, tr("下载失败"));
                    manager->updateTaskStatus(taskId, DownloadTaskStatus::Failed,
                                              error.isEmpty() ? tr("下载失败") : error);
                    LinkRouter::instance()->setWebPageDownloadStatus(
                        tr("下载失败：%1").arg(error), false);
                    NotificationManager::showError(this, tr("下载失败：%1").arg(error));
                    return;
                }
                manager->updateTaskStage(taskId, DownloadStage::Completed, 100);
                manager->updateTaskProgressPercent(taskId, 100);
                manager->updateTaskStep(taskId, tr("下载完成"));
                const QString lower = path.toLower();
                const QString mime = (lower.endsWith(QLatin1String(".zip"))
                                      || lower.endsWith(QLatin1String(".mrpack")))
                                         ? QStringLiteral("application/zip")
                                         : QStringLiteral("application/octet-stream");
                if (AndroidBridge::importFileIntoEmbeddedRust(path, mime)) {
                    manager->updateTaskStatus(taskId, DownloadTaskStatus::Completed,
                                              tr("已下载并导入内置 Rust 版"));
                    LinkRouter::instance()->setWebPageDownloadStatus(
                        tr("已下载并导入内置 Rust 版：%1").arg(info.name), false);
                    NotificationManager::showSuccess(this, tr("已导入内置 Rust 版。"));
                    return;
                }
                manager->updateTaskStatus(taskId, DownloadTaskStatus::Completed,
                                          tr("已下载，但无法直接导入内置 Rust 版"));
                AndroidBridge::shareFile(path, mime);
                LinkRouter::instance()->setWebPageDownloadStatus(
                    tr("已下载，但无法导入内置 Rust 版：%1").arg(info.name), false);
                NotificationManager::showInfo(
                    this, tr("文件已下载，但没能直接导入内置 Rust 版；已尝试在分享面板里打开该文件。"));
            });
    download->start(HorizonPaths::downloadCandidates(url.toString()), dest, QString(), 0);
}

void MainWindow::installRustBlockBoxVersion(const ModInfo &info,
                                            const ModVersionFile &versionFile,
                                            ContentType type)
{
    if (HorizonAndroidApp::isAndroidRuntime()) {
        if (versionFile.downloadUrl.isEmpty()) {
            NotificationManager::showError(this, tr("%1 这个版本没有可用的下载链接").arg(info.name));
            return;
        }
        const QUrl url(ForumAccountService::instance()->absoluteUrl(versionFile.downloadUrl));
        installHorizonDownloadOnAndroid(url, versionFile.fileName, info, type);
        return;
    }
    if (versionFile.downloadUrl.isEmpty()) {
        NotificationManager::showError(this, tr("%1 这个版本没有可用的下载链接").arg(info.name));
        return;
    }

    HorizonInstanceManager *manager = HorizonInstanceManager::instance();
    QString instanceId = m_contentDownloadPage && m_contentDownloadPage->isRustMode()
                             ? m_contentDownloadPage->rustInstanceId()
                             : QString();
    if (instanceId.isEmpty())
        instanceId = manager->activeInstanceId();
    if (instanceId.isEmpty()) {
        NotificationManager::showInfo(this, tr("先在实例管理里选择一个 Rust 实例。"));
        return;
    }

    HorizonMaintenance::ContentKind kind = HorizonMaintenance::ContentKind::Mod;
    switch (type) {
    case ContentType::Modpack:      kind = HorizonMaintenance::ContentKind::Mod; break;
    case ContentType::Mod:          kind = HorizonMaintenance::ContentKind::Mod; break;
    case ContentType::ResourcePack: kind = HorizonMaintenance::ContentKind::ResourcePack; break;
    case ContentType::ShaderPack:   kind = HorizonMaintenance::ContentKind::ShaderPack; break;
    case ContentType::DataPack:     kind = HorizonMaintenance::ContentKind::DataPack; break;
    case ContentType::World:        kind = HorizonMaintenance::ContentKind::Mod; break;
    }

    // 数据包要装进某个存档；Horizon 官方安装也是同样的问法
    QString world;
    if (type == ContentType::DataPack) {
        const QStringList worlds = HorizonMaintenance::worldNames(instanceId);
        if (worlds.isEmpty()) {
            NotificationManager::showInfo(this, tr("这个实例还没有存档；先创建一个世界再装数据包。"));
            return;
        }
        bool ok = false;
        world = AppInputDialog::getItem(this, tr("安装数据包"), tr("装进哪个存档"),
                                        worlds, 0, false, &ok);
        if (!ok || world.isEmpty())
            return;
    }

    QString fileName = versionFile.fileName;
    if (fileName.isEmpty()) {
        fileName = info.name + (type == ContentType::Mod ? QStringLiteral(".jar")
                                                         : QStringLiteral(".zip"));
    }
    fileName = Safety::safeFileName(fileName, QStringLiteral("resource.zip"));

    const QString tempDir = QDir::tempPath() + QStringLiteral("/BlockBox/rust-resource");
    QDir().mkpath(tempDir);
    const QString tempPath = tempDir + QLatin1Char('/') + fileName;

    NotificationManager::showInfo(
        this, tr("正在下载方块盒子资源：%1 …").arg(info.name));

    auto *net = new QNetworkAccessManager(this);
    QNetworkRequest request{QUrl(ForumAccountService::instance()->absoluteUrl(versionFile.downloadUrl))};
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("BlockBoxLauncher"));
    request.setTransferTimeout(120000);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    auto *reply = net->get(request);
    connect(reply, &QNetworkReply::finished, this,
            [this, reply, net, tempPath, instanceId, kind, world, type, info]() {
                reply->deleteLater();
                net->deleteLater();
                const QByteArray data = reply->readAll();
                if (reply->error() != QNetworkReply::NoError || data.isEmpty()) {
                    NotificationManager::showError(
                        this, tr("%1 下载失败，请检查网络后再试").arg(info.name));
                    return;
                }
                QFile file(tempPath);
                if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size()) {
                    NotificationManager::showError(this, tr("资源文件写不进临时目录。"));
                    return;
                }
                file.close();

                QString installedPath;
                if (type == ContentType::DataPack) {
                    // 数据包按存档落盘：<存档>/datapacks，和游戏读取的位置一致
                    const QString dir = HorizonPaths::savesDir(instanceId) + QLatin1Char('/')
                                        + world + QStringLiteral("/datapacks");
                    const QString target = dir + QLatin1Char('/') + QFileInfo(tempPath).fileName();
                    const bool ready = QDir().mkpath(dir);
                    if (ready && QFileInfo::exists(target))
                        QFile::remove(target);
                    if (!ready || !QFile::copy(tempPath, target)) {
                        NotificationManager::showError(
                            this, tr("数据包复制失败，检查存档目录权限与磁盘空间。"));
                        QFile::remove(tempPath);
                        return;
                    }
                    installedPath = target;
                } else {
                    QString error;
                    if (!HorizonMaintenance::installContent(instanceId, kind, tempPath,
                                                            &installedPath, &error)) {
                        NotificationManager::showError(
                            this, tr("安装失败：%1").arg(error));
                        QFile::remove(tempPath);
                        return;
                    }
                }
                QFile::remove(tempPath);
                NotificationManager::showSuccess(
                    this, tr("已安装到 Rust 实例：%1").arg(QFileInfo(installedPath).fileName()));
            });
}

void MainWindow::showRustContentDetailPage(const ModInfo &info, ContentType type)
{
    ContentTypeConfig config = ContentTypeConfig::getConfig(type);

    if (m_contentDetailPage) {
        m_stackedWidget->removeWidget(m_contentDetailPage);
        m_contentDetailPage->deleteLater();
        m_contentDetailPage = nullptr;
    }

    m_contentDetailPage = new ContentDetailPage(type, this);
    m_stackedWidget->addWidget(m_contentDetailPage);
    m_stackedWidget->setCurrentWidget(m_contentDetailPage);

    setSideBarVisible(true);
    m_topBar->setTitle(tr("资源>%1>%2").arg(config.displayName, info.name));
    disconnect(m_topBar, &TopBar::backClicked, this, nullptr);
    connect(m_topBar, &TopBar::backClicked, this,
            [this, type]() { showContentDownloadPage(type); });

    m_contentDetailPage->setModInfo(info);

    connect(m_contentDetailPage, &ContentDetailPage::downloadRequested, this,
            [this, type](const ModInfo &modInfo, const ModVersionFile &versionFile) {
                installRustBlockBoxVersion(modInfo, versionFile, type);
            });
    connect(m_contentDetailPage, &ContentDetailPage::installLatestRequested, this,
            [this, type](const ModInfo &modInfo) {
                if (modInfo.versionFiles.isEmpty())
                    return;
                bool fallback = false;
                const ModVersionFile latest =
                    pickLatestRelease(modInfo.versionFiles, QString(), QString(), &fallback);
                installRustBlockBoxVersion(modInfo, latest, type);
            });
    connect(m_contentDetailPage, &ContentDetailPage::backToListRequested, this,
            [this, type]() { showContentDownloadPage(type); });
    connect(m_contentDetailPage, &ContentDetailPage::contentClicked, this,
            [this, type](const ModInfo &modInfo) {
                if (modInfo.source == QStringLiteral("blockbox"))
                    showRustContentDetailPage(modInfo, type);
                else if (!modInfo.pageUrl.isEmpty()) {
                    if (modInfo.source == QStringLiteral("horizon"))
                        openHorizonResourcePage(QUrl(modInfo.pageUrl), modInfo.name,
                                                ContentTypeConfig::getConfig(type).mrProjectType);
                    else
                        QDesktopServices::openUrl(QUrl(modInfo.pageUrl));
                }
            });
    connect(m_contentDetailPage, &ContentDetailPage::askAiRequested,
            this, &MainWindow::openAiChatWithReference);

    if (m_pageAnimator)
        m_pageAnimator->animateToWidget(m_contentDetailPage);
}

void MainWindow::showContentDetailPage(const ModInfo &info, ContentType type,
                                       const QString &filterGameVersion, const QString &filterLoader,
                                       bool hideSubNav)
{
    ContentTypeConfig config = ContentTypeConfig::getConfig(type);

    if (m_contentDetailPage)
    {
        m_stackedWidget->removeWidget(m_contentDetailPage);
        m_contentDetailPage->deleteLater();
        m_contentDetailPage = nullptr;
    }

    m_contentDetailPage = new ContentDetailPage(type, this);
    m_stackedWidget->addWidget(m_contentDetailPage);
    m_stackedWidget->setCurrentWidget(m_contentDetailPage);

    if (hideSubNav)
    {
        // 通过链接直接打开详情页：保持侧边栏可见，但不展开子导航栏
        setSideBarVisible(true);
        m_subNavPanel->hidePanel();
    }
    else if (m_subNavPanel->currentParentIndex() < 0)
    {
        // 从搜索页等入口进入详情页时补回资源子导航；若已展开收藏夹等其他分组则原样保留
        restoreSideBarWithSubNav(1, resourcesChildIndexForContentType(type));
    }
    else
    {
        setSideBarVisible(true);
    }
    m_topBar->setTitle(tr("资源>%1>%2").arg(config.displayName, info.name));

    m_contentDetailPage->setModInfo(info);

    // 按列表页带入的实例筛选左侧版本/加载器并刷新可下载版本
    if (!filterGameVersion.isEmpty() || !filterLoader.isEmpty())
        m_contentDetailPage->setInstanceFilter(filterGameVersion, filterLoader);

    // 带入当前实例：详情页据此识别下载列表里各版本的安装状态
    m_contentDetailPage->setInstancePath(m_currentInstancePath);

    connect(m_contentDetailPage, &ContentDetailPage::downloadRequested, this, [this, type](const ModInfo &modInfo, const ModVersionFile &versionFile)
    {
        onContentDownloadRequested(modInfo, versionFile, type);
    });

    connect(m_contentDetailPage, &ContentDetailPage::convertRequested, this,
            [this, type](const ModInfo &modInfo, const ModVersionFile &versionFile, const QStringList &oldFilePaths)
    {
        onContentConvertRequested(modInfo, versionFile, type, oldFilePaths);
    });

    // 左侧「一键安装」：安装与当前实例兼容的最新正式版，并自动补齐必备前置
    connect(m_contentDetailPage, &ContentDetailPage::installLatestRequested, this, [this, type](const ModInfo &modInfo)
    {
        const QString gameVersion = m_contentDetailPage ? m_contentDetailPage->instanceGameVersion() : QString();
        const QString loader = m_contentDetailPage ? m_contentDetailPage->instanceLoaderType() : QString();
        onCardDownloadRequested(modInfo, type, 0, gameVersion, loader);
    });

    connect(m_contentDetailPage, &ContentDetailPage::backToListRequested, this, [this, type]()
    {
        showContentDownloadPage(type);
    });

    connect(m_contentDetailPage, &ContentDetailPage::contentClicked, this, [this, type, hideSubNav](const ModInfo &modInfo)
    {
        // 详情页内继续跳转其他资源时，沿用当前的实例筛选与子导航显示状态
        showContentDetailPage(modInfo, type,
                              m_contentDetailPage ? m_contentDetailPage->instanceGameVersion() : QString(),
                              m_contentDetailPage ? m_contentDetailPage->instanceLoaderType() : QString(),
                              hideSubNav);
    });

    // 问问AI：跳转 AI 助手并引用当前网络资源
    connect(m_contentDetailPage, &ContentDetailPage::askAiRequested,
            this, &MainWindow::openAiChatWithReference);

    // 点击「创建翻译 / 完善翻译」：带原文进翻译编辑页，返回落点仍是本详情页
    connect(m_contentDetailPage, &ContentDetailPage::translationComposeRequested,
            this, [this, type](const ModInfo &info) {
        if (!m_contentDetailPage)
            return;
        m_translationComposeInfo = info;
        // 预填原文用资源本身的简介/正文（详情回包后 m_modInfo 已合并完整原文）
        m_translationSourceSummary = info.description;
        m_translationSourceDetailHtml = info.detailedDescription.isEmpty()
            ? info.description : info.detailedDescription;
        showTranslationComposePage([this, type]() {
            // 返回内容详情页：页面实例还在栈里，直接切回去（不重新拉详情）
            if (!m_contentDetailPage)
                return;
            setSideBarVisible(false);
            const ContentTypeConfig config = ContentTypeConfig::getConfig(type);
            m_topBar->setTitle(tr("资源>%1>%2").arg(config.displayName,
                                                    m_translationComposeInfo.name));
            disconnect(m_topBar, &TopBar::backClicked, this, nullptr);
            connect(m_topBar, &TopBar::backClicked, this, [this, type]() {
                showContentDownloadPage(type);
            });
            m_pageAnimator->animateToIndex(m_stackedWidget->indexOf(m_contentDetailPage));
        });
    });

    // 用户在详情页点击“新建收藏夹...”时，弹出对话框并直接将当前资源收藏到新分组
    connect(m_contentDetailPage, &ContentDetailPage::addToFavoritesRequested,
            this, [this](const ModInfo &modInfo, ContentType type, const QString &source)
    {
        FavoriteFolderDialog dlg(FavoriteFolderDialog::CreateMode, this);
        if (dlg.exec() != QDialog::Accepted)
        {
            return;
        }
        QString newId = FavoritesManager::instance()->createFolder(dlg.folderName());
        if (!newId.isEmpty())
        {
            FavoritesManager::instance()->addFavorite(newId, modInfo, type, source);
            NotificationManager::showSuccess(this, tr("已添加到新收藏夹“%1”").arg(dlg.folderName()));
            if (m_contentDetailPage)
            {
                m_contentDetailPage->refreshFavoriteState();
            }
        }
    });
}

void MainWindow::showContentListPage(ContentType type)
{
    ContentTypeConfig config = ContentTypeConfig::getConfig(type);

    if (m_contentListPage)
    {
        m_stackedWidget->removeWidget(m_contentListPage);
        m_contentListPage->deleteLater();
        m_contentListPage = nullptr;
    }

    m_contentListPage = new ContentListPage(type, this);
    m_stackedWidget->addWidget(m_contentListPage);
    m_stackedWidget->setCurrentWidget(m_contentListPage);

    // 恢复资源子导航并选中对应的内容类型
    restoreSideBarWithSubNav(1, resourcesChildIndexForContentType(type));
    m_topBar->setTitle(tr("资源>%1>本地管理").arg(config.displayName));

    m_contentListPage->loadInstances();

    connect(m_contentListPage, &ContentListPage::contentClicked, this, [this, type](const ModInfo &info)
    {
        showContentDetailPage(info, type);
    });

    // 问问AI：跳转 AI 助手并引用当前本地资源
    connect(m_contentListPage, &ContentListPage::askAiRequested,
            this, &MainWindow::openAiChatWithReference);
}

void MainWindow::showFavoritesPage(const QString &folderId)
{
    FavoriteFolder folder = FavoritesManager::instance()->folder(folderId);
    if (folder.id.isEmpty())
    {
        NotificationManager::showError(this, tr("收藏夹不存在或已被删除"));
        return;
    }

    if (m_favoritesPage)
    {
        m_stackedWidget->removeWidget(m_favoritesPage);
        m_favoritesPage->deleteLater();
        m_favoritesPage = nullptr;
    }

    m_favoritesPage = new FavoritesPage(this);
    m_stackedWidget->addWidget(m_favoritesPage);
    if (m_pageAnimator)
    {
        m_pageAnimator->animateToWidget(m_favoritesPage);
    }
    else
    {
        m_stackedWidget->setCurrentWidget(m_favoritesPage);
    }

    setSideBarVisible(true);
    m_topBar->setTitle(tr("资源>%1").arg(folder.name));

    m_favoritesPage->setFolder(folderId);

    connect(m_favoritesPage, &FavoritesPage::favoriteClicked,
            this, &MainWindow::showContentDetailFromFavorite);
    connect(m_favoritesPage, &FavoritesPage::manageFoldersRequested,
            this, &MainWindow::onManageFavoriteFoldersRequested);

    // 收藏夹内容变化时，刷新当前页
    // 注意：必须捕获 page 指针而非使用 m_favoritesPage，否则在页面切换期间
    // 旧页面的 deleteLater() 尚未执行时收到信号，会错误地操作新页面
    FavoritesPage *page = m_favoritesPage;
    connect(FavoritesManager::instance(), &FavoritesManager::folderChanged,
            page, [page, folderId](const QString &changedId)
    {
        if (changedId == folderId)
        {
            page->setFolder(folderId);
        }
    });
}

void MainWindow::showContentDetailFromFavorite(const FavoriteItem &item)
{
    ContentType type = static_cast<ContentType>(item.contentType);

    // 用最少的展示字段构造 ModInfo，详情页加载时会按 id/source 重新拉取完整信息
    ModInfo info = item.toModInfo();

    // Rust 版的收藏按来源走各自的打开方式：
    // Horizon 项目页 → 内置窗口（页面里可直接下载）；方块盒子资源 → 资源详情页；
    // Modrinth → 系统浏览器（与资源列表里点开的行为一致）
    if (m_edition == GameEdition::Rust) {
        if (item.source == QStringLiteral("horizon")) {
            if (!item.pageUrl.isEmpty())
                openHorizonResourcePage(QUrl(item.pageUrl), info.name,
                                        ContentTypeConfig::getConfig(type).mrProjectType);
            else
                NotificationManager::showInfo(this, tr("这个收藏没有可打开的项目页。"));
        } else if (item.source == QStringLiteral("blockbox")) {
            showRustContentDetailPage(info, type);
        } else if (!item.pageUrl.isEmpty()) {
            QDesktopServices::openUrl(QUrl(item.pageUrl));
        } else {
            NotificationManager::showInfo(this, tr("这个收藏没有可打开的项目页。"));
        }
        return;
    }

    // 基岩版收藏条目带 bedrockClassId：走基岩详情页（CurseForge 游戏 ID 78022），
    // Java 详情页按 432 拉 数据会张冠李戴
    if (item.bedrockClassId > 0)
    {
        showBedrockContentDetailPage(info, item.bedrockClassId);
        return;
    }

    showContentDetailPage(info, type);
}

void MainWindow::onCreateFavoriteFolderRequested()
{
    FavoriteFolderDialog dlg(FavoriteFolderDialog::CreateMode, this);
    if (dlg.exec() == QDialog::Accepted)
    {
        QString name = dlg.folderName();
        QString newId = FavoritesManager::instance()->createFolder(name);
        if (!newId.isEmpty())
        {
            NotificationManager::showSuccess(this, tr("已创建收藏夹“%1”").arg(name));
            // foldersChanged 信号会触发 onFavoritesChanged，刷新侧边栏
            // 直接展示新建的收藏夹
            showFavoritesPage(newId);
        }
        else
        {
            NotificationManager::showError(this, tr("创建收藏夹失败"));
        }
    }
}

void MainWindow::onManageFavoriteFoldersRequested()
{
    // 提供重命名 / 删除入口：弹出一个简单的菜单
    QList<FavoriteFolder> folders = FavoritesManager::instance()->folders();

    QMenu menu(this);
    menu.setWindowTitle(tr("管理收藏夹"));

    // 记录各类动作，使用指针比较避免依赖文本（更健壮，不受翻译/助记符影响）
    QList<QAction *> renameActions;
    QList<QAction *> deleteActions;

    if (folders.isEmpty())
    {
        menu.addAction(tr("暂无收藏夹"))->setEnabled(false);
    }
    else
    {
        for (const FavoriteFolder &f : folders)
        {
            QMenu *sub = menu.addMenu(f.name);
            QAction *renameAct = sub->addAction(tr("重命名"));
            QAction *deleteAct = sub->addAction(tr("删除"));
            renameAct->setData(f.id);
            deleteAct->setData(f.id);
            renameActions.append(renameAct);
            deleteActions.append(deleteAct);
        }
    }

    menu.addSeparator();
    QAction *newAct = menu.addAction(tr("新建收藏夹"));

    QAction *chosen = menu.exec(QCursor::pos());
    if (!chosen)
    {
        return;
    }

    if (chosen == newAct)
    {
        onCreateFavoriteFolderRequested();
        return;
    }

    QString folderId = chosen->data().toString();
    if (folderId.isEmpty())
    {
        return;
    }

    if (renameActions.contains(chosen))
    {
        FavoriteFolder folder = FavoritesManager::instance()->folder(folderId);
        FavoriteFolderDialog dlg(FavoriteFolderDialog::RenameMode, this);
        dlg.setInitialName(folder.name);
        if (dlg.exec() == QDialog::Accepted)
        {
            if (FavoritesManager::instance()->renameFolder(folderId, dlg.folderName()))
            {
                NotificationManager::showSuccess(this, tr("已重命名"));
            }
        }
    }
    else if (deleteActions.contains(chosen))
    {
        FavoriteFolder folder = FavoritesManager::instance()->folder(folderId);
        AppMessageBox::StandardButton btn = AppMessageBox::question(
            this, tr("删除收藏夹"),
            tr("确定要删除收藏夹“%1”吗？其中的 %2 个收藏条目也会被移除。")
                .arg(folder.name).arg(folder.items.size()),
            AppMessageBox::Yes | AppMessageBox::No);
        if (btn == AppMessageBox::Yes)
        {
            if (FavoritesManager::instance()->deleteFolder(folderId))
            {
                NotificationManager::showSuccess(this, tr("已删除收藏夹"));
                // 切换到第一个收藏夹
                QList<FavoriteFolder> remaining = FavoritesManager::instance()->folders();
                if (!remaining.isEmpty())
                {
                    showFavoritesPage(remaining.first().id);
                }
            }
            else
            {
                NotificationManager::showError(this, tr("至少需要保留一个收藏夹"));
            }
        }
    }
}

void MainWindow::onFavoritesChanged()
{
    if (m_sideBar)
    {
        m_sideBar->refreshNavStructure();
    }

    // 刷新侧边栏父级按钮后，若 SubNavPanel 当前正展开"资源"分组（parentIndex==1），
    // 需要重新调用 showForParent 以读取最新的收藏夹列表，否则子面板仍显示旧数据
    if (m_subNavPanel && m_subNavPanel->isVisible())
    {
        int curParent = m_subNavPanel->currentParentIndex();
        if (curParent >= 0)
        {
            // 保留当前选中状态，避免展开"资源"时跳回首个子项
            m_subNavPanel->showForParent(curParent, false);
        }
    }
}

void MainWindow::installOnlineModpack(const ModInfo &modInfo, const ModVersionFile &versionFile)
{
    if (versionFile.downloadUrl.isEmpty())
    {
        NotificationManager::showError(this,
            tr("%1 这个版本没有可用的下载地址，装不了").arg(modInfo.name));
        return;
    }

    // 在线整合包装的是"新实例"，与当前选中的实例无关
    const QString gameRoot = SettingsManager::instance()->getDefaultInstancePath();

    // 压缩包文件名：服务器给的最准（.zip / .mrpack），没有再按 URL / 名称拼
    QString fileName = versionFile.fileName.trimmed();
    if (fileName.isEmpty())
        fileName = QUrl(versionFile.downloadUrl).fileName();
    if (fileName.isEmpty() || fileName.contains(QLatin1Char('?')))
    {
        const QString ver = versionFile.version.isEmpty() ? modInfo.latestVersion : versionFile.version;
        fileName = Safety::safeFileName(modInfo.name, QStringLiteral("modpack"));
        if (!ver.isEmpty())
            fileName += QStringLiteral("-") + Safety::safeFileName(ver, QStringLiteral("version"));
        fileName += QStringLiteral(".zip");
    }
    fileName = Safety::safeFileName(fileName, QStringLiteral("modpack.zip"));
    if (!fileName.endsWith(QLatin1String(".zip"), Qt::CaseInsensitive)
        && !fileName.endsWith(QLatin1String(".mrpack"), Qt::CaseInsensitive))
    {
        fileName += QStringLiteral(".zip");
    }

    // 临时落在游戏根目录下的隐藏文件夹：安装完就删，系统临时盘不够时也能下
    const QString tempDir = QDir(gameRoot).filePath(QStringLiteral(".blockbox-temp/modpacks"));
    QDir().mkpath(tempDir);
    const QString zipPath = QDir(tempDir).filePath(fileName);
    if (QFile::exists(zipPath))
        QFile::remove(zipPath);

    auto *taskManager = DownloadTaskManager::instance();
    const QString taskId = taskManager->addTaskWithType(
        modInfo.name, QString(), QString(), QStringList(), TaskType::ModpackInstall);
    taskManager->updateTaskStatus(taskId, DownloadTaskStatus::Downloading,
                                  tr("下载整合包: ") + modInfo.name);
    taskManager->updateTaskCurrentFile(taskId, fileName);
    taskManager->updateTaskStage(taskId, DownloadStage::ClientJar, 0);

    // 一次安装只占任务栏里的一条任务：下载压缩包、装游戏版本、装加载器、下模组
    // 全部记在这一条上（版本下载不再自己建任务），所以也不再另弹一个进度窗。
    // 取消统一走任务栏：压缩包还没下完就先记下，下载回来直接收尾；
    // 已经进入安装阶段则交给导入器自己中止
    auto cancelled = std::make_shared<bool>(false);
    auto importerRef = std::make_shared<QPointer<modpack::ModpackImporter>>();
    taskManager->bindTaskController(
        taskId, this, [cancelled, importerRef, taskId](TaskControlAction action)
    {
        if (action != TaskControlAction::Cancel)
            return false;

        *cancelled = true;
        if (modpack::ModpackImporter *importer = importerRef->data())
        {
            importer->abort();
        }
        else
        {
            // 压缩包还在下载：先把任务标成已取消，下载回来后不再往下装
            DownloadTaskManager::instance()->cancelTask(taskId);
        }
        return true;
    });

    // 镜像优先、官方兜底（大文件镜像能明显提速，镜像坏了自动回官方）
    QStringList candidates;
    const QString mirrored = McimHelper::rewriteFileUrl(versionFile.downloadUrl);
    if (!mirrored.isEmpty() && mirrored != versionFile.downloadUrl)
        candidates << mirrored;
    candidates << versionFile.downloadUrl;

    startResourceDownload(this, candidates, zipPath, versionFile.sha1,
        [this, taskId, zipPath, fileName, modInfo, gameRoot, cancelled, importerRef](bool success)
        {
            auto *manager = DownloadTaskManager::instance();

            // 用户在下压缩包的时候就点了取消：文件丢掉，任务保持「已取消」
            if (*cancelled)
            {
                manager->cancelTask(taskId);
                manager->unbindTaskController(taskId);
                QFile::remove(zipPath);
                return;
            }

            if (!success)
            {
                manager->updateTaskStatus(taskId, DownloadTaskStatus::Failed,
                                          tr("整合包下载失败"));
                manager->unbindTaskController(taskId);
                NotificationManager::showError(this,
                    tr("整合包 \"%1\" 下载失败，请检查网络后重试").arg(modInfo.name));
                QFile::remove(zipPath);
                return;
            }

            manager->updateTaskFileProgress(taskId, fileName, 1, 1);
            manager->updateTaskProgressPercent(taskId, kModpackDownloadPercent);

            // 下载回来的是压缩包，先认格式并读出游戏版本 / 加载器 / 模组清单
            const modpack::ModpackInfo info = modpack::ModpackDetector::parse(zipPath);
            if (info.gameVersion.trimmed().isEmpty())
            {
                manager->updateTaskStatus(taskId, DownloadTaskStatus::Failed,
                                          tr("无法识别整合包"));
                manager->unbindTaskController(taskId);
                NotificationManager::showError(this,
                    tr("下载回来的文件不是可识别的整合包（缺少游戏版本等信息），无法安装"));
                QFile::remove(zipPath);
                return;
            }

            const QString preferredName = modInfo.name.trimmed().isEmpty() ? info.name
                                                                           : modInfo.name;
            const QString instanceName = uniqueInstanceName(gameRoot, preferredName);

            // 版本 / 加载器这时才知道：补进任务里，详情页的元信息与阶段步条跟着变
            QStringList loaderTags;
            if (!info.loaderType.trimmed().isEmpty())
            {
                loaderTags << (info.loaderVersion.trimmed().isEmpty()
                                   ? info.loaderType
                                   : QStringLiteral("%1 %2").arg(info.loaderType, info.loaderVersion));
            }
            manager->updateTaskMeta(taskId, info.gameVersion, loaderTags);

            auto *importer = new modpack::ModpackImporter(this);
            importer->setModpackInfo(info);
            importer->setZipFilePath(zipPath);
            importer->setInstanceName(instanceName);
            // 整段安装沿用任务栏里的这一条任务：进度接着下载那 15% 往后走
            importer->setDownloadTaskId(taskId);
            importer->setTaskProgressBase(kModpackDownloadPercent);
            *importerRef = importer;

            manager->updateTaskStatus(taskId, DownloadTaskStatus::Downloading,
                                      tr("正在安装整合包: ") + instanceName);
            manager->updateTaskStep(taskId, tr("正在安装整合包: ") + instanceName);

            connect(importer, &Task::finished, this,
                    [this, importer, taskId, zipPath, instanceName]()
            {
                auto *tasks = DownloadTaskManager::instance();
                tasks->unbindTaskController(taskId);
                if (importer->wasSuccessful())
                {
                    // 实例目录可能落在加载器版本目录下，以导入器实际落点为准
                    tasks->updateTaskMeta(taskId, QString(), QStringList(),
                                          importer->installedInstancePath());
                    tasks->updateTaskStage(taskId, DownloadStage::Completed, 100);
                    tasks->updateTaskProgressPercent(taskId, 100);
                    tasks->updateTaskStatus(taskId, DownloadTaskStatus::Completed,
                                            tr("安装完成"));
                    NotificationManager::showSuccess(this,
                        tr("整合包已装成新实例「%1」，去实例列表就能启动").arg(instanceName));
                    // 实例列表已初始化时立即刷新，新实例马上出现
                    if (m_instanceSelectPage)
                        m_instanceSelectPage->loadInstances();
                }
                else if (importer->wasAborted())
                {
                    tasks->updateTaskStatus(taskId, DownloadTaskStatus::Cancelled, tr("已取消"));
                    NotificationManager::showInfo(this, tr("整合包安装已取消"));
                }
                else
                {
                    const QString reason = importer->failReason();
                    tasks->updateTaskStatus(taskId, DownloadTaskStatus::Failed, reason);
                    AppMessageBox::warning(this, tr("安装失败"),
                        reason.isEmpty() ? tr("整合包安装失败，请检查日志。") : reason);
                }

                QFile::remove(zipPath);
                importer->deleteLater();
            });

            importer->start();
        },
        [taskId, fileName](qint64 received, qint64 total)
        {
            auto *manager = DownloadTaskManager::instance();
            // 已经取消 / 结束的任务不再挪进度条（压缩包可能还在后台把它下完）
            if (manager->getTaskCopy(taskId).status != DownloadTaskStatus::Downloading)
                return;
            manager->updateTaskFileProgress(taskId, fileName, received, total);
            if (total > 0)
            {
                // 压缩包只是整段安装的前 15%：后面还要装游戏版本、加载器与模组
                const int percent = qBound(0, static_cast<int>(received * kModpackDownloadPercent / total),
                                           kModpackDownloadPercent);
                manager->updateTaskProgressPercent(taskId, percent);
            }
        });
}

void MainWindow::onContentDownloadRequested(const ModInfo &modInfo, const ModVersionFile &versionFile, ContentType contentType)
{
    // 整合包要装成新实例，不是往当前实例里塞文件
    if (contentType == ContentType::Modpack)
    {
        installOnlineModpack(modInfo, versionFile);
        return;
    }

    QString instancePath = m_currentInstancePath;
    if (instancePath.isEmpty())
    {
        NotificationManager::showError(this,
            tr("请先选择下载实例：用顶部实例按钮或资源页的「下载实例」下拉选择"));
        return;
    }

    ContentTypeConfig config = ContentTypeConfig::getConfig(contentType);

    QString fileName = versionFile.fileName;
    if (fileName.isEmpty())
    {
        QUrl url(versionFile.downloadUrl);
        fileName = url.fileName();
        if (fileName.isEmpty() || fileName.contains('?'))
        {
            QString safeName = modInfo.name;
            safeName.replace(QRegularExpression("[\\\\/:*?\"<>|]"), "_");
            QString ver = versionFile.version.isEmpty() ? modInfo.latestVersion : versionFile.version;
            if (!ver.isEmpty())
            {
                safeName += "-" + ver;
            }
            fileName = safeName + ".jar";
        }
    }

    // 文件名来自 Modrinth/CurseForge 返回的上传者可控字段，必须清洗成单层文件名，
    // 否则形如 "../../Startup/x.jar" 的内容会被写到实例目录之外
    fileName = Safety::safeFileName(fileName, QStringLiteral("download.jar"));

    QString destDir = instancePath + "/" + config.folderName;
    QString destPath = QDir::cleanPath(destDir + "/" + fileName);
    if (!Safety::isPathInside(destDir, destPath))
    {
        NotificationManager::showError(this, tr("文件名非法，已取消下载"));
        return;
    }

    QDir().mkpath(destDir);

    QString instanceName = QFileInfo(instancePath).fileName();
    QString taskId = DownloadTaskManager::instance()->addContentTask(
        instanceName, instancePath, config.displayName, modInfo.name, fileName);

    // For worlds, use ContentDownloader to handle extraction
    if (contentType == ContentType::World)
    {
        auto *downloader = new ContentDownloader(this);
        connect(downloader, &ContentDownloader::downloadProgress, this,
            [this, taskId, fileName](qint64 received, qint64 total)
            {
                DownloadTaskManager::instance()->updateTaskFileProgress(taskId, fileName, received, total);
                if (total > 0)
                {
                    int pct = qBound(0, static_cast<int>(received * 100 / total), 100);
                    DownloadTaskManager::instance()->updateTaskProgressPercent(taskId, pct);
                }
            });
        connect(downloader, &ContentDownloader::downloadFinished, this,
            [this, taskId, modInfo, downloader](const QString &)
            {
                DownloadTaskManager::instance()->updateTaskStage(taskId, DownloadStage::Completed, 100);
                DownloadTaskManager::instance()->updateTaskProgressPercent(taskId, 100);
                DownloadTaskManager::instance()->updateTaskStatus(
                    taskId, DownloadTaskStatus::Completed, tr("下载完成"));
                NotificationManager::showSuccess(this, tr("世界 \"%1\" 下载并解压完成").arg(modInfo.name));
                downloader->deleteLater();
            });
        connect(downloader, &ContentDownloader::downloadFailed, this,
            [this, taskId, modInfo, downloader](const QString &error)
            {
                DownloadTaskManager::instance()->updateTaskStatus(
                    taskId, DownloadTaskStatus::Failed, error);
                NotificationManager::showErrorWithNetworkCheck(this, tr("世界 \"%1\" 下载失败: %2").arg(modInfo.name, error));
                downloader->deleteLater();
            });
        downloader->downloadToInstance(versionFile.downloadUrl, fileName, instancePath, contentType);
        return;
    }

    startResourceDownload(this, {versionFile.downloadUrl}, destPath, versionFile.sha1,
        [this, taskId, fileName, modInfo, config](bool success)
        {
            if (success)
            {
                DownloadTaskManager::instance()->updateTaskStage(taskId, DownloadStage::Completed, 100);
                DownloadTaskManager::instance()->updateTaskProgressPercent(taskId, 100);
                DownloadTaskManager::instance()->updateTaskStatus(
                    taskId, DownloadTaskStatus::Completed, tr("下载完成"));
                NotificationManager::showSuccess(this, tr("%1 \"%2\" 下载完成").arg(config.displayName, modInfo.name));
            }
            else
            {
                DownloadTaskManager::instance()->updateTaskStatus(
                    taskId, DownloadTaskStatus::Failed, tr("下载失败"));
                NotificationManager::showErrorWithNetworkCheck(this, tr("%1 \"%2\" 下载失败").arg(config.displayName, modInfo.name));
            }
        },
        [this, taskId, fileName](qint64 received, qint64 total)
        {
            DownloadTaskManager::instance()->updateTaskFileProgress(taskId, fileName, received, total);
            if (total > 0)
            {
                int pct = qBound(0, static_cast<int>(received * 100 / total), 100);
                DownloadTaskManager::instance()->updateTaskProgressPercent(taskId, pct);
            }
        });
}

void MainWindow::onContentConvertRequested(const ModInfo &modInfo, const ModVersionFile &versionFile,
                                           ContentType contentType, const QStringList &oldFilePaths)
{
    QString instancePath = m_currentInstancePath;
    if (instancePath.isEmpty())
    {
        NotificationManager::showError(this,
            tr("请先选择下载实例：用顶部实例按钮或资源页的「下载实例」下拉选择"));
        return;
    }

    ContentTypeConfig config = ContentTypeConfig::getConfig(contentType);

    QString fileName = versionFile.fileName;
    if (fileName.isEmpty())
    {
        QUrl url(versionFile.downloadUrl);
        fileName = url.fileName();
        if (fileName.isEmpty() || fileName.contains('?'))
        {
            QString safeName = modInfo.name;
            safeName.replace(QRegularExpression("[\\\\/:*?\"<>|]"), "_");
            QString ver = versionFile.version.isEmpty() ? modInfo.latestVersion : versionFile.version;
            if (!ver.isEmpty())
            {
                safeName += "-" + ver;
            }
            fileName = safeName + ".jar";
        }
    }

    // 文件名来自 Modrinth/CurseForge 返回的上传者可控字段，必须清洗成单层文件名，
    // 否则形如 "../../Startup/x.jar" 的内容会被写到实例目录之外
    fileName = Safety::safeFileName(fileName, QStringLiteral("download.jar"));

    QString destDir = instancePath + "/" + config.folderName;
    QString destPath = QDir::cleanPath(destDir + "/" + fileName);
    if (!Safety::isPathInside(destDir, destPath))
    {
        NotificationManager::showError(this, tr("文件名非法，已取消转换"));
        return;
    }

    QDir().mkpath(destDir);

    QString instanceName = QFileInfo(instancePath).fileName();
    QString taskId = DownloadTaskManager::instance()->addContentTask(
        instanceName, instancePath, config.displayName, modInfo.name, fileName);
    DownloadTaskManager::instance()->updateTaskStatus(
        taskId, DownloadTaskStatus::Downloading, tr("转换%1: ").arg(config.displayName) + modInfo.name);

    // 下载完成后删掉旧版本文件（含 .disabled 残留），完成版本转换
    auto removeOldFiles = [destPath](const QStringList &oldFiles) {
        const QString newAbs = QFileInfo(destPath).absoluteFilePath();
        for (const QString &p : oldFiles) {
            if (p.isEmpty())
                continue;
            const QString abs = QFileInfo(p).absoluteFilePath();
            if (abs == newAbs)
                continue;
            if (QFile::exists(abs))
                QFile::remove(abs);
            if (QFile::exists(abs + ".disabled"))
                QFile::remove(abs + ".disabled");
        }
    };

    // 镜像优先下载，失败自动回退官方源
    const QString requestUrl = McimHelper::rewriteFileUrl(versionFile.downloadUrl);
    QStringList candidateUrls;
    if (requestUrl != versionFile.downloadUrl)
        candidateUrls << requestUrl;
    candidateUrls << versionFile.downloadUrl;

    startResourceDownload(this, candidateUrls, destPath, versionFile.sha1,
        [this, taskId, fileName, modInfo, config, oldFilePaths, removeOldFiles](bool success)
        {
            if (success)
            {
                removeOldFiles(oldFilePaths);
                DownloadTaskManager::instance()->updateTaskStage(taskId, DownloadStage::Completed, 100);
                DownloadTaskManager::instance()->updateTaskProgressPercent(taskId, 100);
                DownloadTaskManager::instance()->updateTaskStatus(
                    taskId, DownloadTaskStatus::Completed, tr("转换完成"));
                NotificationManager::showSuccess(this, tr("%1 \"%2\" 已转换到所选版本").arg(config.displayName, modInfo.name));
            }
            else
            {
                DownloadTaskManager::instance()->updateTaskStatus(
                    taskId, DownloadTaskStatus::Failed, tr("转换失败"));
                NotificationManager::showError(this, tr("%1 \"%2\" 转换失败").arg(config.displayName, modInfo.name));
            }
        },
        [this, taskId, fileName](qint64 received, qint64 total)
        {
            DownloadTaskManager::instance()->updateTaskFileProgress(taskId, fileName, received, total);
            if (total > 0)
            {
                int pct = qBound(0, static_cast<int>(received * 100 / total), 100);
                DownloadTaskManager::instance()->updateTaskProgressPercent(taskId, pct);
            }
        });
}

namespace {

/** 是否正式版（releaseType 为空的历史数据按正式版处理） */
bool isReleaseFile(const ModVersionFile &vf)
{
    return vf.releaseType.isEmpty()
        || vf.releaseType.compare(QStringLiteral("release"), Qt::CaseInsensitive) == 0;
}

/** 从实例版本串中取出纯游戏版本号（如 "1.21.1-fabric0.16.5" → "1.21.1"） */
QString normalizeGameVersion(const QString &raw)
{
    static const QRegularExpression versionRe(QStringLiteral("\\d+\\.\\d+(?:\\.\\d+)?"));
    const QRegularExpressionMatch match = versionRe.match(raw);
    return match.hasMatch() ? match.captured(0) : raw;
}

/** 目标游戏版本是否被该版本文件支持（文件未列出视为不限制） */
bool matchesGameVersion(const ModVersionFile &vf, const QString &gameVersion)
{
    if (gameVersion.isEmpty() || vf.gameVersions.isEmpty())
        return true;
    const QString target = normalizeGameVersion(gameVersion);
    for (const QString &v : vf.gameVersions) {
        if (v.compare(target, Qt::CaseInsensitive) == 0)
            return true;
    }
    return false;
}

/** 目标加载器是否被该版本文件支持（文件未列出视为不限制，如资源包/光影） */
bool matchesLoader(const ModVersionFile &vf, const QString &loader)
{
    if (loader.isEmpty() || vf.loaders.isEmpty())
        return true;
    for (const QString &l : vf.loaders) {
        if (l.compare(loader, Qt::CaseInsensitive) == 0)
            return true;
    }
    return false;
}

/**
 * @brief 挑选"最新正式版"：先求与目标实例兼容，再逐级放宽
 * @param files       按发布时间倒序的版本列表
 * @param gameVersion 目标游戏版本（可空）
 * @param loader      目标加载器（可空）
 * @param fallbackNonRelease 输出：是否因没有任何正式版而退回测试版本
 */
ModVersionFile pickLatestRelease(const QList<ModVersionFile> &files,
                                 const QString &gameVersion,
                                 const QString &loader,
                                 bool *fallbackNonRelease)
{
    if (fallbackNonRelease)
        *fallbackNonRelease = false;
    if (files.isEmpty())
        return ModVersionFile();

    // 1) 正式版，且游戏版本与加载器都匹配
    for (const ModVersionFile &vf : files) {
        if (isReleaseFile(vf) && matchesGameVersion(vf, gameVersion) && matchesLoader(vf, loader))
            return vf;
    }
    // 2) 正式版，至少游戏版本匹配（加载器标记可能缺失，避免选不出来）
    if (!gameVersion.isEmpty()) {
        for (const ModVersionFile &vf : files) {
            if (isReleaseFile(vf) && matchesGameVersion(vf, gameVersion))
                return vf;
        }
    }
    // 3) 任意正式版
    for (const ModVersionFile &vf : files) {
        if (isReleaseFile(vf))
            return vf;
    }
    // 4) 只有测试版：退回最新版本，由调用方提示
    if (fallbackNonRelease)
        *fallbackNonRelease = true;
    return files.first();
}

} // namespace

void MainWindow::onCardDownloadRequested(const ModInfo &modInfo, ContentType contentType, int depth,
                                         const QString &gameVersion, const QString &loader)
{
    // 根节点：重置已访问集合，开启一次全新的"一键安装"流程
    QString targetGameVersion = gameVersion;
    QString targetLoader = loader;
    const bool isModpack = (contentType == ContentType::Modpack);
    if (depth == 0)
    {
        // 购物车批量下载时由 onCartBatchDownloadRequested 统一维护去重集合，
        // 每个根资源进来都重置会把前面已处理的前置忘掉
        if (!m_cartBatchInProgress)
        {
            m_cardDownloadVisited.clear();
            m_cardDownloadDetailTried.clear();
        }
        // 调用方未指定目标时，按当前实例的游戏版本/加载器挑选兼容版本
        if (targetGameVersion.isEmpty())
            targetGameVersion = m_currentInstanceVersion;
        if (targetLoader.isEmpty())
            targetLoader = m_currentInstanceLoader;
        // 整合包自带版本与加载器、装出来是独立新实例：实例的版本/加载器不该参与筛选，
        // 否则会挑成"和当前实例同版本"的旧包，而不是最新版
        if (isModpack)
        {
            targetGameVersion.clear();
            targetLoader.clear();
        }
    }

    if (depth > kMaxCardDownloadDepth)
        return;

    // 整合包装成新实例，不需要先选下载实例
    if (!isModpack && m_currentInstancePath.isEmpty())
    {
        NotificationManager::showError(this,
            tr("请先选择下载实例：用顶部实例按钮或资源页的「下载实例」下拉选择"));
        return;
    }

    const QString visitKey = modInfo.source + ":" + modInfo.id;

    // 卡片搜索结果不含 versionFiles：需要先拉取详情才能拿到最新版本和前置列表
    if (modInfo.versionFiles.isEmpty())
    {
        if (modInfo.source.isEmpty() || modInfo.id.isEmpty())
        {
            NotificationManager::showError(this,
                tr("资源 %1 信息不完整，无法获取版本").arg(modInfo.name));
            return;
        }

        // 每个资源只补全一次详情：拉回来的版本列表仍为空时必须明确提示，
        // 否则会「补全→再进本函数→再补全」无限循环
        if (!visitKey.isEmpty() && m_cardDownloadDetailTried.contains(visitKey))
        {
            NotificationManager::showError(this,
                tr("%1 暂无可安装的版本（可能已被作者删除或只提供站外下载）").arg(modInfo.name));
            return;
        }
        if (!visitKey.isEmpty())
            m_cardDownloadDetailTried.insert(visitKey);

        if (modInfo.source == QStringLiteral("modrinth"))
        {
            ModrinthAPI *api = new ModrinthAPI(this);
            QVariant mcimVal = SettingsManager::instance()->property("use_mcim");
            bool useMcim = mcimVal.isValid() ? mcimVal.toBool() : true;
            api->setBaseUrl(useMcim
                ? QStringLiteral("https://mod.mcimirror.top/modrinth")
                : QStringLiteral("https://api.modrinth.com"));

            connect(api, &ModrinthAPI::modDetailReceived, this,
                [this, api, contentType, depth, modInfo, targetGameVersion, targetLoader](const ModInfo &detail)
            {
                ModInfo merged = detail;
                if (merged.name.isEmpty())
                    merged.name = modInfo.name;
                api->deleteLater();
                // 复用同深度（详情拉取属于"补全当前节点信息"）
                onCardDownloadRequested(merged, contentType, depth, targetGameVersion, targetLoader);
            });
            connect(api, &ModrinthAPI::modDetailFailed, this,
                [this, api, modInfo](const QString &err)
            {
                NotificationManager::showError(this,
                    tr("获取 %1 详情失败: %2").arg(modInfo.name, err));
                api->deleteLater();
            });
            api->fetchModDetail(modInfo.id);
        }
        else if (modInfo.source == QStringLiteral("curseforge"))
        {
            CurseForgeAPI *api = new CurseForgeAPI(this);
            QString apiKey = SettingsManager::instance()->property("curseforge_api_key").toString();
            if (!apiKey.isEmpty())
                api->setApiKey(apiKey);
            QVariant mcimVal = SettingsManager::instance()->property("use_mcim");
            bool useMcim = mcimVal.isValid() ? mcimVal.toBool() : true;
            api->setBaseUrl(useMcim
                ? QStringLiteral("https://mod.mcimirror.top/curseforge")
                : QStringLiteral("https://api.curseforge.com"));

            connect(api, &CurseForgeAPI::modDetailReceived, this,
                [this, api, contentType, depth, modInfo, targetGameVersion, targetLoader](const ModInfo &detail)
            {
                ModInfo merged = detail;
                if (merged.name.isEmpty())
                    merged.name = modInfo.name;
                api->deleteLater();
                onCardDownloadRequested(merged, contentType, depth, targetGameVersion, targetLoader);
            });
            connect(api, &CurseForgeAPI::modDetailFailed, this,
                [this, api, modInfo](const QString &err)
            {
                NotificationManager::showError(this,
                    tr("获取 %1 详情失败: %2").arg(modInfo.name, err));
                api->deleteLater();
            });
            api->fetchModDetail(modInfo.id);
        }
        else if (modInfo.source == QStringLiteral("blockbox"))
        {
            // 方块盒子源：从论坛资源接口补全版本后继续「一键安装」
            const int resourceId = modInfo.id.toInt();
            ForumContentService::instance()->fetchForumResource(
                resourceId,
                [this, contentType, depth, modInfo, targetGameVersion, targetLoader](
                    const ForumResourceInfo &resource) {
                    ModInfo merged = forumResourceToModInfo(resource, true);
                    if (merged.name.isEmpty())
                        merged.name = modInfo.name;
                    onCardDownloadRequested(merged, contentType, depth, targetGameVersion, targetLoader);
                },
                [this, modInfo](const QString &err, int) {
                    NotificationManager::showError(
                        this, tr("获取 %1 详情失败: %2").arg(modInfo.name, err));
                });
        }
        else
        {
            NotificationManager::showError(this,
                tr("不支持的资源来源：%1").arg(modInfo.source));
        }
        return;
    }

    // 循环依赖防护：只有真正进入下载阶段才记账。
    // 卡片搜索结果里没有 versionFiles，需要先拉详情再回到本函数继续；如果提前记账，
    // 第二次进入会被自己挡掉，整条「一键下载」就会毫无提示地中断（点了没反应）。
    if (!visitKey.isEmpty())
    {
        if (m_cardDownloadVisited.contains(visitKey))
        {
            if (depth > 0)
                NotificationManager::showInfo(this,
                    tr("前置 %1 已在本次安装中处理，跳过").arg(modInfo.name));
            return;
        }
        m_cardDownloadVisited.insert(visitKey);
    }

    // 已具备 versionFiles：挑选最新正式版（优先与目标实例的游戏版本/加载器兼容）
    bool fallbackNonRelease = false;
    ModVersionFile latest = pickLatestRelease(modInfo.versionFiles, targetGameVersion, targetLoader,
                                             &fallbackNonRelease);

    // 校验下载链接
    if (latest.downloadUrl.isEmpty())
    {
        if (latest.version.isEmpty())
            NotificationManager::showError(this,
                tr("%1 暂无可下载的版本，安装未能开始").arg(modInfo.name));
        else
            NotificationManager::showError(this,
                tr("%1 %2 没有可用的下载链接，请到详情页换一个版本").arg(modInfo.name, latest.version));
        return;
    }

    // 整合包/存档自身已包含全部内容，不存在"必备前置"概念，
    // 否则会把前置文件塞进 modpacks/、saves/ 这类目录
    const bool supportsDependencies =
        (contentType != ContentType::Modpack && contentType != ContentType::World);

    if (depth == 0)
    {
        int depCount = 0;
        if (supportsDependencies) {
            for (const ModDependency &d : latest.dependencies)
                if (d.isRequired) ++depCount;
        }
        if (isModpack)
            NotificationManager::showInfo(this,
                tr("开始安装整合包 %1 %2，装好后会是一个新实例").arg(modInfo.name, latest.version));
        else
            NotificationManager::showInfo(this,
                tr("开始安装 %1 %2（含 %3 个必备前置）").arg(modInfo.name, latest.version).arg(depCount));
        if (fallbackNonRelease)
            NotificationManager::showInfo(this,
                tr("%1 暂无正式版，已按最新测试版 %2 安装").arg(modInfo.name, latest.version));
    }
    else
    {
        NotificationManager::showInfo(this,
            tr("安装前置：%1 %2").arg(modInfo.name, latest.version));
    }

    // 触发主资源下载（复用现有完整流程：任务栏、进度、通知等）
    onContentDownloadRequested(modInfo, latest, contentType);

    if (!supportsDependencies)
        return;

    // 递归安装该正式版要求的必备前置（同样按目标实例版本/加载器挑选正式版）
    for (const ModDependency &dep : latest.dependencies)
    {
        if (!dep.isRequired)
            continue;
        if (dep.name.isEmpty())
            continue;

        ModInfo depInfo;
        depInfo.id = dep.name;
        depInfo.source = modInfo.source;
        depInfo.name = tr("前置: %1").arg(dep.name);
        onCardDownloadRequested(depInfo, contentType, depth + 1, targetGameVersion, targetLoader);
    }
}

void MainWindow::showContentCartDialog()
{
    ContentCartDialog dlg(this);
    if (dlg.exec() != QDialog::Accepted)
        return;

    onCartBatchDownloadRequested(dlg.selectedItems());
}

void MainWindow::onCartBatchDownloadRequested(const QList<CartItem> &items)
{
    if (items.isEmpty())
        return;

    // 整合包会装成独立的新实例，不需要已经选好下载实例；
    // 其余资源都要落到某个实例的对应文件夹里
    bool needsInstance = false;
    for (const CartItem &item : items)
    {
        if (item.contentType != ContentType::Modpack)
        {
            needsInstance = true;
            break;
        }
    }
    if (needsInstance && m_currentInstancePath.isEmpty())
    {
        NotificationManager::showError(this,
            tr("请先选择下载实例：用顶部实例按钮或资源页的「下载实例」下拉选择"));
        return;
    }

    m_cartDownloadQueue = items;
    m_cartBatchInProgress = true;
    m_cardDownloadVisited.clear();
    m_cardDownloadDetailTried.clear();

    // 勾选的资源已进入下载流程，从购物车里拿走（没勾的继续留着）
    for (const CartItem &item : items)
        CartManager::instance()->removeItem(item.info.source, item.info.id);

    NotificationManager::showInfo(this,
        tr("已提交 %1 个资源的下载任务，进度可以在任务栏里看").arg(items.size()));

    QTimer::singleShot(0, this, &MainWindow::processNextCartDownload);
}

void MainWindow::processNextCartDownload()
{
    if (m_cartDownloadQueue.isEmpty())
    {
        m_cartBatchInProgress = false;
        return;
    }

    const CartItem item = m_cartDownloadQueue.takeFirst();
    // 与列表页「一键下载」一致：按当前实例的版本 / 加载器挑兼容的最新正式版；
    // 整合包内部会忽略这两个参数（它有自己的版本与加载器）
    onCardDownloadRequested(item.info, item.contentType, 0,
                            m_currentInstanceVersion, m_currentInstanceLoader);

    if (m_cartDownloadQueue.isEmpty())
    {
        m_cartBatchInProgress = false;
        return;
    }
    // 隔开一点再处理下一个：每个资源都要先拉一次详情，太密会同时打满请求，
    // 也避免多个根资源的「前置去重」互相打断
    QTimer::singleShot(700, this, &MainWindow::processNextCartDownload);
}

namespace {

/** 实例加载器名（Fabric / Forge / NeoForge / Quilt）→ Modrinth 加载器标识 */
QString loaderFacetName(const QString &loader)
{
    const QString lower = loader.toLower();
    if (lower == QStringLiteral("fabric") || lower == QStringLiteral("quilt")
        || lower == QStringLiteral("forge") || lower == QStringLiteral("neoforge"))
        return lower;
    return QString();
}

} // namespace

void MainWindow::onQuickInstallModRequested(const QString &modKey)
{
    installQuickMod(modKey, false);
}

void MainWindow::installQuickMod(const QString &modKey, bool quiet)
{
    if (m_currentInstancePath.isEmpty())
    {
        if (!quiet)
            NotificationManager::showError(this, tr("请先选择一个实例，再安装模组"));
        return;
    }

    const QString loader = loaderFacetName(m_currentInstanceLoader);
    if (loader.isEmpty())
    {
        if (quiet)
            NotificationManager::showInfo(this,
                tr("当前实例是原版（未安装模组加载器），模组没法自动安装"));
        else
            NotificationManager::showError(this,
                tr("当前实例是原版（未安装模组加载器），无法加载模组。"
                   "请先给实例安装 Fabric / Forge / NeoForge 再使用该功能"));
        return;
    }

    // 按页面的需求选定要装的模组（Modrinth 项目 slug）
    QString slug;
    QString displayName;
    if (modKey == QLatin1String("shader_loader"))
    {
        // Iris 支持 Fabric / Quilt / NeoForge，Forge 上对应的是 Oculus
        const bool isForge = (loader == QLatin1String("forge"));
        slug = isForge ? QStringLiteral("oculus") : QStringLiteral("iris");
        displayName = isForge ? QStringLiteral("Oculus") : QStringLiteral("Iris Shaders");
    }
    else if (modKey == QLatin1String("projection"))
    {
        slug = QStringLiteral("litematica");
        displayName = QStringLiteral("Litematica");
    }
    else if (modKey == QLatin1String("replaymod"))
    {
        slug = QStringLiteral("replaymod");
        displayName = QStringLiteral("Replay Mod");
    }
    else if (modKey == QLatin1String("flashback"))
    {
        slug = QStringLiteral("flashback");
        displayName = QStringLiteral("Flashback");
    }
    else
    {
        return;
    }

    auto *api = new ModrinthAPI(this);
    api->setBaseUrl(McimHelper::modrinthApiBaseUrl());

    const QString gameVersion = m_currentInstanceVersion;
    const QString loaderLabel = m_currentInstanceLoader;
    // 兜底：装不成时带用户去下载页按名称自己挑（例如 NeoForge 上的第三方移植版本）
    const QString fallbackKeyword = displayName;

    connect(api, &ModrinthAPI::modDetailReceived, this,
        [this, api, loader, gameVersion, loaderLabel, displayName, fallbackKeyword, quiet](const ModInfo &detail)
    {
        api->deleteLater();

        // 装之前先确认真有适配当前实例的版本，避免把不兼容的 jar 塞进 mods 目录
        bool compatible = false;
        for (const ModVersionFile &vf : detail.versionFiles)
        {
            if (matchesLoader(vf, loader) && matchesGameVersion(vf, gameVersion))
            {
                compatible = true;
                break;
            }
        }
        if (!compatible)
        {
            if (quiet)
            {
                NotificationManager::showInfo(this,
                    tr("%1 暂无适配当前实例（%2 · %3）的版本，已跳过自动安装")
                        .arg(displayName, gameVersion, loaderLabel));
                return;
            }
            NotificationManager::showInfo(this,
                tr("%1 暂无适配当前实例（%2 · %3）的版本，已打开下载页，可挑选其它同类模组")
                    .arg(displayName, gameVersion, loaderLabel));
            showModDownloadPage();
            if (m_modDownloadPage)
                m_modDownloadPage->setSearchText(fallbackKeyword);
            return;
        }

        ModInfo target = detail;
        if (target.name.isEmpty())
            target.name = displayName;
        // 后续下载/前置递归由 onCardDownloadRequested 统一走「一键安装」流程（自带提示）
        onCardDownloadRequested(target, ContentType::Mod);
    });

    connect(api, &ModrinthAPI::modDetailFailed, this,
        [this, api, displayName, quiet](const QString &error)
    {
        api->deleteLater();
        if (quiet)
            NotificationManager::showInfo(this,
                tr("自动安装 %1 失败：%2").arg(displayName, error));
        else
            NotificationManager::showError(this,
                tr("获取 %1 信息失败：%2").arg(displayName, error));
    });

    api->fetchModDetail(slug);
}

void MainWindow::ensureProjectionModForDownload()
{
    if (m_currentInstancePath.isEmpty())
        return;
    // 实例里已经有投影模组（哪怕目录被手动删了）就不重复装
    if (SchematicDownloadTarget::hasProjectionMod(m_currentInstancePath))
        return;
    // 原版实例装不了模组：说明一声就好，别白跑一次安装
    if (loaderFacetName(m_currentInstanceLoader).isEmpty())
    {
        NotificationManager::showInfo(this,
            tr("当前实例是原版，投影模组装不上；投影文件仍会存进 schematics 文件夹，"
               "装好模组加载器后就能用"));
        return;
    }
    // 同一实例只自动尝试一次；装不上时手动入口还在「实例管理 → 投影」页
    if (m_projectionModAutoTried.contains(m_currentInstancePath))
        return;
    m_projectionModAutoTried.insert(m_currentInstancePath);
    NotificationManager::showInfo(this,
        tr("实例里还没有投影目录，正在自动安装投影模组（Litematica）…"));
    installQuickMod(QStringLiteral("projection"), true);
}

void MainWindow::onClipboardLinkDetected(const ClipboardLinkInfo &info)
{
    // 防重入：确认框 exec() 的嵌套事件循环期间，剪贴板若再次变化会
    // 递归叠加确认框导致点击结果异常，直接忽略重复触发。
    if (m_clipboardDialogOpen)
        return;
    m_clipboardDialogOpen = true;

    // 剪贴板变化通常发生在其它应用（浏览器等）中，软件此时可能在后台
    // 甚至最小化。先把主窗口带到前台，否则弹出框无法获得焦点而不交互。
    if (isMinimized())
        showNormal();
    show();
    raise();
    activateWindow();

    ContentTypeConfig config = ContentTypeConfig::getConfig(info.contentType);
    QString platformLabel = info.displayName;
    QString typeLabel = config.displayName;

    QString message = tr("检测到 %1 %2 链接，是否使用方块盒子打开？")
        .arg(platformLabel, typeLabel);

    AppMessageBox msgBox(this);
    msgBox.setWindowTitle(tr("方块盒子"));
    msgBox.setText(message);
    msgBox.setStandardButtons(AppMessageBox::Yes | AppMessageBox::No);
    msgBox.setDefaultButton(AppMessageBox::Yes);

    const int result = msgBox.exec();
    m_clipboardDialogOpen = false;

    if (result == AppMessageBox::Yes)
    {
        ModInfo modInfo;
        modInfo.source = info.source;
        modInfo.id = info.slug;
        modInfo.name = info.slug;

        if (info.contentType == ContentType::Mod)
        {
            showModDetailPage(modInfo, m_currentInstanceVersion, m_currentInstanceLoader);
        }
        else
        {
            showContentDetailPage(modInfo, info.contentType, QString(), QString(), true);
        }
    }
    else
    {
        // 记录已拒绝的链接，避免重复弹窗
        m_clipboardMonitor->addRejected(QApplication::clipboard()->text().trimmed());
    }
}

void MainWindow::reloadShortcuts()
{
  // 清除旧快捷键
  for (QShortcut *sc : m_shortcuts)
  {
    delete sc;
  }
  m_shortcuts.clear();

  // 默认按键绑定
  struct DefaultBinding
  {
    QString id;
    QString defaultKey;
  };

  QVector<DefaultBinding> defaults = {
    {"nav_home",        "Ctrl+1"},
    {"nav_resources",   "Ctrl+2"},
    {"nav_settings",    "Ctrl+3"},
    {"nav_ai",          "Ctrl+4"},
    {"search",          "Ctrl+F"},
    {"tasks",           "Ctrl+T"},
    {"instance_select", "Ctrl+E"},
    {"edition_switch",  "Ctrl+Shift+E"},
    {"back",            "Esc"},
    {"home",            "Home"},
    {"toggle_maximize", "F11"},
    {"quit",            "Ctrl+Q"},
    {"launch",          "Ctrl+L"},
    {"mod_download",    "Ctrl+D"},
    {"install_instance","Ctrl+I"},
    {"instance_manage", "Ctrl+M"},
    {"refresh",         "F5"},
  };

  // 从设置加载自定义绑定
  QMap<QString, QString> customBindings;
  QString jsonStr = SettingsManager::instance()->getProperty("keyBindings").toString();
  if (!jsonStr.isEmpty())
  {
    QJsonDocument doc = QJsonDocument::fromJson(jsonStr.toUtf8());
    if (doc.isArray())
    {
      QJsonArray arr = doc.array();
      for (const auto &val : arr)
      {
        QJsonObject obj = val.toObject();
        customBindings[obj["id"].toString()] = obj["key"].toString();
      }
    }
  }

  // 为每个 action 创建快捷键
  for (const auto &d : defaults)
  {
    QString key = customBindings.value(d.id, d.defaultKey);
    if (key.isEmpty())
    {
      continue;
    }

    QShortcut *sc = new QShortcut(QKeySequence(key), this);

    if (d.id == "nav_home")
    {
      connect(sc, &QShortcut::activated, this, [this]() { onParentNavClicked(0); });
    }
    else if (d.id == "nav_resources")
    {
      connect(sc, &QShortcut::activated, this, [this]() { onParentNavClicked(1); });
    }
    else if (d.id == "nav_settings")
    {
      connect(sc, &QShortcut::activated, this, [this]() { onParentNavClicked(2); });
    }
    else if (d.id == "nav_ai")
    {
      connect(sc, &QShortcut::activated, this, [this]() { onParentNavClicked(3); });
    }
    else if (d.id == "search")
    {
      connect(sc, &QShortcut::activated, this, &MainWindow::onSearchClicked);
    }
    else if (d.id == "tasks")
    {
      connect(sc, &QShortcut::activated, this, &MainWindow::onShowTaskListPageRequested);
    }
    else if (d.id == "instance_select")
    {
      connect(sc, &QShortcut::activated, this, &MainWindow::onInstanceSelectClicked);
    }
    else if (d.id == "edition_switch")
    {
      connect(sc, &QShortcut::activated, this, &MainWindow::openEditionSwitchDialog);
    }
    else if (d.id == "back")
    {
      connect(sc, &QShortcut::activated, this, &MainWindow::onTopBarBackClicked);
    }
    else if (d.id == "home")
    {
      connect(sc, &QShortcut::activated, this, &MainWindow::onBackToMain);
    }
    else if (d.id == "toggle_maximize")
    {
      connect(sc, &QShortcut::activated, this, &MainWindow::toggleMaximized);
    }
    else if (d.id == "quit")
    {
      connect(sc, &QShortcut::activated, this, &MainWindow::close);
    }
    else if (d.id == "launch")
    {
      connect(sc, &QShortcut::activated, this, qOverload<>(&MainWindow::onLaunchGameClicked));
    }
    else if (d.id == "mod_download")
    {
      connect(sc, &QShortcut::activated, this, [this]() { showModDownloadPage(); });
    }
    else if (d.id == "install_instance")
    {
      connect(sc, &QShortcut::activated, this, [this]() {
        ensurePageInitialized(PageIndex::InstallInstancePage);
        restoreSideBarWithSubNav(1, 0);
        m_topBar->setTitle(tr("资源>安装新实例"));
        animatedSwitchToPage(PageIndex::InstallInstancePage);
      });
    }
    else if (d.id == "instance_manage")
    {
      connect(sc, &QShortcut::activated, this, &MainWindow::onInstanceSettingsClicked);
    }
    else if (d.id == "refresh")
    {
      connect(sc, &QShortcut::activated, this, &MainWindow::onRefreshClicked);
    }

    m_shortcuts.append(sc);
  }
  setShortcutsEnabled(!UiLayoutStore::instance()->isEditMode());
}

void MainWindow::setShortcutsEnabled(bool enabled)
{
  // 编辑模式下快捷键一律禁用，避免捕获绑定的收尾动作把快捷键又打开
  const bool effective = enabled && !UiLayoutStore::instance()->isEditMode();
  for (QShortcut *sc : m_shortcuts)
  {
    sc->setEnabled(effective);
  }
}

void MainWindow::applyEditModeLock(bool enabled)
{
  // 编辑模式：只有首页和更多页仍然可点（它们自己的编辑过滤器会把点击变成选中），
  // 其它页面、任务栏、悬浮助手和快捷键都锁住；子导航面板保留下来用于编辑它的顺序，
  // 面板自己会锁住搜索框、收起按钮和正常跳转。
  if (enabled)
  {
    // 进入编辑模式时把可能还在的文件拖放覆盖层收掉，编辑期间也不接收文件
    if (m_dropOverlay && m_dropOverlay->isActive())
      m_dropOverlay->deactivate();
    m_pendingDropItems.clear();
    m_dropTargetInstance.clear();
  }
  if (m_stackedWidget)
  {
    const int homeIndex = static_cast<int>(PageIndex::HomePage);
    const int moreIndex = static_cast<int>(PageIndex::MorePageIndex);
    for (int i = 0; i < m_stackedWidget->count(); ++i)
    {
      QWidget *page = m_stackedWidget->widget(i);
      if (!page)
        continue;
      const bool editablePage = (i == homeIndex || i == moreIndex);
      page->setEnabled(!enabled || editablePage);
    }
  }
  if (m_taskBar)
    m_taskBar->setEnabled(!enabled);
  if (m_gameFloatingIcon)
    m_gameFloatingIcon->setEnabled(!enabled);
  if (m_subNavPanel)
  {
    if (enabled)
    {
      const bool panelShown = m_subNavPanel->currentParentIndex() >= 0;
      m_subNavShownForEdit = false;
      // 本来没展开、但当前确实停在资源 / 设置 / 实例管理的子导航页时，临时展开方便排顺序
      const int currentPage = m_stackedWidget ? m_stackedWidget->currentIndex() : -1;
      const bool onSubnavParentPage =
          (m_lastSidebarIndex == 1
           && currentPage == static_cast<int>(PageIndex::ResourcesPage))
          || (m_lastSidebarIndex == 2
              && (currentPage == static_cast<int>(PageIndex::SettingsPage)
                  || currentPage == static_cast<int>(PageIndex::PluginPage)))
          || (m_lastSidebarIndex == 4
              && currentPage == static_cast<int>(PageIndex::InstanceManagePage));
      if (!panelShown && onSubnavParentPage && m_sideBar && m_sideBar->isVisible())
      {
        m_subNavPanel->showForParent(m_lastSidebarIndex, false);
        m_subNavShownForEdit = true;
      }
    }
    else if (m_subNavShownForEdit)
    {
      m_subNavPanel->hidePanel();
      m_subNavShownForEdit = false;
    }
  }
  setShortcutsEnabled(!enabled);
}


