/**
 * @file   AuthManagerMicrosoft.cpp
 * @brief  微软认证模块
 * @author BlockBox Team
 * @date   2026-05-10
 *
 * Java 版正版登录走微软官方启动器的公开 client_id（legacy Live OAuth）：
 *   设备码（oauth20_connect.srf）→ 轮询令牌（oauth20_token.srf）
 *   → Xbox Live 用户令牌 → XSTS 授权 → Minecraft 服务令牌 → 正版校验与角色档案。
 * 这个 client_id 不属于任何 Entra 租户，设备码和换令牌都必须留在 login.live.com，
 * 打到 login.microsoftonline.com 的 v2 端点会被直接拒绝。
 */
#include "utils/AuthManager.h"

#include <functional>

#include <QCryptographicHash>
#include <QDateTime>
#include <QDesktopServices>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRandomGenerator>
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>

namespace {

/// legacy Live OAuth 用来换取用户令牌的 scope
const char *kMicrosoftScope = "service::user.auth.xboxlive.com::MBI_SSL";
const char *kMicrosoftDeviceCodeUrl = "https://login.live.com/oauth20_connect.srf";
const char *kMicrosoftTokenUrl = "https://login.live.com/oauth20_token.srf";
const char *kMicrosoftAuthorizeUrl = "https://login.live.com/oauth20_authorize.srf";
const char *kMicrosoftDeviceCodeGrant = "urn:ietf:params:oauth:grant-type:device_code";
const char *kXboxLiveAuthUrl = "https://user.auth.xboxlive.com/user/authenticate";
const char *kXstsAuthUrl = "https://xsts.auth.xboxlive.com/xsts/authorize";
const char *kMinecraftLoginUrl = "https://api.minecraftservices.com/authentication/login_with_xbox";
const char *kMinecraftEntitlementsUrl = "https://api.minecraftservices.com/entitlements/mcstore";
const char *kMinecraftProfileUrl = "https://api.minecraftservices.com/minecraft/profile";
const char *kUserAgent = "BlockBox/1.0 (Minecraft Java Launcher)";

/// 统一取微软 / Minecraft 接口返回的错误说明
QString apiErrorText(const QJsonObject &object, const QString &fallback)
{
    const QString description = object.value(QStringLiteral("error_description")).toString().trimmed();
    if (!description.isEmpty())
        return QUrl::fromPercentEncoding(description.toUtf8());
    const QString message = object.value(QStringLiteral("errorMessage")).toString().trimmed();
    if (!message.isEmpty())
        return message;
    const QString error = object.value(QStringLiteral("error")).toString().trimmed();
    if (!error.isEmpty())
        return error;
    return fallback;
}

/// Xbox Live / XSTS 的 XErr 翻成用户能看懂的话
QString xboxErrorText(const QJsonObject &object, const QString &fallback)
{
    // XErr 是 64 位数值（2148916233 等已超出 int 范围）
    const qint64 xerr = static_cast<qint64>(object.value(QStringLiteral("XErr")).toDouble());
    switch (xerr) {
    case 2148916233LL:
        return QObject::tr("这个微软账号还没有 Xbox 账号，先去 xbox.com 用同一个账号登录一次（会免费创建）再回来。");
    case 2148916235LL:
        return QObject::tr("这个微软账号所在地区不支持 Xbox Live，请换一个网络或账号再试。");
    case 2148916236LL:
    case 2148916237LL:
        return QObject::tr("这个微软账号需要先完成成人验证（韩国地区）。");
    case 2148916238LL:
        return QObject::tr("这是儿童账号，需要家长在微软家庭组里同意后才能登录。");
    case 2148916227LL:
        return QObject::tr("这个 Xbox 账号已被封禁。");
    default:
        break;
    }
    if (xerr != 0)
        return QObject::tr("Xbox 授权失败（错误码 %1）").arg(xerr);
    return apiErrorText(object, fallback);
}

/// 请求头：表单 POST
QNetworkRequest formRequest(const QUrl &url)
{
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader,
                      QStringLiteral("application/x-www-form-urlencoded"));
    request.setRawHeader("Accept", "application/json");
    request.setHeader(QNetworkRequest::UserAgentHeader, QString::fromLatin1(kUserAgent));
    return request;
}

