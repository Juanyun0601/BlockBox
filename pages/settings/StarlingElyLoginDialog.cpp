/**
 * @file   StarlingElyLoginDialog.cpp
 * @brief  安卓端内置 Rust 版的 Ely.by 账号登录实现
 * @author BlockBox Team
 * @date   2026-12-26
 */
#include "StarlingElyLoginDialog.h"

#include <QDateTime>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QLabel>
#include <QLineEdit>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPushButton>
#include <QRandomGenerator>
#include <QUrl>
#include <QVBoxLayout>

#include "utils/horizon/HorizonAndroidApp.h"

namespace {

const char kElyAuthUrl[] = "https://authserver.ely.by/auth/authenticate";
const char kElyTextureUrl[] = "https://skinsystem.ely.by/textures/";
const char kUserAgent[] = "starling/0.9.3";

bool isHexUuid(const QString &uuid)
{
    if (uuid.size() != 32)
        return false;
    for (const QChar ch : uuid) {
        const ushort c = ch.unicode();
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f')))
            return false;
    }
    return true;
}

bool isValidElyName(const QString &name)
{
    if (name.isEmpty() || name.size() > 16)
        return false;
    for (const QChar ch : name) {
        const ushort c = ch.unicode();
        const bool alnum = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z')
                           || (c >= 'a' && c <= 'z');
        if (!alnum && c != '_')
            return false;
    }
    return true;
}

QJsonObject parseObject(const QByteArray &data)
{
    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(data, &error);
    return error.error == QJsonParseError::NoError && document.isObject()
               ? document.object() : QJsonObject();
}

} // namespace

StarlingElyLoginDialog::StarlingElyLoginDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("登录 Ely.by 账号"));
    setModal(true);
    setMinimumWidth(460);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(12);

    QLabel *title = new QLabel(tr("登录 Ely.by 账号"), this);
    title->setObjectName("listTitle");
    layout->addWidget(title);

    QLabel *hint = new QLabel(
        tr("登录走 Ely.by 的 Yggdrasil 接口；密码只用于这一次请求，不会保存。"
           "如果账号开启了两步验证，请在 OTP 一栏输入 6 位验证码后再登录。"),
        this);
    hint->setObjectName("settingDesc");
    hint->setWordWrap(true);
    layout->addWidget(hint);

    QFormLayout *form = new QFormLayout();
    form->setContentsMargins(0, 4, 0, 4);
    form->setHorizontalSpacing(12);
    form->setVerticalSpacing(10);

    m_userEdit = new QLineEdit(this);
    m_userEdit->setPlaceholderText(tr("Ely.by 用户名或邮箱"));
    form->addRow(tr("用户名"), m_userEdit);

    m_passwordEdit = new QLineEdit(this);
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setPlaceholderText(tr("密码"));
    form->addRow(tr("密码"), m_passwordEdit);

    m_otpEdit = new QLineEdit(this);
    m_otpEdit->setPlaceholderText(tr("可选，6 位数字"));
    m_otpEdit->setMaxLength(6);
    form->addRow(tr("两步验证码"), m_otpEdit);

    layout->addLayout(form);

    m_statusLabel = new QLabel(this);
    m_statusLabel->setObjectName("settingDesc");
    m_statusLabel->setWordWrap(true);
    layout->addWidget(m_statusLabel);

    QHBoxLayout *buttons = new QHBoxLayout();
    buttons->setSpacing(8);
    buttons->addStretch();

    m_cancelBtn = new QPushButton(tr("取消"), this);
    m_cancelBtn->setObjectName("cancelButton");
    connect(m_cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    buttons->addWidget(m_cancelBtn);

    m_loginBtn = new QPushButton(tr("登录"), this);
    m_loginBtn->setObjectName("primaryButton");
    m_loginBtn->setDefault(true);
    connect(m_loginBtn, &QPushButton::clicked, this, &StarlingElyLoginDialog::submit);
    buttons->addWidget(m_loginBtn);
    layout->addLayout(buttons);

    connect(m_userEdit, &QLineEdit::returnPressed, this, &StarlingElyLoginDialog::submit);
    connect(m_passwordEdit, &QLineEdit::returnPressed, this, &StarlingElyLoginDialog::submit);
    connect(m_otpEdit, &QLineEdit::returnPressed, this, &StarlingElyLoginDialog::submit);

    m_network = new QNetworkAccessManager(this);
    m_statusLabel->setText(tr("填写 Ely.by 账号后点「登录」。"));
}

