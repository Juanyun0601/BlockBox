/**
 * @file   SideBar.cpp
 * @brief  侧边栏组件实现 - 手风琴式层级导航
 * @author BlockBox Team
 * @date   2026-05-10
 */
#include "SideBar.h"

#include <QDebug>
#include <QScrollArea>
#include <QSpacerItem>
#include <QPainter>
#include <QStyle>
#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>
#include <QSequentialAnimationGroup>
#include <QScrollBar>
#include <QShowEvent>

#include "utils/SettingsManager.h"
#include "utils/TouchScroll.h"
#include "utils/IconHelper.h"
#include "utils/FavoritesManager.h"
#include "utils/plugin/PluginManager.h"
#include "utils/ThemeManager.h"
#include "platform.h"
#include "utils/android/AndroidGraphicsLayer.h"

namespace {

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
    m_scrollLayout->setContentsMargins(0, 8, 0, 8);
    m_scrollLayout->setSpacing(6);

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
    m_expandBtn->setFixedSize(60, 56);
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

    m_parentItems.clear();

    // 首页 - 无子项。设置里可以隐藏：数据项照旧保留、只是不在侧边栏渲染，
    // 否则「发布 / 更多 / 反馈」这些按索引定位的入口会整体前移一位
    {
        NavItem home;
        home.text = tr("首页");
        home.iconPath = ":/Images/Icons/nav_home.svg";
        home.isParentItem = true;
        home.hideInSidebar = !settings->isHomeButtonVisible();
        m_parentItems.append(home);
    }

