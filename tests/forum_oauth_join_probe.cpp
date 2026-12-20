/**
 * @file   forum_oauth_join_probe.cpp
 * @brief  第三方登录「没有对应方块盒子账号 → 新页面（注册新账号 / 绑定现有账号）」界面探针
 *
 * 做的事：
 *   1. 把 QSettings 重定向到临时目录，避免污染用户真实配置；
 *   2. 起一个 QTcpServer 冒充论坛接口：微信专用码授权回来时返回 needs_account；
 *   3. 实例化真实的 ForumAccountPage，进登录卡 → 切微信码 → 微信授权完成，
 *      确认页面自动进入新页面，显示第三方昵称、建议用户名和两个选项；
 *   4. 先走「注册新账号」：校验非法用户名被拦下，再用建议用户名注册，确认页面登录成功；
 *   5. 退出登录再来一遍，走「绑定现有账号」：确认空密码被拦下，填正确信息后登录老账号。
 * 每步截图到 probe_out/oauth_join_*.png，并对关键结构做断言。
 *
 * 用法（先正常编译过主程序）：
 *   cmd /c tests\build_oauth_join_probe.bat
 *   probe_out\forum_oauth_join_probe.exe
 */

#include <QApplication>
#include <QBuffer>
#include <QDateTime>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QFrame>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <QTreeWidget>
#include <cstdio>

#include "pages/ForumAccountPage.h"
#include "utils/ForumAccountService.h"
#include "utils/QrCode.h"
#include "utils/SettingsManager.h"
#include "utils/ThemeManager.h"

namespace
{

int g_failures = 0;

void expect(const char *label, bool condition)
{
    std::fprintf(stderr, "[probe] %-48s %s\n", label, condition ? "OK" : "FAIL");
    if (!condition)
        ++g_failures;
}

void savePng(QWidget *widget, const QString &path)
{
    if (!widget)
        return;
    const QPixmap shot = widget->grab();
    const bool ok = shot.save(path);
    std::fprintf(stderr, "[probe] shot %s %dx%d %s\n", qUtf8Printable(path), shot.width(),
                 shot.height(), ok ? "ok" : "FAILED");
}

void waitMs(int ms)
{
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
}

bool waitUntil(const std::function<bool()> &predicate, int timeoutMs)
{
    const qint64 deadline = QDateTime::currentMSecsSinceEpoch() + timeoutMs;
    while (QDateTime::currentMSecsSinceEpoch() < deadline)
    {
        QApplication::processEvents(QEventLoop::AllEvents, 50);
        if (predicate())
            return true;
        waitMs(80);
    }
    QApplication::processEvents(QEventLoop::AllEvents, 50);
    return predicate();
}

QString makeWechatQrDataUri()
{
    QrCode::Style style;
    style.light = QColor(0xFFFFFF);
    style.dark = QColor(0x1A1A1A);
    style.moduleRadius = 0;
    style.eyeRadius = 0;
    QString error;
    const QImage image =
        QrCode::renderStyled(QStringLiteral("https://api.qauth.cn/oauth/wechat?qid=probe"), 300,
                             style, &error);
    QByteArray jpg;
    QBuffer buffer(&jpg);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "JPG");
    return QStringLiteral("data:image/jpg;base64,") + QString::fromLatin1(jpg.toBase64());
}

QJsonObject makeUser(int id, const QString &username, const QString &displayName)
{
    QJsonObject user;
    user.insert(QStringLiteral("id"), id);
    user.insert(QStringLiteral("username"), username);
    user.insert(QStringLiteral("display_name"), displayName);
    user.insert(QStringLiteral("role"), QStringLiteral("user"));
    user.insert(QStringLiteral("status"), QStringLiteral("active"));
    user.insert(QStringLiteral("points"), 0);
    user.insert(QStringLiteral("password_set"), true);
    user.insert(QStringLiteral("quiz_passed"), true);
    return user;
}

