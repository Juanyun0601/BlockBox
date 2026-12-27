/**
 * @file   RustInstanceAssistantHomePage.cpp
 * @brief  Rust 版实例助手 - 首页实现
 * @author BlockBox Team
 * @date   2026-12-26
 */
#include "RustInstanceAssistantHomePage.h"

#include <QColor>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QShowEvent>
#include <QSizePolicy>
#include <QUrl>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

#include <functional>

#include "RustInstanceAssistantContentPage.h"
#include "components/AppMessageBox.h"
#include "components/NotificationManager.h"
#include "utils/IconHelper.h"
#include "utils/QuickLaunchManager.h"
#include "utils/ThemeManager.h"
#include "utils/horizon/HorizonHealth.h"
#include "utils/horizon/HorizonInstanceManager.h"
#include "utils/horizon/HorizonPaths.h"
#include "utils/horizon/HorizonSession.h"

namespace {

/** 统计目录下的文件 / 文件夹数量（隐藏文件不算） */
int countEntries(const QString &path)
{
    const QDir dir(path);
    if (!dir.exists())
        return 0;
    return dir.entryList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot).size();
}

/** 友好的「上次游玩」时间 */
QString formatTimeAgo(const QDateTime &dt)
{
    if (!dt.isValid())
        return QObject::tr("还没玩过");
    qint64 secsAgo = dt.secsTo(QDateTime::currentDateTime());
    if (secsAgo < 0)
        secsAgo = 0;
    if (secsAgo < 60)
        return QObject::tr("刚刚");
    if (secsAgo < 3600)
        return QObject::tr("%1 分钟前").arg(secsAgo / 60);
    if (secsAgo < 86400)
        return QObject::tr("%1 小时前").arg(secsAgo / 3600);
    if (secsAgo < 86400 * 2)
        return QObject::tr("昨天");
    if (secsAgo < 86400 * 7)
        return QObject::tr("%1 天前").arg(secsAgo / 86400);
    return dt.toString(QStringLiteral("yyyy-MM-dd HH:mm"));
}

QString formatBytes(qint64 bytes)
{
    if (bytes <= 0)
        return QStringLiteral("0 B");
    static const char *units[] = {"B", "KB", "MB", "GB", "TB"};
    double value = static_cast<double>(bytes);
    int unit = 0;
    while (value >= 1024.0 && unit < 4) {
        value /= 1024.0;
        ++unit;
    }
    return unit == 0 ? QStringLiteral("%1 B").arg(static_cast<qint64>(value))
                     : QStringLiteral("%1 %2").arg(QString::number(value, 'f', 1), units[unit]);
}

} // namespace

RustInstanceAssistantHomePage::RustInstanceAssistantHomePage(QWidget *parent)
    : QWidget(parent)
{
    initUI();
    applyThemeStyles();

    connect(ThemeManager::instance(), &ThemeManager::themeColorChanged,
            this, &RustInstanceAssistantHomePage::applyThemeStyles);
    connect(ThemeManager::instance(), &ThemeManager::themeChanged,
            this, &RustInstanceAssistantHomePage::applyThemeStyles);

    connect(HorizonInstanceManager::instance(), &HorizonInstanceManager::changed,
            this, &RustInstanceAssistantHomePage::refresh);
    HorizonSession *session = HorizonSession::instance();
    connect(session, &HorizonSession::gameStarted, this,
            [this](const QString &) { refresh(); });
    connect(session, &HorizonSession::gameStopped, this,
            [this](const QString &, int, bool, const QString &) { refresh(); });
    connect(&m_sizeWatcher, &QFutureWatcher<qint64>::finished, this,
            &RustInstanceAssistantHomePage::onSizeCalculated);
}

void RustInstanceAssistantHomePage::setInstanceId(const QString &instanceId)
{
    if (m_instanceId == instanceId)
        return;
    m_instanceId = instanceId;
    m_sizeTargetId.clear();
    if (m_sizeValue)
        m_sizeValue->setText(QStringLiteral("--"));
    refresh();
}

