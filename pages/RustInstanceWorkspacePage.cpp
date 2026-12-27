/**
 * @file   RustInstanceWorkspacePage.cpp
 * @brief  Rust 版实例工作区实现（内容样式对齐 Java 版实例管理）
 * @author BlockBox Team
 * @date   2026-12-18
 */
#include "RustInstanceWorkspacePage.h"

#include <QColor>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QList>
#include <QPair>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QUrl>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

#include <functional>

#include "components/OutlinedLabel.h"
#include "pages/settings/RustInstanceSettingsPage.h"
#include "pages/settings/StarlingSettingsPage.h"
#include "pages/RustInstanceContentPage.h"
#include "pages/RustInstanceLogPage.h"
#include "utils/IconHelper.h"
#include "utils/ThemeManager.h"
#include "utils/UiMetrics.h"
#include "utils/horizon/HorizonAndroidApp.h"
#include "utils/horizon/HorizonHealth.h"
#include "utils/horizon/HorizonInstanceManager.h"
#include "utils/horizon/HorizonPaths.h"
#include "utils/horizon/HorizonRuntimeService.h"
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

/** 安卓端：把内置 Starling 的配置编号映射成实例工作区能用的 HorizonInstance */
HorizonInstance androidProfileInstance(const QString &instanceId)
{
    HorizonInstance result;
    if (!HorizonAndroidApp::isAndroidRuntime())
        return result;
    bool ok = false;
    const uint id = instanceId.toUInt(&ok);
    if (!ok)
        return result;
    const QVector<HorizonAndroidApp::ProfileInfo> profiles = HorizonAndroidApp::profiles();
    for (const HorizonAndroidApp::ProfileInfo &profile : profiles) {
        if (profile.id != id)
            continue;
        result.id = instanceId;
        result.name = profile.name;
        result.tag = QStringLiteral("26.3");
        result.minecraftDir = profile.dir;
        const QFileInfo info(profile.dir);
        if (info.exists())
            result.lastPlayed = info.lastModified();
        return result;
    }
    return result;
}

} // namespace

RustInstanceWorkspacePage::RustInstanceWorkspacePage(QWidget *parent)
    : QWidget(parent)
{
    initUI();

    connect(HorizonInstanceManager::instance(), &HorizonInstanceManager::changed, this,
            &RustInstanceWorkspacePage::onManagerChanged);
    connect(HorizonSession::instance(), &HorizonSession::gameStarted, this,
            &RustInstanceWorkspacePage::onGameStateChanged);
    connect(HorizonSession::instance(), &HorizonSession::gameStopped, this,
            &RustInstanceWorkspacePage::onGameStateChanged);
    connect(&m_sizeWatcher, &QFutureWatcher<qint64>::finished, this,
            &RustInstanceWorkspacePage::onSizeCalculated);

    setTab(Overview);
}

QString RustInstanceWorkspacePage::tabTitle(int tab)
{
    switch (tab) {
    case Overview:      return tr("概览");
    case Settings:      return tr("设置");
    case Saves:         return tr("存档");
    case Mods:          return tr("模组");
    case ResourcePacks: return tr("资源包");
    case ShaderPacks:   return tr("光影包");
    case DataPacks:     return tr("数据包");
    case Screenshots:   return tr("截图");
    case Logs:          return tr("日志");
    }
    return QString();
}

