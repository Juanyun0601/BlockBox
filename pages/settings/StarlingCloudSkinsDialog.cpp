/**
 * @file   StarlingCloudSkinsDialog.cpp
 * @brief  安卓端内置 Rust 版的微软 / Ely.by 云端外观管理实现
 * @author BlockBox Team
 * @date   2026-12-26
 */
#include "StarlingCloudSkinsDialog.h"

#include <QBuffer>
#include <QComboBox>
#include <QDesktopServices>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QImage>
#include <QImageReader>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QLabel>
#include <QLayoutItem>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>

#include "utils/horizon/HorizonAndroidApp.h"

namespace {

const char kProfileUrl[] = "https://api.minecraftservices.com/minecraft/profile";
const char kElyTextureUrl[] = "https://skinsystem.ely.by/textures/";
const char kMinecraftSkinPage[] = "https://www.minecraft.net/en-us/msa/skins";
const char kElySkinPage[] = "https://ely.by/skins";
const char kUserAgent[] = "starling/0.9.3";

QJsonObject parseObject(const QByteArray &data)
{
    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(data, &error);
    return error.error == QJsonParseError::NoError && document.isObject()
               ? document.object() : QJsonObject();
}

} // namespace

StarlingCloudSkinsDialog::StarlingCloudSkinsDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("云端外观"));
    setModal(true);
    setMinimumWidth(560);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(10);

    QLabel *title = new QLabel(tr("云端外观"), this);
    title->setObjectName("listTitle");
    layout->addWidget(title);

    m_accountLabel = new QLabel(this);
    m_accountLabel->setObjectName("settingTitle");
    m_accountLabel->setWordWrap(true);
    layout->addWidget(m_accountLabel);

    QLabel *hint = new QLabel(
        tr("这里管理微软正版账号在 Minecraft 服务里的皮肤和披风，不会影响本地衣柜里的皮肤；"
           "如果本地衣柜给当前角色选了皮肤，游戏里会优先使用本地皮肤。"),
        this);
    hint->setObjectName("settingDesc");
    hint->setWordWrap(true);
    layout->addWidget(hint);

    m_skinLabel = new QLabel(tr("正在读取云端皮肤…"), this);
    m_skinLabel->setObjectName("settingTitle");
    m_skinLabel->setWordWrap(true);
    layout->addWidget(m_skinLabel);

    m_uploadRow = new QWidget(this);
    QHBoxLayout *uploadRow = new QHBoxLayout(m_uploadRow);
    uploadRow->setContentsMargins(0, 0, 0, 0);
    uploadRow->setSpacing(8);
    QLabel *uploadLabel = new QLabel(tr("上传新皮肤"), m_uploadRow);
    uploadLabel->setObjectName("settingDesc");
    uploadRow->addWidget(uploadLabel);
    m_modelCombo = new QComboBox(m_uploadRow);
    m_modelCombo->addItem(tr("经典（4 像素）"), QStringLiteral("classic"));
    m_modelCombo->addItem(tr("纤细（3 像素）"), QStringLiteral("slim"));
    uploadRow->addWidget(m_modelCombo);
    m_uploadBtn = new QPushButton(tr("选择 PNG 并上传"), m_uploadRow);
    m_uploadBtn->setObjectName("browseBtn");
    connect(m_uploadBtn, &QPushButton::clicked, this,
            &StarlingCloudSkinsDialog::chooseAndUploadSkin);
    uploadRow->addWidget(m_uploadBtn);
    uploadRow->addStretch();
    layout->addWidget(m_uploadRow);

    m_capeLabel = new QLabel(tr("正在读取云端披风…"), this);
    m_capeLabel->setObjectName("settingTitle");
    m_capeLabel->setWordWrap(true);
    layout->addWidget(m_capeLabel);

    m_capesContainer = new QWidget(this);
    m_capesLayout = new QVBoxLayout(m_capesContainer);
    m_capesLayout->setContentsMargins(0, 0, 0, 0);
    m_capesLayout->setSpacing(6);
    layout->addWidget(m_capesContainer);

    m_clearCapeBtn = new QPushButton(tr("不使用披风"), this);
    m_clearCapeBtn->setObjectName("browseBtn");
    connect(m_clearCapeBtn, &QPushButton::clicked, this,
            &StarlingCloudSkinsDialog::clearCape);
    layout->addWidget(m_clearCapeBtn, 0, Qt::AlignLeft);

    m_statusLabel = new QLabel(this);
    m_statusLabel->setObjectName("settingDesc");
    m_statusLabel->setWordWrap(true);
    layout->addWidget(m_statusLabel);

    QHBoxLayout *buttons = new QHBoxLayout();
    buttons->setSpacing(8);
    buttons->addStretch();
    m_refreshBtn = new QPushButton(tr("刷新"), this);
    m_refreshBtn->setObjectName("browseBtn");
    connect(m_refreshBtn, &QPushButton::clicked, this, [this]() {
        if (m_busy)
            return;
        if (m_provider == QStringLiteral("microsoft"))
            fetchMicrosoftProfile();
        else if (m_provider == QStringLiteral("ely"))
            fetchElyTextures();
    });
    buttons->addWidget(m_refreshBtn);
    m_webBtn = new QPushButton(tr("打开网页管理"), this);
    m_webBtn->setObjectName("browseBtn");
    connect(m_webBtn, &QPushButton::clicked, this,
            &StarlingCloudSkinsDialog::openProviderPage);
    buttons->addWidget(m_webBtn);
    m_closeBtn = new QPushButton(tr("关闭"), this);
    m_closeBtn->setObjectName("cancelButton");
    connect(m_closeBtn, &QPushButton::clicked, this, &QDialog::reject);
    buttons->addWidget(m_closeBtn);
    layout->addLayout(buttons);

    m_network = new QNetworkAccessManager(this);

    m_account = HorizonAndroidApp::currentStarlingAccount();
    if (m_account.isEmpty()) {
        m_accountLabel->setText(
            tr("当前角色是离线角色，没有可以管理的云端外观。请先在账号页选择微软正版或 Ely.by 角色。"));
        m_actionsAvailable = false;
        m_uploadRow->hide();
        m_clearCapeBtn->hide();
        m_capesContainer->hide();
        m_refreshBtn->hide();
        m_webBtn->hide();
        m_skinLabel->hide();
        m_capeLabel->hide();
        setBusy(false);
        setStatus(tr("离线角色没有云端皮肤或披风。"), true);
        return;
    }

    m_provider = m_account.value(QStringLiteral("provider"))
                     .toString(QStringLiteral("microsoft"));
    const QString uuid = m_account.value(QStringLiteral("uuid")).toString().toLower();
    const QString name = m_account.value(QStringLiteral("name")).toString();
    m_accountLabel->setText(tr("当前账号：%1（%2）")
                                .arg(name,
                                     m_provider == QStringLiteral("ely")
                                         ? tr("Ely.by") : tr("微软正版")));
    m_key = m_provider == QStringLiteral("ely") ? QStringLiteral("ely") + uuid : uuid;

    if (m_provider == QStringLiteral("microsoft")) {
        QJsonObject secrets;
        QString error;
        if (!HorizonAndroidApp::readStarlingSecrets(m_key, &secrets, &error)
            || secrets.value(QStringLiteral("minecraft_token")).toString().isEmpty()) {
            m_actionsAvailable = false;
            m_uploadRow->hide();
            m_clearCapeBtn->hide();
            m_capesContainer->hide();
            m_skinLabel->setText(tr("无法读取这个账号的云端皮肤。"));
            m_capeLabel->setText(tr("无法读取这个账号的云端披风。"));
            setBusy(false);
            setStatus(error.isEmpty() ? tr("这个账号还没有可用的登录令牌，请重新登录。")
                                      : error,
                      true);
            return;
        }
        m_minecraftToken = secrets.value(QStringLiteral("minecraft_token")).toString();
        secrets.remove(QStringLiteral("refresh_token"));
        secrets.remove(QStringLiteral("minecraft_token"));
        fetchMicrosoftProfile();
        return;
    }

    if (m_provider == QStringLiteral("ely")) {
        m_uploadRow->hide();
        m_clearCapeBtn->hide();
        m_capesContainer->hide();
        fetchElyTextures();
        return;
    }

    m_actionsAvailable = false;
    m_uploadRow->hide();
    m_clearCapeBtn->hide();
    m_capesContainer->hide();
    setBusy(false);
    setStatus(tr("不支持的账号类型。"), true);
}

