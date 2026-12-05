/**
 * @file   RustEditionPage.cpp
 * @brief  Rust 版（Horizon）页面实现
 * @author BlockBox Team
 * @date   2026-12-05
 */
#include "RustEditionPage.h"

#include <QColor>
#include <QComboBox>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QUrl>
#include <QVBoxLayout>

#include "components/AppInputDialog.h"
#include "components/AppMessageBox.h"
#include "components/NotificationManager.h"
#include "components/OutlinedLabel.h"
#include "platform.h"
#include "utils/SettingsManager.h"
#include "utils/ThemeManager.h"
#include "utils/horizon/HorizonCatalog.h"
#include "utils/horizon/HorizonGameInstaller.h"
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

    buildUi();

    connect(m_runtime, &HorizonRuntimeService::stateChanged, this, &RustEditionPage::onRuntimeStateChanged);
    connect(m_runtime, &HorizonRuntimeService::latestChanged, this, &RustEditionPage::onRuntimeLatestChanged);
    connect(m_runtime, &HorizonRuntimeService::installProgress, this, &RustEditionPage::onRuntimeProgress);
    connect(m_runtime, &HorizonRuntimeService::installFinished, this, &RustEditionPage::onRuntimeInstallFinished);
    connect(m_runtime, &HorizonRuntimeService::logLine, this, &RustEditionPage::appendLog);

    connect(m_catalog, &HorizonCatalog::fetchedChanged, this, &RustEditionPage::refreshBuildCombo);
    connect(m_catalog, &HorizonCatalog::fetchFailed, this, [this](const QString &message) {
        m_buildStatus->setText(message);
        updateActionState();
    });

    connect(m_installer, &HorizonGameInstaller::progress, this, &RustEditionPage::onBuildProgress);
    connect(m_installer, &HorizonGameInstaller::installFinished, this, &RustEditionPage::onBuildInstalled);

    connect(m_instances, &HorizonInstanceManager::changed, this, &RustEditionPage::refreshInstanceCombo);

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
        updateActionState();
    });

    refresh();
}

bool RustEditionPage::isSupportedOnThisPlatform()
{
    return HorizonPaths::isSupportedPlatform() && HorizonPaths::hasPlatformBuild();
}