/// 请求头：JSON POST / GET
QNetworkRequest jsonRequest(const QUrl &url)
{
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setRawHeader("Accept", "application/json");
    request.setHeader(QNetworkRequest::UserAgentHeader, QString::fromLatin1(kUserAgent));
    return request;
}

}  // namespace

void AuthManager::microsoftAuthenticate()
{
    m_loginProgress = 0;
    m_isMicrosoftLoginCanceled = false;
    m_currentAuthStep = StepGetAuthorizationCode;
    m_retryCount = 0;
    m_deviceCode.clear();
    m_deviceUserCode.clear();
    m_deviceVerificationUri.clear();
    m_deviceCodeDeadlineMs = 0;
    m_deviceCodePollInFlight = false;
    m_devicePollFailures = 0;
    if (m_deviceCodeTimer)
        m_deviceCodeTimer->stop();

    emit microsoftLoginStarted();
    emit microsoftLoginProgressChanged(5);

    QUrlQuery query;
    query.addQueryItem(QStringLiteral("client_id"), m_microsoftClientId);
    query.addQueryItem(QStringLiteral("scope"), QString::fromLatin1(kMicrosoftScope));
    query.addQueryItem(QStringLiteral("response_type"), QStringLiteral("device_code"));

    QNetworkReply *reply = m_networkManager->post(
        formRequest(QUrl(QString::fromLatin1(kMicrosoftDeviceCodeUrl))),
        query.toString(QUrl::FullyEncoded).toUtf8());
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (reply)
            onMicrosoftDeviceCodeReplyFinished(reply);
    });
}

void AuthManager::onMicrosoftDeviceCodeReplyFinished(QNetworkReply *reply)
{
    if (m_isMicrosoftLoginCanceled) {
        reply->deleteLater();
        return;
    }

    const QByteArray responseData = reply->readAll();
    const QNetworkReply::NetworkError networkError = reply->error();
    const QString networkErrorText = reply->errorString();
    reply->deleteLater();

    const QJsonDocument doc = QJsonDocument::fromJson(responseData);
    const QJsonObject response = doc.object();

    if (!doc.isObject()) {
        failMicrosoftLogin(tr("申请登录验证码失败：%1").arg(networkErrorText));
        return;
    }
    if (response.contains(QStringLiteral("error"))) {
        failMicrosoftLogin(tr("申请登录验证码失败：%1")
                               .arg(apiErrorText(response, networkErrorText)));
        return;
    }

    const QString userCode = response.value(QStringLiteral("user_code")).toString();
    const QString deviceCode = response.value(QStringLiteral("device_code")).toString();
    QString verificationUri = response.value(QStringLiteral("verification_uri")).toString();
    if (verificationUri.isEmpty())
        verificationUri = response.value(QStringLiteral("verification_url")).toString();
    if (verificationUri.isEmpty())
        verificationUri = QStringLiteral("https://www.microsoft.com/link");
    const int expiresIn = qMax(60, response.value(QStringLiteral("expires_in")).toInt(900));
    const int interval = qMax(1, response.value(QStringLiteral("interval")).toInt(5));

    if (userCode.isEmpty() || deviceCode.isEmpty()) {
        if (networkError != QNetworkReply::NoError)
            failMicrosoftLogin(tr("申请登录验证码失败：%1").arg(networkErrorText));
        else
            failMicrosoftLogin(tr("微软没有返回登录验证码，请重试。"));
        return;
    }

    m_deviceCode = deviceCode;
    m_deviceUserCode = userCode;
    m_deviceVerificationUri = verificationUri;
    m_devicePollIntervalMs = interval * 1000;
    m_deviceCodeDeadlineMs = QDateTime::currentMSecsSinceEpoch() + qint64(expiresIn) * 1000;
    m_devicePollFailures = 0;
    m_deviceCodePollInFlight = false;

    if (!m_deviceCodeTimer) {
        m_deviceCodeTimer = new QTimer(this);
        m_deviceCodeTimer->setSingleShot(true);
        connect(m_deviceCodeTimer, &QTimer::timeout, this, &AuthManager::onDeviceCodePollTimeout);
    }

    emit microsoftLoginProgressChanged(15);
    emit microsoftDeviceCodeReceived(userCode, verificationUri, expiresIn);
    m_deviceCodeTimer->start(m_devicePollIntervalMs);
}