void RustInstanceWorkspacePage::initUI()
{
    QVBoxLayout *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    m_stack = new QStackedWidget(this);
    outer->addWidget(m_stack);

    // 0 概览
    m_stack->addWidget(buildOverviewPage());

    // 1 设置（安卓端用内置 Starling 的 android-launcher.json；电脑端仍是 Horizon 实例设置）
    if (HorizonAndroidApp::isAndroidRuntime()) {
        m_starlingSettingsPage = new StarlingSettingsPage(m_stack);
        connect(m_starlingSettingsPage, &StarlingSettingsPage::settingChanged, this,
                [this]() { refreshOverview(); });
        m_stack->addWidget(m_starlingSettingsPage);
    } else {
        m_settingsPage = new RustInstanceSettingsPage(m_stack);
        connect(m_settingsPage, &RustInstanceSettingsPage::upgradeRequested, this,
                &RustInstanceWorkspacePage::upgradeRequested);
        connect(m_settingsPage, &RustInstanceSettingsPage::rollbackRequested, this,
                &RustInstanceWorkspacePage::rollbackRequested);
        connect(m_settingsPage, &RustInstanceSettingsPage::healthCheckRequested, this,
                &RustInstanceWorkspacePage::healthCheckRequested);
        connect(m_settingsPage, &RustInstanceSettingsPage::prepareRequested, this,
                &RustInstanceWorkspacePage::prepareRequested);
        connect(m_settingsPage, &RustInstanceSettingsPage::accountRequested, this,
                &RustInstanceWorkspacePage::accountRequested);
        connect(m_settingsPage, &RustInstanceSettingsPage::instanceRemoved, this,
                &RustInstanceWorkspacePage::instanceRemoved);
        connect(m_settingsPage, &RustInstanceSettingsPage::settingChanged, this,
                [this]() { refreshOverview(); });
        m_stack->addWidget(m_settingsPage);
    }

    // 2~6 资源（布局与 Java 版资源页一致）
    m_savesPage = new RustInstanceContentPage(RustInstanceContentPage::Saves, m_stack);
    m_stack->addWidget(m_savesPage);
    m_modsPage = new RustInstanceContentPage(RustInstanceContentPage::Mods, m_stack);
    m_stack->addWidget(m_modsPage);
    m_rpPage = new RustInstanceContentPage(RustInstanceContentPage::ResourcePacks, m_stack);
    m_stack->addWidget(m_rpPage);
    m_spPage = new RustInstanceContentPage(RustInstanceContentPage::ShaderPacks, m_stack);
    m_stack->addWidget(m_spPage);
    m_dpPage = new RustInstanceContentPage(RustInstanceContentPage::DataPacks, m_stack);
    m_stack->addWidget(m_dpPage);

    // 7 截图
    m_screenshotsPage = new RustInstanceContentPage(RustInstanceContentPage::Screenshots, m_stack);
    m_stack->addWidget(m_screenshotsPage);

    // 8 日志
    m_logPage = new RustInstanceLogPage(m_stack);
    m_stack->addWidget(m_logPage);

    for (RustInstanceContentPage *page :
         {m_savesPage, m_modsPage, m_rpPage, m_spPage, m_dpPage, m_screenshotsPage}) {
        connect(page, &RustInstanceContentPage::changed, this,
                [this]() { refreshOverview(); });
        connect(page, &RustInstanceContentPage::browseRequested, this,
                &RustInstanceWorkspacePage::browseResourcesRequested);
        connect(page, &RustInstanceContentPage::askAiRequested, this,
                &RustInstanceWorkspacePage::askAiRequested);
    }
}

