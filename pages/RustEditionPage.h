/**
 * @file   RustEditionPage.h
 * @brief  Rust 版（Horizon）页面：运行时、版本、资源准备、账号与启动
 * @author BlockBox Team
 * @date   2026-12-05
 *
 * 页面本身不实现游戏逻辑，只把官方启动器的四件事摆出来：
 * 装运行时 → 装版本 → 准备资源（需要用户自己的 26.3）→ 登录账号并启动。
 */

#ifndef RUSTEDITIONPAGE_H
#define RUSTEDITIONPAGE_H

#include <QList>
#include <QWidget>

class QComboBox;
class QFrame;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QProgressBar;
class QPushButton;
class QStackedWidget;
class QVBoxLayout;

class HorizonCatalog;
class HorizonGameInstaller;
class HorizonInstallFlow;
class HorizonInstanceManager;
class HorizonRuntimeService;
class HorizonSession;
class RustInstanceSettingsPage;
class WebLoginWindow;

class RustEditionPage : public QWidget
{
    Q_OBJECT

public:
    explicit RustEditionPage(QWidget *parent = nullptr);

    /** 页面内的分区：侧边栏的每个 Rust 子项对应一个独立分区 */
    enum class Section {
        Overview = 0, ///< 首页：当前实例与快捷入口
        Builds,       ///< 运行时、游戏版本与准备资源
        Account,      ///< 微软账号登录
        Logs,         ///< 运行日志与诊断
        Content,      ///< 存档、备份、资源包与模组
        Settings      ///< 当前实例的实例设置（对齐 Java 版实例设置页）
    };

    /** 切换分区（主窗口按侧边栏子项调用） */
    void showSection(Section section);
    Section currentSection() const { return m_section; }

    /** 当前设备是否支持 Rust 版（安卓走 Starling 移植版，鸿蒙暂不支持） */
    static bool isSupportedOnThisPlatform();

    /** 每次切到本页时刷新状态 */
    void refresh();

    /** 当前选中的 Rust 实例 ID */
    QString activeInstanceId() const;

    /** 切换当前实例（通知管理器持久化，顶栏同步显示） */
    void setActiveInstance(const QString &id);

    /**
     * @brief 从顶栏 / 实例列表进来的统一启动入口（会先做启动前体检）
     * @param quickSaveName 快捷启动指定的存档（启动后直接进入，可为空）
     * @param quickServer   快捷启动指定的服务器地址（临时覆盖实例设置，可为空）
     */
    void launchInstance(const QString &id, const QString &quickSaveName = QString(),
                        const QString &quickServer = QString());
    void launchActiveInstance();

    /** 对指定实例做一次启动前体检并把结果展示出来 */
    void runHealthCheck(const QString &id = QString());

    // ── 单个实例的版本管理（实例管理页直接调用）──

    /** 一键升级到最新版：最新版没装时先下载，装完自动切换并准备资源 */
    void upgradeInstance(const QString &instanceId);
    /** 回滚到该实例的「上一版」（需要上一版还装在本机） */
    void rollbackInstance(const QString &instanceId);
    /** 切换到某个已安装的版本；返回是否真的切过去了 */
    bool switchInstanceVersion(const QString &instanceId, const QString &tag);
    /** 用该实例的 26.3 目录重新准备一次资源 */
    void prepareInstance(const QString &instanceId);

signals:
    void backToJavaRequested();
    /** 想去实例列表 / 版本页（主窗口负责切页） */
    void instanceListRequested();
    /** 安卓端账户管理：打开电脑端同款账户管理页 */
    void accountManagementRequested();
    void instanceChanged(const QString &id);
    /** 分区切换（主窗口据此更新顶栏标题） */
    void sectionChanged(int section);
    /** 请求打开实例工作区（概览 / 设置 / 存档 / 资源 / 日志），tab 取 RustInstanceWorkspacePage::Tab */
    void instanceWorkspaceRequested(const QString &instanceId, int tab);