void RustInstanceAssistantHomePage::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    refresh();
}

QWidget *RustInstanceAssistantHomePage::createStatCell(const QString &title, QLabel *&valueLabel)
{
    QWidget *cell = new QWidget(this);
    cell->setObjectName(QStringLiteral("rustAssistantStatCell"));
    cell->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    QVBoxLayout *layout = new QVBoxLayout(cell);
    layout->setContentsMargins(6, 8, 6, 8);
    layout->setSpacing(2);

    QLabel *titleLabel = new QLabel(title, cell);
    titleLabel->setObjectName(QStringLiteral("rustAssistantStatTitle"));
    titleLabel->setAlignment(Qt::AlignCenter);
    valueLabel = new QLabel(QStringLiteral("--"), cell);
    valueLabel->setObjectName(QStringLiteral("rustAssistantStatValue"));
    valueLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(titleLabel);
    layout->addWidget(valueLabel);
    return cell;
}

void RustInstanceAssistantHomePage::initUI()
{
    QVBoxLayout *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    QScrollArea *scroll = new QScrollArea(this);
    scroll->setObjectName(QStringLiteral("rustAssistantHomeScroll"));
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setStyleSheet(QStringLiteral(
        "QScrollArea { background: transparent; border: none; }"
        "QScrollArea > QWidget > QWidget { background: transparent; }"));

    QWidget *content = new QWidget(scroll);
    content->setObjectName(QStringLiteral("rustAssistantHomeContent"));
    QVBoxLayout *layout = new QVBoxLayout(content);
    layout->setContentsMargins(12, 12, 12, 14);
    layout->setSpacing(10);

    // ── 实例头部卡片 ──
    QWidget *header = new QWidget(content);
    header->setObjectName(QStringLiteral("rustAssistantHeaderCard"));
    QHBoxLayout *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(12, 12, 12, 12);
    headerLayout->setSpacing(10);

    m_iconLabel = new QLabel(header);
    m_iconLabel->setObjectName(QStringLiteral("rustAssistantIcon"));
    m_iconLabel->setFixedSize(54, 54);
    m_iconLabel->setAlignment(Qt::AlignCenter);
    headerLayout->addWidget(m_iconLabel);

    QVBoxLayout *infoLayout = new QVBoxLayout();
    infoLayout->setContentsMargins(0, 0, 0, 0);
    infoLayout->setSpacing(3);

    m_nameLabel = new QLabel(tr("未选择实例"), header);
    m_nameLabel->setObjectName(QStringLiteral("rustAssistantHeaderName"));
    m_nameLabel->setWordWrap(true);
    infoLayout->addWidget(m_nameLabel);

    QHBoxLayout *metaRow = new QHBoxLayout();
    metaRow->setContentsMargins(0, 0, 0, 0);
    metaRow->setSpacing(6);
    m_metaLabel = new QLabel(header);
    m_metaLabel->setObjectName(QStringLiteral("rustAssistantHeaderMeta"));
    m_stateLabel = new QLabel(header);
    m_stateLabel->setObjectName(QStringLiteral("rustAssistantStateBadge"));
    metaRow->addWidget(m_metaLabel);
    metaRow->addWidget(m_stateLabel);
    metaRow->addStretch(1);
    infoLayout->addLayout(metaRow);

    m_lastPlayedLabel = new QLabel(header);
    m_lastPlayedLabel->setObjectName(QStringLiteral("rustAssistantHeaderMeta"));
    infoLayout->addWidget(m_lastPlayedLabel);

    headerLayout->addLayout(infoLayout, 1);

    m_launchBtn = new QPushButton(tr("启动游戏"), header);
    m_launchBtn->setObjectName(QStringLiteral("rustAssistantLaunchBtn"));
    m_launchBtn->setFixedSize(106, 40);
    m_launchBtn->setCursor(Qt::PointingHandCursor);
    m_launchBtn->setIconSize(QSize(16, 16));
    connect(m_launchBtn, &QPushButton::clicked, this, [this]() {
        if (m_instanceId.isEmpty())
            return;
        if (isRunning()) {
            HorizonSession::instance()->stopGame();
            return;
        }
        emit launchRequested(m_instanceId);
    });
    headerLayout->addWidget(m_launchBtn);

    layout->addWidget(header);

    // 最近崩溃提示（默认隐藏）
    m_crashLabel = new QLabel(content);
    m_crashLabel->setObjectName(QStringLiteral("rustAssistantCrashLabel"));
    m_crashLabel->setWordWrap(true);
    m_crashLabel->hide();
    layout->addWidget(m_crashLabel);

    // ── 实例概览 ──
    QLabel *statsTitle = new QLabel(tr("实例概览"), content);
    statsTitle->setObjectName(QStringLiteral("rustAssistantSectionTitle"));
    layout->addWidget(statsTitle);

    QGridLayout *statsGrid = new QGridLayout();
    statsGrid->setContentsMargins(0, 0, 0, 0);
    statsGrid->setHorizontalSpacing(8);
    statsGrid->setVerticalSpacing(8);
    statsGrid->addWidget(createStatCell(tr("存档"), m_worldsValue), 0, 0);
    statsGrid->addWidget(createStatCell(tr("模组"), m_modsValue), 0, 1);
    statsGrid->addWidget(createStatCell(tr("资源包"), m_resourcePacksValue), 0, 2);
    statsGrid->addWidget(createStatCell(tr("光影包"), m_shaderPacksValue), 1, 0);
    statsGrid->addWidget(createStatCell(tr("数据包"), m_dataPacksValue), 1, 1);
    statsGrid->addWidget(createStatCell(tr("占用空间"), m_sizeValue), 1, 2);
    layout->addLayout(statsGrid);

    // ── 启动选项摘要 ──
    QLabel *optionTitle = new QLabel(tr("启动选项"), content);
    optionTitle->setObjectName(QStringLiteral("rustAssistantSectionTitle"));
    layout->addWidget(optionTitle);

    QWidget *optionCard = new QWidget(content);
    optionCard->setObjectName(QStringLiteral("rustAssistantOptionCard"));
    QVBoxLayout *optionLayout = new QVBoxLayout(optionCard);
    optionLayout->setContentsMargins(12, 10, 12, 10);
    optionLayout->setSpacing(0);
    m_optionLabel = new QLabel(optionCard);
    m_optionLabel->setObjectName(QStringLiteral("rustAssistantOptionText"));
    m_optionLabel->setWordWrap(true);
    optionLayout->addWidget(m_optionLabel);
    layout->addWidget(optionCard);

    // ── 快捷操作 ──
    QLabel *actionsTitle = new QLabel(tr("快捷操作"), content);
    actionsTitle->setObjectName(QStringLiteral("rustAssistantSectionTitle"));
    layout->addWidget(actionsTitle);

    QGridLayout *actionsGrid = new QGridLayout();
    actionsGrid->setContentsMargins(0, 0, 0, 0);
    actionsGrid->setHorizontalSpacing(8);
    actionsGrid->setVerticalSpacing(8);

    auto addAction = [this, content, actionsGrid](int row, int col, const QString &text,
                                                  const QString &iconPath,
                                                  const std::function<void()> &onClick) {
        QPushButton *btn = new QPushButton(text, content);
        btn->setObjectName(QStringLiteral("rustAssistantActionBtn"));
        btn->setFixedHeight(38);
        btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setProperty("iconPath", iconPath);
        btn->setIconSize(QSize(16, 16));
        connect(btn, &QPushButton::clicked, this, onClick);
        actionsGrid->addWidget(btn, row, col);
    };

    addAction(0, 0, tr("存档与备份"), QStringLiteral(":/Images/Icons/nav_worlds.svg"),
              [this]() { emit contentRequested(static_cast<int>(RustInstanceAssistantContentPage::Saves)); });
    addAction(0, 1, tr("模组管理"), QStringLiteral(":/Images/Icons/nav_mods.svg"),
              [this]() { emit contentRequested(static_cast<int>(RustInstanceAssistantContentPage::Mods)); });
    addAction(1, 0, tr("资源包"), QStringLiteral(":/Images/Icons/nav_resourcepacks.svg"),
              [this]() { emit contentRequested(static_cast<int>(RustInstanceAssistantContentPage::ResourcePacks)); });
    addAction(1, 1, tr("光影包"), QStringLiteral(":/Images/Icons/nav_shaders.svg"),
              [this]() { emit contentRequested(static_cast<int>(RustInstanceAssistantContentPage::ShaderPacks)); });
    addAction(2, 0, tr("数据包"), QStringLiteral(":/Images/Icons/nav_datapacks.svg"),
              [this]() { emit contentRequested(static_cast<int>(RustInstanceAssistantContentPage::DataPacks)); });
    addAction(2, 1, tr("截图"), QStringLiteral(":/Images/Icons/screenshot.svg"),
              [this]() { emit contentRequested(static_cast<int>(RustInstanceAssistantContentPage::Screenshots)); });
    addAction(3, 0, tr("日志与诊断"), QStringLiteral(":/Images/Icons/nav_log.svg"),
              [this]() { emit logsRequested(); });
    addAction(3, 1, tr("实例设置"), QStringLiteral(":/Images/Icons/instance_settings.svg"),
              [this]() { emit settingsRequested(); });
    addAction(4, 0, tr("打开实例目录"), QStringLiteral(":/Images/Icons/folder.svg"),
              [this]() { openInstanceFolder(); });
    addAction(4, 1, tr("发送快捷方式"), QStringLiteral(":/Images/Icons/quick_launch.svg"),
              [this]() { createDesktopShortcut(); });

    layout->addLayout(actionsGrid);
    layout->addStretch(1);

    scroll->setWidget(content);
    outer->addWidget(scroll);
}

