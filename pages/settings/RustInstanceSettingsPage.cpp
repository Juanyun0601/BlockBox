/**
 * @file   RustInstanceSettingsPage.cpp
 * @brief  Rust 版（Horizon）单个实例设置页实现
 * @author BlockBox Team
 * @date   2026-12-06
 */
#include "RustInstanceSettingsPage.h"

#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QShowEvent>
#include <QSignalBlocker>
#include <QToolButton>
#include <QToolTip>
#include <QUrl>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

#include "components/AppMessageBox.h"
#include "components/CollapsibleSectionCard.h"
#include "components/CustomCheckBox.h"
#include "components/NotificationManager.h"
#include "utils/SettingsManager.h"
#include "utils/horizon/HorizonHealth.h"
#include "utils/horizon/HorizonInstanceManager.h"
#include "utils/horizon/HorizonPaths.h"
#include "utils/horizon/HorizonRuntimeService.h"

namespace {

/** 目录下的子目录数量（不存在时返回 0） */
int countSubdirs(const QString &path)
{
    QDir dir(path);
    if (!dir.exists())
        return 0;
    return dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot).size();
}

/** 目录下的文件数量（不存在时返回 0） */
int countFiles(const QString &path)
{
    QDir dir(path);
    if (!dir.exists())
        return 0;
    return dir.entryList(QDir::Files | QDir::NoDotAndDotDot).size();
}

/** 备份目录里的 zip 数量（按世界分子目录存放） */
int countBackups(const QString &path)
{
    int total = 0;
    QDirIterator it(path, {QStringLiteral("*.zip")}, QDir::Files,
                    QDirIterator::Subdirectories);
    while (it.hasNext())
    {
        it.next();
        ++total;
    }
    return total;
}

/** 后台线程统计实例目录（放在 QtConcurrent 里算，避免大实例卡住界面） */
RustInstanceStats computeStats(const QString &instanceId)
{
    RustInstanceStats stats;
    stats.instanceId = instanceId;
    stats.worlds = HorizonMaintenance::worldCount(instanceId);
    stats.backups = countBackups(HorizonPaths::backupsDir(instanceId));
    stats.resourcePacks = countFiles(HorizonPaths::resourcePacksDir(instanceId))
                          + countSubdirs(HorizonPaths::resourcePacksDir(instanceId));
    stats.mods = countFiles(HorizonPaths::modsDir(instanceId))
                 + countSubdirs(HorizonPaths::modsDir(instanceId));
    stats.bytes = HorizonMaintenance::instanceSize(instanceId);
    return stats;
}

} // namespace

RustInstanceSettingsPage::RustInstanceSettingsPage(QWidget *parent)
    : QWidget(parent)
{
    initUI();

    connect(&m_statsWatcher, &QFutureWatcher<RustInstanceStats>::finished, this,
            &RustInstanceSettingsPage::onStatsCalculated);
    connect(HorizonInstanceManager::instance(), &HorizonInstanceManager::changed, this,
            [this]() {
        // 页不在前台时不必重画，等切回来（showSection）再刷新
        if (isVisible())
            refreshFromManager();
    });
}

RustInstanceSettingsPage::~RustInstanceSettingsPage() = default;

void RustInstanceSettingsPage::setInstanceId(const QString &instanceId)
{
    const bool changed = (m_instanceId != instanceId);
    m_instanceId = instanceId;
    refreshFromManager();
    // 换实例才重算占用：切设置项、改启动参数不必每次都去扫几个 G 的目录
    if (changed)
        refreshStorageStats();
}

void RustInstanceSettingsPage::refreshFromManager()
{
    refreshInstanceInfo();
    refreshTagCombo();
    loadSettings();
}

void RustInstanceSettingsPage::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    // 每次切进「实例设置」重新统计一次，数字不会是上次看过的旧值
    if (!m_instanceId.isEmpty())
        startAsyncStats();
}

void RustInstanceSettingsPage::applyPageFilter(const QString &query)
{
    if (query.isEmpty())
        m_panelFilter.clear();
    else
        m_panelFilter.apply(m_formContent, query);
}

QString RustInstanceSettingsPage::targetInstanceDir() const
{
    if (m_instanceId.isEmpty())
        return QString();
    return HorizonPaths::instanceDir(m_instanceId);
}

