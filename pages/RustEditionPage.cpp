/**
 * @file   RustEditionPage.cpp
 * @brief  Rust 版（Horizon）页面实现
 * @author BlockBox Team
 * @date   2026-12-05
 */
#include "RustEditionPage.h"

#include "RustInstanceWorkspacePage.h"

#include <QApplication>
#include <QClipboard>
#include <QColor>
#include <QComboBox>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QStringList>
#include <QTextCursor>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

#include "components/AppInputDialog.h"
#include "components/AppMessageBox.h"
#include "components/LaunchLogDialog.h"
#include "components/NotificationManager.h"
#include "components/OutlinedLabel.h"
#include "components/WebLoginWindow.h"
#include "pages/settings/RustInstanceSettingsPage.h"
#include "pages/settings/StarlingSettingsPage.h"
#include "pages/settings/StarlingResourcesPage.h"
#include "platform.h"
#include "utils/DownloadTaskManager.h"
#include "utils/IconHelper.h"
#include "utils/QuickLaunchManager.h"
#include "utils/SettingsManager.h"
#include "utils/ThemeManager.h"
#include "utils/horizon/HorizonCatalog.h"
#include "utils/horizon/HorizonAndroidApp.h"
#include "utils/horizon/HorizonGameInstaller.h"
#include "utils/horizon/HorizonHealth.h"
#include "utils/horizon/HorizonInstallFlow.h"
#include "utils/horizon/HorizonInstanceManager.h"
#include "utils/horizon/HorizonPaths.h"
#include "utils/horizon/HorizonRuntimeService.h"
#include "utils/horizon/HorizonSession.h"

namespace {

const char *kMinecraftDirKey = "horizon/minecraftDir";
const char *kLastBuildKey = "horizon/lastBuild";
const char *kLastInstanceKey = "horizon/lastInstance";

QString badgeStyle(const QColor &tone, const QColor &textLight, const QColor &textDark, int bgAlpha)
{
    const bool dark = (ThemeManager::instance()->currentTheme() == ThemeManager::DarkTheme);
    return QStringLiteral(
               "QLabel { background-color: rgba(%1, %2, %3, %4); color: %5;"
               " border: 1px solid rgba(%1, %2, %3, %6); border-radius: 8px;"
               " padding: 1px 8px; font-size: 11px; font-weight: 600; }")
        .arg(tone.red())
        .arg(tone.green())
        .arg(tone.blue())
        .arg(dark ? bgAlpha + 24 : bgAlpha)
        .arg((dark ? textDark : textLight).name())
        .arg(dark ? 150 : 110);
}

QPushButton *makeButton(QWidget *parent, const QString &text, bool primary)
{
    auto *button = new QPushButton(text, parent);
    button->setObjectName(primary ? QStringLiteral("appDialogBtnPrimary")
                                  : QStringLiteral("appDialogBtn"));
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

/** Rust 版默认图标（快捷方式图标用，尺寸给大一点方便桌面缩放着陆） */
QPixmap rustBadgePixmap(int size = 192)
{
    return IconHelper::loadColoredIcon(QStringLiteral(":/Images/Icons/edition_rust.svg"),
                                       QColor(QStringLiteral("#EA580C")), size)
        .pixmap(size, size);
}

bool looksLikeMinecraftDir(const QString &path)
{
    if (path.isEmpty() || !QFileInfo(path).isDir())
        return false;

    const QDir versions(path + QStringLiteral("/versions"));
    if (!versions.exists())
        return false;

    const QFileInfoList dirs = versions.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo &dir : dirs) {
        const QFileInfoList jars = QDir(dir.absoluteFilePath())
                                       .entryInfoList({QStringLiteral("*.jar")}, QDir::Files);
        if (!jars.isEmpty())
            return true;
    }
    return false;
}

} // namespace

RustEditionPage::RustEditionPage(QWidget *parent)
    : QWidget(parent)
{
    m_runtime = HorizonRuntimeService::instance();
    m_catalog = HorizonCatalog::instance();
    m_installer = HorizonGameInstaller::instance();
    m_instances = HorizonInstanceManager::instance();
    m_session = HorizonSession::instance();
    m_flow = HorizonInstallFlow::instance();

    buildUi();

    // 安装新实例的流水线：步骤 / 总进度 / 日志 / 结束
    connect(m_flow, &HorizonInstallFlow::stepChanged, this, &RustEditionPage::onFlowStepChanged);
    connect(m_flow, &HorizonInstallFlow::progressChanged, this, &RustEditionPage::onFlowProgress);
    connect(m_flow, &HorizonInstallFlow::logLine, this, &RustEditionPage::appendLog);
    connect(m_flow, &HorizonInstallFlow::finished, this, &RustEditionPage::onFlowFinished);

    connect(m_runtime, &HorizonRuntimeService::stateChanged, this, &RustEditionPage::onRuntimeStateChanged);
    connect(m_runtime, &HorizonRuntimeService::latestChanged, this, &RustEditionPage::onRuntimeLatestChanged);
    connect(m_runtime, &HorizonRuntimeService::installProgress, this, &RustEditionPage::onRuntimeProgress);
    connect(m_runtime, &HorizonRuntimeService::installFinished, this, &RustEditionPage::onRuntimeInstallFinished);
    connect(m_runtime, &HorizonRuntimeService::logLine, this, &RustEditionPage::appendLog);

    connect(m_catalog, &HorizonCatalog::fetchedChanged, this, &RustEditionPage::refreshBuildCombo);
    connect(m_catalog, &HorizonCatalog::fetchedChanged, this, &RustEditionPage::refreshUpdateHint);
    // 实例管理页点「升级」时清单可能还没拉过：拿到清单后接着升级
    connect(m_catalog, &HorizonCatalog::fetchedChanged, this, [this]() {
        if (!m_pendingCatalogUpgrade)
            return;
        m_pendingCatalogUpgrade = false;
        const QString instanceId = m_pendingUpdateInstanceId;
        m_pendingUpdateInstanceId.clear();
        if (m_instances->instanceById(instanceId).id.isEmpty()) {
            emit instanceUpgradeFinished(instanceId, false, tr("这个实例已经不存在了。"));
            return;
        }
        const HorizonCatalogRelease newest = m_catalog->newest();
        if (newest.tag.isEmpty()) {
            const QString message = tr("读不到版本清单，检查一下网络或镜像设置。");
            NotificationManager::showError(this, message);
            emit instanceUpgradeFinished(instanceId, false, message);
            return;
        }
        startInstanceUpgrade(instanceId, newest.tag);
    });
    connect(m_catalog, &HorizonCatalog::fetchFailed, this, [this](const QString &message) {
        if (isAndroidMode()) {
            refreshAndroidUi();
            return;
        }
        m_buildStatus->setText(message);
        updateActionState();
        if (m_pendingCatalogUpgrade) {
            m_pendingCatalogUpgrade = false;
            const QString instanceId = m_pendingUpdateInstanceId;
            m_pendingUpdateInstanceId.clear();
            NotificationManager::showError(this, message);
            emit instanceUpgradeFinished(instanceId, false, message);
        }
    });

    connect(m_installer, &HorizonGameInstaller::progress, this, &RustEditionPage::onBuildProgress);
    connect(m_installer, &HorizonGameInstaller::installFinished, this, &RustEditionPage::onBuildInstalled);

    connect(m_instances, &HorizonInstanceManager::changed, this, &RustEditionPage::refreshInstanceCombo);
    connect(m_instances, &HorizonInstanceManager::changed,
            this, &RustEditionPage::onInstanceManagerChanged);

    connect(m_session, &HorizonSession::accountChanged, this, &RustEditionPage::onAccountChanged);
    connect(m_session, &HorizonSession::signInCodeReady, this, &RustEditionPage::onSignInCode);
    connect(m_session, &HorizonSession::signInFinished, this, &RustEditionPage::onSignInFinished);
    connect(m_session, &HorizonSession::prepareLog, this, &RustEditionPage::onPrepareLog);
    connect(m_session, &HorizonSession::prepareFinished, this, &RustEditionPage::onPrepareFinished);
    connect(m_session, &HorizonSession::gameLog, this, &RustEditionPage::appendLog);
    connect(m_session, &HorizonSession::gameStarted, this, &RustEditionPage::onGameStarted);
    connect(m_session, &HorizonSession::gameStopped, this, &RustEditionPage::onGameStopped);
    connect(m_session, &HorizonSession::errorOccurred, this, [this](const QString &message) {
        NotificationManager::showError(this, message);
        appendLog(message);
        // 启动失败（运行时 / 版本 / 资源 / 账号没齐，或进程起不来）也要落到那条启动任务上，
        // 否则任务卡片会一直停在「启动中」，玩家只能从弹窗里回忆失败原因
        if (!m_launchTaskInstanceId.isEmpty()) {
            emit launchTaskFailed(m_launchTaskInstanceId, m_launchTaskInstanceName, message);
            resetLaunchTask();
        }
        updateActionState();
    });

    // 安卓端：界面和电脑版是同一套，状态、下载进度与安装结果来自社区移植版（Starling）
    if (isAndroidMode()) {
        auto *port = HorizonAndroidAppService::instance();
        connect(port, &HorizonAndroidAppService::stateChanged, this,
                &RustEditionPage::refreshAndroidUi);
        connect(port, &HorizonAndroidAppService::releaseFailed, this,
                [this](const QString &message) {
                    if (m_updateHint) {
                        m_updateHint->setText(message);
                        m_updateHint->show();
                    }
                    appendLog(message);
                    refreshAndroidUi();
                });
        connect(port, &HorizonAndroidAppService::downloadProgress, this,
                [this](qint64 received, qint64 total) {
                    if (m_runtimeProgressBar) {
                        m_runtimeProgressBar->setVisible(true);
                        if (total > 0) {
                            m_runtimeProgressBar->setRange(0, 100);
                            m_runtimeProgressBar->setValue(
                                static_cast<int>(received * 100 / total));
                        } else {
                            m_runtimeProgressBar->setRange(0, 0);
                        }
                    }
                    const QString progressText =
                        total > 0
                            ? tr("正在打开内置 Rust 版：%1 / %2")
                                  .arg(HorizonPaths::humanSize(received),
                                       HorizonPaths::humanSize(total))
                            : tr("正在打开内置 Rust 版…");
                    if (m_runtimeProgressLabel) {
                        m_runtimeProgressLabel->setText(progressText);
                        m_runtimeProgressLabel->show();
                    }
                    if (m_updateHint) {
                        m_updateHint->setText(progressText);
                        m_updateHint->show();
                    }
                    if (m_flowStatus)
                        m_flowStatus->setText(progressText);
                });
        connect(port, &HorizonAndroidAppService::installFinished, this,
                [this](bool ok, const QString &message) {
                    if (m_runtimeProgressBar)
                        m_runtimeProgressBar->hide();
                    if (m_runtimeProgressLabel)
                        m_runtimeProgressLabel->hide();
                    if (ok)
                        NotificationManager::showSuccess(this, message);
                    else
                        NotificationManager::showError(this, message);
                    if (m_updateHint) {
                        m_updateHint->setText(message);
                        m_updateHint->setVisible(!ok);
                    }
                    appendLog(message);
                    refreshAndroidUi();
                });
    }

    refresh();
}

bool RustEditionPage::isAndroidMode()
{
    return HorizonAndroidApp::isAndroidRuntime();
}

bool RustEditionPage::isSupportedOnThisPlatform()
{
    // 安卓上没有官方桌面包，但社区移植版（Starling）能在手机上真跑起来，
    // 所以对用户来说「安卓端支持 Rust 版」成立，页面走移植版分支。
    if (isAndroidMode())
        return true;
    return HorizonPaths::isSupportedPlatform() && HorizonPaths::hasPlatformBuild();
}

void RustEditionPage::buildUi()
{
    QVBoxLayout *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);

    m_sectionStack = new QStackedWidget(this);
    m_sectionStack->setObjectName(QStringLiteral("rustSectionStack"));
    outer->addWidget(m_sectionStack);

    // 每个侧边栏子项对应一个独立分区，切换时不互相影响滚动位置
    for (int i = 0; i <= static_cast<int>(Section::Settings); ++i)
        m_sectionStack->addWidget(new QWidget(m_sectionStack));

    buildOverviewSection();
    buildBuildsSection();
    buildAccountSection();
    buildLogsSection();
    buildContentSection();
    buildSettingsSection();

    m_sectionStack->setCurrentIndex(0);
}

QVBoxLayout *RustEditionPage::createSectionContent(const QString &title, const QString &subtitle,
                                                    QWidget *page)
{
    QVBoxLayout *outer = new QVBoxLayout(page);
    outer->setContentsMargins(0, 0, 0, 0);

    QScrollArea *scroll = new QScrollArea(page);
    scroll->setObjectName(QStringLiteral("rustEditionScroll"));
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setStyleSheet(QStringLiteral(
        "QScrollArea#rustEditionScroll { background: transparent; border: none; }"
        "QScrollArea#rustEditionScroll > QWidget > QWidget { background: transparent; }"));

    QWidget *content = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(content);
    layout->setContentsMargins(32, 24, 32, 24);
    layout->setSpacing(14);

    OutlinedLabel *titleLabel = new OutlinedLabel(title, content);
    titleLabel->setObjectName(QStringLiteral("sectionTitle"));
    layout->addWidget(titleLabel);

    QLabel *subtitleLabel = new QLabel(subtitle, content);
    subtitleLabel->setObjectName(QStringLiteral("sectionSubtitle"));
    subtitleLabel->setWordWrap(true);
    layout->addWidget(subtitleLabel);

    scroll->setWidget(content);
    outer->addWidget(scroll);
    return layout;
}

