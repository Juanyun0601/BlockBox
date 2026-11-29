/**
 * @file   ShimuAuth.cpp
 * @brief  拾木空间账号绑定实现（OAuth 2.0 授权码 + PKCE）
 * @author BlockBox Team
 * @date   2026-11-27
 */

#include "ShimuAuth.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDesktopServices>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPointer>
#include <QRandomGenerator>
#include <QUrl>
#include <QUrlQuery>

#include "utils/SettingsManager.h"

namespace {

/** 客户端回调地址：与接入申请里登记的一致，改动后要重新报备 */
const QString kRedirectUri = QStringLiteral("blockbox://oauth/callback");

/** 授权页入口（拾木空间网页端路由） */
const QString kAuthorizeUrl = QStringLiteral("https://www.mcimg.com/oauth/authorize");

/** 接口前缀：网页端所有请求都挂在 /shimu 下，桌面端直接用同一个地址 */
const QString kApiBaseUrl = QStringLiteral("https://www.mcimg.com/shimu/api");

/** 兜底能力：服务端没告诉我们批了什么时按最小集合请求（就是读公开资料） */
const QString kFallbackScope = QStringLiteral("user:info");

const QString kClientIdKey = QStringLiteral("shimu/oauth_client_id");

/**
 * 内置的应用编号（拾木空间审核下发的那个）
 *
 * 公共客户端的 client_id 本来就可以公开，直接编进程序省掉一次手动填写；
 * 设置项里填了别的值优先用设置项（换应用 / 换环境时不用改代码）。
 */
const QString kBuiltinClientId = QStringLiteral("dev96745_be0deead");
const QString kAccessTokenKey = QStringLiteral("shimu/access_token");
const QString kRefreshTokenKey = QStringLiteral("shimu/refresh_token");
const QString kExpireAtKey = QStringLiteral("shimu/token_expire_at");
const QString kProfileKey = QStringLiteral("shimu/profile_json");
/** 上次登录时服务端批复的能力，用来决定付费内容能不能下（重启后仍然要知道） */
const QString kGrantedScopeKey = QStringLiteral("shimu/granted_scope");
/** 进行中的授权：浏览器回调落到一个刚启动的新进程时，靠它接着换令牌 */
const QString kVerifierKey = QStringLiteral("shimu/pkce_verifier");
const QString kStateKey = QStringLiteral("shimu/pkce_state");

/** 随机串：PKCE 的 code_verifier 与 state 都要 URL 安全且足够随机 */
QString randomUrlSafeToken(int bytes)
{
    QByteArray buffer(bytes, Qt::Uninitialized);
    QRandomGenerator *rng = QRandomGenerator::system();
    for (int i = 0; i < bytes; ++i)
        buffer[i] = static_cast<char>(rng->bounded(256));
    return QString::fromLatin1(buffer.toBase64(QByteArray::Base64UrlEncoding
                                               | QByteArray::OmitTrailingEquals));
}

/** PKCE：code_challenge = base64url(sha256(code_verifier)) */
QString codeChallengeFor(const QString &verifier)
{
    const QByteArray digest =
        QCryptographicHash::hash(verifier.toLatin1(), QCryptographicHash::Sha256);
    return QString::fromLatin1(digest.toBase64(QByteArray::Base64UrlEncoding
                                               | QByteArray::OmitTrailingEquals));
}

/** 服务端把业务结果裹在 code / data 里，这里统一剥一层并取出错误文案 */
QString errorMessageFrom(const QJsonObject &root, const QString &fallback)
{
    const int code = root.value(QStringLiteral("code")).toInt(200);
    if (code != 200)
    {
        const QString message = root.value(QStringLiteral("msg")).toString().trimmed();
        return message.isEmpty() ? fallback : message;
    }
    return QString();
}

QJsonObject payloadFrom(const QJsonObject &root)
{
    const QJsonValue data = root.value(QStringLiteral("data"));
    if (data.isObject())
        return data.toObject();
    return root;
}

QString firstNonEmpty(const QJsonObject &obj, const QStringList &keys)
{
    for (const QString &key : keys)
    {
        const QString value = obj.value(key).toString().trimmed();
        if (!value.isEmpty())
            return value;
    }
    return QString();
}

} // namespace

