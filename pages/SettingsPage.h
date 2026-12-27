/**
 * @file   SettingsPage.h
 * @brief  Settings page class declaration
 * @author BlockBox Team
 * @date   2026-05-10
 */
#ifndef SETTINGSPAGE_H
#define SETTINGSPAGE_H

#include <QCheckBox>
#include <QComboBox>
#include <QEvent>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QList>
#include <QListWidget>
#include <QPushButton>
#include <QSet>
#include <QSlider>
#include <QStackedWidget>
#include <QString>
#include <QTextEdit>
#include <QToolButton>
#include <QVBoxLayout>
#include <QVector>
#include <QWidget>

#include "utils/PageFilter.h"

class CustomCheckBox;
class FlowLayout;
class QProgressBar;
class SettingsRustPage;

/**
 * @brief 承载设置内容堆栈的容器：尺寸只按「当前显示的那一页」算
 *
 * QStackedWidget 的尺寸提示 / 按宽度算高度都取所有子页里最高的那张，外层滚动区
 * 照这个高度摆放整张设置页，于是切到矮一些的子页、滚到底以后还能多滚出一大段空白。
 * 这里在堆栈外面再包一层，量尺寸时只问当前子页：切页后高度立刻跟着变，
 * 矮页不会再留一截可滚的空白；页内内容变化（折叠卡片、过滤等）也会跟着重算。
 */
class SettingsContentHost : public QWidget
{
    Q_OBJECT

public:
    explicit SettingsContentHost(QStackedWidget *stack, QWidget *parent = nullptr);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
    int heightForWidth(int width) const override;
    bool hasHeightForWidth() const override;

protected:
    void resizeEvent(QResizeEvent *event) override;
    bool event(QEvent *event) override;

private:
    /** 当前显示的子页（没有子页时返回 nullptr） */
    const QWidget *currentPage() const;

    QStackedWidget *m_stack = nullptr;
};

class SettingsPage : public QWidget
{
    Q_OBJECT

public:
    explicit SettingsPage(QWidget *parent = nullptr);
    ~SettingsPage();

    /** 首页下载完预设封面 / 导入了自己的风景图后，同步「界面设置」里的轮播图卡片 */
    void refreshCarouselEditor();

signals:
    void backToMainRequested();
    void downloadJavaRequested();
    /** 常规设置里点了「网络连通性自检」：弹出网络自检对话框 */
    void networkCheckRequested();
    void jumpToInstanceSettingsRequested(const QString &instancePath);
    /** 首页轮播图被修改（添加/移除/恢复默认），首页据此刷新轮播 */
    void carouselImagesChanged();
    /** 关于页点了「意见反馈」：跳到软件内反馈页 */
    void openFeedbackRequested();
    /** 关于页点了「文档中心」：跳到软件内方块图书馆 */
    void openLibraryRequested();
    /** 设置页里带目标的文档入口：打开内置图书馆并跳到指定卷 / 章（如 MCP 接入说明） */
    void openLibraryDocRequested(const QString &volume, const QString &chapter);
    /** 通用设置里点了「打开新手引导」：跳到新手引导页（独立整页） */
    void openOnboardingRequested();
    /** 迁移向导关闭（openInstances=true 表示用户点了「查看实例列表」） */
    void migrationFinished(bool openInstances);
    /** AI 助手设置里改了本地 MCP 服务器开关 / 端口 / 令牌 / 写权限 */
    void mcpServerSettingsChanged();
    /** AI 助手设置里改了浏览器扩展桥接开关 / 端口 / 连接码 */
    void browserBridgeSettingsChanged();

private slots:
    void onNavItemClicked(int index);
    void onRestoreDefaults();
    void onThemeChanged(int index);
    void onBackgroundModeChanged(int index);
    // Java 管理页相关槽
    void onDetectJavaClicked();
    void onAddJavaClicked();
    void onRemoveJavaClicked(const QString& javaPath);
    void onOpenJavaFolderClicked(const QString& javaPath);
    void onGlobalJavaChanged(int index);

protected:
    void paintEvent(QPaintEvent *event) override;
    void changeEvent(QEvent *event) override;
    bool eventFilter(QObject *obj, QEvent *event) override;
    void showEvent(QShowEvent *event) override;

public:
    /** 设置子页标识：主窗口按页面定位页签，避免硬编码索引随版本模式错位 */
    enum SettingsTabId {
        GeneralTab = 0,   ///< 启动器 > 常规
        InterfaceTab,     ///< 启动器 > 样式（界面设置）
        ControlTab,       ///< 启动器 > 操作设置（手机 / 平板，以及支持电脑触屏控件的平台）
        KeyBindTab,       ///< 启动器 > 按键绑定
        AdvancedTab,      ///< 启动器 > 高级（仅 Java 版）
        GameTab,          ///< 游戏 > 全局游戏（基岩版为基岩游戏设置）
        RustTab,          ///< 游戏 > Rust 版（Rust 模式下占据全局游戏位置）
        InstanceTab,      ///< 游戏 > 实例（仅 Java 版）
        JavaTab,          ///< 游戏 > Java（仅 Java 版）
        GraphicsTab,      ///< 游戏 > 图形层（仅安卓 Java 版）
        AiAssistantTab,   ///< AI > 常规
        AiProviderTab,    ///< AI > 服务商
        AiMcpTab,         ///< AI > MCP
        ProjectionEditorTab, ///< 更多 > 投影编辑器（仅 Java 版）
        SystemInfoTab,    ///< 更多 > 系统信息
        AboutTab          ///< 更多 > 关于
    };