void RustEditionPage::buildOverviewSection()
{
    QWidget *page = m_sectionStack->widget(static_cast<int>(Section::Overview));
    const QString overviewSubtitle =
        isAndroidMode()
            ? tr("手机端的 Rust 版本体和启动器已经内置在方块盒子里（Starling/Sunrise 引擎，"
                 "原名 Horizon Android）：打开它就能管理实例、账号、存档、模组、皮肤和设置。")
            : tr("Rust 版是社区用 Rust 重写的《我的世界》（Horizon），内容对应 Java 版 26.3。"
                 "首页已经和 Java 版一致；装版本走「资源 → 安装新实例」，登录在顶栏账户卡，"
                 "日志与存档在「实例管理」的实例卡片里，这一页是控制台总览。");
    QVBoxLayout *layout = createSectionContent(tr("Rust 版"), overviewSubtitle, page);
    QWidget *content = layout->parentWidget();

    QHBoxLayout *badgeRow = new QHBoxLayout();
    badgeRow->setContentsMargins(0, 0, 0, 0);
    badgeRow->setSpacing(8);

    m_runtimeBadge = new QLabel(content);
    m_runtimeBadge->setObjectName(QStringLiteral("editionBadgeRuntime"));
    badgeRow->addWidget(m_runtimeBadge);

    m_buildBadge = new QLabel(content);
    m_buildBadge->setObjectName(QStringLiteral("editionBadgeBuild"));
    badgeRow->addWidget(m_buildBadge);

    m_accountBadge = new QLabel(content);
    m_accountBadge->setObjectName(QStringLiteral("editionBadgeAccount"));
    badgeRow->addWidget(m_accountBadge);

    badgeRow->addStretch();
    layout->addLayout(badgeRow);

    // ── 当前实例（首页启动入口）──
    QWidget *activeCard = createCard(
        tr("当前实例"),
        isAndroidMode()
            ? tr("手机版 Rust 版就是这里的当前实例：先安装或更新，再一键启动；"
                 "它的版本、资源、账号与存档由 Starling 自己管理。")
            : tr("选好实例、启动前体检，然后直接进游戏；实例的版本、资源与存档都在独立页面里管理。"),
        content);
    auto *activeLayout = static_cast<QVBoxLayout *>(activeCard->layout());

    QHBoxLayout *activeTitleRow = new QHBoxLayout();
    activeTitleRow->setContentsMargins(0, 0, 0, 0);
    activeTitleRow->setSpacing(8);
    m_activeName = new QLabel(tr("还没有实例"), activeCard);
    m_activeName->setObjectName(QStringLiteral("editionInfoTitle"));
    activeTitleRow->addWidget(m_activeName);

    m_activeState = new QLabel(activeCard);
    m_activeState->setObjectName(QStringLiteral("editionInfoText"));
    activeTitleRow->addWidget(m_activeState);
    activeTitleRow->addStretch();

    m_instanceListBtn = makeButton(activeCard, tr("全部实例"), false);
    connect(m_instanceListBtn, &QPushButton::clicked, this, [this]() {
        emit instanceListRequested();
    });
    activeTitleRow->addWidget(m_instanceListBtn);
    activeLayout->addLayout(activeTitleRow);

    m_activeMeta = new QLabel(activeCard);
    m_activeMeta->setObjectName(QStringLiteral("editionInfoText"));
    m_activeMeta->setWordWrap(true);
    activeLayout->addWidget(m_activeMeta);

    m_updateHint = new QLabel(activeCard);
    m_updateHint->setObjectName(QStringLiteral("editionInfoText"));
    m_updateHint->setWordWrap(true);
    m_updateHint->hide();
    activeLayout->addWidget(m_updateHint);

    QHBoxLayout *activeButtons = new QHBoxLayout();
    activeButtons->setContentsMargins(0, 4, 0, 0);
    activeButtons->setSpacing(10);

    m_launchActiveBtn = makeButton(activeCard, tr("启动游戏"), true);
    connect(m_launchActiveBtn, &QPushButton::clicked, this,
            &RustEditionPage::launchActiveInstance);
    activeButtons->addWidget(m_launchActiveBtn);

    m_stopActiveBtn = makeButton(activeCard, tr("停止游戏"), false);
    connect(m_stopActiveBtn, &QPushButton::clicked, this, [this]() {
        m_session->stopGame();
        appendLog(tr("正在结束游戏…"));
    });
    m_stopActiveBtn->hide();
    activeButtons->addWidget(m_stopActiveBtn);

    m_healthBtn = makeButton(activeCard, tr("启动前体检"), false);
    connect(m_healthBtn, &QPushButton::clicked, this, [this]() { runHealthCheck(); });
    activeButtons->addWidget(m_healthBtn);

    m_shortcutBtn = makeButton(activeCard, tr("发送快捷方式到桌面"), false);
    m_shortcutBtn->setToolTip(tr("在桌面（手机上是手机桌面）生成一个快捷方式，点它直接启动这个实例"));
    connect(m_shortcutBtn, &QPushButton::clicked, this, &RustEditionPage::sendActiveShortcut);
    activeButtons->addWidget(m_shortcutBtn);

    m_checkUpdateBtn = makeButton(activeCard, tr("检查更新"), false);
    connect(m_checkUpdateBtn, &QPushButton::clicked, this, &RustEditionPage::checkForUpdates);
    activeButtons->addWidget(m_checkUpdateBtn);

    activeButtons->addStretch();
    activeLayout->addLayout(activeButtons);

    m_updateBtn = makeButton(activeCard, tr("升级到最新版"), false);
    connect(m_updateBtn, &QPushButton::clicked, this, &RustEditionPage::updateActiveInstance);
    m_updateBtn->hide();
    activeLayout->addWidget(m_updateBtn);

    m_rollbackBtn = makeButton(activeCard, tr("回滚上一版"), false);
    connect(m_rollbackBtn, &QPushButton::clicked, this, &RustEditionPage::rollbackActiveInstance);
    m_rollbackBtn->hide();
    activeLayout->addWidget(m_rollbackBtn);

    layout->addWidget(activeCard);

    // ── 快捷入口：把左侧的独立页面摆出来，少走一步侧边栏 ──
    QWidget *quickCard = createCard(tr("快捷入口"), QString(), content);
    auto *quickLayout = static_cast<QVBoxLayout *>(quickCard->layout());
    QHBoxLayout *quickRow = new QHBoxLayout();
    quickRow->setContentsMargins(0, 0, 0, 0);
    quickRow->setSpacing(10);

    auto addQuick = [&](const QString &text, Section section) {
        QPushButton *btn = makeButton(quickCard, text, false);
        connect(btn, &QPushButton::clicked, this, [this, section]() {
            if (isAndroidMode() && section == Section::Account) {
                emit accountManagementRequested();
                return;
            }
            showSection(section);
            emit sectionChanged(static_cast<int>(section));
        });
        quickRow->addWidget(btn);
    };
    // 这些入口进实例工作区：左侧有子导航，可直接管设置 / 资源 / 日志
    auto addWorkspaceQuick = [&](const QString &text, int tab) {
        QPushButton *btn = makeButton(quickCard, text, false);
        connect(btn, &QPushButton::clicked, this, [this, tab]() {
            QString id = activeInstanceId();
            if (id.isEmpty())
                id = m_instances->activeInstanceId();
            emit instanceWorkspaceRequested(id, tab);
        });
        quickRow->addWidget(btn);
    };
    addQuick(isAndroidMode() ? tr("版本与资源") : tr("安装新实例"), Section::Builds);
    addQuick(isAndroidMode() ? tr("账户管理") : tr("账号与登录"), Section::Account);
    addWorkspaceQuick(tr("日志与诊断"), RustInstanceWorkspacePage::Logs);
    addWorkspaceQuick(tr("存档与内容"), RustInstanceWorkspacePage::Saves);
    addWorkspaceQuick(tr("实例设置"), RustInstanceWorkspacePage::Settings);

    QPushButton *instancesBtn = makeButton(quickCard, tr("实例管理"), false);
    connect(instancesBtn, &QPushButton::clicked, this, [this]() { emit instanceListRequested(); });
    quickRow->addWidget(instancesBtn);
    quickRow->addStretch();
    quickLayout->addLayout(quickRow);
    layout->addWidget(quickCard);

    // ── 实例快速切换与启动 ──
    QWidget *instanceCard = createCard(
        tr("实例与启动"),
        isAndroidMode()
            ? tr("Rust 版的配置就是内置引擎里的 Profile：每个配置有独立的存档、模组和"
                 "资源包，方块盒子可以在这里新建、切换和删除配置。")
            : tr("每个实例一套存档与设置，版本本体共享，不会重复占几个 G。"),
        content);
    auto *instanceLayout = static_cast<QVBoxLayout *>(instanceCard->layout());

    QHBoxLayout *instanceRow = new QHBoxLayout();
    instanceRow->setContentsMargins(0, 0, 0, 0);
    instanceRow->setSpacing(10);

    m_instanceCombo = new QComboBox(instanceCard);
    m_instanceCombo->setMinimumWidth(240);
    instanceRow->addWidget(m_instanceCombo, 1);
    connect(m_instanceCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        if (isAndroidMode()) {
            bool ok = false;
            const quint32 profile = m_instanceCombo->currentData().toString().toUInt(&ok);
            if (ok) {
                QString error;
                if (!HorizonAndroidApp::selectProfile(profile, &error))
                    NotificationManager::showError(this, error);
                emit instanceChanged(QString::number(profile));
                refreshAndroidUi();
            }
            return;
        }
        const QString id = selectedInstanceId();
        if (!id.isEmpty()) {
            SettingsManager::instance()->setProperty(kLastInstanceKey, id);
            m_instances->setActiveInstanceId(id);
            emit instanceChanged(id);
        }
        updateInstanceDetail();
        refreshActiveInstance();
        updateActionState();
    });

    m_newInstanceBtn = makeButton(instanceCard, tr("新建实例"), false);
    connect(m_newInstanceBtn, &QPushButton::clicked, this, &RustEditionPage::createInstance);
    instanceRow->addWidget(m_newInstanceBtn);

    m_renameInstanceBtn = makeButton(instanceCard, tr("重命名"), false);
    connect(m_renameInstanceBtn, &QPushButton::clicked, this, &RustEditionPage::renameInstance);
    instanceRow->addWidget(m_renameInstanceBtn);

    m_deleteInstanceBtn = makeButton(instanceCard, tr("删除"), false);
    connect(m_deleteInstanceBtn, &QPushButton::clicked, this, &RustEditionPage::deleteInstance);
    instanceRow->addWidget(m_deleteInstanceBtn);

    m_openInstanceBtn = makeButton(instanceCard, tr("打开目录"), false);
    connect(m_openInstanceBtn, &QPushButton::clicked, this, &RustEditionPage::openInstanceFolder);
    instanceRow->addWidget(m_openInstanceBtn);

    m_setTagBtn = makeButton(instanceCard, tr("用选中版本"), false);
    m_setTagBtn->setToolTip(tr("把当前选中的游戏版本设为这个实例使用的版本"));
    connect(m_setTagBtn, &QPushButton::clicked, this, &RustEditionPage::switchInstanceTag);
    instanceRow->addWidget(m_setTagBtn);
    instanceLayout->addLayout(instanceRow);

    m_instanceInfo = new QLabel(instanceCard);
    m_instanceInfo->setObjectName(QStringLiteral("editionInfoText"));
    m_instanceInfo->setWordWrap(true);
    instanceLayout->addWidget(m_instanceInfo);

    QHBoxLayout *launchRow = new QHBoxLayout();
    launchRow->setContentsMargins(0, 6, 0, 0);
    launchRow->setSpacing(10);

    m_launchBtn = makeButton(instanceCard, tr("启动游戏"), true);
    connect(m_launchBtn, &QPushButton::clicked, this, &RustEditionPage::launchGame);
    launchRow->addWidget(m_launchBtn);

    m_stopBtn = makeButton(instanceCard, tr("停止游戏"), false);
    connect(m_stopBtn, &QPushButton::clicked, this, [this]() {
        m_session->stopGame();
        appendLog(tr("正在结束游戏…"));
    });
    m_stopBtn->hide();
    launchRow->addWidget(m_stopBtn);

    m_launchStatus = new QLabel(instanceCard);
    m_launchStatus->setObjectName(QStringLiteral("editionInfoText"));
    m_launchStatus->setWordWrap(true);
    launchRow->addWidget(m_launchStatus, 1);
    instanceLayout->addLayout(launchRow);

    layout->addWidget(instanceCard);

    // ── 底部按钮 ──
    QHBoxLayout *actions = new QHBoxLayout();
    actions->setContentsMargins(0, 6, 0, 0);
    actions->setSpacing(10);

    QPushButton *docsBtn = new QPushButton(tr("了解 Horizon"), content);
    docsBtn->setObjectName(QStringLiteral("appDialogBtn"));
    docsBtn->setCursor(Qt::PointingHandCursor);
    docsBtn->setToolTip(tr("在浏览器打开 Horizon 官方站点"));
    connect(docsBtn, &QPushButton::clicked, this, []() {
        QDesktopServices::openUrl(
            isAndroidMode() ? QUrl(HorizonAndroidApp::releasesPageUrl())
                            : QUrl(QStringLiteral("https://playhorizon.dev/")));
    });
    actions->addWidget(docsBtn);

    QPushButton *dataBtn = new QPushButton(tr("打开数据目录"), content);
    dataBtn->setObjectName(QStringLiteral("appDialogBtn"));
    dataBtn->setCursor(Qt::PointingHandCursor);
    connect(dataBtn, &QPushButton::clicked, this, []() {
        QDir().mkpath(HorizonPaths::dataRoot());
        QDesktopServices::openUrl(QUrl::fromLocalFile(HorizonPaths::dataRoot()));
    });
    actions->addWidget(dataBtn);

    actions->addStretch();

    QPushButton *backBtn = new QPushButton(tr("切回 Java 版"), content);
    backBtn->setObjectName(QStringLiteral("appDialogBtnPrimary"));
    backBtn->setCursor(Qt::PointingHandCursor);
    connect(backBtn, &QPushButton::clicked, this, &RustEditionPage::backToJavaRequested);
    actions->addWidget(backBtn);

    layout->addLayout(actions);
    layout->addStretch();
}

void RustEditionPage::buildBuildsSection()
{
    QWidget *page = m_sectionStack->widget(static_cast<int>(Section::Builds));
    const QString buildsSubtitle =
        isAndroidMode()
            ? tr("这里的版本和 26.3 资源都属于方块盒子内置的 Starling / Sunrise 引擎，不需要另外安装手机版。"
                 "资源准备由内置引擎完成，准备好后所有 Rust 版配置共用。")
            : tr("给新实例起个名字、选好版本，点「安装」就行：方块盒子会依次装好官方运行时、"
                 "游戏版本，把 26.3 的资源准备到位，最后自动建好实例。"
                 "已经装好的步骤会自动跳过，装到一半中断了也能接着装。");
    QVBoxLayout *layout = createSectionContent(
        isAndroidMode() ? tr("版本与资源") : tr("安装新实例"), buildsSubtitle, page);
    QWidget *content = layout->parentWidget();

    if (isAndroidMode()) {
        // 安卓端不再摆一套电脑版的安装表单，换成内置引擎的版本与资源状态。
        layout->addWidget(new StarlingResourcesPage(content));
    }

    // ── 安装表单：与 Java 版安装实例页同一套样式（loaderTopCard）──
    QFrame *formCard = new QFrame(content);
    formCard->setObjectName(QStringLiteral("loaderTopCard"));
    formCard->setAttribute(Qt::WA_StyledBackground, true);
    auto *formLayout = new QVBoxLayout(formCard);
    formLayout->setContentsMargins(18, 16, 18, 16);
    formLayout->setSpacing(12);

    // ① 实例名称 + 安装按钮
    QHBoxLayout *nameRow = new QHBoxLayout();
    nameRow->setContentsMargins(0, 0, 0, 0);
    nameRow->setSpacing(12);

    QLabel *nameLabel = new QLabel(tr("实例名称:"), formCard);
    nameLabel->setObjectName(QStringLiteral("loaderSectionLabel"));
    nameRow->addWidget(nameLabel);

    m_instanceNameEdit = new QLineEdit(formCard);
    m_instanceNameEdit->setObjectName(QStringLiteral("loaderInstanceNameEdit"));
    m_instanceNameEdit->setPlaceholderText(tr("给新实例起个名字，例如「Rust 版生存」"));
    m_instanceNameEdit->setText(defaultInstanceName());
    nameRow->addWidget(m_instanceNameEdit, 1);

    m_installFlowBtn = new QPushButton(tr("安装"), formCard);
    m_installFlowBtn->setObjectName(QStringLiteral("installButton"));
    m_installFlowBtn->setCursor(Qt::PointingHandCursor);
    m_installFlowBtn->setMinimumWidth(104);
    connect(m_installFlowBtn, &QPushButton::clicked, this, &RustEditionPage::startInstallFlow);
    nameRow->addWidget(m_installFlowBtn);
    formLayout->addLayout(nameRow);

    // ② 版本 + 我的世界游戏版本
    QHBoxLayout *pickRow = new QHBoxLayout();
    pickRow->setContentsMargins(0, 0, 0, 0);
    pickRow->setSpacing(12);

    QLabel *buildLabel = new QLabel(tr("版本:"), formCard);
    buildLabel->setObjectName(QStringLiteral("loaderSectionLabel"));
    pickRow->addWidget(buildLabel);

    m_buildCombo = new QComboBox(formCard);
    m_buildCombo->setObjectName(QStringLiteral("rustInstallBuildCombo"));
    m_buildCombo->setMinimumWidth(320);
    m_buildCombo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    connect(m_buildCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        SettingsManager::instance()->setProperty(kLastBuildKey, selectedBuildTag());
        updateBuildDetail();
        updateActionState();
        refreshFlowUi();
    });
    pickRow->addWidget(m_buildCombo, 1);

    QLabel *mcLabel = new QLabel(tr("我的世界游戏版本:"), formCard);
    mcLabel->setObjectName(QStringLiteral("loaderSectionLabel"));
    pickRow->addWidget(mcLabel);

    m_mcVersionCombo = new QComboBox(formCard);
    m_mcVersionCombo->setObjectName(QStringLiteral("rustInstallGameVersionCombo"));
    m_mcVersionCombo->setMinimumWidth(120);
    m_mcVersionCombo->setToolTip(tr("Horizon 用的是原版《我的世界》的文件，"
                                   "当前的 Rust 版只对应 26.3。"));
    refreshGameVersionCombo();
    pickRow->addWidget(m_mcVersionCombo);
    formLayout->addLayout(pickRow);

    // ③ 26.3 游戏目录（不选就由方块盒子自己下一份）
    QHBoxLayout *dirRow = new QHBoxLayout();
    dirRow->setContentsMargins(0, 0, 0, 0);
    dirRow->setSpacing(12);

    QLabel *dirLabel = new QLabel(tr("26.3 文件夹:"), formCard);
    dirLabel->setObjectName(QStringLiteral("loaderSectionLabel"));
    dirRow->addWidget(dirLabel);

    m_minecraftDirLabel = new QLabel(tr("还没选择（不选就由方块盒子下载一份 26.3）"), formCard);
    m_minecraftDirLabel->setObjectName(QStringLiteral("editionInfoText"));
    m_minecraftDirLabel->setWordWrap(true);
    dirRow->addWidget(m_minecraftDirLabel, 1);

    m_pickMinecraftBtn = makeButton(formCard, tr("选择…"), false);
    m_pickMinecraftBtn->setToolTip(tr("已经装过正版 26.3 的话选它的游戏目录，就不用再下一份；"
                                      "不选则由方块盒子下载一份自用。"));
    connect(m_pickMinecraftBtn, &QPushButton::clicked, this, &RustEditionPage::pickMinecraftDir);
    dirRow->addWidget(m_pickMinecraftBtn);
    formLayout->addLayout(dirRow);

    // ④ 步骤条：运行时 → 游戏版本 → 26.3 资源 → 生成资源 → 创建实例
    QHBoxLayout *stepRow = new QHBoxLayout();
    stepRow->setContentsMargins(0, 2, 0, 0);
    stepRow->setSpacing(8);

    const QStringList stepNames = {tr("运行时"), tr("游戏版本"), tr("26.3 资源"),
                                   tr("生成资源"), tr("创建实例")};
    for (const QString &name : stepNames) {
        QLabel *pill = new QLabel(formCard);
        pill->setObjectName(QStringLiteral("editionInfoText"));
        pill->setProperty("stepName", name);
        pill->setAlignment(Qt::AlignCenter);
        stepRow->addWidget(pill);
        m_flowStepLabels.append(pill);
    }
    stepRow->addStretch();
    formLayout->addLayout(stepRow);

    // ⑤ 总进度 + 当前状态
    m_flowProgressBar = new QProgressBar(formCard);
    m_flowProgressBar->setObjectName(QStringLiteral("installProgressBar"));
    m_flowProgressBar->setTextVisible(false);
    m_flowProgressBar->setRange(0, 100);
    m_flowProgressBar->setValue(0);
    formLayout->addWidget(m_flowProgressBar);

    m_flowStatus = new QLabel(tr("还没有开始安装。"), formCard);
    m_flowStatus->setObjectName(QStringLiteral("editionInfoText"));
    m_flowStatus->setWordWrap(true);
    formLayout->addWidget(m_flowStatus);

    m_flowDetail = new QLabel(formCard);
    m_flowDetail->setObjectName(QStringLiteral("editionInfoText"));
    m_flowDetail->setWordWrap(true);
    m_flowDetail->hide();
    formLayout->addWidget(m_flowDetail);

    layout->addWidget(formCard);

    // ── 运行时：单独重装 / 打开目录 ──
    QWidget *runtimeCard = createCard(
        tr("运行时"),
        isAndroidMode()
            ? tr("手机端的 Rust 版本体已经内置在方块盒子里：启动器、游戏引擎和 26.3 资源准备"
                 "都随 APK 一起提供，不再需要另装 Starling。")
            : tr("官方启动器只当无窗口运行时用：方块盒子从官方镜像下载、校验后放进自己的数据目录，"
                 "不修改、也不随安装包二次分发。"),
        content);
    auto *runtimeLayout = static_cast<QVBoxLayout *>(runtimeCard->layout());

    m_runtimeStatus = new QLabel(runtimeCard);
    m_runtimeStatus->setObjectName(QStringLiteral("editionInfoText"));
    m_runtimeStatus->setWordWrap(true);
    runtimeLayout->addWidget(m_runtimeStatus);

    QHBoxLayout *runtimeButtons = new QHBoxLayout();
    runtimeButtons->setContentsMargins(0, 0, 0, 0);
    runtimeButtons->setSpacing(10);
    m_runtimeAction = makeButton(runtimeCard, tr("下载并安装运行时"), false);
    connect(m_runtimeAction, &QPushButton::clicked, this, [this]() {
        if (isAndroidMode()) {
            startAndroidInstall();
            return;
        }
        if (!isSupportedOnThisPlatform())
            return;
        NotificationManager::showInfo(this, tr("开始准备 Rust 版运行时…"));
        m_runtime->installLatest();
    });
    runtimeButtons->addWidget(m_runtimeAction);

    m_runtimeFolder = makeButton(runtimeCard, tr("打开运行时目录"), false);
    connect(m_runtimeFolder, &QPushButton::clicked, this, []() {
        // 手机端的「运行时」是手机版安装包，打开的是安装包下载目录
        const QString dir = isAndroidMode() ? HorizonAndroidApp::downloadDir()
                                            : HorizonPaths::runtimeRoot();
        QDir().mkpath(dir);
        QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
    });
    runtimeButtons->addWidget(m_runtimeFolder);
    runtimeButtons->addStretch();
    runtimeLayout->addLayout(runtimeButtons);

    m_runtimeProgressBar = new QProgressBar(runtimeCard);
    m_runtimeProgressBar->setObjectName(QStringLiteral("installProgressBar"));
    m_runtimeProgressBar->setTextVisible(false);
    m_runtimeProgressBar->hide();
    runtimeLayout->addWidget(m_runtimeProgressBar);

    m_runtimeProgressLabel = new QLabel(runtimeCard);
    m_runtimeProgressLabel->setObjectName(QStringLiteral("editionInfoText"));
    m_runtimeProgressLabel->hide();
    runtimeLayout->addWidget(m_runtimeProgressLabel);
    layout->addWidget(runtimeCard);

    // ── 版本与资源：单独安装 / 删除 / 重新准备 ──
    QWidget *buildCard = createCard(
        tr("版本与资源"),
        isAndroidMode()
            ? tr("手机版的版本与 26.3 资源由 Starling 自己下载和准备；这一栏保留和电脑版"
                 "一致的位置，手机上不需要单独点。")
            : tr("装好的版本由所有实例共用。想单独重装某个版本、或者重新准备一次资源，"
                 "在这里点就行；平时直接用上面的「安装」。"),
        content);
    auto *buildLayout = static_cast<QVBoxLayout *>(buildCard->layout());

    m_buildStatus = new QLabel(buildCard);
    m_buildStatus->setObjectName(QStringLiteral("editionInfoText"));
    m_buildStatus->setWordWrap(true);
    buildLayout->addWidget(m_buildStatus);

    QHBoxLayout *buildRow = new QHBoxLayout();
    buildRow->setContentsMargins(0, 0, 0, 0);
    buildRow->setSpacing(10);

    m_installBuildBtn = makeButton(buildCard, tr("安装此版本"), false);
    connect(m_installBuildBtn, &QPushButton::clicked, this, &RustEditionPage::installSelectedBuild);
    buildRow->addWidget(m_installBuildBtn);

    m_prepareBtn = makeButton(buildCard, tr("重新准备资源"), false);
    connect(m_prepareBtn, &QPushButton::clicked, this, &RustEditionPage::prepareSelectedBuild);
    buildRow->addWidget(m_prepareBtn);

    m_removeBuildBtn = makeButton(buildCard, tr("删除此版本"), false);
    connect(m_removeBuildBtn, &QPushButton::clicked, this, &RustEditionPage::removeSelectedBuild);
    buildRow->addWidget(m_removeBuildBtn);
    buildRow->addStretch();
    buildLayout->addLayout(buildRow);

    m_buildProgressBar = new QProgressBar(buildCard);
    m_buildProgressBar->setObjectName(QStringLiteral("installProgressBar"));
    m_buildProgressBar->setTextVisible(false);
    m_buildProgressBar->hide();
    buildLayout->addWidget(m_buildProgressBar);

    m_buildProgressLabel = new QLabel(buildCard);
    m_buildProgressLabel->setObjectName(QStringLiteral("editionInfoText"));
    m_buildProgressLabel->hide();
    buildLayout->addWidget(m_buildProgressLabel);
    layout->addWidget(buildCard);

    // 不支持的平台给一句明确说明
    if (!isSupportedOnThisPlatform()) {
        QLabel *platformHint = new QLabel(
            tr("当前设备不在 Rust 版的支持范围内（官方只提供 Windows x64、macOS 与 Linux x86_64），"
               "入口仅作了解，不能安装或启动。"),
            content);
        platformHint->setObjectName(QStringLiteral("editionPlatformHint"));
        platformHint->setWordWrap(true);
        layout->addWidget(platformHint);
    }
    if (isAndroidMode()) {
        // 旧的电脑版安装表单和运行时/版本卡保留对象给刷新逻辑，但不显示。
        formCard->hide();
        runtimeCard->hide();
        buildCard->hide();
    }
    layout->addStretch();

    refreshFlowUi();
}

