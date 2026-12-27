/**
 * @file   SideBar.cpp
 * @brief  侧边栏组件实现 - 手风琴式层级导航
 * @author BlockBox Team
 * @date   2026-05-10
 */
#include "SideBar.h"

#include <QDebug>
#include <QApplication>
#include <QDrag>
#include <QHBoxLayout>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QMouseEvent>
#include <QMimeData>
#include <QScrollArea>
#include <QSpacerItem>
#include <QPainter>
#include <QStyle>
#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>
#include <QSequentialAnimationGroup>
#include <QScrollBar>
#include <QSet>
#include <QShowEvent>
#include <QTimer>

#include "utils/SettingsManager.h"
#include "utils/UiDragDrop.h"
#include "utils/UiLayoutStore.h"
#include "utils/TouchScroll.h"
#include "utils/IconHelper.h"
#include "utils/FavoritesManager.h"
#include "utils/plugin/PluginManager.h"
#include "utils/ThemeManager.h"
#include "platform.h"
#include "utils/android/AndroidGraphicsLayer.h"

namespace {

constexpr int kSidebarWidthMin = 56;
constexpr int kSidebarWidthMax = 260;
constexpr int kSidebarWidthDefault = 76;
constexpr int kSidebarCompactBelow = 68;
constexpr int kSidebarExpandedAt = 120;
const char *const kSidebarWidthKey = "uiLayout/sidebarWidth";

/** 手机屏幕矮、导航项多时，把选中的一级导航滚进可视区域 */
void ensureParentVisible(QScrollArea *scrollArea, QPushButton *button)
{
    if (scrollArea && button)
        scrollArea->ensureWidgetVisible(button, 0, 8);
}

} // namespace

SideBar::SideBar(QWidget *parent)
    : QWidget(parent)
    , m_selectedParentIndex(0)
    , m_iconNormalColor("#666666")
    , m_iconSelectedColor("#10B981")
    , m_expandBtn(nullptr)
{
    setAttribute(Qt::WA_StyledBackground);

    // 选中图标初始取当前主题主色（深色主题下自动提亮，保证深底上看得清）
    m_iconSelectedColor = ThemeManager::instance()->accentTextColor();

    initUI();
}

SideBar::~SideBar()
{
}

void SideBar::initUI()
{
    const int savedWidth = qBound(
        kSidebarWidthMin,
        SettingsManager::instance()->getProperty(kSidebarWidthKey, kSidebarWidthDefault).toInt(),
        kSidebarWidthMax);
    m_sidebarWidth = savedWidth;
    m_displayMode = modeForWidth(savedWidth);
    setFixedWidth(savedWidth);

    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);
    m_mainLayout->setSpacing(0);

    // Create scroll area for navigation items
    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    m_scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    // 手机端：导航列比屏幕高时，手指可以直接上下拖动滚动（桌面端不受影响）
    TouchScroll::enableDragScroll(m_scrollArea);

    // Create scroll content widget
    m_scrollContent = new QWidget(m_scrollArea);
    m_scrollLayout = new QVBoxLayout(m_scrollContent);
    if (m_displayMode == SidebarDisplayMode::Expanded)
        m_scrollLayout->setContentsMargins(8, 8, 8, 8);
    else
        m_scrollLayout->setContentsMargins(0, 8, 0, 8);
    m_scrollLayout->setSpacing(6);
    // 编辑模式下左栏内部拖拽排序：只有这个容器接收拖放
    m_scrollContent->setAcceptDrops(false);
    m_scrollContent->installEventFilter(this);

    m_selectionHighlight = new QWidget(m_scrollContent);
    m_selectionHighlight->setObjectName("sidebarSelectionHighlight");
    m_selectionHighlight->setVisible(false);
    m_selectionHighlight->lower();

    // Build navigation structure and render parent items
    buildNavStructure();
    renderParentItems();

    m_scrollArea->setWidget(m_scrollContent);
    m_mainLayout->addWidget(m_scrollArea);

    // 子导航收起后的"展开"按钮（默认隐藏，子导航面板收起时显示）
    m_expandBtn = new QPushButton(this);
    m_expandBtn->setObjectName("sidebarExpandBtn");
    if (m_displayMode == SidebarDisplayMode::Default)
        m_expandBtn->setFixedSize(60, 56);
    else
        m_expandBtn->setFixedSize(48, 48);
    m_expandBtn->setIcon(QIcon(":/Images/Icons/expand.svg"));
    m_expandBtn->setIconSize(QSize(20, 20));
    m_expandBtn->setCursor(Qt::PointingHandCursor);
    m_expandBtn->setToolTip(tr("展开子导航"));
    m_expandBtn->setVisible(false);
    connect(m_expandBtn, &QPushButton::clicked, this, &SideBar::expandRequested);
    m_mainLayout->addWidget(m_expandBtn, 0, Qt::AlignHCenter);

    // Set initial selection state (button checked + icons only, no highlight animation yet)
    m_selectedParentIndex = 0;
    for (QPushButton *button : m_parentButtons)
    {
        if (button->property("parentIndex").toInt() == m_selectedParentIndex)
        {
            button->setChecked(true);
            break;
        }
    }
    refreshNavIcons();

    // 跟随主题主色刷新选中图标颜色
    connect(ThemeManager::instance(), &ThemeManager::themeColorChanged, this, [this](const QString &) {
        m_iconSelectedColor = ThemeManager::instance()->accentTextColor();
        refreshNavIcons();
    });

    // 明暗切换：未选中 SVG 图标默认灰度要跟着变，否则深色底上仍是浅色主题的 #666
    auto applyThemeIconNormal = [this]() {
        ThemeManager *tm = ThemeManager::instance();
        m_iconNormalColor = (tm->currentTheme() == ThemeManager::DarkTheme)
                                ? QColor(QStringLiteral("#9CA3AF"))
                                : QColor(QStringLiteral("#666666"));
        m_iconSelectedColor = tm->accentTextColor();
        refreshNavIcons();
    };
    connect(ThemeManager::instance(), &ThemeManager::themeChanged, this,
            [applyThemeIconNormal](ThemeManager::ThemeType) { applyThemeIconNormal(); });
    applyThemeIconNormal();

    // 界面编辑：顺序变化时重建；选中项 / 编辑模式切换时更新高亮
    UiLayoutStore *layoutStore = UiLayoutStore::instance();
    connect(layoutStore, &UiLayoutStore::layoutChanged, this, [this](const QString &scope) {
        if (scope == QLatin1String("sidebar"))
            refreshNavStructure();
    });
    connect(layoutStore, &UiLayoutStore::selectionChanged, this, &SideBar::applyEditHighlights);
    connect(layoutStore, &UiLayoutStore::editModeChanged, this, [this](bool enabled) {
        applyEditHighlights();
        applyCheckedState();
        if (m_scrollContent)
            m_scrollContent->setAcceptDrops(enabled);
        // 编辑模式下只保留导航项的选中/拖拽，展开子导航和底部更新入口都锁住
        if (m_expandBtn)
            m_expandBtn->setEnabled(!enabled);
        if (m_updateButton)
            m_updateButton->setEnabled(!enabled);
        if (!enabled) {
            m_dragPressButton = nullptr;
            if (m_dropIndicator)
                m_dropIndicator->hideLine();
        }
        // 用户隐藏的入口在编辑态显示、普通态隐藏，切换模式后按新状态重排一次
        refreshNavStructure();
    });
    if (m_scrollContent)
        m_scrollContent->setAcceptDrops(layoutStore->isEditMode());
}