/** 假论坛：只认得新页面流程里会用到的接口 */
class FakeForum : public QTcpServer
{
public:
    bool wechatAuthorized = false;
    int wechatCodeCalls = 0;
    int sessionCalls = 0;
    int registerCalls = 0;
    int bindCalls = 0;
    int logoutCalls = 0;
    QJsonObject lastRegisterBody;
    QJsonObject lastBindBody;
    QJsonObject meUser;

protected:
    void incomingConnection(qintptr handle) override
    {
        auto *socket = new QTcpSocket(this);
        socket->setSocketDescriptor(handle);
        auto *buffer = new QByteArray();
        connect(socket, &QTcpSocket::readyRead, this, [this, socket, buffer]() {
            buffer->append(socket->readAll());
            const int headerEnd = buffer->indexOf("\r\n\r\n");
            if (headerEnd < 0)
                return;
            const QByteArray head = buffer->left(headerEnd);
            const QList<QByteArray> lines = head.split('\n');
            int contentLength = 0;
            for (int i = 1; i < lines.size(); ++i)
            {
                const QByteArray line = lines.at(i).trimmed();
                if (line.toLower().startsWith("content-length:"))
                    contentLength = line.mid(15).trimmed().toInt();
            }
            if (buffer->size() - (headerEnd + 4) < contentLength)
                return; // 请求体还没收全
            const QList<QByteArray> parts = lines.value(0).split(' ');
            const QString path = parts.size() > 1 ? QString::fromUtf8(parts.at(1)) : QString();
            const QByteArray body = buffer->mid(headerEnd + 4, contentLength);
            buffer->clear();
            respond(socket, path, QJsonDocument::fromJson(body).object());
        });
        connect(socket, &QTcpSocket::disconnected, socket, [socket, buffer]() {
            delete buffer;
            socket->deleteLater();
        });
    }

private:
    void respond(QTcpSocket *socket, const QString &path, const QJsonObject &requestBody)
    {
        QJsonObject body;
        if (path.startsWith(QStringLiteral("/api/auth/qr/create")))
        {
            body.insert(QStringLiteral("ticket"), QStringLiteral("probeTicket0123456789"));
            body.insert(QStringLiteral("scan_url"),
                        QStringLiteral("http://127.0.0.1:%1/qrlogin.html?t=probeTicket0123456789")
                            .arg(serverPort()));
            body.insert(QStringLiteral("expires_in"), 180);
        }
        else if (path.startsWith(QStringLiteral("/api/auth/qr/wechat-code")))
        {
            ++wechatCodeCalls;
            body.insert(QStringLiteral("qid"), QStringLiteral("0123456789abcdef0123456789abcdef"));
            body.insert(QStringLiteral("image"), makeWechatQrDataUri());
            body.insert(QStringLiteral("expires_in"), 300);
        }
        else if (path.startsWith(QStringLiteral("/api/auth/qr/wechat-status")))
        {
            if (wechatAuthorized)
            {
                body.insert(QStringLiteral("state"), QStringLiteral("auth"));
                body.insert(QStringLiteral("redirect"),
                            QStringLiteral("http://127.0.0.1:%1/oauth/callback/wechat?code=probeCode"
                                           "&state=probeState")
                                .arg(serverPort()));
            }
            else
            {
                body.insert(QStringLiteral("state"), QStringLiteral("pending"));
            }
        }
        else if (path.startsWith(QStringLiteral("/api/auth/oauth/session")))
        {
            ++sessionCalls;
            body.insert(QStringLiteral("ok"), true);
            body.insert(QStringLiteral("needs_account"), true);
            body.insert(QStringLiteral("pending_token"), QStringLiteral("probePendingToken"));
            body.insert(QStringLiteral("provider"), QStringLiteral("wechat"));
            body.insert(QStringLiteral("provider_name"), QStringLiteral("微信"));
            body.insert(QStringLiteral("display_name"), QStringLiteral("微信新玩家"));
            body.insert(QStringLiteral("username"), QStringLiteral("wx_newbie"));
            body.insert(QStringLiteral("avatar"), QString());
            body.insert(QStringLiteral("expires_in"), 900);
        }
        else if (path.startsWith(QStringLiteral("/api/auth/oauth/pending/register")))
        {
            ++registerCalls;
            lastRegisterBody = requestBody;
            meUser = makeUser(7, QStringLiteral("wx_newbie"), QStringLiteral("微信新玩家"));
            body.insert(QStringLiteral("ok"), true);
            body.insert(QStringLiteral("provider"), QStringLiteral("wechat"));
            body.insert(QStringLiteral("created"), true);
            body.insert(QStringLiteral("linked"), false);
            body.insert(QStringLiteral("next"), QStringLiteral("/"));
            body.insert(QStringLiteral("token"), QStringLiteral("probe-register-token"));
            body.insert(QStringLiteral("user"), meUser);
        }
        else if (path.startsWith(QStringLiteral("/api/auth/oauth/pending/bind")))
        {
            ++bindCalls;
            lastBindBody = requestBody;
            meUser = makeUser(2, QStringLiteral("alice"), QStringLiteral("Alice"));
            body.insert(QStringLiteral("ok"), true);
            body.insert(QStringLiteral("provider"), QStringLiteral("wechat"));
            body.insert(QStringLiteral("created"), false);
            body.insert(QStringLiteral("linked"), true);
            body.insert(QStringLiteral("next"), QStringLiteral("/"));
            body.insert(QStringLiteral("token"), QStringLiteral("probe-bind-token"));
            body.insert(QStringLiteral("user"), meUser);
        }
        else if (path.startsWith(QStringLiteral("/api/auth/oauth/providers")))
        {
            QJsonArray providers;
            const QList<QPair<QString, QString>> list = {
                {QStringLiteral("littleskin"), QStringLiteral("LittleSkin")},
                {QStringLiteral("github"), QStringLiteral("GitHub")},
                {QStringLiteral("shimu"), QStringLiteral("拾木空间")},
                {QStringLiteral("wechat"), QStringLiteral("微信")},
                {QStringLiteral("qq"), QStringLiteral("QQ")},
            };
            QJsonArray enabled;
            for (const auto &item : list)
            {
                QJsonObject provider;
                provider.insert(QStringLiteral("id"), item.first);
                provider.insert(QStringLiteral("name"), item.second);
                provider.insert(QStringLiteral("kind"), QStringLiteral("oauth2"));
                provider.insert(QStringLiteral("enabled"), true);
                providers.append(provider);
                enabled.append(item.first);
            }
            body.insert(QStringLiteral("providers"), providers);
            body.insert(QStringLiteral("enabled"), enabled);
        }
        else if (path.startsWith(QStringLiteral("/api/auth/register/policy")))
        {
            body.insert(QStringLiteral("email_required"), true);
            body.insert(QStringLiteral("register_open"), true);
        }
        else if (path.startsWith(QStringLiteral("/api/auth/logout")))
        {
            ++logoutCalls;
            meUser = QJsonObject();
            body.insert(QStringLiteral("ok"), true);
        }
        else if (path.startsWith(QStringLiteral("/api/me/oauth")))
        {
            body.insert(QStringLiteral("providers"), QJsonArray());
            body.insert(QStringLiteral("links"), QJsonArray());
        }
        else if (path.startsWith(QStringLiteral("/api/me")))
        {
            body.insert(QStringLiteral("user"), meUser.isEmpty() ? QJsonValue(QJsonValue::Null) : QJsonValue(meUser));
            body.insert(QStringLiteral("unread"), 0);
            body.insert(QStringLiteral("friend_unread"), 0);
            QJsonObject site;
            site.insert(QStringLiteral("site_name"), QStringLiteral("方块盒子论坛"));
            site.insert(QStringLiteral("register_email_required"), true);
            body.insert(QStringLiteral("site"), site);
        }

        const QByteArray payload = QJsonDocument(body).toJson(QJsonDocument::Compact);
        QByteArray response = "HTTP/1.1 200 OK\r\ncontent-type: application/json\r\n"
                              "content-length: ";
        response += QByteArray::number(payload.size());
        response += "\r\nconnection: close\r\n\r\n";
        response += payload;
        socket->write(response);
        socket->flush();
    }
};