StarlingCloudSkinsDialog::~StarlingCloudSkinsDialog()
{
    m_minecraftToken.clear();
    m_account = QJsonObject();
    m_skins = QJsonArray();
    m_capes = QJsonArray();
}

void StarlingCloudSkinsDialog::setStatus(const QString &message, bool error)
{
    if (m_statusLabel) {
        m_statusLabel->setText(message);
        m_statusLabel->setStyleSheet(error ? QStringLiteral("color:#DC2626;") : QString());
    }
}

void StarlingCloudSkinsDialog::setBusy(bool busy)
{
    m_busy = busy;
    const bool available = !busy && m_actionsAvailable;
    const bool microsoft = m_provider == QStringLiteral("microsoft");
    if (m_refreshBtn)
        m_refreshBtn->setEnabled(available);
    if (m_modelCombo)
        m_modelCombo->setEnabled(available && microsoft);
    if (m_uploadBtn)
        m_uploadBtn->setEnabled(available && microsoft);
    if (m_capesContainer)
        m_capesContainer->setEnabled(available && microsoft);
    if (m_clearCapeBtn) {
        bool active = false;
        for (const QJsonValue &value : m_capes) {
            if (value.toObject().value(QStringLiteral("state")).toString()
                == QStringLiteral("ACTIVE")) {
                active = true;
                break;
            }
        }
        m_clearCapeBtn->setEnabled(available && microsoft && active);
    }
}