SideBar::SidebarDisplayMode SideBar::modeForWidth(int width) const
{
    if (width < kSidebarCompactBelow)
        return SidebarDisplayMode::Compact;
    if (width >= kSidebarExpandedAt)
        return SidebarDisplayMode::Expanded;
    return SidebarDisplayMode::Default;
}

void SideBar::clearParentItemWidgets()
{
    if (!m_scrollLayout)
        return;
    while (QLayoutItem *item = m_scrollLayout->takeAt(0))
    {
        if (QWidget *w = item->widget())
        {
            w->hide();
            w->deleteLater();
        }
        delete item;
    }
    m_parentButtons.clear();
    m_parentIconLabels.clear();
    m_parentTextLabels.clear();
    m_dragPressButton = nullptr;
    m_suppressNextClick = false;
}

void SideBar::setSidebarWidth(int width)
{
    width = qBound(kSidebarWidthMin, width, kSidebarWidthMax);
    if (m_sidebarWidth == width)
        return;

    m_sidebarWidth = width;
    setFixedWidth(width);

    const SidebarDisplayMode mode = modeForWidth(width);
    if (mode != m_displayMode)
    {
        m_displayMode = mode;
        applyDisplayMode();
    }

    SettingsManager::instance()->setProperty(kSidebarWidthKey, width);
    emit sidebarWidthChanged(width);
}

void SideBar::applyDisplayMode()
{
    if (m_scrollLayout)
    {
        if (m_displayMode == SidebarDisplayMode::Expanded)
            m_scrollLayout->setContentsMargins(8, 8, 8, 8);
        else
            m_scrollLayout->setContentsMargins(0, 8, 0, 8);
    }

    clearParentItemWidgets();
    renderParentItems();

    for (QPushButton *button : m_parentButtons)
    {
        if (button->property("parentIndex").toInt() == m_selectedParentIndex)
        {
            button->setChecked(true);
            ensureParentVisible(m_scrollArea, button);
            break;
        }
    }
    refreshNavIcons();
    initSelectionHighlight();
    applyEditHighlights();
    // 刚重建的按钮要等布局跑完才有正确 y 坐标，下一轮事件循环再贴一次指示条
    QTimer::singleShot(0, this, [this]() { initSelectionHighlight(); });

    if (m_expandBtn)
    {
        if (m_displayMode == SidebarDisplayMode::Default)
            m_expandBtn->setFixedSize(60, 56);
        else
            m_expandBtn->setFixedSize(48, 48);
    }
}

void SideBar::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (!event->spontaneous())
    {
        initSelectionHighlight();
        animateEntrance();
    }
}