void RustInstanceAssistantHomePage::applyThemeStyles()
{
    const QString themeColor = ThemeManager::instance()->currentThemeColor();
    const QString style = ThemeManager::instance()->resolveTokens(QStringLiteral(
        "QWidget#rustAssistantHomeContent { background: transparent; }"
        "#rustAssistantHeaderCard,"
        "#rustAssistantOptionCard {"
        "  background: @BG_CARD@;"
        "  border: 1px solid @BORDER@;"
        "  border-radius: 10px;"
        "}"
        "QLabel#rustAssistantHeaderName {"
        "  color: @TEXT_PRIMARY@;"
        "  font-size: 15px;"
        "  font-weight: 600;"
        "}"
        "QLabel#rustAssistantHeaderMeta {"
        "  color: @TEXT_SECONDARY@;"
        "  font-size: 11px;"
        "}"
        "QLabel#rustAssistantSectionTitle {"
        "  color: @TEXT_PRIMARY@;"
        "  font-size: 12px;"
        "  font-weight: 600;"
        "  padding-top: 2px;"
        "}"
        "QWidget#rustAssistantStatCell {"
        "  background: @BG_MUTED@;"
        "  border: 1px solid @BORDER_LIGHT@;"
        "  border-radius: 8px;"
        "}"
        "QLabel#rustAssistantStatTitle {"
        "  color: @TEXT_SECONDARY@;"
        "  font-size: 11px;"
        "}"
        "QLabel#rustAssistantStatValue {"
        "  color: @TEXT_PRIMARY@;"
        "  font-size: 14px;"
        "  font-weight: 600;"
        "}"
        "QLabel#rustAssistantOptionText {"
        "  color: @TEXT_SECONDARY@;"
        "  font-size: 12px;"
        "}"
        "QLabel#rustAssistantCrashLabel {"
        "  color: @DANGER_TEXT@;"
        "  background: @DANGER_BG@;"
        "  border: 1px solid @DANGER_BORDER@;"
        "  border-radius: 8px;"
        "  padding: 8px 10px;"
        "  font-size: 12px;"
        "}"
        "QPushButton#rustAssistantLaunchBtn {"
        "  background: @PRIMARY@;"
        "  color: @TEXT_ON_PRIMARY@;"
        "  border: none;"
        "  border-radius: 8px;"
        "  font-size: 13px;"
        "  font-weight: 600;"
        "  padding: 0 10px;"
        "}"
        "QPushButton#rustAssistantLaunchBtn:hover {"
        "  background: @PRIMARY_HOVER@;"
        "}"
        "QPushButton#rustAssistantLaunchBtn:pressed {"
        "  background: @PRIMARY_PRESSED@;"
        "}"
        "QPushButton#rustAssistantLaunchBtn:disabled {"
        "  background: @BG_DISABLED@;"
        "  color: @TEXT_DISABLED@;"
        "}"
        "QPushButton#rustAssistantActionBtn {"
        "  background: @BG_CARD@;"
        "  color: @TEXT_PRIMARY@;"
        "  border: 1px solid @BORDER@;"
        "  border-radius: 8px;"
        "  font-size: 12px;"
        "  text-align: left;"
        "  padding: 0 10px;"
        "}"
        "QPushButton#rustAssistantActionBtn:hover {"
        "  background: @BG_HOVER@;"
        "  border-color: @BORDER_HOVER@;"
        "}"));
    setStyleSheet(style);

    const QColor iconColor(themeColor);
    for (QPushButton *btn : findChildren<QPushButton *>()) {
        const QString iconPath = btn->property("iconPath").toString();
        if (!iconPath.isEmpty())
            btn->setIcon(IconHelper::loadColoredIcon(iconPath, iconColor, 16));
    }
    updateLaunchButton();
}