QVBoxLayout *RustInstanceSettingsPage::createSettingsCard(QVBoxLayout *parentLayout,
                                                           const QString &title,
                                                           bool startCollapsed)
{
    auto *card = new CollapsibleSectionCard(title, startCollapsed);
    parentLayout->addWidget(card);
    return card->contentLayout();
}

QHBoxLayout *RustInstanceSettingsPage::appendSettingRow(QVBoxLayout *cardLayout,
                                                        const QString &title,
                                                        const QString &desc,
                                                        const QString &help,
                                                        bool isLast)
{
    QFrame *row = new QFrame();
    row->setObjectName("settingRow");
    row->setAttribute(Qt::WA_StyledBackground, true);
    if (isLast)
    {
        row->setProperty("lastRow", true);
    }

    QHBoxLayout *rowLayout = new QHBoxLayout(row);
    rowLayout->setContentsMargins(24, 16, 24, 16);
    rowLayout->setSpacing(20);

    QWidget *info = new QWidget(row);
    info->setObjectName("settingInfo");
    QVBoxLayout *infoLayout = new QVBoxLayout(info);
    infoLayout->setContentsMargins(0, 0, 0, 0);
    infoLayout->setSpacing(4);

    if (!title.isEmpty())
    {
        QHBoxLayout *titleRow = new QHBoxLayout();
        titleRow->setContentsMargins(0, 0, 0, 0);
        titleRow->setSpacing(6);

        QLabel *titleLabel = new QLabel(title, info);
        titleLabel->setObjectName("settingTitle");
        titleRow->addWidget(titleLabel);

        if (!help.isEmpty())
        {
            QToolButton *helpBtn = new QToolButton();
            helpBtn->setText("i");
            helpBtn->setObjectName("helpButton");
            helpBtn->setToolTip(help);
            helpBtn->setCursor(Qt::PointingHandCursor);
            helpBtn->setFixedSize(18, 18);
            connect(helpBtn, &QToolButton::clicked, [help, helpBtn]()
            {
                QToolTip::showText(helpBtn->mapToGlobal(QPoint(helpBtn->width() + 4, -4)),
                                   help, helpBtn, QRect(), 5000);
            });
            titleRow->addWidget(helpBtn);
        }
        titleRow->addStretch();
        infoLayout->addLayout(titleRow);
    }

    if (!desc.isEmpty())
    {
        QLabel *descLabel = new QLabel(desc, info);
        descLabel->setObjectName("settingDesc");
        descLabel->setWordWrap(true);
        infoLayout->addWidget(descLabel);
    }

    rowLayout->addWidget(info, 1);

    cardLayout->addWidget(row);
    return rowLayout;
}