QWidget *RustInstanceWorkspacePage::buildOverviewPage()
{
    QWidget *page = new QWidget();
    QVBoxLayout *outer = new QVBoxLayout(page);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    QScrollArea *scrollArea = new QScrollArea(page);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollArea->setObjectName(QStringLiteral("overviewScrollArea"));

    QWidget *scrollContent = new QWidget(scrollArea);
    scrollContent->setObjectName(QStringLiteral("overviewScrollContent"));
    QVBoxLayout *mainLayout = new QVBoxLayout(scrollContent);
    mainLayout->setContentsMargins(24, 20, 24, 24);
    mainLayout->setSpacing(16);

    const QColor themeColor(ThemeManager::instance()->currentThemeColor());

    // ── 1. 头部卡片 ──
    QWidget *headerCard = new QWidget(scrollContent);
    headerCard->setObjectName(QStringLiteral("overviewHeaderCard"));
    QHBoxLayout *headerLayout = new QHBoxLayout(headerCard);
    headerLayout->setContentsMargins(20, 16, 20, 16);
    headerLayout->setSpacing(16);

    QLabel *iconLabel = new QLabel(headerCard);
    iconLabel->setObjectName(QStringLiteral("overviewIcon"));
    iconLabel->setFixedSize(56, 56);
    iconLabel->setAlignment(Qt::AlignCenter);
    headerLayout->addWidget(iconLabel);
    m_ovIcon = iconLabel;

    QVBoxLayout *headerInfo = new QVBoxLayout();
    headerInfo->setContentsMargins(0, 0, 0, 0);
    headerInfo->setSpacing(4);

    m_ovName = new OutlinedLabel(tr("未选择实例"), headerCard);
    m_ovName->setObjectName(QStringLiteral("overviewInstanceName"));
    headerInfo->addWidget(m_ovName);

    QHBoxLayout *tagRow = new QHBoxLayout();
    tagRow->setContentsMargins(0, 0, 0, 0);
    tagRow->setSpacing(8);
    m_ovVersion = new QLabel(headerCard);
    m_ovVersion->setObjectName(QStringLiteral("overviewTag"));
    tagRow->addWidget(m_ovVersion);
    m_ovState = new QLabel(headerCard);
    m_ovState->setObjectName(QStringLiteral("overviewTag"));
    tagRow->addWidget(m_ovState);
    m_ovLastPlayed = new QLabel(headerCard);
    m_ovLastPlayed->setObjectName(QStringLiteral("overviewSubText"));
    tagRow->addWidget(m_ovLastPlayed);
    tagRow->addStretch();
    headerInfo->addLayout(tagRow);

    headerLayout->addLayout(headerInfo, 1);

    m_ovLaunchBtn = new QPushButton(tr("启动游戏"), headerCard);
    m_ovLaunchBtn->setObjectName(QStringLiteral("overviewLaunchBtn"));
    m_ovLaunchBtn->setFixedSize(130, 44);
    m_ovLaunchBtn->setCursor(Qt::PointingHandCursor);
    connect(m_ovLaunchBtn, &QPushButton::clicked, this, [this]() {
        if (m_instanceId.isEmpty())
            return;
        if (isRunning(m_instanceId))
            HorizonSession::instance()->stopGame();
        else
            emit launchRequested(m_instanceId);
    });
    headerLayout->addWidget(m_ovLaunchBtn);

    mainLayout->addWidget(headerCard);

    // ── 2. 统计卡片行（和 Java 版一样的方形统计卡）──
    QWidget *statsRow = new QWidget(scrollContent);
    QHBoxLayout *statsLayout = new QHBoxLayout(statsRow);
    statsLayout->setContentsMargins(0, 0, 0, 0);
    statsLayout->setSpacing(12);

    auto createStatCard = [&](const QString &iconPath, const QString &title,
                              QLabel *&countLabel) -> QWidget * {
        QWidget *card = new QWidget(statsRow);
        card->setObjectName(QStringLiteral("overviewStatCard"));
        const int side = UiMetrics::kStatCardSize;
        card->setFixedSize(side, side);
        QVBoxLayout *layout = new QVBoxLayout(card);
        layout->setContentsMargins(8, 8, 8, 8);
        layout->setSpacing(6);
        layout->setAlignment(Qt::AlignVCenter);

        QLabel *icon = new QLabel(card);
        icon->setObjectName(QStringLiteral("overviewStatIcon"));
        icon->setAlignment(Qt::AlignCenter);
        icon->setFixedSize(36, 36);
        icon->setPixmap(IconHelper::loadColoredIcon(iconPath, themeColor, 20).pixmap(20, 20));
        layout->addWidget(icon, 0, Qt::AlignHCenter);

        QWidget *valueRow = new QWidget(card);
        QHBoxLayout *valueLayout = new QHBoxLayout(valueRow);
        valueLayout->setContentsMargins(0, 0, 0, 0);
        valueLayout->setSpacing(3);
        valueLayout->setAlignment(Qt::AlignHCenter);
        countLabel = new QLabel(QStringLiteral("--"), valueRow);
        countLabel->setObjectName(QStringLiteral("overviewStatCount"));
        countLabel->setAlignment(Qt::AlignCenter);
        valueLayout->addWidget(countLabel, 0, Qt::AlignBottom);
        if (!title.isEmpty()) {
            QLabel *titleLabel = new QLabel(title, valueRow);
            titleLabel->setObjectName(QStringLiteral("overviewStatTitle"));
            titleLabel->setAlignment(Qt::AlignCenter);
            valueLayout->addWidget(titleLabel, 0, Qt::AlignBottom);
        }
        layout->addWidget(valueRow, 0, Qt::AlignHCenter);
        return card;
    };

    const QList<QWidget *> statCards = {
        createStatCard(QStringLiteral(":/Images/Icons/nav_mods.svg"), tr("模组"), m_modCount),
        createStatCard(QStringLiteral(":/Images/Icons/nav_resourcepacks.svg"), tr("资源包"),
                       m_rpCount),
        createStatCard(QStringLiteral(":/Images/Icons/nav_shaders.svg"), tr("光影包"), m_spCount),
        createStatCard(QStringLiteral(":/Images/Icons/nav_worlds.svg"), tr("存档"), m_savesCount),
        createStatCard(QStringLiteral(":/Images/Icons/nav_datapacks.svg"), tr("数据包"),
                       m_dpCount),
        createStatCard(QStringLiteral(":/Images/Icons/size.svg"), QString(), m_sizeLabel),
    };
    for (int i = 0; i < statCards.size(); ++i) {
        // Starling 的 data pack 是按存档放的，这个实例级统计不适用。
        if (i == 4 && HorizonAndroidApp::isAndroidRuntime())
            continue;
        statsLayout->addWidget(statCards.at(i));
    }
    statsLayout->addStretch();
    mainLayout->addWidget(statsRow);

    // ── 3. 快捷操作 ──
    QWidget *actionsSection = new QWidget(scrollContent);
    actionsSection->setObjectName(QStringLiteral("overviewActionsSection"));
    QVBoxLayout *actionsLayout = new QVBoxLayout(actionsSection);
    actionsLayout->setContentsMargins(0, 0, 0, 0);
    actionsLayout->setSpacing(8);

    QLabel *actionsTitle = new QLabel(tr("快捷操作"), actionsSection);
    actionsTitle->setObjectName(QStringLiteral("overviewSectionTitle"));
    actionsLayout->addWidget(actionsTitle);

    QWidget *actionsGrid = new QWidget(actionsSection);
    QGridLayout *gridLayout = new QGridLayout(actionsGrid);
    gridLayout->setContentsMargins(0, 0, 0, 0);
    gridLayout->setSpacing(10);

    auto createActionBtn = [&](const QString &text, const QString &iconPath,
                               const std::function<void()> &onClick) {
        QPushButton *btn = new QPushButton(text, actionsGrid);
        btn->setObjectName(QStringLiteral("overviewActionBtn"));
        btn->setFixedHeight(42);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setIcon(IconHelper::loadColoredIcon(iconPath, themeColor, 18));
        btn->setIconSize(QSize(18, 18));
        connect(btn, &QPushButton::clicked, this, onClick);
        return btn;
    };

    auto openInstanceFolder = [this]() {
        if (m_instanceId.isEmpty())
            return;
        const QString dir = HorizonPaths::instanceDir(m_instanceId);
        QDir().mkpath(dir);
        QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
    };

    gridLayout->addWidget(createActionBtn(tr("打开文件夹"),
                                          QStringLiteral(":/Images/Icons/folder.svg"),
                                          openInstanceFolder),
                          0, 0);
    gridLayout->addWidget(createActionBtn(tr("Rust 版设置"),
                                          QStringLiteral(":/Images/Icons/instance_settings.svg"),
                                          [this]() { setTab(Settings); }),
                          0, 1);
    gridLayout->addWidget(createActionBtn(tr("模组管理"),
                                          QStringLiteral(":/Images/Icons/nav_mods.svg"),
                                          [this]() { setTab(Mods); }),
                          0, 2);
    gridLayout->addWidget(createActionBtn(tr("日志"),
                                          QStringLiteral(":/Images/Icons/nav_log.svg"),
                                          [this]() { setTab(Logs); }),
                          0, 3);
    gridLayout->addWidget(createActionBtn(tr("资源包"),
                                          QStringLiteral(":/Images/Icons/nav_resourcepacks.svg"),
                                          [this]() { setTab(ResourcePacks); }),
                          1, 0);
    gridLayout->addWidget(createActionBtn(tr("光影包"),
                                          QStringLiteral(":/Images/Icons/nav_shaders.svg"),
                                          [this]() { setTab(ShaderPacks); }),
                          1, 1);
    gridLayout->addWidget(createActionBtn(tr("存档管理"),
                                          QStringLiteral(":/Images/Icons/nav_worlds.svg"),
                                          [this]() { setTab(Saves); }),
                          1, 2);
    gridLayout->addWidget(createActionBtn(tr("数据包"),
                                          QStringLiteral(":/Images/Icons/nav_datapacks.svg"),
                                          [this]() { setTab(DataPacks); }),
                          1, 3);
    gridLayout->addWidget(createActionBtn(tr("截图管理"),
                                          QStringLiteral(":/Images/Icons/screenshot.svg"),
                                          [this]() { setTab(Screenshots); }),
                          2, 0);
    gridLayout->addWidget(createActionBtn(
                              HorizonAndroidApp::isAndroidRuntime() ? tr("账户管理")
                                                                    : tr("账号与登录"),
                              QStringLiteral(":/Images/Icons/nav_account.svg"),
                              [this]() { emit accountRequested(); }),
                          2, 1);
    if (HorizonAndroidApp::isAndroidRuntime()) {
        gridLayout->addWidget(createActionBtn(tr("皮肤"),
                                              QStringLiteral(":/Images/Icons/nav_mods.svg"),
                                              [this]() { emit skinsRequested(); }),
                              2, 2);
    }

    actionsLayout->addWidget(actionsGrid);
    mainLayout->addWidget(actionsSection);

    // ── 4. 实例路径 ──
    QWidget *pathCard = new QWidget(scrollContent);
    pathCard->setObjectName(QStringLiteral("overviewPathCard"));
    QHBoxLayout *pathLayout = new QHBoxLayout(pathCard);
    pathLayout->setContentsMargins(16, 12, 16, 12);
    pathLayout->setSpacing(8);

    QLabel *pathIcon = new QLabel(pathCard);
    pathIcon->setObjectName(QStringLiteral("overviewPathIcon"));
    pathIcon->setFixedSize(20, 20);
    pathIcon->setPixmap(IconHelper::loadColoredIcon(QStringLiteral(":/Images/Icons/folder.svg"),
                                                    themeColor, 16)
                            .pixmap(16, 16));
    pathLayout->addWidget(pathIcon);

    m_pathLabel = new QLabel(pathCard);
    m_pathLabel->setObjectName(QStringLiteral("overviewPathText"));
    m_pathLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_pathLabel->setWordWrap(true);
    pathLayout->addWidget(m_pathLabel, 1);

    mainLayout->addWidget(pathCard);
    mainLayout->addStretch();

    scrollArea->setWidget(scrollContent);
    outer->addWidget(scrollArea);
    return page;
}