void SideBar::buildNavStructure()
{
    SettingsManager *settings = SettingsManager::instance();
    UiLayoutStore *layoutStore = UiLayoutStore::instance();
    PluginManager *pluginManager = PluginManager::instance();
    const QList<PluginPageEntry> pluginEntries = pluginManager->enabledMoreEntries();

    m_parentItems.clear();

    // 首页 - 无子项。设置里可以隐藏：数据项照旧保留、只是不在侧边栏渲染，
    // 否则「发布 / 更多 / 反馈」这些按索引定位的入口会整体前移一位
    {
        NavItem home;
        home.id = QStringLiteral("home");
        home.text = tr("首页");
        home.iconPath = ":/Images/Icons/nav_home.svg";
        home.isParentItem = true;
        home.hideInSidebar = !settings->isHomeButtonVisible() || layoutStore->isInMore(home.id);
        m_parentItems.append(home);
    }

    // 资源 - 有子项（含分组），子导航内容随版本（Java版/基岩版）切换
    {
        NavItem resources;
        resources.id = QStringLiteral("resources");
        resources.text = tr("资源");
        resources.iconPath = ":/Images/Icons/nav_resources.svg";
        resources.isParentItem = true;
        resources.hideInSidebar = !settings->isResourcesButtonVisible()
                                 || layoutStore->isInMore(resources.id);

        if (m_rustMode)
        {
            // 与 Java 版同一套资源结构：新游戏 / 社区资源
            NavItem newGameSection;
            newGameSection.text = tr("新游戏");
            newGameSection.isSectionLabel = true;

            NavItem installInstance;
#ifdef Q_OS_ANDROID
            installInstance.text = tr("版本与资源");
#else
            installInstance.text = tr("安装新实例");
#endif
            installInstance.iconPath = ":/Images/Icons/nav_install.svg";
            newGameSection.children.append(installInstance);

            NavItem downloadModpack;
            downloadModpack.text = tr("下载整合包");
            downloadModpack.iconPath = ":/Images/Icons/nav_download.svg";
            newGameSection.children.append(downloadModpack);

            NavItem importModpack;
            importModpack.text = tr("导入整合包");
            importModpack.iconPath = ":/Images/Icons/nav_import.svg";
            newGameSection.children.append(importModpack);

            resources.children.append(newGameSection);

            NavItem gameResSection;
            gameResSection.text = tr("社区资源");
            gameResSection.isSectionLabel = true;

            NavItem mods;
            mods.text = tr("模组");
            mods.iconPath = ":/Images/Icons/nav_mods.svg";
            gameResSection.children.append(mods);

            NavItem resourcepacks;
            resourcepacks.text = tr("资源包");
            resourcepacks.iconPath = ":/Images/Icons/nav_resourcepacks.svg";
            gameResSection.children.append(resourcepacks);

            NavItem shaders;
            shaders.text = tr("光影包");
            shaders.iconPath = ":/Images/Icons/nav_shaders.svg";
            gameResSection.children.append(shaders);

            NavItem datapacks;
            datapacks.text = tr("数据包");
            datapacks.iconPath = ":/Images/Icons/nav_datapacks.svg";
            gameResSection.children.append(datapacks);

            resources.children.append(gameResSection);
        }
        else if (m_bedrockMode)
        {
            // ── 基岩版资源子导航：新游戏 / 社区资源 / 收藏夹 ──
            // 新游戏分组
            NavItem newGameSection;
            newGameSection.text = tr("新游戏");
            newGameSection.isSectionLabel = true;

            NavItem installVersion;
            installVersion.text = tr("安装新实例");
            installVersion.iconPath = ":/Images/Icons/nav_install.svg";
            newGameSection.children.append(installVersion);

            resources.children.append(newGameSection);

            // 社区资源分组
            NavItem communitySection;
            communitySection.text = tr("社区资源");
            communitySection.isSectionLabel = true;

            NavItem rp;
            rp.text = tr("资源包");
            rp.iconPath = ":/Images/Icons/nav_resourcepacks.svg";
            communitySection.children.append(rp);

            NavItem tp;
            tp.text = tr("材质包");
            tp.iconPath = ":/Images/Icons/nav_textures.svg";
            communitySection.children.append(tp);

            NavItem map;
            map.text = tr("地图");
            map.iconPath = ":/Images/Icons/nav_worlds.svg";
            communitySection.children.append(map);

            NavItem script;
            script.text = tr("脚本");
            script.iconPath = ":/Images/Icons/nav_scripts.svg";
            communitySection.children.append(script);

            NavItem addon;
            addon.text = tr("附加包");
            addon.iconPath = ":/Images/Icons/nav_mods.svg";
            communitySection.children.append(addon);

            resources.children.append(communitySection);
        }
        else
        {
            // 新游戏分组
            NavItem newGameSection;
            newGameSection.text = tr("新游戏");
            newGameSection.isSectionLabel = true;

            NavItem installInstance;
            installInstance.text = tr("安装新实例");
            installInstance.iconPath = ":/Images/Icons/nav_install.svg";
            newGameSection.children.append(installInstance);

            NavItem downloadModpack;
            downloadModpack.text = tr("下载整合包");
            downloadModpack.iconPath = ":/Images/Icons/nav_download.svg";
            newGameSection.children.append(downloadModpack);

            NavItem importModpack;
            importModpack.text = tr("导入整合包");
            importModpack.iconPath = ":/Images/Icons/nav_import.svg";
            newGameSection.children.append(importModpack);

            resources.children.append(newGameSection);

            // 社区资源分组
            NavItem gameResSection;
            gameResSection.text = tr("社区资源");
            gameResSection.isSectionLabel = true;

            NavItem mods;
            mods.text = tr("模组");
            mods.iconPath = ":/Images/Icons/nav_mods.svg";
            gameResSection.children.append(mods);

            NavItem datapacks;
            datapacks.text = tr("数据包");
            datapacks.iconPath = ":/Images/Icons/nav_datapacks.svg";
            gameResSection.children.append(datapacks);

            NavItem resourcepacks;
            resourcepacks.text = tr("资源包");
            resourcepacks.iconPath = ":/Images/Icons/nav_resourcepacks.svg";
            gameResSection.children.append(resourcepacks);

            NavItem shaders;
            shaders.text = tr("光影包");
            shaders.iconPath = ":/Images/Icons/nav_shaders.svg";
            gameResSection.children.append(shaders);

            NavItem worlds;
            worlds.text = tr("世界");
            worlds.iconPath = ":/Images/Icons/nav_worlds.svg";
            gameResSection.children.append(worlds);

            NavItem skins;
            skins.text = tr("皮肤");
            skins.iconPath = ":/Images/Icons/nav_skins.svg";
            gameResSection.children.append(skins);

            NavItem projections;
            projections.text = tr("投影");
            projections.iconPath = ":/Images/Icons/nav_projection.svg";
            gameResSection.children.append(projections);

            NavItem forumPlugins;
            forumPlugins.text = tr("插件");
            forumPlugins.iconPath = ":/Images/Icons/nav_plugin.svg";
            gameResSection.children.append(forumPlugins);

            resources.children.append(gameResSection);
        }

        // 收藏夹分组（Java / 基岩版 / Rust 版各自独立存储，左栏都显示）
        {
            NavItem favSection;
            favSection.text = tr("收藏夹");
            favSection.isSectionLabel = true;

            NavItem newFav;
            newFav.text = tr("新建收藏夹");
            newFav.iconPath = ":/Images/Icons/nav_folder_plus.svg";
            favSection.children.append(newFav);

            // 动态读取当前版本模式的收藏夹列表
            QList<FavoriteFolder> folders = FavoritesManager::instance()->folders();
            for (const FavoriteFolder &f : folders)
            {
                NavItem favItem;
                favItem.text = f.name;
                favItem.iconPath = ":/Images/Icons/nav_folder.svg";
                // 通过 property 携带分组 ID，便于 MainWindow 在点击时获取
                favItem.data = f.id;
                favSection.children.append(favItem);
            }

            resources.children.append(favSection);
        }

        m_parentItems.append(resources);
    }

    // 设置 - 有子项（按大分类分组：启动器 / 游戏 / AI / 更多）
    // 分组标签只影响子导航的视觉分段；子项序号仍按出现顺序连续排，
    // 与设置页内容堆栈的页签顺序一一对应。
    {
        NavItem settingsItem;
        settingsItem.id = QStringLiteral("settings");
        settingsItem.text = tr("设置");
        settingsItem.iconPath = ":/Images/Icons/nav_settings.svg";
        settingsItem.isParentItem = true;
        settingsItem.hideInSidebar = !settings->isSettingsButtonVisible()
                                     || layoutStore->isInMore(settingsItem.id);

        const auto makeSection = [](const QString &title) {
            NavItem section;
            section.text = title;
            section.isSectionLabel = true;
            return section;
        };
        const auto makeChild = [](const QString &text, const QString &iconPath) {
            NavItem child;
            child.text = text;
            child.iconPath = iconPath;
            return child;
        };

        // ── 启动器：常规 / 样式 / 按键绑定 / 高级 / 插件 ──
        NavItem launcherSection = makeSection(tr("启动器"));
        launcherSection.children.append(makeChild(tr("常规"), ":/Images/Icons/nav_general.svg"));
        launcherSection.children.append(makeChild(tr("样式"), ":/Images/Icons/nav_appearance.svg"));
        // 操作设置：手机 / 平板一直有；电脑端支持屏幕触屏控制的平台也显示，
        // 方便触屏电脑开关屏幕按键、改键位布局
        if (Platform::isMobile() || Platform::supportsDesktopTouchControls())
            launcherSection.children.append(makeChild(tr("操作设置"), ":/Images/Icons/nav_control.svg"));
        launcherSection.children.append(makeChild(tr("按键绑定"), ":/Images/Icons/nav_advanced.svg"));
        // 高级设置里是 JVM 参数等 Java 版专属项，基岩版 / Rust 版不显示
        if (!m_bedrockMode && !m_rustMode)
            launcherSection.children.append(makeChild(tr("高级"), ":/Images/Icons/nav_advanced.svg"));
        // 插件管理是独立整页（设置内容堆栈里没有这一页）：不占内容页的序号，
        // 点击时由主窗口按插件页序号转到插件整页
        NavItem pluginManage;
        pluginManage.text = tr("插件");
        pluginManage.iconPath = ":/Images/Icons/nav_plugin.svg";
        pluginManage.opensSeparatePage = true;
        launcherSection.children.append(pluginManage);
        settingsItem.children.append(launcherSection);

        // ── 游戏：全局游戏 / 实例 / Java（按版本模式换成对应页面）──
        NavItem gameSection = makeSection(tr("游戏"));
        if (m_rustMode)
        {
            gameSection.children.append(makeChild(tr("Rust 版"), ":/Images/Icons/edition_rust.svg"));
        }
        else
        {
            gameSection.children.append(makeChild(tr("全局游戏"), ":/Images/Icons/nav_game.svg"));
            if (!m_bedrockMode)
            {
                gameSection.children.append(makeChild(tr("实例"), ":/Images/Icons/nav_instance.svg"));
                gameSection.children.append(makeChild(tr("Java"), ":/Images/Icons/nav_java.svg"));
                // 图形层只有安卓的 Java 版才有：渲染层 / 画面优化 / 图形层包
                if (AndroidGraphicsLayer::isSupported())
                    gameSection.children.append(makeChild(tr("图形层"), ":/Images/Icons/nav_game.svg"));
            }
        }
        settingsItem.children.append(gameSection);

        // ── AI：常规 / 服务商 / MCP ──
        NavItem aiSection = makeSection(QStringLiteral("AI"));
        aiSection.children.append(makeChild(tr("常规"), ":/Images/Icons/nav_ai.svg"));
        aiSection.children.append(makeChild(tr("服务商"), ":/Images/Icons/server.svg"));
        aiSection.children.append(makeChild(tr("MCP"), ":/Images/Icons/nav_plugin.svg"));
        settingsItem.children.append(aiSection);

        // ── 更多：投影编辑器 / 系统信息 / 关于 ──
        NavItem moreSection = makeSection(tr("更多"));
        if (!m_bedrockMode && !m_rustMode)
            moreSection.children.append(makeChild(tr("投影编辑器"), ":/Images/Icons/brush.svg"));
        moreSection.children.append(makeChild(tr("系统信息"), ":/Images/Icons/nav_system.svg"));
        moreSection.children.append(makeChild(tr("关于"), ":/Images/Icons/nav_about.svg"));
        settingsItem.children.append(moreSection);

        m_parentItems.append(settingsItem);
    }

    // AI 助手 - 无子项
    {
        NavItem ai;
        ai.id = QStringLiteral("ai");
        ai.text = tr("AI 助手");
        ai.iconPath = ":/Images/Icons/nav_ai.svg";
        ai.isParentItem = true;
        ai.hideInSidebar = layoutStore->isInMore(ai.id);
        m_parentItems.append(ai);
    }

    // 实例管理 - 有子项（含分组），不在侧边栏显示，通过顶部实例图标进入
    {
        NavItem instanceManage;
        instanceManage.id = QStringLiteral("instanceManage");
        instanceManage.text = tr("实例管理");
        instanceManage.iconPath = ":/Images/Icons/nav_instance.svg";
        instanceManage.isParentItem = true;
        instanceManage.hideInSidebar = true;

        if (m_rustMode)
        {
            // Rust 版实例管理：和 Java 版同一套分组（管理 / 资源 / 日志）
            NavItem manageSection;
            manageSection.text = tr("管理");
            manageSection.isSectionLabel = true;

            NavItem overview;
            overview.text = tr("概览");
            overview.iconPath = ":/Images/Icons/overview.svg";
            manageSection.children.append(overview);

            NavItem instSettings;
            instSettings.text = tr("设置");
            instSettings.iconPath = ":/Images/Icons/instance_settings.svg";
            manageSection.children.append(instSettings);

            instanceManage.children.append(manageSection);

            NavItem resourceSection;
            resourceSection.text = tr("资源");
            resourceSection.isSectionLabel = true;

            NavItem saves;
            saves.text = tr("存档");
            saves.iconPath = ":/Images/Icons/nav_worlds.svg";
            resourceSection.children.append(saves);

            NavItem rustMods;
            rustMods.text = tr("模组");
            rustMods.iconPath = ":/Images/Icons/nav_mods.svg";
            resourceSection.children.append(rustMods);

            NavItem rustResourcepack;
            rustResourcepack.text = tr("资源包");
            rustResourcepack.iconPath = ":/Images/Icons/nav_resourcepacks.svg";
            resourceSection.children.append(rustResourcepack);

            NavItem rustShader;
            rustShader.text = tr("光影包");
            rustShader.iconPath = ":/Images/Icons/nav_shaders.svg";
            resourceSection.children.append(rustShader);

            NavItem rustDatapacks;
            rustDatapacks.text = tr("数据包");
            rustDatapacks.iconPath = ":/Images/Icons/nav_datapacks.svg";
            resourceSection.children.append(rustDatapacks);

            NavItem rustScreenshot;
            rustScreenshot.text = tr("截图");
            rustScreenshot.iconPath = ":/Images/Icons/screenshot.svg";
            resourceSection.children.append(rustScreenshot);

            instanceManage.children.append(resourceSection);

            NavItem rustLogSection;
            rustLogSection.text = tr("日志");
            rustLogSection.isSectionLabel = true;

            NavItem rustLogItem;
            rustLogItem.text = tr("日志");
            rustLogItem.iconPath = ":/Images/Icons/nav_log.svg";
            rustLogSection.children.append(rustLogItem);

            instanceManage.children.append(rustLogSection);
        }
        else
        {
        // 管理分组
        NavItem manageSection;
        manageSection.text = tr("管理");
        manageSection.isSectionLabel = true;

        NavItem overview;
        overview.text = tr("概览");
        overview.iconPath = ":/Images/Icons/overview.svg";
        manageSection.children.append(overview);

        NavItem instSettings;
        instSettings.text = tr("设置");
        instSettings.iconPath = ":/Images/Icons/instance_settings.svg";
        manageSection.children.append(instSettings);

        NavItem modify;
        modify.text = tr("修改");
        modify.iconPath = ":/Images/Icons/modify.svg";
        manageSection.children.append(modify);

        NavItem exportPack;
        exportPack.text = tr("导出整合包");
        exportPack.iconPath = ":/Images/Icons/export.svg";
        manageSection.children.append(exportPack);

        NavItem lanTransfer;
        lanTransfer.text = tr("文件传输");
        lanTransfer.iconPath = ":/Images/Icons/share.svg";
        manageSection.children.append(lanTransfer);

        instanceManage.children.append(manageSection);

        // 资源分组
        NavItem resourceSection;
        resourceSection.text = tr("资源");
        resourceSection.isSectionLabel = true;

        NavItem saves;
        saves.text = tr("存档");
        saves.iconPath = ":/Images/Icons/nav_worlds.svg";
        resourceSection.children.append(saves);

        NavItem server;
        server.text = tr("服务器");
        server.iconPath = ":/Images/Icons/server.svg";
        resourceSection.children.append(server);

        NavItem projection;
        projection.text = tr("投影");
        projection.iconPath = ":/Images/Icons/list.svg";
        resourceSection.children.append(projection);

        NavItem screenshot;
        screenshot.text = tr("截图");
        screenshot.iconPath = ":/Images/Icons/screenshot.svg";
        resourceSection.children.append(screenshot);

        NavItem recordings;
        recordings.text = tr("录像");
        recordings.iconPath = ":/Images/Icons/nav_recording.svg";
        resourceSection.children.append(recordings);

        NavItem mods;
        mods.text = tr("模组");
        mods.iconPath = ":/Images/Icons/nav_mods.svg";
        resourceSection.children.append(mods);

        NavItem resourcepack;
        resourcepack.text = tr("资源包");
        resourcepack.iconPath = ":/Images/Icons/nav_resourcepacks.svg";
        resourceSection.children.append(resourcepack);

        NavItem shader;
        shader.text = tr("光影包");
        shader.iconPath = ":/Images/Icons/nav_shaders.svg";
        resourceSection.children.append(shader);

        NavItem datapacks;
        datapacks.text = tr("数据包");
        datapacks.iconPath = ":/Images/Icons/nav_datapacks.svg";
        resourceSection.children.append(datapacks);

        instanceManage.children.append(resourceSection);

        // 日志分组
        NavItem logSection;
        logSection.text = tr("日志");
        logSection.isSectionLabel = true;

        NavItem logItem;
        logItem.text = tr("日志");
        logItem.iconPath = ":/Images/Icons/nav_log.svg";
        logSection.children.append(logItem);

        instanceManage.children.append(logSection);
        }

        m_parentItems.append(instanceManage);
    }

    // 社区 - 方块盒子论坛首页，无子项（常驻显示）；联机大厅是社区页内的子页面
    {
        NavItem community;
        community.id = QStringLiteral("community");
        community.text = tr("社区");
        community.iconPath = ":/Images/Icons/nav_forum.svg";
        community.isParentItem = true;
        community.hideInSidebar = layoutStore->isInMore(community.id);
        m_parentItems.append(community);
    }

    // 发布 - 内容发布入口（资源 / 帖子），无子项
    {
        NavItem publish;
        publish.id = QStringLiteral("publish");
        publish.text = tr("发布");
        publish.iconPath = ":/Images/Icons/nav_publish.svg";
        publish.isParentItem = true;
        publish.hideInSidebar = layoutStore->isInMore(publish.id);
        m_parentItems.append(publish);
    }

    // 更多 - 一级入口放不下的分类都收在这里（顺序与 MorePage 的卡片一致）
    {
        NavItem more;
        more.id = QStringLiteral("more");
        more.text = tr("更多");
        more.iconPath = ":/Images/Icons/grid.svg";
        more.isParentItem = true;
        more.hideInSidebar = layoutStore->isInMore(more.id);

        NavItem library;
        library.text = tr("方块图书馆");
        library.iconPath = ":/Images/Icons/nav_library.svg";
        more.children.append(library);

        NavItem skinStation;
        skinStation.text = tr("方块皮肤站");
        skinStation.iconPath = ":/Images/Icons/nav_skins.svg";
        more.children.append(skinStation);

        NavItem seedMap;
        seedMap.text = tr("种子地图");
        seedMap.iconPath = ":/Images/Icons/map.svg";
        more.children.append(seedMap);

        NavItem projectionEditor;
        projectionEditor.text = tr("投影编辑器");
        projectionEditor.iconPath = ":/Images/Icons/brush.svg";
        more.children.append(projectionEditor);

        NavItem fileTransfer;
        fileTransfer.text = tr("文件传输");
        fileTransfer.iconPath = ":/Images/Icons/share.svg";
        more.children.append(fileTransfer);

        NavItem multiThreadDownload;
        multiThreadDownload.text = tr("多线程下载");
        multiThreadDownload.iconPath = ":/Images/Icons/download.svg";
        more.children.append(multiThreadDownload);

        NavItem memoryOptimize;
        memoryOptimize.text = tr("内存优化");
        memoryOptimize.iconPath = ":/Images/Icons/memory.svg";
        more.children.append(memoryOptimize);

        NavItem migration;
        migration.text = tr("迁移向导");
        migration.iconPath = ":/Images/Icons/nav_import.svg";
        more.children.append(migration);

        NavItem onboarding;
        onboarding.text = tr("新手引导");
        onboarding.iconPath = ":/Images/Icons/tip.svg";
        more.children.append(onboarding);

        // 插件提供的入口（manifest.ui.moreEntries，需 ui:page 权限）：
        // 追加在内置项之后，顺序与更多页「插件入口」卡片一致
        for (const PluginPageEntry &entry : pluginEntries)
        {
            const PluginInfo info = pluginManager->pluginById(entry.pluginId);
            NavItem pluginEntry;
            pluginEntry.text = entry.title;
            const QString iconPath = pluginManager->pluginEntryIconPath(info, entry);
            if (iconPath.isEmpty())
            {
                pluginEntry.iconPath = ":/Images/Icons/nav_plugin.svg";
            }
            else
            {
                pluginEntry.iconPath = iconPath;
                // PNG 图标不染色；SVG 仍按主题色渲染
                pluginEntry.iconIsSvg = iconPath.endsWith(QStringLiteral(".svg"),
                                                          Qt::CaseInsensitive);
            }
            pluginEntry.data = QStringLiteral("plugin:%1:%2").arg(entry.pluginId, entry.id);
            more.children.append(pluginEntry);
        }

        m_parentItems.append(more);
    }
    // 反馈 - 侧边栏底部的反馈列表入口，无子项
    {
        NavItem feedback;
        feedback.id = QStringLiteral("feedback");
        feedback.text = tr("反馈");
        feedback.iconPath = ":/Images/Icons/feedback.svg";
        feedback.isParentItem = true;
        feedback.hideInSidebar = layoutStore->isInMore(feedback.id);
        m_parentItems.append(feedback);
    }

    // 更多页入口被搬到左栏后，作为一级导航项追加在后面（未搬过来时保持隐藏）。
    // 它们的逻辑索引从 9 起，主窗口按 id 路由到对应页面。
    for (const QString &entryId : UiLayoutStore::defaultMoreOrder()) {
        const UiLayoutStore::Meta meta = layoutStore->metaFor(entryId);
        NavItem item;
        item.id = entryId;
        item.text = meta.title;
        item.iconPath = meta.iconPath;
        item.isParentItem = true;
        item.hideInSidebar = !layoutStore->isInSidebar(entryId);
        item.data = entryId;
        m_parentItems.append(item);
    }
    for (const PluginPageEntry &entry : pluginEntries) {
        const PluginInfo info = pluginManager->pluginById(entry.pluginId);
        NavItem item;
        item.id = UiLayoutStore::pluginEntryId(entry.pluginId, entry.id);
        item.text = entry.title;
        const QString iconPath = pluginManager->pluginEntryIconPath(info, entry);
        if (iconPath.isEmpty()) {
            item.iconPath = QStringLiteral(":/Images/Icons/nav_plugin.svg");
        } else {
            item.iconPath = iconPath;
            item.iconIsSvg = iconPath.endsWith(QStringLiteral(".svg"), Qt::CaseInsensitive);
        }
        item.isParentItem = true;
        item.hideInSidebar = !layoutStore->isInSidebar(item.id);
        item.data = item.id;
        m_parentItems.append(item);
    }
}