void RustInstanceSettingsPage::initUI()
{
    QVBoxLayout *outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(0, 0, 0, 0);
    outerLayout->setSpacing(0);

    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    QWidget *contentWidget = new QWidget(scrollArea);
    QVBoxLayout *layout = new QVBoxLayout(contentWidget);
    layout->setContentsMargins(24, 8, 24, 24);
    layout->setSpacing(16);
    m_formContent = contentWidget;

    // 顶部工具栏（与 Java 版实例游戏设置页一致）
    QHBoxLayout *toolbar = new QHBoxLayout();
    toolbar->setContentsMargins(0, 0, 0, 0);
    toolbar->setSpacing(8);

    QLabel *titleLabel = new QLabel(tr("实例设置"), contentWidget);
    titleLabel->setObjectName("listTitle");
    toolbar->addWidget(titleLabel);
    toolbar->addStretch();

    QPushButton *resetBtn = new QPushButton(tr("重置"), contentWidget);
    resetBtn->setObjectName("restoreDefaultsBtn");
    QPushButton *saveBtn = new QPushButton(tr("保存设置"), contentWidget);
    saveBtn->setObjectName("saveButton");

    toolbar->addWidget(resetBtn);
    toolbar->addWidget(saveBtn);
    layout->addLayout(toolbar);

    // ── 实例信息 ──
    QVBoxLayout *infoCard = createSettingsCard(layout, tr("实例信息"));

    QHBoxLayout *iconRow = appendSettingRow(infoCard, tr("实例图标"),
                                            tr("显示在实例列表和启动卡片里的图标"));
    m_iconPreview = new QLabel(contentWidget);
    m_iconPreview->setObjectName("instanceIconPreview");
    m_iconPreview->setFixedSize(56, 56);
    m_iconPreview->setAlignment(Qt::AlignCenter);
    QHBoxLayout *iconControl = new QHBoxLayout();
    iconControl->setContentsMargins(0, 0, 0, 0);
    iconControl->setSpacing(8);
    QPushButton *iconChooseBtn = new QPushButton(tr("选择图标"), contentWidget);
    iconChooseBtn->setObjectName("browseBtn");
    QPushButton *iconResetBtn = new QPushButton(tr("恢复默认"), contentWidget);
    iconResetBtn->setObjectName("restoreDefaultsBtn");
    iconControl->addWidget(iconChooseBtn);
    iconControl->addWidget(iconResetBtn);
    iconControl->addStretch();
    iconRow->addWidget(m_iconPreview);
    iconRow->addLayout(iconControl, 2);

    connect(iconChooseBtn, &QPushButton::clicked, this,
            &RustInstanceSettingsPage::chooseInstanceIcon);
    connect(iconResetBtn, &QPushButton::clicked, this,
            &RustInstanceSettingsPage::resetInstanceIcon);

    QHBoxLayout *nameRow = appendSettingRow(infoCard, tr("实例名称"),
                                            tr("显示在顶栏、实例列表和启动记录里的名称"));
    m_nameEdit = new QLineEdit(contentWidget);
    m_nameEdit->setObjectName("instanceNameEdit");
    m_nameEdit->setPlaceholderText(tr("实例名称"));
    m_nameEdit->setClearButtonEnabled(true);
    nameRow->addWidget(m_nameEdit, 2);

    QHBoxLayout *verRow = appendSettingRow(infoCard, tr("游戏版本"), QString());
    m_gameVersionValue = new QLabel(tr("-"), contentWidget);
    m_gameVersionValue->setObjectName("settingValueLabel");
    verRow->addWidget(m_gameVersionValue);

    QHBoxLayout *runtimeRow = appendSettingRow(infoCard, tr("运行时"), QString(), QString(), true);
    m_runtimeValue = new QLabel(tr("-"), contentWidget);
    m_runtimeValue->setObjectName("settingValueLabel");
    m_runtimeValue->setWordWrap(true);
    runtimeRow->addWidget(m_runtimeValue, 1);

    // ── 版本与资源 ──
    QVBoxLayout *buildCard = createSettingsCard(layout, tr("版本与资源"));

    QHBoxLayout *tagRow = appendSettingRow(buildCard, tr("Horizon 版本"),
                                           tr("这个实例使用的游戏版本，换版本不影响存档"));

    QHBoxLayout *tagControlRow = new QHBoxLayout();
    tagControlRow->setContentsMargins(0, 0, 0, 0);
    tagControlRow->setSpacing(8);

    m_tagCombo = new QComboBox(contentWidget);
    m_tagCombo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_tagCombo->setMinimumContentsLength(18);
    connect(m_tagCombo, &QComboBox::currentTextChanged, m_tagCombo,
            [this](const QString &text) { m_tagCombo->setToolTip(text); });

    QPushButton *tagRefreshBtn = new QPushButton(tr("刷新"), contentWidget);
    tagRefreshBtn->setObjectName("refreshBtn");
    QPushButton *openBuildsBtn = new QPushButton(tr("版本与更新"), contentWidget);
    openBuildsBtn->setObjectName("browseBtn");

    tagControlRow->addWidget(m_tagCombo, 1);
    tagControlRow->addWidget(tagRefreshBtn);
    tagControlRow->addWidget(openBuildsBtn);
    tagRow->addLayout(tagControlRow, 2);

    m_tagHint = new QLabel(tr("-"), contentWidget);
    m_tagHint->setObjectName("hintLabel");
    m_tagHint->setWordWrap(true);

    QHBoxLayout *tagHintRow = appendSettingRow(buildCard, QString(), QString());
    tagHintRow->addWidget(m_tagHint, 1);

    QHBoxLayout *mcDirRow = appendSettingRow(
        buildCard, tr("26.3 源目录"),
        tr("准备 Rust 版资源时读取你正版 26.3 的文件，只读进来重建资源，不会改动它。"),
        tr("每个实例可以各自指定；不指定时用设置 → Rust 版里的默认 26.3 文件夹。"), true);

    QHBoxLayout *mcDirControl = new QHBoxLayout();
    mcDirControl->setContentsMargins(0, 0, 0, 0);
    mcDirControl->setSpacing(8);
    m_minecraftDirEdit = new QLineEdit(contentWidget);
    m_minecraftDirEdit->setReadOnly(true);
    m_minecraftDirEdit->setPlaceholderText(tr("还没选择（使用默认 26.3 文件夹）"));
    m_pickMinecraftBtn = new QPushButton(tr("选择"), contentWidget);
    m_pickMinecraftBtn->setObjectName("browseBtn");
    mcDirControl->addWidget(m_minecraftDirEdit, 1);
    mcDirControl->addWidget(m_pickMinecraftBtn);
    mcDirRow->addLayout(mcDirControl, 2);

    // ── 启动设置 ──
    QVBoxLayout *launchCard = createSettingsCard(layout, tr("启动设置"));

    QHBoxLayout *serverRow = appendSettingRow(
        launchCard, tr("启动后进入服务器"),
        tr("填 host:port 时游戏启动后自动连上这台服务器，留空就是单人游戏。"));
    m_serverEdit = new QLineEdit(contentWidget);
    m_serverEdit->setPlaceholderText(QStringLiteral("play.example.com:25565"));
    serverRow->addWidget(m_serverEdit, 2);

    QHBoxLayout *argsRow = appendSettingRow(
        launchCard, tr("额外启动参数"),
        tr("原样透传给游戏本体，多个参数用空格分开；不确定时留空即可。"));
    m_extraArgsEdit = new QLineEdit(contentWidget);
    m_extraArgsEdit->setPlaceholderText(QStringLiteral("--width 1280 --height 720"));
    argsRow->addWidget(m_extraArgsEdit, 2);

    QHBoxLayout *backupRow = appendSettingRow(
        launchCard, tr("启动前自动备份存档"),
        tr("每次启动前把这个实例的存档各备份一份，避免误操作丢档。"),
        tr("存档很大时启动会稍微慢一点；备份保存在实例的 backups 目录。"));
    m_backupCheck = new CustomCheckBox("", contentWidget);
    backupRow->addWidget(m_backupCheck);

    QHBoxLayout *closeRow = appendSettingRow(
        launchCard, tr("启动后自动关闭启动器"),
        tr("游戏启动成功后自动退出方块盒子，游戏本身继续运行。"), QString(), true);
    m_closeLauncherCheck = new CustomCheckBox("", contentWidget);
    closeRow->addWidget(m_closeLauncherCheck);

    // ── 游戏目录 ──
    QVBoxLayout *dirCard = createSettingsCard(layout, tr("游戏目录"));

    QHBoxLayout *dirRow = appendSettingRow(
        dirCard, tr("实例数据目录"),
        tr("这个实例的 HORIZON_HOME：存档、日志、资源包都在里面。"), QString(), true);
    m_dataDirValue = new QLabel(tr("-"), contentWidget);
    m_dataDirValue->setObjectName("settingValueLabel");
    m_dataDirValue->setWordWrap(true);
    m_openDataDirBtn = new QPushButton(tr("打开"), contentWidget);
    m_openDataDirBtn->setObjectName("browseBtn");
    dirRow->addWidget(m_dataDirValue, 1);
    dirRow->addWidget(m_openDataDirBtn);

    // ── 数据与存储 ──
    QVBoxLayout *storageCard = createSettingsCard(layout, tr("数据与存储"));

    QHBoxLayout *worldsRow = appendSettingRow(storageCard, tr("存档"), QString());
    m_worldsValue = new QLabel(tr("--"), contentWidget);
    m_worldsValue->setObjectName("settingValueLabel");
    worldsRow->addWidget(m_worldsValue);

    QHBoxLayout *backupsRow = appendSettingRow(storageCard, tr("本地备份"), QString());
    m_backupsValue = new QLabel(tr("--"), contentWidget);
    m_backupsValue->setObjectName("settingValueLabel");
    backupsRow->addWidget(m_backupsValue);

    QHBoxLayout *rpRow = appendSettingRow(storageCard, tr("资源包"), QString());
    m_resourcePacksValue = new QLabel(tr("--"), contentWidget);
    m_resourcePacksValue->setObjectName("settingValueLabel");
    rpRow->addWidget(m_resourcePacksValue);

    QHBoxLayout *modsRow = appendSettingRow(storageCard, tr("模组"), QString());
    m_modsValue = new QLabel(tr("--"), contentWidget);
    m_modsValue->setObjectName("settingValueLabel");
    modsRow->addWidget(m_modsValue);

    QHBoxLayout *sizeRow = appendSettingRow(storageCard, tr("占用空间"), QString(), QString(), true);
    m_sizeValue = new QLabel(tr("--"), contentWidget);
    m_sizeValue->setObjectName("settingValueLabel");
    sizeRow->addWidget(m_sizeValue);

    m_rescanBtn = new QPushButton(tr("重新统计"), contentWidget);
    m_rescanBtn->setObjectName("refreshBtn");

    layout->addStretch();
    layout->addWidget(m_rescanBtn, 0, Qt::AlignRight);

    // ── 信号 ──
    connect(tagRefreshBtn, &QPushButton::clicked, this, &RustInstanceSettingsPage::refreshTagCombo);
    connect(openBuildsBtn, &QPushButton::clicked, this,
            &RustInstanceSettingsPage::manageBuildsRequested);
    connect(m_pickMinecraftBtn, &QPushButton::clicked, this,
            &RustInstanceSettingsPage::chooseMinecraftDir);
    connect(m_rescanBtn, &QPushButton::clicked, this,
            &RustInstanceSettingsPage::startAsyncStats);

    connect(m_openDataDirBtn, &QPushButton::clicked, this, [this]() {
        const QString dir = targetInstanceDir();
        if (!dir.isEmpty() && QDir(dir).exists())
            QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
    });

    connect(m_tagCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int) {
        if (m_loading || m_instanceId.isEmpty())
            return;
        const QString tag = m_tagCombo->currentData().toString();
        if (tag.isEmpty())
            return;
        HorizonInstanceManager *manager = HorizonInstanceManager::instance();
        const HorizonInstance instance = manager->instanceById(m_instanceId);
        if (instance.id.isEmpty() || tag == instance.tag)
            return;
        manager->setInstanceTag(m_instanceId, tag, true);
        emit settingChanged();
    });

    connect(m_nameEdit, &QLineEdit::editingFinished, this,
            &RustInstanceSettingsPage::commitInstanceName);

    connect(m_serverEdit, &QLineEdit::editingFinished, this,
            &RustInstanceSettingsPage::saveLaunchOptions);
    connect(m_extraArgsEdit, &QLineEdit::editingFinished, this,
            &RustInstanceSettingsPage::saveLaunchOptions);
    connect(m_backupCheck, &CustomCheckBox::toggled, this,
            [this](bool) { saveLaunchOptions(); });
    connect(m_closeLauncherCheck, &CustomCheckBox::toggled, this,
            [this](bool) { saveLaunchOptions(); });

    connect(resetBtn, &QPushButton::clicked, this,
            &RustInstanceSettingsPage::restoreDefaults);
    connect(saveBtn, &QPushButton::clicked, this, [this]() {
        // 把还没提交的输入一起落盘，再给一句反馈
        commitInstanceName();
        saveLaunchOptions();
        NotificationManager::showSuccess(this, tr("设置已保存。"));
    });

    scrollArea->setWidget(contentWidget);
    outerLayout->addWidget(scrollArea);
}