bool RustInstanceWorkspacePage::isRunning(const QString &instanceId) const
{
    if (instanceId.isEmpty())
        return false;
    HorizonSession *session = HorizonSession::instance();
    return session->isGameRunning() && session->runningInstanceId() == instanceId;
}

QString RustInstanceWorkspacePage::stateText(const QString &instanceId) const
{
    if (HorizonAndroidApp::isAndroidRuntime()) {
        if (androidProfileInstance(instanceId).id.isEmpty())
            return tr("未选择实例");
        return HorizonAndroidApp::resourcesReady() ? tr("可启动") : tr("待准备资源");
    }
    const HorizonInstance instance =
        HorizonInstanceManager::instance()->instanceById(instanceId);
    if (instance.id.isEmpty())
        return tr("未选择实例");
    if (isRunning(instanceId))
        return tr("游戏运行中");
    if (instance.tag.isEmpty())
        return tr("未绑定版本");
    if (!HorizonPaths::isTagInstalled(instance.tag))
        return tr("版本未安装");
    if (!HorizonPaths::isTagPrepared(instance.tag))
        return tr("待准备资源");
    if (!HorizonPaths::hasTagSounds(instance.tag))
        return tr("缺音效文件");
    return tr("可以启动");
}

void RustInstanceWorkspacePage::updateLaunchButton()
{
    if (!m_ovLaunchBtn)
        return;
    const bool hasInstance =
        HorizonAndroidApp::isAndroidRuntime()
            ? !androidProfileInstance(m_instanceId).id.isEmpty()
            : !HorizonInstanceManager::instance()->instanceById(m_instanceId).id.isEmpty();
    const bool running = isRunning(m_instanceId);
    m_ovLaunchBtn->setEnabled(hasInstance);
    m_ovLaunchBtn->setText(running ? tr("停止游戏") : tr("启动游戏"));
}