    void retranslateUi();
    void setCurrentSettingsTab(int index);
    /** 当前版本模式下某个设置子页的页签索引；该页不存在时返回 -1 */
    int tabIndex(SettingsTabId id) const;
    /** 页签对应的顶栏标题（随 Java / 基岩版模式自动取对应页面） */
    QString tabTitle(int index) const;
    /**
     * @brief 设置子导航里「插件」的序号
     *
     * 插件页是独立整页，不放进本页内容堆栈；子导航里的插件入口虽然排在
     * 「启动器」分组里，但它的序号仍取设置内容页数量，主窗口按这个序号
     * 转到插件整页。
     */
    int pluginManageTabIndex() const;
    /** 该设置子导航序号是否就是「插件」整页 */
    bool isPluginManageTab(int index) const;

    /**
     * 子导航搜索框分发：对当前设置面板做行级过滤（卡片标题/设置行文本匹配）。
     * 切换设置子页（setCurrentSettingsTab）时自动重新应用。
     */
    Q_INVOKABLE void applyPageFilter(const QString &query);
    /** 基岩版模式：隐藏 Java 版相关设置页与设置行 */
    void setBedrockMode(bool bedrock);
    /** Rust 版模式：用 Rust 版设置页替换实例 / Java / 高级设置 */
    void setRustMode(bool rust);

    /** 顶栏搜索能命中的一条设置项（由本页遍历自己的卡片 / 设置行产出） */
    struct SearchableRow
    {
        QString title;        ///< 设置项名（设置行第一行文字 / 卡片标题）
        QString cardTitle;    ///< 所在卡片标题
        QString pageTitle;    ///< 所在设置子页标题（形如「设置>界面设置」）
        int stackIndex = -1;  ///< 所在设置子页序号
    };

    /** 列出所有可被顶栏搜索命中的设置项（设置页建好后调用一次即可） */
    QVector<SearchableRow> searchableRows() const;

    /**
     * @brief 顶栏搜索命中某个设置项：切到它所在的子页，过滤到这一项并滚到视野内
     * @param stackIndex 设置子页序号（-1 表示在所有子页里找）
     * @param rowText    设置项文字
     * @return 实际所在子页序号；没找到返回 -1
     */
    int openSettingRow(int stackIndex, const QString &rowText);

    /** 由设置子页序号反查 SettingsTabId（顶栏搜索定位 / 恢复侧边栏选中用） */
    SettingsTabId tabIdForIndex(int index) const;

    /**
     * @brief 更新「本地 MCP 服务器」卡片的状态文字
     * @param running 是否正在监听
     * @param port    实际端口
     * @param detail  失败原因或附加说明
     */
    void setMcpServerStatus(bool running, quint16 port, const QString &detail);

    /**
     * @brief 更新「浏览器扩展」卡片的状态文字
     * @param running 是否正在监听
     * @param port    实际端口
     * @param detail  失败原因或附加说明
     */
    void setBrowserBridgeStatus(bool running, quint16 port, const QString &detail);

private:
    void initUI();
    void initRightContent();
    void rebuildEditionStack();
    void updateGameSettingsForEdition();
    /** 按当前子页的高度重排整张设置页（外层滚动区据此更新可滚范围，矮页不再留空白） */
    void refreshContentHeight();
    // 切换设置子页时重置外层滚动区域到顶部
    void resetSettingsScroll();
    