void RustEditionPage::buildAccountSection()
{
    QWidget *page = m_sectionStack->widget(static_cast<int>(Section::Account));
    QVBoxLayout *layout = createSectionContent(
        isAndroidMode() ? tr("账户管理") : tr("账号与登录"),
        isAndroidMode()
            ? tr("安卓端的 Rust 版角色由内置引擎保存；角色卡片、添加角色和「制作皮肤」与电脑端账户管理的「角色」页基本一致。"
                 "页面上方的方块盒子账户用于论坛、收藏、好友和联机，和游戏角色相互独立，点它可以进入登录或完整账户管理。")
            : tr("用微软正版玩时，Horizon 启动前要用正版账号做一次校验；"
                 "用离线 / 第三方角色玩则不需要登录，直接启动就行。"),
        page);
    QWidget *content = layout->parentWidget();

    // 安卓端真实账户管理页是电脑端的 ForumAccountPage；这里的旧账号区仅给电脑版保留。

    // 本次启动用的角色：离线 / 第三方账户在这里就能看到，不用回账户页确认
    QWidget *identityCard = createCard(tr("本次启动使用的角色"), QString(), content);
    auto *identityLayout = static_cast<QVBoxLayout *>(identityCard->layout());
    m_launchIdentity = new QLabel(identityCard);
    m_launchIdentity->setObjectName(QStringLiteral("editionInfoText"));
    m_launchIdentity->setWordWrap(true);
    identityLayout->addWidget(m_launchIdentity);
    layout->addWidget(identityCard);

    QWidget *accountCard = createCard(tr("Horizon 微软账号"), QString(), content);
    auto *accountLayout = static_cast<QVBoxLayout *>(accountCard->layout());

    m_accountStatus = new QLabel(accountCard);
    m_accountStatus->setObjectName(QStringLiteral("editionInfoText"));
    m_accountStatus->setWordWrap(true);
    accountLayout->addWidget(m_accountStatus);

    QHBoxLayout *accountRow = new QHBoxLayout();
    accountRow->setContentsMargins(0, 0, 0, 0);
    accountRow->setSpacing(10);
    m_signInBtn = makeButton(accountCard, tr("登录微软账号"), true);
    connect(m_signInBtn, &QPushButton::clicked, this, &RustEditionPage::startSignIn);
    accountRow->addWidget(m_signInBtn);

    m_signInCode = new QLabel(accountCard);
    m_signInCode->setObjectName(QStringLiteral("editionInfoText"));
    m_signInCode->setWordWrap(true);
    m_signInCode->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_signInCode->hide();
    accountRow->addWidget(m_signInCode, 1);

    m_openSignInBtn = makeButton(accountCard, tr("打开登录页"), false);
    connect(m_openSignInBtn, &QPushButton::clicked, this, &RustEditionPage::openSignInPage);
    m_openSignInBtn->hide();
    accountRow->addWidget(m_openSignInBtn);
    accountLayout->addLayout(accountRow);
    layout->addWidget(accountCard);

    QLabel *note = new QLabel(
        isAndroidMode()
            ? tr("说明：手机版的微软登录、离线名字都在 Starling 自己的 <b>Accounts</b> 页面里，"
                 "和方块盒子论坛账号无关；登录状态由它加密保存在应用私有目录。"
                 "需要正版验证的线上服务器，要在手机版里用拥有 Java 版的正版微软账号登录。")
            : tr("说明：这里的登录是 Horizon 官方启动器的微软设备码登录，和方块盒子论坛账号无关；"
                 "换账号时点「重新登录」即可。<br>"
                 "「账户管理 > 角色」里加好的离线 / 第三方账户也能直接用来玩 Rust 版："
                 "这两个身份不需要微软登录，单人游戏和离线模式服务器都能进；"
                 "要进需要正版验证的线上服务器，才必须切到微软正版账户并在这里登录。"),
        content);
    note->setObjectName(QStringLiteral("editionInfoText"));
    note->setWordWrap(true);
    layout->addWidget(note);
    if (isAndroidMode()) {
        identityCard->hide();
        accountCard->hide();
        note->hide();
    }
    layout->addStretch();
}

void RustEditionPage::buildLogsSection()
{
    QWidget *page = m_sectionStack->widget(static_cast<int>(Section::Logs));
    QVBoxLayout *layout = createSectionContent(
        tr("日志与诊断"),
        isAndroidMode()
            ? tr("这里记录方块盒子安装、更新与启动手机版的过程，体检结果也在这里显示；"
                 "手机版自己的游戏日志与崩溃报告在它里面查看。")
            : tr("游戏输出、崩溃报告和启动前体检的结果都在这里；遇到问题先点「复制诊断信息」，"
                 "把结果发给开发者最快。"),
        page);
    QWidget *content = layout->parentWidget();

    QWidget *logCard = createCard(tr("运行日志与诊断"), QString(), content);
    auto *logLayout = static_cast<QVBoxLayout *>(logCard->layout());

    QHBoxLayout *logTools = new QHBoxLayout();
    logTools->setContentsMargins(0, 0, 0, 0);
    logTools->setSpacing(10);
    QPushButton *showLogBtn = makeButton(logCard, tr("查看完整日志"), false);
    connect(showLogBtn, &QPushButton::clicked, this, &RustEditionPage::showLogs);
    logTools->addWidget(showLogBtn);
    QPushButton *crashBtn = makeButton(logCard, tr("崩溃报告"), false);
    connect(crashBtn, &QPushButton::clicked, this, &RustEditionPage::showCrashReports);
    logTools->addWidget(crashBtn);
    QPushButton *diagBtn = makeButton(logCard, tr("复制诊断信息"), false);
    connect(diagBtn, &QPushButton::clicked, this, &RustEditionPage::copyDiagnostics);
    logTools->addWidget(diagBtn);
    QPushButton *healthBtn = makeButton(logCard, tr("启动前体检"), false);
    connect(healthBtn, &QPushButton::clicked, this, [this]() { runHealthCheck(); });
    logTools->addWidget(healthBtn);
    QPushButton *refreshLogBtn = makeButton(logCard, tr("刷新日志"), false);
    connect(refreshLogBtn, &QPushButton::clicked, this, &RustEditionPage::loadLogTail);
    logTools->addWidget(refreshLogBtn);
    QPushButton *openLogDirBtn = makeButton(logCard, tr("打开日志目录"), false);
    connect(openLogDirBtn, &QPushButton::clicked, this, [this]() {
        if (isAndroidMode()) {
            NotificationManager::showInfo(
                this, tr("手机版的游戏日志在 Starling 里；方块盒子的安装、更新记录显示在本页的日志框里。"));
            return;
        }
        const QString id = m_instances->activeInstanceId();
        if (id.isEmpty())
            return;
        const QString dir = HorizonPaths::logsDir(id);
        QDir().mkpath(dir);
        QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
    });
    logTools->addWidget(openLogDirBtn);
    logTools->addStretch();
    logLayout->addLayout(logTools);

    m_logView = new QPlainTextEdit(logCard);
    m_logView->setReadOnly(true);
    m_logView->setMaximumBlockCount(1200);
    m_logView->setMinimumHeight(320);
    QFont mono(QStringLiteral("Consolas"));
    mono.setStyleHint(QFont::Monospace);
    mono.setPointSize(9);
    m_logView->setFont(mono);
    m_logView->setPlaceholderText(tr("这里会显示安装、准备资源与启动的输出。"));
    logLayout->addWidget(m_logView, 1);
    layout->addWidget(logCard, 1);
}

void RustEditionPage::buildContentSection()
{
    QWidget *page = m_sectionStack->widget(static_cast<int>(Section::Content));
    QVBoxLayout *layout = createSectionContent(
        tr("存档与内容"),
        isAndroidMode()
            ? tr("手机版的存档、资源包与模组都在 Starling 自己的应用里；这一页保留与电脑版"
                 "一致的入口，具体操作请在手机版里做（Saves / Packs / Mods）。")
            : tr("Rust 版的世界就是原版格式，存档可以直接备份/恢复；资源包、数据包按原版结构放，"
                 "模组则只认 Horizon 自己的格式，Java 版模组不能直接用。"),
        page);
    QWidget *content = layout->parentWidget();

    QWidget *maintainCard = createCard(tr("存档与备份"), QString(), content);
    auto *maintainLayout = static_cast<QVBoxLayout *>(maintainCard->layout());

    QHBoxLayout *saveRow = new QHBoxLayout();
    saveRow->setContentsMargins(0, 0, 0, 0);
    saveRow->setSpacing(10);
    QPushButton *backupBtn = makeButton(maintainCard, tr("备份全部存档"), true);
    connect(backupBtn, &QPushButton::clicked, this, &RustEditionPage::backupActiveWorlds);
    saveRow->addWidget(backupBtn);
    QPushButton *restoreBtn = makeButton(maintainCard, tr("恢复存档"), false);
    connect(restoreBtn, &QPushButton::clicked, this, &RustEditionPage::restoreActiveWorld);
    saveRow->addWidget(restoreBtn);
    QPushButton *deleteBackupBtn = makeButton(maintainCard, tr("管理备份"), false);
    connect(deleteBackupBtn, &QPushButton::clicked, this, &RustEditionPage::deleteActiveBackup);
    saveRow->addWidget(deleteBackupBtn);
    QPushButton *backupSelectedBtn = makeButton(maintainCard, tr("备份选中存档"), false);
    connect(backupSelectedBtn, &QPushButton::clicked, this,
            &RustEditionPage::backupSelectedWorld);
    saveRow->addWidget(backupSelectedBtn);
    saveRow->addStretch();
    maintainLayout->addLayout(saveRow);
    layout->addWidget(maintainCard);

    QWidget *worldsCard = createCard(tr("存档列表"), QString(), content);
    auto *worldsLayout = static_cast<QVBoxLayout *>(worldsCard->layout());
    m_worldSummary = new QLabel(worldsCard);
    m_worldSummary->setObjectName(QStringLiteral("editionInfoText"));
    m_worldSummary->setWordWrap(true);
    worldsLayout->addWidget(m_worldSummary);

    m_worldList = new QListWidget(worldsCard);
    m_worldList->setObjectName("rustWorldList");
    m_worldList->setMinimumHeight(160);
    m_worldList->setSelectionMode(QAbstractItemView::SingleSelection);
    worldsLayout->addWidget(m_worldList);

    QHBoxLayout *worldTools = new QHBoxLayout();
    worldTools->setContentsMargins(0, 0, 0, 0);
    worldTools->setSpacing(10);
    QPushButton *refreshWorldsBtn = makeButton(worldsCard, tr("刷新列表"), false);
    connect(refreshWorldsBtn, &QPushButton::clicked, this, &RustEditionPage::refreshWorldList);
    worldTools->addWidget(refreshWorldsBtn);
    QPushButton *openSavesBtn = makeButton(worldsCard, tr("打开存档目录"), false);
    connect(openSavesBtn, &QPushButton::clicked, this, [this]() {
        if (isAndroidMode()) {
            NotificationManager::showInfo(
                this, tr("手机版的存档在 Starling 自己的应用里，方块盒子打不开它的目录。"));
            return;
        }
        const QString id = m_instances->activeInstanceId();
        if (id.isEmpty())
            return;
        const QString dir = HorizonPaths::savesDir(id);
        QDir().mkpath(dir);
        QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
    });
    worldTools->addWidget(openSavesBtn);
    worldTools->addStretch();
    worldsLayout->addLayout(worldTools);
    layout->addWidget(worldsCard);

    QWidget *contentCard = createCard(tr("资源包 / 数据包 / 模组"), QString(), content);
    auto *contentLayout = static_cast<QVBoxLayout *>(contentCard->layout());

    QHBoxLayout *contentRow = new QHBoxLayout();
    contentRow->setContentsMargins(0, 0, 0, 0);
    contentRow->setSpacing(10);
    QPushButton *resourcePackBtn = makeButton(contentCard, tr("安装资源包"), false);
    connect(resourcePackBtn, &QPushButton::clicked, this, [this]() { installContent(0); });
    contentRow->addWidget(resourcePackBtn);
    QPushButton *dataPackBtn = makeButton(contentCard, tr("安装数据包"), false);
    connect(dataPackBtn, &QPushButton::clicked, this, [this]() { installContent(1); });
    contentRow->addWidget(dataPackBtn);
    QPushButton *modBtn = makeButton(contentCard, tr("安装 Rust 模组"), false);
    connect(modBtn, &QPushButton::clicked, this, [this]() { installContent(2); });
    contentRow->addWidget(modBtn);
    QPushButton *openContentBtn = makeButton(contentCard, tr("打开内容目录"), false);
    connect(openContentBtn, &QPushButton::clicked, this, [this]() { openContentFolder(-1); });
    contentRow->addWidget(openContentBtn);
    contentRow->addStretch();
    contentLayout->addLayout(contentRow);
    layout->addWidget(contentCard);
    layout->addStretch();
}

void RustEditionPage::buildSettingsSection()
{
    // 本分区直接嵌 Java 版同款的实例设置页：它自带「实例设置 / 重置 / 保存设置」
    // 工具栏与滚动区，这里不再套一层标题，避免出现两个「实例设置」。
    QWidget *page = m_sectionStack->widget(static_cast<int>(Section::Settings));
    QVBoxLayout *outer = new QVBoxLayout(page);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    m_instanceSettingsPage = new RustInstanceSettingsPage(page);
    outer->addWidget(m_instanceSettingsPage, 1);

    connect(m_instanceSettingsPage, &RustInstanceSettingsPage::settingChanged, this,
            [this]() { refreshActiveInstance(); });
    connect(m_instanceSettingsPage, &RustInstanceSettingsPage::instanceInfoChanged, this,
            [this](const QString &) {
        refreshInstanceCombo();
        refreshActiveInstance();
    });
    connect(m_instanceSettingsPage, &RustInstanceSettingsPage::manageBuildsRequested, this,
            [this]() { showSection(Section::Builds); });
    connect(m_instanceSettingsPage, &RustInstanceSettingsPage::upgradeRequested, this,
            &RustEditionPage::upgradeInstance);
    connect(m_instanceSettingsPage, &RustInstanceSettingsPage::rollbackRequested, this,
            &RustEditionPage::rollbackInstance);
    connect(m_instanceSettingsPage, &RustInstanceSettingsPage::healthCheckRequested, this,
            &RustEditionPage::runHealthCheck);
    connect(m_instanceSettingsPage, &RustInstanceSettingsPage::prepareRequested, this,
            &RustEditionPage::prepareInstance);
    connect(m_instanceSettingsPage, &RustInstanceSettingsPage::accountRequested, this,
            [this]() { showSection(Section::Account); });
    // 升级进度在这页也看得到，不用为了等下载切回实例管理
    connect(this, &RustEditionPage::instanceUpgradeStarted, m_instanceSettingsPage,
            &RustInstanceSettingsPage::onUpgradeStarted);
    connect(this, &RustEditionPage::instanceUpgradeProgress, m_instanceSettingsPage,
            &RustInstanceSettingsPage::onUpgradeProgress);
    connect(this, &RustEditionPage::instanceUpgradeFinished, m_instanceSettingsPage,
            &RustInstanceSettingsPage::onUpgradeFinished);
    connect(m_instanceSettingsPage, &RustInstanceSettingsPage::instanceRemoved, this,
            [this](const QString &) {
        // 删掉的正是当前设置的对象：回实例列表，别停在一个不存在的实例上
        refreshInstanceCombo();
        refreshActiveInstance();
        emit instanceListRequested();
    });
}

// ─────────────── 安卓端：界面与电脑版一致，底层接 Starling ───────────────