void RustInstanceSettingsPage::refreshInstanceInfo()
{
    HorizonInstanceManager *manager = HorizonInstanceManager::instance();
    const HorizonInstance instance = manager->instanceById(m_instanceId);
    const bool hasInstance = !instance.id.isEmpty();

    if (m_nameEdit)
    {
        m_nameEdit->setEnabled(hasInstance);
        m_nameEdit->setPlaceholderText(hasInstance ? tr("实例名称")
                                                  : tr("先在「实例管理」里新建一个 Rust 版实例"));
        // 正在输入时不要被刷新打断
        if (!m_nameEdit->hasFocus())
        {
            QSignalBlocker blocker(m_nameEdit);
            m_nameEdit->setText(hasInstance ? instance.name : QString());
        }
    }

    m_iconPath = hasInstance ? instance.iconPath : QString();
    updateIconPreview();

    if (m_gameVersionValue)
    {
        m_gameVersionValue->setText(hasInstance && !instance.tag.isEmpty()
                                        ? HorizonPaths::gameVersionOfTag(instance.tag)
                                        : tr("-"));
    }

    if (m_runtimeValue)
    {
        HorizonRuntimeService *runtime = HorizonRuntimeService::instance();
        QString runtimeText = tr("未安装 / 不可用");
        if (runtime->isReady())
        {
            runtimeText = runtime->launcherVersion().isEmpty()
                              ? tr("Horizon 已就绪")
                              : tr("Horizon %1").arg(runtime->launcherVersion());
        }
        if (hasInstance && !instance.tag.isEmpty())
            runtimeText = tr("%1（实例版本 %2）").arg(runtimeText, instance.tag);
        m_runtimeValue->setText(runtimeText);
    }

    if (m_dataDirValue)
    {
        const QString dir = targetInstanceDir();
        m_dataDirValue->setText(dir.isEmpty() ? tr("-") : QDir::toNativeSeparators(dir));
        if (m_openDataDirBtn)
            m_openDataDirBtn->setEnabled(!dir.isEmpty() && QDir(dir).exists());
    }

    const bool enabled = hasInstance;
    if (m_serverEdit)
        m_serverEdit->setEnabled(enabled);
    if (m_extraArgsEdit)
        m_extraArgsEdit->setEnabled(enabled);
    if (m_backupCheck)
        m_backupCheck->setEnabled(enabled);
    if (m_closeLauncherCheck)
        m_closeLauncherCheck->setEnabled(enabled);
    if (m_pickMinecraftBtn)
        m_pickMinecraftBtn->setEnabled(enabled);
    if (m_rescanBtn)
        m_rescanBtn->setEnabled(enabled);
}

