/**
 * @file   SettingsRustPage.h
 * @brief  Rust 版（Horizon）设置页
 * @author BlockBox Team
 * @date   2026-12-06
 *
 * Rust 版没有 Java 版的内存 / JVM / 加载器等概念，设置页只保留它真正需要的：
 *   - 运行时状态与数据目录
 *   - 下载镜像、自动检查更新、默认 26.3 文件夹
 *   - 当前实例与实例管理入口
 */

#ifndef SETTINGSRUSTPAGE_H
#define SETTINGSRUSTPAGE_H

#include <QLabel>
#include <QShowEvent>
#include <QWidget>

class QLineEdit;
class CustomCheckBox;
class StarlingSettingsPage;

class SettingsRustPage : public QWidget
{
    Q_OBJECT

public:
    explicit SettingsRustPage(QWidget *parent = nullptr);

    void refreshInfo();

signals:
    /** 跳转到 Rust 版实例列表 */
    void manageInstancesRequested();
    /** 跳转到 Rust 版首页（版本与更新） */
    void openBuildsRequested();
    /** 打开 Rust 版自己的微软账号登录 */
    void openAccountRequested();

protected:
    void showEvent(QShowEvent *event) override;

private:
    void initUI();
    void refreshRuntimeInfo();
    void refreshInstanceInfo();
    void loadSettings();
    void restoreDefaults();

    QLabel *m_runtimeValue = nullptr;
    StarlingSettingsPage *m_starlingSettingsPage = nullptr;
    QLabel *m_instanceValue = nullptr;
    QLabel *m_instanceDirValue = nullptr;
    QLineEdit *m_mirrorEdit = nullptr;
    QLineEdit *m_mcDirEdit = nullptr;
    CustomCheckBox *m_autoCheckBox = nullptr;
    CustomCheckBox *m_blockboxMirrorCheck = nullptr;

    // 当前实例的启动选项
    QLineEdit *m_serverEdit = nullptr;
    QLineEdit *m_extraArgsEdit = nullptr;
    CustomCheckBox *m_backupCheck = nullptr;
    QLabel *m_launchHint = nullptr;
    void saveLaunchOptions();
};

#endif // SETTINGSRUSTPAGE_H
