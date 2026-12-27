/**
 * @file   StarlingMicrosoftLoginDialog.cpp
 * @brief  安卓端内置 Rust 版的微软正版设备码登录实现
 * @author BlockBox Team
 * @date   2026-12-26
 */
#include "StarlingMicrosoftLoginDialog.h"

#include <QApplication>
#include <QClipboard>
#include <QDesktopServices>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QLabel>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPushButton>
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>
#include <QVBoxLayout>

#include "utils/horizon/HorizonAndroidApp.h"

namespace {

// Starling's public Azure desktop client. It has no secret; the embedded engine's
// starling-account crate uses exactly these endpoints and this approval.
const char kClientId[] = "f2719b6f-5617-4631-b2d7-a21defa191fc";
const char kScope[] = "XboxLive.signin offline_access";
const char kDeviceCodeUrl[] =
    "https://login.microsoftonline.com/consumers/oauth2/v2.0/devicecode";
const char kTokenUrl[] = "https://login.microsoftonline.com/consumers/oauth2/v2.0/token";
const char kXboxUserUrl[] = "https://user.auth.xboxlive.com/user/authenticate";
const char kXstsUrl[] = "https://xsts.auth.xboxlive.com/xsts/authorize";
const char kMinecraftBase[] = "https://api.minecraftservices.com";
const char kUserAgent[] = "starling/0.9.3";

QNetworkRequest makeRequest(const QString &url, const QString &bearer = QString())
{
    QNetworkRequest request{QUrl(url)};
    request.setRawHeader("User-Agent", kUserAgent);
    request.setRawHeader("Accept", "application/json");
    request.setTransferTimeout(20000);
    if (!bearer.isEmpty())
        request.setRawHeader("Authorization", QByteArray("Bearer ") + bearer.toUtf8());
    return request;
}

QJsonObject parseObject(const QByteArray &data)
{
    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(data, &error);
    if (error.error != QJsonParseError::NoError || !document.isObject())
        return {};
    return document.object();
}

} // namespace

StarlingMicrosoftLoginDialog::StarlingMicrosoftLoginDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("登录微软正版账号"));
    setModal(true);
    setMinimumWidth(480);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(12);

    QLabel *title = new QLabel(tr("微软正版账号登录"), this);
    title->setObjectName("listTitle");
    layout->addWidget(title);

    QLabel *hint = new QLabel(
        tr("登录会直接走 Starling 引擎使用的微软个人账号授权，账号令牌只会用系统密钥库加密保存，"
           "不会写明文，也不会经过方块盒子服务器。"),
        this);
    hint->setObjectName("settingDesc");
    hint->setWordWrap(true);
    layout->addWidget(hint);

    QLabel *codeHint = new QLabel(tr("在浏览器里打开下面的页面，并输入这个代码："), this);
    codeHint->setObjectName("settingTitle");
    layout->addWidget(codeHint);

    m_codeLabel = new QLabel(tr("正在向微软申请验证码…"), this);
    m_codeLabel->setObjectName("listTitle");
    m_codeLabel->setAlignment(Qt::AlignCenter);
    m_codeLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_codeLabel->setStyleSheet(QStringLiteral("font-size:32px; letter-spacing:4px;"));
    layout->addWidget(m_codeLabel);

    m_uriLabel = new QLabel(this);
    m_uriLabel->setObjectName("settingDesc");
    m_uriLabel->setAlignment(Qt::AlignCenter);
    m_uriLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_uriLabel->setWordWrap(true);
    m_uriLabel->setText(tr("验证页面会在拿到代码后显示"));
    layout->addWidget(m_uriLabel);

    m_statusLabel = new QLabel(this);
    m_statusLabel->setObjectName("settingDesc");
    m_statusLabel->setWordWrap(true);
    layout->addWidget(m_statusLabel);

    QHBoxLayout *buttons = new QHBoxLayout();
    buttons->setSpacing(8);
    m_copyBtn = new QPushButton(tr("复制代码"), this);
    m_copyBtn->setObjectName("browseBtn");
    m_copyBtn->setEnabled(false);
    connect(m_copyBtn, &QPushButton::clicked, this, [this]() {
        if (!m_userCode.isEmpty())
            QApplication::clipboard()->setText(m_userCode);
        setStatus(tr("验证码已复制。"));
    });
    buttons->addWidget(m_copyBtn);

    m_openBtn = new QPushButton(tr("打开验证页面"), this);
    m_openBtn->setObjectName("browseBtn");
    m_openBtn->setEnabled(false);
    connect(m_openBtn, &QPushButton::clicked, this, [this]() {
        if (!m_verificationUri.isEmpty())
            QDesktopServices::openUrl(QUrl(m_verificationUri));
    });
    buttons->addWidget(m_openBtn);
    buttons->addStretch();

    m_cancelBtn = new QPushButton(tr("取消"), this);
    m_cancelBtn->setObjectName("cancelButton");
    connect(m_cancelBtn, &QPushButton::clicked, this, [this]() {
        m_finished = true;
        if (m_pollTimer)
            m_pollTimer->stop();
        reject();
    });
    buttons->addWidget(m_cancelBtn);
    layout->addLayout(buttons);

    m_network = new QNetworkAccessManager(this);
    m_pollTimer = new QTimer(this);
    m_pollTimer->setSingleShot(true);
    connect(m_pollTimer, &QTimer::timeout, this, &StarlingMicrosoftLoginDialog::pollToken);

    startDeviceCode();
}