void RustEditionPage::buildUi()
{
    QVBoxLayout *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);

    QScrollArea *scroll = new QScrollArea(this);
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

    // ── 标题 ──
    OutlinedLabel *titleLabel = new OutlinedLabel(tr("Rust 版"), content);
    titleLabel->setObjectName(QStringLiteral("sectionTitle"));
    layout->addWidget(titleLabel);

    QLabel *subtitleLabel = new QLabel(
        tr("Rust 版是社区用 Rust 重写的《我的世界》（Horizon），内容对应 Java 版 26.3。"
           "方块盒子负责装运行时、管实例与日志，安装、准备资源与启动都交给官方启动器。"),
        content);
    subtitleLabel->setObjectName(QStringLiteral("sectionSubtitle"));
    subtitleLabel->setWordWrap(true);
    layout->addWidget(subtitleLabel);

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

    // ── ① 运行时 ──
    QWidget *runtimeCard = createCard(
        tr("① 运行时"),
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
    m_runtimeAction = makeButton(runtimeCard, tr("下载并安装运行时"), true);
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
    m_runtimeProgressBar->setTextVisible(false);
    m_runtimeProgressBar->setFixedHeight(6);
    m_runtimeProgressBar->hide();
    runtimeLayout->addWidget(m_runtimeProgressBar);

    m_runtimeProgressLabel = new QLabel(runtimeCard);
    m_runtimeProgressLabel->setObjectName(QStringLiteral("editionInfoText"));
    m_runtimeProgressLabel->hide();
    runtimeLayout->addWidget(m_runtimeProgressLabel);

    layout->addWidget(runtimeCard);

    // ── ② 游戏版本 ──
    QWidget *buildCard = createCard(
        tr("② 游戏版本"),
        tr("官方在 GitHub 隐藏期间，方块盒子按官方镜像目录安装游戏本体；装好后的目录结构与官方启动器一致。"),
        content);
    auto *buildLayout = static_cast<QVBoxLayout *>(buildCard->layout());

    QHBoxLayout *buildRow = new QHBoxLayout();
    buildRow->setContentsMargins(0, 0, 0, 0);
    buildRow->setSpacing(10);

    m_buildCombo = new QComboBox(buildCard);
    m_buildCombo->setMinimumWidth(360);
    buildRow->addWidget(m_buildCombo, 1);
    connect(m_buildCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        SettingsManager::instance()->setProperty(kLastBuildKey, selectedBuildTag());
        updateBuildDetail();
        updateActionState();
    });

    m_installBuildBtn = makeButton(buildCard, tr("安装此版本"), true);
    connect(m_installBuildBtn, &QPushButton::clicked, this, &RustEditionPage::installSelectedBuild);
    buildRow->addWidget(m_installBuildBtn);

    m_removeBuildBtn = makeButton(buildCard, tr("删除"), false);
    connect(m_removeBuildBtn, &QPushButton::clicked, this, &RustEditionPage::removeSelectedBuild);
    buildRow->addWidget(m_removeBuildBtn);
    buildLayout->addLayout(buildRow);

    m_buildStatus = new QLabel(buildCard);
    m_buildStatus->setObjectName(QStringLiteral("editionInfoText"));
    m_buildStatus->setWordWrap(true);
    buildLayout->addWidget(m_buildStatus);

    m_buildProgressBar = new QProgressBar(buildCard);
    m_buildProgressBar->setTextVisible(false);
    m_buildProgressBar->setFixedHeight(6);
    m_buildProgressBar->hide();
    buildLayout->addWidget(m_buildProgressBar);

    m_buildProgressLabel = new QLabel(buildCard);
    m_buildProgressLabel->setObjectName(QStringLiteral("editionInfoText"));
    m_buildProgressLabel->hide();
    buildLayout->addWidget(m_buildProgressLabel);

    layout->addWidget(buildCard);

    // ── ③ 准备资源 ──
    QWidget *prepareCard = createCard(
        tr("③ 准备资源"),
        tr("Horizon 不附带《我的世界》的文件：第一次玩之前，要用你自己那份正版 26.3 生成一次资源。"
           "Java 25 由官方启动器自己准备。"),
        content);
    auto *prepareLayout = static_cast<QVBoxLayout *>(prepareCard->layout());

    QHBoxLayout *minecraftRow = new QHBoxLayout();
    minecraftRow->setContentsMargins(0, 0, 0, 0);
    minecraftRow->setSpacing(10);

    m_minecraftDirLabel = new QLabel(tr("还没选择 26.3 的游戏文件夹"), prepareCard);
    m_minecraftDirLabel->setObjectName(QStringLiteral("editionInfoText"));
    m_minecraftDirLabel->setWordWrap(true);
    minecraftRow->addWidget(m_minecraftDirLabel, 1);

    m_pickMinecraftBtn = makeButton(prepareCard, tr("选择 26.3 文件夹"), false);
    connect(m_pickMinecraftBtn, &QPushButton::clicked, this, &RustEditionPage::pickMinecraftDir);
    minecraftRow->addWidget(m_pickMinecraftBtn);
    prepareLayout->addLayout(minecraftRow);

    QHBoxLayout *prepareRow = new QHBoxLayout();
    prepareRow->setContentsMargins(0, 0, 0, 0);
    prepareRow->setSpacing(10);
    m_prepareBtn = makeButton(prepareCard, tr("开始准备资源"), true);
    connect(m_prepareBtn, &QPushButton::clicked, this, &RustEditionPage::prepareSelectedBuild);
    prepareRow->addWidget(m_prepareBtn);
    prepareRow->addStretch();
    prepareLayout->addLayout(prepareRow);

    layout->addWidget(prepareCard);

    // ── ④ 账号 ──
    QWidget *accountCard = createCard(
        tr("④ 微软账号"),
        tr("Horizon 启动前要用正版账号做一次校验。登录一次后所有 Rust 版实例共用，"
           "不需要再开官方启动器。"),
        content);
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

    // ── ⑤ 实例与启动 ──
    QWidget *instanceCard = createCard(
        tr("⑤ 实例与启动"),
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
        if (!id.isEmpty())
            SettingsManager::instance()->setProperty(kLastInstanceKey, id);
        updateInstanceDetail();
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

    // ── 日志 ──
    QWidget *logCard = createCard(tr("运行日志"), QString(), content);
    auto *logLayout = static_cast<QVBoxLayout *>(logCard->layout());
    m_logView = new QPlainTextEdit(logCard);
    m_logView->setReadOnly(true);
    m_logView->setMaximumBlockCount(600);
    m_logView->setMinimumHeight(120);
    m_logView->setMaximumHeight(200);
    QFont mono(QStringLiteral("Consolas"));
    mono.setStyleHint(QFont::Monospace);
    mono.setPointSize(9);
    m_logView->setFont(mono);
    m_logView->setPlaceholderText(tr("这里会显示安装、准备资源与启动的输出。"));
    logLayout->addWidget(m_logView);
    layout->addWidget(logCard);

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

    scroll->setWidget(content);
    outer->addWidget(scroll);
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
    m_runtime->refresh();
    m_catalog->fetch();
    m_session->refreshAccount();
    refreshRuntimeUi();
    refreshBuildCombo();
    refreshInstanceCombo();
    refreshAccountUi();
    updateActionState();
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

    if (state == HorizonRuntimeService::State::Ready && latest.isEmpty()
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

    updateInstanceDetail();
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
    const bool loggedIn = m_session->hasAccount();
    const bool signingIn = m_session->isSigningIn();

    if (loggedIn) {
        m_accountStatus->setText(
            tr("已登录：<b>%1</b>。启动时用这个账号做正版校验。").arg(m_session->accountName()));
        m_accountBadge->setText(tr("账号已登录"));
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
    if (ok) {
        NotificationManager::showSuccess(this, message);
        appendLog(message);
        m_runtime->refresh();
        m_session->refreshAccount();
    } else {
        NotificationManager::showError(this, message);
        appendLog(message);
    }
    refreshRuntimeUi();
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
    if (ok) {
        NotificationManager::showSuccess(this, message);
        SettingsManager::instance()->setProperty(kLastBuildKey, tag);
        refreshBuildCombo();
    } else {
        NotificationManager::showError(this, message);
    }
    updateActionState();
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
    if (ok) {
        NotificationManager::showSuccess(this, message);
        refreshBuildCombo();
    } else {
        NotificationManager::showError(this, message);
    }
    updateActionState();
}

void RustEditionPage::onGameStarted(const QString &instanceId)
{
    Q_UNUSED(instanceId)
    m_launchStatus->setText(tr("游戏已启动。"));
    appendLog(tr("游戏已启动。"));
    updateActionState();
}

void RustEditionPage::onGameStopped(const QString &instanceId, int exitCode, bool stoppedByUser,
                                    const QString &summary)
{
    Q_UNUSED(instanceId)
    Q_UNUSED(exitCode)
    m_launchStatus->setText(summary);
    appendLog(summary);
    if (stoppedByUser)
        NotificationManager::showInfo(this, summary);
    else if (exitCode == 0)
        NotificationManager::showInfo(this, summary);
    else
        NotificationManager::showError(this, summary);
    updateActionState();
}

void RustEditionPage::appendLog(const QString &line)
{
    if (!m_logView || line.trimmed().isEmpty())
        return;
    m_logView->appendPlainText(line);
}

// ───────────────────────────── 操作 ─────────────────────────────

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
    m_minecraftDirLabel->setText(tr("26.3 文件夹：%1").arg(QDir::toNativeSeparators(dir)));
    appendLog(tr("已选择 26.3 文件夹：%1").arg(dir));
}

void RustEditionPage::prepareSelectedBuild()
{
    const QString tag = selectedBuildTag();
    if (tag.isEmpty())
        return;

    QString dir = savedMinecraftDir();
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
    NotificationManager::showSuccess(this, tr("已创建实例：%1").arg(instance.name));
    appendLog(tr("已创建实例 %1（版本 %2）").arg(instance.name, tag));
    refreshInstanceCombo();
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
    const QString id = selectedInstanceId();
    if (id.isEmpty()) {
        NotificationManager::showInfo(this, tr("先新建一个实例。"));
        return;
    }

    m_launchStatus->setText(tr("正在启动…"));
    m_session->startPlay(id);
    updateActionState();
}