    // ── 实例版本升级（实例管理页顶部的进度条用）──
    void instanceUpgradeStarted(const QString &instanceId, const QString &tag);
    void instanceUpgradeProgress(const QString &instanceId, const QString &stage, int percent);
    void instanceUpgradeFinished(const QString &instanceId, bool ok, const QString &message);
    /** 实例设置了「启动后自动关闭启动器」：主窗口负责退出 */
    void closeLauncherRequested();

    // ── 启动任务（任务栏 / 任务列表里那条「启动游戏」）──
    // Rust 版启动也挂一条任务，和 Java 版一样从「启动中」走到「游戏运行中」，
    // 页面只负责报告状态，卡片与条目由主窗口画。
    void launchTaskStarted(const QString &instanceId, const QString &instanceName);
    void launchTaskRunning(const QString &instanceId, const QString &instanceName);
    /** 启动失败或运行中异常退出：卡片留着给玩家看清原因 */
    void launchTaskFailed(const QString &instanceId, const QString &instanceName,
                          const QString &message);
    /** 正常退出 / 玩家手动停止：卡片按终态收起，任务列表里那条清掉 */
    void launchTaskStopped(const QString &instanceId, const QString &instanceName,
                           const QString &message);

private slots:
    void onRuntimeStateChanged();
    void onRuntimeLatestChanged();
    void onRuntimeProgress(const QString &stage, int percent);
    void onRuntimeInstallFinished(bool ok, const QString &message);

    void onBuildInstalled(const QString &tag, bool ok, const QString &message);
    void onBuildProgress(const QString &stage, int percent);

    void onAccountChanged();
    void onSignInCode(const QString &url, const QString &code);
    void onSignInFinished(bool ok, const QString &message);

    void onPrepareLog(const QString &line);
    void onPrepareFinished(bool ok, const QString &message);

    void onGameStarted(const QString &instanceId);
    void onGameStopped(const QString &instanceId, int exitCode, bool stoppedByUser,
                       const QString &summary);

    void onInstanceManagerChanged();

    // ── 安装新实例：一条流水线（运行时 → 版本 → 26.3 资源 → 实例）──
    void onFlowStepChanged(int step);
    void onFlowProgress(int percent, const QString &stage, const QString &detail);
    void onFlowFinished(bool ok, const QString &message, const QString &instanceId);

private:
    void buildUi();
    void buildOverviewSection();
    void buildBuildsSection();
    void buildAccountSection();
    void buildLogsSection();
    void buildContentSection();
    void buildSettingsSection();
    /** 安卓端：界面与电脑版同一套，状态与操作接到社区移植版（Starling） */
    void refreshAndroidUi();
    void startAndroidInstall();
    void launchAndroidApp();
    /** 当前是否安卓运行时（Rust 版在安卓上走移植版分支） */
    static bool isAndroidMode();
    /** 把当前实例同步给实例设置页（切到设置分区 / 实例变化时） */
    void syncSettingsPage();
    /** 实例设置页该显示哪个实例：激活实例优先，其次下拉框选中项 */
    QString settingsTargetInstanceId() const;
    /** 建一个带标题、副标题与滚动条的独立分区，返回内容布局 */
    QVBoxLayout *createSectionContent(const QString &title, const QString &subtitle,
                                      QWidget *page);
    QWidget *createCard(const QString &title, const QString &subtitle, QWidget *parent);
    QWidget *createInfoRow(const QString &title, const QString &detail, QWidget *parent) const;

    void refreshRuntimeUi();
    void refreshBuildCombo();
    void refreshInstanceCombo();
    void refreshActiveInstance();
    void refreshUpdateHint();
    void refreshAccountUi();
    void updateBuildDetail();
    void updateInstanceDetail();
    void updateActionState();
    void appendLog(const QString &line);
    void setProgress(QProgressBar *bar, QLabel *label, const QString &stage, int percent,
                     bool visible);