StarlingMicrosoftLoginDialog::~StarlingMicrosoftLoginDialog()
{
    m_msAccessToken.clear();
    m_msRefreshToken.clear();
    m_minecraftToken.clear();
}

void StarlingMicrosoftLoginDialog::setStatus(const QString &message)
{
    if (m_statusLabel) {
        m_statusLabel->setText(message);
        m_statusLabel->setStyleSheet(QString());
    }
}

QNetworkReply *StarlingMicrosoftLoginDialog::postForm(const QString &url, const QByteArray &body)
{
    QNetworkRequest request = makeRequest(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader,
                      QStringLiteral("application/x-www-form-urlencoded"));
    return m_network->post(request, body);
}

QNetworkReply *StarlingMicrosoftLoginDialog::postJson(const QString &url, const QJsonObject &body,
                                                      const QString &bearer)
{
    QNetworkRequest request = makeRequest(url, bearer);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    return m_network->post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
}

QNetworkReply *StarlingMicrosoftLoginDialog::getJson(const QString &url, const QString &bearer)
{
    return m_network->get(makeRequest(url, bearer));
}

QJsonObject StarlingMicrosoftLoginDialog::readJsonReply(QNetworkReply *reply, int *httpStatus,
                                                        QString *error) const
{
    if (httpStatus)
        *httpStatus = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (reply->error() != QNetworkReply::NoError && *httpStatus == 0) {
        if (error)
            *error = reply->errorString();
        return {};
    }
    const QJsonObject object = parseObject(reply->readAll());
    if (object.isEmpty()) {
        if (error)
            *error = reply->error() == QNetworkReply::NoError
                         ? tr("服务器返回了无法识别的内容。")
                         : reply->errorString();
        return {};
    }
    return object;
}

QString StarlingMicrosoftLoginDialog::oauthErrorText(const QString &code)
{
    if (code == QStringLiteral("authorization_declined"))
        return tr("你在浏览器里拒绝了登录。");
    if (code == QStringLiteral("expired_token"))
        return tr("登录验证码已过期，请重新登录。");
    if (code == QStringLiteral("bad_verification_code"))
        return tr("登录验证码无效，请重新登录。");
    if (code == QStringLiteral("invalid_grant"))
        return tr("微软登录已失效，请重新登录。");
    if (code == QStringLiteral("invalid_client") || code == QStringLiteral("unauthorized_client"))
        return tr("微软拒绝了内置的 Starling 应用注册。");
    return code.isEmpty() ? tr("微软登录失败。")
                          : tr("微软登录失败（%1）。").arg(code);
}

