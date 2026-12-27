/**
 * @file   AddAccountPage.h
 * @brief  「添加角色」页：离线 / 微软正版 / 第三方三种方式添加游戏账户
 * @author BlockBox Team
 * @date   2026-11-15
 *
 * 以前这三种登录方式铺在经典账户管理页的「添加账户」整页表单里，
 * 后来收进一个弹窗；现在再回到整页：作为账户管理页的内层页，
 * 由角色页右上角的「添加角色」/ 空态按钮拉起，返回键回到角色页。
 */
#pragma once

#include <QList>
#include <QWidget>

class QComboBox;
class QLabel;
class QLineEdit;
class QProgressBar;
class QPushButton;
class QResizeEvent;
class QScrollArea;
class QShowEvent;
class QTabWidget;
class QVBoxLayout;
class WebLoginWindow;

class AddAccountPage : public QWidget
{
    Q_OBJECT

public:
    explicit AddAccountPage(QWidget *parent = nullptr);

    /** 进入页面：回到默认登录方式，清掉上一次填过的账号密码 */
    void open();

    /**
     * @brief 切到 Rust 版（Horizon）语境
     *
     * Rust 版的正版账号由 Horizon 官方启动器做设备码登录，方块盒子这边只负责
     * 把流程拉起来并显示验证码：打开这个开关后，「微软正版」那一页点按钮走的
     * 就是 Horizon 的登录，而不是方块盒子自己那条尚未开放的微软 OAuth。
     */
    void setRustMode(bool rust);
    bool isRustMode() const { return m_rustMode; }

    /**
     * @brief 直接进入第三方登录并预填认证服务器（万能拖入 authlib 链接时用）
     *
     * 服务器地址会先规范化；已经登记过的会直接选中，没有的会加进下拉框。
     * 传空字符串时只切到第三方页。
     */
    void openThirdPartyLogin(const QString &serverUrl = QString());

signals:
    /** 账户已经写进本地列表（携带账户名），调用方可据此刷新账户 / 角色页 */
    void accountAdded(const QString &accountName);

    /** Rust 版走 Horizon 官方登录成功（携带账号名），调用方可据此刷新顶栏与首页 */
    void rustAccountSignedIn(const QString &accountName);

    /** 安卓端 Rust 版：已向内置引擎添加或登录一个角色 */
    void starlingAccountAdded(const QString &accountName);

protected:
    void showEvent(QShowEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    void buildUi();
    /** 卡片宽度跟着窗口走：宽屏固定 560，窄屏（手机）收缩到可用宽度 */
    void updateColumnWidth();
    /** 按当前登录方式表单的实际高度收缩卡片，避免最短的表单留下大片空白 */
    void updateColumnHeight();
    /** 清空表单与临时状态（成功 / 失败提示、进度条、服务器连通徽标） */
    void resetForm();

    // ── Rust 版（Horizon）正版登录 ──
    /** 按 m_rustMode 调整「微软正版」页的文案与按钮 */
    void applyRustModeUi();
    /** 拉起 Horizon 官方设备码登录（再点一次可取消） */
    void startRustSignIn();
    void onRustSignInCode(const QString &url, const QString &code);
    void onRustSignInFinished(bool ok, const QString &message);
    /** 安卓端 Rust 版：走内置 Starling 账号而不是 Horizon 账号 */
    bool starlingAndroidMode() const;

    QWidget *m_page = nullptr;
    QWidget *m_column = nullptr;
    QLabel *m_titleLabel = nullptr;
    QLabel *m_subtitleLabel = nullptr;
    QTabWidget *m_tabs = nullptr;
    QScrollArea *m_scroll = nullptr;
    QList<QPushButton *> m_segButtons;

    // 离线
    QLineEdit *m_offlineNameEdit = nullptr;
    // 微软正版
    QPushButton *m_microsoftLoginBtn = nullptr;
    QProgressBar *m_microsoftProgress = nullptr;
    QLabel *m_microsoftStatus = nullptr;
    QLabel *m_microsoftHeroDesc = nullptr;
    QWidget *m_featureChipBar = nullptr;
    // 微软正版 - Rust 版（Horizon 设备码）
    QLabel *m_rustCodeLabel = nullptr;
    WebLoginWindow *m_rustLoginWindow = nullptr;
    bool m_rustMode = false;
    // 第三方
    QComboBox *m_serverCombo = nullptr;
    QLabel *m_serverPill = nullptr;
    QLineEdit *m_thirdPartyUserEdit = nullptr;
    QLineEdit *m_thirdPartyPasswordEdit = nullptr;
    QPushButton *m_thirdPartyLoginBtn = nullptr;
    QVBoxLayout *m_thirdPartyLayout = nullptr;
    QWidget *m_elyPanel = nullptr;
    QPushButton *m_elyLoginBtn = nullptr;
};