void SideBar::renderParentItems()
{
    m_parentButtons.clear();
    m_parentIconLabels.clear();
    m_parentTextLabels.clear();

    UiLayoutStore *store = UiLayoutStore::instance();
    const bool editMode = store->isEditMode();

    auto addItemButton = [this](int i)
    {
        const NavItem &item = m_parentItems[i];
        const bool editHidden = UiLayoutStore::instance()->isEditMode()
            && UiLayoutStore::instance()->isItemHidden(QStringLiteral("sidebar"), item.id);

        QPushButton *button = new QPushButton(m_scrollContent);
        button->setObjectName("parentNavButton");
        button->setCheckable(true);
        button->setProperty("parentIndex", i);
        button->setProperty("itemId", item.id);
        button->setProperty("iconPath", item.iconPath);
        button->setProperty("editHidden", editHidden);
        button->setCursor(Qt::PointingHandCursor);
        button->setToolTip(item.text);

        QLabel *iconLabel = new QLabel(button);
        iconLabel->setObjectName("parentNavIconLabel");
        iconLabel->setFixedSize(24, 24);
        iconLabel->setAlignment(Qt::AlignCenter);

        QLabel *textLabel = new QLabel(item.text, button);
        textLabel->setObjectName("parentNavTextLabel");
        textLabel->setProperty("sidebarExpanded",
                               m_displayMode == SidebarDisplayMode::Expanded);
        textLabel->setProperty("sidebarHidden", editHidden);

        if (m_displayMode == SidebarDisplayMode::Expanded)
        {
            button->setFixedHeight(44);
            button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
            auto *btnLayout = new QHBoxLayout(button);
            btnLayout->setContentsMargins(12, 0, 12, 0);
            btnLayout->setSpacing(10);
            textLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
            textLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
            btnLayout->addWidget(iconLabel, 0, Qt::AlignVCenter);
            btnLayout->addWidget(textLabel, 1, Qt::AlignVCenter);
        }
        else if (m_displayMode == SidebarDisplayMode::Compact)
        {
            button->setFixedSize(48, 48);
            auto *btnLayout = new QVBoxLayout(button);
            btnLayout->setContentsMargins(0, 0, 0, 0);
            btnLayout->setSpacing(0);
            btnLayout->addStretch(1);
            btnLayout->addWidget(iconLabel, 0, Qt::AlignCenter);
            btnLayout->addStretch(1);
            textLabel->setVisible(false);
            textLabel->setAlignment(Qt::AlignCenter);
        }
        else
        {
            button->setFixedSize(60, 56);
            auto *btnLayout = new QVBoxLayout(button);
            btnLayout->setContentsMargins(0, 6, 0, 4);
            btnLayout->setSpacing(2);
            textLabel->setAlignment(Qt::AlignCenter);
            btnLayout->addWidget(iconLabel, 0, Qt::AlignHCenter);
            btnLayout->addWidget(textLabel, 0, Qt::AlignHCenter);
        }

        if (!item.iconPath.isEmpty())
        {
            iconLabel->setPixmap(loadColoredIcon(item.iconPath, m_iconNormalColor).pixmap(24, 24));
        }

        connect(button, &QPushButton::clicked, this, &SideBar::onButtonClicked);
        button->installEventFilter(this);

        m_parentButtons.append(button);
        m_parentIconLabels.append(iconLabel);
        m_parentTextLabels.append(textLabel);
        if (m_displayMode == SidebarDisplayMode::Expanded)
            m_scrollLayout->addWidget(button);
        else
            m_scrollLayout->addWidget(button, 0, Qt::AlignHCenter);
    };

    // 先按「界面编辑」里保存的顺序渲染；再把没写进顺序但又确实可见的项补在后面。
    // 隐藏项（设置里关掉的入口、没搬到左栏的更多页入口、实例管理）都不渲染。
    QHash<QString, int> idToIndex;
    for (int i = 0; i < m_parentItems.size(); ++i)
    {
        if (!m_parentItems[i].id.isEmpty())
            idToIndex.insert(m_parentItems[i].id, i);
    }

    QSet<int> rendered;
    auto isUserHidden = [&](int index) {
        return store->isItemHidden(QStringLiteral("sidebar"), m_parentItems[index].id);
    };
    const QStringList visualOrder = store->sidebarOrder();
    for (const QString &id : visualOrder)
    {
        const int i = idToIndex.value(id, -1);
        if (i < 0 || m_parentItems[i].hideInSidebar || rendered.contains(i))
            continue;
        if (isUserHidden(i) && !editMode)
            continue;
        addItemButton(i);
        rendered.insert(i);
    }
    for (int i = 0; i < m_parentItems.size(); ++i)
    {
        if (m_parentItems[i].hideInSidebar || rendered.contains(i))
            continue;
        if (isUserHidden(i) && !editMode)
            continue;
        addItemButton(i);
        rendered.insert(i);
    }

    // Add spacer to push items to top
    m_scrollLayout->addItem(new QSpacerItem(0, 0, QSizePolicy::Fixed, QSizePolicy::Expanding));

    applyEditHighlights();
}

