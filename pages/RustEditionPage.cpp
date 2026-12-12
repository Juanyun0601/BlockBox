/**
 * @file   RustEditionPage.cpp
 * @brief  Rust 版（Horizon）页面实现
 * @author BlockBox Team
 * @date   2026-12-05
 */
#include "RustEditionPage.h"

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
#include "pages/settings/RustInstanceSettingsPage.h"
#include "platform.h"
#include "utils/DownloadTaskManager.h"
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
    connect(m_catalog, &HorizonCatalog::fetchFailed, this, [this](const QString &message) {
        m_buildStatus->setText(message);
        updateActionState();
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

    // 安卓端：Rust 版跑的是社区移植版（Starling），状态与下载进度单独一条线
    if (isAndroidMode()) {
        auto *port = HorizonAndroidAppService::instance();
        connect(port, &HorizonAndroidAppService::stateChanged, this,
                &RustEditionPage::refreshAndroidUi);
        connect(port, &HorizonAndroidAppService::releaseFailed, this,
                [this](const QString &message) {
                    if (m_androidHint) {
                        m_androidHint->setText(message);
                        m_androidHint->show();
                    }
                    appendLog(message);
                    refreshAndroidUi();
                });
        connect(port, &HorizonAndroidAppService::downloadProgress, this,
                [this](qint64 received, qint64 total) {
                    if (!m_androidProgress)
                        return;
                    m_androidProgress->setVisible(true);
                    if (total > 0) {
                        m_androidProgress->setRange(0, 100);
                        m_androidProgress->setValue(
                            static_cast<int>(received * 100 / total));
                        if (m_androidProgressLabel) {
                            m_androidProgressLabel->setText(
                                tr("正在下载安装包：%1 / %2")
                                    .arg(HorizonPaths::humanSize(received),
                                         HorizonPaths::humanSize(total)));
                        }
                    } else {
                        m_androidProgress->setRange(0, 0);
                        if (m_androidProgressLabel) {
                            m_androidProgressLabel->setText(
                                tr("正在下载安装包：%1")
                                    .arg(HorizonPaths::humanSize(received)));
                        }
                    }
                });
        connect(port, &HorizonAndroidAppService::installFinished, this,
                [this](bool ok, const QString &message) {
                    if (m_androidProgress)
                        m_androidProgress->setVisible(false);
                    if (m_androidProgressLabel)
                        m_androidProgressLabel->setVisible(false);
                    if (ok)
                        NotificationManager::showSuccess(this, message);
                    else
                        NotificationManager::showError(this, message);
                    if (m_androidHint) {
                        m_androidHint->setText(message);
                        m_androidHint->setVisible(!ok);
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
    if (isAndroidMode()) {
        buildAndroidOverviewSection();
        return;
    }

    QWidget *page = m_sectionStack->widget(static_cast<int>(Section::Overview));
    QVBoxLayout *layout = createSectionContent(
        tr("Rust 版"),
        tr("Rust 版是社区用 Rust 重写的《我的世界》（Horizon），内容对应 Java 版 26.3。"
           "首页已经和 Java 版一致；装版本走「资源 → 安装新实例」，登录在顶栏账户卡，"
           "日志与存档在「实例管理」的实例卡片里，这一页是控制台总览。"),
        page);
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
        tr("选好实例、启动前体检，然后直接进游戏；实例的版本、资源与存档都在独立页面里管理。"),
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
            showSection(section);
            emit sectionChanged(static_cast<int>(section));
        });
        quickRow->addWidget(btn);
    };
    addQuick(tr("安装新实例"), Section::Builds);
    addQuick(tr("账号与登录"), Section::Account);
    addQuick(tr("日志与诊断"), Section::Logs);
    addQuick(tr("存档与内容"), Section::Content);
    addQuick(tr("实例设置"), Section::Settings);

    QPushButton *instancesBtn = makeButton(quickCard, tr("实例管理"), false);
    connect(instancesBtn, &QPushButton::clicked, this, [this]() { emit instanceListRequested(); });
    quickRow->addWidget(instancesBtn);
    quickRow->addStretch();
    quickLayout->addLayout(quickRow);
    layout->addWidget(quickCard);

    // ── 实例快速切换与启动 ──
    QWidget *instanceCard = createCard(
        tr("实例与启动"),
        tr("每个实例一套存档与设置，版本本体共享，不会重复占几个 G。"),
        content);
    auto *instanceLayout = static_cast<QVBoxLayout *>(instanceCard->layout());

    QHBoxLayout *instanceRow = new QHBoxLayout();
    instanceRow->setContentsMargins(0, 0, 0, 0);
    instanceRow->setSpacing(10);

    m_instanceCombo = new QComboBox(instanceCard);
    m_instanceCombo->setMinimumWidth(240);
    instanceRow->addWidget(m_instanceCombo, 1);
    connect(m_instanceCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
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
        QDesktopServices::openUrl(QUrl(QStringLiteral("https://playhorizon.dev/")));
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
    if (isAndroidMode()) {
        buildAndroidBuildsSection();
        return;
    }

    QWidget *page = m_sectionStack->widget(static_cast<int>(Section::Builds));
    QVBoxLayout *layout = createSectionContent(
        tr("安装新实例"),
        tr("给新实例起个名字、选好版本，点「安装」就行：方块盒子会依次装好官方运行时、"
           "游戏版本，把 26.3 的资源准备到位，最后自动建好实例。"
           "已经装好的步骤会自动跳过，装到一半中断了也能接着装。"),
        page);
    QWidget *content = layout->parentWidget();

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
        tr("官方启动器只当无窗口运行时用：方块盒子从官方镜像下载、校验后放进自己的数据目录，"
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
        if (!isSupportedOnThisPlatform())
            return;
        NotificationManager::showInfo(this, tr("开始准备 Rust 版运行时…"));
        m_runtime->installLatest();
    });
    runtimeButtons->addWidget(m_runtimeAction);

    m_runtimeFolder = makeButton(runtimeCard, tr("打开运行时目录"), false);
    connect(m_runtimeFolder, &QPushButton::clicked, this, [this]() {
        QDir().mkpath(HorizonPaths::runtimeRoot());
        QDesktopServices::openUrl(QUrl::fromLocalFile(HorizonPaths::runtimeRoot()));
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
        tr("装好的版本由所有实例共用。想单独重装某个版本、或者重新准备一次资源，"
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
    layout->addStretch();

    refreshFlowUi();
}

void RustEditionPage::buildAccountSection()
{
    if (isAndroidMode()) {
        buildAndroidNotice(
            Section::Account, tr("账号与登录"),
            tr("手机上的 Rust 版是独立的 App，账号在它自己里面登录。"),
            tr("在手机版的 <b>Accounts</b> 里用微软账号登录（会打开浏览器输入验证码），"
               "登录状态由它自己加密保存在 App 私有目录里，方块盒子既读不到也没法帮你登录。<br><br>"
               "需要的是<b>拥有 Java 版的正版微软账号</b>：只有正版账号才能进线上服务器。"
               "离线名字可以在同一个界面里改。<br><br>"
               "国际网络访问不畅时，登录这一步可能需要网络代理，方块盒子这一侧无法代为处理。"));
        return;
    }

    QWidget *page = m_sectionStack->widget(static_cast<int>(Section::Account));
    QVBoxLayout *layout = createSectionContent(
        tr("账号与登录"),
        tr("用微软正版玩时，Horizon 启动前要用正版账号做一次校验；"
           "用离线 / 第三方角色玩则不需要登录，直接启动就行。"),
        page);
    QWidget *content = layout->parentWidget();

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
        tr("说明：这里的登录是 Horizon 官方启动器的微软设备码登录，和方块盒子论坛账号无关；"
           "换账号时点「重新登录」即可。<br>"
           "「账户管理 > 角色」里加好的离线 / 第三方账户也能直接用来玩 Rust 版："
           "这两个身份不需要微软登录，单人游戏和离线模式服务器都能进；"
           "要进需要正版验证的线上服务器，才必须切到微软正版账户并在这里登录。"), content);
    note->setObjectName(QStringLiteral("editionInfoText"));
    note->setWordWrap(true);
    layout->addWidget(note);
    layout->addStretch();
}

void RustEditionPage::buildLogsSection()
{
    if (isAndroidMode()) {
        buildAndroidNotice(
            Section::Logs, tr("日志与诊断"),
            tr("手机版的日志在它自己的 App 私有目录里，方块盒子读不到。"),
            tr("想让开发者看日志时，在手机版里打开 <b>设置</b> 相关入口导出日志或截图，"
               "直接发到 <a href=\"https://github.com/starling-client/starling/issues\">"
               "移植版的仓库</a>最有效。<br><br>"
               "遇到黑屏、闪退、进不去世界这类问题，先试这三步：<br>"
               "① 在手机版里把渲染模式换成 <b>Vulkan / compatibility</b>（部分机型驱动兼容性差）；<br>"
               "② 把分辨率缩放调到 75% 左右、视距降到 8 区块；<br>"
               "③ 确认手机的 Vulkan 驱动可用（太老的机型跑不起来）。"));
        return;
    }

    QWidget *page = m_sectionStack->widget(static_cast<int>(Section::Logs));
    QVBoxLayout *layout = createSectionContent(
        tr("日志与诊断"),
        tr("游戏输出、崩溃报告和启动前体检的结果都在这里；遇到问题先点「复制诊断信息」，"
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
    if (isAndroidMode()) {
        buildAndroidNotice(
            Section::Content, tr("存档与内容"),
            tr("存档、材质包、模组都在手机版自己的私有目录里，方块盒子不代管。"),
            tr("安卓系统不允许一个应用读另一个应用的私有数据，所以这里的备份、恢复、"
               "模组安装对手机版都不适用：这些操作请在手机版里做"
               "（存档在 <b>Saves</b>，材质包在 <b>Packs</b>，模组在 <b>Mods</b>）。<br><br>"
               "世界格式和 Java 版 26.3 一致，理论上可以互相拷贝；但目前移植版还没做"
               "存档导入导出，需要的话先等作者补上这个功能。<br><br>"
               "另外注意：卸载手机版或清掉它的应用数据，存档也会一起没，重要的世界记得先备份。"));
        return;
    }

    QWidget *page = m_sectionStack->widget(static_cast<int>(Section::Content));
    QVBoxLayout *layout = createSectionContent(
        tr("存档与内容"),
        tr("Rust 版的世界就是原版格式，存档可以直接备份/恢复；资源包、数据包按原版结构放，"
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
    if (isAndroidMode()) {
        buildAndroidNotice(
            Section::Settings, tr("实例设置"),
            tr("手机版的实例、按键与渲染设置都在它自己的 App 里。"),
            tr("安卓端没有方块盒子管理的 Rust 实例：实例、触摸方案、渲染模式、视距、"
               "自动进服地址都在手机版的 <b>Settings</b> / <b>Options</b> 里设置。<br><br>"
               "方块盒子这边只负责：装好、启动、提示更新。"));
        return;
    }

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
}

// ─────────────────── 安卓端：社区移植版（Starling） ───────────────────

void RustEditionPage::buildAndroidOverviewSection()
{
    QWidget *page = m_sectionStack->widget(static_cast<int>(Section::Overview));
    QVBoxLayout *layout = createSectionContent(
        tr("Rust 版（安卓）"),
        tr("手机上跑的 Rust 版是社区移植的 Starling（原名 Horizon Android）：它把 Horizon 编成了一个独立 App，"
           "自带启动器、触摸操作与资源下载，不需要电脑准备资源，也不需要 Java。"
           "方块盒子这边负责帮你装好、一键启动并提示更新。"),
        page);
    QWidget *content = layout->parentWidget();

    // ① 安装状态与操作
    QWidget *stateCard = createCard(
        tr("手机版安装状态"),
        tr("没有装的话，这里按本机 CPU 架构下载对应的安装包，然后交给系统安装器。"),
        content);
    auto *stateLayout = static_cast<QVBoxLayout *>(stateCard->layout());

    QHBoxLayout *stateTitleRow = new QHBoxLayout();
    stateTitleRow->setContentsMargins(0, 0, 0, 0);
    stateTitleRow->setSpacing(8);
    m_androidState = new QLabel(tr("检测中…"), stateCard);
    m_androidState->setObjectName(QStringLiteral("editionBadgeRuntime"));
    stateTitleRow->addWidget(m_androidState);
    stateTitleRow->addStretch();
    stateLayout->addLayout(stateTitleRow);

    m_androidVersion = new QLabel(stateCard);
    m_androidVersion->setObjectName(QStringLiteral("editionInfoText"));
    m_androidVersion->setWordWrap(true);
    stateLayout->addWidget(m_androidVersion);

    m_androidLatest = new QLabel(stateCard);
    m_androidLatest->setObjectName(QStringLiteral("editionInfoText"));
    m_androidLatest->setWordWrap(true);
    stateLayout->addWidget(m_androidLatest);

    m_androidProgress = new QProgressBar(stateCard);
    m_androidProgress->setTextVisible(false);
    m_androidProgress->setFixedHeight(6);
    m_androidProgress->hide();
    stateLayout->addWidget(m_androidProgress);

    m_androidProgressLabel = new QLabel(stateCard);
    m_androidProgressLabel->setObjectName(QStringLiteral("editionInfoText"));
    m_androidProgressLabel->setWordWrap(true);
    m_androidProgressLabel->hide();
    stateLayout->addWidget(m_androidProgressLabel);

    m_androidHint = new QLabel(stateCard);
    m_androidHint->setObjectName(QStringLiteral("editionPlatformHint"));
    m_androidHint->setWordWrap(true);
    m_androidHint->hide();
    stateLayout->addWidget(m_androidHint);

    QHBoxLayout *stateButtons = new QHBoxLayout();
    stateButtons->setContentsMargins(0, 4, 0, 0);
    stateButtons->setSpacing(10);

    m_androidLaunchBtn = makeButton(stateCard, tr("启动游戏"), true);
    connect(m_androidLaunchBtn, &QPushButton::clicked, this, &RustEditionPage::launchAndroidApp);
    stateButtons->addWidget(m_androidLaunchBtn);

    m_androidInstallBtn = makeButton(stateCard, tr("下载并安装"), false);
    connect(m_androidInstallBtn, &QPushButton::clicked, this,
            &RustEditionPage::startAndroidInstall);
    stateButtons->addWidget(m_androidInstallBtn);

    m_androidRefreshBtn = makeButton(stateCard, tr("检查更新"), false);
    connect(m_androidRefreshBtn, &QPushButton::clicked, this, [this]() {
        auto *port = HorizonAndroidAppService::instance();
        port->refresh();
        port->fetchLatest(true);
        refreshAndroidUi();
    });
    stateButtons->addWidget(m_androidRefreshBtn);

    m_androidPageBtn = makeButton(stateCard, tr("打开发布页"), false);
    connect(m_androidPageBtn, &QPushButton::clicked, this, [this]() {
        QDesktopServices::openUrl(QUrl(HorizonAndroidApp::releasesPageUrl()));
    });
    stateButtons->addWidget(m_androidPageBtn);

    stateButtons->addStretch();
    stateLayout->addLayout(stateButtons);
    layout->addWidget(stateCard);

    // ② 玩之前要知道的事
    QWidget *noteCard = createCard(tr("在手机上玩之前"), QString(), content);
    auto *noteLayout = static_cast<QVBoxLayout *>(noteCard->layout());
    QLabel *noteText = new QLabel(
        tr("① 装好后第一次打开，要在里面点一次「下载 Minecraft 26.3」，大约 500 MB，"
           "资源从 Mojang 官方地址下载；下完之后可以离线玩。<br><br>"
           "② 它是 26.3 的原生实现，只认 26.3：1.8 ~ 26.2 的存档会在进入时自动升级，"
           "Java 版的 Forge / Fabric 模组不能装。<br><br>"
           "③ 账号在 App 里登录（微软正版），存档、材质包、模组都放在它自己的私有目录，"
           "方块盒子读不到也管不了，所以备份与装模组请用 App 自己的入口。<br><br>"
           "④ 手机性能决定体验：能把 Vulkan 跑起来、8 区块视距稳定 30 帧以上的机型才比较舒服；"
           "太老的机器可能一进世界就闪退。<br><br>"
           "⑤ 这是社区作品，不是方块盒子官方出品，也不是 Mojang 授权产品；"
           "遇到问题请到它的 GitHub 仓库反馈。"),
        noteCard);
    noteText->setObjectName(QStringLiteral("editionInfoText"));
    noteText->setWordWrap(true);
    noteText->setTextFormat(Qt::RichText);
    noteText->setTextInteractionFlags(Qt::TextBrowserInteraction);
    noteText->setOpenExternalLinks(true);
    noteLayout->addWidget(noteText);
    layout->addWidget(noteCard);

    layout->addStretch();
}

void RustEditionPage::buildAndroidBuildsSection()
{
    QWidget *page = m_sectionStack->widget(static_cast<int>(Section::Builds));
    QVBoxLayout *layout = createSectionContent(
        tr("版本与更新"),
        tr("安卓端的版本就是手机版 App 的版本：方块盒子按本机 CPU 架构下载对应的安装包，"
           "下载完交给系统安装器，覆盖安装不会丢存档。"),
        page);
    QWidget *content = layout->parentWidget();

    QWidget *card = createCard(tr("手机版安装包"), QString(), content);
    auto *cardLayout = static_cast<QVBoxLayout *>(card->layout());

    m_androidBuildStatus = new QLabel(card);
    m_androidBuildStatus->setObjectName(QStringLiteral("editionInfoTitle"));
    m_androidBuildStatus->setWordWrap(true);
    cardLayout->addWidget(m_androidBuildStatus);

    m_androidBuildMeta = new QLabel(card);
    m_androidBuildMeta->setObjectName(QStringLiteral("editionInfoText"));
    m_androidBuildMeta->setWordWrap(true);
    cardLayout->addWidget(m_androidBuildMeta);

    QHBoxLayout *row = new QHBoxLayout();
    row->setContentsMargins(0, 4, 0, 0);
    row->setSpacing(10);

    m_androidBuildActionBtn = makeButton(card, tr("下载并安装"), true);
    connect(m_androidBuildActionBtn, &QPushButton::clicked, this,
            &RustEditionPage::startAndroidInstall);
    row->addWidget(m_androidBuildActionBtn);

    QPushButton *releasePageBtn = makeButton(card, tr("打开发布页"), false);
    connect(releasePageBtn, &QPushButton::clicked, this, [this]() {
        QDesktopServices::openUrl(QUrl(HorizonAndroidApp::releasesPageUrl()));
    });
    row->addWidget(releasePageBtn);

    QPushButton *refreshBtn = makeButton(card, tr("重新检查"), false);
    connect(refreshBtn, &QPushButton::clicked, this, [this]() {
        HorizonAndroidAppService::instance()->fetchLatest(true);
        refreshAndroidUi();
    });
    row->addWidget(refreshBtn);

    row->addStretch();
    cardLayout->addLayout(row);
    layout->addWidget(card);

    QLabel *note = new QLabel(
        tr("每个架构的安装包只能装在对应 CPU 的手机上：高通 / 联发科的主流机型是 arm64-v8a，"
           "少数老设备是 armeabi-v7a，模拟器通常是 x86_64。<br><br>"
           "安装包来自移植版作者在 GitHub 上发布的正式发行版；方块盒子只做下载与转交，"
           "不修改、不二次分发。"),
        content);
    note->setObjectName(QStringLiteral("editionInfoText"));
    note->setWordWrap(true);
    note->setTextFormat(Qt::RichText);
    layout->addWidget(note);
    layout->addStretch();
}

void RustEditionPage::buildAndroidNotice(Section section, const QString &title,
                                         const QString &subtitle, const QString &body)
{
    QWidget *page = m_sectionStack->widget(static_cast<int>(section));
    QVBoxLayout *layout = createSectionContent(title, subtitle, page);
    QWidget *content = layout->parentWidget();

    QWidget *card = createCard(title, QString(), content);
    auto *cardLayout = static_cast<QVBoxLayout *>(card->layout());
    QLabel *text = new QLabel(body, card);
    text->setObjectName(QStringLiteral("editionInfoText"));
    text->setWordWrap(true);
    text->setTextFormat(Qt::RichText);
    text->setTextInteractionFlags(Qt::TextBrowserInteraction);
    text->setOpenExternalLinks(true);
    cardLayout->addWidget(text);
    layout->addWidget(card);
    layout->addStretch();
}

void RustEditionPage::refreshAndroidUi()
{
    auto *port = HorizonAndroidAppService::instance();
    const HorizonAndroidApp::InstalledInfo info = port->installedInfo();
    const HorizonAndroidApp::ReleaseInfo release = port->latest();
    const bool downloading = port->isDownloading();
    const bool update = port->updateAvailable();

    const QColor green(QStringLiteral("#10B981"));
    const QColor red(QStringLiteral("#EF4444"));
    const QColor amber(QStringLiteral("#F59E0B"));

    // ── 概览：状态徽标 ──
    if (m_androidState) {
        if (!info.installed) {
            m_androidState->setText(tr("未安装"));
            m_androidState->setStyleSheet(badgeStyle(red, QColor(QStringLiteral("#B91C1C")),
                                                     QColor(QStringLiteral("#FCA5A5")), 26));
        } else if (update) {
            m_androidState->setText(tr("可更新"));
            m_androidState->setStyleSheet(badgeStyle(amber, QColor(QStringLiteral("#B45309")),
                                                     QColor(QStringLiteral("#FCD34D")), 26));
        } else {
            m_androidState->setText(tr("已安装"));
            m_androidState->setStyleSheet(badgeStyle(green, QColor(QStringLiteral("#047857")),
                                                     QColor(QStringLiteral("#6EE7B7")), 26));
        }
    }

    if (m_androidVersion) {
        if (info.installed) {
            m_androidVersion->setText(
                info.versionName.isEmpty()
                    ? tr("手机上的版本：读不到版本号（%1）。").arg(info.packageId)
                    : tr("手机上的版本：<b>%1</b>（%2）").arg(info.versionName, info.packageId));
        } else {
            m_androidVersion->setText(
                tr("这台手机上还没装手机版 Rust 版。点「下载并安装」即可，"
                   "安装包下载完成后会弹出系统安装器。"));
        }
    }

    if (m_androidLatest) {
        QStringList parts;
        if (release.valid) {
            parts << tr("上游最新版本：<b>%1</b>").arg(release.tag);
            if (release.publishedAt.isValid()) {
                parts << tr("发布于 %1")
                             .arg(release.publishedAt.toLocalTime()
                                      .toString(QStringLiteral("yyyy-MM-dd")));
            }
            if (release.apkSize > 0)
                parts << tr("安装包 %1").arg(HorizonPaths::humanSize(release.apkSize));
        } else if (port->isFetching()) {
            parts << tr("正在查询上游最新版本…");
        } else {
            parts << tr("还没拿到上游版本信息，点「检查更新」重试。");
        }
        parts << tr("本机架构：%1").arg(HorizonAndroidApp::deviceAbi());
        m_androidLatest->setText(parts.join(QStringLiteral("　·　")));
    }

    if (m_androidHint) {
        const QString message = port->lastError();
        m_androidHint->setText(message);
        m_androidHint->setVisible(!message.isEmpty());
    }

    if (m_androidProgressLabel && downloading)
        m_androidProgressLabel->show();

    // ── 概览：按钮 ──
    if (m_androidInstallBtn) {
        if (!info.installed)
            m_androidInstallBtn->setText(tr("下载并安装"));
        else if (update && release.valid)
            m_androidInstallBtn->setText(tr("更新到 %1").arg(release.tag));
        else
            m_androidInstallBtn->setText(tr("重新下载安装包"));
        m_androidInstallBtn->setEnabled(!downloading && release.valid);
    }
    if (m_androidLaunchBtn) {
        m_androidLaunchBtn->setEnabled(info.installed && !downloading);
        m_androidLaunchBtn->setToolTip(info.installed ? QString() : tr("先安装手机版再启动。"));
    }
    if (m_androidRefreshBtn)
        m_androidRefreshBtn->setEnabled(!downloading);

    // ── 版本与更新分区 ──
    if (m_androidBuildStatus) {
        QString status;
        if (info.installed && update) {
            status = tr("已装 %1，可以更新到 %2。")
                         .arg(info.versionName.isEmpty() ? tr("未知版本") : info.versionName,
                              release.tag);
        } else if (info.installed) {
            status = tr("已是最新（%1）。")
                         .arg(info.versionName.isEmpty() ? tr("版本号读不到") : info.versionName);
        } else {
            status = tr("还没安装。");
        }
        m_androidBuildStatus->setText(status);
    }
    if (m_androidBuildMeta) {
        QStringList meta;
        meta << tr("本机架构：%1").arg(HorizonAndroidApp::deviceAbi());
        if (release.valid) {
            meta << tr("最新版本：%1").arg(release.tag);
            meta << tr("安装包：%1")
                        .arg(release.apkAssetName.isEmpty() ? tr("未知") : release.apkAssetName);
            if (release.apkSize > 0)
                meta << tr("大小：%1").arg(HorizonPaths::humanSize(release.apkSize));
            if (release.publishedAt.isValid()) {
                meta << tr("发布时间：%1")
                            .arg(release.publishedAt.toLocalTime()
                                     .toString(QStringLiteral("yyyy-MM-dd HH:mm")));
            }
        } else {
            meta << tr("最新版本：未知");
        }
        m_androidBuildMeta->setText(meta.join(QStringLiteral("　·　")));
    }
    if (m_androidBuildActionBtn) {
        m_androidBuildActionBtn->setEnabled(!downloading && release.valid);
        m_androidBuildActionBtn->setText(downloading ? tr("正在下载…") : tr("下载并安装"));
    }
}

void RustEditionPage::startAndroidInstall()
{
    if (!isAndroidMode())
        return;

    auto *port = HorizonAndroidAppService::instance();
    if (port->isDownloading()) {
        NotificationManager::showInfo(this, tr("安装包正在下载，请稍候。"));
        return;
    }
    if (!port->latest().valid) {
        port->fetchLatest(true);
        NotificationManager::showInfo(this,
                                      tr("正在查询最新版本，查到后再点一次「下载并安装」。"));
        refreshAndroidUi();
        return;
    }

    if (m_androidProgress) {
        m_androidProgress->setRange(0, 0);
        m_androidProgress->show();
    }
    if (m_androidProgressLabel) {
        m_androidProgressLabel->setText(tr("准备下载安装包…"));
        m_androidProgressLabel->show();
    }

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
        if (m_androidHint) {
            m_androidHint->setText(error);
            m_androidHint->show();
        }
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
            tr("已登录：<b>%1</b>。选微软正版角色时，启动就用这个账号做正版校验。")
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
    // 安卓端的按钮状态由 refreshAndroidUi 负责（桌面那套控件在这里不存在）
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
    updateActionState();
}

void RustEditionPage::onBuildInstalled(const QString &tag, bool ok, const QString &message)
{
    setProgress(m_buildProgressBar, m_buildProgressLabel, message, 100, false);
    appendLog(message);
    // 安装新实例的流水线自己会提示，且装完会接着准备资源，这里只刷新界面
    const bool flowDriving = m_flow && m_flow->isRunning();
    if (ok) {
        if (!flowDriving)
            NotificationManager::showSuccess(this, message);
        SettingsManager::instance()->setProperty(kLastBuildKey, tag);
        refreshBuildCombo();

        // 一键升级时下载完成 → 自动切过去
        if (m_pendingUpdateTag == tag) {
            m_pendingUpdateTag.clear();
            const HorizonInstance instance =
                m_instances->instanceById(m_instances->activeInstanceId());
            if (!instance.id.isEmpty()) {
                m_instances->setInstanceTag(instance.id, tag, true);
                if (!HorizonPaths::isTagPrepared(tag) && !instance.minecraftDir.isEmpty()
                    && QFileInfo(instance.minecraftDir).isDir()) {
                    appendLog(tr("新版本还没准备资源，开始准备…"));
                    m_session->startPrepare(tag, instance.minecraftDir);
                }
                NotificationManager::showSuccess(this, tr("已升级到 %1。").arg(tag));
            }
        }
    } else {
        m_pendingUpdateTag.clear();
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
    m_signInCode->setText(tr("在浏览器打开 %1，输入验证码 <b>%2</b>。").arg(url, code));
    m_signInCode->show();
    m_openSignInBtn->show();
    appendLog(tr("微软登录：打开 %1 ，输入验证码 %2").arg(url, code));

    // 直接帮用户打开一次浏览器，少一步复制
    QDesktopServices::openUrl(QUrl(url));
}

void RustEditionPage::onSignInFinished(bool ok, const QString &message)
{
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

void RustEditionPage::launchInstance(const QString &id)
{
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

    m_session->startPlay(id);
    updateActionState();
}

void RustEditionPage::resetLaunchTask()
{
    m_launchTaskInstanceId.clear();
    m_launchTaskInstanceName.clear();
}

void RustEditionPage::runHealthCheck(const QString &id)
{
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
    const HorizonInstance instance =
        m_instances->instanceById(m_instances->activeInstanceId());
    if (instance.id.isEmpty())
        return;

    const HorizonCatalogRelease newest = m_catalog->newest();
    if (newest.tag.isEmpty() || newest.tag == instance.tag) {
        NotificationManager::showInfo(this, tr("已经是最新版本了。"));
        return;
    }

    if (!HorizonPaths::isTagInstalled(newest.tag)) {
        m_pendingUpdateTag = newest.tag;
        NotificationManager::showInfo(
            this, tr("正在下载新版本 %1，下载完会自动切换并准备资源。").arg(newest.tag));
        m_installer->install(newest.tag);
        return;
    }

    m_instances->setInstanceTag(instance.id, newest.tag, true);
    NotificationManager::showSuccess(
        this, tr("已升级到 %1；旧版本 %2 保留，可随时回滚。").arg(newest.tag, instance.tag));
    appendLog(tr("实例 %1 升级：%2 → %3").arg(instance.name, instance.tag, newest.tag));

    // 新版本还没准备资源时，沿用实例上次选的 26.3 目录自动准备一次
    if (!HorizonPaths::isTagPrepared(newest.tag) && !instance.minecraftDir.isEmpty()
        && QFileInfo(instance.minecraftDir).isDir()) {
        appendLog(tr("新版本还没准备资源，开始准备…"));
        m_session->startPrepare(newest.tag, instance.minecraftDir);
    }
    refreshActiveInstance();
    refreshBuildCombo();
}

void RustEditionPage::checkForUpdates()
{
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
    const HorizonInstance instance =
        m_instances->instanceById(m_instances->activeInstanceId());
    if (instance.id.isEmpty() || instance.previousTag.isEmpty())
        return;
    if (!HorizonPaths::isTagInstalled(instance.previousTag)) {
        NotificationManager::showError(
            this, tr("上一版 %1 已经被删掉了，先到版本列表重新安装。").arg(instance.previousTag));
        return;
    }

    const QString target = instance.previousTag;
    m_instances->setInstanceTag(instance.id, target, true); // 旧版本变成新的「上一版」，可再切回
    NotificationManager::showSuccess(this, tr("已回滚到 %1。").arg(target));
    appendLog(tr("实例 %1 回滚：%2 → %3").arg(instance.name, instance.tag, target));
    refreshActiveInstance();
    refreshBuildCombo();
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
    const QString id = selectedInstanceId();
    if (id.isEmpty())
        return;
    QDesktopServices::openUrl(QUrl::fromLocalFile(HorizonPaths::instanceDir(id)));
}

void RustEditionPage::switchInstanceTag()
{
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
    const QString url = m_session->signInUrl().isEmpty()
                            ? QStringLiteral("https://www.microsoft.com/link")
                            : m_session->signInUrl();
    QDesktopServices::openUrl(QUrl(url));
}

void RustEditionPage::launchGame()
{
    launchActiveInstance();
}
