/**
 * @file   RustInstanceSettingsPage.h
 * @brief  Rust 版（Horizon）单个实例设置页类声明
 * @author BlockBox Team
 * @date   2026-12-06
 *
 * 页面结构对齐 Java 版 InstanceGameSettingsPage：顶部工具栏（实例设置 /
 * 重置 / 保存设置）+ 可折叠设置分区卡片 + QScrollArea，按 Rust 版
 * （Horizon 运行时）的特性组织分区：
 *   - 实例信息：图标 / 名称 / 游戏版本 / 运行时
 *   - 版本与资源：该实例使用的 Horizon 版本、资源准备状态、26.3 源目录
 *   - 启动设置：启动后进入的服务器、额外启动参数、启动前备份、启动后关闭
 *   - 游戏目录：实例的 HORIZON_HOME
 *   - 数据与存储：存档 / 备份 / 资源包 / 模组数量与占用
 *
 * 名称、图标、版本、启动参数都写回 HorizonInstanceManager（meta.json），
 * 换台机器带着实例目录一起走。
 */

#ifndef RUSTINSTANCESETTINGSPAGE_H
#define RUSTINSTANCESETTINGSPAGE_H

#include <QFutureWatcher>
#include <QString>
#include <QWidget>

#include "utils/PageFilter.h"

class CustomCheckBox;
class QComboBox;
class QHBoxLayout;
class QLabel;
class QLineEdit;
class QProgressBar;
class QPushButton;
class QVBoxLayout;

/** 实例目录统计结果（后台线程算，避免大实例卡界面） */
struct RustInstanceStats
{
    QString instanceId;
    int worlds = 0;
    int backups = 0;
    int resourcePacks = 0;
    int mods = 0;
    qint64 bytes = 0;
};

class RustInstanceSettingsPage : public QWidget
{
    Q_OBJECT

public:
    explicit RustInstanceSettingsPage(QWidget *parent = nullptr);
    ~RustInstanceSettingsPage() override;

    /** 切换当前实例：重新载入该实例的专属设置并刷新信息 */
    void setInstanceId(const QString &instanceId);
    QString instanceId() const { return m_instanceId; }

    /** 实例助手小窗模式：把「左说明、右控件」的设置行改成上下排列（只在首次启用时切换一次布局） */
    void setCompactMode(bool compact);

    /** 实例注册表变化后重新读取（重命名 / 删除 / 换版本等） */
    void refreshFromManager();

    /** 子导航搜索框分发：对表单卡片做行级过滤 */
    Q_INVOKABLE void applyPageFilter(const QString &query);

public slots:
    /** 外层控制台的一键升级进度（只显示当前实例的） */
    void onUpgradeStarted(const QString &instanceId, const QString &tag);
    void onUpgradeProgress(const QString &instanceId, const QString &stage, int percent);
    void onUpgradeFinished(const QString &instanceId, bool ok, const QString &message);

protected:
    void showEvent(QShowEvent *event) override;

signals:
    /** 设置项发生变化 */
    void settingChanged();
    /** 实例名称 / 图标被修改（列表卡片需要重画） */
    void instanceInfoChanged(const QString &instanceId);
    /** 想去「版本与更新」（装版本 / 准备资源） */
    void manageBuildsRequested();
    /** 一键升级到最新版（由 Rust 版控制台负责下载与切换） */
    void upgradeRequested(const QString &instanceId);
    /** 回滚到该实例的上一版 */
    void rollbackRequested(const QString &instanceId);
    /** 对该实例做一次启动前体检 */
    void healthCheckRequested(const QString &instanceId);
    /** 用实例的 26.3 目录重新准备一次资源 */
    void prepareRequested(const QString &instanceId);
    /** 去「账号与登录」页（看 / 换启动身份） */
    void accountRequested();
    /** 实例已被删除：外层页面应该离开这个实例 */
    void instanceRemoved(const QString &instanceId);

private:
    void initUI();
    void loadSettings();
    void saveLaunchOptions();
    /** 实例名称输入框失焦 / 点保存时提交改名 */
    void commitInstanceName();
    void restoreDefaults();
    void refreshInstanceInfo();
    void refreshTagCombo();
    void refreshStorageStats();
    void startAsyncStats();
    void onStatsCalculated();
    void chooseInstanceIcon();
    void resetInstanceIcon();
    void updateIconPreview();
    void chooseMinecraftDir();
    void clearMinecraftDir();
    void syncRuntimeRows();