void RustInstanceSettingsPage::refreshTagCombo()
{
    if (!m_tagCombo)
        return;

    HorizonInstanceManager *manager = HorizonInstanceManager::instance();
    const HorizonInstance instance = manager->instanceById(m_instanceId);
    const QStringList installed = HorizonPaths::installedTags();

    QSignalBlocker blocker(m_tagCombo);
    m_tagCombo->clear();

    if (instance.id.isEmpty())
    {
        m_tagCombo->addItem(tr("还没有实例"), QString());
        m_tagCombo->setEnabled(false);
        if (m_tagHint)
            m_tagHint->setText(tr("先在「实例管理」里新建一个 Rust 版实例，设置才能生效。"));
        if (m_minecraftDirEdit)
        {
            m_minecraftDirEdit->clear();
            m_minecraftDirEdit->setEnabled(false);
        }
        return;
    }

    for (const QString &tag : installed)
        m_tagCombo->addItem(tag, tag);

    // 实例绑定的版本可能已被删掉：仍然列出来，让用户看得见现状
    if (!instance.tag.isEmpty() && !installed.contains(instance.tag))
        m_tagCombo->insertItem(0, tr("%1（未安装）").arg(instance.tag), instance.tag);

    if (m_tagCombo->count() == 0)
        m_tagCombo->addItem(tr("还没有安装任何版本"), QString());

    const int index = m_tagCombo->findData(instance.tag);
    if (index >= 0)
        m_tagCombo->setCurrentIndex(index);
    m_tagCombo->setEnabled(true);

    if (m_tagHint)
    {
        QStringList parts;
        if (instance.tag.isEmpty())
        {
            parts << tr("还没有绑定版本，先去「版本与更新」装一个");
        }
        else if (!HorizonPaths::isTagInstalled(instance.tag))
        {
            parts << tr("这个版本还没装到本机");
        }
        else if (!HorizonPaths::isTagPrepared(instance.tag))
        {
            parts << tr("版本已装好，但还没准备资源（要用你自己的 26.3 准备一次）");
        }
        else if (!HorizonPaths::hasTagSounds(instance.tag))
        {
            parts << tr("资源已准备，但缺少音效文件，建议重新准备一次");
        }
        else
        {
            parts << tr("版本已就绪，可以启动");
        }
        if (!instance.previousTag.isEmpty())
            parts << tr("上一版：%1（可在「版本与更新」一键回滚）").arg(instance.previousTag);
        m_tagHint->setText(parts.join(tr("；")));
    }

    if (m_minecraftDirEdit)
    {
        QString dir = instance.minecraftDir;
        if (dir.isEmpty())
            dir = SettingsManager::instance()->property("horizon/minecraftDir").toString();
        m_minecraftDirEdit->setText(dir.isEmpty() ? QString() : QDir::toNativeSeparators(dir));
        m_minecraftDirEdit->setToolTip(QDir::toNativeSeparators(dir));
        m_minecraftDirEdit->setEnabled(true);
    }
}