void AuthManager::onDeviceCodePollTimeout()
{
    if (m_isMicrosoftLoginCanceled)
        return;
    if (QDateTime::currentMSecsSinceEpoch() >= m_deviceCodeDeadlineMs) {
        failMicrosoftLogin(tr("登录验证码已过期，请重新登录。"));
        return;
    }
    if (m_deviceCodePollInFlight) {
        // 上一次轮询还没回来，下一轮再看
        m_deviceCodeTimer->start(qMin(m_devicePollIntervalMs, 1000));
        return;
    }

    m_deviceCodePollInFlight = true;
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("client_id"), m_microsoftClientId);
    query.addQueryItem(QStringLiteral("grant_type"), QString::fromLatin1(kMicrosoftDeviceCodeGrant));
    query.addQueryItem(QStringLiteral("device_code"), m_deviceCode);

    QNetworkReply *reply = m_networkManager->post(
        formRequest(QUrl(QString::fromLatin1(kMicrosoftTokenUrl))),
        query.toString(QUrl::FullyEncoded).toUtf8());
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (reply)
            onMicrosoftDeviceCodeTokenReplyFinished(reply);
    });
}

void AuthManager::onMicrosoftDeviceCodeTokenReplyFinished(QNetworkReply *reply)
{
    if (m_isMicrosoftLoginCanceled) {
        reply->deleteLater();
        return;
    }

    m_deviceCodePollInFlight = false;
    const QByteArray responseData = reply->readAll();
    const QString networkErrorText = reply->errorString();
    reply->deleteLater();

    const QJsonDocument doc = QJsonDocument::fromJson(responseData);
    const QJsonObject response = doc.object();

    if (doc.isObject() && response.contains(QStringLiteral("access_token"))) {
        m_accessToken = response.value(QStringLiteral("access_token")).toString();
        m_refreshToken = response.value(QStringLiteral("refresh_token")).toString();
        m_deviceCode.clear();
        m_deviceUserCode.clear();
        if (m_deviceCodeTimer)
            m_deviceCodeTimer->stop();
        m_devicePollFailures = 0;
        m_currentAuthStep = StepGetAccessToken;
        emit microsoftLoginProgressChanged(35);
        getXboxLiveToken(m_accessToken);
        return;
    }

    const QString error = response.value(QStringLiteral("error")).toString();
    if (error == QLatin1String("authorization_pending") || error == QLatin1String("slow_down")) {
        if (error == QLatin1String("slow_down"))
            m_devicePollIntervalMs += 5000;
        if (QDateTime::currentMSecsSinceEpoch() >= m_deviceCodeDeadlineMs) {
            failMicrosoftLogin(tr("登录验证码已过期，请重新登录。"));
            return;
        }
        if (m_deviceCodeTimer)
            m_deviceCodeTimer->start(m_devicePollIntervalMs);
        return;
    }
    if (error == QLatin1String("expired_token") || error == QLatin1String("code_expired")) {
        failMicrosoftLogin(tr("登录验证码已过期，请重新登录。"));
        return;
    }
    if (error == QLatin1String("access_denied") || error == QLatin1String("authorization_declined")) {
        failMicrosoftLogin(tr("你已取消微软登录授权。"));
        return;
    }
    if (error == QLatin1String("bad_verification_code")) {
        failMicrosoftLogin(tr("登录验证码无效，请重新登录。"));
        return;
    }
    if (!error.isEmpty()) {
        failMicrosoftLogin(tr("微软登录失败：%1").arg(apiErrorText(response, error)));
        return;
    }

    // 没有 JSON（网络抖动 / 超时）：接着轮询几次，超过上限再报错
    if (QDateTime::currentMSecsSinceEpoch() >= m_deviceCodeDeadlineMs) {
        failMicrosoftLogin(tr("登录超时，请重新登录。"));
        return;
    }
    ++m_devicePollFailures;
    if (m_devicePollFailures >= 3) {
        failMicrosoftLogin(tr("网络连接失败：%1").arg(networkErrorText));
        return;
    }
    if (m_deviceCodeTimer)
        m_deviceCodeTimer->start(m_devicePollIntervalMs);
}

void AuthManager::failMicrosoftLogin(const QString &message)
{
    if (m_deviceCodeTimer)
        m_deviceCodeTimer->stop();
    m_deviceCodePollInFlight = false;
    m_deviceCode.clear();
    m_deviceUserCode.clear();
    m_currentAuthStep = StepNone;
    emit microsoftLoginFailed(message);
}