void StarlingMicrosoftLoginDialog::startDeviceCode()
{
    QUrlQuery form;
    form.addQueryItem(QStringLiteral("client_id"), QString::fromLatin1(kClientId));
    form.addQueryItem(QStringLiteral("scope"), QString::fromLatin1(kScope));
    QNetworkReply *reply =
        postForm(QString::fromLatin1(kDeviceCodeUrl),
                 form.toString(QUrl::FullyEncoded).toUtf8());
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        handleDeviceCode(reply);
        reply->deleteLater();
    });
    setStatus(tr("正在向微软申请验证码…"));
}

void StarlingMicrosoftLoginDialog::handleDeviceCode(QNetworkReply *reply)
{
    int status = 0;
    QString error;
    const QJsonObject object = readJsonReply(reply, &status, &error);
    if (object.isEmpty()) {
        fail(tr("无法连接微软登录服务：%1").arg(error));
        return;
    }
    if (status != 200) {
        fail(oauthErrorText(object.value(QStringLiteral("error")).toString()));
        return;
    }
    m_userCode = object.value(QStringLiteral("user_code")).toString();
    m_deviceCode = object.value(QStringLiteral("device_code")).toString();
    m_verificationUri = object.value(QStringLiteral("verification_uri"))
                            .toString(QStringLiteral("https://www.microsoft.com/link"));
    m_intervalSeconds = qMax(1, object.value(QStringLiteral("interval")).toInt(5));
    const int expiresIn = object.value(QStringLiteral("expires_in")).toInt(900);
    m_deadline = QDateTime::currentDateTime().addSecs(expiresIn);
    if (m_userCode.isEmpty() || m_deviceCode.isEmpty()) {
        fail(tr("微软没有返回可用的登录验证码。"));
        return;
    }

    if (m_codeLabel)
        m_codeLabel->setText(m_userCode);
    if (m_uriLabel)
        m_uriLabel->setText(tr("验证页面：%1").arg(m_verificationUri));
    if (m_copyBtn)
        m_copyBtn->setEnabled(true);
    if (m_openBtn)
        m_openBtn->setEnabled(true);
    setStatus(tr("等待浏览器完成登录…"));
    QDesktopServices::openUrl(QUrl(m_verificationUri));
    m_pollTimer->start(m_intervalSeconds * 1000);
}

void StarlingMicrosoftLoginDialog::pollToken()
{
    if (m_finished || m_pollInFlight || m_deviceCode.isEmpty())
        return;
    if (QDateTime::currentDateTime() > m_deadline) {
        fail(tr("登录验证码已过期，请重新登录。"));
        return;
    }

    QUrlQuery form;
    form.addQueryItem(QStringLiteral("grant_type"),
                      QStringLiteral("urn:ietf:params:oauth:grant-type:device_code"));
    form.addQueryItem(QStringLiteral("client_id"), QString::fromLatin1(kClientId));
    form.addQueryItem(QStringLiteral("device_code"), m_deviceCode);
    m_pollInFlight = true;
    QNetworkReply *reply =
        postForm(QString::fromLatin1(kTokenUrl),
                 form.toString(QUrl::FullyEncoded).toUtf8());
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        handlePollReply(reply);
        reply->deleteLater();
    });
}