void RustInstanceSettingsPage::loadSettings()
{
    m_loading = true;

    auto syncEdit = [](QLineEdit *edit, const QString &value) {
        if (!edit || edit->hasFocus() || edit->text() == value)
            return;
        QSignalBlocker blocker(edit);
        edit->setText(value);
    };
    auto syncCheck = [](CustomCheckBox *check, bool value) {
        if (!check || check->hasFocus() || check->isChecked() == value)
            return;
        QSignalBlocker blocker(check);
        check->setChecked(value);
    };

    const HorizonInstance instance =
        HorizonInstanceManager::instance()->instanceById(m_instanceId);
    syncEdit(m_serverEdit, instance.serverAddress);
    syncEdit(m_extraArgsEdit, instance.extraArgs);
    syncCheck(m_backupCheck, instance.autoBackup);
    syncCheck(m_closeLauncherCheck, instance.closeAfterLaunch);

    m_loading = false;
}

void RustInstanceSettingsPage::commitInstanceName()
{
    if (m_loading || m_instanceId.isEmpty() || !m_nameEdit)
        return;

    HorizonInstanceManager *manager = HorizonInstanceManager::instance();
    const HorizonInstance instance = manager->instanceById(m_instanceId);
    if (instance.id.isEmpty())
        return;

    const QString text = m_nameEdit->text().trimmed();
    if (text.isEmpty())
    {
        // 空名字不合法：恢复原名，不写坏 meta.json
        QSignalBlocker blocker(m_nameEdit);
        m_nameEdit->setText(instance.name);
        return;
    }
    if (text == instance.name)
        return;

    if (manager->renameInstance(m_instanceId, text))
    {
        emit instanceInfoChanged(m_instanceId);
        emit settingChanged();
    }
}

