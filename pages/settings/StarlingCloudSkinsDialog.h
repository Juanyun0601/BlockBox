/**
 * @file   StarlingCloudSkinsDialog.h
 * @brief  安卓端内置 Rust 版的微软 / Ely.by 云端外观管理
 * @author BlockBox Team
 * @date   2026-12-26
 *
 * 微软正版账号可以查看当前云端皮肤、上传新的皮肤 PNG，并切换账号拥有的披风；
 * Ely.by 账号显示当前云端皮肤 / 披风并打开 Ely.by 衣柜，不在本地修改。
 */

#ifndef STARLINGCLOUDSKINSDIALOG_H
#define STARLINGCLOUDSKINSDIALOG_H

#include <QDialog>
#include <QJsonArray>
#include <QJsonObject>
#include <QString>

class QComboBox;
class QLabel;
class QNetworkAccessManager;
class QNetworkReply;
class QPushButton;
class QVBoxLayout;
class QWidget;

class StarlingCloudSkinsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit StarlingCloudSkinsDialog(QWidget *parent = nullptr);
    ~StarlingCloudSkinsDialog() override;

private:
    void fetchMicrosoftProfile();
    void fetchElyTextures();
    void handleMicrosoftProfile(QNetworkReply *reply);
    void handleElyTextures(QNetworkReply *reply);
    void handleCapeReply(QNetworkReply *reply);
    void handleUploadReply(QNetworkReply *reply);
    void applyMicrosoftProfile(const QJsonObject &profile);
    bool updateAccountAppearance(const QString &skinUrl, const QString &skinModel,
                                 const QString &capeUrl);
    void rebuildCapeRows();
    void activateCape(const QString &id);
    void clearCape();
    void chooseAndUploadSkin();
    void openProviderPage();
    void setBusy(bool busy);
    void setStatus(const QString &message, bool error = false);
    QNetworkReply *get(const QString &url, bool withBearer);
    QNetworkReply *putCape(const QJsonObject &body);
    QNetworkReply *deleteCape();
    QNetworkReply *uploadSkinPng(const QByteArray &png, const QString &model);
    QJsonObject profileToAccount(const QString &skinUrl, const QString &skinModel,
                                 const QString &capeUrl) const;

    QNetworkAccessManager *m_network = nullptr;
    QJsonObject m_account;
    QString m_key;
    QString m_provider;
    QString m_minecraftToken;

    QJsonArray m_skins;
    QJsonArray m_capes;

    QLabel *m_accountLabel = nullptr;
    QLabel *m_skinLabel = nullptr;
    QLabel *m_capeLabel = nullptr;
    QLabel *m_statusLabel = nullptr;
    QWidget *m_uploadRow = nullptr;
    QWidget *m_capesContainer = nullptr;
    QVBoxLayout *m_capesLayout = nullptr;
    QComboBox *m_modelCombo = nullptr;
    QPushButton *m_uploadBtn = nullptr;
    QPushButton *m_clearCapeBtn = nullptr;
    QPushButton *m_refreshBtn = nullptr;
    QPushButton *m_webBtn = nullptr;
    QPushButton *m_closeBtn = nullptr;
    bool m_busy = false;
    bool m_actionsAvailable = true;
};

#endif // STARLINGCLOUDSKINSDIALOG_H