ShimuAuth *ShimuAuth::instance()
{
    static ShimuAuth s_instance;
    return &s_instance;
}

ShimuAuth::ShimuAuth(QObject *parent)
    : QObject(parent)
    , m_net(new QNetworkAccessManager(this))
{
    SettingsManager *settings = SettingsManager::instance();
    m_clientId = settings->getProperty(kClientIdKey).toString().trimmed();
    if (m_clientId.isEmpty())
        m_clientId = kBuiltinClientId;
    m_accessToken = settings->getProperty(kAccessTokenKey).toString();
    m_refreshToken = settings->getProperty(kRefreshTokenKey).toString();
    m_expireAtMs = settings->getProperty(kExpireAtKey).toLongLong();
    // 上次点过绑定、浏览器还没回来的：把 PKCE 校验串接上（跨进程回调要用）
    m_codeVerifier = settings->getProperty(kVerifierKey).toString();
    m_state = settings->getProperty(kStateKey).toString();
    m_grantedScope = settings->getProperty(kGrantedScopeKey).toString().trimmed();
    loadCachedProfile();
}

bool ShimuAuth::hasClientId() const
{
    return !m_clientId.isEmpty();
}

QString ShimuAuth::clientId() const
{
    return m_clientId;
}

void ShimuAuth::setClientId(const QString &clientId)
{
    m_clientId = clientId.trimmed();
    SettingsManager::instance()->setProperty(kClientIdKey, m_clientId);
}

bool ShimuAuth::isLoggedIn() const
{
    return !m_accessToken.isEmpty();
}

QString ShimuAuth::accessToken() const
{
    return m_accessToken;
}

QString ShimuAuth::nickname() const
{
    return firstNonEmpty(m_profile, {QStringLiteral("nickname"), QStringLiteral("name"),
                                     QStringLiteral("userName")});
}

QString ShimuAuth::avatarUrl() const
{
    return firstNonEmpty(m_profile, {QStringLiteral("avatar"), QStringLiteral("avatarUrl")});
}

int ShimuAuth::userId() const
{
    const QJsonValue value = m_profile.value(QStringLiteral("userId"));
    if (value.isDouble())
        return value.toInt();
    return m_profile.value(QStringLiteral("userId")).toString().toInt();
}

QJsonObject ShimuAuth::profile() const
{
    return m_profile;
}

QString ShimuAuth::redirectUri()
{
    return kRedirectUri;
}

QString ShimuAuth::authorizeUrl()
{
    return kAuthorizeUrl;
}

QString ShimuAuth::apiBaseUrl()
{
    return kApiBaseUrl;
}

bool ShimuAuth::startLogin(QString *error)
{
    if (!hasClientId())
    {
        if (error)
            *error = tr("还没有拿到拾木空间的应用编号（client_id），接入申请通过后填一次即可。");
        return false;
    }

    m_codeVerifier = randomUrlSafeToken(32);
    m_state = randomUrlSafeToken(16);

    // 存一份到设置里：浏览器回调常常落到一个新进程，内存里的这份会丢
    SettingsManager *settings = SettingsManager::instance();
    settings->setProperty(kVerifierKey, m_codeVerifier);
    settings->setProperty(kStateKey, m_state);

    m_busy = true;
    fetchAuthorizeInfoThenOpen();
    return true;
}

void ShimuAuth::fetchAuthorizeInfoThenOpen()
{
    refreshGrantedScope([this](bool) {
        // 用户可能在等这个请求回来的路上已经点了取消
        if (m_busy)
            openAuthorizePage();
    });
}