    // Settings module initializers
    void initGeneralSettings();
    void initInterfaceSettings();
    void initGlobalGameSettings();
    void initBedrockGameSettings();
    void initRustSettings();
    void initInstanceSettings();
    void initJavaManagerSettings();
    void initAdvancedSettings();
    void initKeyBindSettings();
    void initSystemInfoSettings();
    void initAiAssistantSettings();
    /** AI > 服务商：只放服务商配置面板 */
    void initAiProviderSettings();
    /** AI > MCP：本地 MCP 服务器、浏览器扩展与各 AI 客户端插件 */
    void initAiMcpSettings();
    /** 重新扫描本机 DSH 配置，刷新「DSH 插件」卡片的下拉和状态 */
    void refreshDshPluginCard();
    /** 按当前选中的 DSH 配置更新「DSH 插件」卡片的状态文字与按钮 */
    void updateDshPluginStatus();
    /** 探测本机 ZCode 数据目录，刷新「ZCode 插件」卡片的状态 */
    void refreshZcodePluginCard();
    /** 更新「ZCode 插件」卡片的状态文字与按钮 */
    void updateZcodePluginStatus();
    void initAboutSettings();
    void initProjectionEditorSettings();
    /** 「操作设置」：触屏方案、电脑触屏控件、手柄与视角参数 */
    void initControlSettings();
    /** 安卓「图形层」：渲染层选择、画面优化、图形层包安装与自检 */
    void initGraphicsSettings();
    /** 重新检测图形层并刷新「图形层」页上的状态文字 */
    void refreshGraphicsLayerStatus();

    // ── 设置子页按需创建 ──────────────────────────────────────────────
    // 第一次打开设置页只建当前要显示的那一页，其余等切过去（或首屏画完后
    // 在后台预热）再建，避免十几张设置页的控件一次性全建出来卡上一两秒。
    /** 该设置子页的控件是否已经建好 */
    bool isSubPageBuilt(const QWidget *page) const;
    /** 建好某个设置子页的控件；已经建过的直接返回 */
    void ensureSubPageBuilt(QWidget *page);
    /** 把内容堆栈里所有设置子页都建好（顶栏搜索要扫描全部设置项时用） */
    void ensureAllSubPagesBuilt();
    /** 内容堆栈里当前的全部设置子页（随 Java / 基岩版模式变化） */
    QList<QWidget *> allSubPages() const;
    /** 首屏画完后在后台把其余设置子页逐个建好 */
    void startSubPageWarmUp();
    void buildNextSubPageInBackground();
    /** 后台预热的建页顺序：按实测单页开销从小到大，重的放后面 */
    QList<QWidget *> subPageWarmUpOrder() const;
    /** 把暂存的 MCP / 浏览器桥接状态回填到 AI 助手页 */
    void applyPendingServerStatuses();
    /** 将存储的投影编辑器设置同步到设置页控件（初始化 / 恢复默认后调用） */
    void refreshProjectionEditorSettingsControls();
    /** 刷新 AI 助手设置页「默认模型」下拉：列出已配置/已添加的真实模型 */
    void refreshAiDefaultModelCombo();

    // Help tooltip — inserts a help button after the label, click to show description
    void addHelpTooltip(QBoxLayout *layout, QLabel *label, const QString &text);

    // Disables mouse wheel on a widget to prevent accidental value changes
    void disableWheelEffect(QWidget *widget);

    // Creates a settings card and appends it to parentLayout.
    // Returns the card's content layout for adding setting rows.
    // When a title is provided, the card gets a clickable header that
    // collapses / expands its content.
    QVBoxLayout *createSettingsCard(QBoxLayout *parentLayout,
                                    const QString &title = QString(),
                                    bool startCollapsed = false);

    // Creates a settings header card (title on the left + restore defaults
    // button on the right) and appends it to parentLayout.
    QFrame *createSettingsHeader(QBoxLayout *parentLayout, const QString &title);

    // Appends a setting row (title + optional description + optional help button
    // on the left, control area on the right) to cardLayout.
    // Returns the control area layout for the caller to add widgets to.
    QHBoxLayout *appendSettingRow(QVBoxLayout *cardLayout,
                                  const QString &title,
                                  const QString &desc = QString(),
                                  const QString &help = QString(),
                                  bool isLast = false);