bool RustInstanceAssistantHomePage::isRunning() const
{
    if (m_instanceId.isEmpty())
        return false;
    HorizonSession *session = HorizonSession::instance();
    return session->isGameRunning() && session->runningInstanceId() == m_instanceId;
}

QString RustInstanceAssistantHomePage::stateText(QColor *colorOut) const
{
    const HorizonInstance instance =
        HorizonInstanceManager::instance()->instanceById(m_instanceId);
    if (instance.id.isEmpty()) {
        if (colorOut)
            *colorOut = QColor(QStringLiteral("#6B7280"));
        return tr("未选择实例");
    }
    if (isRunning()) {
        if (colorOut)
            *colorOut = QColor(QStringLiteral("#16A34A"));
        return tr("游戏运行中");
    }
    if (instance.tag.isEmpty()) {
        if (colorOut)
            *colorOut = QColor(QStringLiteral("#D97706"));
        return tr("未绑定版本");
    }
    if (!HorizonPaths::isTagInstalled(instance.tag)) {
        if (colorOut)
            *colorOut = QColor(QStringLiteral("#DC2626"));
        return tr("版本未安装");
    }
    if (!HorizonPaths::isTagPrepared(instance.tag)) {
        if (colorOut)
            *colorOut = QColor(QStringLiteral("#D97706"));
        return tr("待准备资源");
    }
    if (!HorizonPaths::hasTagSounds(instance.tag)) {
        if (colorOut)
            *colorOut = QColor(QStringLiteral("#D97706"));
        return tr("缺音效文件");
    }
    if (colorOut)
        *colorOut = QColor(QStringLiteral("#16A34A"));
    return tr("可以启动");
}