void ShimuAuth::refreshGrantedScope(const std::function<void(bool)> &done)
{
    // client_id 是公开的，这个接口不用登录：拿它是为了知道「这个应用到底批了哪些能力」，
    // 授权时按批下来的 scope 请求，多请求会被拒、少请求拿不到要用的权限
    QUrl url(apiBaseUrl() + QStringLiteral("/oauth/authorize/info"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("client_id"), m_clientId);
    url.setQuery(query);

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("BlockBoxLauncher"));
    request.setTransferTimeout(15000);

    QNetworkReply *reply = m_net->get(request);
    QPointer<ShimuAuth> guard(this);
    connect(reply, &QNetworkReply::finished, this, [this, reply, guard, done]() {
        reply->deleteLater();
        if (!guard)
            return;

        const QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();
        const QString scope = root.value(QStringLiteral("scope")).toString().trimmed();
        // 问不到就保留原来的记录：别把已批的能力信息冲掉
        if (!scope.isEmpty() && scope != m_grantedScope)
        {
            m_grantedScope = scope;
            SettingsManager::instance()->setProperty(kGrantedScopeKey, m_grantedScope);
            // 能力有变化：让监听方按新状态刷新（列表 / 提示文案）
            emit profileChanged();
        }
        if (done)
            done(!scope.isEmpty());
    });
}

void ShimuAuth::openAuthorizePage()
{
    // 用户可能在等这个请求回来的路上已经点了取消
    if (!m_busy)
        return;

    QUrl url(authorizeUrl());
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("client_id"), m_clientId);
    query.addQueryItem(QStringLiteral("redirect_uri"), redirectUri());
    query.addQueryItem(QStringLiteral("scope"), m_grantedScope);
    query.addQueryItem(QStringLiteral("state"), m_state);
    query.addQueryItem(QStringLiteral("code_challenge"), codeChallengeFor(m_codeVerifier));
    query.addQueryItem(QStringLiteral("code_challenge_method"), QStringLiteral("S256"));
    url.setQuery(query);

    if (!QDesktopServices::openUrl(url))
    {
        m_busy = false;
        emit loginFailed(tr("打不开系统浏览器，请手动复制授权链接到浏览器打开。"));
        return;
    }
    emit loginStarted();
}

QString ShimuAuth::grantedScope() const
{
    return m_grantedScope;
}

bool ShimuAuth::canDownloadLockedFiles() const
{
    if (m_grantedScope.isEmpty())
        return false;
    const QStringList items = m_grantedScope.split(QLatin1Char(','), Qt::SkipEmptyParts);
    return items.contains(QStringLiteral("file:download"));
}

void ShimuAuth::cancelLogin()
{
    m_busy = false;
    m_codeVerifier.clear();
    m_state.clear();
    SettingsManager *settings = SettingsManager::instance();
    settings->setProperty(kVerifierKey, QString());
    settings->setProperty(kStateKey, QString());
}

bool ShimuAuth::handleCallback(const QString &url, QString *error)
{
    const QUrl callback(url);
    const QUrlQuery query(callback);

    // 用户点了「拒绝」：服务端会带 error 回来
    const QString denied = query.queryItemValue(QStringLiteral("error"));
    if (!denied.isEmpty())
    {
        cancelLogin();
        const QString message = denied == QLatin1String("access_denied")
                                    ? tr("你拒绝了对拾木空间账号的授权")
                                    : tr("拾木空间返回了错误：%1").arg(denied);
        emit loginFailed(message);
        if (error)
            *error = message;
        return false;
    }

    const QString code = query.queryItemValue(QStringLiteral("code")).trimmed();
    if (code.isEmpty())
    {
        const QString message = tr("回调里没有授权码，绑定没有完成。");
        emit loginFailed(message);
        if (error)
            *error = message;
        return false;
    }

    // state 对不上说明这条回调不是本次发起的（或已过期），不拿它换令牌
    const QString state = query.queryItemValue(QStringLiteral("state")).trimmed();
    if (!m_state.isEmpty() && state != m_state)
    {
        const QString message = tr("这次授权不是当前会话发起的，请重新点一次绑定。");
        cancelLogin();
        emit loginFailed(message);
        if (error)
            *error = message;
        return false;
    }

    if (!hasClientId())
    {
        const QString message = tr("还没有填 client_id，无法换取令牌。");
        emit loginFailed(message);
        if (error)
            *error = message;
        return false;
    }

    exchangeCode(code);
    return true;
}