void RustEditionPage::refreshAndroidUi()
{
    if (!isAndroidMode() || !m_runtimeBadge)
        return;

    HorizonAndroidAppService *port = HorizonAndroidAppService::instance();
    const HorizonAndroidApp::InstalledInfo info = port->installedInfo();
    const HorizonAndroidApp::ReleaseInfo release = port->latest();
    const bool downloading = port->isDownloading();
    const bool update = port->updateAvailable();

    const QColor green(QStringLiteral("#10B981"));
    const QColor red(QStringLiteral("#EF4444"));
    const QColor amber(QStringLiteral("#F59E0B"));
    const QColor slate(QStringLiteral("#64748B"));
    const QColor slateLight(QStringLiteral("#475569"));
    const QColor slateDark(QStringLiteral("#CBD5E1"));

    // ── 状态徽标：与电脑版同一排，内容换成手机版 ──
    if (m_runtimeBadge) {
        if (!info.installed) {
            m_runtimeBadge->setText(tr("手机版未安装"));
            m_runtimeBadge->setStyleSheet(badgeStyle(red, QColor(QStringLiteral("#B91C1C")),
                                                     QColor(QStringLiteral("#FCA5A5")), 26));
        } else if (update) {
            m_runtimeBadge->setText(tr("Rust 版可更新"));
            m_runtimeBadge->setStyleSheet(badgeStyle(amber, QColor(QStringLiteral("#B45309")),
                                                     QColor(QStringLiteral("#FCD34D")), 26));
        } else {
            m_runtimeBadge->setText(tr("Rust 版已内置"));
            m_runtimeBadge->setStyleSheet(badgeStyle(green, QColor(QStringLiteral("#047857")),
                                                     QColor(QStringLiteral("#6EE7B7")), 26));
        }
    }
    if (m_buildBadge) {
        m_buildBadge->setText(release.valid ? tr("内置引擎 %1").arg(release.tag)
                                            : tr("内置引擎版本未知"));
        m_buildBadge->setStyleSheet(badgeStyle(amber, QColor(QStringLiteral("#B45309")),
                                               QColor(QStringLiteral("#FCD34D")), 30));
    }
    if (m_accountBadge) {
        m_accountBadge->setText(tr("账号在 Rust 版里登录"));
        m_accountBadge->setStyleSheet(badgeStyle(slate, slateLight, slateDark, 26));
    }

    // ── 当前实例卡：手机端这里就是内置的 Rust 版本体 ──
    if (m_activeName)
        m_activeName->setText(tr("Rust 版"));
    if (m_updateHint) {
        QString hint;
        if (downloading)
            hint = tr("正在打开内置 Rust 版…");
        else if (!info.installed)
            hint = tr("Rust 版本体没有内置成功，请重新安装方块盒子。");
        else if (update && release.valid)
            hint = tr("内置引擎有新版本 %1。").arg(release.tag);
        else if (!port->lastError().isEmpty())
            hint = port->lastError();
        m_updateHint->setText(hint);
        m_updateHint->setVisible(!hint.isEmpty());
    }
    if (m_launchActiveBtn) {
        m_launchActiveBtn->setText(tr("启动游戏"));
        m_launchActiveBtn->setEnabled(info.installed && !downloading);
        m_launchActiveBtn->setToolTip(
            info.installed ? tr("直接启动当前配置；资源未准备好时会先打开启动器。")
                           : tr("先装好内置 Rust 版再启动。"));
    }
    if (m_shortcutBtn) {
        m_shortcutBtn->setEnabled(info.installed && !downloading);
        m_shortcutBtn->setToolTip(
            info.installed ? tr("在手机桌面生成一个快捷方式，点它直接打开内置 Rust 版")
                           : tr("先装好内置 Rust 版再发送快捷方式到桌面。"));
    }
    if (m_stopActiveBtn)
        m_stopActiveBtn->hide();
    if (m_healthBtn)
        m_healthBtn->setEnabled(!downloading);
    if (m_checkUpdateBtn)
        m_checkUpdateBtn->setEnabled(!downloading);
    if (m_updateBtn) {
        const bool offer = update || !info.installed;
        m_updateBtn->setVisible(offer);
        if (!info.installed)
            m_updateBtn->setText(tr("安装 Rust 版"));
        else if (release.valid)
            m_updateBtn->setText(tr("升级到 %1").arg(release.tag));
        m_updateBtn->setEnabled(offer && !downloading && release.valid);
    }
    if (m_rollbackBtn)
        m_rollbackBtn->hide();
    if (m_instanceListBtn)
        m_instanceListBtn->setEnabled(true);

    // ── 实例与启动卡：Rust 版的实例就是内置引擎的配置（Profile）──
    const QVector<HorizonAndroidApp::ProfileInfo> starlingProfiles =
        HorizonAndroidApp::profiles();
    const quint32 activeProfile = HorizonAndroidApp::activeProfileId();
    if (m_instanceCombo) {
        m_instanceCombo->blockSignals(true);
        m_instanceCombo->clear();
        int activeIndex = -1;
        for (const HorizonAndroidApp::ProfileInfo &profile : starlingProfiles) {
            m_instanceCombo->addItem(profile.name, QString::number(profile.id));
            if (profile.id == activeProfile)
                activeIndex = m_instanceCombo->count() - 1;
        }
        if (m_instanceCombo->count() == 0)
            m_instanceCombo->addItem(tr("默认配置"), QStringLiteral("0"));
        if (activeIndex >= 0)
            m_instanceCombo->setCurrentIndex(activeIndex);
        m_instanceCombo->setEnabled(true);
        m_instanceCombo->blockSignals(false);
    }
    if (m_activeName && m_instanceCombo) {
        m_activeName->setText(tr("Rust 版") + QStringLiteral(" · ")
                              + m_instanceCombo->currentText());
    }
    if (m_instanceInfo) {
        QString infoText = tr("Rust 版按配置隔离存档、模组和资源包。点「新建实例」会创建一个新配置。");
        if (!HorizonAndroidApp::resourcesReady()) {
            infoText += tr("\n26.3 资源尚未准备好，点「启动游戏」会先打开内置启动器让你完成准备。");
        }
        m_instanceInfo->setText(infoText);
    }
    if (m_newInstanceBtn) {
        m_newInstanceBtn->setEnabled(info.installed && !downloading);
        m_newInstanceBtn->setToolTip(tr("在 Rust 版里新建一个配置，存档、模组和资源包各自独立。"));
    }
    if (m_renameInstanceBtn) {
        m_renameInstanceBtn->hide();
        m_renameInstanceBtn->setEnabled(false);
    }
    if (m_deleteInstanceBtn) {
        m_deleteInstanceBtn->setEnabled(info.installed && activeProfile != 0 && !downloading);
        m_deleteInstanceBtn->setToolTip(
            activeProfile == 0 ? tr("默认配置不能删除。")
                               : tr("删除当前配置里的存档、模组和资源包，不能恢复。"));
    }
    if (m_openInstanceBtn) {
        m_openInstanceBtn->setEnabled(info.installed);
        m_openInstanceBtn->setToolTip(tr("打开当前配置的存档、模组和资源包目录。"));
    }
    if (m_setTagBtn)
        m_setTagBtn->hide();
    if (m_launchBtn) {
        m_launchBtn->setEnabled(info.installed && !downloading);
        m_launchBtn->setText(tr("启动游戏"));
    }
    if (m_stopBtn)
        m_stopBtn->hide();
    if (m_launchStatus) {
        if (!info.installed) {
            m_launchStatus->setText(tr("内置 Rust 版没有装好。请重新安装方块盒子。"));
        } else if (activeProfile == 0) {
            m_launchStatus->setText(
                tr("内置引擎 %1 已就绪；当前是默认配置。")
                    .arg(info.versionName.isEmpty() ? tr("Rust 版") : info.versionName));
        } else {
            m_launchStatus->setText(
                tr("内置引擎 %1 已就绪；当前是 Profile %2。")
                    .arg(info.versionName.isEmpty() ? tr("Rust 版") : info.versionName,
                         QString::number(activeProfile + 1)));
        }
    }

    // ── 安装新实例：版式不变，手机端这一页就是进入内置 Rust 版 ──
    if (m_instanceNameEdit) {
        m_instanceNameEdit->setText(tr("Rust 版"));
        m_instanceNameEdit->setEnabled(false);
    }
    if (m_buildCombo) {
        m_buildCombo->blockSignals(true);
        m_buildCombo->clear();
        m_buildCombo->addItem(tr("Rust 版（Starling/Sunrise 引擎）"), QString());
        m_buildCombo->setEnabled(false);
        m_buildCombo->blockSignals(false);
    }
    if (m_mcVersionCombo)
        m_mcVersionCombo->setEnabled(false);
    if (m_minecraftDirLabel) {
        m_minecraftDirLabel->setText(
            tr("内置引擎会自己下载并准备 26.3 资源（首次约 500 MB）。"));
    }
    if (m_pickMinecraftBtn) {
        m_pickMinecraftBtn->setEnabled(false);
        m_pickMinecraftBtn->setToolTip(tr("26.3 资源由内置引擎准备，不需要选文件夹。"));
    }
    if (m_installFlowBtn) {
        m_installFlowBtn->setText(downloading ? tr("正在打开…") : tr("打开启动器"));
        m_installFlowBtn->setEnabled(info.installed && !downloading);
        m_installFlowBtn->setToolTip(tr("打开内置 Rust 版启动器管理实例、模组、资源包和设置。"));
    }
    if (m_flowProgressBar)
        m_flowProgressBar->hide();
    if (m_flowDetail)
        m_flowDetail->hide();
    if (m_flowStatus) {
        m_flowStatus->setText(
            tr("Rust 版本体和启动器已内置在方块盒子里；点「打开启动器」进入模组、资源包、"
               "光影、存档、皮肤和设置。"));
    }

    // 步骤条：手机端不再装安装包，这几步改成进入内置启动器的流程
    const QStringList mobileSteps = {
        tr("内置引擎"), tr("打开启动器"), tr("选择实例"), tr("启动游戏"), tr("完成")
    };
    const QColor primary = ThemeManager::instance()->currentThemeColor();
    for (int i = 0; i < m_flowStepLabels.size() && i < mobileSteps.size(); ++i) {
        QLabel *pill = m_flowStepLabels.at(i);
        bool done = false;
        switch (i) {
        case 0: done = info.installed; break;
        case 1: done = info.installed; break;
        case 2: done = false; break;
        case 3: done = false; break;
        case 4: done = false; break;
        default: break;
        }
        const bool current = downloading && i == 1;
        QColor tone = slate;
        QColor textLight = slateLight;
        QColor textDark = slateDark;
        QString prefix = QStringLiteral("○ ");
        if (done) {
            tone = green;
            textLight = QColor(QStringLiteral("#047857"));
            textDark = QColor(QStringLiteral("#6EE7B7"));
            prefix = QStringLiteral("✓ ");
        } else if (current) {
            tone = primary;
            textLight = primary.darker(130);
            textDark = primary.lighter(170);
            prefix = QStringLiteral("● ");
        }
        pill->setProperty("stepName", mobileSteps.at(i));
        pill->setText(prefix + mobileSteps.at(i));
        pill->setStyleSheet(badgeStyle(tone, textLight, textDark, 26));
    }

    // ── 运行时卡：手机端就是内置的 Rust 版引擎 ──
    if (m_runtimeStatus) {
        if (info.installed) {
            QString text = tr("Rust 版已内置：<b>%1</b>（%2）。")
                               .arg(info.versionName.isEmpty() ? tr("版本号读不到")
                                                               : info.versionName,
                                    info.packageId);
            if (release.valid)
                text += tr(" 引擎版本：<b>%1</b>。").arg(release.tag);
            m_runtimeStatus->setText(text);
        } else {
            m_runtimeStatus->setText(
                tr("方块盒子安装包里没有内置 Rust 版引擎，请重新安装方块盒子。"));
        }
    }
    if (m_runtimeAction) {
        if (!info.installed)
            m_runtimeAction->setText(tr("打开启动器"));
        else if (update && release.valid)
            m_runtimeAction->setText(tr("升级到 %1").arg(release.tag));
        else
            m_runtimeAction->setText(tr("打开启动器"));
        m_runtimeAction->setEnabled(info.installed && !downloading);
        m_runtimeAction->setToolTip(
            tr("打开内置的 Rust 版启动器，无需另装 Starling。"));
    }
    if (m_runtimeFolder) {
        m_runtimeFolder->setText(tr("打开 Rust 数据目录"));
        m_runtimeFolder->setEnabled(true);
    }
    if (m_runtimeProgressBar && !downloading)
        m_runtimeProgressBar->hide();
    if (m_runtimeProgressLabel && !downloading)
        m_runtimeProgressLabel->hide();

    // ── 版本与资源卡：手机版由内置引擎自己准备 ──
    if (m_buildStatus) {
        m_buildStatus->setText(
            tr("Rust 版本体已内置；版本与 26.3 资源由内置引擎自己准备和更新。"));
    }
    if (m_buildProgressBar)
        m_buildProgressBar->hide();
    if (m_buildProgressLabel)
        m_buildProgressLabel->hide();
    QPushButton *buildBtns[] = { m_installBuildBtn, m_prepareBtn, m_removeBuildBtn };
    for (QPushButton *btn : buildBtns) {
        if (btn) {
            btn->setEnabled(false);
            btn->setToolTip(tr("手机版的版本与资源在 Starling 里管理，方块盒子不代办。"));
        }
    }

    // ── 账号与登录：账号在手机版里 ──
    if (m_launchIdentity) {
        m_launchIdentity->setText(
            tr("Rust 版的启动由内置引擎自己完成，进游戏用的是它里面登录 / 设置的账号。"
               "方块盒子只负责把它打开。"));
    }
    if (m_accountStatus) {
        m_accountStatus->setText(
            tr("Rust 版的微软账号在它自己的 <b>Accounts</b> 里登录；登录状态保存在它自己的"
               "应用目录里，方块盒子读不到、也不能代登。"));
    }
    if (m_signInBtn) {
        m_signInBtn->setText(tr("在 Rust 版里登录"));
        m_signInBtn->setEnabled(false);
        m_signInBtn->setToolTip(tr("请打开内置 Rust 版，在它里面的 Accounts 里登录。"));
    }
    if (m_signInCode)
        m_signInCode->hide();
    if (m_openSignInBtn)
        m_openSignInBtn->hide();

    // ── 存档与内容：都在手机版私有目录 ──
    if (m_worldSummary) {
        m_worldSummary->setText(
            tr("Rust 版的存档、资源包和模组都在内置引擎自己的应用里，方块盒子读不到。"
               "请在打开后的 Rust 版里管理（Saves / Packs / Mods）。"));
    }
    if (m_worldList)
        m_worldList->clear();

    // 手机版没有方块盒子托管的实例：实例设置页保持同一套界面，只是没有可选的实例
    syncSettingsPage();
}

void RustEditionPage::startAndroidInstall()
{
    if (!isAndroidMode())
        return;

    auto *port = HorizonAndroidAppService::instance();
    if (port->isDownloading()) {
        NotificationManager::showInfo(this, tr("正在打开 Rust 版，请稍候。"));
        return;
    }
    if (!port->latest().valid) {
        port->refresh();
        NotificationManager::showInfo(this, tr("内置 Rust 版没有准备好，请重新安装方块盒子。"));
        refreshAndroidUi();
        return;
    }

    if (m_runtimeProgressBar) {
        m_runtimeProgressBar->setRange(0, 0);
        m_runtimeProgressBar->show();
    }
    if (m_runtimeProgressLabel) {
        m_runtimeProgressLabel->setText(tr("正在打开内置 Rust 版…"));
        m_runtimeProgressLabel->show();
    }
    if (m_updateHint)
        m_updateHint->setText(tr("正在打开内置 Rust 版…"));
    port->installLatest();
    refreshAndroidUi();
}

void RustEditionPage::launchAndroidApp()
{
    if (!isAndroidMode())
        return;

    QString error;
    if (!HorizonAndroidAppService::instance()->launch(&error)) {
        NotificationManager::showError(this, error);
        if (m_updateHint) {
            m_updateHint->setText(error);
            m_updateHint->show();
        }
        if (m_launchStatus)
            m_launchStatus->setText(error);
    }
}

QString RustEditionPage::settingsTargetInstanceId() const
{
    QString id = m_instances->activeInstanceId();
    if (id.isEmpty() || !m_instances->contains(id))
        id = selectedInstanceId();
    return m_instances->contains(id) ? id : QString();
}

void RustEditionPage::syncSettingsPage()
{
    if (m_instanceSettingsPage)
        m_instanceSettingsPage->setInstanceId(settingsTargetInstanceId());
}

void RustEditionPage::showSection(Section section)
{
    if (!m_sectionStack)
        return;
    // 安卓端的账户管理统一使用电脑端同一套 ForumAccountPage。
    if (isAndroidMode() && section == Section::Account) {
        emit accountManagementRequested();
        return;
    }
    const int index = static_cast<int>(section);
    if (index < 0 || index >= m_sectionStack->count())
        return;
    m_section = section;
    m_sectionStack->setCurrentIndex(index);
    if (isAndroidMode())
        refreshAndroidUi();
    if (section == Section::Logs)
        loadLogTail();
    else if (section == Section::Content)
        refreshWorldList();
    else if (section == Section::Account)
        refreshAccountUi();
    else if (section == Section::Settings)
        syncSettingsPage();
    emit sectionChanged(index);
}

QWidget *RustEditionPage::createCard(const QString &title, const QString &subtitle, QWidget *parent)
{
    auto *card = new QWidget(parent);
    card->setObjectName(QStringLiteral("contentCard"));
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(20, 18, 20, 18);
    cardLayout->setSpacing(12);

    if (!title.isEmpty()) {
        auto *titleLabel = new QLabel(title, card);
        titleLabel->setObjectName(QStringLiteral("editionInfoTitle"));
        cardLayout->addWidget(titleLabel);
    }
    if (!subtitle.isEmpty()) {
        auto *subtitleLabel = new QLabel(subtitle, card);
        subtitleLabel->setObjectName(QStringLiteral("editionInfoText"));
        subtitleLabel->setWordWrap(true);
        cardLayout->addWidget(subtitleLabel);
    }
    return card;
}

QWidget *RustEditionPage::createInfoRow(const QString &title, const QString &detail,
                                        QWidget *parent) const
{
    auto *row = new QWidget(parent);
    auto *rowLayout = new QVBoxLayout(row);
    rowLayout->setContentsMargins(0, 0, 0, 0);
    rowLayout->setSpacing(4);

    auto *titleLabel = new QLabel(title, row);
    titleLabel->setObjectName(QStringLiteral("editionInfoTitle"));
    rowLayout->addWidget(titleLabel);

    auto *detailLabel = new QLabel(detail, row);
    detailLabel->setObjectName(QStringLiteral("editionInfoText"));
    detailLabel->setWordWrap(true);
    rowLayout->addWidget(detailLabel);

    return row;
}

// ───────────────────────────── 刷新 ─────────────────────────────

void RustEditionPage::refresh()
{
    // 安卓端没有桌面那套运行时 / 版本 / 资源准备，Rust 版跑的是社区移植版
    if (isAndroidMode()) {
        HorizonAndroidAppService::instance()->refresh();
        refreshAndroidUi();
        return;
    }

    m_runtime->refresh();
    m_catalog->fetch();
    m_session->refreshAccount();
    refreshRuntimeUi();
    refreshBuildCombo();
    refreshInstanceCombo();
    refreshActiveInstance();
    refreshAccountUi();
    updateActionState();

    QString dir = detectedMinecraftDir();
    if (dir.isEmpty()) {
        const HorizonInstance instance =
            m_instances->instanceById(m_instances->activeInstanceId());
        dir = instance.minecraftDir;
    }
    m_minecraftDirLabel->setText(
        dir.isEmpty() ? tr("还没选择（不选就由方块盒子下载一份 26.3）")
                      : QDir::toNativeSeparators(dir));

    refreshGameVersionCombo();
    refreshFlowUi();
    syncSettingsPage();
}

QString RustEditionPage::activeInstanceId() const
{
    return selectedInstanceId();
}

void RustEditionPage::setActiveInstance(const QString &id)
{
    if (id.isEmpty() || !m_instances->contains(id))
        return;

    m_instances->setActiveInstanceId(id);
    for (int i = 0; i < m_instanceCombo->count(); ++i) {
        if (m_instanceCombo->itemData(i).toString() == id) {
            if (m_instanceCombo->currentIndex() != i)
                m_instanceCombo->setCurrentIndex(i);
            break;
        }
    }
    refreshActiveInstance();
    syncSettingsPage();
    emit instanceChanged(id);
}

void RustEditionPage::refreshActiveInstance()
{
    if (isAndroidMode()) {
        refreshAndroidUi();
        return;
    }
    if (!m_activeName)
        return;

    QString id = m_instances->activeInstanceId();
    if (id.isEmpty() || !m_instances->contains(id))
        id = selectedInstanceId();
    if (id.isEmpty() || !m_instances->contains(id)) {
        m_activeName->setText(tr("还没有实例"));
        m_activeMeta->setText(tr("先在下面 ⑤ 新建一个实例，或到「全部实例」里挑一个。"));
        m_activeState->setText(QString());
        m_activeState->setStyleSheet(QString());
        m_launchActiveBtn->setEnabled(false);
        m_healthBtn->setEnabled(false);
        if (m_shortcutBtn)
            m_shortcutBtn->setEnabled(false);
        m_instanceListBtn->setEnabled(true);
        m_updateHint->hide();
        m_updateBtn->hide();
        m_rollbackBtn->hide();
        return;
    }

    const HorizonInstance instance = m_instances->instanceById(id);
    m_activeName->setText(instance.name.isEmpty() ? instance.id : instance.name);

    const bool installed = !instance.tag.isEmpty() && HorizonPaths::isTagInstalled(instance.tag);
    const bool prepared = installed && HorizonPaths::isTagPrepared(instance.tag);
    const bool sounds = prepared && HorizonPaths::hasTagSounds(instance.tag);

    QString stateText;
    QColor tone(QStringLiteral("#64748B"));
    QColor textLight(QStringLiteral("#475569"));
    QColor textDark(QStringLiteral("#CBD5E1"));
    if (prepared && sounds) {
        stateText = tr("可以启动");
        tone = QColor(QStringLiteral("#10B981"));
        textLight = QColor(QStringLiteral("#047857"));
        textDark = QColor(QStringLiteral("#6EE7B7"));
    } else if (prepared) {
        stateText = tr("缺音效");
        tone = QColor(QStringLiteral("#F59E0B"));
        textLight = QColor(QStringLiteral("#B45309"));
        textDark = QColor(QStringLiteral("#FCD34D"));
    } else if (installed) {
        stateText = tr("待准备资源");
        tone = QColor(QStringLiteral("#F59E0B"));
        textLight = QColor(QStringLiteral("#B45309"));
        textDark = QColor(QStringLiteral("#FCD34D"));
    } else {
        stateText = tr("版本未安装");
        tone = QColor(QStringLiteral("#EF4444"));
        textLight = QColor(QStringLiteral("#B91C1C"));
        textDark = QColor(QStringLiteral("#FCA5A5"));
    }
    m_activeState->setText(stateText);
    m_activeState->setStyleSheet(badgeStyle(tone, textLight, textDark, 26));

    QStringList meta;
    meta << tr("版本：%1").arg(instance.tag.isEmpty() ? tr("未绑定") : instance.tag);
    if (!instance.previousTag.isEmpty())
        meta << tr("上一版：%1").arg(instance.previousTag);
    meta << tr("存档：%1 个世界").arg(HorizonMaintenance::worldCount(id));
    meta << tr("目录：%1").arg(QDir::toNativeSeparators(HorizonPaths::instanceDir(id)));
    if (instance.lastPlayed.isValid())
        meta << tr("上次游玩：%1").arg(instance.lastPlayed.toString(QStringLiteral("yyyy-MM-dd HH:mm")));
    m_activeMeta->setText(meta.join(QStringLiteral("　·　")));

    const bool running = m_session->isGameRunning()
                         && m_session->runningInstanceId() == id;
    m_launchActiveBtn->setEnabled(!m_session->isGameRunning());
    m_launchActiveBtn->setText(running ? tr("游戏运行中…") : tr("启动游戏"));
    m_stopActiveBtn->setVisible(running);
    m_healthBtn->setEnabled(!m_session->isGameRunning());
    if (m_shortcutBtn)
        m_shortcutBtn->setEnabled(true);

    const bool canRollback = !instance.previousTag.isEmpty()
                             && HorizonPaths::isTagInstalled(instance.previousTag);
    m_rollbackBtn->setVisible(canRollback);
    m_rollbackBtn->setEnabled(canRollback && !m_session->isGameRunning());
    if (canRollback)
        m_rollbackBtn->setText(tr("回滚到 %1").arg(instance.previousTag));

    refreshUpdateHint();
}

void RustEditionPage::refreshUpdateHint()
{
    if (isAndroidMode())
        return;
    if (!m_updateHint || !m_updateBtn)
        return;

    const QString id = m_instances->activeInstanceId();
    const HorizonInstance instance = m_instances->instanceById(id);
    if (instance.id.isEmpty() || instance.tag.isEmpty()) {
        m_updateHint->hide();
        m_updateBtn->hide();
        return;
    }

    const bool autoCheck =
        SettingsManager::instance()->property("horizon/autoCheckUpdates", true)
            .toBool();
    if (!autoCheck && !m_manualUpdateCheck) {
        m_updateHint->hide();
        m_updateBtn->hide();
        return;
    }

    const HorizonCatalogRelease newest = m_catalog->newest();
    if (newest.tag.isEmpty() || newest.tag == instance.tag) {
        m_updateHint->hide();
        m_updateBtn->hide();
        return;
    }

    m_updateHint->setText(
        tr("官方已有新版本 %1（当前 %2）。升级后存档不受影响，旧版本会保留以便回滚。")
            .arg(newest.title.isEmpty() ? newest.tag : newest.title, instance.tag));
    m_updateHint->show();
    m_updateBtn->setText(HorizonPaths::isTagInstalled(newest.tag)
                             ? tr("升级到 %1").arg(newest.tag)
                             : tr("下载并升级到 %1").arg(newest.tag));
    m_updateBtn->show();
    m_updateBtn->setEnabled(!m_session->isGameRunning());
}