    QString selectedBuildTag() const;
    QString selectedInstanceId() const;
    QString savedMinecraftDir() const;

    void installSelectedBuild();
    void removeSelectedBuild();
    void prepareSelectedBuild();
    void pickMinecraftDir();
    /** 安装新实例：校验表单 → 建任务 → 跑流水线 */
    void startInstallFlow();
    void cancelInstallFlow();
    /** 默认实例名：Rust 版实例 N（N 取当前实例数 + 1） */
    QString defaultInstanceName() const;
    /**
     * @brief 26.3 的游戏目录：设置里选的 > 本机已装 26.3 的启动器目录
     *
     * 用户平时就玩 Java 版 26.3，本机基本都已经有一份；
     * 能认出来就不用为「26.3 资源」再下一遍近 1 GB 的文件。
     */
    QString detectedMinecraftDir() const;
    /** 步骤条 / 按钮 / 进度按流水线状态重画 */
    void refreshFlowUi();
    /** 游戏版本下拉（目前只有 26.3，等官方支持更多再扩展） */
    void refreshGameVersionCombo();
    void createInstance();
    void renameInstance();
    void deleteInstance();
    void openInstanceFolder();
    /** 把当前实例 / 手机版 Rust 版发送快捷方式到桌面 */
    void sendActiveShortcut();
    void switchInstanceTag();
    void startSignIn();
    /** 在方块盒子的登录窗口里打开微软设备码登录页；内嵌不可用时退回系统浏览器 */
    void openSignInWindow(const QString &url, const QString &code);
    void launchGame();
    void openSignInPage();
    /** 启动任务收尾：清掉当前跟踪的实例（卡片那边已经收到终态信号） */
    void resetLaunchTask();

    // 实例维护
    void updateActiveInstance();    void rollbackActiveInstance();
    /** 真正把实例切到某个版本：校验、记住上一版、必要时自动准备资源 */
    bool applyInstanceTag(const QString &instanceId, const QString &tag,
                          const QString &successMessage);
    /** 升级流程的公共入口：最新版已装就直接切，没装就下载 */
    void startInstanceUpgrade(const QString &instanceId, const QString &tag);
    void checkForUpdates();
    void backupActiveWorlds();
    void backupSelectedWorld();
    void restoreActiveWorld();
    void deleteActiveBackup();
    void refreshWorldList();
    QString selectedWorldName() const;
    void installContent(int kind);
    void openContentFolder(int kind);
    void showLogs();
    void showCrashReports();
    void copyDiagnostics();
    void loadLogTail();

    HorizonRuntimeService *m_runtime = nullptr;
    HorizonCatalog *m_catalog = nullptr;
    HorizonGameInstaller *m_installer = nullptr;
    HorizonInstanceManager *m_instances = nullptr;
    HorizonSession *m_session = nullptr;
    /** 安装新实例的流水线（运行时 → 版本 → 26.3 资源 → 实例） */
    HorizonInstallFlow *m_flow = nullptr;

    // ── 安装新实例页（新样式表单）──
    QLineEdit *m_instanceNameEdit = nullptr;
    QComboBox *m_mcVersionCombo = nullptr;
    QPushButton *m_installFlowBtn = nullptr;
    QProgressBar *m_flowProgressBar = nullptr;
    QLabel *m_flowStatus = nullptr;
    QLabel *m_flowDetail = nullptr;
    QList<QLabel *> m_flowStepLabels;
    /** 这次安装挂在哪个任务上（任务栏 / 任务详情页共用） */
    QString m_installTaskId;

    QStackedWidget *m_sectionStack = nullptr;
    Section m_section = Section::Overview;
    /** 实例设置分区（与 Java 版实例设置页同一套控件结构） */
    RustInstanceSettingsPage *m_instanceSettingsPage = nullptr;