void RustInstanceWorkspacePage::refreshOverview()
{
    if (!m_ovName)
        return;

    HorizonInstance instance;
    bool hasInstance = false;
    if (HorizonAndroidApp::isAndroidRuntime()) {
        instance = androidProfileInstance(m_instanceId);
        hasInstance = !instance.id.isEmpty();
    } else {
        HorizonInstanceManager *manager = HorizonInstanceManager::instance();
        instance = manager->instanceById(m_instanceId);
        hasInstance = !instance.id.isEmpty();
    }

    if (m_ovName)
        m_ovName->setText(hasInstance ? instance.name : tr("未选择实例"));

    if (m_ovIcon) {
        const QPixmap customIcon =
            (hasInstance && !instance.iconPath.isEmpty()) ? QPixmap(instance.iconPath) : QPixmap();
        if (!customIcon.isNull()) {
            m_ovIcon->setPixmap(customIcon.scaled(56, 56, Qt::KeepAspectRatio,
                                                  Qt::SmoothTransformation));
            m_ovIcon->setText(QString());
        } else {
            m_ovIcon->setPixmap(QPixmap());
            m_ovIcon->setText(hasInstance && !instance.name.isEmpty()
                                  ? instance.name.left(1).toUpper()
                                  : QString());
        }
    }

    if (m_ovVersion) {
        if (!hasInstance)
            m_ovVersion->setText(QString());
        else if (instance.tag.isEmpty())
            m_ovVersion->setText(tr("未绑定版本"));
        else if (HorizonAndroidApp::isAndroidRuntime())
            m_ovVersion->setText(tr("26.3 · 内置引擎"));
        else
            m_ovVersion->setText(tr("%1 · %2").arg(instance.tag,
                                                   HorizonPaths::gameVersionOfTag(instance.tag)));
        m_ovVersion->setVisible(m_ovVersion->text().size());
    }
    if (m_ovState) {
        m_ovState->setText(stateText(m_instanceId));
        m_ovState->setVisible(hasInstance);
    }
    if (m_ovLastPlayed) {
        m_ovLastPlayed->setText(instance.lastPlayed.isValid()
                                    ? tr("上次游玩: %1").arg(instance.lastPlayed.toString(
                                          QStringLiteral("yyyy-MM-dd hh:mm")))
                                    : tr("还没玩过"));
        m_ovLastPlayed->setVisible(hasInstance);
    }
    if (m_pathLabel)
        m_pathLabel->setText(hasInstance ? QDir::toNativeSeparators(
                                              HorizonPaths::instanceDir(m_instanceId))
                                         : QString());

    if (m_modCount)
        m_modCount->setText(hasInstance ? QString::number(countEntries(HorizonPaths::modsDir(m_instanceId))) : QStringLiteral("--"));
    if (m_rpCount)
        m_rpCount->setText(hasInstance ? QString::number(countEntries(HorizonPaths::resourcePacksDir(m_instanceId))) : QStringLiteral("--"));
    if (m_spCount)
        m_spCount->setText(hasInstance ? QString::number(countEntries(HorizonPaths::shaderPacksDir(m_instanceId))) : QStringLiteral("--"));
    if (m_dpCount)
        m_dpCount->setText(hasInstance ? QString::number(countEntries(HorizonPaths::datapacksDir(m_instanceId))) : QStringLiteral("--"));
    if (m_savesCount)
        m_savesCount->setText(hasInstance
                                  ? QString::number(HorizonMaintenance::worldCount(m_instanceId))
                                  : QStringLiteral("--"));
    if (m_sizeLabel) {
        if (!hasInstance)
            m_sizeLabel->setText(QStringLiteral("--"));
        else if (m_sizeTargetId != m_instanceId || m_sizeLabel->text().isEmpty()
                 || m_sizeLabel->text() == QStringLiteral("--"))
            m_sizeLabel->setText(tr("统计中"));
    }

    updateLaunchButton();
}