void RustInstanceAssistantHomePage::refreshInfo()
{
    const HorizonInstance instance =
        HorizonInstanceManager::instance()->instanceById(m_instanceId);
    const bool hasInstance = !instance.id.isEmpty();

    if (!hasInstance) {
        m_nameLabel->setText(tr("未选择实例"));
        m_metaLabel->clear();
        m_stateLabel->hide();
        m_lastPlayedLabel->clear();
        m_crashLabel->hide();
        m_iconLabel->setPixmap(IconHelper::loadColoredIcon(
                                   QStringLiteral(":/Images/Icons/edition_rust.svg"),
                                   QColor(QStringLiteral("#EA580C")), 54)
                                   .pixmap(54, 54));
        return;
    }

    m_nameLabel->setText(instance.name.isEmpty() ? instance.id : instance.name);
    m_metaLabel->setText(instance.tag.isEmpty()
                             ? tr("未绑定版本")
                             : QStringLiteral("%1 · %2").arg(
                                   instance.tag, HorizonPaths::gameVersionOfTag(instance.tag)));
    m_lastPlayedLabel->setText(tr("上次游玩：%1").arg(formatTimeAgo(instance.lastPlayed)));

    QColor stateColor;
    m_stateLabel->setText(stateText(&stateColor));
    m_stateLabel->setStyleSheet(
        QStringLiteral("color: %1; background: rgba(%2, %3, %4, 0.14); border-radius: 8px;"
                       " padding: 2px 8px; font-size: 11px; font-weight: 600;")
            .arg(stateColor.name())
            .arg(stateColor.red())
            .arg(stateColor.green())
            .arg(stateColor.blue()));
    m_stateLabel->show();

    QPixmap customIcon;
    if (!instance.iconPath.isEmpty() && QFileInfo::exists(instance.iconPath))
        customIcon.load(instance.iconPath);
    if (!customIcon.isNull()) {
        m_iconLabel->setPixmap(customIcon.scaled(54, 54, Qt::KeepAspectRatio,
                                                 Qt::SmoothTransformation));
    } else {
        m_iconLabel->setPixmap(IconHelper::loadColoredIcon(
                                   QStringLiteral(":/Images/Icons/edition_rust.svg"),
                                   QColor(QStringLiteral("#EA580C")), 54)
                                   .pixmap(54, 54));
    }

    const QString crash = HorizonHealth::newestCrashReason(m_instanceId);
    if (crash.isEmpty()) {
        m_crashLabel->hide();
    } else {
        m_crashLabel->setText(tr("最近一次崩溃：%1").arg(crash));
        m_crashLabel->show();
    }
}