void StarlingMicrosoftLoginDialog::handlePollReply(QNetworkReply *reply)
{
    m_pollInFlight = false;
    if (m_finished)
        return;
    int status = 0;
    QString error;
    const QJsonObject object = readJsonReply(reply, &status, &error);
    if (object.isEmpty()) {
        // A phone may cut the network while the browser is open: retry at the next interval.
        setStatus(tr("等待登录中（网络暂时不可用，稍后重试）…"));
        m_pollTimer->start(m_intervalSeconds * 1000);
        return;
    }

    const QString code = object.value(QStringLiteral("error")).toString();
    if (code == QStringLiteral("authorization_pending")) {
        setStatus(tr("仍在等待浏览器完成登录…"));
        m_pollTimer->start(m_intervalSeconds * 1000);
        return;
    }
    if (code == QStringLiteral("slow_down")) {
        m_intervalSeconds += 5;
        m_pollTimer->start(m_intervalSeconds * 1000);
        return;
    }
    if (!code.isEmpty()) {
        fail(oauthErrorText(code));
        return;
    }
    if (status != 200) {
        fail(tr("微软登录失败。"));
        return;
    }

    m_msAccessToken = object.value(QStringLiteral("access_token")).toString();
    m_msRefreshToken = object.value(QStringLiteral("refresh_token")).toString();
    if (m_msAccessToken.isEmpty() || m_msRefreshToken.isEmpty()) {
        fail(tr("微软没有返回完整的登录令牌。"));
        return;
    }
    m_pollTimer->stop();
    setStatus(tr("登录成功，正在登录 Xbox Live…"));
    startXbox();
}

void StarlingMicrosoftLoginDialog::startXbox()
{
    QJsonObject properties;
    properties.insert(QStringLiteral("AuthMethod"), QStringLiteral("RPS"));
    properties.insert(QStringLiteral("SiteName"), QStringLiteral("user.auth.xboxlive.com"));
    properties.insert(QStringLiteral("RpsTicket"),
                      QStringLiteral("d=") + m_msAccessToken);
    QJsonObject body;
    body.insert(QStringLiteral("Properties"), properties);
    body.insert(QStringLiteral("RelyingParty"), QStringLiteral("http://auth.xboxlive.com"));
    body.insert(QStringLiteral("TokenType"), QStringLiteral("JWT"));
    QNetworkReply *reply = postJson(QString::fromLatin1(kXboxUserUrl), body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        handleXbox(reply);
        reply->deleteLater();
    });
}

void StarlingMicrosoftLoginDialog::handleXbox(QNetworkReply *reply)
{
    int status = 0;
    QString error;
    const QJsonObject object = readJsonReply(reply, &status, &error);
    const QString token = object.value(QStringLiteral("Token")).toString();
    if (status != 200 || token.isEmpty()) {
        fail(tr("Xbox Live 拒绝了登录。"));
        return;
    }
    m_xblToken = token;
    m_msAccessToken.clear();
    setStatus(tr("正在验证 Xbox 安全令牌…"));
    startXsts();
}

void StarlingMicrosoftLoginDialog::startXsts()
{
    QJsonArray tokens;
    tokens.append(m_xblToken);
    QJsonObject properties;
    properties.insert(QStringLiteral("SandboxId"), QStringLiteral("RETAIL"));
    properties.insert(QStringLiteral("UserTokens"), tokens);
    QJsonObject body;
    body.insert(QStringLiteral("Properties"), properties);
    body.insert(QStringLiteral("RelyingParty"),
                QStringLiteral("rp://api.minecraftservices.com/"));
    body.insert(QStringLiteral("TokenType"), QStringLiteral("JWT"));
    QNetworkReply *reply = postJson(QString::fromLatin1(kXstsUrl), body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        handleXsts(reply);
        reply->deleteLater();
    });
}