void RustInstanceWorkspacePage::startSizeCalculation()
{
    if (!m_sizeLabel)
        return;
    if (m_instanceId.isEmpty()) {
        m_sizeLabel->setText(QStringLiteral("--"));
        return;
    }
    if (m_sizeWatcher.isRunning())
        return;
    m_sizeTargetId = m_instanceId;
    m_sizeLabel->setText(tr("统计中"));
    const QString id = m_instanceId;
    m_sizeWatcher.setFuture(QtConcurrent::run([id]() {
        return HorizonMaintenance::instanceSize(id);
    }));
}

void RustInstanceWorkspacePage::onSizeCalculated()
{
    if (!m_sizeWatcher.isFinished() || !m_sizeLabel)
        return;
    const QString cameFrom = m_sizeTargetId;
    if (cameFrom == m_instanceId) {
        m_sizeLabel->setText(HorizonPaths::humanSize(m_sizeWatcher.result()));
    } else if (!m_instanceId.isEmpty()) {
        startSizeCalculation();
    }
}

RustInstanceContentPage *RustInstanceWorkspacePage::contentPageForTab(int tab) const
{
    switch (tab) {
    case Saves:         return m_savesPage;
    case Mods:          return m_modsPage;
    case ResourcePacks: return m_rpPage;
    case ShaderPacks:   return m_spPage;
    case DataPacks:     return m_dpPage;
    case Screenshots:   return m_screenshotsPage;
    default:            return nullptr;
    }
}