    // Appends a setting block: title + description on top, with the control
    // area stacked underneath at full row width (for multi-line editors).
    // Returns the block's vertical layout for the caller to add widgets to.
    QVBoxLayout *appendSettingBlock(QVBoxLayout *cardLayout,
                                    const QString &title,
                                    const QString &desc = QString(),
                                    const QString &help = QString(),
                                    bool isLast = false);

    // Java 管理页辅助
    void refreshJavaList();
    void refreshGlobalJavaCombo();
    QWidget* createJavaItemWidget(const QString& path, const QString& version);
    
    QVBoxLayout *m_mainLayout;
    QVBoxLayout *m_rightLayout;
    
    QFrame *m_rightFrame;
    
    QStackedWidget *m_contentStack;
    /** 内容堆栈外面的那层容器：尺寸只跟当前子页走（见 SettingsContentHost） */
    SettingsContentHost *m_contentHost = nullptr;
    QWidget *m_generalSettings;
    QWidget *m_interfaceSettings;
    QWidget *m_globalGameSettings;
    QWidget *m_bedrockGameSettings;
    QWidget *m_rustSettings = nullptr;
    QWidget *m_instanceSettings;
    QWidget *m_javaManagerSettings;
    QWidget *m_advancedSettings;
    QWidget *m_keyBindSettings;
    QWidget *m_systemInfoSettings;
    QWidget *m_aiAssistantSettings;
    /** AI > 服务商（服务商配置面板） */
    QWidget *m_aiProviderSettings = nullptr;
    /** AI > MCP（MCP 服务器、浏览器扩展、DSH / ZCode 插件） */
    QWidget *m_aiMcpSettings = nullptr;
    QWidget *m_aboutSettings;
    QWidget *m_projectionEditorSettings = nullptr;
    QWidget *m_controlSettings = nullptr;
    /** 安卓专属：图形层设置页（非安卓不创建） */
    QWidget *m_graphicsSettings = nullptr;

    // ── 图形层设置页控件 ──
    QLabel      *m_gfxStatusLabel = nullptr;      ///< 当前状态（已就绪 / 缺什么）
    QLabel      *m_gfxDetailLabel = nullptr;      ///< 图形层所在目录
    QLabel      *m_gfxInstallLabel = nullptr;     ///< 图形层包状态（已装版本 / 尚未发布）
    QLabel      *m_gfxRendererHint = nullptr;     ///< 渲染层下的一行提示
    QComboBox   *m_gfxRendererCombo = nullptr;
    QComboBox   *m_gfxTextureCombo = nullptr;
    QComboBox   *m_gfxMipmapCombo = nullptr;
    CustomCheckBox *m_gfxGles3Check = nullptr;
    CustomCheckBox *m_gfxNormalizeCheck = nullptr;
    CustomCheckBox *m_gfxAutoPrepareCheck = nullptr;
    QPushButton *m_gfxPrepareBtn = nullptr;
    QPushButton *m_gfxCheckBtn = nullptr;
    QPushButton *m_gfxInstallBtn = nullptr;
    QPushButton *m_gfxUninstallBtn = nullptr;

    // AI 助手设置页：默认模型下拉（列出真实已配置模型）
    QComboBox       *m_aiDefaultModelCombo = nullptr;
    // AI 助手设置页：本地 MCP 服务器状态标签
    QLabel          *m_mcpStatusLabel = nullptr;
    // AI 助手设置页：浏览器扩展桥接状态标签
    QLabel          *m_browserBridgeStatusLabel = nullptr;
    // AI 助手设置页：DSH 插件一键安装（目标配置下拉、状态、两个按钮）
    QComboBox       *m_dshProfileCombo = nullptr;
    QLabel          *m_dshStatusLabel = nullptr;
    QPushButton     *m_dshInstallButton = nullptr;
    QPushButton     *m_dshUninstallButton = nullptr;
    // AI 助手设置页：ZCode 插件一键安装（状态、两个按钮；无下拉，只有一个用户级安装位置）
    QLabel          *m_zcodeStatusLabel = nullptr;
    QPushButton     *m_zcodeInstallButton = nullptr;
    QPushButton     *m_zcodeUninstallButton = nullptr;