void ShimuAuth::exchangeCode(const QString &code)
{
    QUrlQuery form;
    form.addQueryItem(QStringLiteral("grant_type"), QStringLiteral("authorization_code"));
    form.addQueryItem(QStringLiteral("code"), code);
    form.addQueryItem(QStringLiteral("client_id"), m_clientId);
    form.addQueryItem(QStringLiteral("redirect_uri"), redirectUri());
    form.addQueryItem(QStringLiteral("code_verifier"), m_codeVerifier);

    QNetworkRequest request(QUrl(apiBaseUrl() + QStringLiteral("/oauth/token")));
    request.setHeader(QNetworkRequest::ContentTypeHeader,
                      QStringLiteral("application/x-www-form-urlencoded"));
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("BlockBoxLauncher"));
    request.setTransferTimeout(30000);

    QNetworkReply *reply = m_net->post(request, form.toString(QUrl::FullyEncoded).toUtf8());
    QPointer<ShimuAuth> guard(this);
    connect(reply, &QNetworkReply::finished, this, [this, reply, guard]() {
        reply->deleteLater();
        if (!guard)
            return;

        m_busy = false;
        m_codeVerifier.clear();
        m_state.clear();
        SettingsManager *settings = SettingsManager::instance();
        settings->setProperty(kVerifierKey, QString());
        settings->setProperty(kStateKey, QString());

        const QByteArray raw = reply->readAll();
        const QJsonObject root = QJsonDocument::fromJson(raw).object();
        if (reply->error() != QNetworkReply::NoError && root.isEmpty())
        {
            emit loginFailed(tr("换取登录令牌失败：%1").arg(reply->errorString()));
            return;
        }

        const QString error = errorMessageFrom(root, tr("拾木空间没有返回登录令牌"));
        if (!error.isEmpty())
        {
            emit loginFailed(error);
            return;
        }

        const QJsonObject payload = payloadFrom(root);
        applyTokenPayload(payload);
        if (m_accessToken.isEmpty())
        {
            emit loginFailed(tr("令牌响应里没有 access_token，请稍后重试。"));
            return;
        }

        emit loginSucceeded();
        fetchProfile();
    });
}

void ShimuAuth::refreshAccessToken(const std::function<void(bool)> &done)
{
    if (m_refreshToken.isEmpty() || m_clientId.isEmpty())
    {
        if (done)
            done(false);
        return;
    }

    QUrlQuery form;
    form.addQueryItem(QStringLiteral("grant_type"), QStringLiteral("refresh_token"));
    form.addQueryItem(QStringLiteral("refresh_token"), m_refreshToken);
    form.addQueryItem(QStringLiteral("client_id"), m_clientId);

    QNetworkRequest request(QUrl(apiBaseUrl() + QStringLiteral("/oauth/token")));
    request.setHeader(QNetworkRequest::ContentTypeHeader,
                      QStringLiteral("application/x-www-form-urlencoded"));
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("BlockBoxLauncher"));
    request.setTransferTimeout(30000);

    QNetworkReply *reply = m_net->post(request, form.toString(QUrl::FullyEncoded).toUtf8());
    QPointer<ShimuAuth> guard(this);
    connect(reply, &QNetworkReply::finished, this, [this, reply, guard, done]() {
        reply->deleteLater();
        if (!guard)
            return;
        const QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();
        const bool ok = !root.isEmpty() && errorMessageFrom(root, QString()).isEmpty();
        if (ok)
            applyTokenPayload(payloadFrom(root));
        if (done)
            done(ok);
    });
}

void ShimuAuth::applyTokenPayload(const QJsonObject &payload)
{
    SettingsManager *settings = SettingsManager::instance();

    const QString accessToken =
        firstNonEmpty(payload, {QStringLiteral("access_token"), QStringLiteral("accessToken"),
                                QStringLiteral("token")});
    const QString refreshToken =
        firstNonEmpty(payload, {QStringLiteral("refresh_token"), QStringLiteral("refreshToken")});
    const qint64 expiresIn = payload.value(QStringLiteral("expires_in")).toVariant().toLongLong();

    if (!accessToken.isEmpty())
    {
        m_accessToken = accessToken;
        settings->setProperty(kAccessTokenKey, m_accessToken);
    }
    if (!refreshToken.isEmpty())
    {
        m_refreshToken = refreshToken;
        settings->setProperty(kRefreshTokenKey, m_refreshToken);
    }
    if (expiresIn > 0)
    {
        m_expireAtMs = QDateTime::currentMSecsSinceEpoch() + expiresIn * 1000;
        settings->setProperty(kExpireAtKey, m_expireAtMs);
    }
}

