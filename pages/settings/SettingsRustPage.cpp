/**
 * @file   SettingsRustPage.cpp
 * @brief  Rust 版（Horizon）设置页实现
 * @author BlockBox Team
 * @date   2026-12-06
 */
#include "SettingsRustPage.h"

#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QUrl>
#include <QVBoxLayout>

#include "components/AppMessageBox.h"
#include "components/CollapsibleSectionCard.h"
#include "components/CustomCheckBox.h"
#include "components/NotificationManager.h"
#include "components/OutlinedLabel.h"
#include "components/NotificationManager.h"
#include "pages/settings/StarlingSettingsPage.h"
#include "platform.h"
#include "utils/SettingsManager.h"
#include "utils/horizon/HorizonAndroidApp.h"
#include "utils/horizon/HorizonInstanceManager.h"
#include "utils/horizon/HorizonPaths.h"
#include "utils/horizon/HorizonRuntimeService.h"

SettingsRustPage::SettingsRustPage(QWidget *parent)
    : QWidget(parent)
{
    initUI();
    refreshInfo();
}

void SettingsRustPage::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    refreshInfo();
}

void SettingsRustPage::refreshInfo()
{
    if (m_starlingSettingsPage) {
        m_starlingSettingsPage->refresh();
        return;
    }
    refreshRuntimeInfo();
    refreshInstanceInfo();
    loadSettings();
}

void SettingsRustPage::initUI()
{
#ifdef Q_OS_ANDROID
    if (HorizonAndroidApp::isAndroidRuntime()) {
        // 安卓端直接显示内置 Starling 引擎的设置，不再摆一套用不到的 Horizon 设置。
        QVBoxLayout *androidLayout = new QVBoxLayout(this);
        androidLayout->setContentsMargins(0, 0, 0, 0);
        androidLayout->setSpacing(0);
        m_starlingSettingsPage = new StarlingSettingsPage(this);
        androidLayout->addWidget(m_starlingSettingsPage);
        return;
    }
#endif

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 8, 24, 24);
    layout->setSpacing(16);

    QFrame *headerCard = new QFrame(this);
    headerCard->setObjectName("settingsHeaderCard");
    headerCard->setAttribute(Qt::WA_StyledBackground, true);
    QHBoxLayout *headerLayout = new QHBoxLayout(headerCard);
    headerLayout->setContentsMargins(24, 12, 24, 12);
    headerLayout->setSpacing(12);

    OutlinedLabel *titleLabel = new OutlinedLabel(tr("Rust 版设置"), headerCard);
    titleLabel->setObjectName("sectionTitle");
    headerLayout->addWidget(titleLabel);
    headerLayout->addStretch();

    QPushButton *restoreBtn = new QPushButton(tr("恢复默认值"), headerCard);
    restoreBtn->setObjectName("restoreDefaultsBtn");
    connect(restoreBtn, &QPushButton::clicked, this, &SettingsRustPage::restoreDefaults);
    headerLayout->addWidget(restoreBtn);
    layout->addWidget(headerCard);

#ifdef Q_OS_ANDROID
    // 安卓端 Rust 版跑的是内置的 Starling/Sunrise 引擎，这里的运行时 / 镜像 / 26.3 设置
    // 都是给电脑上的 Horizon 用的，手机上一个都碰不到，先说清楚免得用户白点。
    QFrame *androidNote = new QFrame(this);
    androidNote->setObjectName("settingsHeaderCard");
    androidNote->setAttribute(Qt::WA_StyledBackground, true);
    auto *androidNoteLayout = new QVBoxLayout(androidNote);
    androidNoteLayout->setContentsMargins(24, 12, 24, 12);
    QLabel *androidNoteText = new QLabel(
        tr("安卓端用不到下面这些设置：Rust 版本体和启动器已经内置在方块盒子里了，"
           "运行时、镜像和 26.3 资源都由内置引擎自己管理。打开「Rust 版」页面即可进入。"),
        androidNote);
    androidNoteText->setObjectName("settingDescription");
    androidNoteText->setWordWrap(true);
    androidNoteLayout->addWidget(androidNoteText);
    layout->addWidget(androidNote);