void StarlingMicrosoftLoginDialog::handleXsts(QNetworkReply *reply)
{
    int status = 0;
    QString error;
    const QJsonObject object = readJsonReply(reply, &status, &error);
    if (object.contains(QStringLiteral("XErr"))) {
        const qint64 code = static_cast<qint64>(object.value(QStringLiteral("XErr")).toDouble());
        QString message;
        switch (code) {
        case 2148916233:
            message = tr("这个微软账号还没有 Xbox 资料，请先到 xbox.com 登录一次创建资料。");
            break;
        case 2148916235:
            message = tr("当前地区无法使用 Xbox Live。");
            break;
        case 2148916236:
        case 2148916237:
            message = tr("这个账号需要先在 xbox.com 完成成年人验证。");
            break;
        case 2148916238:
            message = tr("这是儿童账号，需要先由成年人将它加入微软家庭。");
            break;
        default:
            message = tr("Xbox Live 拒绝了登录（错误 %1）。").arg(code);
            break;
        }
        fail(message);
        return;
    }
    const QJsonArray xui = object.value(QStringLiteral("DisplayClaims"))
                               .toObject().value(QStringLiteral("xui")).toArray();
    const QJsonObject claim = xui.isEmpty() ? QJsonObject() : xui.first().toObject();
    m_xstsToken = object.value(QStringLiteral("Token")).toString();
    m_uhs = claim.value(QStringLiteral("uhs")).toString();
    m_xuid = claim.value(QStringLiteral("xid")).toString();
    if (status != 200 || m_xstsToken.isEmpty() || m_uhs.isEmpty()) {
        fail(tr("Xbox Live 拒绝了登录。"));
        return;
    }
    m_xblToken.clear();
    setStatus(tr("正在登录 Minecraft 服务…"));
    startMinecraftLogin();
}

void StarlingMicrosoftLoginDialog::startMinecraftLogin()
{
    QJsonObject body;
    body.insert(QStringLiteral("identityToken"),
                QStringLiteral("XBL3.0 x=%1;%2").arg(m_uhs, m_xstsToken));
    QNetworkReply *reply =
        postJson(QString::fromLatin1(kMinecraftBase)
                     + QStringLiteral("/authentication/login_with_xbox"),
                 body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        handleMinecraftLogin(reply);
        reply->deleteLater();
    });
}

void StarlingMicrosoftLoginDialog::handleMinecraftLogin(QNetworkReply *reply)
{
    int status = 0;
    QString error;
    const QJsonObject object = readJsonReply(reply, &status, &error);
    const QString token = object.value(QStringLiteral("access_token")).toString();
    if (status != 200 || token.isEmpty()) {
        if (status == 403)
            fail(tr("Minecraft 服务拒绝了这个应用，暂时不能登录。"));
        else if (status == 429)
            fail(tr("短时间内登录次数太多，请稍后再试。"));
        else
            fail(tr("Minecraft 服务拒绝了登录。"));
        return;
    }
    m_minecraftToken = token;
    m_minecraftExpiresAt =
        QDateTime::currentSecsSinceEpoch()
        + static_cast<qint64>(object.value(QStringLiteral("expires_in")).toDouble(86400));
    m_xstsToken.clear();
    m_uhs.clear();
    setStatus(tr("正在确认这个账号是否拥有 Minecraft…"));
    startEntitlements();
}

void StarlingMicrosoftLoginDialog::startEntitlements()
{
    QNetworkReply *reply =
        getJson(QString::fromLatin1(kMinecraftBase)
                    + QStringLiteral("/entitlements/mcstore"),
                m_minecraftToken);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        handleEntitlements(reply);
        reply->deleteLater();
    });
}

void StarlingMicrosoftLoginDialog::handleEntitlements(QNetworkReply *reply)
{
    int status = 0;
    QString error;
    const QJsonObject object = readJsonReply(reply, &status, &error);
    if (status != 200) {
        fail(tr("无法确认这个账号是否拥有 Minecraft。"));
        return;
    }
    bool owns = false;
    const QJsonArray items = object.value(QStringLiteral("items")).toArray();
    for (const QJsonValue &value : items) {
        const QString name = value.toObject().value(QStringLiteral("name")).toString();
        if (name == QStringLiteral("game_minecraft")
            || name == QStringLiteral("product_minecraft")) {
            owns = true;
            break;
        }
    }
    if (!owns) {
        fail(tr("这个微软账号没有购买 Minecraft: Java Edition。"));
        return;
    }
    setStatus(tr("正在读取 Minecraft 角色资料…"));
    startProfile();
}

void StarlingMicrosoftLoginDialog::startProfile()
{
    QNetworkReply *reply =
        getJson(QString::fromLatin1(kMinecraftBase) + QStringLiteral("/minecraft/profile"),
                m_minecraftToken);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        handleProfile(reply);
        reply->deleteLater();
    });
}