void SideBar::onButtonClicked()
{
    QPushButton *clickedButton = qobject_cast<QPushButton*>(sender());
    if (!clickedButton) return;

    // 拖拽结束后 Qt 有时仍会补发一次 clicked：这一次只吞掉，不切页面
    if (m_suppressNextClick) {
        m_suppressNextClick = false;
        return;
    }

    QVariant parentVar = clickedButton->property("parentIndex");
    if (!parentVar.isValid())
        return;

    const int parentIndex = parentVar.toInt();
    UiLayoutStore *layoutStore = UiLayoutStore::instance();
    if (layoutStore->isEditMode())
    {
        // 编辑模式只选中，不触发页面跳转；要切页面先退出编辑模式
        const QString itemId = clickedButton->property("itemId").toString();
        if (!itemId.isEmpty())
            layoutStore->select(QStringLiteral("sidebar"), itemId);
        applyCheckedState();
        return;
    }

    setSelectedIndex(parentIndex);
    emit parentItemClicked(parentIndex);
}

bool SideBar::eventFilter(QObject *watched, QEvent *event)
{
    UiLayoutStore *store = UiLayoutStore::instance();

    if (event->type() == QEvent::MouseButtonRelease && m_dragPressButton
        && watched == m_dragPressButton)
    {
        m_dragPressButton = nullptr;
    }

    if (store->isEditMode())
    {
        QPushButton *button = qobject_cast<QPushButton *>(watched);
        if (button && button->property("parentIndex").isValid())
        {
            if (event->type() == QEvent::MouseButtonPress)
            {
                auto *mouse = static_cast<QMouseEvent *>(event);
                if (mouse->button() == Qt::LeftButton)
                {
                    m_dragPressButton = button;
                    m_dragPressPos = mouse->globalPosition().toPoint();
                    m_suppressNextClick = false;
                }
            }
            else if (event->type() == QEvent::MouseMove && m_dragPressButton == button)
            {
                auto *mouse = static_cast<QMouseEvent *>(event);
                if (mouse->buttons() & Qt::LeftButton)
                {
                    const QPoint delta = mouse->globalPosition().toPoint() - m_dragPressPos;
                    if (delta.manhattanLength() >= QApplication::startDragDistance())
                    {
                        const QString itemId = button->property("itemId").toString();
                        if (itemId.isEmpty())
                            return false;
                        const QPoint hotSpot = button->mapFromGlobal(m_dragPressPos);
                        m_dragPressButton = nullptr;
                        m_suppressNextClick = true;
                        button->setDown(false);
                        store->select(QStringLiteral("sidebar"), itemId);
                        UiDragDrop::startDrag(button, QStringLiteral("sidebar"), itemId,
                                              QString(), hotSpot);
                        return true;
                    }
                }
            }
        }

        if (watched == m_scrollContent
            && (event->type() == QEvent::DragEnter
                || event->type() == QEvent::DragMove
                || event->type() == QEvent::DragLeave
                || event->type() == QEvent::Drop))
        {
            return handleScrollDrop(event);
        }
    }

    return QWidget::eventFilter(watched, event);
}