void RustInstanceAssistantHomePage::refreshStats()
{
    const bool hasInstance =
        !HorizonInstanceManager::instance()->instanceById(m_instanceId).id.isEmpty();
    if (!hasInstance) {
        for (QLabel *label : {m_worldsValue, m_modsValue, m_resourcePacksValue,
                              m_shaderPacksValue, m_dataPacksValue}) {
            if (label)
                label->setText(QStringLiteral("--"));
        }
        if (m_sizeValue)
            m_sizeValue->setText(QStringLiteral("--"));
        return;
    }

    if (m_worldsValue)
        m_worldsValue->setText(QString::number(HorizonMaintenance::worldCount(m_instanceId)));
    if (m_modsValue)
        m_modsValue->setText(QString::number(countEntries(HorizonPaths::modsDir(m_instanceId))));
    if (m_resourcePacksValue)
        m_resourcePacksValue->setText(
            QString::number(countEntries(HorizonPaths::resourcePacksDir(m_instanceId))));
    if (m_shaderPacksValue)
        m_shaderPacksValue->setText(
            QString::number(countEntries(HorizonPaths::shaderPacksDir(m_instanceId))));
    if (m_dataPacksValue)
        m_dataPacksValue->setText(
            QString::number(countEntries(HorizonPaths::datapacksDir(m_instanceId))));

    if (m_sizeValue) {
        if (m_sizeTargetId != m_instanceId || m_sizeValue->text().isEmpty()
            || m_sizeValue->text() == QStringLiteral("--")) {
            m_sizeValue->setText(tr("统计中"));
        }
    }
}

void RustInstanceAssistantHomePage::refreshOptions()
{
    const HorizonInstance instance =
        HorizonInstanceManager::instance()->instanceById(m_instanceId);
    QStringList parts;
    if (!instance.id.isEmpty()) {
        if (!instance.serverAddress.trimmed().isEmpty())
            parts << tr("启动后进入服务器：%1").arg(instance.serverAddress.trimmed());
        if (!instance.extraArgs.trimmed().isEmpty())
            parts << tr("额外参数：%1").arg(instance.extraArgs.trimmed());
        if (instance.autoBackup)
            parts << tr("启动前自动备份全部存档");
        if (instance.closeAfterLaunch)
            parts << tr("启动后自动关闭启动器");
    }
    if (parts.isEmpty()) {
        m_optionLabel->setText(
            tr("未设置额外启动选项，可在「实例设置」里填写服务器地址、启动参数，或打开启动前备份。"));
    } else {
        m_optionLabel->setText(parts.join(QLatin1Char('\n')));
    }
}