#endif

    auto createCard = [layout](const QString &title, QVBoxLayout **cardLayout) {
        auto *card = new CollapsibleSectionCard(title);
        layout->addWidget(card);
        *cardLayout = card->contentLayout();
    };

    auto appendRow = [](QVBoxLayout *cardLayout, const QString &title, const QString &desc,
                        const QString &help = QString(), bool isLast = false) {
        QFrame *row = new QFrame();
        row->setObjectName("settingRow");
        row->setAttribute(Qt::WA_StyledBackground, true);
        if (isLast)
            row->setProperty("lastRow", true);

        QHBoxLayout *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(24, 16, 24, 16);
        rowLayout->setSpacing(20);

        QWidget *info = new QWidget(row);
        info->setObjectName("settingInfo");
        QVBoxLayout *infoLayout = new QVBoxLayout(info);
        infoLayout->setContentsMargins(0, 0, 0, 0);
        infoLayout->setSpacing(4);

        QLabel *titleLabel = new QLabel(title, info);
        titleLabel->setObjectName("settingTitle");
        titleLabel->setWordWrap(true);
        infoLayout->addWidget(titleLabel);

        if (!desc.isEmpty()) {
            QLabel *descLabel = new QLabel(desc, info);
            descLabel->setObjectName("settingDescription");
            descLabel->setWordWrap(true);
            infoLayout->addWidget(descLabel);
        }
        if (!help.isEmpty())
            info->setToolTip(help);

        rowLayout->addWidget(info, 1);
        cardLayout->addWidget(row);
        return rowLayout;
    };

    // ── 运行时 ──
    QVBoxLayout *runtimeCard = nullptr;
    createCard(tr("运行时"), &runtimeCard);

    QHBoxLayout *runtimeRow = appendRow(
        runtimeCard, tr("运行时状态"),
        tr("Horizon 官方启动器由方块盒子下载、校验后放在自己的数据目录里。"),
        tr("缺失或损坏时，回到 Rust 版「版本与更新」重新安装即可。"), false);
    m_runtimeValue = new QLabel(this);
    m_runtimeValue->setObjectName("settingValueLabel");
    m_runtimeValue->setMinimumWidth(150);
    m_runtimeValue->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    runtimeRow->addWidget(m_runtimeValue);
    QPushButton *openDataBtn = new QPushButton(tr("打开目录"), this);
    openDataBtn->setObjectName("primaryButton");
    openDataBtn->setCursor(Qt::PointingHandCursor);
    connect(openDataBtn, &QPushButton::clicked, this, []() {
        QDir().mkpath(HorizonPaths::dataRoot());
        QDesktopServices::openUrl(QUrl::fromLocalFile(HorizonPaths::dataRoot()));
    });
    runtimeRow->addWidget(openDataBtn);

    QHBoxLayout *buildsRow = appendRow(
        runtimeCard, tr("版本与资源"),
        tr("安装游戏版本、用你自己的正版 26.3 准备资源，都在「版本与更新」里。"),
        QString(), true);
    QPushButton *openBuildsBtn = new QPushButton(tr("打开版本与更新"), this);
    openBuildsBtn->setObjectName("primaryButton");
    openBuildsBtn->setCursor(Qt::PointingHandCursor);
    connect(openBuildsBtn, &QPushButton::clicked, this,
            &SettingsRustPage::openBuildsRequested);
    buildsRow->addWidget(openBuildsBtn);

    // ── 账号 ──
    QVBoxLayout *accountCard = nullptr;
    createCard(tr("账号"), &accountCard);

    QHBoxLayout *accountRow = appendRow(
        accountCard, tr("Rust 版账号"),
        tr("Horizon 只认官方启动器自己的微软登录，和方块盒子论坛账号、Java 版账户都不通用。"),
        tr("「账户管理 > 角色」里的离线 / 第三方账户可以直接玩 Rust 版，不用登录；"
           "只有微软正版角色才需要这里的登录（进正版验证服务器用）。"), true);
    QPushButton *openAccountBtn = new QPushButton(tr("打开登录"), this);
    openAccountBtn->setObjectName("primaryButton");
    openAccountBtn->setCursor(Qt::PointingHandCursor);
    connect(openAccountBtn, &QPushButton::clicked, this,
            &SettingsRustPage::openAccountRequested);
    accountRow->addWidget(openAccountBtn);

    // ── 下载与更新 ──
    QVBoxLayout *downloadCard = nullptr;
    createCard(tr("下载与更新"), &downloadCard);

    QHBoxLayout *autoCheckRow = appendRow(
        downloadCard, tr("自动检查更新"),
        tr("打开 Rust 版页面时自动查询官方最新运行时与游戏版本，有新版本会在实例卡上提示。"),
        tr("关闭后不自动查询，仍可以在实例卡上手动检查。"), false);
    m_autoCheckBox = new CustomCheckBox();
    autoCheckRow->addWidget(m_autoCheckBox);
    connect(m_autoCheckBox, &CustomCheckBox::toggled, [](bool checked) {
        SettingsManager::instance()->setProperty("horizon/autoCheckUpdates", checked);
    });

    QHBoxLayout *blockboxMirrorRow = appendRow(
        downloadCard, tr("方块盒子镜像"),
        tr("运行时与游戏版本优先从方块盒子 CDN 拉取，镜像没有或校验不过时自动回退官方源。"),
        tr("只影响下载，不改变已装好的版本；官方源本身很慢时可以保持开启。"), false);
    m_blockboxMirrorCheck = new CustomCheckBox();
    blockboxMirrorRow->addWidget(m_blockboxMirrorCheck);
    connect(m_blockboxMirrorCheck, &CustomCheckBox::toggled, [](bool checked) {
        SettingsManager::instance()->setProperty("horizon/useBlockboxMirror", checked);
    });

    QHBoxLayout *mirrorRow = appendRow(
        downloadCard, tr("官方镜像"),
        tr("方块盒子镜像不可用时的回退地址；运行时、游戏版本与版本清单都从这里下载。"),
        tr("只接受 http/https 地址。换镜像不会影响已经装好的实例。"), false);
    m_mirrorEdit = new QLineEdit(this);
    m_mirrorEdit->setPlaceholderText(QStringLiteral("https://dl.playhorizon.dev"));
    mirrorRow->addWidget(m_mirrorEdit, 1);
    QPushButton *resetMirrorBtn = new QPushButton(tr("恢复默认"), this);
    resetMirrorBtn->setObjectName("primaryButton");
    resetMirrorBtn->setCursor(Qt::PointingHandCursor);
    mirrorRow->addWidget(resetMirrorBtn);

    connect(m_mirrorEdit, &QLineEdit::editingFinished, this, [this]() {
        QString value = m_mirrorEdit->text().trimmed();
        while (value.endsWith(QLatin1Char('/')))
            value.chop(1);
        if (value.isEmpty()) {
            SettingsManager::instance()->setProperty("horizon/mirrorBase", QString());
            m_mirrorEdit->setText(QString());
            NotificationManager::showInfo(this, tr("已恢复默认镜像。"));
            return;
        }
        if (!value.startsWith(QStringLiteral("http://"), Qt::CaseInsensitive)
            && !value.startsWith(QStringLiteral("https://"), Qt::CaseInsensitive)) {
            AppMessageBox::warning(this, tr("镜像地址无效"),
                                   tr("镜像地址要以 http:// 或 https:// 开头。"));
            m_mirrorEdit->setText(HorizonPaths::mirrorBase());
            return;
        }
        SettingsManager::instance()->setProperty("horizon/mirrorBase", value);
        NotificationManager::showInfo(this, tr("镜像已保存，下次刷新版本清单时生效。"));
    });
    connect(resetMirrorBtn, &QPushButton::clicked, this, [this]() {
        SettingsManager::instance()->setProperty("horizon/mirrorBase", QString());
        m_mirrorEdit->setText(QString());
    });

    QHBoxLayout *mcDirRow = appendRow(
        downloadCard, tr("默认 26.3 文件夹"),
        tr("准备 Rust 版资源时默认使用这个游戏目录（里面能看到 versions、assets）。"),
        tr("只需要选一次；实例自己记住的来源目录优先于这里。"), true);
    m_mcDirEdit = new QLineEdit(this);
    m_mcDirEdit->setReadOnly(true);
    mcDirRow->addWidget(m_mcDirEdit, 1);
    QPushButton *pickMcDirBtn = new QPushButton(tr("选择"), this);
    pickMcDirBtn->setObjectName("primaryButton");
    pickMcDirBtn->setCursor(Qt::PointingHandCursor);
    mcDirRow->addWidget(pickMcDirBtn);
    connect(pickMcDirBtn, &QPushButton::clicked, this, [this]() {
        const QString current = m_mcDirEdit->text();
        const QString dir = QFileDialog::getExistingDirectory(
            this, tr("选择包含 26.3 的游戏文件夹"),
            current.isEmpty() ? Platform::getMinecraftDirectory() : current);
        if (dir.isEmpty())
            return;
        SettingsManager::instance()->setProperty("horizon/minecraftDir", dir);
        m_mcDirEdit->setText(QDir::toNativeSeparators(dir));
        NotificationManager::showInfo(this, tr("已保存默认 26.3 文件夹。"));
    });

    // ── 启动选项（当前实例）──
    QVBoxLayout *launchCard = nullptr;
    createCard(tr("启动选项（当前实例）"), &launchCard);

    QHBoxLayout *serverRow = appendRow(
        launchCard, tr("启动后进入服务器"),
        tr("填 host:port 时，游戏启动后会自动连上这台服务器；留空就是单人游戏。"),
        tr("只影响当前实例，不会改其它实例。"), false);
    m_serverEdit = new QLineEdit(this);
    m_serverEdit->setPlaceholderText(QStringLiteral("play.example.com:25565"));
    m_serverEdit->setMinimumWidth(260);
    serverRow->addWidget(m_serverEdit, 1);

    QHBoxLayout *argsRow = appendRow(
        launchCard, tr("额外启动参数"),
        tr("原样透传给游戏本体，多个参数用空格分开；不确定时留空即可。"),
        QString(), false);
    m_extraArgsEdit = new QLineEdit(this);
    m_extraArgsEdit->setPlaceholderText(QStringLiteral("--width 1280 --height 720"));
    m_extraArgsEdit->setMinimumWidth(260);
    argsRow->addWidget(m_extraArgsEdit, 1);

    QHBoxLayout *backupRow = appendRow(
        launchCard, tr("启动前自动备份存档"),
        tr("每次启动前把这个实例的所有存档各备份一份，避免误操作丢档。"),
        tr("存档很大时启动会稍微慢一点。备份保存在实例的 backups 目录。"), true);
    m_backupCheck = new CustomCheckBox();
    backupRow->addWidget(m_backupCheck);

    QHBoxLayout *saveRow = new QHBoxLayout();
    saveRow->setContentsMargins(24, 0, 24, 16);
    saveRow->setSpacing(12);
    m_launchHint = new QLabel(tr("先在实例管理里选择一个 Rust 实例"), this);
    m_launchHint->setObjectName("settingDescription");
    m_launchHint->setWordWrap(true);
    saveRow->addWidget(m_launchHint, 1);
    QPushButton *saveLaunchBtn = new QPushButton(tr("保存启动选项"), this);
    saveLaunchBtn->setObjectName("primaryButton");
    saveLaunchBtn->setCursor(Qt::PointingHandCursor);
    saveRow->addWidget(saveLaunchBtn);
    launchCard->addLayout(saveRow);
    connect(saveLaunchBtn, &QPushButton::clicked, this, &SettingsRustPage::saveLaunchOptions);
    connect(m_serverEdit, &QLineEdit::editingFinished, this, &SettingsRustPage::saveLaunchOptions);
    connect(m_extraArgsEdit, &QLineEdit::editingFinished, this, &SettingsRustPage::saveLaunchOptions);
    connect(m_backupCheck, &CustomCheckBox::toggled, this,
            [this](bool) { saveLaunchOptions(); });

    // ── 实例 ──
    QVBoxLayout *instanceCard = nullptr;
    createCard(tr("实例"), &instanceCard);

    QHBoxLayout *instanceRow = appendRow(
        instanceCard, tr("当前实例"),
        tr("Rust 版的存档、设置、日志都按实例隔离，版本本体共享。"),
        QString(), false);
    m_instanceValue = new QLabel(this);
    m_instanceValue->setObjectName("settingValueLabel");
    m_instanceValue->setMinimumWidth(160);
    m_instanceValue->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    instanceRow->addWidget(m_instanceValue);
    QPushButton *manageInstancesBtn = new QPushButton(tr("管理实例"), this);
    manageInstancesBtn->setObjectName("primaryButton");
    manageInstancesBtn->setCursor(Qt::PointingHandCursor);
    connect(manageInstancesBtn, &QPushButton::clicked, this,
            &SettingsRustPage::manageInstancesRequested);
    instanceRow->addWidget(manageInstancesBtn);

    QHBoxLayout *instanceDirRow = appendRow(
        instanceCard, tr("实例目录"),
        tr("打开当前实例的 HORIZON_HOME（存档、日志、资源包都在里面）。"),
        QString(), true);
    m_instanceDirValue = new QLabel(this);
    m_instanceDirValue->setObjectName("settingValueLabel");
    m_instanceDirValue->setMinimumWidth(200);
    instanceDirRow->addWidget(m_instanceDirValue, 1);
    QPushButton *openInstanceDirBtn = new QPushButton(tr("打开"), this);
    openInstanceDirBtn->setObjectName("primaryButton");
    openInstanceDirBtn->setCursor(Qt::PointingHandCursor);
    instanceDirRow->addWidget(openInstanceDirBtn);
    connect(openInstanceDirBtn, &QPushButton::clicked, this, []() {
        const QString id = HorizonInstanceManager::instance()->activeInstanceId();
        if (id.isEmpty())
            return;
        QDesktopServices::openUrl(
            QUrl::fromLocalFile(HorizonPaths::instanceDir(id)));
    });

    layout->addStretch();
}