StarlingElyLoginDialog::~StarlingElyLoginDialog()
{
    m_accessToken.clear();
    m_clientToken.clear();
}

void StarlingElyLoginDialog::setBusy(bool busy)
{
    m_busy = busy;
    if (m_loginBtn)
        m_loginBtn->setEnabled(!busy);
    if (m_userEdit)
        m_userEdit->setEnabled(!busy);
    if (m_passwordEdit)
        m_passwordEdit->setEnabled(!busy);
    if (m_otpEdit)
        m_otpEdit->setEnabled(!busy);
}

void StarlingElyLoginDialog::showError(const QString &message)
{
    setBusy(false);
    if (m_statusLabel) {
        m_statusLabel->setText(message);
        m_statusLabel->setStyleSheet(QStringLiteral("color:#DC2626;"));
    }
}

void StarlingElyLoginDialog::submit()
{
    if (m_busy)
        return;
    const QString user = m_userEdit ? m_userEdit->text().trimmed() : QString();
    const QString password = m_passwordEdit ? m_passwordEdit->text() : QString();
    const QString otp = m_otpEdit ? m_otpEdit->text().trimmed() : QString();
    if (user.isEmpty() || password.isEmpty()) {
        showError(tr("请输入 Ely.by 用户名和密码。"));
        return;
    }
    if (!otp.isEmpty()) {
        if (otp.size() != 6) {
            showError(tr("两步验证码必须是 6 位数字。"));
            return;
        }
        for (const QChar ch : otp) {
            if (ch < QLatin1Char('0') || ch > QLatin1Char('9')) {
                showError(tr("两步验证码必须是 6 位数字。"));
                return;
            }
        }
    }

    // The engine uses a fresh 16-byte client token (32 hex characters) per sign-in.
    m_clientToken.clear();
    for (int i = 0; i < 2; ++i) {
        m_clientToken += QStringLiteral("%1").arg(QRandomGenerator::system()->generate64(), 16,
                                                  16, QLatin1Char('0'));
    }

    QJsonObject body;
    body.insert(QStringLiteral("username"), user);
    body.insert(QStringLiteral("password"), otp.isEmpty() ? password : password + QLatin1Char(':') + otp);
    body.insert(QStringLiteral("clientToken"), m_clientToken);
    body.insert(QStringLiteral("requestUser"), true);

    QNetworkRequest request{QUrl(QString::fromLatin1(kElyAuthUrl))};
    request.setRawHeader("User-Agent", kUserAgent);
    request.setRawHeader("Accept", "application/json");
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setTransferTimeout(20000);
    setBusy(true);
    if (m_statusLabel) {
        m_statusLabel->setText(tr("正在登录 Ely.by…"));
        m_statusLabel->setStyleSheet(QString());
    }
    QNetworkReply *reply =
        m_network->post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        handleAuthReply(reply);
        reply->deleteLater();
    });
}