void RustInstanceWorkspacePage::setTab(int tab)
{
    if (tab < 0 || tab >= TabCount)
        return;
    m_currentTab = tab;
    if (m_stack)
        m_stack->setCurrentIndex(tab);

    if (tab == Overview) {
        refreshOverview();
        startSizeCalculation();
    } else if (tab == Settings) {
        if (m_settingsPage) {
            m_settingsPage->refreshFromManager();
            m_settingsPage->applyPageFilter(m_filterQuery);
        } else if (m_starlingSettingsPage) {
            m_starlingSettingsPage->refresh();
            m_starlingSettingsPage->applyPageFilter(m_filterQuery);
        }
    } else if (tab == Logs) {
        if (m_logPage) {
            m_logPage->refresh();
            m_logPage->applyPageFilter(m_filterQuery);
        }
    } else if (RustInstanceContentPage *page = contentPageForTab(tab)) {
        page->refresh();
        page->applyPageFilter(m_filterQuery);
    }
}

void RustInstanceWorkspacePage::setInstanceId(const QString &instanceId)
{
    const bool changed = (m_instanceId != instanceId);
    m_instanceId = instanceId;
    if (changed)
        m_sizeTargetId.clear();

    if (m_settingsPage)
        m_settingsPage->setInstanceId(instanceId);
    for (RustInstanceContentPage *page :
         {m_savesPage, m_modsPage, m_rpPage, m_spPage, m_dpPage, m_screenshotsPage}) {
        if (page)
            page->setInstanceId(instanceId);
    }
    if (m_logPage)
        m_logPage->setInstanceId(instanceId);

    refreshOverview();
    if (changed)
        setTab(m_currentTab);
}

void RustInstanceWorkspacePage::refresh()
{
    refreshOverview();
    if (m_currentTab == Overview) {
        startSizeCalculation();
    } else if (m_currentTab == Settings) {
        if (m_settingsPage) {
            m_settingsPage->refreshFromManager();
            m_settingsPage->applyPageFilter(m_filterQuery);
        } else if (m_starlingSettingsPage) {
            m_starlingSettingsPage->refresh();
            m_starlingSettingsPage->applyPageFilter(m_filterQuery);
        }
    } else if (m_currentTab == Logs) {
        if (m_logPage) {
            m_logPage->refresh();
            m_logPage->applyPageFilter(m_filterQuery);
        }
    } else if (RustInstanceContentPage *page = contentPageForTab(m_currentTab)) {
        page->refresh();
        page->applyPageFilter(m_filterQuery);
    }
}

void RustInstanceWorkspacePage::applyPageFilter(const QString &query)
{
    m_filterQuery = query;
    switch (m_currentTab) {
    case Overview:
        break;
    case Settings:
        if (m_settingsPage)
            m_settingsPage->applyPageFilter(query);
        else if (m_starlingSettingsPage)
            m_starlingSettingsPage->applyPageFilter(query);
        break;
    case Logs:
        if (m_logPage)
            m_logPage->applyPageFilter(query);
        break;
    default:
        if (RustInstanceContentPage *page = contentPageForTab(m_currentTab))
            page->applyPageFilter(query);
        break;
    }
}

void RustInstanceWorkspacePage::onManagerChanged()
{
    if (!isVisible())
        return;
    if (HorizonAndroidApp::isAndroidRuntime()) {
        // 安卓端的配置存在 android-launcher.json 里，不经过 HorizonInstanceManager。
        refresh();
        return;
    }
    if (!m_instanceId.isEmpty()
        && !HorizonInstanceManager::instance()->contains(m_instanceId))
        return;
    refresh();
}

void RustInstanceWorkspacePage::onGameStateChanged()
{
    if (!isVisible())
        return;
    refreshOverview();
}