void RustEditionPage::onInstanceManagerChanged()
{
    if (isAndroidMode()) {
        refreshAndroidUi();
        return;
    }
    refreshActiveInstance();
    syncSettingsPage();
}

QString RustEditionPage::selectedBuildTag() const
{
    if (!m_buildCombo)
        return QString();
    return m_buildCombo->currentData().toString();
}

QString RustEditionPage::selectedInstanceId() const
{
    if (!m_instanceCombo)
        return QString();
    return m_instanceCombo->currentData().toString();
}

QString RustEditionPage::savedMinecraftDir() const
{
    return SettingsManager::instance()->property(kMinecraftDirKey).toString();
}

void RustEditionPage::setProgress(QProgressBar *bar, QLabel *label, const QString &stage, int percent,
                                  bool visible)
{
    if (!bar || !label)
        return;
    bar->setVisible(visible);
    label->setVisible(visible);
    if (!visible)
        return;

    label->setText(percent >= 0 ? tr("%1 … %2%").arg(stage).arg(percent) : stage);
    if (percent < 0) {
        bar->setRange(0, 0); // 不确定进度：走马灯
    } else {
        bar->setRange(0, 100);
        bar->setValue(qBound(0, percent, 100));
    }
}

void RustEditionPage::refreshRuntimeUi()
{
    if (isAndroidMode()) {
        refreshAndroidUi();
        return;
    }
    if (!m_runtimeStatus)
        return;

    const HorizonRuntimeService::State state = m_runtime->state();
    const QString latest = m_runtime->latestVersion();
    const QString current = m_runtime->launcherVersion();

    QString badgeText;
    QColor tone(QStringLiteral("#64748B"));
    QColor textLight(QStringLiteral("#475569"));
    QColor textDark(QStringLiteral("#CBD5E1"));

    switch (state) {
    case HorizonRuntimeService::State::Ready:
        badgeText = current.isEmpty() ? tr("运行时就绪") : tr("运行时 %1").arg(current);
        tone = QColor(QStringLiteral("#10B981"));
        textLight = QColor(QStringLiteral("#047857"));
        textDark = QColor(QStringLiteral("#6EE7B7"));
        if (!latest.isEmpty() && latest != current) {
            m_runtimeStatus->setText(
                tr("运行时已就绪：<b>%1</b>；官方最新版本是 <b>%2</b>。").arg(current, latest));
        } else {
            m_runtimeStatus->setText(
                tr("运行时已就绪：<b>%1</b>（官方启动器，由方块盒子调用）。").arg(current));
        }
        break;
    case HorizonRuntimeService::State::Broken:
        badgeText = tr("运行时异常");
        tone = QColor(QStringLiteral("#EF4444"));
        textLight = QColor(QStringLiteral("#B91C1C"));
        textDark = QColor(QStringLiteral("#FCA5A5"));
        m_runtimeStatus->setText(
            tr("运行时文件在，但跑不起来。重新安装一次运行时通常能修好。"));
        break;
    case HorizonRuntimeService::State::Missing:
    case HorizonRuntimeService::State::Unknown:
    default:
        badgeText = tr("运行时未安装");
        m_runtimeStatus->setText(
            tr("还没有安装运行时。点右边的按钮，从官方镜像下载并校验（约 30 MB）。"));
        break;
    }

    m_runtimeBadge->setText(badgeText);
    m_runtimeBadge->setStyleSheet(badgeStyle(tone, textLight, textDark, 26));

    const bool autoCheck =
        SettingsManager::instance()->property("horizon/autoCheckUpdates", true)
            .toBool();
    if (autoCheck && state == HorizonRuntimeService::State::Ready && latest.isEmpty()
        && m_runtime->latestError().isEmpty()) {
        m_runtime->fetchLatest();
    }

    if (!latest.isEmpty() && !current.isEmpty() && latest != current)
        m_runtimeAction->setText(tr("更新运行时到 %1").arg(latest));
    else if (!current.isEmpty())
        m_runtimeAction->setText(tr("重新安装运行时"));
    else
        m_runtimeAction->setText(tr("下载并安装运行时"));

    m_runtimeAction->setEnabled(isSupportedOnThisPlatform() && !m_runtime->isBusy());
    m_runtimeFolder->setEnabled(true);
    updateActionState();
}

void RustEditionPage::refreshBuildCombo()
{
    if (isAndroidMode()) {
        refreshAndroidUi();
        return;
    }
    if (!m_buildCombo)
        return;

    const QString previous = selectedBuildTag().isEmpty()
                                 ? SettingsManager::instance()->property(kLastBuildKey).toString()
                                 : selectedBuildTag();

    m_buildCombo->blockSignals(true);
    m_buildCombo->clear();

    const QVector<HorizonBuild> builds = m_installer->allBuilds();
    int restoreIndex = -1;
    int firstInstalled = -1;
    for (int i = 0; i < builds.size(); ++i) {
        const HorizonBuild &build = builds.at(i);
        QString state;
        if (!build.installed) {
            state = tr("未安装");
        } else if (!build.prepared) {
            state = tr("已安装 · 未准备资源");
        } else if (!build.hasSounds) {
            state = tr("已准备（缺音效，建议重新准备）");
        } else {
            state = tr("已准备好");
        }

        QString label = build.title.isEmpty() ? build.tag : build.title;
        if (!build.mcVersion.isEmpty())
            label += tr("  ·  MC %1").arg(build.mcVersion);
        label += tr("  ·  %1").arg(state);
        if (!build.installed && build.downloadSize > 0)
            label += tr("  ·  %1").arg(HorizonPaths::humanSize(build.downloadSize));

        m_buildCombo->addItem(label, build.tag);
        if (build.tag == previous)
            restoreIndex = i;
        if (build.installed && firstInstalled < 0)
            firstInstalled = i;
    }

    if (builds.isEmpty()) {
        m_buildCombo->addItem(tr("暂时读不到可用版本"), QString());
    } else if (restoreIndex >= 0) {
        m_buildCombo->setCurrentIndex(restoreIndex);
    } else if (firstInstalled >= 0) {
        m_buildCombo->setCurrentIndex(firstInstalled);
    } else {
        m_buildCombo->setCurrentIndex(0);
    }
    m_buildCombo->blockSignals(false);

    updateBuildDetail();

    m_buildBadge->setText(tr("已装 %1 个版本").arg(HorizonPaths::installedTags().size()));
    m_buildBadge->setStyleSheet(badgeStyle(QColor(QStringLiteral("#EA580C")),
                                           QColor(QStringLiteral("#C2410C")),
                                           QColor(QStringLiteral("#FDBA74")), 30));

    updateActionState();
}

void RustEditionPage::updateBuildDetail()
{
    const QString tag = selectedBuildTag();
    if (tag.isEmpty()) {
        if (m_catalog->isFetched())
            m_buildStatus->setText(tr("镜像目录里没有当前系统可用的版本。"));
        else if (!m_catalog->errorString().isEmpty())
            m_buildStatus->setText(m_catalog->errorString());
        else
            m_buildStatus->setText(tr("正在读取官方版本清单…"));
        return;
    }

    HorizonBuild chosen;
    bool found = false;
    for (const HorizonBuild &build : m_installer->allBuilds()) {
        if (build.tag == tag) {
            chosen = build;
            found = true;
            break;
        }
    }

    QString detail = tr("版本 <b>%1</b>：").arg(tag);
    if (!found || !chosen.installed) {
        detail += tr("还没安装，点「安装此版本」开始下载。");
    } else if (!chosen.prepared) {
        detail += tr("已安装，还没准备资源；下一步选 26.3 文件夹并点「开始准备资源」。");
    } else if (!chosen.hasSounds) {
        detail += tr("已准备好，但缺音效；重新准备一次即可补上。");
    } else {
        detail += tr("已安装且资源就绪，可以启动。");
    }
    m_buildStatus->setText(detail);
}

void RustEditionPage::refreshInstanceCombo()
{
    if (isAndroidMode()) {
        refreshAndroidUi();
        return;
    }
    if (!m_instanceCombo)
        return;

    const QString previous = selectedInstanceId().isEmpty()
                                 ? SettingsManager::instance()->property(kLastInstanceKey).toString()
                                 : selectedInstanceId();

    m_instanceCombo->blockSignals(true);
    m_instanceCombo->clear();

    const QVector<HorizonInstance> list = m_instances->instances();
    int restoreIndex = -1;
    for (int i = 0; i < list.size(); ++i) {
        const HorizonInstance &instance = list.at(i);
        QString label = instance.name;
        if (!instance.tag.isEmpty())
            label += tr("  ·  %1").arg(instance.tag);
        m_instanceCombo->addItem(label, instance.id);
        if (instance.id == previous)
            restoreIndex = i;
    }

    if (list.isEmpty()) {
        m_instanceCombo->addItem(tr("还没有实例"), QString());
        m_instanceInfo->setText(tr("新建一个实例，把你的存档与设置单独放一套。"));
    } else if (restoreIndex >= 0) {
        m_instanceCombo->setCurrentIndex(restoreIndex);
    } else {
        const HorizonInstance recent = m_instances->mostRecent();
        for (int i = 0; i < list.size(); ++i) {
            if (list.at(i).id == recent.id) {
                m_instanceCombo->setCurrentIndex(i);
                break;
            }
        }
    }
    m_instanceCombo->blockSignals(false);

    // 没有激活实例时用下拉里最近选的这个
    if (m_instances->activeInstanceId().isEmpty() && !selectedInstanceId().isEmpty())
        m_instances->setActiveInstanceId(selectedInstanceId());

    updateInstanceDetail();
    refreshActiveInstance();
    updateActionState();
}

void RustEditionPage::updateInstanceDetail()
{
    if (isAndroidMode())
        return;
    const QString id = selectedInstanceId();
    if (id.isEmpty()) {
        m_instanceInfo->setText(tr("新建一个实例，把你的存档与设置单独放一套。"));
        return;
    }

    const HorizonInstance instance = m_instances->instanceById(id);
    QString detail = tr("目录：%1").arg(HorizonPaths::instanceDir(id));
    if (instance.lastPlayed.isValid()) {
        detail += tr("\n上次游玩：%1")
                      .arg(instance.lastPlayed.toString(QStringLiteral("yyyy-MM-dd HH:mm")));
    }
    m_instanceInfo->setText(detail);
}

void RustEditionPage::refreshAccountUi()
{
    if (isAndroidMode()) {
        refreshAndroidUi();
        return;
    }
    if (!m_accountStatus)
        return;

    const bool loggedIn = m_session->hasAccount();
    const bool signingIn = m_session->isSigningIn();

    // 先说明这次启动会用哪个身份：离线 / 第三方账户根本不需要下面的微软登录
    if (m_launchIdentity) {
        const HorizonLaunchRole role = HorizonIdentity::currentRole();
        const QString name = HorizonIdentity::currentAccountName();
        if (role == HorizonLaunchRole::Microsoft) {
            m_launchIdentity->setText(
                loggedIn
                    ? tr("本次用<b>微软正版</b>启动，交给 Horizon 用「%1」做正版校验；"
                         "进需要正版验证的线上服务器都用这个身份。")
                          .arg(m_session->accountName())
                    : tr("本次用<b>微软正版</b>启动，但下面还没登录微软账号。登录一次就能玩，"
                         "也可以在「账户管理 > 角色」里切到离线 / 第三方账户直接启动。"));
        } else if (name.isEmpty()) {
            m_launchIdentity->setText(
                tr("选中的游戏角色已经不在账户列表里了，去「账户管理 > 角色」重新选一个。"));
        } else if (role == HorizonLaunchRole::Offline) {
            m_launchIdentity->setText(
                tr("本次用<b>离线账户「%1」</b>启动：不用登录微软账号，单人游戏和离线模式的"
                   "服务器都能进；进需要正版验证的线上服务器要切回微软正版。")
                    .arg(name));
        } else {
            m_launchIdentity->setText(
                tr("本次用<b>第三方账户「%1」</b>启动：不用登录微软账号，进游戏用的就是这个"
                   "角色名，单人游戏和离线模式服务器都能进；需要正版验证的服务器仍要用微软正版。")
                    .arg(name));
        }
    }

    if (loggedIn) {
        m_accountStatus->setText(
            HorizonIdentity::authenticRoleSelected()
                ? tr("已登录：<b>%1</b>。角色页已选中这个正版角色，启动就用它做正版校验。")
                      .arg(m_session->accountName())
                : tr("已登录：<b>%1</b>。在「账户管理 > 角色」里选中正版角色后，"
                     "启动就用这个账号做正版校验。")
                      .arg(m_session->accountName()));
        m_accountBadge->setText(tr("Horizon 已登录"));
        m_accountBadge->setStyleSheet(badgeStyle(QColor(QStringLiteral("#10B981")),
                                                 QColor(QStringLiteral("#047857")),
                                                 QColor(QStringLiteral("#6EE7B7")), 26));
    } else if (m_runtime->isReady()) {
        m_accountStatus->setText(
            m_session->signInConfigured()
                ? tr("还没有登录微软账号。点「登录微软账号」，在弹出的页面里输入验证码即可。")
                : tr("当前运行时没有配置微软登录，暂时只能等官方更新。"));
        m_accountBadge->setText(tr("账号未登录"));
        m_accountBadge->setStyleSheet(badgeStyle(QColor(QStringLiteral("#64748B")),
                                                 QColor(QStringLiteral("#475569")),
                                                 QColor(QStringLiteral("#CBD5E1")), 26));
    } else {
        m_accountStatus->setText(tr("装好运行时后就能登录微软账号。"));
        m_accountBadge->setText(tr("账号未登录"));
        m_accountBadge->setStyleSheet(badgeStyle(QColor(QStringLiteral("#64748B")),
                                                 QColor(QStringLiteral("#475569")),
                                                 QColor(QStringLiteral("#CBD5E1")), 26));
    }

    m_signInBtn->setText(signingIn ? tr("取消登录")
                                   : (loggedIn ? tr("重新登录") : tr("登录微软账号")));
    m_signInBtn->setEnabled(m_runtime->isReady() || signingIn);
    m_signInBtn->setVisible(m_session->signInConfigured() || loggedIn || signingIn);

    if (signingIn && m_session->signInCode().isEmpty()) {
        m_signInCode->setText(tr("正在向微软申请设备码…"));
        m_signInCode->show();
    }
    if (!signingIn && m_session->signInCode().isEmpty()) {
        m_signInCode->hide();
        m_openSignInBtn->hide();
    }

    updateActionState();
}

void RustEditionPage::updateActionState()
{
    // 安卓端的按钮状态由 refreshAndroidUi 负责（界面和电脑版是同一套控件）
    if (isAndroidMode())
        return;

    const bool supported = isSupportedOnThisPlatform();
    const QString tag = selectedBuildTag();
    const QString instanceId = selectedInstanceId();

    bool installed = false;
    bool prepared = false;
    for (const HorizonBuild &build : m_installer->installedBuilds()) {
        if (build.tag == tag) {
            installed = true;
            prepared = build.prepared;
            break;
        }
    }

    const bool gameRunning = m_session->isGameRunning();
    const bool idle = !gameRunning && !m_session->isPreparing() && !m_installer->isInstalling();

    m_buildCombo->setEnabled(supported && !m_installer->isInstalling());
    m_installBuildBtn->setEnabled(supported && !tag.isEmpty() && !installed && idle);
    m_removeBuildBtn->setEnabled(supported && installed && idle);
    m_pickMinecraftBtn->setEnabled(supported && !m_session->isPreparing());
    m_prepareBtn->setEnabled(supported && installed && !prepared && idle);

    const bool hasInstance = !instanceId.isEmpty();
    m_newInstanceBtn->setEnabled(supported && !m_installer->isInstalling()
                                 && !HorizonPaths::installedTags().isEmpty());
    m_renameInstanceBtn->setEnabled(hasInstance);
    m_deleteInstanceBtn->setEnabled(hasInstance && !m_session->isGameRunning());
    m_openInstanceBtn->setEnabled(hasInstance);

    bool selectedInstalled = false;
    if (!tag.isEmpty() && !HorizonPaths::installedTags().isEmpty()) {
        const HorizonInstance current = m_instances->instanceById(instanceId);
        selectedInstalled = HorizonPaths::isTagInstalled(tag) && current.tag != tag;
    }
    m_setTagBtn->setEnabled(hasInstance && selectedInstalled && !m_session->isGameRunning());

    const bool running = gameRunning;
    m_launchBtn->setEnabled(supported && hasInstance && !running && !m_session->isPreparing());
    m_stopBtn->setVisible(running);
    m_launchBtn->setText(running ? tr("游戏运行中…") : tr("启动游戏"));

    m_signInBtn->setEnabled((m_runtime->isReady() || m_session->isSigningIn()) && supported);

    // 安装新实例那几个控件最后再按流水线状态收一遍口
    refreshFlowUi();
}

// ───────────────────────────── 事件 ─────────────────────────────

void RustEditionPage::onRuntimeStateChanged()
{
    refreshRuntimeUi();
}

void RustEditionPage::onRuntimeLatestChanged()
{
    if (!m_runtime->latestError().isEmpty())
        appendLog(m_runtime->latestError());
    refreshRuntimeUi();
}

void RustEditionPage::onRuntimeProgress(const QString &stage, int percent)
{
    const bool running = m_runtime->isBusy() || percent >= 0;
    setProgress(m_runtimeProgressBar, m_runtimeProgressLabel, stage, percent, running);
    updateActionState();
}

void RustEditionPage::onRuntimeInstallFinished(bool ok, const QString &message)
{
    setProgress(m_runtimeProgressBar, m_runtimeProgressLabel, message, 100, false);
    // 安装新实例的流水线自己会提示成功 / 失败，这里不再重复弹一次
    const bool flowDriving = m_flow && m_flow->isRunning();
    if (ok) {
        if (!flowDriving)
            NotificationManager::showSuccess(this, message);
        appendLog(message);
        m_runtime->refresh();
        m_session->refreshAccount();
    } else {
        if (!flowDriving)
            NotificationManager::showError(this, message);
        appendLog(message);
    }
    refreshRuntimeUi();
    refreshFlowUi();
}

void RustEditionPage::onBuildProgress(const QString &stage, int percent)
{
    const bool running = m_installer->isInstalling() || percent >= 0;
    setProgress(m_buildProgressBar, m_buildProgressLabel, stage, percent, running);
    if (!m_pendingUpdateTag.isEmpty() && !m_pendingUpdateInstanceId.isEmpty())
        emit instanceUpgradeProgress(m_pendingUpdateInstanceId, stage, percent);
    updateActionState();
}

void RustEditionPage::onBuildInstalled(const QString &tag, bool ok, const QString &message)
{
    setProgress(m_buildProgressBar, m_buildProgressLabel, message, 100, false);
    appendLog(message);
    // 安装新实例的流水线自己会提示，且装完会接着准备资源，这里只刷新界面
    const bool flowDriving = m_flow && m_flow->isRunning();
    const bool upgradePending = !tag.isEmpty() && m_pendingUpdateTag == tag;
    if (ok) {
        if (!flowDriving && !upgradePending)
            NotificationManager::showSuccess(this, message);
        SettingsManager::instance()->setProperty(kLastBuildKey, tag);
        refreshBuildCombo();

        // 实例管理页的一键升级：下载完成 → 自动切到这个实例并准备资源
        if (upgradePending) {
            const QString targetId = m_pendingUpdateInstanceId.isEmpty()
                                         ? m_instances->activeInstanceId()
                                         : m_pendingUpdateInstanceId;
            m_pendingUpdateTag.clear();
            m_pendingUpdateInstanceId.clear();
            if (!targetId.isEmpty()) {
                applyInstanceTag(targetId, tag, tr("已升级到 %1。").arg(tag));
                emit instanceUpgradeFinished(targetId, true, tr("已升级到 %1。").arg(tag));
            }
        }
    } else {
        if (upgradePending) {
            const QString targetId = m_pendingUpdateInstanceId.isEmpty()
                                         ? m_instances->activeInstanceId()
                                         : m_pendingUpdateInstanceId;
            m_pendingUpdateTag.clear();
            m_pendingUpdateInstanceId.clear();
            emit instanceUpgradeFinished(targetId, false, message);
        }
        if (!flowDriving)
            NotificationManager::showError(this, message);
    }
    refreshActiveInstance();
    updateActionState();
    refreshFlowUi();
}