void StarlingElyLoginDialog::handleAuthReply(QNetworkReply *reply)
{
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QJsonObject object = parseObject(reply->readAll());
    if (status == 0) {
        showError(tr("无法连接 Ely.by：%1").arg(reply->errorString()));
        return;
    }
    if (status != 200) {
        const QString errorMessage = object.value(QStringLiteral("errorMessage")).toString();
        if (status == 401
            && errorMessage == QStringLiteral("Account protected with two factor auth.")) {
            showError(m_otpEdit && m_otpEdit->text().trimmed().isEmpty()
                          ? tr("这个账号开启了两步验证，请输入 6 位验证码后再点「登录」。")
                          : tr("两步验证码不正确，请检查后重新登录。"));
            if (m_otpEdit)
                m_otpEdit->setFocus();
            return;
        }
        if (status == 400 || status == 401 || status == 403) {
            showError(tr("Ely.by 账号或密码不正确。"));
        } else if (status == 429) {
            showError(tr("尝试次数太多，请稍后再试。"));
        } else {
            showError(tr("Ely.by 登录失败（HTTP %1）。").arg(status));
        }
        return;
    }

    const QJsonObject profile = object.value(QStringLiteral("selectedProfile")).toObject();
    QString uuid = profile.value(QStringLiteral("id")).toString();
    uuid.remove(QLatin1Char('-'));
    uuid = uuid.toLower();
    const QString name = profile.value(QStringLiteral("name")).toString();
    const QString accessToken = object.value(QStringLiteral("accessToken")).toString();
    const QString returnedClient = object.value(QStringLiteral("clientToken")).toString();
    if (!isHexUuid(uuid) || !isValidElyName(name) || accessToken.isEmpty()) {
        showError(tr("Ely.by 返回的角色资料不完整。"));
        return;
    }
    if (!returnedClient.isEmpty() && returnedClient != m_clientToken) {
        showError(tr("Ely.by 返回的登录会话不一致，请重试。"));
        return;
    }

    m_uuid = uuid;
    m_name = name;
    m_accessToken = accessToken;
    if (m_statusLabel) {
        m_statusLabel->setText(tr("登录成功，正在读取角色皮肤…"));
        m_statusLabel->setStyleSheet(QString());
    }
    m_passwordEdit->clear();
    m_otpEdit->clear();
    fetchTextures();
}

void StarlingElyLoginDialog::fetchTextures()
{
    QNetworkRequest request{QUrl(QString::fromLatin1(kElyTextureUrl) + m_name)};
    request.setRawHeader("User-Agent", kUserAgent);
    request.setRawHeader("Accept", "application/json");
    request.setTransferTimeout(20000);
    QNetworkReply *reply = m_network->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        handleTexturesReply(reply);
        reply->deleteLater();
    });
}

void StarlingElyLoginDialog::handleTexturesReply(QNetworkReply *reply)
{
    QString skinUrl;
    QString skinModel = QStringLiteral("classic");
    QString capeUrl;
    if (reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() == 200) {
        const QJsonObject textures = parseObject(reply->readAll());
        const QJsonObject skin = textures.value(QStringLiteral("SKIN")).toObject();
        skinUrl = skin.value(QStringLiteral("url")).toString();
        const QString model = skin.value(QStringLiteral("metadata")).toObject()
                                  .value(QStringLiteral("model")).toString();
        if (model == QStringLiteral("slim"))
            skinModel = QStringLiteral("slim");
        capeUrl = textures.value(QStringLiteral("CAPE")).toObject()
                      .value(QStringLiteral("url")).toString();
    }
    saveAndFinish(skinUrl, skinModel, capeUrl);
}

void StarlingElyLoginDialog::saveAndFinish(const QString &skinUrl, const QString &skinModel,
                                          const QString &capeUrl)
{
    QJsonObject account;
    account.insert(QStringLiteral("provider"), QStringLiteral("ely"));
    account.insert(QStringLiteral("uuid"), m_uuid);
    account.insert(QStringLiteral("name"), m_name);
    if (!skinUrl.isEmpty()) {
        QJsonArray skin;
        skin.append(skinUrl);
        skin.append(skinModel == QStringLiteral("slim") ? QStringLiteral("slim")
                                                        : QStringLiteral("classic"));
        account.insert(QStringLiteral("skin"), skin);
    }
    if (!capeUrl.isEmpty())
        account.insert(QStringLiteral("cape"), capeUrl);

    QJsonObject secrets;
    secrets.insert(QStringLiteral("provider"), QStringLiteral("ely"));
    secrets.insert(QStringLiteral("refresh_token"), m_clientToken);
    secrets.insert(QStringLiteral("minecraft_token"), m_accessToken);
    secrets.insert(QStringLiteral("minecraft_expires_at"),
                   QJsonValue(static_cast<qint64>(QDateTime::currentSecsSinceEpoch() + 3600)));

    QString error;
    if (!HorizonAndroidApp::saveStarlingAccount(account, secrets, &error)) {
        showError(error);
        return;
    }
    m_accessToken.clear();
    m_clientToken.clear();
    if (m_passwordEdit)
        m_passwordEdit->clear();
    if (m_otpEdit)
        m_otpEdit->clear();
    accept();
}