void RustInstanceSettingsPage::saveLaunchOptions()
{
    if (m_loading || m_instanceId.isEmpty())
        return;

    HorizonInstanceManager *manager = HorizonInstanceManager::instance();
    const HorizonInstance instance = manager->instanceById(m_instanceId);
    if (instance.id.isEmpty())
        return;

    const QString server = m_serverEdit ? m_serverEdit->text().trimmed() : QString();
    const QString args = m_extraArgsEdit ? m_extraArgsEdit->text().trimmed() : QString();
    const bool backup = m_backupCheck && m_backupCheck->isChecked();
    const bool closeAfter = m_closeLauncherCheck && m_closeLauncherCheck->isChecked();

    // 值没变就不写 meta.json（否则每次刷新都会触发一次落盘与重画）
    if (server == instance.serverAddress && args == instance.extraArgs
        && backup == instance.autoBackup && closeAfter == instance.closeAfterLaunch)
    {
        return;
    }

    if (manager->setLaunchOptions(m_instanceId, server, args, backup, closeAfter))
        emit settingChanged();
}

void RustInstanceSettingsPage::restoreDefaults()
{
    if (m_instanceId.isEmpty())
        return;

    HorizonInstanceManager *manager = HorizonInstanceManager::instance();
    if (!manager->contains(m_instanceId))
        return;

    resetInstanceIcon();
    manager->setLaunchOptions(m_instanceId, QString(), QString(), false, false);
    manager->setInstanceMinecraftDir(m_instanceId, QString());

    refreshInstanceInfo();
    refreshTagCombo();
    loadSettings();
    refreshStorageStats();
    emit settingChanged();
    NotificationManager::showInfo(this, tr("已恢复默认设置；实例名称与版本保持不变。"));
}

void RustInstanceSettingsPage::refreshStorageStats()
{
    if (m_instanceId.isEmpty())
    {
        if (m_worldsValue) m_worldsValue->setText(tr("-"));
        if (m_backupsValue) m_backupsValue->setText(tr("-"));
        if (m_resourcePacksValue) m_resourcePacksValue->setText(tr("-"));
        if (m_modsValue) m_modsValue->setText(tr("-"));
        if (m_sizeValue) m_sizeValue->setText(tr("-"));
        return;
    }
    startAsyncStats();
}

void RustInstanceSettingsPage::startAsyncStats()
{
    if (m_instanceId.isEmpty())
        return;
    if (m_statsWatcher.isRunning())
        return;

    const QString id = m_instanceId;
    if (m_worldsValue) m_worldsValue->setText(tr("统计中…"));
    if (m_backupsValue) m_backupsValue->setText(tr("统计中…"));
    if (m_resourcePacksValue) m_resourcePacksValue->setText(tr("统计中…"));
    if (m_modsValue) m_modsValue->setText(tr("统计中…"));
    if (m_sizeValue) m_sizeValue->setText(tr("统计中…"));

    m_statsWatcher.setFuture(QtConcurrent::run([id]() { return computeStats(id); }));
}