void AuthManager::microsoftAuthenticateWithCode(const QString &code)
{
    if (m_isMicrosoftLoginCanceled) {
        emit microsoftLoginCanceled();
        return;
    }

    m_loginProgress = 30;
    emit microsoftLoginProgressChanged(m_loginProgress);
    m_currentAuthStep = StepGetAccessToken;

    QUrlQuery query;
    query.addQueryItem(QStringLiteral("client_id"), m_microsoftClientId);
    query.addQueryItem(QStringLiteral("scope"), QString::fromLatin1(kMicrosoftScope));
    query.addQueryItem(QStringLiteral("code"), code);
    query.addQueryItem(QStringLiteral("redirect_uri"), m_microsoftRedirectUri);
    query.addQueryItem(QStringLiteral("grant_type"), QStringLiteral("authorization_code"));

    QNetworkReply *reply = m_networkManager->post(
        formRequest(QUrl(QString::fromLatin1(kMicrosoftTokenUrl))),
        query.toString(QUrl::FullyEncoded).toUtf8());
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (reply)
            onMicrosoftTokenReplyFinished(reply);
    });
}

void AuthManager::microsoftRefreshToken(const QString &refreshToken)
{
    if (m_isMicrosoftLoginCanceled) {
        emit microsoftLoginCanceled();
        return;
    }

    m_refreshToken = refreshToken;
    m_loginProgress = 10;
    emit microsoftLoginProgressChanged(m_loginProgress);
    m_currentAuthStep = StepRefreshToken;

    QUrlQuery query;
    query.addQueryItem(QStringLiteral("client_id"), m_microsoftClientId);
    query.addQueryItem(QStringLiteral("scope"), QString::fromLatin1(kMicrosoftScope));
    query.addQueryItem(QStringLiteral("refresh_token"), refreshToken);
    query.addQueryItem(QStringLiteral("grant_type"), QStringLiteral("refresh_token"));

    QNetworkReply *reply = m_networkManager->post(
        formRequest(QUrl(QString::fromLatin1(kMicrosoftTokenUrl))),
        query.toString(QUrl::FullyEncoded).toUtf8());
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (reply)
            onMicrosoftRefreshTokenReplyFinished(reply);
    });
}

void AuthManager::getXboxLiveToken(const QString &accessToken)
{
    if (m_isMicrosoftLoginCanceled) {
        emit microsoftLoginCanceled();
        return;
    }

    m_loginProgress = 40;
    emit microsoftLoginProgressChanged(m_loginProgress);
    m_currentAuthStep = StepGetXboxLiveToken;

    QJsonObject properties;
    properties[QStringLiteral("AuthMethod")] = QStringLiteral("RPS");
    properties[QStringLiteral("SiteName")] = QStringLiteral("user.auth.xboxlive.com");
    // legacy live.com 的令牌加 t= 前缀；v2（Microsoft Entra）令牌才用 d=
    properties[QStringLiteral("RpsTicket")] = QStringLiteral("t=") + accessToken;
    QJsonObject requestBody;
    requestBody[QStringLiteral("Properties")] = properties;
    requestBody[QStringLiteral("RelyingParty")] = QStringLiteral("http://auth.xboxlive.com");
    requestBody[QStringLiteral("TokenType")] = QStringLiteral("JWT");

    QNetworkReply *reply = m_networkManager->post(
        jsonRequest(QUrl(QString::fromLatin1(kXboxLiveAuthUrl))),
        QJsonDocument(requestBody).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (reply)
            onMicrosoftXboxLiveTokenReplyFinished(reply);
    });
}

void AuthManager::getXboxSecureToken(const QString &xboxLiveToken)
{
    if (m_isMicrosoftLoginCanceled) {
        emit microsoftLoginCanceled();
        return;
    }

    m_xboxLiveToken = xboxLiveToken;
    m_loginProgress = 50;
    emit microsoftLoginProgressChanged(m_loginProgress);
    m_currentAuthStep = StepGetXboxSecureToken;

    QJsonObject properties;
    properties[QStringLiteral("SandboxId")] = QStringLiteral("RETAIL");
    properties[QStringLiteral("UserTokens")] = QJsonArray{xboxLiveToken};
    QJsonObject requestBody;
    requestBody[QStringLiteral("Properties")] = properties;
    requestBody[QStringLiteral("RelyingParty")] = QStringLiteral("rp://api.minecraftservices.com/");
    requestBody[QStringLiteral("TokenType")] = QStringLiteral("JWT");

    QNetworkReply *reply = m_networkManager->post(
        jsonRequest(QUrl(QString::fromLatin1(kXstsAuthUrl))),
        QJsonDocument(requestBody).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (reply)
            onMicrosoftXboxSecureTokenReplyFinished(reply);
    });
}

