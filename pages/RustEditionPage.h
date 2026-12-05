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

#include <QWidget>

class QComboBox;
class QLabel;
class QPlainTextEdit;
class QProgressBar;
class QPushButton;

class HorizonCatalog;
class HorizonGameInstaller;
class HorizonInstanceManager;
class HorizonRuntimeService;
class HorizonSession;

class RustEditionPage : public QWidget
{
    Q_OBJECT

public:
    explicit RustEditionPage(QWidget *parent = nullptr);

    /** 当前设备是否在官方支持范围内（安卓 / 鸿蒙不支持） */
    static bool isSupportedOnThisPlatform();

    /** 每次切到本页时刷新状态 */
    void refresh();

signals:
    void backToJavaRequested();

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

private:
    void buildUi();
    QWidget *createCard(const QString &title, const QString &subtitle, QWidget *parent);
    QWidget *createInfoRow(const QString &title, const QString &detail, QWidget *parent) const;

    void refreshRuntimeUi();
    void refreshBuildCombo();
    void refreshInstanceCombo();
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
    void createInstance();
    void renameInstance();
    void deleteInstance();
    void openInstanceFolder();
    void switchInstanceTag();
    void startSignIn();
    void launchGame();
    void openSignInPage();

    HorizonRuntimeService *m_runtime = nullptr;
    HorizonCatalog *m_catalog = nullptr;
    HorizonGameInstaller *m_installer = nullptr;
    HorizonInstanceManager *m_instances = nullptr;
    HorizonSession *m_session = nullptr;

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
    QPushButton *m_signInBtn = nullptr;
    QLabel *m_signInCode = nullptr;
    QPushButton *m_openSignInBtn = nullptr;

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
};

#endif // RUSTEDITIONPAGE_H
