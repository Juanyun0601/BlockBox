/**
 * @file   StarlingAccountsPage.h
 * @brief  安卓端内置 Rust 版（Starling/Sunrise）账户管理页
 * @author BlockBox Team
 * @date   2026-12-26
 *
 * 读取内置引擎的 accounts.json：以角色卡片展示微软正版 / Ely.by / 离线角色，
 * 点卡片切换当前角色，或通过添加角色面板登录正版账号、添加离线角色。
 * 正版登录和令牌仍由引擎的 Keystore 保管。
 */

#ifndef STARLINGACCOUNTSPAGE_H
#define STARLINGACCOUNTSPAGE_H

#include <QHash>
#include <QImage>
#include <QPixmap>
#include <QSet>
#include <QShowEvent>
#include <QWidget>

class QLabel;
class QLineEdit;
class MasonryLayout;
class QNetworkAccessManager;
class QPushButton;
class QWidget;

class StarlingAccountsPage : public QWidget
{
    Q_OBJECT

public:
    explicit StarlingAccountsPage(QWidget *parent = nullptr, bool embedded = false);

    void refresh();

signals:
    /** 想要打开 Rust 版的皮肤页 */
    void skinsRequested();
    /** 打开方块盒子账户：login 为 true 时直接进入登录 / 注册 */
    void blockBoxAccountRequested(bool login);
    /** 打开方块盒子账户管理的其它页签（内容/消息/钱包/游玩/账号设置） */
    void blockBoxAccountSectionRequested(int group);
    /** 角色列表变化（切换 / 添加 / 删除 / 登录） */
    void accountsChanged();
    /** 嵌在电脑端账户管理页里时，请求打开同一个「添加角色」页 */
    void addRoleRequested();

protected:
    void showEvent(QShowEvent *event) override;

private:
    void rebuildList();
    void selectAccount(const QString &key);
    void addOfflineAccount();
    void removeOfflineAccount(const QString &name);
    void toggleAddPanel();
    void applyTheme();
    void refreshBlockBoxAccount();

    QPixmap renderCover(const QImage &skin, int width, int height) const;
    void startRemoteSkin(const QString &key, const QString &url);
    void updateCover(const QString &key, const QImage &skin);

    MasonryLayout *m_cardsLayout = nullptr;
    QWidget *m_cardsContainer = nullptr;
    QWidget *m_addPanel = nullptr;
    QLineEdit *m_nameEdit = nullptr;
    QLabel *m_currentLabel = nullptr;
    QLabel *m_blockBoxStatus = nullptr;
    QLabel *m_blockBoxAvatar = nullptr;
    QPushButton *m_blockBoxButton = nullptr;
    QNetworkAccessManager *m_network = nullptr;
    QHash<QString, QLabel *> m_coverLabels;
    QHash<QString, QImage> m_skinCache;
    QSet<QString> m_pendingSkins;
    bool m_embedded = false;
};

#endif // STARLINGACCOUNTSPAGE_H