void AuthManager::getMinecraftAccessToken(const QString &xstsToken, const QString &uhs)
{
    if (m_isMicrosoftLoginCanceled) {
        emit microsoftLoginCanceled();
        return;
    }

    m_xstsToken = xstsToken;
    m_uhs = uhs;
    m_loginProgress = 60;
    emit microsoftLoginProgressChanged(m_loginProgress);
    m_currentAuthStep = StepGetMinecraftAccessToken;

    QJsonObject requestBody;
    requestBody[QStringLiteral("identityToken")] =
        QStringLiteral("XBL3.0 x=") + uhs + QLatin1Char(';') + xstsToken;

    QNetworkReply *reply = m_networkManager->post(
        jsonRequest(QUrl(QString::fromLatin1(kMinecraftLoginUrl))),
        QJsonDocument(requestBody).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (reply)
            onMicrosoftMinecraftAccessTokenReplyFinished(reply);
    });
}

void AuthManager::validateMinecraftOwnership(const QString &minecraftAccessToken)
{
    if (m_isMicrosoftLoginCanceled) {
        emit microsoftLoginCanceled();
        return;
    }

    m_loginProgress = 70;
    emit microsoftLoginProgressChanged(m_loginProgress);
    m_currentAuthStep = StepValidateMinecraftOwnership;

    QNetworkRequest request = jsonRequest(QUrl(QString::fromLatin1(kMinecraftEntitlementsUrl)));
    request.setRawHeader("Authorization", ("Bearer " + minecraftAccessToken).toUtf8());
    QNetworkReply *reply = m_networkManager->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (reply)
            onMicrosoftEntitlementsReplyFinished(reply);
    });
}

void AuthManager::getMinecraftProfile(const QString &minecraftAccessToken)
{
    if (m_isMicrosoftLoginCanceled) {
        emit microsoftLoginCanceled();
        return;
    }

    m_loginProgress = 80;
    emit microsoftLoginProgressChanged(m_loginProgress);
    m_currentAuthStep = StepGetMinecraftProfile;

    QNetworkRequest request = jsonRequest(QUrl(QString::fromLatin1(kMinecraftProfileUrl)));
    request.setRawHeader("Authorization", ("Bearer " + minecraftAccessToken).toUtf8());
    QNetworkReply *reply = m_networkManager->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (reply)
            onMicrosoftMinecraftProfileReplyFinished(reply);
    });
}

void AuthManager::cancelMicrosoftLogin()
{
    if (m_deviceCodeTimer)
        m_deviceCodeTimer->stop();
    m_deviceCodePollInFlight = false;
    m_deviceCode.clear();
    m_deviceUserCode.clear();
    m_isMicrosoftLoginCanceled = true;
    m_loginProgress = 0;
    m_currentAuthStep = StepNone;
    emit microsoftLoginCanceled();
}

int AuthManager::loginProgress() const
{
    return m_loginProgress;
}

QString AuthManager::microsoftRedirectUri() const
{
    return m_microsoftRedirectUri;
}