QNetworkReply *StarlingCloudSkinsDialog::get(const QString &url, bool withBearer)
{
    QNetworkRequest request{QUrl(url)};
    request.setRawHeader("User-Agent", kUserAgent);
    request.setRawHeader("Accept", "application/json");
    request.setTransferTimeout(20000);
    if (withBearer && !m_minecraftToken.isEmpty())
        request.setRawHeader("Authorization", QByteArray("Bearer ") + m_minecraftToken.toUtf8());
    return m_network->get(request);
}

QNetworkReply *StarlingCloudSkinsDialog::putCape(const QJsonObject &body)
{
    QNetworkRequest request{QUrl(QString::fromLatin1(kProfileUrl)
                                 + QStringLiteral("/capes/active"))};
    request.setRawHeader("User-Agent", kUserAgent);
    request.setRawHeader("Accept", "application/json");
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setTransferTimeout(20000);
    request.setRawHeader("Authorization", QByteArray("Bearer ") + m_minecraftToken.toUtf8());
    return m_network->sendCustomRequest(request, "PUT",
                                        QJsonDocument(body).toJson(QJsonDocument::Compact));
}

QNetworkReply *StarlingCloudSkinsDialog::deleteCape()
{
    QNetworkRequest request{QUrl(QString::fromLatin1(kProfileUrl)
                                 + QStringLiteral("/capes/active"))};
    request.setRawHeader("User-Agent", kUserAgent);
    request.setRawHeader("Accept", "application/json");
    request.setTransferTimeout(20000);
    request.setRawHeader("Authorization", QByteArray("Bearer ") + m_minecraftToken.toUtf8());
    return m_network->sendCustomRequest(request, "DELETE");
}

QNetworkReply *StarlingCloudSkinsDialog::uploadSkinPng(const QByteArray &png,
                                                       const QString &model)
{
    const QByteArray boundary = "blockbox-skin-upload-v1";
    QByteArray body = "--" + boundary + "\r\n"
                      "Content-Disposition: form-data; name=\"variant\"\r\n\r\n"
                      + model.toUtf8() + "\r\n--" + boundary + "\r\n"
                      "Content-Disposition: form-data; name=\"file\"; filename=\"skin.png\"\r\n"
                      "Content-Type: image/png\r\n\r\n";
    body += png;
    body += "\r\n--" + boundary + "--\r\n";

    QNetworkRequest request{QUrl(QString::fromLatin1(kProfileUrl) + QStringLiteral("/skins"))};
    request.setRawHeader("User-Agent", kUserAgent);
    request.setRawHeader("Accept", "application/json");
    request.setHeader(
        QNetworkRequest::ContentTypeHeader,
        QStringLiteral("multipart/form-data; boundary=") + QString::fromLatin1(boundary));
    request.setTransferTimeout(30000);
    request.setRawHeader("Authorization", QByteArray("Bearer ") + m_minecraftToken.toUtf8());
    return m_network->post(request, body);
}

void StarlingCloudSkinsDialog::fetchMicrosoftProfile()
{
    setBusy(true);
    setStatus(tr("正在读取云端外观…"));
    QNetworkReply *reply = get(QString::fromLatin1(kProfileUrl), true);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        handleMicrosoftProfile(reply);
        reply->deleteLater();
    });
}

