/**
 * @file   RustInstanceSettingsPage.cpp
 * @brief  Rust 版（Horizon）单个实例设置页实现
 * @author BlockBox Team
 * @date   2026-12-06
 */
#include "RustInstanceSettingsPage.h"

#include <QApplication>
#include <QClipboard>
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
#include <QLayout>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QShowEvent>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QTimer>
#include <QToolButton>
#include <QToolTip>
#include <QUrl>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

#include <functional>

#include "components/AppMessageBox.h"
#include "components/CollapsibleSectionCard.h"
#include "components/CustomCheckBox.h"
#include "components/NotificationManager.h"
#include "utils/QuickLaunchManager.h"
#include "utils/SettingsManager.h"
#include "utils/horizon/HorizonHealth.h"
#include "utils/horizon/HorizonInstanceManager.h"
#include "utils/horizon/HorizonPaths.h"
#include "utils/horizon/HorizonRuntimeService.h"
#include "utils/horizon/HorizonSession.h"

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

/** 后台把实例里的全部存档各备份一份 */
QString backupAllWorldsStatic(const QString &instanceId, int *backedUpWorlds)
{
    int done = 0;
    QStringList errors;
    for (const QString &world : HorizonMaintenance::worldNames(instanceId)) {
        QString error;
        if (HorizonMaintenance::backupWorld(instanceId, world, QObject::tr("实例设置手动备份"),
                                            nullptr, &error)) {
            ++done;
        } else {
            errors << QStringLiteral("%1：%2").arg(world, error);
        }
    }
    if (backedUpWorlds)
        *backedUpWorlds = done;
    return errors.join(QLatin1Char('\n'));
}

/** 每个世界只保留最近 keepCount 份备份，返回删掉的文件数 */
int pruneOldBackups(const QString &instanceId, int keepCount)
{
    int removed = 0;
    const QDir root(HorizonPaths::backupsDir(instanceId));
    if (!root.exists())
        return 0;
    for (const QString &worldDir : root.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        const QDir dir(root.filePath(worldDir));
        QFileInfoList zips = dir.entryInfoList({QStringLiteral("*.zip")},
                                               QDir::Files, QDir::Time); // 新的在前
        for (int i = keepCount; i < zips.size(); ++i) {
            if (QFile::remove(zips.at(i).absoluteFilePath()))
                ++removed;
        }
    }
    return removed;
}

/** 启动后自动进的服务器地址：主机名 / IPv4 / [IPv6]，可选端口 */
bool looksLikeServerAddress(const QString &text)
{
    static const QRegularExpression re(
        QStringLiteral(R"(^(?:[A-Za-z0-9._-]+|\[[0-9A-Fa-f:]+\])(?::\d{1,5})?$)"));
    return re.match(text.trimmed()).hasMatch();
}

/** 把 host[:port] 拆成主机与端口（默认 25565）；格式不对返回 false */
bool splitServerAddress(const QString &text, QString *host, quint16 *port)
{
    const QString value = text.trimmed();
    if (!looksLikeServerAddress(value))
        return false;

    QString hostPart = value;
    quint16 portPart = 25565;
    if (value.startsWith(QLatin1Char('[')))
    {
        const int close = value.indexOf(QLatin1Char(']'));
        if (close <= 0)
            return false;
        hostPart = value.left(close + 1);
        const QString rest = value.mid(close + 1);
        if (!rest.isEmpty())
        {
            if (!rest.startsWith(QLatin1Char(':')))
                return false;
            bool ok = false;
            const uint parsed = rest.mid(1).toUInt(&ok);
            if (!ok || parsed == 0 || parsed > 65535)
                return false;
            portPart = static_cast<quint16>(parsed);
        }
    }
    else
    {
        const int colon = value.lastIndexOf(QLatin1Char(':'));
        if (colon > 0)
        {
            bool ok = false;
            const uint parsed = value.mid(colon + 1).toUInt(&ok);
            if (!ok || parsed == 0 || parsed > 65535)
                return false;
            hostPart = value.left(colon);
            portPart = static_cast<quint16>(parsed);
        }
    }

    if (hostPart.isEmpty())
        return false;
    if (host)
        *host = hostPart;
    if (port)
        *port = portPart;
    return true;
}

} // namespace