void ShimuAuth::fetchProfile()
{
    if (m_accessToken.isEmpty())
        return;

    // 令牌过期就先续期，续不上再让用户重新绑定
    const bool expired = m_expireAtMs > 0
                         && QDateTime::currentMSecsSinceEpoch() > m_expireAtMs - 60000;
    if (expired)
    {
        refreshAccessToken([this](bool ok) {
            if (ok)
                fetchProfile();
            else
                emit loginFailed(tr("拾木空间登录已过期，请重新绑定账号。"));
        });
        return;
    }

    QNetworkRequest request(QUrl(apiBaseUrl() + QStringLiteral("/oauth/userinfo")));
    request.setRawHeader("Authorization", "Bearer " + m_accessToken.toUtf8());
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("BlockBoxLauncher"));
    request.setTransferTimeout(20000);

    QNetworkReply *reply = m_net->get(request);
    QPointer<ShimuAuth> guard(this);
    connect(reply, &QNetworkReply::finished, this, [this, reply, guard]() {
        reply->deleteLater();
        if (!guard)
            return;

        const QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();
        if (root.isEmpty())
            return;

        const QString error = errorMessageFrom(root, QString());
        if (!error.isEmpty())
        {
            // 令牌被服务端判失效：清掉本地令牌，界面回到未绑定
            if (root.value(QStringLiteral("code")).toInt() == 401)
            {
                clearTokens();
                emit profileChanged();
            }
            return;
        }

        m_profile = payloadFrom(root);
        saveCachedProfile();
        emit profileChanged();
    });
}

void ShimuAuth::ensureFreshToken(const std::function<void(bool)> &done)
{
    if (!isLoggedIn())
    {
        if (done)
            done(false);
        return;
    }

    // 令牌快过期就先续期；续不上让调用方按未登录处理
    const bool expired = m_expireAtMs > 0
                         && QDateTime::currentMSecsSinceEpoch() > m_expireAtMs - 60000;
    if (!expired)
    {
        if (done)
            done(true);
        return;
    }
    refreshAccessToken(done);
}

void ShimuAuth::logout()
{
    if (!m_accessToken.isEmpty())
    {
        // 撤销失败不影响本地解绑：令牌本来就要清掉
        QNetworkRequest request(QUrl(apiBaseUrl() + QStringLiteral("/oauth/revoke")));
        request.setHeader(QNetworkRequest::ContentTypeHeader,
                          QStringLiteral("application/x-www-form-urlencoded"));
        request.setTransferTimeout(10000);
        QUrlQuery form;
        form.addQueryItem(QStringLiteral("token"), m_accessToken);
        form.addQueryItem(QStringLiteral("client_id"), m_clientId);
        QNetworkReply *reply = m_net->post(request, form.toString(QUrl::FullyEncoded).toUtf8());
        connect(reply, &QNetworkReply::finished, reply, &QNetworkReply::deleteLater);
    }

    clearTokens();
    emit profileChanged();
}

void ShimuAuth::clearTokens()
{
    m_accessToken.clear();
    m_refreshToken.clear();
    m_expireAtMs = 0;
    m_profile = QJsonObject();
    m_busy = false;
    m_codeVerifier.clear();
    m_state.clear();

    SettingsManager *settings = SettingsManager::instance();
    settings->setProperty(kAccessTokenKey, QString());
    settings->setProperty(kRefreshTokenKey, QString());
    settings->setProperty(kExpireAtKey, QVariant());
    settings->setProperty(kProfileKey, QString());
    settings->setProperty(kGrantedScopeKey, QString());
}

void ShimuAuth::loadCachedProfile()
{
    if (m_accessToken.isEmpty())
        return;
    const QByteArray raw = SettingsManager::instance()->getProperty(kProfileKey).toString().toUtf8();
    if (raw.isEmpty())
        return;
    m_profile = QJsonDocument::fromJson(raw).object();
}

void ShimuAuth::saveCachedProfile()
{
    const QByteArray raw = QJsonDocument(m_profile).toJson(QJsonDocument::Compact);
    SettingsManager::instance()->setProperty(kProfileKey, QString::fromUtf8(raw));
}