bool SideBar::handleScrollDrop(QEvent *event)
{
    if (event->type() == QEvent::DragLeave)
    {
        if (m_dropIndicator)
            m_dropIndicator->hideLine();
        event->ignore();
        return true;
    }

    const QMimeData *mime = nullptr;
    QPoint pos;
    if (event->type() == QEvent::Drop)
    {
        auto *drop = static_cast<QDropEvent *>(event);
        mime = drop->mimeData();
        pos = drop->position().toPoint();
    }
    else
    {
        auto *move = static_cast<QDragMoveEvent *>(event);
        mime = move->mimeData();
        pos = move->position().toPoint();
    }

    UiDragDrop::Payload payload;
    if (!UiDragDrop::parseMimeData(mime, &payload)
        || (payload.kind != QLatin1String("sidebar")
            && payload.kind != QLatin1String("more")))
    {
        if (m_dropIndicator)
            m_dropIndicator->hideLine();
        return false;
    }

    QList<QWidget *> widgets;
    QStringList visibleIds;
    widgets.reserve(m_parentButtons.size());
    visibleIds.reserve(m_parentButtons.size());
    for (QPushButton *button : m_parentButtons)
    {
        if (!button)
            continue;
        widgets.append(button);
        visibleIds.append(button->property("itemId").toString());
    }
    if (widgets.isEmpty())
    {
        if (m_dropIndicator)
            m_dropIndicator->hideLine();
        return false;
    }

    const int insertionIndex = UiDragDrop::verticalInsertionIndex(widgets, pos.y());

    if (event->type() == QEvent::DragEnter || event->type() == QEvent::DragMove)
    {
        if (!m_dropIndicator)
            m_dropIndicator = new UiDropIndicator(m_scrollContent);
        m_dropIndicator->showLine(UiDragDrop::verticalIndicatorRect(
            widgets, insertionIndex, m_scrollContent->rect()));
        auto *move = static_cast<QDragMoveEvent *>(event);
        move->setDropAction(Qt::MoveAction);
        move->accept();
        return true;
    }

    if (event->type() == QEvent::Drop)
    {
        if (m_dropIndicator)
            m_dropIndicator->hideLine();
        auto *drop = static_cast<QDropEvent *>(event);
        drop->setDropAction(Qt::MoveAction);
        drop->accept();
        const QString id = payload.id;
        const bool fromMore = payload.kind == QLatin1String("more");
        QTimer::singleShot(0, this, [id, visibleIds, insertionIndex, fromMore]() {
            UiLayoutStore *store = UiLayoutStore::instance();
            if (fromMore)
                store->moveToSidebarAt(id, visibleIds, insertionIndex);
            else
                store->reorderItem(QStringLiteral("sidebar"), QString(), id,
                                   visibleIds, insertionIndex);
        });
        return true;
    }

    return false;
}