RustInstanceSettingsPage::RustInstanceSettingsPage(QWidget *parent)
    : QWidget(parent)
{
    initUI();

    connect(&m_statsWatcher, &QFutureWatcher<RustInstanceStats>::finished, this,
            &RustInstanceSettingsPage::onStatsCalculated);
    connect(&m_backupWatcher, &QFutureWatcher<QString>::finished, this,
            &RustInstanceSettingsPage::onBackupFinished);
    connect(HorizonInstanceManager::instance(), &HorizonInstanceManager::changed, this,
            [this]() {
        // 页不在前台时不必重画，等切回来（showSection）再刷新
        if (isVisible())
            refreshFromManager();
    });
    // 在角色页换了启动身份，回来时这一行要跟着变
    connect(HorizonSession::instance(), &HorizonSession::accountChanged, this, [this]() {
        if (isVisible())
            refreshLaunchIdentity();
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

void RustInstanceSettingsPage::setCompactMode(bool compact)
{
    // 小窗模式是一次性的布局切换：把「左边说明、右边控件」的设置行改成上下排列，
    // 否则 450px 宽的实例助手里右侧的下拉框 / 输入框 / 按钮会被挤出可视区域。
    if (!compact || m_compact)
        return;
    m_compact = true;
    if (!m_formContent)
        return;
    if (QVBoxLayout *layout = qobject_cast<QVBoxLayout *>(m_formContent->layout())) {
        layout->setContentsMargins(12, 8, 12, 16);
    }

    const QList<QFrame *> rows =
        m_formContent->findChildren<QFrame *>(QStringLiteral("settingRow"));
    for (QFrame *row : rows) {
        QHBoxLayout *rowLayout = qobject_cast<QHBoxLayout *>(row->layout());
        if (!rowLayout)
            continue;

        QList<QLayoutItem *> items;
        while (QLayoutItem *item = rowLayout->takeAt(0))
            items.append(item);
        delete rowLayout;

        QVBoxLayout *stacked = new QVBoxLayout(row);
        stacked->setContentsMargins(14, 12, 14, 12);
        stacked->setSpacing(8);

        // 嵌套的横排（比如「选择图标 / 恢复默认」两个按钮）在窄窗里拆成逐个控件，
        // 按原顺序竖着排下去，避免仍被横向挤出可视区域。
        QList<QWidget *> controls;
        std::function<void(QLayout *, QList<QWidget *> &)> collectWidgets =
            [&collectWidgets](QLayout *layout, QList<QWidget *> &out) {
                while (QLayoutItem *item = layout->takeAt(0)) {
                    if (QWidget *widget = item->widget()) {
                        out.append(widget);
                    } else if (QLayout *childLayout = item->layout()) {
                        collectWidgets(childLayout, out);
                    }
                    delete item;
                }
            };

        for (QLayoutItem *item : items) {
            if (QWidget *widget = item->widget()) {
                if (widget->objectName() == QStringLiteral("settingInfo"))
                    stacked->addWidget(widget);
                else
                    controls.append(widget);
                delete item;
            } else if (QLayout *childLayout = item->layout()) {
                collectWidgets(childLayout, controls);
                delete item;
            } else {
                delete item;
            }
        }
        for (QWidget *widget : controls) {
            widget->setSizePolicy(QSizePolicy::Expanding, widget->sizePolicy().verticalPolicy());
            stacked->addWidget(widget);
        }
    }
}

void RustInstanceSettingsPage::refreshFromManager()
{
    refreshInstanceInfo();
    refreshTagCombo();
    loadSettings();
    refreshStateRows();
    refreshLaunchIdentity();
    updateServerHint();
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

    QHBoxLayout *runtimeRow = appendSettingRow(infoCard, tr("运行时"), QString());
    m_runtimeValue = new QLabel(tr("-"), contentWidget);
    m_runtimeValue->setObjectName("settingValueLabel");
    m_runtimeValue->setWordWrap(true);
    runtimeRow->addWidget(m_runtimeValue, 1);

    QHBoxLayout *stateRow = appendSettingRow(infoCard, tr("实例状态"),
                                             tr("版本、资源准备与运行时的整体情况"));
    m_stateValue = new QLabel(tr("-"), contentWidget);
    m_stateValue->setObjectName("settingValueLabel");
    stateRow->addWidget(m_stateValue);

    QHBoxLayout *createdRow = appendSettingRow(infoCard, tr("创建时间"), QString());
    m_createdValue = new QLabel(tr("-"), contentWidget);
    m_createdValue->setObjectName("settingValueLabel");
    createdRow->addWidget(m_createdValue);

    QHBoxLayout *playedRow = appendSettingRow(infoCard, tr("上次游玩"), QString(), QString(),
                                              true);
    m_lastPlayedValue = new QLabel(tr("-"), contentWidget);
    m_lastPlayedValue->setObjectName("settingValueLabel");
    playedRow->addWidget(m_lastPlayedValue);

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

    QWidget *tagHintWrap = new QWidget(contentWidget);
    QHBoxLayout *tagHintWrapLayout = new QHBoxLayout(tagHintWrap);
    tagHintWrapLayout->setContentsMargins(24, 0, 24, 12);
    tagHintWrapLayout->setSpacing(0);
    tagHintWrapLayout->addWidget(m_tagHint, 1);
    buildCard->addWidget(tagHintWrap);

    QHBoxLayout *mcDirRow = appendSettingRow(
        buildCard, tr("26.3 源目录"),
        tr("准备 Rust 版资源时读取你正版 26.3 的文件，只读进来重建资源，不会改动它。"),
        tr("每个实例可以各自指定；不指定时用设置 → Rust 版里的默认 26.3 文件夹。"));

    QHBoxLayout *mcDirControl = new QHBoxLayout();
    mcDirControl->setContentsMargins(0, 0, 0, 0);
    mcDirControl->setSpacing(8);
    m_minecraftDirEdit = new QLineEdit(contentWidget);
    m_minecraftDirEdit->setReadOnly(true);
    m_minecraftDirEdit->setPlaceholderText(tr("还没选择（使用默认 26.3 文件夹）"));
    m_pickMinecraftBtn = new QPushButton(tr("选择"), contentWidget);
    m_pickMinecraftBtn->setObjectName("browseBtn");
    m_clearMinecraftBtn = new QPushButton(tr("清除"), contentWidget);
    m_clearMinecraftBtn->setObjectName("restoreDefaultsBtn");
    mcDirControl->addWidget(m_minecraftDirEdit, 1);
    mcDirControl->addWidget(m_pickMinecraftBtn);
    mcDirControl->addWidget(m_clearMinecraftBtn);
    mcDirRow->addLayout(mcDirControl, 2);

    // 实例级的版本维护：升级、回滚、体检、重新准备资源都在这一排
    QHBoxLayout *maintainRow = appendSettingRow(
        buildCard, tr("版本维护"),
        tr("升级会保留旧版本随时回滚；换版本、重新准备资源都不会动存档。"));

    QHBoxLayout *maintainControl = new QHBoxLayout();
    maintainControl->setContentsMargins(0, 0, 0, 0);
    maintainControl->setSpacing(8);
    m_upgradeBtn = new QPushButton(tr("升级到最新版"), contentWidget);
    m_upgradeBtn->setObjectName("browseBtn");
    m_rollbackBtn = new QPushButton(tr("回滚上一版"), contentWidget);
    m_rollbackBtn->setObjectName("browseBtn");
    m_healthBtn = new QPushButton(tr("启动前体检"), contentWidget);
    m_healthBtn->setObjectName("browseBtn");
    m_prepareBtn = new QPushButton(tr("重新准备资源"), contentWidget);
    m_prepareBtn->setObjectName("browseBtn");
    maintainControl->addWidget(m_upgradeBtn);
    maintainControl->addWidget(m_rollbackBtn);
    maintainControl->addWidget(m_healthBtn);
    maintainControl->addWidget(m_prepareBtn);
    maintainControl->addStretch();
    maintainRow->addLayout(maintainControl, 2);

    // 升级 / 下载进度：平时收起，从外面开始升级时才出现
    m_upgradeProgressRow = new QWidget(contentWidget);
    QHBoxLayout *progressRow = new QHBoxLayout(m_upgradeProgressRow);
    progressRow->setContentsMargins(24, 0, 24, 12);
    progressRow->setSpacing(12);
    m_upgradeProgressLabel = new QLabel(contentWidget);
    m_upgradeProgressLabel->setObjectName("hintLabel");
    m_upgradeProgressLabel->setWordWrap(true);
    m_upgradeProgressBar = new QProgressBar(contentWidget);
    m_upgradeProgressBar->setFixedWidth(220);
    m_upgradeProgressBar->setTextVisible(false);
    m_upgradeProgressBar->setRange(0, 0);
    progressRow->addWidget(m_upgradeProgressLabel, 1);
    progressRow->addWidget(m_upgradeProgressBar);
    buildCard->addWidget(m_upgradeProgressRow);
    m_upgradeProgressRow->hide();

    // ── 启动设置 ──
    QVBoxLayout *launchCard = createSettingsCard(layout, tr("启动设置"));

    QHBoxLayout *serverRow = appendSettingRow(
        launchCard, tr("启动后进入服务器"),
        tr("填 host:port 时游戏启动后自动连上这台服务器，留空就是单人游戏。"));
    m_serverEdit = new QLineEdit(contentWidget);
    m_serverEdit->setObjectName("instanceServerEdit");
    m_serverEdit->setPlaceholderText(QStringLiteral("play.example.com:25565"));
    serverRow->addWidget(m_serverEdit, 2);

    m_serverShortcutBtn = new QPushButton(tr("发送快捷启动到桌面"), contentWidget);
    m_serverShortcutBtn->setObjectName("browseBtn");
    m_serverShortcutBtn->setToolTip(tr("在桌面生成这台服务器的快捷启动，双击直接启动并连接"));
    connect(m_serverShortcutBtn, &QPushButton::clicked, this,
            &RustInstanceSettingsPage::sendServerShortcut);
    serverRow->addWidget(m_serverShortcutBtn);

    m_serverHint = new QLabel(tr("留空就是单人游戏；填了地址会在启动后自动连上去。"),
                              contentWidget);
    m_serverHint->setObjectName("hintLabel");
    m_serverHint->setWordWrap(true);
    QWidget *serverHintWrap = new QWidget(contentWidget);
    QHBoxLayout *serverHintWrapLayout = new QHBoxLayout(serverHintWrap);
    serverHintWrapLayout->setContentsMargins(24, 0, 24, 12);
    serverHintWrapLayout->setSpacing(0);
    serverHintWrapLayout->addWidget(m_serverHint, 1);
    launchCard->addWidget(serverHintWrap);

    QHBoxLayout *argsRow = appendSettingRow(
        launchCard, tr("额外启动参数"),
        tr("原样透传给游戏本体，多个参数用空格分开；不确定时留空即可。"));
    m_extraArgsEdit = new QLineEdit(contentWidget);
    m_extraArgsEdit->setObjectName("instanceExtraArgsEdit");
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
        tr("游戏启动成功后自动退出方块盒子，游戏本身继续运行。"));
    m_closeLauncherCheck = new CustomCheckBox("", contentWidget);
    closeRow->addWidget(m_closeLauncherCheck);

    QHBoxLayout *identityRow = appendSettingRow(
        launchCard, tr("启动身份"),
        tr("这次用哪个角色进游戏；微软正版走 Horizon 的正版校验，离线 / 第三方角色直接进。"),
        QString(), true);
    m_identityValue = new QLabel(tr("-"), contentWidget);
    m_identityValue->setObjectName("settingValueLabel");
    m_identityValue->setWordWrap(true);
    QPushButton *accountBtn = new QPushButton(tr("去角色页"), contentWidget);
    accountBtn->setObjectName("browseBtn");
    connect(accountBtn, &QPushButton::clicked, this,
            &RustInstanceSettingsPage::accountRequested);
    identityRow->addWidget(m_identityValue, 1);
    identityRow->addWidget(accountBtn);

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

    auto addValueRow = [&](const QString &title, QLabel **value,
                           const std::function<QString()> &pathFn, bool last = false) {
        QHBoxLayout *row = appendSettingRow(storageCard, title, QString(), QString(), last);
        *value = new QLabel(tr("--"), contentWidget);
        (*value)->setObjectName("settingValueLabel");
        row->addWidget(*value);
        QPushButton *openBtn = new QPushButton(tr("打开"), contentWidget);
        openBtn->setObjectName("browseBtn");
        connect(openBtn, &QPushButton::clicked, this, [this, pathFn]() {
            openSubDir(pathFn());
        });
        row->addWidget(openBtn);
    };

    addValueRow(tr("存档"), &m_worldsValue,
                [this]() { return HorizonPaths::savesDir(m_instanceId); });
    addValueRow(tr("本地备份"), &m_backupsValue,
                [this]() { return HorizonPaths::backupsDir(m_instanceId); });
    addValueRow(tr("资源包"), &m_resourcePacksValue,
                [this]() { return HorizonPaths::resourcePacksDir(m_instanceId); });
    addValueRow(tr("模组"), &m_modsValue,
                [this]() { return HorizonPaths::modsDir(m_instanceId); });
    addValueRow(tr("占用空间"), &m_sizeValue,
                [this]() { return targetInstanceDir(); });

    QHBoxLayout *backupToolRow = appendSettingRow(
        storageCard, tr("备份工具"),
        tr("一键备份这个实例的全部存档；清理只保留每个世界最近 3 份。"), QString(), true);
    QHBoxLayout *backupToolControl = new QHBoxLayout();
    backupToolControl->setContentsMargins(0, 0, 0, 0);
    backupToolControl->setSpacing(8);
    m_backupAllBtn = new QPushButton(tr("备份全部存档"), contentWidget);
    m_backupAllBtn->setObjectName("browseBtn");
    m_cleanupBackupsBtn = new QPushButton(tr("清理旧备份"), contentWidget);
    m_cleanupBackupsBtn->setObjectName("restoreDefaultsBtn");
    backupToolControl->addWidget(m_backupAllBtn);
    backupToolControl->addWidget(m_cleanupBackupsBtn);
    backupToolControl->addStretch();
    backupToolRow->addLayout(backupToolControl, 2);

    // ── 维护与诊断 ──
    QVBoxLayout *toolsCard = createSettingsCard(layout, tr("维护与诊断"));

    QHBoxLayout *logRow = appendSettingRow(
        toolsCard, tr("游戏日志"), tr("看最近一次启动的输出与报错；启动失败时先看这里。"));
    QPushButton *openLogsBtn = new QPushButton(tr("打开"), contentWidget);
    openLogsBtn->setObjectName("browseBtn");
    logRow->addWidget(openLogsBtn);
    connect(openLogsBtn, &QPushButton::clicked, this, [this]() {
        openSubDir(HorizonPaths::logsDir(m_instanceId));
    });

    QHBoxLayout *crashRow = appendSettingRow(
        toolsCard, tr("崩溃报告"), tr("游戏异常退出时生成的报告，能看出是哪个模组或驱动出的问题。"));
    QPushButton *openCrashBtn = new QPushButton(tr("打开"), contentWidget);
    openCrashBtn->setObjectName("browseBtn");
    crashRow->addWidget(openCrashBtn);
    connect(openCrashBtn, &QPushButton::clicked, this, [this]() {
        openSubDir(HorizonPaths::crashReportsDir(m_instanceId));
    });

    QHBoxLayout *diagRow = appendSettingRow(
        toolsCard, tr("诊断信息"),
        tr("把环境、路径、体检结果和日志尾部整理成一段文本，方便反馈问题时发给开发者。"),
        QString(), true);
    QPushButton *copyDiagBtn = new QPushButton(tr("复制诊断"), contentWidget);
    copyDiagBtn->setObjectName("browseBtn");
    diagRow->addWidget(copyDiagBtn);
    connect(copyDiagBtn, &QPushButton::clicked, this,
            &RustInstanceSettingsPage::copyDiagnostics);

    // ── 危险操作 ──
    QVBoxLayout *dangerCard = createSettingsCard(layout, tr("危险操作"));
    QHBoxLayout *deleteRow = appendSettingRow(
        dangerCard, tr("删除这个实例"),
        tr("实例里的存档、备份与设置会一起删掉，不能恢复；游戏正在运行时不能删。"),
        QString(), true);
    m_deleteBtn = new QPushButton(tr("删除实例"), contentWidget);
    m_deleteBtn->setObjectName("dangerBtn");
    deleteRow->addWidget(m_deleteBtn);
    connect(m_deleteBtn, &QPushButton::clicked, this,
            &RustInstanceSettingsPage::deleteCurrentInstance);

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
    connect(m_clearMinecraftBtn, &QPushButton::clicked, this,
            &RustInstanceSettingsPage::clearMinecraftDir);
    connect(m_rescanBtn, &QPushButton::clicked, this,
            &RustInstanceSettingsPage::startAsyncStats);

    // 版本维护：交给外层的 Rust 版控制台执行（下载 / 切换 / 体检都要用到它的状态）
    connect(m_upgradeBtn, &QPushButton::clicked, this, [this]() {
        if (!m_instanceId.isEmpty())
            emit upgradeRequested(m_instanceId);
    });
    connect(m_rollbackBtn, &QPushButton::clicked, this, [this]() {
        if (!m_instanceId.isEmpty())
            emit rollbackRequested(m_instanceId);
    });
    connect(m_healthBtn, &QPushButton::clicked, this, [this]() {
        if (!m_instanceId.isEmpty())
            emit healthCheckRequested(m_instanceId);
    });
    connect(m_prepareBtn, &QPushButton::clicked, this, [this]() {
        if (!m_instanceId.isEmpty())
            emit prepareRequested(m_instanceId);
    });

    connect(m_backupAllBtn, &QPushButton::clicked, this,
            &RustInstanceSettingsPage::startBackupAllWorlds);
    connect(m_cleanupBackupsBtn, &QPushButton::clicked, this,
            &RustInstanceSettingsPage::cleanupOldBackups);
    connect(m_serverEdit, &QLineEdit::textChanged, this,
            [this](const QString &) { updateServerHint(); });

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
    if (m_clearMinecraftBtn)
        m_clearMinecraftBtn->setEnabled(hasInstance && !instance.minecraftDir.isEmpty());
    if (m_backupAllBtn)
        m_backupAllBtn->setEnabled(enabled);
    if (m_cleanupBackupsBtn)
        m_cleanupBackupsBtn->setEnabled(enabled);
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
            parts << tr("上一版：%1（在下面点「回滚」就能切回去）").arg(instance.previousTag);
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
    if (m_clearMinecraftBtn)
        m_clearMinecraftBtn->setEnabled(!instance.minecraftDir.isEmpty());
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

    // 服务器地址写错会让启动直接失败：先提示，这一项不落盘
    if (!server.isEmpty() && !looksLikeServerAddress(server)) {
        updateServerHint();
        NotificationManager::showError(
            this, tr("服务器地址格式不对，先改成 主机名:端口（例如 play.example.com:25565）。"));
        return;
    }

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

bool RustInstanceSettingsPage::isInstanceRunning() const
{
    HorizonSession *session = HorizonSession::instance();
    return !m_instanceId.isEmpty() && session->isGameRunning()
           && session->runningInstanceId() == m_instanceId;
}

void RustInstanceSettingsPage::refreshStateRows()
{
    HorizonInstanceManager *manager = HorizonInstanceManager::instance();
    const HorizonInstance instance = manager->instanceById(m_instanceId);
    const bool hasInstance = !instance.id.isEmpty();
    const bool running = isInstanceRunning();

    if (m_createdValue) {
        m_createdValue->setText(instance.createdAt.isValid()
                                    ? instance.createdAt.toString(QStringLiteral("yyyy-MM-dd HH:mm"))
                                    : tr("-"));
    }
    if (m_lastPlayedValue) {
        m_lastPlayedValue->setText(instance.lastPlayed.isValid()
                                       ? instance.lastPlayed.toString(
                                             QStringLiteral("yyyy-MM-dd HH:mm"))
                                       : tr("从未游玩"));
    }

    const bool installed = hasInstance && !instance.tag.isEmpty()
                           && HorizonPaths::isTagInstalled(instance.tag);
    const bool prepared = installed && HorizonPaths::isTagPrepared(instance.tag);
    const bool sounds = prepared && HorizonPaths::hasTagSounds(instance.tag);

    if (m_stateValue) {
        QString text = tr("-");
        QString color;
        if (!hasInstance) {
            text = tr("还没有实例");
        } else if (running) {
            text = tr("游戏运行中");
            color = QStringLiteral("#16A34A");
        } else if (instance.tag.isEmpty()) {
            text = tr("未绑定版本");
            color = QStringLiteral("#EF4444");
        } else if (!installed) {
            text = tr("版本未安装");
            color = QStringLiteral("#EF4444");
        } else if (!prepared) {
            text = tr("待准备资源");
            color = QStringLiteral("#F59E0B");
        } else if (!sounds) {
            text = tr("缺音效文件");
            color = QStringLiteral("#F59E0B");
        } else {
            text = tr("可以启动");
            color = QStringLiteral("#10B981");
        }
        m_stateValue->setText(text);
        m_stateValue->setStyleSheet(color.isEmpty() ? QString()
                                                    : QStringLiteral("color:%1;").arg(color));
    }

    const bool canRollback = !instance.previousTag.isEmpty()
                             && HorizonPaths::isTagInstalled(instance.previousTag);
    if (m_upgradeBtn) {
        m_upgradeBtn->setEnabled(hasInstance && !running && !m_busy);
    }
    if (m_rollbackBtn) {
        m_rollbackBtn->setEnabled(hasInstance && canRollback && !running && !m_busy);
        m_rollbackBtn->setText(instance.previousTag.isEmpty()
                                   ? tr("回滚上一版")
                                   : tr("回滚到 %1").arg(instance.previousTag));
    }
    if (m_healthBtn) {
        m_healthBtn->setEnabled(hasInstance && !running);
    }
    if (m_prepareBtn) {
        const bool preparing = HorizonSession::instance()->isPreparing();
        m_prepareBtn->setEnabled(hasInstance && installed && !running && !preparing);
    }
    if (m_backupAllBtn) {
        m_backupAllBtn->setEnabled(hasInstance && !running && !m_busy);
    }
    if (m_cleanupBackupsBtn) {
        m_cleanupBackupsBtn->setEnabled(hasInstance && !m_busy);
    }
    if (m_deleteBtn) {
        m_deleteBtn->setEnabled(hasInstance && !running && !m_busy);
    }
    if (m_serverShortcutBtn) {
        m_serverShortcutBtn->setEnabled(hasInstance && !running && !m_busy);
    }
}

void RustInstanceSettingsPage::refreshLaunchIdentity()
{
    if (!m_identityValue)
        return;

    const HorizonLaunchRole role = HorizonIdentity::currentRole();
    if (role == HorizonLaunchRole::Microsoft) {
        const QString name = HorizonSession::instance()->accountName();
        m_identityValue->setText(name.isEmpty()
                                     ? tr("微软正版（Horizon 里还没登录）")
                                     : tr("微软正版：%1（由 Horizon 校验正版）").arg(name));
    } else {
        const QString name = HorizonIdentity::currentAccountName();
        m_identityValue->setText(
            tr("%1：%2（不走正版校验，可直接进离线服务器）")
                .arg(HorizonIdentity::roleLabel(role),
                     name.isEmpty() ? tr("还没选择账户") : name));
    }
}

void RustInstanceSettingsPage::updateServerHint()
{
    if (!m_serverHint || !m_serverEdit)
        return;

    const QString text = m_serverEdit->text().trimmed();
    QString hint;
    QString color;
    if (text.isEmpty()) {
        hint = tr("留空就是单人游戏；填了地址会在启动后自动连上去。");
    } else if (!looksLikeServerAddress(text)) {
        hint = tr("地址格式看起来不对，写成 主机名:端口（例如 play.example.com:25565）。");
        color = QStringLiteral("#EF4444");
    } else {
        hint = tr("游戏启动后会尝试连接 %1。").arg(text);
    }
    m_serverHint->setText(hint);
    m_serverHint->setStyleSheet(color.isEmpty() ? QString()
                                                : QStringLiteral("color:%1;").arg(color));
}

void RustInstanceSettingsPage::sendServerShortcut()
{
    if (m_instanceId.isEmpty()) {
        NotificationManager::showInfo(this, tr("先选一个 Rust 版实例再发送快捷方式。"));
        return;
    }
    const HorizonInstance instance =
        HorizonInstanceManager::instance()->instanceById(m_instanceId);
    if (instance.id.isEmpty())
        return;

    const QString text = m_serverEdit ? m_serverEdit->text().trimmed() : QString();
    if (text.isEmpty()) {
        AppMessageBox::warning(
            this, tr("发送失败"),
            tr("先在「启动后进入服务器」里填好服务器地址（例如 play.example.com:25565）。"));
        return;
    }
    QString host;
    quint16 port = 25565;
    if (!splitServerAddress(text, &host, &port)) {
        updateServerHint();
        AppMessageBox::warning(
            this, tr("发送失败"),
            tr("服务器地址格式不对，先改成 主机名:端口（例如 play.example.com:25565）。"));
        return;
    }

    QPixmap icon;
    if (!instance.iconPath.isEmpty() && QFile::exists(instance.iconPath))
        icon.load(instance.iconPath);

    QString message;
    if (QuickLaunchManager::createRustServerShortcut(
            instance.id, instance.name, HorizonPaths::instanceDir(instance.id), QString(),
            host, port, icon, &message)) {
        const QString displayName = QStringLiteral("%1 - %2").arg(instance.name, text);
        if (QuickLaunchManager::usesHomeScreenShortcuts()) {
            AppMessageBox::information(
                this, tr("已发送到桌面"),
                tr("请在系统弹窗中点「添加」，手机桌面就会出现「%1」，点它直接启动 Rust 版并自动连接这台服务器。")
                    .arg(displayName));
        } else {
            AppMessageBox::information(
                this, tr("已发送到桌面"),
                tr("桌面已生成「%1」快捷启动文件，双击它就会启动 Rust 版并自动连接这台服务器。")
                    .arg(displayName));
        }
    } else {
        AppMessageBox::warning(this, tr("发送失败"), message);
    }
}

void RustInstanceSettingsPage::clearMinecraftDir()
{
    if (m_instanceId.isEmpty())
        return;
    HorizonInstanceManager::instance()->setInstanceMinecraftDir(m_instanceId, QString());
    refreshTagCombo();
    emit settingChanged();
    NotificationManager::showInfo(this, tr("已改回使用默认的 26.3 文件夹。"));
}

void RustInstanceSettingsPage::startBackupAllWorlds()
{
    if (m_instanceId.isEmpty() || m_busy)
        return;
    if (isInstanceRunning()) {
        NotificationManager::showInfo(this, tr("游戏正在运行，先退出游戏再备份，避免文件被占用。"));
        return;
    }

    const QStringList worlds = HorizonMaintenance::worldNames(m_instanceId);
    if (worlds.isEmpty()) {
        NotificationManager::showInfo(this, tr("这个实例里还没有存档。"));
        return;
    }

    m_busy = true;
    m_backupDone = 0;
    refreshStateRows();
    NotificationManager::showInfo(this, tr("正在备份 %1 个存档…").arg(worlds.size()));
    m_backupWatcher.setFuture(
        QtConcurrent::run(backupAllWorldsStatic, m_instanceId, &m_backupDone));
}

void RustInstanceSettingsPage::onBackupFinished()
{
    const QString error = m_backupWatcher.result();
    m_busy = false;
    refreshStateRows();
    refreshStorageStats();

    if (error.isEmpty())
        NotificationManager::showSuccess(this, tr("已备份 %1 个存档。").arg(m_backupDone));
    else
        NotificationManager::showError(
            this, tr("备份了 %1 个存档，下面这些没成功：\n%2").arg(m_backupDone).arg(error));
}

void RustInstanceSettingsPage::cleanupOldBackups()
{
    if (m_instanceId.isEmpty() || m_busy)
        return;

    const int total = countBackups(HorizonPaths::backupsDir(m_instanceId));
    if (total == 0) {
        NotificationManager::showInfo(this, tr("这个实例还没有本地备份。"));
        return;
    }

    const AppMessageBox::StandardButton reply = AppMessageBox::question(
        this, tr("清理旧备份"),
        tr("每个世界只保留最近 3 份备份，更早的会被删掉，不能恢复。\n现在一共有 %1 份备份，继续吗？")
            .arg(total),
        AppMessageBox::Yes | AppMessageBox::No, AppMessageBox::No);
    if (reply != AppMessageBox::Yes)
        return;

    const int removed = pruneOldBackups(m_instanceId, 3);
    refreshStorageStats();
    if (removed > 0)
        NotificationManager::showSuccess(this, tr("已清理 %1 份旧备份。").arg(removed));
    else
        NotificationManager::showInfo(this, tr("每个世界的备份都没有超过 3 份，不用清理。"));
}

void RustInstanceSettingsPage::copyDiagnostics()
{
    if (m_instanceId.isEmpty() || !HorizonInstanceManager::instance()->contains(m_instanceId))
        return;
    QApplication::clipboard()->setText(HorizonHealth::diagnostics(m_instanceId));
    NotificationManager::showSuccess(this, tr("诊断信息已复制，可以直接粘贴给开发者。"));
}

void RustInstanceSettingsPage::deleteCurrentInstance()
{
    if (m_instanceId.isEmpty() || m_busy)
        return;
    HorizonInstanceManager *manager = HorizonInstanceManager::instance();
    const HorizonInstance instance = manager->instanceById(m_instanceId);
    if (instance.id.isEmpty())
        return;
    if (isInstanceRunning()) {
        NotificationManager::showInfo(this, tr("这个实例正在运行，先退出游戏再删除。"));
        return;
    }

    const AppMessageBox::StandardButton reply = AppMessageBox::question(
        this, tr("删除实例"),
        tr("确定删除 Rust 版实例「%1」吗？\n实例里的存档、备份与设置会一起删掉，不能恢复。")
            .arg(instance.name),
        AppMessageBox::Yes | AppMessageBox::No, AppMessageBox::No);
    if (reply != AppMessageBox::Yes)
        return;

    const QString removedId = instance.id;
    if (!manager->removeInstance(removedId)) {
        NotificationManager::showError(this, tr("删除失败，可能正被游戏占用。"));
        return;
    }
    m_instanceId.clear();
    NotificationManager::showSuccess(this, tr("实例已删除"));
    emit instanceRemoved(removedId);
}

void RustInstanceSettingsPage::openSubDir(const QString &path)
{
    if (path.isEmpty())
        return;
    QDir().mkpath(path);
    QDesktopServices::openUrl(QUrl::fromLocalFile(path));
}

void RustInstanceSettingsPage::onUpgradeStarted(const QString &instanceId, const QString &tag)
{
    if (instanceId != m_instanceId || !m_upgradeProgressRow)
        return;
    m_upgradeProgressRow->show();
    m_upgradeProgressLabel->setText(tag.isEmpty() ? tr("正在获取最新版本信息…")
                                                  : tr("正在下载新版本 %1…").arg(tag));
    m_upgradeProgressBar->setRange(0, 0);
    refreshStateRows();
}

void RustInstanceSettingsPage::onUpgradeProgress(const QString &instanceId, const QString &stage,
                                                 int percent)
{
    if (instanceId != m_instanceId || !m_upgradeProgressRow
        || !m_upgradeProgressRow->isVisible()) {
        return;
    }
    if (percent < 0) {
        m_upgradeProgressLabel->setText(stage);
        m_upgradeProgressBar->setRange(0, 0);
    } else {
        m_upgradeProgressLabel->setText(tr("%1 … %2%").arg(stage).arg(percent));
        m_upgradeProgressBar->setRange(0, 100);
        m_upgradeProgressBar->setValue(qBound(0, percent, 100));
    }
}

void RustInstanceSettingsPage::onUpgradeFinished(const QString &instanceId, bool ok,
                                                 const QString &message)
{
    if (instanceId != m_instanceId)
        return;
    if (m_upgradeProgressRow) {
        m_upgradeProgressRow->show();
        m_upgradeProgressLabel->setText(ok ? tr("升级完成，版本与资源已更新。") : message);
        m_upgradeProgressBar->setRange(0, 100);
        m_upgradeProgressBar->setValue(ok ? 100 : 0);
        QTimer::singleShot(3000, this, [this]() {
            if (m_upgradeProgressRow)
                m_upgradeProgressRow->hide();
        });
    }
    refreshFromManager();
    refreshStorageStats();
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