void StarlingCloudSkinsDialog::fetchElyTextures()
{
    setBusy(true);
    setStatus(tr("正在读取 Ely.by 云端外观…"));
    QNetworkReply *reply =
        get(QString::fromLatin1(kElyTextureUrl)
                + m_account.value(QStringLiteral("name")).toString(), false);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        handleElyTextures(reply);
        reply->deleteLater();
    });
}

void StarlingCloudSkinsDialog::handleMicrosoftProfile(QNetworkReply *reply)
{
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QJsonObject object = parseObject(reply->readAll());
    if (status == 0) {
        setBusy(false);
        m_skinLabel->setText(tr("读取云端皮肤失败。"));
        m_capeLabel->setText(tr("读取云端披风失败。"));
        setStatus(tr("无法连接云端外观服务：%1").arg(reply->errorString()), true);
        return;
    }
    if (status == 401 || status == 403) {
        m_actionsAvailable = false;
        m_skinLabel->setText(tr("微软登录已失效，无法读取云端皮肤。"));
        m_capeLabel->setText(tr("微软登录已失效，无法读取云端披风。"));
        if (m_uploadRow)
            m_uploadRow->hide();
        if (m_clearCapeBtn)
            m_clearCapeBtn->hide();
        if (m_capesContainer)
            m_capesContainer->hide();
        setBusy(false);
        setStatus(tr("微软登录已失效，请重新登录后再管理云端外观。"), true);
        return;
    }
    if (status != 200) {
        setBusy(false);
        m_skinLabel->setText(tr("读取云端皮肤失败。"));
        m_capeLabel->setText(tr("读取云端披风失败。"));
        setStatus(tr("读取云端外观失败（HTTP %1）。").arg(status), true);
        return;
    }
    applyMicrosoftProfile(object);
}

void StarlingCloudSkinsDialog::applyMicrosoftProfile(const QJsonObject &profile)
{
    m_skins = profile.value(QStringLiteral("skins")).toArray();
    m_capes = profile.value(QStringLiteral("capes")).toArray();

    QString activeSkinUrl;
    QString activeSkinModel = QStringLiteral("classic");
    QString activeSkinTitle;
    for (const QJsonValue &value : m_skins) {
        const QJsonObject skin = value.toObject();
        if (skin.value(QStringLiteral("state")).toString() != QStringLiteral("ACTIVE"))
            continue;
        activeSkinUrl = skin.value(QStringLiteral("url")).toString();
        activeSkinTitle = skin.value(QStringLiteral("alias")).toString();
        activeSkinModel =
            skin.value(QStringLiteral("variant")).toString().toLower() == QStringLiteral("slim")
                ? QStringLiteral("slim") : QStringLiteral("classic");
        break;
    }
    QString activeCapeUrl;
    QString activeCapeTitle;
    for (const QJsonValue &value : m_capes) {
        const QJsonObject cape = value.toObject();
        if (cape.value(QStringLiteral("state")).toString() != QStringLiteral("ACTIVE"))
            continue;
        activeCapeUrl = cape.value(QStringLiteral("url")).toString();
        activeCapeTitle = cape.value(QStringLiteral("alias")).toString();
        break;
    }

    if (activeSkinUrl.isEmpty()) {
        m_skinLabel->setText(tr("当前没有启用云端皮肤（使用默认外观）。"));
    } else {
        m_skinLabel->setText(tr("当前云端皮肤：%1（%2）")
                                 .arg(activeSkinTitle.isEmpty() ? tr("微软云端皮肤") : activeSkinTitle,
                                      activeSkinModel == QStringLiteral("slim")
                                          ? tr("纤细") : tr("经典")));
    }
    m_capeLabel->setText(activeCapeUrl.isEmpty()
                             ? tr("当前未使用云端披风。")
                             : tr("当前云端披风：%1")
                                   .arg(activeCapeTitle.isEmpty() ? tr("官方披风") : activeCapeTitle));
    rebuildCapeRows();

    const bool updated = updateAccountAppearance(activeSkinUrl, activeSkinModel, activeCapeUrl);
    setBusy(false);
    if (updated)
        setStatus(tr("已读取云端外观。"));
}