    // ── 状态 / 身份 / 校验 ──
    void refreshStateRows();
    void refreshLaunchIdentity();
    void updateServerHint();
    /** 把「启动后进入服务器」的地址发送快捷启动到桌面 */
    void sendServerShortcut();
    bool isInstanceRunning() const;
    void setRowEnabled(QWidget *widget, bool enabled);

    // ── 维护操作 ──
    void startBackupAllWorlds();
    void onBackupFinished();
    void cleanupOldBackups();
    void copyDiagnostics();
    void deleteCurrentInstance();
    void openSubDir(const QString &path);
    QString targetInstanceDir() const;

    QVBoxLayout *createSettingsCard(QVBoxLayout *parentLayout, const QString &title = QString(),
                                    bool startCollapsed = false);
    QHBoxLayout *appendSettingRow(QVBoxLayout *cardLayout, const QString &title,
                                  const QString &desc, const QString &help = QString(),
                                  bool isLast = false);

    QString m_instanceId;
    /** 回填控件期间为 true：避免 setText / setChecked 触发保存 */
    bool m_loading = false;
    /** 实例助手小窗模式（收紧设置行留白） */
    bool m_compact = false;

    // 实例信息
    QLineEdit *m_nameEdit = nullptr;
    QLabel *m_iconPreview = nullptr;
    QLabel *m_gameVersionValue = nullptr;
    QLabel *m_runtimeValue = nullptr;
    QLabel *m_stateValue = nullptr;
    QLabel *m_createdValue = nullptr;
    QLabel *m_lastPlayedValue = nullptr;
    QString m_iconPath;

    // 版本与资源
    QComboBox *m_tagCombo = nullptr;
    QLabel *m_tagHint = nullptr;
    QLineEdit *m_minecraftDirEdit = nullptr;
    QPushButton *m_pickMinecraftBtn = nullptr;
    QPushButton *m_clearMinecraftBtn = nullptr;
    QPushButton *m_upgradeBtn = nullptr;
    QPushButton *m_rollbackBtn = nullptr;
    QPushButton *m_healthBtn = nullptr;
    QPushButton *m_prepareBtn = nullptr;
    QWidget *m_upgradeProgressRow = nullptr;
    QLabel *m_upgradeProgressLabel = nullptr;
    QProgressBar *m_upgradeProgressBar = nullptr;

    // 启动设置
    QLineEdit *m_serverEdit = nullptr;
    QLineEdit *m_extraArgsEdit = nullptr;
    CustomCheckBox *m_backupCheck = nullptr;
    CustomCheckBox *m_closeLauncherCheck = nullptr;
    QLabel *m_serverHint = nullptr;
    QPushButton *m_serverShortcutBtn = nullptr;
    QLabel *m_identityValue = nullptr;

    // 游戏目录
    QLabel *m_dataDirValue = nullptr;
    QPushButton *m_openDataDirBtn = nullptr;

    // 数据与存储
    QLabel *m_worldsValue = nullptr;
    QLabel *m_backupsValue = nullptr;
    QLabel *m_resourcePacksValue = nullptr;
    QLabel *m_modsValue = nullptr;
    QLabel *m_sizeValue = nullptr;
    QPushButton *m_rescanBtn = nullptr;
    QPushButton *m_backupAllBtn = nullptr;
    QPushButton *m_cleanupBackupsBtn = nullptr;

    // 维护 / 危险操作
    QPushButton *m_deleteBtn = nullptr;

    /** 后台在备份：按钮先禁用，避免重复点 */
    bool m_busy = false;
    int m_backupDone = 0;
    QFutureWatcher<QString> m_backupWatcher;

    // 子导航搜索：表单内容容器 + 行级过滤器
    QWidget *m_formContent = nullptr;
    PageFilter::PanelFilter m_panelFilter;

    QFutureWatcher<RustInstanceStats> m_statsWatcher;
};

#endif // RUSTINSTANCESETTINGSPAGE_H