void AuthManager::onMicrosoftTokenReplyFinished(QNetworkReply *reply)
{
    if (m_isMicrosoftLoginCanceled) {
        reply->deleteLater();
        return;
    }

    const QByteArray responseData = reply->readAll();
    const QJsonDocument doc = QJsonDocument::fromJson(responseData);
    const QJsonObject response = doc.object();
    reply->deleteLater();

    if (!doc.isObject()) {
        emit microsoftLoginFailed(tr("服务器响应格式错误"));
        return;
    }
    if (response.contains(QStringLiteral("error"))) {
        const QString errorCode = response.value(QStringLiteral("error")).toString();
        if (errorCode == QLatin1String("invalid_grant"))
            emit microsoftLoginFailed(tr("授权码无效或已过期，请重新登录"));
        else if (errorCode == QLatin1String("access_denied"))
            emit microsoftLoginFailed(tr("用户拒绝授权"));
        else if (errorCode == QLatin1String("invalid_client"))
            emit microsoftLoginFailed(tr("客户端ID无效"));
        else
            emit microsoftLoginFailed(tr("获取令牌失败：%1").arg(apiErrorText(response, errorCode)));
        return;
    }
    if (!response.contains(QStringLiteral("access_token"))) {
        emit microsoftLoginFailed(tr("未获取到访问令牌"));
        return;
    }

    m_accessToken = response.value(QStringLiteral("access_token")).toString();
    m_refreshToken = response.value(QStringLiteral("refresh_token")).toString();
    getXboxLiveToken(m_accessToken);
}

void AuthManager::onMicrosoftRefreshTokenReplyFinished(QNetworkReply *reply)
{
    if (m_isMicrosoftLoginCanceled) {
        reply->deleteLater();
        return;
    }

    const QByteArray responseData = reply->readAll();
    const QJsonDocument doc = QJsonDocument::fromJson(responseData);
    const QJsonObject response = doc.object();
    reply->deleteLater();

    if (!doc.isObject()) {
        emit microsoftLoginFailed(tr("服务器响应格式错误"));
        return;
    }
    if (response.contains(QStringLiteral("error"))) {
        const QString errorCode = response.value(QStringLiteral("error")).toString();
        if (errorCode == QLatin1String("invalid_grant")) {
            // 刷新令牌过期或已被吊销：重新走一次登录
            microsoftAuthenticate();
            return;
        }
        emit microsoftLoginFailed(tr("刷新令牌失败：%1").arg(apiErrorText(response, errorCode)));
        return;
    }
    if (!response.contains(QStringLiteral("access_token"))) {
        emit microsoftLoginFailed(tr("未获取到访问令牌"));
        return;
    }

    m_accessToken = response.value(QStringLiteral("access_token")).toString();
    const QString newRefresh = response.value(QStringLiteral("refresh_token")).toString();
    if (!newRefresh.isEmpty())
        m_refreshToken = newRefresh;
    getXboxLiveToken(m_accessToken);
}

void AuthManager::onMicrosoftXboxLiveTokenReplyFinished(QNetworkReply *reply)
{
    if (m_isMicrosoftLoginCanceled) {
        reply->deleteLater();
        return;
    }

    const QByteArray responseData = reply->readAll();
    const QJsonDocument doc = QJsonDocument::fromJson(responseData);
    const QJsonObject response = doc.object();
    const QNetworkReply::NetworkError networkError = reply->error();
    reply->deleteLater();

    if (doc.isObject() && (response.contains(QStringLiteral("XErr"))
                           || response.contains(QStringLiteral("error"))
                           || response.contains(QStringLiteral("errorMessage")))) {
        emit microsoftLoginFailed(xboxErrorText(response, tr("Xbox Live 登录失败")));
        return;
    }
    if (networkError != QNetworkReply::NoError) {
        handleNetworkError(reply, [this]() { getXboxLiveToken(m_accessToken); });
        return;
    }
    if (!doc.isObject() || !response.contains(QStringLiteral("Token"))) {
        emit microsoftLoginFailed(tr("未获取到Xbox Live令牌"));
        return;
    }

    const QString xboxLiveToken = response.value(QStringLiteral("Token")).toString();
    m_xboxLiveToken = xboxLiveToken;
    getXboxSecureToken(xboxLiveToken);
}