void StarlingCloudSkinsDialog::rebuildCapeRows()
{
    if (!m_capesLayout)
        return;
    while (QLayoutItem *item = m_capesLayout->takeAt(0)) {
        if (item->widget())
            item->widget()->deleteLater();
        delete item;
    }
    if (m_capes.isEmpty()) {
        QLabel *empty = new QLabel(tr("这个账号没有可用的云端披风。"), m_capesContainer);
        empty->setObjectName("settingDesc");
        m_capesLayout->addWidget(empty);
        return;
    }
    for (const QJsonValue &value : m_capes) {
        const QJsonObject cape = value.toObject();
        const QString id = cape.value(QStringLiteral("id")).toString();
        const QString title = cape.value(QStringLiteral("alias")).toString();
        const bool active = cape.value(QStringLiteral("state")).toString()
                            == QStringLiteral("ACTIVE");
        QWidget *row = new QWidget(m_capesContainer);
        QHBoxLayout *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        rowLayout->setSpacing(8);
        QLabel *name = new QLabel(title.isEmpty() ? tr("官方披风") : title, row);
        name->setObjectName("settingDesc");
        rowLayout->addWidget(name);
        rowLayout->addStretch();
        if (active) {
            QLabel *current = new QLabel(tr("当前使用"), row);
            current->setStyleSheet(QStringLiteral("color:#16A34A;"));
            rowLayout->addWidget(current);
        } else {
            QPushButton *useBtn = new QPushButton(tr("使用"), row);
            useBtn->setObjectName("browseBtn");
            connect(useBtn, &QPushButton::clicked, this, [this, id]() {
                activateCape(id);
            });
            rowLayout->addWidget(useBtn);
        }
        m_capesLayout->addWidget(row);
    }
}

void StarlingCloudSkinsDialog::activateCape(const QString &id)
{
    if (m_busy || !m_actionsAvailable || m_provider != QStringLiteral("microsoft")
        || id.isEmpty())
        return;
    setBusy(true);
    setStatus(tr("正在切换云端披风…"));
    QJsonObject body;
    body.insert(QStringLiteral("capeId"), id);
    QNetworkReply *reply = putCape(body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        handleCapeReply(reply);
        reply->deleteLater();
    });
}

void StarlingCloudSkinsDialog::clearCape()
{
    if (m_busy || !m_actionsAvailable || m_provider != QStringLiteral("microsoft"))
        return;
    setBusy(true);
    setStatus(tr("正在取消云端披风…"));
    QNetworkReply *reply = deleteCape();
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        handleCapeReply(reply);
        reply->deleteLater();
    });
}

void StarlingCloudSkinsDialog::handleCapeReply(QNetworkReply *reply)
{
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    reply->readAll();
    if (status == 0) {
        setBusy(false);
        setStatus(tr("无法连接云端外观服务：%1").arg(reply->errorString()), true);
        return;
    }
    if (status == 200 || status == 204) {
        setStatus(tr("云端披风已更新，正在刷新…"));
        fetchMicrosoftProfile();
        return;
    }
    setBusy(false);
    setStatus(tr("切换云端披风失败（HTTP %1）。").arg(status), true);
}

void StarlingCloudSkinsDialog::chooseAndUploadSkin()
{
    if (m_busy || !m_actionsAvailable || m_provider != QStringLiteral("microsoft"))
        return;
    const QString path = QFileDialog::getOpenFileName(
        this, tr("选择皮肤 PNG"), QString(), tr("PNG 皮肤 (*.png)"));
    if (path.isEmpty())
        return;
    if (QFileInfo(path).size() > (1024 * 1024)) {
        setStatus(tr("皮肤必须是最多 1 MiB 的 PNG 文件。"), true);
        return;
    }
    QImageReader reader(path, "png");
    reader.setDecideFormatFromContent(true);
    const QImage image = reader.read();
    if (image.isNull()
        || !((image.width() == 64 && image.height() == 64)
             || (image.width() == 64 && image.height() == 32))) {
        setStatus(tr("皮肤图片必须是 64×64（或旧的 64×32）像素的 PNG。"), true);
        return;
    }
    QByteArray png;
    QBuffer buffer(&png);
    if (!buffer.open(QIODevice::WriteOnly) || !image.save(&buffer, "PNG") || png.isEmpty()
        || png.size() > (1024 * 1024)) {
        setStatus(tr("无法把这张图片保存为 PNG 皮肤。"), true);
        return;
    }
    const QString model = m_modelCombo
                              ? m_modelCombo->currentData().toString() : QStringLiteral("classic");
    setBusy(true);
    setStatus(tr("正在上传皮肤…"));
    QNetworkReply *reply = uploadSkinPng(png, model == QStringLiteral("slim")
                                                  ? QStringLiteral("slim")
                                                  : QStringLiteral("classic"));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        handleUploadReply(reply);
        reply->deleteLater();
    });
}

