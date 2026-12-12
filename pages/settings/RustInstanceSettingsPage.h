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

    /** 实例注册表变化后重新读取（重命名 / 删除 / 换版本等） */
    void refreshFromManager();

    /** 子导航搜索框分发：对表单卡片做行级过滤 */
    Q_INVOKABLE void applyPageFilter(const QString &query);

protected:
    void showEvent(QShowEvent *event) override;

signals:
    /** 设置项发生变化 */
    void settingChanged();
    /** 实例名称 / 图标被修改（列表卡片需要重画） */
    void instanceInfoChanged(const QString &instanceId);
    /** 想去「版本与更新」（装版本 / 准备资源） */
    void manageBuildsRequested();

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
    void syncRuntimeRows();
    QString targetInstanceDir() const;

    QVBoxLayout *createSettingsCard(QVBoxLayout *parentLayout, const QString &title = QString(),
                                    bool startCollapsed = false);
    QHBoxLayout *appendSettingRow(QVBoxLayout *cardLayout, const QString &title,
                                  const QString &desc, const QString &help = QString(),
                                  bool isLast = false);

    QString m_instanceId;
    /** 回填控件期间为 true：避免 setText / setChecked 触发保存 */
    bool m_loading = false;

    // 实例信息
    QLineEdit *m_nameEdit = nullptr;
    QLabel *m_iconPreview = nullptr;
    QLabel *m_gameVersionValue = nullptr;
    QLabel *m_runtimeValue = nullptr;
    QString m_iconPath;

    // 版本与资源
    QComboBox *m_tagCombo = nullptr;
    QLabel *m_tagHint = nullptr;
    QLineEdit *m_minecraftDirEdit = nullptr;
    QPushButton *m_pickMinecraftBtn = nullptr;

    // 启动设置
    QLineEdit *m_serverEdit = nullptr;
    QLineEdit *m_extraArgsEdit = nullptr;
    CustomCheckBox *m_backupCheck = nullptr;
    CustomCheckBox *m_closeLauncherCheck = nullptr;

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

    // 子导航搜索：表单内容容器 + 行级过滤器
    QWidget *m_formContent = nullptr;
    PageFilter::PanelFilter m_panelFilter;

    QFutureWatcher<RustInstanceStats> m_statsWatcher;
};

#endif // RUSTINSTANCESETTINGSPAGE_H
