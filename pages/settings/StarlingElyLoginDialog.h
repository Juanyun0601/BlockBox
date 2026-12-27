/**
 * @file   StarlingElyLoginDialog.h
 * @brief  安卓端内置 Rust 版的 Ely.by 账号登录
 * @author BlockBox Team
 * @date   2026-12-26
 *
 * 走 Starling/Sunrise 使用的 Ely.by Yggdrasil 登录接口。密码只用于本次请求，
 * 不保存；登录成功后账号写进 accounts.json，令牌用 Android Keystore 密封。
 */

#ifndef STARLINGELYLOGINDIALOG_H
#define STARLINGELYLOGINDIALOG_H

#include <QDialog>
#include <QString>

class QLabel;
class QLineEdit;
class QNetworkAccessManager;
class QNetworkReply;
class QPushButton;

class StarlingElyLoginDialog : public QDialog
{
    Q_OBJECT

public:
    explicit StarlingElyLoginDialog(QWidget *parent = nullptr);
    ~StarlingElyLoginDialog() override;

private:
    void submit();
    void handleAuthReply(QNetworkReply *reply);
    void fetchTextures();
    void handleTexturesReply(QNetworkReply *reply);
    void saveAndFinish(const QString &skinUrl, const QString &skinModel,
                       const QString &capeUrl);
    void showError(const QString &message);
    void setBusy(bool busy);

    QNetworkAccessManager *m_network = nullptr;
    QLineEdit *m_userEdit = nullptr;
    QLineEdit *m_passwordEdit = nullptr;
    QLineEdit *m_otpEdit = nullptr;
    QLabel *m_statusLabel = nullptr;
    QPushButton *m_loginBtn = nullptr;
    QPushButton *m_cancelBtn = nullptr;

    QString m_clientToken;
    QString m_accessToken;
    QString m_uuid;
    QString m_name;
    bool m_busy = false;
};

#endif // STARLINGELYLOGINDIALOG_H