void StarlingMicrosoftLoginDialog::handleProfile(QNetworkReply *reply)
{
    int status = 0;
    QString error;
    const QJsonObject profile = readJsonReply(reply, &status, &error);
    if (status == 404) {
        fail(tr("这个账号还没有 Minecraft 角色资料，请先到 minecraft.net 创建。"));
        return;
    }
    if (status != 200) {
        fail(tr("读取 Minecraft 角色资料失败。"));
        return;
    }
    saveAccountAndFinish(profile);
}

void StarlingMicrosoftLoginDialog::saveAccountAndFinish(const QJsonObject &profile)
{
    QString uuid = profile.value(QStringLiteral("id")).toString();
    uuid.remove(QLatin1Char('-'));
    uuid = uuid.toLower();
    const QString name = profile.value(QStringLiteral("name")).toString();
    if (uuid.size() != 32 || name.isEmpty()) {
        fail(tr("Minecraft 返回的角色资料不完整。"));
        return;
    }

    QJsonObject account;
    account.insert(QStringLiteral("provider"), QStringLiteral("microsoft"));
    account.insert(QStringLiteral("uuid"), uuid);
    account.insert(QStringLiteral("name"), name);

    const QJsonArray skins = profile.value(QStringLiteral("skins")).toArray();
    for (const QJsonValue &value : skins) {
        const QJsonObject skin = value.toObject();
        if (skin.value(QStringLiteral("state")).toString() != QStringLiteral("ACTIVE"))
            continue;
        const QString url = skin.value(QStringLiteral("url")).toString();
        if (!url.isEmpty()) {
            QJsonArray pair;
            pair.append(url);
            pair.append(skin.value(QStringLiteral("variant")).toString(QStringLiteral("CLASSIC"))
                            .toLower());
            account.insert(QStringLiteral("skin"), pair);
        }
        break;
    }
    const QJsonArray capes = profile.value(QStringLiteral("capes")).toArray();
    for (const QJsonValue &value : capes) {
        const QJsonObject cape = value.toObject();
        if (cape.value(QStringLiteral("state")).toString() != QStringLiteral("ACTIVE"))
            continue;
        const QString url = cape.value(QStringLiteral("url")).toString();
        if (!url.isEmpty())
            account.insert(QStringLiteral("cape"), url);
        break;
    }

    QJsonObject secrets;
    secrets.insert(QStringLiteral("provider"), QStringLiteral("microsoft"));
    secrets.insert(QStringLiteral("refresh_token"), m_msRefreshToken);
    secrets.insert(QStringLiteral("minecraft_token"), m_minecraftToken);
    secrets.insert(QStringLiteral("minecraft_expires_at"),
                   QJsonValue(static_cast<qint64>(m_minecraftExpiresAt)));
    if (!m_xuid.isEmpty())
        secrets.insert(QStringLiteral("xuid"), m_xuid);

    QString error;
    if (!HorizonAndroidApp::saveStarlingAccount(account, secrets, &error)) {
        fail(error);
        return;
    }

    m_msRefreshToken.clear();
    m_minecraftToken.clear();
    m_xuid.clear();
    m_finished = true;
    if (m_pollTimer)
        m_pollTimer->stop();
    if (m_copyBtn)
        m_copyBtn->setEnabled(false);
    if (m_openBtn)
        m_openBtn->setEnabled(false);
    setStatus(tr("登录成功，账号已保存。"));
    accept();
}

void StarlingMicrosoftLoginDialog::fail(const QString &message)
{
    if (m_finished)
        return;
    m_finished = true;
    if (m_pollTimer)
        m_pollTimer->stop();
    if (m_statusLabel) {
        m_statusLabel->setText(message);
        m_statusLabel->setStyleSheet(QStringLiteral("color:#DC2626;"));
    }
    if (m_cancelBtn)
        m_cancelBtn->setText(tr("关闭"));
    if (m_copyBtn)
        m_copyBtn->setEnabled(false);
    if (m_openBtn)
        m_openBtn->setEnabled(false);
}