void SettingsRustPage::refreshRuntimeInfo()
{
    if (!m_runtimeValue)
        return;
    HorizonRuntimeService *runtime = HorizonRuntimeService::instance();
    if (runtime->isReady()) {
        m_runtimeValue->setText(
            tr("%1（镜像：%2）")
                .arg(runtime->launcherVersion().isEmpty() ? tr("已就绪")
                                                          : runtime->launcherVersion(),
                     HorizonPaths::mirrorBase()));
    } else {
        m_runtimeValue->setText(tr("未安装 / 不可用"));
    }
}

void SettingsRustPage::refreshInstanceInfo()
{
    HorizonInstanceManager *manager = HorizonInstanceManager::instance();
    const HorizonInstance instance = manager->instanceById(manager->activeInstanceId());
    if (instance.id.isEmpty()) {
        if (m_instanceValue)
            m_instanceValue->setText(tr("还没有实例"));
        if (m_instanceDirValue)
            m_instanceDirValue->setText(tr("先在 Rust 版实例管理里新建一个"));
        if (m_serverEdit) m_serverEdit->setEnabled(false);
        if (m_extraArgsEdit) m_extraArgsEdit->setEnabled(false);
        if (m_backupCheck) m_backupCheck->setEnabled(false);
        if (m_launchHint) m_launchHint->setText(tr("先在实例管理里选择一个 Rust 实例"));
        return;
    }

    if (m_instanceValue) {
        m_instanceValue->setText(instance.tag.isEmpty()
                                     ? instance.name
                                     : tr("%1（%2）").arg(instance.name, instance.tag));
    }
    if (m_instanceDirValue)
        m_instanceDirValue->setText(QDir::toNativeSeparators(HorizonPaths::instanceDir(instance.id)));

    if (m_serverEdit) {
        QSignalBlocker serverBlocker(m_serverEdit);
        m_serverEdit->setText(instance.serverAddress);
        m_serverEdit->setEnabled(true);
    }
    if (m_extraArgsEdit) {
        QSignalBlocker argsBlocker(m_extraArgsEdit);
        m_extraArgsEdit->setText(instance.extraArgs);
        m_extraArgsEdit->setEnabled(true);
    }
    if (m_backupCheck) {
        QSignalBlocker backupBlocker(m_backupCheck);
        m_backupCheck->setChecked(instance.autoBackup);
        m_backupCheck->setEnabled(true);
    }
    if (m_launchHint)
        m_launchHint->setText(tr("这些选项只对「%1」生效。").arg(instance.name));
}