QString SideBar::selectedItemId() const
{
    if (m_selectedParentIndex < 0 || m_selectedParentIndex >= m_parentItems.size())
        return QString();
    return m_parentItems.at(m_selectedParentIndex).id;
}

void SideBar::applyCheckedState()
{
    for (QPushButton *button : m_parentButtons)
    {
        if (!button)
            continue;
        button->setChecked(button->property("parentIndex").toInt() == m_selectedParentIndex);
    }
    refreshNavIcons();
}

void SideBar::applyEditHighlights()
{
    UiLayoutStore *layoutStore = UiLayoutStore::instance();
    const bool editing = layoutStore->isEditMode()
                         && layoutStore->selectionKind() == QLatin1String("sidebar");
    const QString selected = editing ? layoutStore->selectionId() : QString();

    for (QPushButton *button : m_parentButtons)
    {
        if (!button)
            continue;
        const bool on = editing && button->property("itemId").toString() == selected;
        if (button->property("editSelected").toBool() == on)
            continue;
        button->setProperty("editSelected", on);
        button->style()->unpolish(button);
        button->style()->polish(button);
    }
}

void SideBar::setSelectedIndex(int index)
{
    for (QPushButton *button : m_parentButtons)
    {
        button->setChecked(false);
    }

    for (QPushButton *button : m_parentButtons)
    {
        if (button->property("parentIndex").toInt() == index)
        {
            button->setChecked(true);
            ensureParentVisible(m_scrollArea, button);
            break;
        }
    }
    m_selectedParentIndex = index;
    refreshNavIcons();

    slideHighlightTo(index);
}