void RustInstanceAssistantHomePage::updateLaunchButton()
{
    if (!m_launchBtn)
        return;
    const bool hasInstance =
        !HorizonInstanceManager::instance()->instanceById(m_instanceId).id.isEmpty();
    const bool running = isRunning();
    m_launchBtn->setEnabled(hasInstance);
    m_launchBtn->setText(running ? tr("停止游戏") : tr("启动游戏"));
    m_launchBtn->setToolTip(running ? tr("停止当前实例的游戏") : tr("先体检，再启动当前实例"));
    m_launchBtn->setIcon(IconHelper::loadColoredIcon(
        running ? QStringLiteral(":/Images/Icons/stop.svg")
                : QStringLiteral(":/Images/Icons/play.svg"),
        QColor(QStringLiteral("#FFFFFF")), 16));
}

void RustInstanceAssistantHomePage::startSizeCalculation()
{
    if (!m_sizeValue)
        return;
    if (m_instanceId.isEmpty()) {
        m_sizeTargetId.clear();
        m_sizeValue->setText(QStringLiteral("--"));
        return;
    }
    if (m_sizeWatcher.isRunning())
        return;
    m_sizeTargetId = m_instanceId;
    m_sizeValue->setText(tr("统计中"));
    const QString id = m_instanceId;
    m_sizeWatcher.setFuture(QtConcurrent::run([id]() {
        return HorizonMaintenance::instanceSize(id);
    }));
}

void RustInstanceAssistantHomePage::onSizeCalculated()
{
    if (!m_sizeWatcher.isFinished() || !m_sizeValue)
        return;
    const QString cameFrom = m_sizeTargetId;
    if (cameFrom == m_instanceId) {
        m_sizeValue->setText(formatBytes(m_sizeWatcher.result()));
    } else if (!m_instanceId.isEmpty()) {
        startSizeCalculation();
    }
}

void RustInstanceAssistantHomePage::refresh()
{
    refreshInfo();
    refreshStats();
    refreshOptions();
    updateLaunchButton();

    if (m_instanceId.isEmpty())
        return;
    if (m_sizeTargetId != m_instanceId) {
        if (m_sizeWatcher.isRunning())
            m_sizeValue->setText(tr("统计中"));
        else
            startSizeCalculation();
    }
}

void RustInstanceAssistantHomePage::openInstanceFolder()
{
    if (m_instanceId.isEmpty())
        return;
    const QString dir = HorizonPaths::instanceDir(m_instanceId);
    QDir().mkpath(dir);
    QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
}

void RustInstanceAssistantHomePage::createDesktopShortcut()
{
    const HorizonInstance instance =
        HorizonInstanceManager::instance()->instanceById(m_instanceId);
    if (instance.id.isEmpty())
        return;

    QPixmap icon;
    if (!instance.iconPath.isEmpty() && QFile::exists(instance.iconPath))
        icon.load(instance.iconPath);
    if (icon.isNull()) {
        icon = IconHelper::loadColoredIcon(QStringLiteral(":/Images/Icons/edition_rust.svg"),
                                           QColor(QStringLiteral("#EA580C")), 192)
                   .pixmap(192, 192);
    }

    QString message;
    if (!QuickLaunchManager::createRustInstanceShortcut(
            instance.id, instance.name, HorizonPaths::instanceDir(instance.id), icon, &message)) {
        AppMessageBox::warning(this, tr("发送失败"), message);
        return;
    }
    if (QuickLaunchManager::usesHomeScreenShortcuts()) {
        NotificationManager::showSuccess(
            this, tr("请在系统弹窗里点「添加」，之后在手机桌面就能一键启动这个实例。"));
    } else {
        NotificationManager::showSuccess(
            this, tr("已在桌面生成「%1」的快捷启动。").arg(instance.name));
    }
}