void SettingsRustPage::saveLaunchOptions()
{
    HorizonInstanceManager *manager = HorizonInstanceManager::instance();
    const QString id = manager->activeInstanceId();
    if (id.isEmpty())
        return;
    const HorizonInstance instance = manager->instanceById(id);
    if (instance.id.isEmpty())
        return;

    manager->setLaunchOptions(id,
                              m_serverEdit ? m_serverEdit->text() : QString(),
                              m_extraArgsEdit ? m_extraArgsEdit->text() : QString(),
                              m_backupCheck && m_backupCheck->isChecked(),
                              instance.closeAfterLaunch);
    if (m_launchHint)
        m_launchHint->setText(tr("已保存，下次启动「%1」时生效。").arg(instance.name));
}

void SettingsRustPage::loadSettings()
{
    if (m_autoCheckBox) {
        const bool autoCheck =
            SettingsManager::instance()->property("horizon/autoCheckUpdates", true).toBool();
        QSignalBlocker blocker(m_autoCheckBox);
        m_autoCheckBox->setChecked(autoCheck);
    }
    if (m_blockboxMirrorCheck) {
        const bool useMirror =
            SettingsManager::instance()->property("horizon/useBlockboxMirror", true).toBool();
        QSignalBlocker blocker(m_blockboxMirrorCheck);
        m_blockboxMirrorCheck->setChecked(useMirror);
    }
    if (m_mirrorEdit) {
        const QString mirror =
            SettingsManager::instance()->property("horizon/mirrorBase").toString();
        m_mirrorEdit->setText(mirror.isEmpty() ? HorizonPaths::mirrorBase() : mirror);
    }
    if (m_mcDirEdit) {
        m_mcDirEdit->setText(
            SettingsManager::instance()->property("horizon/minecraftDir").toString());
    }
}

void SettingsRustPage::restoreDefaults()
{
    SettingsManager::instance()->setProperty("horizon/autoCheckUpdates", true);
    SettingsManager::instance()->setProperty("horizon/useBlockboxMirror", true);
    SettingsManager::instance()->setProperty("horizon/mirrorBase", QString());
    SettingsManager::instance()->setProperty("horizon/minecraftDir", QString());
    loadSettings();
    refreshInfo();
    NotificationManager::showInfo(this, tr("Rust 版设置已恢复默认值。"));
}