void AuthManager::onMicrosoftXboxSecureTokenReplyFinished(QNetworkReply *reply)
{
    if (m_isMicrosoftLoginCanceled) {
        reply->deleteLater();
        return;
    }

    const QByteArray responseData = reply->readAll();
    const QJsonDocument doc = QJsonDocument::fromJson(responseData);
    const QJsonObject response = doc.object();
    const QNetworkReply::NetworkError networkError = reply->error();
    reply->deleteLater();

    if (doc.isObject() && (response.contains(QStringLiteral("XErr"))
                           || response.contains(QStringLiteral("error"))
                           || response.contains(QStringLiteral("errorMessage")))) {
        emit microsoftLoginFailed(xboxErrorText(response, tr("Xbox 授权失败")));
        return;
    }
    if (networkError != QNetworkReply::NoError) {
        handleNetworkError(reply, [this]() { getXboxSecureToken(m_xboxLiveToken); });
        return;
    }
    if (!doc.isObject() || !response.contains(QStringLiteral("Token"))) {
        emit microsoftLoginFailed(tr("未获取到Xbox安全令牌"));
        return;
    }

    const QString xstsToken = response.value(QStringLiteral("Token")).toString();
    QString uhs;
    const QJsonObject displayClaims =
        response.value(QStringLiteral("DisplayClaims")).toObject();
    const QJsonArray xui = displayClaims.value(QStringLiteral("xui")).toArray();
    if (!xui.isEmpty())
        uhs = xui.first().toObject().value(QStringLiteral("uhs")).toString();

    if (uhs.isEmpty()) {
        emit microsoftLoginFailed(tr("未获取到UHS信息"));
        return;
    }

    getMinecraftAccessToken(xstsToken, uhs);
}

void AuthManager::onMicrosoftMinecraftAccessTokenReplyFinished(QNetworkReply *reply)
{
    if (m_isMicrosoftLoginCanceled) {
        reply->deleteLater();
        return;
    }

    const QByteArray responseData = reply->readAll();
    const QJsonDocument doc = QJsonDocument::fromJson(responseData);
    const QJsonObject response = doc.object();
    const QNetworkReply::NetworkError networkError = reply->error();
    reply->deleteLater();

    if (doc.isObject() && (response.contains(QStringLiteral("error"))
                           || response.contains(QStringLiteral("errorMessage")))) {
        emit microsoftLoginFailed(tr("获取 Minecraft 令牌失败：%1")
                                      .arg(apiErrorText(response, tr("微软服务拒绝了登录"))));
        return;
    }
    if (networkError != QNetworkReply::NoError) {
        handleNetworkError(reply, [this]() { getMinecraftAccessToken(m_xstsToken, m_uhs); });
        return;
    }
    if (!doc.isObject() || !response.contains(QStringLiteral("access_token"))) {
        emit microsoftLoginFailed(tr("未获取到Minecraft访问令牌"));
        return;
    }

    m_minecraftAccessToken = response.value(QStringLiteral("access_token")).toString();
    validateMinecraftOwnership(m_minecraftAccessToken);
}

void AuthManager::onMicrosoftEntitlementsReplyFinished(QNetworkReply *reply)
{
    if (m_isMicrosoftLoginCanceled) {
        reply->deleteLater();
        return;
    }

    const QByteArray responseData = reply->readAll();
    const QJsonDocument doc = QJsonDocument::fromJson(responseData);
    const QJsonObject response = doc.object();
    const QNetworkReply::NetworkError networkError = reply->error();
    reply->deleteLater();

    if (networkError != QNetworkReply::NoError) {
        if (doc.isObject() && (response.contains(QStringLiteral("error"))
                               || response.contains(QStringLiteral("errorMessage")))) {
            emit microsoftLoginFailed(tr("核对 Minecraft 正版失败：%1")
                                          .arg(apiErrorText(response, tr("微软服务拒绝了请求"))));
        } else {
            handleNetworkError(reply, [this]() { validateMinecraftOwnership(m_minecraftAccessToken); });
        }
        return;
    }
    if (!doc.isObject() || !response.contains(QStringLiteral("items"))) {
        emit microsoftLoginFailed(tr("未获取到Minecraft所有权信息"));
        return;
    }

    bool hasMinecraft = false;
    const QJsonArray items = response.value(QStringLiteral("items")).toArray();
    for (const QJsonValue &item : items) {
        const QString name = item.toObject().value(QStringLiteral("name")).toString();
        if (name == QLatin1String("product_minecraft") || name == QLatin1String("game_minecraft")) {
            hasMinecraft = true;
            break;
        }
    }
    if (!hasMinecraft) {
        emit microsoftLoginFailed(tr("这个微软账号没有购买 Minecraft Java 版（或还没有创建角色），不能用于正版登录。"));
        return;
    }

    getMinecraftProfile(m_minecraftAccessToken);
}

