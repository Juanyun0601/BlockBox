/**
 * @file   ShimuAuth.h
 * @brief  拾木空间（mcimg.com）账号绑定 —— OAuth 2.0 授权码 + PKCE
 * @author BlockBox Team
 * @date   2026-11-27
 *
 * 拾木空间的第三方登录走标准授权码流程，启动器是分发的桌面程序，放不住 client_secret，
 * 所以按「公共客户端 + PKCE（S256）」接入：
 *
 *   1. 生成 code_verifier / code_challenge 与 state，打开系统浏览器到授权页；
 *   2. 用户同意后浏览器跳回 blockbox://oauth/callback?code=…&state=…；
 *   3. 回调由单实例 IPC 转交给本进程，拿 code + code_verifier 换令牌；
 *   4. 令牌只存本机，退出绑定就清掉。
 *
 * client_id 要等拾木空间审核通过才下发；还没填的时候 hasClientId() 为 false，
 * 界面只提示「审核中」，浏览和下载免费投影不受影响。
 */
#pragma once

#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QStringList>
#include <functional>

class QNetworkAccessManager;

class ShimuAuth : public QObject
{
    Q_OBJECT

public:
    static ShimuAuth *instance();

    /** 是否已经填入应用 client_id（审核通过后由维护者填一次，或写进设置项 shimu/client_id） */
    bool hasClientId() const;
    QString clientId() const;
    /** 保存 client_id（公共客户端没有密钥，这个值可以公开） */
    void setClientId(const QString &clientId);

    /** 是否已绑定账号（手上有可用的访问令牌） */
    bool isLoggedIn() const;
    QString accessToken() const;
    /** 拾木空间昵称（没绑定 / 没取到资料时为空） */
    QString nickname() const;
    QString avatarUrl() const;
    int userId() const;
    QJsonObject profile() const;

    /** 授权页实际批下来的能力（登录前问一次 authorize/info 拿到的 scope） */
    QString grantedScope() const;
    /** 是否拿到了「下载内容文件」能力：没有的话只能下载免费投影 */
    bool canDownloadLockedFiles() const;

    /** 用刷新令牌换一个新的访问令牌（下载等请求遇到令牌失效时用） */
    void refreshAccessToken(const std::function<void(bool)> &done);

    /** 发起绑定：生成 PKCE + state 并用系统浏览器打开授权页 */
    bool startLogin(QString *error = nullptr);
    /** 处理 blockbox://oauth/callback?code=…&state=…；成功返回 true，令牌异步换取 */
    bool handleCallback(const QString &url, QString *error = nullptr);
    /** 取消进行中的绑定（用户关掉浏览器 / 点了取消） */
    void cancelLogin();
    /** 解除绑定：清掉本机令牌与资料 */
    void logout();
    /** 刷新账号资料（已绑定时启动 / 进页面时调用） */
    void fetchProfile();

    /**
     * @brief 确保手上有还没过期的访问令牌，再回调 done
     *
     * 快过期（不足一分钟）就先续期；没绑定或续不上回调 false。
     * 下载锁定内容这类要带令牌的请求，发出去之前先过一遍这里。
     */
    void ensureFreshToken(const std::function<void(bool)> &done);

    /**
     * @brief 重新问一次服务端这个应用批了哪些能力（不打开授权页）
     *
     * 拾木空间新批下来能力（如「下载内容文件」）后，已绑定的用户进页面时
     * 调一次就能看到最新状态，不用重新绑定。
     */
    void refreshGrantedScope(const std::function<void(bool)> &done = nullptr);

signals:
    void loginStarted();
    void loginSucceeded();
    void loginFailed(const QString &message);
    void profileChanged();

private:
    explicit ShimuAuth(QObject *parent = nullptr);

    static QString redirectUri();
    static QString authorizeUrl();
    static QString apiBaseUrl();

    /** 先问服务端这个应用批了哪些能力，再按批下来的 scope 打开授权页 */
    void fetchAuthorizeInfoThenOpen();
    void openAuthorizePage();
    void exchangeCode(const QString &code);
    void applyTokenPayload(const QJsonObject &payload);
    void clearTokens();
    void loadCachedProfile();
    void saveCachedProfile();

    QNetworkAccessManager *m_net = nullptr;
    QString m_clientId;
    QString m_accessToken;
    QString m_refreshToken;
    qint64 m_expireAtMs = 0;
    QString m_codeVerifier;
    QString m_state;
    QJsonObject m_profile;
    QString m_grantedScope;   // 应用实际获批的能力，登录时从 authorize/info 读回
    bool m_busy = false;
};