void RustEditionPage::onAccountChanged()
{
    refreshAccountUi();
}

void RustEditionPage::onSignInCode(const QString &url, const QString &code)
{
    m_signInCode->setText(
        tr("在方块盒子的登录窗口里完成微软账号登录即可（页面会自动带上验证码 <b>%2</b>；"
           "也可以手动打开 %1 输入）。").arg(url, code));
    m_signInCode->show();
    m_openSignInBtn->show();
    appendLog(tr("微软登录：打开 %1 ，输入验证码 %2").arg(url, code));

    // 登录页放进方块盒子自己的窗口，不再弹系统浏览器
    if (isVisible())
        openSignInWindow(url, code);
}

void RustEditionPage::openSignInWindow(const QString &url, const QString &code)
{
    if (!m_loginWindow) {
        m_loginWindow = new WebLoginWindow(this);
        connect(m_loginWindow, &WebLoginWindow::closed, this, [this]() {
            // 用户自己关掉登录窗口＝取消这次登录
            if (m_session && m_session->isSigningIn())
                m_session->cancelSignIn();
        });
        connect(m_loginWindow, &WebLoginWindow::failed, this, [this](const QString &) {
            // 内嵌登录页不可用：退回系统浏览器，验证码仍然显示在页面上
            if (!m_session || !m_session->isSigningIn())
                return;
            QDesktopServices::openUrl(QUrl(m_session->signInUrl()));
        });
    }
    // 当前平台没有内嵌浏览器时 open() 返回 false，照旧用系统浏览器
    if (!m_loginWindow->open(url, tr("登录微软账号"), code))
        QDesktopServices::openUrl(QUrl(url));
}

void RustEditionPage::onSignInFinished(bool ok, const QString &message)
{
    if (m_loginWindow)
        m_loginWindow->close();
    m_signInCode->hide();
    m_openSignInBtn->hide();
    appendLog(message);
    if (ok) {
        NotificationManager::showSuccess(this, message);
    } else {
        NotificationManager::showError(this, message);
    }
    refreshAccountUi();
}

void RustEditionPage::onPrepareLog(const QString &line)
{
    appendLog(line);
}

void RustEditionPage::onPrepareFinished(bool ok, const QString &message)
{
    appendLog(message);
    // 流水线正在跑的时候由它统一提示（成功会接着建实例，失败会写清原因）
    const bool flowDriving = m_flow && m_flow->isRunning();
    if (ok) {
        if (!flowDriving)
            NotificationManager::showSuccess(this, message);
        refreshBuildCombo();
    } else if (!flowDriving) {
        NotificationManager::showError(this, message);
    }
    updateActionState();
    refreshFlowUi();
}

void RustEditionPage::onGameStarted(const QString &instanceId)
{
    m_launchStatus->setText(tr("游戏已启动。"));
    appendLog(tr("游戏已启动。"));
    // 进程真的起来了：任务卡片切到「游戏运行中」
    if (m_launchTaskInstanceId.isEmpty() || m_launchTaskInstanceId == instanceId) {
        m_launchTaskInstanceId = instanceId;
        if (m_launchTaskInstanceName.isEmpty())
            m_launchTaskInstanceName = m_instances->instanceById(instanceId).name;
        if (m_launchTaskInstanceName.isEmpty())
            m_launchTaskInstanceName = instanceId;
        emit launchTaskRunning(m_launchTaskInstanceId, m_launchTaskInstanceName);
    }
    refreshActiveInstance();
    updateActionState();

    // 实例级「启动后自动关闭启动器」：只有真正跑起来才退，启动失败时保持界面可看日志
    const HorizonInstance instance = m_instances->instanceById(instanceId);
    if (instance.closeAfterLaunch)
        emit closeLauncherRequested();
}

void RustEditionPage::onGameStopped(const QString &instanceId, int exitCode, bool stoppedByUser,
                                    const QString &summary)
{
    m_launchStatus->setText(summary);
    appendLog(summary);
    if (stoppedByUser)
        NotificationManager::showInfo(this, summary);
    else if (exitCode == 0)
        NotificationManager::showInfo(this, summary);
    else
        NotificationManager::showError(this, summary);

    // 启动任务收尾：异常退出把卡片留在失败态（原因写在卡片上），正常退出按终态收起
    if (!m_launchTaskInstanceId.isEmpty()
        && (instanceId.isEmpty() || m_launchTaskInstanceId == instanceId)) {
        const bool abnormal = !stoppedByUser && exitCode != 0;
        if (abnormal)
            emit launchTaskFailed(m_launchTaskInstanceId, m_launchTaskInstanceName, summary);
        else
            emit launchTaskStopped(m_launchTaskInstanceId, m_launchTaskInstanceName, summary);
        resetLaunchTask();
    }

    refreshActiveInstance();
    updateActionState();
}

void RustEditionPage::appendLog(const QString &line)
{
    if (!m_logView || line.trimmed().isEmpty())
        return;
    m_logView->appendPlainText(line);
}

// ───────────────────────────── 操作 ─────────────────────────────

void RustEditionPage::launchActiveInstance()
{
    QString id = m_instances->activeInstanceId();
    if (id.isEmpty())
        id = selectedInstanceId();
    launchInstance(id);
}

void RustEditionPage::launchInstance(const QString &id, const QString &quickSaveName,
                                     const QString &quickServer)
{
    if (isAndroidMode()) {
        quint32 profile = HorizonAndroidApp::activeProfileId();
        bool ok = false;
        const uint requested = id.toUInt(&ok);
        if (ok)
            profile = requested;

        QString error;
        if (!HorizonAndroidApp::resourcesReady()) {
            if (!HorizonAndroidApp::selectProfile(profile, &error)) {
                NotificationManager::showError(this, error);
                return;
            }
            launchAndroidApp();
            emit instanceChanged(QString::number(profile));
            NotificationManager::showInfo(
                this, tr("26.3 资源还没准备好，已打开内置启动器；在启动器里完成准备后，"
                         "就能从方块盒子直接启动这个配置。"));
            return;
        }

        if (!HorizonAndroidApp::launchProfile(profile, &error)) {
            NotificationManager::showError(this, error);
            if (m_launchStatus)
                m_launchStatus->setText(error);
            return;
        }
        appendLog(tr("正在启动 Rust 版 Profile %1").arg(profile + 1));
        emit instanceChanged(QString::number(profile));
        return;
    }
    if (id.isEmpty() || !m_instances->contains(id)) {
        NotificationManager::showInfo(this, tr("先选一个 Rust 版实例。"));
        return;
    }
    if (m_session->isGameRunning()) {
        NotificationManager::showInfo(this, tr("已经有一个 Rust 版实例在运行了。"));
        return;
    }

    setActiveInstance(id);

    const QVector<HorizonCheck> checks = HorizonHealth::preflight(id, true);
    if (!HorizonHealth::readyToLaunch(checks)) {
        QStringList blocking;
        for (const HorizonCheck &check : checks) {
            if (!check.ok && check.blocking)
                blocking << QStringLiteral("· %1：%2").arg(check.title, check.detail);
        }
        AppMessageBox box(this);
        box.setIcon(AppMessageBox::Warning);
        box.setWindowTitle(tr("还不能启动"));
        box.setText(tr("启动前体检没有通过，先处理下面几项："));
        box.setInformativeText(blocking.join(QLatin1Char('\n')));
        box.setStandardButtons(AppMessageBox::Ok);
        box.exec();
        appendLog(tr("启动前体检未通过：\n%1").arg(blocking.join(QLatin1Char('\n'))));
        return;
    }

    // 实例级「启动前自动备份」：只备份有改动的世界太复杂，这里按设置全量备份一次
    const HorizonInstance instance = m_instances->instanceById(id);
    if (instance.autoBackup) {
        const QStringList worlds = HorizonMaintenance::worldNames(id);
        if (!worlds.isEmpty()) {
            QApplication::setOverrideCursor(Qt::WaitCursor);
            int backed = 0;
            for (const QString &world : worlds) {
                if (HorizonMaintenance::backupWorld(id, world, QString(), nullptr, nullptr))
                    ++backed;
            }
            QApplication::restoreOverrideCursor();
            appendLog(tr("启动前已自动备份 %1 个存档。").arg(backed));
        }
    }

    appendLog(tr("启动前体检通过，正在启动 %1 …").arg(id));
    m_launchStatus->setText(tr("正在启动…"));

    // 启动任务：任务栏 / 任务列表里也挂一条，和 Java 版一样能看到「启动中 → 游戏运行中」
    m_launchTaskInstanceId = id;
    m_launchTaskInstanceName = instance.name.isEmpty() ? id : instance.name;
    emit launchTaskStarted(m_launchTaskInstanceId, m_launchTaskInstanceName);

    m_session->startPlay(id, quickSaveName, quickServer);
    updateActionState();
}

void RustEditionPage::resetLaunchTask()
{
    m_launchTaskInstanceId.clear();
    m_launchTaskInstanceName.clear();
}

void RustEditionPage::runHealthCheck(const QString &id)
{
    if (isAndroidMode()) {
        HorizonAndroidAppService *port = HorizonAndroidAppService::instance();
        port->refresh();
        const HorizonAndroidApp::InstalledInfo info = port->installedInfo();
        const HorizonAndroidApp::ReleaseInfo release = port->latest();

        QStringList checks;
        checks << (info.installed
                       ? tr("Rust 版：已内置 %1（%2）")
                             .arg(info.versionName.isEmpty() ? tr("版本号读不到")
                                                             : info.versionName,
                                  info.packageId)
                       : tr("Rust 版：没有内置成功"));
        checks << tr("本机 CPU 架构：%1").arg(HorizonAndroidApp::deviceAbi());
        if (release.valid) {
            checks << tr("内置引擎版本：%1").arg(release.tag);
        } else {
            checks << tr("内置引擎版本：读不到，请重新安装方块盒子");
        }
        checks << tr("账号、存档、触摸与渲染设置由内置 Rust 版自己检查，方块盒子只负责打开它。");

        AppMessageBox box(this);
        box.setIcon(info.installed ? AppMessageBox::Information : AppMessageBox::Warning);
        box.setWindowTitle(info.installed ? tr("Rust 版已就绪") : tr("Rust 版没有内置成功"));
        box.setText(info.installed ? tr("启动前体检结果：")
                                   : tr("启动前体检结果：请重新安装方块盒子。"));
        box.setInformativeText(checks.join(QLatin1Char('\n')));
        box.setStandardButtons(AppMessageBox::Ok);
        box.exec();

        appendLog(tr("=== Rust 版启动前体检 ===\n%1").arg(checks.join(QLatin1Char('\n'))));
        refreshAndroidUi();
        return;
    }

    QString target = id;
    if (target.isEmpty())
        target = m_instances->activeInstanceId();
    if (target.isEmpty())
        target = selectedInstanceId();
    if (target.isEmpty()) {
        NotificationManager::showInfo(this, tr("先选一个 Rust 版实例再体检。"));
        return;
    }

    const QVector<HorizonCheck> checks = HorizonHealth::preflight(target, true);
    const bool ready = HorizonHealth::readyToLaunch(checks);

    AppMessageBox box(this);
    box.setIcon(ready ? AppMessageBox::Information : AppMessageBox::Warning);
    box.setWindowTitle(ready ? tr("体检通过") : tr("体检发现问题"));
    box.setText(ready ? tr("这个实例已经可以启动。")
                      : tr("下面几项还需要处理（标「通过」的不用管）："));
    box.setInformativeText(HorizonHealth::checksToText(checks));
    box.setStandardButtons(AppMessageBox::Ok);
    box.exec();

    appendLog(tr("=== 启动前体检 ===\n%1").arg(HorizonHealth::checksToText(checks)));
}

void RustEditionPage::updateActiveInstance()
{
    if (isAndroidMode()) {
        startAndroidInstall();
        return;
    }
    upgradeInstance(m_instances->activeInstanceId());
}

bool RustEditionPage::applyInstanceTag(const QString &instanceId, const QString &tag,
                                       const QString &successMessage)
{
    if (isAndroidMode())
        return false;
    const HorizonInstance instance = m_instances->instanceById(instanceId);
    if (instance.id.isEmpty() || tag.isEmpty())
        return false;
    if (!HorizonPaths::isTagInstalled(tag)) {
        NotificationManager::showError(
            this, tr("版本 %1 还没装到本机，先到「版本与更新」里装好再切换。").arg(tag));
        return false;
    }
    if (instance.tag == tag)
        return true;

    m_instances->setInstanceTag(instance.id, tag, true); // 旧版本记为「上一版」，可随时回滚
    appendLog(tr("实例 %1 版本：%2 → %3").arg(instance.name, instance.tag, tag));
    if (!successMessage.isEmpty())
        NotificationManager::showSuccess(this, successMessage);

    // 新版本还没准备资源时，沿用实例自己的 26.3 目录自动准备一次
    if (!HorizonPaths::isTagPrepared(tag)) {
        const HorizonInstance updated = m_instances->instanceById(instanceId);
        if (!updated.minecraftDir.isEmpty() && QFileInfo(updated.minecraftDir).isDir()) {
            appendLog(tr("新版本还没准备资源，开始准备…"));
            NotificationManager::showInfo(this, tr("正在准备 %1 的资源，完成后就能启动。").arg(tag));
            m_session->startPrepare(tag, updated.minecraftDir);
        } else {
            NotificationManager::showInfo(
                this, tr("已切换到 %1，还需要在「版本与更新」里准备一次资源。").arg(tag));
        }
    }
    refreshActiveInstance();
    refreshBuildCombo();
    return true;
}

void RustEditionPage::startInstanceUpgrade(const QString &instanceId, const QString &tag)
{
    if (isAndroidMode()) {
        startAndroidInstall();
        return;
    }
    const HorizonInstance instance = m_instances->instanceById(instanceId);
    if (instance.id.isEmpty())
        return;
    if (tag.isEmpty()) {
        const QString message = tr("读不到版本清单，检查一下网络或镜像设置。");
        NotificationManager::showError(this, message);
        emit instanceUpgradeFinished(instance.id, false, message);
        return;
    }
    if (tag == instance.tag) {
        NotificationManager::showInfo(this, tr("已经是最新版本了。"));
        emit instanceUpgradeFinished(instance.id, true, tr("已经是最新版本了。"));
        return;
    }

    if (!HorizonPaths::isTagInstalled(tag)) {
        m_pendingUpdateTag = tag;
        m_pendingUpdateInstanceId = instance.id;
        NotificationManager::showInfo(
            this, tr("正在下载新版本 %1，下载完会自动切换并准备资源。").arg(tag));
        emit instanceUpgradeStarted(instance.id, tag);
        m_installer->install(tag);
        return;
    }

    applyInstanceTag(instance.id, tag,
                     tr("已升级到 %1；旧版本 %2 保留，可随时回滚。").arg(tag, instance.tag));
    emit instanceUpgradeFinished(
        instance.id, true, tr("已升级到 %1；旧版本 %2 保留，可随时回滚。").arg(tag, instance.tag));
}

void RustEditionPage::upgradeInstance(const QString &instanceId)
{
    if (isAndroidMode()) {
        startAndroidInstall();
        return;
    }
    const HorizonInstance instance = m_instances->instanceById(instanceId);
    if (instance.id.isEmpty())
        return;

    if (m_session->isGameRunning()) {
        const QString message = tr("「%1」正在运行，先退出游戏再升级。")
                                    .arg(instance.name.isEmpty() ? instance.id : instance.name);
        NotificationManager::showInfo(this, message);
        emit instanceUpgradeFinished(instance.id, false, message);
        return;
    }
    if (m_installer->isInstalling()) {
        NotificationManager::showInfo(this, tr("正在安装另一个版本，等这次装完再升级。"));
        return;
    }

    const HorizonCatalogRelease newest = m_catalog->newest();
    if (newest.tag.isEmpty()) {
        // 清单还没拉过：先拉清单，回来后由 fetchedChanged 接着走
        m_pendingUpdateInstanceId = instance.id;
        m_pendingCatalogUpgrade = true;
        m_manualUpdateCheck = true;
        NotificationManager::showInfo(this, tr("正在获取最新版本信息…"));
        emit instanceUpgradeStarted(instance.id, QString());
        m_catalog->fetch(true);
        return;
    }
    startInstanceUpgrade(instance.id, newest.tag);
}

bool RustEditionPage::switchInstanceVersion(const QString &instanceId, const QString &tag)
{
    if (isAndroidMode()) {
        NotificationManager::showInfo(
            this, tr("手机版的版本切换在 Starling 里完成，方块盒子这边不能切换实例版本。"));
        return false;
    }
    if (m_session->isGameRunning()) {
        NotificationManager::showInfo(this, tr("游戏正在运行，先退出游戏再切换版本。"));
        return false;
    }
    const HorizonInstance instance = m_instances->instanceById(instanceId);
    if (instance.id.isEmpty() || tag.isEmpty())
        return false;
    if (instance.tag == tag)
        return true;
    return applyInstanceTag(instance.id, tag, tr("已切换到 %1。").arg(tag));
}

void RustEditionPage::prepareInstance(const QString &instanceId)
{
    if (isAndroidMode()) {
        NotificationManager::showInfo(
            this, tr("手机版的 26.3 资源由 Starling 自己下载和准备，方块盒子这边不用再点一次。"));
        return;
    }
    const HorizonInstance instance = m_instances->instanceById(instanceId);
    if (instance.id.isEmpty())
        return;
    if (instance.tag.isEmpty() || !HorizonPaths::isTagInstalled(instance.tag)) {
        NotificationManager::showInfo(
            this, tr("这个实例还没有装好版本，先去「版本与更新」装一个。"));
        showSection(Section::Builds);
        return;
    }
    if (m_session->isGameRunning()) {
        NotificationManager::showInfo(this, tr("游戏正在运行，先退出游戏再准备资源。"));
        return;
    }
    if (m_session->isPreparing()) {
        NotificationManager::showInfo(this, tr("正在准备另一个版本，等这次完成再试。"));
        return;
    }

    QString dir = instance.minecraftDir;
    if (dir.isEmpty())
        dir = SettingsManager::instance()->property(kMinecraftDirKey).toString();
    if (dir.isEmpty() || !QFileInfo(dir).isDir()) {
        NotificationManager::showInfo(
            this, tr("先给这个实例选一个 26.3 游戏文件夹，再准备资源。"));
        showSection(Section::Builds);
        return;
    }

    NotificationManager::showInfo(
        this, tr("正在准备 %1 的资源，完成后就能启动。").arg(instance.tag));
    m_session->startPrepare(instance.tag, dir);
}

void RustEditionPage::checkForUpdates()
{
    if (isAndroidMode()) {
        m_manualUpdateCheck = true;
        NotificationManager::showInfo(this, tr("正在检查内置 Rust 版的引擎版本…"));
        HorizonAndroidAppService::instance()->fetchLatest(true);
        refreshAndroidUi();
        return;
    }
    m_manualUpdateCheck = true;
    NotificationManager::showInfo(this, tr("正在检查运行时与游戏版本更新…"));
    m_runtime->fetchLatest();
    m_catalog->fetch(true);
    refreshUpdateHint();

    // 清单是异步回来的：给一个兜底提示，避免用户以为没反应
    QTimer::singleShot(1500, this, [this]() {
        const HorizonInstance instance =
            m_instances->instanceById(m_instances->activeInstanceId());
        if (instance.id.isEmpty())
            return;
        const HorizonCatalogRelease newest = m_catalog->newest();
        if (!newest.tag.isEmpty() && newest.tag == instance.tag)
            NotificationManager::showInfo(this, tr("游戏版本已经是最新的。"));
        else if (newest.tag.isEmpty())
            NotificationManager::showInfo(this, tr("暂时读不到版本清单，检查一下网络或镜像设置。"));
    });
}

void RustEditionPage::rollbackActiveInstance()
{
    rollbackInstance(m_instances->activeInstanceId());
}