void StarlingCloudSkinsDialog::handleUploadReply(QNetworkReply *reply)
{
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    reply->readAll();
    if (status == 0) {
        setBusy(false);
        setStatus(tr("无法连接云端外观服务：%1").arg(reply->errorString()), true);
        return;
    }
    if (status == 200 || status == 204) {
        setStatus(tr("皮肤上传成功，正在刷新…"));
        fetchMicrosoftProfile();
        return;
    }
    if (status == 401 || status == 403) {
        m_actionsAvailable = false;
        setBusy(false);
        setStatus(tr("微软登录已失效，请重新登录后再上传皮肤。"), true);
        return;
    }
    setBusy(false);
    setStatus(tr("上传皮肤失败（HTTP %1）。").arg(status), true);
}

void StarlingCloudSkinsDialog::handleElyTextures(QNetworkReply *reply)
{
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QJsonObject object = parseObject(reply->readAll());
    if (status == 0) {
        setBusy(false);
        m_skinLabel->setText(tr("读取 Ely.by 皮肤失败。"));
        m_capeLabel->setText(tr("读取 Ely.by 披风失败。"));
        setStatus(tr("无法连接 Ely.by：%1").arg(reply->errorString()), true);
        return;
    }
    if (status != 200) {
        setBusy(false);
        m_skinLabel->setText(tr("读取 Ely.by 皮肤失败。"));
        m_capeLabel->setText(tr("读取 Ely.by 披风失败。"));
        setStatus(tr("读取 Ely.by 云端外观失败（HTTP %1）。").arg(status), true);
        return;
    }
    const QJsonObject skin = object.value(QStringLiteral("SKIN")).toObject();
    const QJsonObject cape = object.value(QStringLiteral("CAPE")).toObject();
    const QString skinUrl = skin.value(QStringLiteral("url")).toString();
    const QString skinModel =
        skin.value(QStringLiteral("metadata")).toObject()
                .value(QStringLiteral("model")).toString().toLower() == QStringLiteral("slim")
            ? QStringLiteral("slim") : QStringLiteral("classic");
    const QString capeUrl = cape.value(QStringLiteral("url")).toString();
    m_skinLabel->setText(skinUrl.isEmpty()
                             ? tr("Ely.by 没有返回当前皮肤。")
                             : tr("当前 Ely.by 皮肤：%1")
                                   .arg(skinModel == QStringLiteral("slim") ? tr("纤细") : tr("经典")));
    m_capeLabel->setText(capeUrl.isEmpty() ? tr("当前未使用 Ely.by 披风。")
                                           : tr("当前使用 Ely.by 披风。"));
    const bool updated = updateAccountAppearance(skinUrl, skinModel, capeUrl);
    setBusy(false);
    if (updated)
        setStatus(tr("已读取 Ely.by 云端外观。云端皮肤和披风需要在 Ely.by 网页上修改。"));
}

QJsonObject StarlingCloudSkinsDialog::profileToAccount(const QString &skinUrl,
                                                       const QString &skinModel,
                                                       const QString &capeUrl) const
{
    QJsonObject account = m_account;
    account.remove(QStringLiteral("skin"));
    account.remove(QStringLiteral("cape"));
    if (!skinUrl.isEmpty()) {
        QJsonArray skin;
        skin.append(skinUrl);
        skin.append(skinModel == QStringLiteral("slim") ? QStringLiteral("slim")
                                                        : QStringLiteral("classic"));
        account.insert(QStringLiteral("skin"), skin);
    }
    if (!capeUrl.isEmpty())
        account.insert(QStringLiteral("cape"), capeUrl);
    return account;
}

bool StarlingCloudSkinsDialog::updateAccountAppearance(const QString &skinUrl,
                                                       const QString &skinModel,
                                                       const QString &capeUrl)
{
    QString error;
    if (!HorizonAndroidApp::updateStarlingAccountInfo(
            profileToAccount(skinUrl, skinModel, capeUrl), &error)) {
        setStatus(error, true);
        return false;
    }
    return true;
}

void StarlingCloudSkinsDialog::openProviderPage()
{
    QDesktopServices::openUrl(QUrl(m_provider == QStringLiteral("ely")
                                       ? QString::fromLatin1(kElySkinPage)
                                       : QString::fromLatin1(kMinecraftSkinPage)));
}