void SideBar::refreshNavStructure()
{
    int savedIndex = m_selectedParentIndex;
    const QString savedId = selectedItemId();

    // 清空布局中的所有项（按钮 + 间隔符）
    clearParentItemWidgets();

    buildNavStructure();
    renderParentItems();

    // 优先按 id 找回选中项：插件入口数量或排序变化后，后面的逻辑索引会整体挪位
    int restoreIndex = -1;
    if (!savedId.isEmpty())
    {
        for (int i = 0; i < m_parentItems.size(); ++i)
        {
            if (m_parentItems.at(i).id == savedId)
            {
                restoreIndex = i;
                break;
            }
        }
    }
    if (restoreIndex < 0 && savedIndex >= 0 && savedIndex < m_parentItems.size())
        restoreIndex = savedIndex;

    // 隐藏项（首页/资源/设置被设置页隐藏、实例管理）仍占一个索引，
    // 所以不能拿按钮个数当上界
    if (restoreIndex >= 0 && restoreIndex < m_parentItems.size())
    {
        m_selectedParentIndex = restoreIndex;
        for (QPushButton *button : m_parentButtons)
        {
            if (button->property("parentIndex").toInt() == restoreIndex)
            {
                button->setChecked(true);
                ensureParentVisible(m_scrollArea, button);
                break;
            }
        }
        refreshNavIcons();
    }
    // 排序变化后选中项的位置也可能变了，把左侧指示条重新贴过去
    initSelectionHighlight();
    applyEditHighlights();
}

void SideBar::refreshNavIcons()
{
    // Refresh parent button icons
    for (int i = 0; i < m_parentButtons.size(); ++i)
    {
        QPushButton *button = m_parentButtons[i];
        if (!button) continue;

        QString iconPath = button->property("iconPath").toString();
        if (iconPath.isEmpty())
        {
            continue;
        }

        bool isSelected = button->isChecked();
        QColor color = isSelected ? m_iconSelectedColor : m_iconNormalColor;
        if (button->property("editHidden").toBool())
            color = QColor(148, 163, 184, 130);

        if (i < m_parentIconLabels.size() && m_parentIconLabels[i])
        {
            m_parentIconLabels[i]->setPixmap(loadColoredIcon(iconPath, color).pixmap(24, 24));
        }
    }
}

void SideBar::clearSelection()
{
    m_selectionHighlight->setVisible(false);
    for (QPushButton *button : m_parentButtons)
    {
        button->setChecked(false);
    }
    m_selectedParentIndex = -1;
    refreshNavIcons();
}

void SideBar::setNavIconColor(const QColor &color)
{
    m_iconNormalColor = color;
    refreshNavIcons();
}

void SideBar::setExpandButtonVisible(bool visible)
{
    if (m_expandBtn)
        m_expandBtn->setVisible(visible);
}

void SideBar::setUpdateButton(QWidget *button)
{
    if (!button)
        return;
    m_updateButton = button;
    button->setParent(this);
    button->hide();
    // 插到"展开"按钮上方，带少量上下边距，避免与导航项贴死
    QWidget *container = new QWidget(this);
    QVBoxLayout *containerLayout = new QVBoxLayout(container);
    containerLayout->setContentsMargins(0, 6, 0, 10);
    containerLayout->addWidget(button, 0, Qt::AlignHCenter);
    const int index = m_expandBtn ? m_mainLayout->indexOf(m_expandBtn)
                                  : m_mainLayout->count();
    m_mainLayout->insertWidget(index, container, 0, Qt::AlignHCenter);
}

void SideBar::setBedrockMode(bool bedrock)
{
    if (m_bedrockMode == bedrock)
        return;
    m_bedrockMode = bedrock;
    // 三个版本互斥：切到基岩版时关掉 Rust 版入口
    if (bedrock)
        m_rustMode = false;
    refreshNavStructure();
}

void SideBar::setRustMode(bool rust)
{
    if (m_rustMode == rust)
        return;
    m_rustMode = rust;
    if (rust)
        m_bedrockMode = false;
    refreshNavStructure();
}

void SideBar::initSelectionHighlight()
{
    if (m_parentButtons.isEmpty())
    {
        m_selectionHighlight->setVisible(false);
        return;
    }

    for (QPushButton *btn : m_parentButtons)
    {
        if (btn->property("parentIndex").toInt() == m_selectedParentIndex)
        {
            m_selectionHighlight->setGeometry(indicatorRect(btn));
            m_selectionHighlight->setVisible(true);
            m_selectionHighlight->lower();
            ensureParentVisible(m_scrollArea, btn);
            return;
        }
    }

    // 选中项被设置隐藏或搬到更多页后，左栏指示条不应该留在旧位置
    m_selectionHighlight->setVisible(false);
}

void SideBar::slideHighlightTo(int buttonIndex)
{
    QPushButton *target = nullptr;
    for (QPushButton *btn : m_parentButtons)
    {
        if (btn->property("parentIndex").toInt() == buttonIndex)
        {
            target = btn;
            break;
        }
    }
    if (!target)
    {
        m_selectionHighlight->setVisible(false);
        return;
    }

    m_selectionHighlight->setVisible(true);

    auto *anim = new QPropertyAnimation(m_selectionHighlight, "geometry");
    anim->setDuration(250);
    anim->setStartValue(m_selectionHighlight->geometry());
    anim->setEndValue(indicatorRect(target));
    anim->setEasingCurve(QEasingCurve::OutCubic);
    anim->start(QAbstractAnimation::DeleteWhenStopped);
}

QRect SideBar::indicatorRect(QPushButton *btn) const
{
    // 指示条贴靠侧边栏最左缘，垂直居中于按钮
    return QRect(0, btn->y() + (btn->height() - 24) / 2, 3, 24);
}

void SideBar::animateEntrance()
{
    auto *group = new QSequentialAnimationGroup(this);

    for (QPushButton *btn : m_parentButtons)
    {
        auto *effect = new QGraphicsOpacityEffect(btn);
        effect->setOpacity(0.0);
        btn->setGraphicsEffect(effect);

        auto *anim = new QPropertyAnimation(effect, "opacity");
        anim->setDuration(120);
        anim->setStartValue(0.0);
        anim->setEndValue(1.0);
        anim->setEasingCurve(QEasingCurve::OutCubic);

        group->addPause(25);
        group->addAnimation(anim);
    }

    connect(group, &QSequentialAnimationGroup::finished, this, [this]()
    {
        for (QPushButton *btn : m_parentButtons)
        {
            if (btn)
            {
                btn->setGraphicsEffect(nullptr);
            }
        }
    });
    group->start(QAbstractAnimation::DeleteWhenStopped);
}

QIcon SideBar::loadColoredIcon(const QString &path, const QColor &color) const
{
    QIcon baseIcon = IconHelper::loadColoredIcon(path, color, 20);
    if (baseIcon.isNull()) return QIcon();

    QPixmap icon = baseIcon.pixmap(20, 20);
    QPixmap pixmap(24, 24);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.drawPixmap(2, 2, icon);
    painter.end();

    return QIcon(pixmap);
}