void RustEditionPage::rollbackInstance(const QString &instanceId)
{
    if (isAndroidMode()) {
        NotificationManager::showInfo(
            this, tr("手机版没有「回滚上一版」：需要旧版本时重新下载对应安装包覆盖安装即可。"));
        return;
    }
    const HorizonInstance instance = m_instances->instanceById(instanceId);
    if (instance.id.isEmpty())
        return;
    if (instance.previousTag.isEmpty()) {
        NotificationManager::showInfo(this, tr("这个实例还没有可回滚的上一版。"));
        return;
    }
    if (m_session->isGameRunning()) {
        NotificationManager::showInfo(this, tr("游戏正在运行，先退出游戏再回滚。"));
        return;
    }
    if (!HorizonPaths::isTagInstalled(instance.previousTag)) {
        NotificationManager::showError(
            this, tr("上一版 %1 已经被删掉了，先到版本列表重新安装。").arg(instance.previousTag));
        return;
    }

    applyInstanceTag(instance.id, instance.previousTag,
                     tr("已回滚到 %1。").arg(instance.previousTag));
}

QString RustEditionPage::selectedWorldName() const
{
    if (!m_worldList || !m_worldList->currentItem())
        return QString();
    return m_worldList->currentItem()->data(Qt::UserRole).toString();
}

void RustEditionPage::refreshWorldList()
{
    if (!m_worldList || !m_worldSummary)
        return;

    if (isAndroidMode()) {
        m_worldList->clear();
        m_worldSummary->setText(
            tr("手机版的存档、资源包和模组都在 Starling 自己的应用里，方块盒子读不到。"
               "请在手机版里管理（Saves / Packs / Mods）。"));
        return;
    }

    const QString id = m_instances->activeInstanceId();
    m_worldList->clear();
    if (id.isEmpty()) {
        m_worldSummary->setText(tr("先在实例管理里选择一个 Rust 实例。"));
        return;
    }

    const QStringList worlds = HorizonMaintenance::worldNames(id);
    m_worldSummary->setText(worlds.isEmpty()
                                ? tr("这个实例还没有存档；进游戏创建世界后会出现在这里。")
                                : tr("共 %1 个世界；选中一个可以单独备份。").arg(worlds.size()));

    for (const QString &world : worlds) {
        const QString worldPath = HorizonPaths::savesDir(id) + QLatin1Char('/') + world;
        qint64 size = 0;
        QDirIterator it(worldPath, QDir::Files | QDir::NoDotAndDotDot | QDir::Hidden,
                        QDirIterator::Subdirectories);
        while (it.hasNext()) {
            it.next();
            size += it.fileInfo().size();
        }
        QFileInfo level(worldPath + QStringLiteral("/level.dat"));
        const QString modified = level.exists()
                                     ? level.lastModified().toString(QStringLiteral("yyyy-MM-dd HH:mm"))
                                     : tr("未知时间");
        const int backups = HorizonMaintenance::worldBackups(id, world).size();

        auto *item = new QListWidgetItem(
            tr("%1     %2     上次修改 %3     %4 份备份")
                .arg(world, HorizonPaths::humanSize(size), modified,
                     backups > 0 ? QString::number(backups) : tr("无")),
            m_worldList);
        item->setData(Qt::UserRole, world);
    }
}

void RustEditionPage::backupSelectedWorld()
{
    if (isAndroidMode()) {
        NotificationManager::showInfo(
            this, tr("手机版的存档在 Starling 自己的应用里，备份请在手机版里操作。"));
        return;
    }
    const QString id = m_instances->activeInstanceId();
    if (id.isEmpty())
        return;
    if (m_session->isGameRunning()) {
        NotificationManager::showInfo(this, tr("先退出游戏再备份存档。"));
        return;
    }
    const QString world = selectedWorldName();
    if (world.isEmpty()) {
        NotificationManager::showInfo(this, tr("先在存档列表里选中一个世界。"));
        return;
    }

    QString error;
    QString archive;
    QApplication::setOverrideCursor(Qt::WaitCursor);
    const bool ok = HorizonMaintenance::backupWorld(id, world, QString(), &archive, &error);
    QApplication::restoreOverrideCursor();
    if (ok) {
        NotificationManager::showSuccess(this, tr("「%1」已备份。").arg(world));
        appendLog(tr("存档已备份：%1").arg(archive));
        refreshWorldList();
    } else {
        NotificationManager::showError(this, error);
    }
}

void RustEditionPage::backupActiveWorlds()
{
    if (isAndroidMode()) {
        NotificationManager::showInfo(
            this, tr("手机版的存档在 Starling 自己的应用里，备份请在手机版里操作。"));
        return;
    }
    const HorizonInstance instance =
        m_instances->instanceById(m_instances->activeInstanceId());
    if (instance.id.isEmpty())
        return;
    if (m_session->isGameRunning()) {
        NotificationManager::showInfo(this, tr("先退出游戏再备份存档。"));
        return;
    }

    const QStringList worlds = HorizonMaintenance::worldNames(instance.id);
    if (worlds.isEmpty()) {
        NotificationManager::showInfo(this, tr("这个实例还没有存档。"));
        return;
    }

    QApplication::setOverrideCursor(Qt::WaitCursor);
    QStringList failed;
    int backed = 0;
    for (const QString &world : worlds) {
        QString error;
        if (HorizonMaintenance::backupWorld(instance.id, world, QString(), nullptr, &error))
            ++backed;
        else
            failed << QStringLiteral("%1：%2").arg(world, error);
    }
    QApplication::restoreOverrideCursor();

    if (failed.isEmpty()) {
        NotificationManager::showSuccess(this, tr("已备份 %1 个存档。").arg(backed));
        appendLog(tr("存档备份完成：%1 个世界").arg(backed));
        refreshWorldList();
    } else {
        AppMessageBox::warning(
            this, tr("部分存档没备份成功"),
            tr("成功 %1 个，失败 %2 个：\n%3").arg(backed).arg(failed.size())
                .arg(failed.join(QLatin1Char('\n'))));
    }
}

void RustEditionPage::restoreActiveWorld()
{
    if (isAndroidMode()) {
        NotificationManager::showInfo(
            this, tr("手机版的存档在 Starling 自己的应用里，恢复存档请在手机版里操作。"));
        return;
    }
    const HorizonInstance instance =
        m_instances->instanceById(m_instances->activeInstanceId());
    if (instance.id.isEmpty())
        return;
    if (m_session->isGameRunning()) {
        NotificationManager::showInfo(this, tr("先退出游戏再恢复存档。"));
        return;
    }

    const QStringList worlds = HorizonMaintenance::worldNames(instance.id);
    if (worlds.isEmpty()) {
        NotificationManager::showInfo(this, tr("这个实例还没有存档。"));
        return;
    }

    bool ok = false;
    const QString world = AppInputDialog::getItem(this, tr("恢复存档"), tr("选择世界"),
                                                  worlds, 0, false, &ok);
    if (!ok || world.isEmpty())
        return;

    const QStringList backups = HorizonMaintenance::worldBackups(instance.id, world);
    if (backups.isEmpty()) {
        NotificationManager::showInfo(this, tr("「%1」还没有本地备份。").arg(world));
        return;
    }

    QStringList labels;
    for (const QString &path : backups) {
        const QFileInfo info(path);
        labels << tr("%1（%2）").arg(info.fileName(), HorizonPaths::humanSize(info.size()));
    }

    const QString chosen = AppInputDialog::getItem(this, tr("恢复存档"), tr("选择备份"),
                                                   labels, 0, false, &ok);
    if (!ok || chosen.isEmpty())
        return;
    const int index = labels.indexOf(chosen);
    if (index < 0)
        return;

    const AppMessageBox::StandardButton answer = AppMessageBox::question(
        this, tr("恢复存档"),
        tr("确定用这份备份覆盖「%1」的当前存档吗？\n当前存档会先被移到旁边作为临时副本，"
           "恢复成功后删除。").arg(world),
        AppMessageBox::Yes | AppMessageBox::No, AppMessageBox::No);
    if (answer != AppMessageBox::Yes)
        return;

    QString error;
    if (HorizonMaintenance::restoreWorld(instance.id, world, backups.at(index), &error)) {
        NotificationManager::showSuccess(this, tr("「%1」已恢复。").arg(world));
        appendLog(tr("存档已恢复：%1").arg(world));
        refreshWorldList();
    } else {
        NotificationManager::showError(this, error);
    }
}

void RustEditionPage::deleteActiveBackup()
{
    if (isAndroidMode()) {
        NotificationManager::showInfo(
            this, tr("手机版的存档在 Starling 自己的应用里，管理备份请在手机版里操作。"));
        return;
    }
    const HorizonInstance instance =
        m_instances->instanceById(m_instances->activeInstanceId());
    if (instance.id.isEmpty())
        return;

    const QStringList worlds = HorizonMaintenance::worldNames(instance.id);
    if (worlds.isEmpty()) {
        NotificationManager::showInfo(this, tr("这个实例还没有存档。"));
        return;
    }

    bool ok = false;
    const QString world = AppInputDialog::getItem(this, tr("管理备份"), tr("选择世界"),
                                                  worlds, 0, false, &ok);
    if (!ok || world.isEmpty())
        return;

    const QStringList backups = HorizonMaintenance::worldBackups(instance.id, world);
    if (backups.isEmpty()) {
        NotificationManager::showInfo(this, tr("「%1」还没有本地备份。").arg(world));
        return;
    }

    QStringList labels;
    for (const QString &path : backups) {
        const QFileInfo info(path);
        labels << tr("%1（%2）").arg(info.fileName(), HorizonPaths::humanSize(info.size()));
    }
    const QString chosen = AppInputDialog::getItem(this, tr("管理备份"), tr("选择要删除的备份"),
                                                   labels, 0, false, &ok);
    if (!ok || chosen.isEmpty())
        return;
    const int index = labels.indexOf(chosen);
    if (index < 0)
        return;

    if (AppMessageBox::question(this, tr("删除备份"), tr("确定删除这份备份吗？"),
                                AppMessageBox::Yes | AppMessageBox::No, AppMessageBox::No)
        != AppMessageBox::Yes) {
        return;
    }

    QString error;
    if (HorizonMaintenance::deleteBackup(backups.at(index), &error)) {
        NotificationManager::showSuccess(this, tr("备份已删除。"));
        refreshWorldList();
    } else {
        NotificationManager::showError(this, error);
    }
}

void RustEditionPage::installContent(int kind)
{
    if (isAndroidMode()) {
        NotificationManager::showInfo(
            this, tr("手机版的资源包、数据包与模组在 Starling 自己的应用里，请在手机版里安装。"));
        return;
    }
    const HorizonInstance instance =
        m_instances->instanceById(m_instances->activeInstanceId());
    if (instance.id.isEmpty())
        return;

    HorizonMaintenance::ContentKind contentKind = HorizonMaintenance::ContentKind::ResourcePack;
    QString title = tr("选择资源包");
    QString filter = tr("资源包 (*.zip)");
    if (kind == 1) {
        contentKind = HorizonMaintenance::ContentKind::DataPack;
        title = tr("选择数据包");
        filter = tr("数据包 (*.zip)");
    } else if (kind == 2) {
        contentKind = HorizonMaintenance::ContentKind::Mod;
        title = tr("选择 Rust 模组");
        filter = tr("模组 (*.zip *.jar);;所有文件 (*)");
    }

    const QString source = QFileDialog::getOpenFileName(this, title, QString(), filter);
    if (source.isEmpty())
        return;

    if (kind == 2) {
        const AppMessageBox::StandardButton answer = AppMessageBox::question(
            this, tr("Rust 模组"),
            tr("Rust 版只加载 Horizon 自己的模组，Java 版的 Fabric / Forge 模组放进去了也不会生效。\n"
               "仍然要把这个文件放进去吗？"),
            AppMessageBox::Yes | AppMessageBox::No, AppMessageBox::No);
        if (answer != AppMessageBox::Yes)
            return;
    }

    QString destPath;
    QString error;
    if (HorizonMaintenance::installContent(instance.id, contentKind, source, &destPath, &error)) {
        NotificationManager::showSuccess(
            this, tr("已放入：%1").arg(QFileInfo(destPath).fileName()));
        appendLog(tr("已安装内容：%1").arg(QDir::toNativeSeparators(destPath)));
    } else {
        NotificationManager::showError(this, error);
    }
}

void RustEditionPage::openContentFolder(int kind)
{
    if (isAndroidMode()) {
        NotificationManager::showInfo(
            this, tr("手机版的存档与内容目录在 Starling 的应用私有目录里，方块盒子打不开。"));
        return;
    }
    const HorizonInstance instance =
        m_instances->instanceById(m_instances->activeInstanceId());
    if (instance.id.isEmpty())
        return;

    QString dir;
    if (kind == 0)
        dir = HorizonPaths::resourcePacksDir(instance.id);
    else if (kind == 1)
        dir = HorizonPaths::datapacksDir(instance.id);
    else if (kind == 2)
        dir = HorizonPaths::modsDir(instance.id);
    else
        dir = HorizonPaths::instanceDir(instance.id);
    QDir().mkpath(dir);
    QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
}

void RustEditionPage::loadLogTail()
{
    if (!m_logView)
        return;
    if (isAndroidMode()) {
        if (m_logView->toPlainText().trimmed().isEmpty()) {
            m_logView->setPlainText(
                tr("这里会显示手机版的安装、更新与启动记录；手机版自己的游戏日志请在它里面查看。"));
        }
        return;
    }
    const QString id = m_instances->activeInstanceId();
    if (id.isEmpty()) {
        m_logView->setPlainText(tr("还没有选择实例。"));
        return;
    }
    const HorizonInstance instance = m_instances->instanceById(id);
    const QString text = HorizonHealth::latestLogTail(id, 600);
    if (text.trimmed().isEmpty()) {
        m_logView->setPlainText(
            tr("「%1」还没有日志，先启动一次游戏；启动过程中的输出也会实时显示在这里。")
                .arg(instance.name));
        return;
    }
    m_logView->setPlainText(
        tr("=== %1 · 最近 600 行 ===\n\n%2").arg(instance.name, text));
    m_logView->moveCursor(QTextCursor::End);
}

void RustEditionPage::showLogs()
{
    if (isAndroidMode()) {
        const QString text = m_logView ? m_logView->toPlainText().trimmed() : QString();
        if (text.isEmpty()) {
            NotificationManager::showInfo(
                this, tr("还没有记录；手机版自己的游戏日志请在它里面查看。"));
            return;
        }
        LaunchLogDialog dialog(this);
        dialog.setLogs(text.split(QLatin1Char('\n')));
        dialog.exec();
        return;
    }
    const HorizonInstance instance =
        m_instances->instanceById(m_instances->activeInstanceId());
    if (instance.id.isEmpty())
        return;

    const QString text = HorizonHealth::latestLogTail(instance.id, 600);
    if (text.trimmed().isEmpty()) {
        NotificationManager::showInfo(this, tr("这个实例还没有日志，先启动一次游戏。"));
        return;
    }

    LaunchLogDialog dialog(this);
    dialog.setLogs(text.split(QLatin1Char('\n')));
    dialog.exec();
}

void RustEditionPage::showCrashReports()
{
    if (isAndroidMode()) {
        NotificationManager::showInfo(
            this, tr("手机版的崩溃报告在 Starling 自己的应用里，方块盒子读不到；"
                     "遇到闪退请把手机版的日志或截图发给移植版作者。"));
        return;
    }
    const HorizonInstance instance =
        m_instances->instanceById(m_instances->activeInstanceId());
    if (instance.id.isEmpty())
        return;

    const QStringList reports = HorizonHealth::crashReportFiles(instance.id);
    if (reports.isEmpty()) {
        NotificationManager::showInfo(this, tr("这个实例还没有崩溃报告。"));
        return;
    }

    QStringList labels;
    for (const QString &path : reports) {
        const QFileInfo info(path);
        labels << tr("%1（%2）").arg(info.fileName(),
                                    info.lastModified().toString(QStringLiteral("yyyy-MM-dd HH:mm")));
    }

    bool ok = false;
    const QString chosen = AppInputDialog::getItem(this, tr("崩溃报告"), tr("选择一份查看"),
                                                   labels, 0, false, &ok);
    if (!ok || chosen.isEmpty())
        return;
    const int index = labels.indexOf(chosen);
    if (index < 0)
        return;

    QString text = HorizonHealth::crashReportText(instance.id, reports.at(index));
    const QString explanation = HorizonHealth::explainFailure(text);
    if (!explanation.isEmpty())
        text = tr("方块盒子的判断：%1\n\n").arg(explanation) + text;

    LaunchLogDialog dialog(this);
    dialog.setLogs(text.split(QLatin1Char('\n')));
    dialog.exec();
}

void RustEditionPage::copyDiagnostics()
{
    if (isAndroidMode()) {
        auto *port = HorizonAndroidAppService::instance();
        const HorizonAndroidApp::InstalledInfo info = port->installedInfo();
        const HorizonAndroidApp::ReleaseInfo release = port->latest();
        QStringList lines;
        lines << QStringLiteral("BlockBox Rust 版（安卓 / 内置引擎）诊断信息");
        lines << tr("Rust 版：%1")
                     .arg(info.installed
                              ? tr("已内置 %1（%2）")
                                    .arg(info.versionName.isEmpty() ? tr("版本号读不到")
                                                                    : info.versionName,
                                         info.packageId)
                              : tr("没有内置成功"));
        lines << tr("本机架构：%1").arg(HorizonAndroidApp::deviceAbi());
        lines << tr("内置引擎版本：%1").arg(release.valid ? release.tag : tr("未知"));
        if (!port->lastError().isEmpty())
            lines << tr("最近错误：%1").arg(port->lastError());
        lines << tr("内置 Rust 版的账号、存档与游戏日志在它自己的应用目录里，方块盒子读不到。");
        if (m_logView && !m_logView->toPlainText().trimmed().isEmpty())
            lines << QStringLiteral("--- BlockBox 记录 ---") << m_logView->toPlainText();
        QGuiApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
        NotificationManager::showSuccess(this, tr("诊断信息已复制，可以直接粘贴给开发者。"));
        appendLog(tr("诊断信息已复制到剪贴板。"));
        return;
    }
    const QString id = m_instances->activeInstanceId().isEmpty()
                           ? selectedInstanceId()
                           : m_instances->activeInstanceId();
    if (id.isEmpty()) {
        NotificationManager::showInfo(this, tr("先选一个实例再复制诊断信息。"));
        return;
    }

    QGuiApplication::clipboard()->setText(HorizonHealth::diagnostics(id));
    NotificationManager::showSuccess(this, tr("诊断信息已复制，可以直接粘贴给开发者。"));
    appendLog(tr("诊断信息已复制到剪贴板。"));
}

void RustEditionPage::installSelectedBuild()
{
    if (isAndroidMode()) {
        NotificationManager::showInfo(
            this, tr("手机版的版本由 Starling 自己下载和准备；要安装手机版请点上面的「安装」。"));
        return;
    }
    const QString tag = selectedBuildTag();
    if (tag.isEmpty())
        return;
    if (!m_catalog->isFetched()) {
        NotificationManager::showInfo(this, tr("正在读取官方版本清单，稍等一下再点。"));
        m_catalog->fetch(true);
        return;
    }
    NotificationManager::showInfo(this, tr("开始下载 Rust 版 %1 …").arg(tag));
    appendLog(tr("开始下载 %1").arg(tag));
    m_installer->install(tag);
}

void RustEditionPage::removeSelectedBuild()
{
    if (isAndroidMode()) {
        NotificationManager::showInfo(
            this, tr("手机版的版本由 Starling 自己管理，方块盒子这边不能删除。"));
        return;
    }
    const QString tag = selectedBuildTag();
    if (tag.isEmpty())
        return;

    const AppMessageBox::StandardButton answer = AppMessageBox::question(
        this, tr("删除 Rust 版版本"),
        tr("确定删除版本 %1 吗？\n只删游戏本体，各实例的存档与设置不动。").arg(tag),
        AppMessageBox::Yes | AppMessageBox::No, AppMessageBox::No);
    if (answer != AppMessageBox::Yes)
        return;

    if (m_installer->removeBuild(tag)) {
        NotificationManager::showSuccess(this, tr("已删除版本 %1").arg(tag));
        appendLog(tr("已删除版本 %1").arg(tag));
        refreshBuildCombo();
    } else {
        NotificationManager::showError(this, tr("删除失败，可能正被占用。"));
    }
}