    // 状态徽标
    QLabel *m_runtimeBadge = nullptr;
    QLabel *m_buildBadge = nullptr;
    QLabel *m_accountBadge = nullptr;

    // 运行时
    QLabel *m_runtimeStatus = nullptr;
    QPushButton *m_runtimeAction = nullptr;
    QPushButton *m_runtimeFolder = nullptr;
    QProgressBar *m_runtimeProgressBar = nullptr;
    QLabel *m_runtimeProgressLabel = nullptr;

    // 版本
    QComboBox *m_buildCombo = nullptr;
    QLabel *m_buildStatus = nullptr;
    QPushButton *m_installBuildBtn = nullptr;
    QPushButton *m_removeBuildBtn = nullptr;
    QProgressBar *m_buildProgressBar = nullptr;
    QLabel *m_buildProgressLabel = nullptr;

    // 资源准备
    QLabel *m_minecraftDirLabel = nullptr;
    QPushButton *m_pickMinecraftBtn = nullptr;
    QPushButton *m_prepareBtn = nullptr;

    // 账号
    QLabel *m_accountStatus = nullptr;
    QLabel *m_launchIdentity = nullptr;   ///< 本次启动用的角色（离线 / 第三方 / 微软正版）
    QPushButton *m_signInBtn = nullptr;
    QLabel *m_signInCode = nullptr;
    QPushButton *m_openSignInBtn = nullptr;
    WebLoginWindow *m_loginWindow = nullptr;

    // 当前实例卡（启动 / 体检 / 更新 / 回滚 / 实例列表）
    QLabel *m_activeName = nullptr;
    QLabel *m_activeMeta = nullptr;
    QLabel *m_activeState = nullptr;
    QLabel *m_updateHint = nullptr;
    QPushButton *m_launchActiveBtn = nullptr;
    QPushButton *m_stopActiveBtn = nullptr;
    QPushButton *m_healthBtn = nullptr;
    QPushButton *m_shortcutBtn = nullptr;
    QPushButton *m_updateBtn = nullptr;
    QPushButton *m_rollbackBtn = nullptr;
    QPushButton *m_checkUpdateBtn = nullptr;
    QPushButton *m_instanceListBtn = nullptr;

    // 实例
    QComboBox *m_instanceCombo = nullptr;
    QLabel *m_instanceInfo = nullptr;
    QPushButton *m_newInstanceBtn = nullptr;
    QPushButton *m_renameInstanceBtn = nullptr;
    QPushButton *m_deleteInstanceBtn = nullptr;
    QPushButton *m_openInstanceBtn = nullptr;
    QPushButton *m_setTagBtn = nullptr;

    // 启动
    QPushButton *m_launchBtn = nullptr;
    QPushButton *m_stopBtn = nullptr;
    QLabel *m_launchStatus = nullptr;

    QPlainTextEdit *m_logView = nullptr;
    QListWidget *m_worldList = nullptr;
    QLabel *m_worldSummary = nullptr;

    /** 正在等安装完成后再切换的版本 tag（一键升级用） */
    QString m_pendingUpdateTag;
    /** 一键升级对应的实例（为空时按当前激活实例处理） */
    QString m_pendingUpdateInstanceId;
    /** 升级时清单还没拉下来：等 fetchedChanged 回来再继续 */
    bool m_pendingCatalogUpgrade = false;
    /** 用户手动点了「检查更新」：忽略「自动检查更新」关闭的设置 */
    bool m_manualUpdateCheck = false;

    // ── 启动任务：任务栏 / 任务列表里那条「启动游戏」对应的实例 ──
    /** 实例 ID（空 = 当前没有进行中的启动任务） */
    QString m_launchTaskInstanceId;
    /** 实例名（卡片标题、任务列表条目用） */
    QString m_launchTaskInstanceName;
};

#endif // RUSTEDITIONPAGE_H