void RustInstanceSettingsPage::onStatsCalculated()
{
    if (!m_statsWatcher.isFinished())
        return;

    const RustInstanceStats stats = m_statsWatcher.result();
    // 统计期间切换了实例：这份结果已经不对应当前页面，丢掉
    if (stats.instanceId != m_instanceId)
        return;

    if (m_worldsValue)
        m_worldsValue->setText(QString::number(stats.worlds));
    if (m_backupsValue)
        m_backupsValue->setText(QString::number(stats.backups));
    if (m_resourcePacksValue)
        m_resourcePacksValue->setText(QString::number(stats.resourcePacks));
    if (m_modsValue)
        m_modsValue->setText(QString::number(stats.mods));
    if (m_sizeValue)
        m_sizeValue->setText(HorizonPaths::humanSize(stats.bytes));
}

void RustInstanceSettingsPage::chooseMinecraftDir()
{
    if (m_instanceId.isEmpty())
        return;

    const QString current = m_minecraftDirEdit ? m_minecraftDirEdit->text() : QString();
    const QString dir = QFileDialog::getExistingDirectory(
        this, tr("选择包含 26.3 的游戏文件夹"), current);
    if (dir.isEmpty())
        return;

    if (!QFileInfo(dir + QStringLiteral("/versions")).isDir())
    {
        const AppMessageBox::StandardButton reply = AppMessageBox::question(
            this, tr("这个文件夹对吗？"),
            tr("这个文件夹里没有 versions 目录，看起来不像《我的世界》的游戏目录。\n"
               "仍然要用它准备资源吗？"),
            AppMessageBox::Yes | AppMessageBox::No, AppMessageBox::No);
        if (reply != AppMessageBox::Yes)
            return;
    }

    HorizonInstanceManager::instance()->setInstanceMinecraftDir(m_instanceId, dir);
    refreshTagCombo();
    emit settingChanged();
}

void RustInstanceSettingsPage::chooseInstanceIcon()
{
    if (m_instanceId.isEmpty())
        return;

    const QString instanceDir = targetInstanceDir();
    const QString iconFile = QFileDialog::getOpenFileName(
        this, tr("选择实例图标"), instanceDir,
        tr("图片文件 (*.png *.jpg *.jpeg *.ico *.webp *.svg)"));
    if (iconFile.isEmpty())
        return;

    // 复制到实例目录，图标跟着实例走（换机器、迁移都能带走）
    QDir().mkpath(instanceDir);
    const QString ext = QFileInfo(iconFile).suffix().toLower();
    QString dstPath = instanceDir + QStringLiteral("/instanceIcon")
                      + (ext.isEmpty() ? QStringLiteral(".png") : QLatin1Char('.') + ext);
    QFile::remove(dstPath);
    if (!QFile::copy(iconFile, dstPath))
        dstPath = iconFile; // 复制失败（跨盘 / 权限）时直接用源文件

    m_iconPath = dstPath;
    HorizonInstanceManager::instance()->setInstanceIcon(m_instanceId, m_iconPath);
    updateIconPreview();
    emit instanceInfoChanged(m_instanceId);
    emit settingChanged();
}

void RustInstanceSettingsPage::resetInstanceIcon()
{
    if (m_instanceId.isEmpty())
        return;

    // 只删复制进实例目录的那份，用户自己选的原图不动
    const QString instanceDir = targetInstanceDir();
    if (!m_iconPath.isEmpty() && m_iconPath.startsWith(instanceDir))
        QFile::remove(m_iconPath);

    m_iconPath.clear();
    HorizonInstanceManager::instance()->setInstanceIcon(m_instanceId, QString());
    updateIconPreview();
    emit instanceInfoChanged(m_instanceId);
    emit settingChanged();
}

void RustInstanceSettingsPage::updateIconPreview()
{
    if (!m_iconPreview)
        return;

    if (!m_iconPath.isEmpty() && QFile::exists(m_iconPath))
    {
        const QPixmap pixmap(m_iconPath);
        if (!pixmap.isNull())
        {
            m_iconPreview->setPixmap(
                pixmap.scaled(56, 56, Qt::KeepAspectRatio, Qt::SmoothTransformation));
            return;
        }
    }

    const HorizonInstance instance =
        HorizonInstanceManager::instance()->instanceById(m_instanceId);
    m_iconPreview->setPixmap(QPixmap());
    m_iconPreview->setText(instance.name.isEmpty() ? tr("R") : instance.name.left(1).toUpper());
}