// ── 探针里按可见性找控件的小工具 ──

QPushButton *visibleButton(QWidget *root, const QString &text)
{
    QPushButton *fallback = nullptr;
    for (QPushButton *button : root->findChildren<QPushButton *>())
    {
        if (!button->isVisible() || button->text() != text)
            continue;
        // 页签和提交按钮可能同名（例如「注册新账号」），优先取真正干活的按钮
        if (button->objectName() != QStringLiteral("fbAuthTab"))
            return button;
        if (!fallback)
            fallback = button;
    }
    return fallback;
}

QLineEdit *visibleEditByPlaceholder(QWidget *root, const QString &needle)
{
    for (QLineEdit *edit : root->findChildren<QLineEdit *>())
    {
        if (edit->isVisible() && edit->placeholderText().contains(needle))
            return edit;
    }
    return nullptr;
}

QLabel *visibleLabelWithObjectName(QWidget *root, const QString &objectName)
{
    for (QLabel *label : root->findChildren<QLabel *>())
    {
        if (label->isVisible() && label->objectName() == objectName)
            return label;
    }
    return nullptr;
}

bool joinVisible(QWidget *page)
{
    return visibleLabelWithObjectName(page, QStringLiteral("fbOauthIdentityName")) != nullptr;
}

} // namespace