    // 资源 - 有子项（含分组），子导航内容随版本（Java版/基岩版）切换
    {
        NavItem resources;
        resources.text = tr("资源");
        resources.iconPath = ":/Images/Icons/nav_resources.svg";
        resources.isParentItem = true;
        resources.hideInSidebar = !settings->isResourcesButtonVisible();

#ifdef Q_OS_ANDROID
        // 安卓端 Rust 版由社区移植版（Starling）自己管模组 / 资源包，桌面那套依赖
        // Horizon CLI 的下载页在手机上没有可执行文件，整个资源分组不显示。
        if (m_rustMode)
            resources.hideInSidebar = true;
#endif

        if (m_rustMode)
        {
            // 与 Java 版同一套资源结构：新游戏 / 社区资源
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

        // 收藏夹分组（Java/基岩版独立存储；Rust 版没有资源收藏，直接不显示）
        if (!m_rustMode)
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

    // 设置 - 有子项（无分组）
    {
        NavItem settingsItem;
        settingsItem.text = tr("设置");
        settingsItem.iconPath = ":/Images/Icons/nav_settings.svg";
        settingsItem.isParentItem = true;
        settingsItem.hideInSidebar = !settings->isSettingsButtonVisible();

        NavItem general;
        general.text = tr("常规设置");
        general.iconPath = ":/Images/Icons/nav_general.svg";
        settingsItem.children.append(general);

        NavItem appearance;
        appearance.text = tr("界面设置");
        appearance.iconPath = ":/Images/Icons/nav_appearance.svg";
        settingsItem.children.append(appearance);

        if (m_rustMode)
        {
            // Rust 版只有运行时 / 镜像 / 26.3 来源这些设置，不显示 Java 版专属页
            NavItem rust;
            rust.text = tr("Rust 版");
            rust.iconPath = ":/Images/Icons/edition_rust.svg";
            settingsItem.children.append(rust);

            if (Platform::isMobile())
            {
                NavItem control;
                control.text = tr("操作设置");
                control.iconPath = ":/Images/Icons/nav_control.svg";
                settingsItem.children.append(control);
            }
        }
        else
        {
            NavItem game;
            game.text = tr("全局游戏设置");
            game.iconPath = ":/Images/Icons/nav_game.svg";
            settingsItem.children.append(game);

            // 操作设置是手机 / 平板专属：桌面端用键鼠，不需要触屏方案与手柄选项
            if (Platform::isMobile())
            {
                NavItem control;
                control.text = tr("操作设置");
                control.iconPath = ":/Images/Icons/nav_control.svg";
                settingsItem.children.append(control);
            }

            if (!m_bedrockMode)
            {
                NavItem instance;
                instance.text = tr("实例设置");
                instance.iconPath = ":/Images/Icons/nav_instance.svg";
                settingsItem.children.append(instance);

                NavItem java;
                java.text = tr("Java管理");
                java.iconPath = ":/Images/Icons/nav_java.svg";
                settingsItem.children.append(java);

                NavItem advanced;
                advanced.text = tr("高级设置");
                advanced.iconPath = ":/Images/Icons/nav_advanced.svg";
                settingsItem.children.append(advanced);
            }
        }

        NavItem keyBind;
        keyBind.text = tr("按键绑定");
        keyBind.iconPath = ":/Images/Icons/nav_advanced.svg";
        settingsItem.children.append(keyBind);

        NavItem systemInfo;
        systemInfo.text = tr("系统信息");
        systemInfo.iconPath = ":/Images/Icons/nav_system.svg";
        settingsItem.children.append(systemInfo);

        NavItem aiAssistant;
        aiAssistant.text = tr("AI 助手");
        aiAssistant.iconPath = ":/Images/Icons/nav_ai.svg";
        settingsItem.children.append(aiAssistant);

        NavItem about;
        about.text = tr("关于");
        about.iconPath = ":/Images/Icons/nav_about.svg";
        settingsItem.children.append(about);

        if (!m_bedrockMode && !m_rustMode)
        {
            NavItem projectionEditor;
            projectionEditor.text = tr("投影编辑器");
            projectionEditor.iconPath = ":/Images/Icons/brush.svg";
            settingsItem.children.append(projectionEditor);
        }

        // 图形层只有安卓的 Java 版才有：渲染层 / 画面优化 / 图形层包
        // 排在投影编辑器之后，前面各子项的序号不受影响
        if (!m_bedrockMode && !m_rustMode && AndroidGraphicsLayer::isSupported())
        {
            NavItem graphics;
            graphics.text = tr("图形层");
            graphics.iconPath = ":/Images/Icons/nav_game.svg";
            settingsItem.children.append(graphics);
        }

        // 插件管理整页挂在设置子导航最后：子项序号正好等于设置内容页数量，
        // 点击时由主窗口按这个序号转到插件页（设置页本身没有这一页）
        NavItem pluginManage;
        pluginManage.text = tr("插件管理");
        pluginManage.iconPath = ":/Images/Icons/nav_plugin.svg";
        settingsItem.children.append(pluginManage);

        m_parentItems.append(settingsItem);
    }

    // AI 助手 - 无子项
    {
        NavItem ai;
        ai.text = tr("AI 助手");
        ai.iconPath = ":/Images/Icons/nav_ai.svg";
        ai.isParentItem = true;
        m_parentItems.append(ai);
    }

    // 实例管理 - 有子项（含分组），不在侧边栏显示，通过顶部实例图标进入
    {
        NavItem instanceManage;
        instanceManage.text = tr("实例管理");
        instanceManage.iconPath = ":/Images/Icons/nav_instance.svg";
        instanceManage.isParentItem = true;
        instanceManage.hideInSidebar = true;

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

        m_parentItems.append(instanceManage);
    }

    // 社区 - 方块盒子论坛首页，无子项（常驻显示）；联机大厅是社区页内的子页面
    {
        NavItem community;
        community.text = tr("社区");
        community.iconPath = ":/Images/Icons/nav_forum.svg";
        community.isParentItem = true;
        m_parentItems.append(community);
    }

    // 发布 - 内容发布入口（资源 / 帖子），无子项
    {
        NavItem publish;
        publish.text = tr("发布");
        publish.iconPath = ":/Images/Icons/nav_publish.svg";
        publish.isParentItem = true;
        m_parentItems.append(publish);
    }

    // 更多 - 一级入口放不下的分类都收在这里（顺序与 MorePage 的卡片一致）
    {
        NavItem more;
        more.text = tr("更多");
        more.iconPath = ":/Images/Icons/grid.svg";
        more.isParentItem = true;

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
        PluginManager *pm = PluginManager::instance();
        const QList<PluginPageEntry> pluginEntries = pm->enabledMoreEntries();
        for (const PluginPageEntry &entry : pluginEntries)
        {
            const PluginInfo info = pm->pluginById(entry.pluginId);
            NavItem pluginEntry;
            pluginEntry.text = entry.title;
            const QString iconPath = pm->pluginEntryIconPath(info, entry);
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
        feedback.text = tr("反馈");
        feedback.iconPath = ":/Images/Icons/feedback.svg";
        feedback.isParentItem = true;
        m_parentItems.append(feedback);
    }
}

void SideBar::renderParentItems()
{
    m_parentButtons.clear();
    m_parentIconLabels.clear();
    m_parentTextLabels.clear();

    for (int i = 0; i < m_parentItems.size(); ++i)
    {
        const NavItem &item = m_parentItems[i];

        if (item.hideInSidebar)
        {
            continue;
        }

        QPushButton *button = new QPushButton(m_scrollContent);
        button->setObjectName("parentNavButton");
        button->setFixedSize(60, 56);
        button->setCheckable(true);
        button->setProperty("parentIndex", i);
        button->setProperty("iconPath", item.iconPath);
        button->setCursor(Qt::PointingHandCursor);

        auto *btnLayout = new QVBoxLayout(button);
        btnLayout->setContentsMargins(0, 6, 0, 4);
        btnLayout->setSpacing(2);

        QLabel *iconLabel = new QLabel(button);
        iconLabel->setObjectName("parentNavIconLabel");
        iconLabel->setFixedSize(24, 24);
        iconLabel->setAlignment(Qt::AlignCenter);

        QLabel *textLabel = new QLabel(item.text, button);
        textLabel->setObjectName("parentNavTextLabel");
        textLabel->setAlignment(Qt::AlignCenter);

        btnLayout->addWidget(iconLabel, 0, Qt::AlignHCenter);
        btnLayout->addWidget(textLabel, 0, Qt::AlignHCenter);

        if (!item.iconPath.isEmpty())
        {
            iconLabel->setPixmap(loadColoredIcon(item.iconPath, m_iconNormalColor).pixmap(24, 24));
        }

        connect(button, &QPushButton::clicked, this, &SideBar::onButtonClicked);

        m_parentButtons.append(button);
        m_parentIconLabels.append(iconLabel);
        m_parentTextLabels.append(textLabel);
        m_scrollLayout->addWidget(button, 0, Qt::AlignHCenter);
    }

    // Add spacer to push items to top
    m_scrollLayout->addItem(new QSpacerItem(0, 0, QSizePolicy::Fixed, QSizePolicy::Expanding));
}

void SideBar::onButtonClicked()
{
    QPushButton *clickedButton = qobject_cast<QPushButton*>(sender());
    if (!clickedButton) return;

    QVariant parentVar = clickedButton->property("parentIndex");
    if (parentVar.isValid())
    {
        int parentIndex = parentVar.toInt();
        setSelectedIndex(parentIndex);
        emit parentItemClicked(parentIndex);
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

    // 清空布局中的所有项（按钮 + 间隔符）
    while (QLayoutItem *item = m_scrollLayout->takeAt(0))
    {
        if (QWidget *w = item->widget())
        {
            w->deleteLater();
        }
        delete item;
    }
    m_parentButtons.clear();

    buildNavStructure();
    renderParentItems();

    // 按导航数据的索引恢复选中：隐藏项（首页/资源/设置被设置页隐藏、实例管理）
    // 仍占一个索引，所以不能拿按钮个数当上界
    if (savedIndex >= 0 && savedIndex < m_parentItems.size())
    {
        m_selectedParentIndex = savedIndex;
        for (QPushButton *button : m_parentButtons)
        {
            if (button->property("parentIndex").toInt() == savedIndex)
            {
                button->setChecked(true);
                ensureParentVisible(m_scrollArea, button);
                break;
            }
        }
        refreshNavIcons();
    }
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
    if (m_parentButtons.isEmpty()) return;

    for (QPushButton *btn : m_parentButtons)
    {
        if (btn->property("parentIndex").toInt() == m_selectedParentIndex)
        {
            m_selectionHighlight->setGeometry(indicatorRect(btn));
            m_selectionHighlight->setVisible(true);
            m_selectionHighlight->lower();
            ensureParentVisible(m_scrollArea, btn);
            break;
        }
    }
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
    if (!target) return;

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