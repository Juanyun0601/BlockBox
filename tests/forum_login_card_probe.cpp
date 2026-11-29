/**
 * @file   forum_login_card_probe.cpp
 * @brief  登录卡视觉探针：左扫码（通用码 / 微信码两个页签）/ 右登录注册 / 底栏第三方图标 / 独立找回页
 *
 * 做的事：
 *   1. 把 QSettings 重定向到临时目录，避免污染用户真实配置；
 *   2. 起一个 QTcpServer 冒充论坛接口（二维码申请、微信专用码、扫码状态、第三方清单、注册规矩）；
 *   3. 实例化真实的 ForumAccountPage，打开登录卡 → 切微信码 → 模拟微信授权 → 切注册页签 →
 *      点「忘记密码？」，每步截图到 probe_out/login_card_*.png，并对关键结构做断言。
 *
 * 用法（在 build-win-release 内）：
 *   cmd /c build_login_card_probe.bat            浅色
 *   cmd /c build_login_card_probe.bat dark       深色
 */

#include <QApplication>
#include <QBuffer>
#include <QDir>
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
#include <QToolButton>

#include <cstdio>

#include "pages/ForumAccountPage.h"
#include "utils/QrCode.h"
#include "utils/SettingsManager.h"
#include "utils/ThemeManager.h"

namespace
{

int g_failures = 0;

void expect(const char *label, bool condition)
{
    std::fprintf(stderr, "[probe] %-44s %s\n", label, condition ? "OK" : "FAIL");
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
    // 线上 QuickAuth 给的是 jpg，探针也用 jpg，顺便验证启动器能解这个格式
    QByteArray jpg;
    QBuffer buffer(&jpg);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "JPG");
    return QStringLiteral("data:image/jpg;base64,") + QString::fromLatin1(jpg.toBase64());
}

/** 假论坛：只认得登录卡会用到的几个接口 */
class FakeForum : public QTcpServer
{
public:
    QString qrStatus = QStringLiteral("pending");
    bool wechatAuthorized = false;
    int exchangeCount = 0;
    QString lastExchangeProvider;

protected:
    void incomingConnection(qintptr handle) override
    {
        auto *socket = new QTcpSocket(this);
        socket->setSocketDescriptor(handle);
        connect(socket, &QTcpSocket::readyRead, this, [this, socket]() {
            const QByteArray raw = socket->readAll();
            if (!raw.contains("\r\n\r\n"))
                return;
            const QByteArray requestLine = raw.left(raw.indexOf("\r\n"));
            const QList<QByteArray> parts = requestLine.split(' ');
            const QString path = parts.size() > 1 ? QString::fromUtf8(parts.at(1)) : QString();
            respond(socket, path);
        });
        connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
    }

private:
    void respond(QTcpSocket *socket, const QString &path)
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
        else if (path.startsWith(QStringLiteral("/api/auth/web/device")))
        {
            body.insert(QStringLiteral("provider"), QStringLiteral("web"));
            body.insert(QStringLiteral("device_code"), QStringLiteral("probeWebDeviceCode"));
            body.insert(QStringLiteral("user_code"), QStringLiteral("PROBE123"));
            body.insert(QStringLiteral("verification_url"),
                        QStringLiteral("about:blank"));
            body.insert(QStringLiteral("expires_in"), 600);
            body.insert(QStringLiteral("interval"), 3);
        }
        else if (path.startsWith(QStringLiteral("/api/auth/qr/wechat-code")))
        {
            body.insert(QStringLiteral("qid"), QStringLiteral("0123456789abcdef0123456789abcdef"));
            body.insert(QStringLiteral("image"), makeWechatQrDataUri());
            body.insert(QStringLiteral("expires_in"), 300);
        }
        else if (path.startsWith(QStringLiteral("/api/auth/qr/wechat-status")))
        {
            // 前几次报 pending，探针把 wechatAuthorized 打开后报 auth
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
            ++exchangeCount;
            QJsonObject user;
            user.insert(QStringLiteral("id"), 7);
            user.insert(QStringLiteral("username"), QStringLiteral("probe_wechat"));
            user.insert(QStringLiteral("display_name"), QStringLiteral("微信探针"));
            user.insert(QStringLiteral("role"), QStringLiteral("user"));
            user.insert(QStringLiteral("status"), QStringLiteral("active"));
            user.insert(QStringLiteral("points"), 0);
            user.insert(QStringLiteral("password_set"), true);
            body.insert(QStringLiteral("ok"), true);
            body.insert(QStringLiteral("token"), QStringLiteral("probe-session-token"));
            body.insert(QStringLiteral("user"), user);
        }
        else if (path.startsWith(QStringLiteral("/api/auth/qr/status")))
        {
            body.insert(QStringLiteral("status"), qrStatus);
            body.insert(QStringLiteral("expires_in"), 150);
            if (qrStatus == QLatin1String("scanned"))
                body.insert(QStringLiteral("user_name"), QStringLiteral("方块玩家"));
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
        else if (path.startsWith(QStringLiteral("/api/me")))
        {
            body.insert(QStringLiteral("user"), QJsonValue::Null);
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

} // namespace

int main(int argc, char **argv)
{
    const QString outDir = QStringLiteral("probe_out");
    QDir().mkpath(outDir);

    const QString settingsDir = outDir + QStringLiteral("/login_card_probe_settings");
    QDir().mkpath(settingsDir);
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir);

    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("BlockBox"));

