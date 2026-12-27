/**
 * @file   StarlingMicrosoftLoginDialog.h
 * @brief  安卓端内置 Rust 版的微软正版设备码登录
 * @author BlockBox Team
 * @date   2026-12-26
 *
 * 走 Starling/Sunrise 使用的微软个人账号 v2 设备码流程，登录完成后把账号
 * 写进 accounts.json，并用同一把 Android Keystore 密钥密封令牌。
 */

#ifndef STARLINGMICROSOFTLOGINDIALOG_H
#define STARLINGMICROSOFTLOGINDIALOG_H

#include <QDateTime>
#include <QDialog>
#include <QJsonObject>
#include <QString>

class QLabel;
class QNetworkAccessManager;
class QNetworkReply;
class QPushButton;
class QTimer;

class StarlingMicrosoftLoginDialog : public QDialog
{
    Q_OBJECT

public:
    explicit StarlingMicrosoftLoginDialog(QWidget *parent = nullptr);
    ~StarlingMicrosoftLoginDialog() override;

private:
    void startDeviceCode();
    void handleDeviceCode(QNetworkReply *reply);
    void pollToken();
    void handlePollReply(QNetworkReply *reply);
    void startXbox();
    void handleXbox(QNetworkReply *reply);
    void startXsts();
    void handleXsts(QNetworkReply *reply);
    void startMinecraftLogin();
    void handleMinecraftLogin(QNetworkReply *reply);
    void startEntitlements();
    void handleEntitlements(QNetworkReply *reply);
    void startProfile();
    void handleProfile(QNetworkReply *reply);
    void saveAccountAndFinish(const QJsonObject &profile);
    void fail(const QString &message);
    void setStatus(const QString &message);
    QNetworkReply *postForm(const QString &url, const QByteArray &body);
    QNetworkReply *postJson(const QString &url, const QJsonObject &body,
                            const QString &bearer = QString());
    QNetworkReply *getJson(const QString &url, const QString &bearer = QString());
    QJsonObject readJsonReply(QNetworkReply *reply, int *httpStatus, QString *error) const;
    static QString oauthErrorText(const QString &code);

    QNetworkAccessManager *m_network = nullptr;
    QTimer *m_pollTimer = nullptr;

    QLabel *m_codeLabel = nullptr;
    QLabel *m_uriLabel = nullptr;
    QLabel *m_statusLabel = nullptr;
    QPushButton *m_copyBtn = nullptr;
    QPushButton *m_openBtn = nullptr;
    QPushButton *m_cancelBtn = nullptr;

    QString m_deviceCode;
    QString m_userCode;
    QString m_verificationUri;
    int m_intervalSeconds = 5;
    QDateTime m_deadline;
    bool m_pollInFlight = false;
    bool m_finished = false;

    QString m_msAccessToken;
    QString m_msRefreshToken;
    QString m_xblToken;
    QString m_xstsToken;
    QString m_uhs;
    QString m_xuid;
    QString m_minecraftToken;
    qint64 m_minecraftExpiresAt = 0;
};

#endif // STARLINGMICROSOFTLOGINDIALOG_H