void AuthManager::onMicrosoftMinecraftProfileReplyFinished(QNetworkReply *reply)
{
    if (m_isMicrosoftLoginCanceled) {
        reply->deleteLater();
        return;
    }

    const QByteArray responseData = reply->readAll();
    const QJsonDocument doc = QJsonDocument::fromJson(responseData);
    const QJsonObject response = doc.object();
    const QNetworkReply::NetworkError networkError = reply->error();
    const int httpStatus =
        reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    reply->deleteLater();

    if (httpStatus == 404 || networkError == QNetworkReply::ContentNotFoundError) {
        emit microsoftLoginFailed(tr("这个微软账号还没有 Minecraft Java 版角色：可能没有购买游戏，或还没在 minecraft.net 创建角色。"));
        return;
    }
    if (networkError != QNetworkReply::NoError) {
        if (doc.isObject() && (response.contains(QStringLiteral("error"))
                               || response.contains(QStringLiteral("errorMessage")))) {
            emit microsoftLoginFailed(tr("读取角色档案失败：%1")
                                          .arg(apiErrorText(response, tr("微软服务拒绝了请求"))));
        } else {
            handleNetworkError(reply, [this]() { getMinecraftProfile(m_minecraftAccessToken); });
        }
        return;
    }
    if (!doc.isObject() || !response.contains(QStringLiteral("name"))
        || !response.contains(QStringLiteral("id"))) {
        emit microsoftLoginFailed(tr("未获取到Minecraft个人资料"));
        return;
    }

    QString username = response.value(QStringLiteral("name")).toString();
    QString uuid = response.value(QStringLiteral("id")).toString();
    uuid.remove(QLatin1Char('-'));
    if (username.isEmpty() || uuid.isEmpty()) {
        emit microsoftLoginFailed(tr("未获取到Minecraft个人资料"));
        return;
    }

    m_loginProgress = 100;
    emit microsoftLoginProgressChanged(m_loginProgress);
    emit microsoftLoginSucceeded(username, m_minecraftAccessToken, m_refreshToken, uuid);
}

void AuthManager::handleNetworkError(QNetworkReply *reply, std::function<void()> retryCallback)
{
    QNetworkReply::NetworkError error = reply->error();
    QString errorMessage;

    switch (error) {
    case QNetworkReply::ConnectionRefusedError:
        errorMessage = tr("连接被拒绝，请检查网络连接或防火墙设置");
        break;
    case QNetworkReply::TimeoutError:
        errorMessage = tr("连接超时，请检查网络连接");
        break;
    case QNetworkReply::HostNotFoundError:
        errorMessage = tr("服务器未找到，请检查网络连接");
        break;
    case QNetworkReply::SslHandshakeFailedError:
        errorMessage = tr("SSL握手失败，请检查系统时间或网络环境");
        break;
    default:
        errorMessage = tr("网络错误：") + reply->errorString();
    }

    if (m_retryCount < m_maxRetries) {
        m_retryCount++;
        QTimer::singleShot(1000 * m_retryCount, this, [this, retryCallback]() {
            if (!m_isMicrosoftLoginCanceled)
                retryCallback();
        });
    } else {
        m_retryCount = 0;
        emit microsoftLoginFailed(errorMessage);
    }
}

QString AuthManager::generateRandomString(int length)
{
    const QString chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
    QString result;

    for (int i = 0; i < length; ++i) {
        int index = QRandomGenerator::global()->bounded(chars.length());
        result.append(chars.at(index));
    }

    return result;
}

QString AuthManager::generateCodeChallenge(const QString &codeVerifier)
{
    QByteArray verifierBytes = codeVerifier.toUtf8();
    QByteArray hash = QCryptographicHash::hash(verifierBytes, QCryptographicHash::Sha256);
    QString base64 = hash.toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals);
    return base64;
}

QString AuthManager::buildMicrosoftAuthUrl()
{
    // 旧的授权码流程（目前界面走设备码，不经过这里）；参数保持与 legacy Live 一致
    QUrl url(QString::fromLatin1(kMicrosoftAuthorizeUrl));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("client_id"), m_microsoftClientId);
    query.addQueryItem(QStringLiteral("response_type"), QStringLiteral("code"));
    query.addQueryItem(QStringLiteral("redirect_uri"), m_microsoftRedirectUri);
    query.addQueryItem(QStringLiteral("scope"), QString::fromLatin1(kMicrosoftScope));
    query.addQueryItem(QStringLiteral("state"), m_microsoftState);
    url.setQuery(query);
    return url.toString();
}
