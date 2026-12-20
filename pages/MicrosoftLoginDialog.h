/**
 * @file   MicrosoftLoginDialog.h
 * @brief  微软登录对话框类声明
 * @author BlockBox Team
 * @date   2026-05-10
 */
#ifndef MICROSOFTLOGINDIALOG_H
#define MICROSOFTLOGINDIALOG_H

#include <QDesktopServices>
#include <QDialog>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>

#include "utils/AuthManager.h"

class EmbeddedBrowserWidget;
class QFrame;
class QWidget;

class MicrosoftLoginDialog : public QDialog
{
    Q_OBJECT

public:
    explicit MicrosoftLoginDialog(QWidget *parent = nullptr);
    ~MicrosoftLoginDialog();

    /**
     * 微软账户登录当前是否可用。
     *
     * 已改用微软官方 Java 版启动器的公开 client_id（legacy Live 设备码登录），
     * 不再需要等待 Mojang 审批登录 API；保留这两个静态接口供旧调用方兼容。
     */
    static bool isLoginUnavailable();
    /** 「暂不可用」的统一文案：弹窗提示和页面内状态文字共用这一份 */
    static QString loginUnavailableMessage();
    /** 弹出「暂不可用」提示框 */
    static void showUnavailableNotice(QWidget *parent);

public slots:
    void startLogin();
    /** 关闭窗口（点右上角 X）也要停掉后台轮询 */
    void reject() override;

signals:
    void loginSucceeded(const QString &username, const QString &accessToken,
                        const QString &refreshToken, const QString &uuid);
    void loginFailed(const QString &errorMessage);
    void loginCanceled();

private slots:
    void onDeviceCodeReady(const QString &userCode, const QString &verificationUri,
                           int expiresInSeconds);
    void onLoginProgressChanged(int progress);
    void onLoginSuccess(const QString &username, const QString &accessToken,
                        const QString &refreshToken, const QString &uuid);
    void onLoginFailed(const QString &errorMessage);
    void onLoginCanceled();
    void onCancelButtonClicked();

private:
    QVBoxLayout *m_mainLayout;
    QProgressBar *m_progressBar;
    QLabel *m_statusLabel;
    QPushButton *m_cancelButton;
    QPushButton *m_openBrowserButton;
    AuthManager *m_authManager;
    bool m_isLoginInProgress;

    // 内嵌登录页（Windows 用 WebView2，安卓用系统 WebView 覆盖层）
    EmbeddedBrowserWidget *m_browser = nullptr;
    QFrame *m_browserCard = nullptr;
    QWidget *m_stretchWidget = nullptr;

    // 设备码登录
    QWidget *m_deviceCodeWidget;
    QLabel *m_deviceCodeHint;
    QLabel *m_deviceCodeLabel;
    QPushButton *m_copyCodeButton;
    QString m_verificationUri;
    QString m_userCode;

    void setupUI();
    void openVerificationPage();
    /// 在方块盒子窗口里打开微软验证页；平台不支持时返回 false，由调用方回退浏览器
    bool startEmbeddedPage();
    /// 收掉内嵌登录页（隐藏浏览器 / 关掉安卓覆盖层）
    void stopEmbeddedPage();
    /// 用户关掉内嵌登录窗口：取消这次登录
    void cancelLoginFromWebWindow();
    /// 内嵌登录页打不开：退回系统浏览器继续
    void fallbackToSystemBrowser();
};

#endif // MICROSOFTLOGINDIALOG_H