int main(int argc, char **argv)
{
    const QString outDir = QStringLiteral("probe_out");
    QDir().mkpath(outDir);

    const QString settingsDir = outDir + QStringLiteral("/oauth_join_probe_settings");
    QDir().mkpath(settingsDir);
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir);

    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("BlockBox"));

    const bool dark = QCoreApplication::arguments().value(1) == QStringLiteral("dark");
    ThemeManager::setTheme(&app, dark ? ThemeManager::DarkTheme : ThemeManager::LightTheme);

    if (QFile styleFile(QStringLiteral("D:/BlockBox/C-BlockBox/styles/style.qss"));
        styleFile.open(QFile::ReadOnly))
    {
        app.setStyleSheet(ThemeManager::instance()->resolveTokens(
            QString::fromUtf8(styleFile.readAll())));
    }

    FakeForum server;
    if (!server.listen(QHostAddress::LocalHost, 0))
    {
        std::fprintf(stderr, "cannot listen\n");
        return 2;
    }
    const QString base = QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort());
    SettingsManager::instance()->setForumBaseUrl(base);

    QWidget host;
    host.resize(1180, 900);
    host.setObjectName(QStringLiteral("probeHost"));
    auto *page = new ForumAccountPage(&host);
    page->resize(host.size());
    host.show();
    QApplication::processEvents();

    const char *suffix = dark ? "_dark" : "";

    auto enterWechatQr = [&]() -> bool {
        page->openLoginForm();
        waitUntil([&]() {
            for (QPushButton *button : page->findChildren<QPushButton *>())
            {
                if (button->objectName() == QStringLiteral("fbQrMode") && button->isVisible()
                    && button->text().contains(QStringLiteral("微信")))
                    return true;
            }
            return false;
        }, 4000);
        for (QPushButton *button : page->findChildren<QPushButton *>())
        {
            if (button->objectName() == QStringLiteral("fbQrMode") && button->isVisible()
                && button->text().contains(QStringLiteral("微信")))
            {
                button->click();
                break;
            }
        }
        // 等微信专用码与状态轮询都开始跑起来，再模拟微信里点了授权
        const int before = server.wechatCodeCalls;
        const bool ready = waitUntil([&]() { return server.wechatCodeCalls > before; }, 4000);
        if (!ready)
            return false;
        server.wechatAuthorized = true;
        return waitUntil([&]() { return joinVisible(page); }, 6000);
    };

    // ════════════════ 第一次：注册新账号 ════════════════
    const bool firstJoined = enterWechatQr();
    expect("微信授权后进入「注册新账号 / 绑定现有账号」新页面", firstJoined && server.sessionCalls > 0);

    if (firstJoined)
    {
        waitMs(200);
        QApplication::processEvents();

        QLabel *identityName = visibleLabelWithObjectName(page, QStringLiteral("fbOauthIdentityName"));
        QLabel *identityMeta = visibleLabelWithObjectName(page, QStringLiteral("fbOauthIdentityMeta"));
        expect("新页面显示第三方昵称", identityName && identityName->text().contains(QStringLiteral("微信新玩家")));
        expect("新页面显示第三方名称和建议用户名",
               identityMeta && identityMeta->text().contains(QStringLiteral("微信"))
                   && identityMeta->text().contains(QStringLiteral("wx_newbie")));

        int joinTabs = 0;
        bool hasRegisterTab = false;
        bool hasBindTab = false;
        for (QPushButton *button : page->findChildren<QPushButton *>())
        {
            if (button->objectName() == QStringLiteral("fbAuthTab") && button->isVisible())
            {
                ++joinTabs;
                if (button->text() == QStringLiteral("注册新账号"))
                    hasRegisterTab = true;
                if (button->text() == QStringLiteral("绑定现有账号"))
                    hasBindTab = true;
            }
        }
        expect("新页面有「注册新账号 / 绑定现有账号」两个页签",
               joinTabs == 2 && hasRegisterTab && hasBindTab);

        QLineEdit *regName = visibleEditByPlaceholder(page, QStringLiteral("2–20 位"));
        QLineEdit *regPassword = visibleEditByPlaceholder(page, QStringLiteral("设置密码"));
        QLineEdit *regConfirm = visibleEditByPlaceholder(page, QStringLiteral("再输一次"));
        expect("注册页签带出建议用户名", regName && regName->text() == QStringLiteral("wx_newbie"));
        expect("注册页签有密码和确认密码两栏", regPassword != nullptr && regConfirm != nullptr);
        QLabel *pwStrengthLabel = visibleLabelWithObjectName(page, QStringLiteral("fbPwStrengthLabel"));
        expect("注册页签有密码强度条", pwStrengthLabel && pwStrengthLabel->text() == QStringLiteral("强度"));
        QPushButton *registerBtn = visibleButton(page, QStringLiteral("注册新账号"));
        expect("注册页签有「注册新账号」按钮", registerBtn != nullptr);

        savePng(&host, outDir + QStringLiteral("/oauth_join_register") + suffix + QStringLiteral(".png"));

        // 非法用户名：纯数字直接拦下，不发请求
        if (regName && regPassword && regConfirm && registerBtn)
        {
            regName->setText(QStringLiteral("123456"));
            registerBtn->click();
            waitMs(150);
            QApplication::processEvents();
            QLabel *error = visibleLabelWithObjectName(page, QStringLiteral("fbError"));
            expect("纯数字用户名被拦下", error && error->text().contains(QStringLiteral("纯数字"))
                                           && server.registerCalls == 0);

            // 密码必须设置并确认：没填 / 太短 / 两次不一样都拦下
            regName->setText(QStringLiteral("wx_newbie"));
            regPassword->clear();
            regConfirm->clear();
            registerBtn->click();
            waitMs(150);
            QApplication::processEvents();
            error = visibleLabelWithObjectName(page, QStringLiteral("fbError"));
            expect("没设置密码被拦下", error && error->text().contains(QStringLiteral("密码"))
                                         && server.registerCalls == 0);

            regPassword->setText(QStringLiteral("12345"));
            regConfirm->setText(QStringLiteral("12345"));
            registerBtn->click();
            waitMs(150);
            QApplication::processEvents();
            error = visibleLabelWithObjectName(page, QStringLiteral("fbError"));
            expect("密码少于 6 位被拦下", error && error->text().contains(QStringLiteral("至少 6 位"))
                                           && server.registerCalls == 0);

            regPassword->setText(QStringLiteral("123456"));
            regConfirm->setText(QStringLiteral("123456"));
            waitMs(120);
            QApplication::processEvents();
            expect("弱密码显示强度「弱」",
                   pwStrengthLabel && pwStrengthLabel->text() == QStringLiteral("弱"));
            registerBtn->click();
            waitMs(150);
            QApplication::processEvents();
            error = visibleLabelWithObjectName(page, QStringLiteral("fbError"));
            expect("弱密码被拦下", error && error->text().contains(QStringLiteral("强度"))
                                       && server.registerCalls == 0);

            regPassword->setText(QStringLiteral("wxpass123"));
            regConfirm->setText(QStringLiteral("wxpass124"));
            registerBtn->click();
            waitMs(150);
            QApplication::processEvents();
            error = visibleLabelWithObjectName(page, QStringLiteral("fbError"));
            expect("两次密码不一致被拦下", error && error->text().contains(QStringLiteral("不一样"))
                                             && server.registerCalls == 0);

            regConfirm->setText(QStringLiteral("wxpass123"));
            waitMs(120);
            QApplication::processEvents();
            expect("够格的密码显示强度「一般」",
                   pwStrengthLabel && pwStrengthLabel->text() == QStringLiteral("一般"));
            registerBtn->click();
            expect("点了注册后走到注册接口",
                   waitUntil([&]() { return server.registerCalls > 0; }, 4000));
            expect("注册请求带上待办令牌、建议用户名和确认过的密码",
                   server.lastRegisterBody.value(QStringLiteral("token")).toString()
                           == QStringLiteral("probePendingToken")
                       && server.lastRegisterBody.value(QStringLiteral("username")).toString()
                              == QStringLiteral("wx_newbie")
                       && server.lastRegisterBody.value(QStringLiteral("password")).toString()
                              == QStringLiteral("wxpass123")
                       && server.lastRegisterBody.value(QStringLiteral("confirm_password")).toString()
                              == QStringLiteral("wxpass123"));
            expect("注册成功后离开新页面、回到账号总览",
                   waitUntil([&]() { return !joinVisible(page); }, 4000));
            QLabel *nameLabel = visibleLabelWithObjectName(page, QStringLiteral("fbName"));
            expect("登录后的资料卡显示新账号昵称",
                   nameLabel && nameLabel->text().contains(QStringLiteral("微信新玩家")));
            savePng(&host, outDir + QStringLiteral("/oauth_join_registered") + suffix + QStringLiteral(".png"));
        }
    }

    // ════════════════ 第二次：绑定现有账号 ════════════════
    ForumAccountService::instance()->logout();
    waitUntil([&]() { return server.logoutCalls > 0 && !ForumAccountService::instance()->isLoggedIn(); }, 4000);
    waitMs(300);
    server.wechatAuthorized = false;
    const bool secondJoined = enterWechatQr();
    expect("退出后再授权，仍会进入新页面", secondJoined);

    if (secondJoined)
    {
        waitMs(200);
        QApplication::processEvents();

        QPushButton *bindTab = visibleButton(page, QStringLiteral("绑定现有账号"));
        expect("新页面有「绑定现有账号」页签", bindTab != nullptr);
        if (bindTab)
        {
            bindTab->click();
            waitMs(150);
            QApplication::processEvents();
        }
        QLineEdit *bindName = visibleEditByPlaceholder(page, QStringLiteral("已有账号的用户名"));
        QLineEdit *bindPassword = visibleEditByPlaceholder(page, QStringLiteral("已有账号的密码"));
        QPushButton *bindBtn = visibleButton(page, QStringLiteral("绑定并登录"));
        expect("绑定页签有用户名、密码和「绑定并登录」按钮",
               bindName != nullptr && bindPassword != nullptr && bindBtn != nullptr);
        expect("切到绑定后注册面板收起", visibleEditByPlaceholder(page, QStringLiteral("2–20 位")) == nullptr);

        savePng(&host, outDir + QStringLiteral("/oauth_join_bind") + suffix + QStringLiteral(".png"));

        if (bindName && bindPassword && bindBtn)
        {
            bindName->setText(QStringLiteral("alice"));
            bindPassword->clear();
            bindBtn->click();
            waitMs(150);
            QApplication::processEvents();
            QLabel *error = visibleLabelWithObjectName(page, QStringLiteral("fbError"));
            expect("没填密码被拦下", error && error->text().contains(QStringLiteral("密码"))
                                       && server.bindCalls == 0);

            bindPassword->setText(QStringLiteral("alice-pass"));
            bindBtn->click();
            expect("点了绑定后走到绑定接口", waitUntil([&]() { return server.bindCalls > 0; }, 4000));
            expect("绑定请求带上待办令牌和输入的账号密码",
                   server.lastBindBody.value(QStringLiteral("token")).toString()
                           == QStringLiteral("probePendingToken")
                       && server.lastBindBody.value(QStringLiteral("username")).toString()
                              == QStringLiteral("alice")
                       && server.lastBindBody.value(QStringLiteral("password")).toString()
                              == QStringLiteral("alice-pass"));
            expect("绑定成功后离开新页面、回到账号总览",
                   waitUntil([&]() { return !joinVisible(page); }, 4000));
            QLabel *nameLabel = visibleLabelWithObjectName(page, QStringLiteral("fbName"));
            expect("登录后的资料卡显示老账号昵称",
                   nameLabel && nameLabel->text().contains(QStringLiteral("Alice")));
            savePng(&host, outDir + QStringLiteral("/oauth_join_bound") + suffix + QStringLiteral(".png"));
        }
    }

    std::fprintf(stderr, "[probe] %s (failures=%d)\n", g_failures == 0 ? "PROBE-PASS" : "PROBE-FAIL",
                 g_failures);
    return g_failures == 0 ? 0 : 1;
}