void RustEditionPage::pickMinecraftDir()
{
    if (isAndroidMode()) {
        NotificationManager::showInfo(
            this, tr("手机版的 26.3 资源由 Starling 自己下载，不需要选游戏文件夹。"));
        return;
    }
    QString startDir = savedMinecraftDir();
    if (startDir.isEmpty() || !QFileInfo(startDir).isDir())
        startDir = Platform::getMinecraftDirectory();

    const QString dir = QFileDialog::getExistingDirectory(
        this, tr("选择包含 26.3 的游戏文件夹"), startDir);
    if (dir.isEmpty())
        return;

    if (!looksLikeMinecraftDir(dir)) {
        AppMessageBox::warning(
            this, tr("这个文件夹不是游戏目录"),
            tr("没有在里面找到 versions 里的游戏 jar。\n\n"
               "要选的是启动器里的「游戏目录」（里面能看到 versions、assets 文件夹），"
               "不是 .minecraft/versions/26.3 这一层。"));
        return;
    }

    SettingsManager::instance()->setProperty(kMinecraftDirKey, dir);
    const QString instanceId = m_instances->activeInstanceId();
    if (!instanceId.isEmpty())
        m_instances->setInstanceMinecraftDir(instanceId, dir);
    m_minecraftDirLabel->setText(QDir::toNativeSeparators(dir));
    appendLog(tr("已选择 26.3 文件夹：%1").arg(dir));
}

void RustEditionPage::prepareSelectedBuild()
{
    if (isAndroidMode()) {
        NotificationManager::showInfo(
            this, tr("手机版的 26.3 资源由 Starling 自己下载和准备，方块盒子这边不用再点一次。"));
        return;
    }
    const QString tag = selectedBuildTag();
    if (tag.isEmpty())
        return;

    QString dir = savedMinecraftDir();
    const QString instanceId = m_instances->activeInstanceId();
    if (dir.isEmpty() && !instanceId.isEmpty())
        dir = m_instances->instanceById(instanceId).minecraftDir;
    if (dir.isEmpty() || !looksLikeMinecraftDir(dir)) {
        pickMinecraftDir();
        dir = savedMinecraftDir();
        if (dir.isEmpty())
            return;
    }

    appendLog(tr("开始准备 %1 的资源（第一次会比较久）…").arg(tag));
    m_session->startPrepare(tag, dir);
    updateActionState();
}

// ───────────────────── 安装新实例（流水线） ─────────────────────

QString RustEditionPage::defaultInstanceName() const
{
    const int count = m_instances ? m_instances->instances().size() : 0;
    return tr("Rust 版实例 %1").arg(count + 1);
}

QString RustEditionPage::detectedMinecraftDir() const
{
    const QString saved = savedMinecraftDir();
    if (!saved.isEmpty() && HorizonInstallFlow::hasGameFiles(saved, HorizonPaths::gameVersion()))
        return saved;

    // 设置里没选过（或选的那份已经不在了）：认一下本机常见的游戏目录
    QStringList candidates;
    candidates << Platform::getMinecraftDirectory();
    const QString appData = qEnvironmentVariable("APPDATA");
    if (!appData.isEmpty())
        candidates << appData + QStringLiteral("/.minecraft");

    for (const QString &dir : candidates) {
        if (HorizonInstallFlow::hasGameFiles(dir, HorizonPaths::gameVersion()))
            return dir;
    }
    return saved;
}

void RustEditionPage::refreshGameVersionCombo()
{
    if (!m_mcVersionCombo)
        return;

    const QString previous = m_mcVersionCombo->currentData().toString();
    m_mcVersionCombo->blockSignals(true);
    m_mcVersionCombo->clear();
    // Horizon 目前只对应原版 26.3；官方放开更多版本后这里会自己变长
    const QString version = HorizonPaths::gameVersion().isEmpty()
                                ? QStringLiteral("26.3")
                                : HorizonPaths::gameVersion();
    m_mcVersionCombo->addItem(version, version);
    if (!previous.isEmpty()) {
        const int index = m_mcVersionCombo->findData(previous);
        if (index >= 0)
            m_mcVersionCombo->setCurrentIndex(index);
    }
    m_mcVersionCombo->blockSignals(false);
}

void RustEditionPage::refreshFlowUi()
{
    // 安卓端的安装进度由 refreshAndroidUi 按 Starling 的下载 / 安装状态画
    if (isAndroidMode())
        return;
    if (!m_installFlowBtn)
        return;

    const bool running = m_flow && m_flow->isRunning();
    const bool supported = isSupportedOnThisPlatform();
    const bool hasBuild = m_buildCombo && !m_buildCombo->currentData().toString().isEmpty();

    m_installFlowBtn->setText(running ? tr("安装中…") : tr("安装"));
    m_installFlowBtn->setEnabled(!running && supported && hasBuild);
    if (m_instanceNameEdit)
        m_instanceNameEdit->setEnabled(!running);
    if (m_buildCombo)
        m_buildCombo->setEnabled(!running && supported);
    if (m_mcVersionCombo)
        m_mcVersionCombo->setEnabled(!running && supported);
    if (m_pickMinecraftBtn)
        m_pickMinecraftBtn->setEnabled(!running && supported);

    if (m_flowProgressBar) {
        const int percent = m_flow ? m_flow->progressPercent() : 0;
        m_flowProgressBar->setValue(percent);
        m_flowProgressBar->setVisible(running || percent > 0);
    }

    // 步骤条：已完成的画绿、正在做的画主色、还没到的画灰
    const int completed = m_flow ? m_flow->completedSteps() : 0;
    int current = -1;
    if (running) {
        const int step = static_cast<int>(m_flow->step());
        if (step > 0)
            current = qBound(0, step - 1, m_flowStepLabels.size() - 1);
    }

    const QColor primary = ThemeManager::instance()->currentThemeColor();
    for (int i = 0; i < m_flowStepLabels.size(); ++i) {
        QLabel *pill = m_flowStepLabels.at(i);
        const QString name = pill->property("stepName").toString();
        QString prefix = QStringLiteral("○ ");
        QColor tone(QStringLiteral("#64748B"));
        QColor textLight(QStringLiteral("#475569"));
        QColor textDark(QStringLiteral("#CBD5E1"));

        if (i < completed) {
            tone = QColor(QStringLiteral("#10B981"));
            textLight = QColor(QStringLiteral("#047857"));
            textDark = QColor(QStringLiteral("#6EE7B7"));
            prefix = QStringLiteral("✓ ");
        } else if (i == current) {
            tone = primary;
            textLight = primary.darker(130);
            textDark = primary.lighter(170);
            prefix = QStringLiteral("● ");
        }

        pill->setText(prefix + name);
        pill->setStyleSheet(badgeStyle(tone, textLight, textDark, 26));
    }
}

void RustEditionPage::startInstallFlow()
{
    if (isAndroidMode()) {
        startAndroidInstall();
        return;
    }
    if (!m_flow)
        return;
    if (m_flow->isRunning()) {
        NotificationManager::showInfo(this, tr("正在安装，等这次结束再试。"));
        return;
    }
    if (!isSupportedOnThisPlatform()) {
        NotificationManager::showInfo(
            this, tr("当前设备不支持 Rust 版，没法安装。"));
        return;
    }

    const QString name = m_instanceNameEdit ? m_instanceNameEdit->text().trimmed() : QString();
    if (name.isEmpty()) {
        NotificationManager::showInfo(this, tr("先给实例起个名字。"));
        if (m_instanceNameEdit)
            m_instanceNameEdit->setFocus();
        return;
    }

    const QString tag = selectedBuildTag();
    if (tag.isEmpty()) {
        NotificationManager::showInfo(this, tr("正在读取版本清单，稍等一下再点。"));
        m_catalog->fetch(true);
        return;
    }

    const QString gameVersion = m_mcVersionCombo
                                    ? m_mcVersionCombo->currentData().toString()
                                    : HorizonPaths::gameVersion();

    HorizonInstallFlow::Options options;
    options.instanceName = name;
    options.tag = tag;
    options.minecraftVersion = gameVersion;
    options.minecraftDir = detectedMinecraftDir();
    if (options.minecraftDir.isEmpty()) {
        const HorizonInstance active =
            m_instances->instanceById(m_instances->activeInstanceId());
        options.minecraftDir = active.minecraftDir;
    }

    // 一条任务：任务栏 / 任务列表 / 任务详情页都能看到这次安装，也能从这里取消
    DownloadTaskManager *tasks = DownloadTaskManager::instance();
    const QString taskId = tasks->addTaskWithType(name, HorizonPaths::dataRoot(), gameVersion,
                                                 QStringList{tag}, TaskType::RustInstall);
    m_installTaskId = taskId;
    tasks->updateTaskStep(taskId, tr("准备安装 Rust 版 %1").arg(tag));
    tasks->updateTaskStatus(taskId, DownloadTaskStatus::Downloading, tr("正在安装"));
    tasks->bindTaskController(taskId, this, [this](TaskControlAction action) {
        if (action == TaskControlAction::Cancel) {
            cancelInstallFlow();
            return true;
        }
        // 这条流水线不支持暂停：跟用户说清楚，别让人以为按了没反应
        NotificationManager::showInfo(this, tr("Rust 版安装不能暂停，可以取消后重来。"));
        return true;
    });

    if (m_flowStatus)
        m_flowStatus->setText(tr("正在准备安装…"));
    if (m_flowDetail) {
        m_flowDetail->clear();
        m_flowDetail->hide();
    }
    if (m_flowProgressBar)
        m_flowProgressBar->setValue(0);

    appendLog(tr("开始安装 Rust 版：「%1」，版本 %2，我的世界 %3。").arg(name, tag, gameVersion));
    refreshFlowUi();
    m_flow->start(options);
}

void RustEditionPage::cancelInstallFlow()
{
    if (!m_flow || !m_flow->isRunning())
        return;
    m_flow->cancel();
}

void RustEditionPage::onFlowStepChanged(int step)
{
    Q_UNUSED(step)
    refreshFlowUi();
}

void RustEditionPage::onFlowProgress(int percent, const QString &stage, const QString &detail)
{
    if (m_flowProgressBar) {
        m_flowProgressBar->setVisible(true);
        m_flowProgressBar->setValue(percent);
    }
    if (m_flowStatus)
        m_flowStatus->setText(stage);
    if (m_flowDetail) {
        m_flowDetail->setText(detail);
        m_flowDetail->setVisible(!detail.isEmpty());
    }

    if (!m_installTaskId.isEmpty()) {
        DownloadTaskManager *tasks = DownloadTaskManager::instance();
        tasks->updateTaskProgressPercent(m_installTaskId, percent);
        tasks->updateTaskStep(m_installTaskId,
                              detail.isEmpty() ? stage : tr("%1 · %2").arg(stage, detail));
    }

    refreshFlowUi();
}

void RustEditionPage::onFlowFinished(bool ok, const QString &message, const QString &instanceId)
{
    const QString taskId = m_installTaskId;
    m_installTaskId.clear();

    DownloadTaskManager *tasks = DownloadTaskManager::instance();
    if (!taskId.isEmpty()) {
        tasks->unbindTaskController(taskId);
        if (ok) {
            tasks->updateTaskProgressPercent(taskId, 100);
            tasks->updateTaskStatus(taskId, DownloadTaskStatus::Completed, message);
        } else {
            tasks->updateTaskStatus(taskId,
                                    m_flow && m_flow->wasCancelled()
                                        ? DownloadTaskStatus::Cancelled
                                        : DownloadTaskStatus::Failed,
                                    message);
        }
    }

    if (m_flowProgressBar && ok)
        m_flowProgressBar->setValue(100);
    if (m_flowStatus)
        m_flowStatus->setText(message);
    if (m_flowDetail) {
        m_flowDetail->clear();
        m_flowDetail->hide();
    }

    if (ok) {
        NotificationManager::showSuccess(this, message);
        appendLog(message);
        if (!instanceId.isEmpty()) {
            SettingsManager::instance()->setProperty(kLastInstanceKey, instanceId);
            m_instances->setActiveInstanceId(instanceId);
        }
        // 新实例一建好就把名字框换成下一个默认名，接着装下一个不用手动改
        if (m_instanceNameEdit)
            m_instanceNameEdit->setText(defaultInstanceName());
        refreshBuildCombo();
        refreshInstanceCombo();
        refreshActiveInstance();
        emit instanceChanged(m_instances->activeInstanceId());
    } else {
        appendLog(message);
    }

    refreshRuntimeUi();
    updateActionState();
    refreshFlowUi();
}

void RustEditionPage::createInstance()
{
    if (isAndroidMode()) {
        quint32 newId = 0;
        QString error;
        if (!HorizonAndroidApp::createProfile(&newId, &error)) {
            NotificationManager::showError(this, error);
            return;
        }
        NotificationManager::showSuccess(
            this, tr("已创建配置 Profile %1").arg(newId + 1));
        appendLog(tr("已创建 Rust 版配置 Profile %1").arg(newId + 1));
        emit instanceChanged(QString::number(newId));
        refreshAndroidUi();
        return;
    }
    const QStringList installed = HorizonPaths::installedTags();
    if (installed.isEmpty()) {
        NotificationManager::showInfo(this, tr("先安装一个 Rust 版版本，再新建实例。"));
        return;
    }

    QString tag = selectedBuildTag();
    if (tag.isEmpty() || !HorizonPaths::isTagInstalled(tag))
        tag = installed.first();

    bool ok = false;
    const QString name = AppInputDialog::getText(
        this, tr("新建 Rust 版实例"), tr("实例名称"),
        QLineEdit::Normal, tr("Rust 版实例 %1").arg(m_instances->instances().size() + 1), &ok);
    if (!ok || name.trimmed().isEmpty())
        return;

    const HorizonInstance instance = m_instances->createInstance(name, tag);
    SettingsManager::instance()->setProperty(kLastInstanceKey, instance.id);
    m_instances->setActiveInstanceId(instance.id);
    NotificationManager::showSuccess(this, tr("已创建实例：%1").arg(instance.name));
    appendLog(tr("已创建实例 %1（版本 %2）").arg(instance.name, tag));
    refreshInstanceCombo();
    refreshActiveInstance();
    emit instanceChanged(instance.id);
}

void RustEditionPage::renameInstance()
{
    if (isAndroidMode()) {
        NotificationManager::showInfo(
            this, tr("Rust 版配置没有单独的名字，统一按 Profile 编号区分。"));
        return;
    }
    const QString id = selectedInstanceId();
    if (id.isEmpty())
        return;

    const HorizonInstance instance = m_instances->instanceById(id);
    bool ok = false;
    const QString name = AppInputDialog::getText(
        this, tr("重命名实例"), tr("实例名称"), QLineEdit::Normal, instance.name, &ok);
    if (!ok || name.trimmed().isEmpty())
        return;

    m_instances->renameInstance(id, name);
    refreshInstanceCombo();
}

void RustEditionPage::deleteInstance()
{
    if (isAndroidMode()) {
        const quint32 profile = HorizonAndroidApp::activeProfileId();
        if (profile == 0) {
            NotificationManager::showInfo(this, tr("默认配置不能删除。"));
            return;
        }
        const AppMessageBox::StandardButton answer = AppMessageBox::question(
            this, tr("删除配置"),
            tr("确定删除 Profile %1 吗？\n这个配置的存档、模组和资源包会一起删掉，不能恢复。")
                .arg(QString::number(profile + 1)),
            AppMessageBox::Yes | AppMessageBox::No, AppMessageBox::No);
        if (answer != AppMessageBox::Yes)
            return;

        QString error;
        if (!HorizonAndroidApp::deleteProfile(profile, &error)) {
            NotificationManager::showError(this, error);
            return;
        }
        NotificationManager::showSuccess(
            this, tr("已删除配置 Profile %1").arg(profile + 1));
        appendLog(tr("已删除 Rust 版配置 Profile %1").arg(profile + 1));
        emit instanceChanged(QStringLiteral("0"));
        refreshAndroidUi();
        return;
    }
    const QString id = selectedInstanceId();
    if (id.isEmpty())
        return;

    const HorizonInstance instance = m_instances->instanceById(id);
    const AppMessageBox::StandardButton answer = AppMessageBox::question(
        this, tr("删除实例"),
        tr("确定删除实例「%1」吗？\n存档、设置与日志会一起删掉，不能恢复。").arg(instance.name),
        AppMessageBox::Yes | AppMessageBox::No, AppMessageBox::No);
    if (answer != AppMessageBox::Yes)
        return;

    if (m_instances->removeInstance(id)) {
        NotificationManager::showSuccess(this, tr("已删除实例「%1」").arg(instance.name));
        refreshInstanceCombo();
    } else {
        NotificationManager::showError(this, tr("删除失败，可能正被游戏占用。"));
    }
}

void RustEditionPage::openInstanceFolder()
{
    if (isAndroidMode()) {
        const quint32 profile = HorizonAndroidApp::activeProfileId();
        const QString dir = HorizonAndroidApp::profileDir(profile);
        if (dir.isEmpty()) {
            NotificationManager::showError(this, tr("找不到当前配置的目录。"));
            return;
        }
        QDir().mkpath(dir);
        if (!QDesktopServices::openUrl(QUrl::fromLocalFile(dir))) {
            NotificationManager::showInfo(
                this, tr("请在文件管理器里打开：%1").arg(QDir::toNativeSeparators(dir)));
        }
        return;
    }
    const QString id = selectedInstanceId();
    if (id.isEmpty())
        return;
    QDesktopServices::openUrl(QUrl::fromLocalFile(HorizonPaths::instanceDir(id)));
}

void RustEditionPage::sendActiveShortcut()
{
    // 手机端没有方块盒子托管的实例：固定的是「打开手机版 Rust 版」的入口
    if (isAndroidMode()) {
        const QString title = tr("Rust 版");
        QString message;
        if (!QuickLaunchManager::createRustMobileShortcut(title, rustBadgePixmap(), &message)) {
            AppMessageBox::warning(this, tr("发送失败"), message);
            return;
        }
        AppMessageBox::information(
            this, tr("已发送到桌面"),
            tr("请在系统弹窗中点「添加」，手机桌面就会出现「%1」，点它直接打开手机版 Rust 版。")
                .arg(title));
        return;
    }

    QString id = activeInstanceId();
    if (id.isEmpty())
        id = m_instances->activeInstanceId();
    const HorizonInstance instance = m_instances->instanceById(id);
    if (instance.id.isEmpty()) {
        NotificationManager::showInfo(this, tr("先选一个 Rust 版实例再发送快捷方式。"));
        return;
    }

    QPixmap icon;
    if (!instance.iconPath.isEmpty() && QFile::exists(instance.iconPath))
        icon.load(instance.iconPath);
    if (icon.isNull())
        icon = rustBadgePixmap();

    QString message;
    if (!QuickLaunchManager::createRustInstanceShortcut(
            instance.id, instance.name, HorizonPaths::instanceDir(instance.id), icon, &message)) {
        AppMessageBox::warning(this, tr("发送失败"), message);
        return;
    }
    AppMessageBox::information(
        this, tr("已发送到桌面"),
        tr("桌面已生成「%1」快捷启动文件，双击它就会启动这个 Rust 版实例。")
            .arg(instance.name));
}

void RustEditionPage::switchInstanceTag()
{
    if (isAndroidMode()) {
        NotificationManager::showInfo(
            this, tr("Rust 版的版本由内置引擎决定；配置只隔离存档、模组和资源包。"));
        return;
    }
    const QString id = selectedInstanceId();
    const QString tag = selectedBuildTag();
    if (id.isEmpty() || tag.isEmpty() || !HorizonPaths::isTagInstalled(tag))
        return;

    m_instances->setInstanceTag(id, tag);
    NotificationManager::showSuccess(this, tr("实例已改用版本 %1").arg(tag));
    appendLog(tr("实例已改用版本 %1").arg(tag));
    refreshInstanceCombo();
}

void RustEditionPage::startSignIn()
{
    if (isAndroidMode()) {
        NotificationManager::showInfo(
            this, tr("手机版的微软登录在 Starling 里完成：打开手机版后到 Accounts 里登录即可。"));
        return;
    }
    if (m_session->isSigningIn()) {
        m_session->cancelSignIn();
        return;
    }

    if (!m_runtime->isReady()) {
        NotificationManager::showInfo(this, tr("先装好运行时再登录。"));
        return;
    }

    m_signInCode->setText(tr("正在向微软申请设备码…"));
    m_signInCode->show();
    m_session->startSignIn();
    updateActionState();
}

void RustEditionPage::openSignInPage()
{
    if (isAndroidMode()) {
        NotificationManager::showInfo(
            this, tr("手机版的微软登录在 Starling 里完成：打开手机版后到 Accounts 里登录即可。"));
        return;
    }
    const QString url = m_session->signInUrl().isEmpty()
                            ? QStringLiteral("https://www.microsoft.com/link")
                            : m_session->signInUrl();
    if (m_session->signInCode().isEmpty()) {
        QDesktopServices::openUrl(QUrl(url));
        return;
    }
    openSignInWindow(url, m_session->signInCode());
    if (m_loginWindow)
        m_loginWindow->raise();
}

void RustEditionPage::launchGame()
{
    launchActiveInstance();
}