    // 投影编辑器内置设置控件
    QComboBox       *m_projToolCombo = nullptr;
    CustomCheckBox  *m_projShowAirCheck = nullptr;
    CustomCheckBox  *m_projTextureCheck = nullptr;
    CustomCheckBox  *m_projShapesCheck = nullptr;
    CustomCheckBox  *m_projInvertYCheck = nullptr;
    QSlider         *m_projSensitivitySlider = nullptr;
    QLabel          *m_projSensitivityValue = nullptr;
    QLineEdit       *m_projSourceInstanceEdit = nullptr;
    
    int m_currentIndex;

    /// 已经建好控件的设置子页（懒创建标记）
    QSet<QWidget *> m_builtSubPages;
    /// 后台预热是否已经启动（只在首次显示设置页时启动一次）
    bool m_subPageWarmUpStarted = false;

    // MCP 服务器 / 浏览器扩展桥接状态：AI 助手页是懒创建的，
    // 状态先存在这里，等这一页建好后回填，避免显示成「未启动」
    bool    m_mcpStatusKnown = false;
    bool    m_mcpStatusRunning = false;
    quint16 m_mcpStatusPort = 0;
    QString m_mcpStatusDetail;
    bool    m_browserBridgeStatusKnown = false;
    bool    m_browserBridgeStatusRunning = false;
    quint16 m_browserBridgeStatusPort = 0;
    QString m_browserBridgeStatusDetail;
    
    // Forge download source selector
    QComboBox *m_forgeDownloadSourceCombo;
    // Fabric download source selector
    QComboBox *m_fabricDownloadSourceCombo;
    // OptiFine download source selector
    QComboBox *m_optiFineDownloadSourceCombo;
    // NeoForge download source selector
    QComboBox *m_neoForgeDownloadSourceCombo;

    // Background settings
    QComboBox *m_backgroundModeCombo;
    QWidget *m_solidColorSection;
    QWidget *m_rotatingSection;
    QWidget *m_imageSection;
    QWidget *m_blurSection;
    QWidget *m_bingSection;
    QComboBox *m_sceneCombo;
    // 全景场景按需下载的状态行
    QLabel *m_sceneStatusLabel = nullptr;
    QProgressBar *m_sceneProgressBar = nullptr;
    QPushButton *m_sceneRetryBtn = nullptr;
    QString m_pendingPanoramaScene;
    QString m_sceneDownloadError;
    /** 刷新「全景场景」下载状态文字 / 进度条 / 重试按钮 */
    void updatePanoramaDownloadStatus();
    QPushButton *m_solidColorBtn;
    QLineEdit *m_imagePathEdit;
    QPushButton *m_browseImageBtn;

    // 首页轮播图（界面设置）：自定义图片的管理控件
    QLabel *m_homeCarouselStatusLabel = nullptr;
    QWidget *m_homeCarouselStrip = nullptr;
    FlowLayout *m_homeCarouselStripLayout = nullptr;
    void refreshHomeCarouselRows();
    void addHomeCarouselImages();
    void clearHomeCarouselImages();

    // 语言设置：不随安装包内置的语言在选中后要联网下载语言包
    QComboBox *m_languageCombo = nullptr;
    QFrame *m_languagePackRow = nullptr;
    QLabel *m_languagePackStatusLabel = nullptr;
    QProgressBar *m_languagePackProgressBar = nullptr;
    QPushButton *m_languagePackActionBtn = nullptr;
    /** 正在下载 / 待下载的语言（LanguageManager::Language 的枚举值，-1 表示没有） */
    int m_languagePackTarget = -1;
    QString m_languagePackError;
    void refreshLanguageComboLabels();
    void updateLanguagePackStatus();
    void startLanguagePackDownload(int langIndex);

    // Java 管理页控件
    QListWidget *m_javaListWidget;
    QLabel *m_javaEmptyLabel;
    QComboBox *m_globalJavaCombo;
    CustomCheckBox *m_autoSelectJavaCheck;
    QPushButton *m_javaDetectBtn = nullptr;
    bool m_javaDetecting = false;

    // 全局游戏设置中的 Java 相关卡片（基岩版模式隐藏）
    QWidget *m_gameInstallPathCard = nullptr;
    QWidget *m_gameJavaPathCard = nullptr;
    QWidget *m_gameMemoryCard = nullptr;

    bool m_bedrockMode = false;
    bool m_rustMode = false;

    // 子导航搜索：当前面板行级过滤器 + 当前查询（切页重应用）
    PageFilter::PanelFilter m_panelFilter;
    QString m_pageFilterQuery;
};

#endif // SETTINGSPAGE_H