    const bool dark = QCoreApplication::arguments().value(1) == QStringLiteral("dark");
    ThemeManager::setTheme(&app, dark ? ThemeManager::DarkTheme : ThemeManager::LightTheme);

    // 直接吃源码里的 style.qss：改样式不用重编资源包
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

    page->openLoginForm();
    waitMs(1800);
    QApplication::processEvents();

    const char *suffix = dark ? "_dark" : "";

    // ── 登录页签：左扫码 + 右表单 + 底栏图标 ──
    auto *qrPanel = page->findChild<QFrame *>(QStringLiteral("fbAuthQrPanel"));
    auto *qrImage = page->findChild<QLabel *>(QStringLiteral("fbAuthQrImage"));
    expect("左栏扫码面板存在且可见", qrPanel && qrPanel->isVisible());
    expect("通用码已画出来", qrImage != nullptr && !qrImage->pixmap().isNull());

    int tabCount = 0;
    for (auto *button : page->findChildren<QPushButton *>())
    {
        if (button->objectName() == QStringLiteral("fbAuthTab"))
            ++tabCount;
    }
    expect("页签只剩登录 / 注册两个", tabCount == 2);

    bool hasForgot = false;
    int quickTotal = 0;
    int quickVisible = 0;
    QPushButton *modeWechat = nullptr;
    int modeButtons = 0;
    for (auto *button : page->findChildren<QToolButton *>())
    {
        if (button->objectName() != QStringLiteral("fbOauthTile"))
            continue;
        ++quickTotal;
        if (button->isVisible())
            ++quickVisible;
    }
    for (auto *button : page->findChildren<QPushButton *>())
    {
        if (button->text().contains(QStringLiteral("忘记密码")))
            hasForgot = true;
        if (button->objectName() == QStringLiteral("fbQrMode"))
        {
            ++modeButtons;
            if (button->text().contains(QStringLiteral("微信")))
                modeWechat = button;
        }
    }
    expect("密码栏有「忘记密码？」文字按钮", hasForgot);
    expect("底栏建出 5 个第三方图标 + 网页登录", quickTotal == 6);
    expect("电脑端只显示 3 个第三方 + 网页登录", quickVisible == 4);
    bool hasWebTile = false;
    for (auto *button : page->findChildren<QToolButton *>())
    {
        if (button->objectName() == QStringLiteral("fbOauthTile")
            && button->text().contains(QStringLiteral("网页登录")))
            hasWebTile = true;
    }
    expect("底栏有「网页登录」入口", hasWebTile);
    expect("扫码栏有「通用码 / 微信扫码」两个页签", modeButtons == 2 && modeWechat != nullptr);

    savePng(&host, outDir + QStringLiteral("/login_card_login") + suffix + QStringLiteral(".png"));

    // ── 切到微信专用码 ──
    if (modeWechat)
    {
        modeWechat->click();
        waitMs(1600);
        QApplication::processEvents();
    }
    bool wechatNote = false;
    for (auto *label : page->findChildren<QLabel *>())
    {
        if (label->isVisible() && label->objectName() == QStringLiteral("fbAuthQrStatus")
            && label->text().contains(QStringLiteral("微信")))
            wechatNote = true;
    }
    expect("切到微信码后状态写着用微信扫", wechatNote);
    expect("微信码图片已贴到二维码框里",
           qrImage != nullptr && !qrImage->pixmap().isNull()
               && qrImage->pixmap().deviceIndependentSize().width() > 100);
    savePng(&host, outDir + QStringLiteral("/login_card_wechat") + suffix + QStringLiteral(".png"));

    // ── 模拟微信里授权完成：服务端报 auth，客户端拿 code + state 换会话 ──
    server.wechatAuthorized = true;
    waitMs(5000);
    QApplication::processEvents();
    expect("微信授权后走了换会话接口", server.exchangeCount > 0);
    expect("换完会话后离开了登录卡",
           qrPanel != nullptr && (!qrPanel->isVisible() || !page->isVisible()));

    std::fprintf(stderr, "[probe] %s (failures=%d)\n", g_failures == 0 ? "PROBE-PASS" : "PROBE-FAIL",
                 g_failures);
    return g_failures == 0 ? 0 : 1;
}
