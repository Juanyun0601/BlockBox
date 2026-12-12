/**
 * @file   onboarding_visual_probe.cpp
 * @brief  新手引导窗轻量视觉探针：不依赖 MainWindow，直接渲染 OnboardingWizard
 *
 * 重点覆盖登录步骤的三种表单（登录 / 注册 / 找回密码）：
 *   - 浅色、深色各走一遍，截 07 登录 / 08 注册 / 09 找回密码；
 *   - 断言两个页签、密码栏的「忘记密码？」、注册多出的确认密码 / 邮箱 / 验证码、
 *     找回表单的字段，以及空表单提交时的本地校验提示。
 * 另外覆盖新增的「使用协议」步骤：未勾选同意时「下一步」不可用、「跳过引导」不出现。
 *
 * 论坛接口用本地假服务端顶着（二维码申请 / 扫码状态 / 注册规矩），
 * QSettings 也重定向到临时目录，避免吃到本机真实的登录态。
 */
#include "pages/OnboardingWizard.h"
#include "utils/ForumAccountService.h"
#include "utils/SettingsManager.h"
#include "utils/ThemeManager.h"

#include <QApplication>
#include <QCheckBox>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMetaObject>
#include <QPushButton>
#include <QSettings>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <QWidget>

#include <cstdio>

namespace {

int g_failures = 0;

void expect(const char *label, bool condition)
{
    fprintf(stderr, "[probe] %-46s %s\n", label, condition ? "OK" : "FAIL");
    fflush(stderr);
    if (!condition)
        ++g_failures;
}

void stderrMessageHandler(QtMsgType type, const QMessageLogContext &ctx, const QString &msg)
{
    Q_UNUSED(ctx)
    if (msg.contains(QStringLiteral("Could not parse")))
        fprintf(stderr, "[qss-err] %s\n", msg.toLocal8Bit().constData());
    const char *tag = "[info ]";
    if (type == QtWarningMsg) tag = "[warn ]";
    else if (type == QtCriticalMsg || type == QtFatalMsg) tag = "[crit ]";
    fprintf(stderr, "%s %s\n", tag, msg.toLocal8Bit().constData());
    fflush(stderr);
}

bool grab(QWidget *w, const QString &path)
{
    if (!w) return false;
    const bool ok = w->grab().save(path);
    fprintf(stderr, "[%s] %s\n", ok ? "ok" : "FAIL", path.toLocal8Bit().constData());
    fflush(stderr);
    return ok;
}

void settle(QWidget *w, int ms = 150)
{
    QElapsedTimer t;
    t.start();
    while (t.elapsed() < ms) {
        QApplication::processEvents(QEventLoop::AllEvents, 20);
        if (w) w->repaint();
    }
}

void invoke(OnboardingWizard *wiz, const char *slot)
{
    QMetaObject::invokeMethod(wiz, slot, Qt::DirectConnection);
}

/** 底部导航里的按钮（完成页也有 obwBtnPrimary，按 objectName 找会先撞到它） */
QPushButton *footerButton(QWidget *wiz, const QString &objectName)
{
    const QList<QPushButton *> buttons = wiz->findChildren<QPushButton *>(objectName);
    for (QPushButton *button : buttons) {
        if (button->parentWidget()
            && button->parentWidget()->objectName() == QStringLiteral("obwFooter"))
            return button;
    }
    return nullptr;
}

/** 假论坛：只认得新手引导登录步骤会用到的几个接口 */
class FakeForum : public QTcpServer
{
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
        // 登录 / 注册 / 重设成功都要下发会话 Cookie，启动器才认这条会话
        bool withSessionCookie = false;
        auto makeUser = []() {
            QJsonObject user;
            user.insert(QStringLiteral("id"), 7);
            user.insert(QStringLiteral("username"), QStringLiteral("probe_user"));
            user.insert(QStringLiteral("display_name"), QStringLiteral("探针玩家"));
            user.insert(QStringLiteral("role"), QStringLiteral("user"));
            user.insert(QStringLiteral("status"), QStringLiteral("active"));
            user.insert(QStringLiteral("points"), 0);
            user.insert(QStringLiteral("password_set"), true);
            return user;
        };

        if (path.startsWith(QStringLiteral("/api/auth/qr/create"))) {
            body.insert(QStringLiteral("ticket"), QStringLiteral("probeTicket0123456789"));
            body.insert(QStringLiteral("scan_url"),
                        QStringLiteral("http://127.0.0.1:%1/qrlogin.html?t=probeTicket0123456789")
                            .arg(serverPort()));
            body.insert(QStringLiteral("expires_in"), 180);
        } else if (path.startsWith(QStringLiteral("/api/auth/qr/status"))) {
            body.insert(QStringLiteral("status"), QStringLiteral("pending"));
            body.insert(QStringLiteral("expires_in"), 150);
        } else if (path.startsWith(QStringLiteral("/api/auth/register/policy"))) {
            body.insert(QStringLiteral("email_required"), true);
            body.insert(QStringLiteral("register_open"), true);
        } else if (path.startsWith(QStringLiteral("/api/auth/register/code"))) {
            body.insert(QStringLiteral("ok"), true);
            body.insert(QStringLiteral("expires_in"), 600);
        } else if (path.startsWith(QStringLiteral("/api/auth/register"))) {
            body.insert(QStringLiteral("ok"), true);
            body.insert(QStringLiteral("user"), makeUser());
            withSessionCookie = true;
        } else if (path.startsWith(QStringLiteral("/api/auth/recover/code"))) {
            body.insert(QStringLiteral("ok"), true);
            body.insert(QStringLiteral("expires_in"), 600);
            body.insert(QStringLiteral("username"), QStringLiteral("probe_user"));
        } else if (path.startsWith(QStringLiteral("/api/auth/recover/reset"))) {
            body.insert(QStringLiteral("ok"), true);
            body.insert(QStringLiteral("user"), makeUser());
            withSessionCookie = true;
        } else if (path.startsWith(QStringLiteral("/api/auth/logout"))) {
            body.insert(QStringLiteral("ok"), true);
        } else if (path.startsWith(QStringLiteral("/api/me"))) {
            body.insert(QStringLiteral("user"), QJsonValue::Null);
            body.insert(QStringLiteral("unread"), 0);
            QJsonObject site;
            site.insert(QStringLiteral("site_name"), QStringLiteral("方块盒子论坛"));
            site.insert(QStringLiteral("register_email_required"), true);
            body.insert(QStringLiteral("site"), site);
        }

        const QByteArray payload = QJsonDocument(body).toJson(QJsonDocument::Compact);
        QByteArray response = "HTTP/1.1 200 OK\r\ncontent-type: application/json\r\n"
                              "content-length: ";
        response += QByteArray::number(payload.size());
        if (withSessionCookie)
            response += "\r\nset-cookie: bbf_sid=probe-session-token; Path=/";
        response += "\r\nconnection: close\r\n\r\n";
        response += payload;
        socket->write(response);
        socket->flush();
    }
};

QPushButton *findButtonByText(QWidget *root, const QString &needle, const QString &objectName)
{
    for (auto *button : root->findChildren<QPushButton *>()) {
        if (!objectName.isEmpty() && button->objectName() != objectName)
            continue;
        if (button->text().contains(needle))
            return button;
    }
    return nullptr;
}

QLineEdit *findEditByPlaceholder(QWidget *root, const QString &needle)
{
    for (auto *edit : root->findChildren<QLineEdit *>()) {
        if (edit->placeholderText().contains(needle))
            return edit;
    }
    return nullptr;
}

/** 只认当前可见的输入框：注册 / 找回共用同一批占位文案，靠可见性区分 */
QLineEdit *findVisibleEditByPlaceholder(QWidget *root, const QString &needle)
{
    for (auto *edit : root->findChildren<QLineEdit *>()) {
        if (edit->isVisible() && edit->placeholderText().contains(needle))
            return edit;
    }
    return nullptr;
}

/** 登录成功 / 注册成功 / 重设成功后，登录卡应换成「已登录」那一套 */
bool loggedInCardShown(QWidget *root)
{
    for (auto *label : root->findChildren<QLabel *>()) {
        if (label->isVisible() && label->text().contains(QStringLiteral("已登录账号")))
            return true;
    }
    return false;
}

QPushButton *findVisibleButtonByText(QWidget *root, const QString &needle)
{
    for (auto *button : root->findChildren<QPushButton *>()) {
        if (button->isVisible() && button->text().contains(needle))
            return button;
    }
    return nullptr;
}

QLabel *findVisibleError(QWidget *root, const QString &needle)
{
    for (auto *label : root->findChildren<QLabel *>()) {
        if (label->objectName() != QStringLiteral("fbError") || !label->isVisible())
            continue;
        if (label->text().contains(needle))
            return label;
    }
    return nullptr;
}

/** 走到登录步骤（手动填写流程）：语言 → 协议 → 引导 → 账户 → Java → 文件夹 → 样式
 *  @param atAgreementStep 为 true 时表示已经停在使用协议页，不用再点一次「下一步」 */
void gotoLoginStep(OnboardingWizard *wiz, bool atAgreementStep = false)
{
    // 第一步语言，第二步是使用协议：先勾选同意，再一路「下一步」到底
    if (!atAgreementStep) {
        invoke(wiz, "onNextClicked");
        settle(wiz, 120);
    }
    if (QCheckBox *agree = wiz->findChild<QCheckBox *>(QStringLiteral("obwAgreementCheck"))) {
        agree->setChecked(true);
        settle(wiz, 120);
    }
    for (int i = 0; i < 6; ++i) {
        invoke(wiz, "onNextClicked");
        settle(wiz, 120);
    }
    settle(wiz, 220);
}

/** 登录步骤的三套表单：截图 + 结构断言（浅色 / 深色共用） */
void checkLoginPanes(OnboardingWizard *wiz, const QString &outDir, const QString &suffix)
{
    grab(wiz, outDir + QStringLiteral("/07_login") + suffix + QStringLiteral(".png"));

    QPushButton *tabLogin = nullptr;
    QPushButton *tabRegister = nullptr;
    for (auto *button : wiz->findChildren<QPushButton *>()) {
        if (button->objectName() != QStringLiteral("fbAuthTab"))
            continue;
        if (button->text().contains(QStringLiteral("注册")))
            tabRegister = button;
        else if (button->text().contains(QStringLiteral("登录")))
            tabLogin = button;
    }
    expect("登录卡有「登录 / 注册」两个页签", tabLogin && tabRegister);
    expect("默认停在登录页签", tabLogin && tabLogin->isChecked());

    QPushButton *forgot = findButtonByText(wiz, QStringLiteral("忘记密码"), QString());
    expect("密码栏右侧有「忘记密码？」", forgot && forgot->isVisible());
    QLineEdit *confirmEdit = findEditByPlaceholder(wiz, QStringLiteral("再输一次"));
    QLineEdit *mailEdit = findEditByPlaceholder(wiz, QStringLiteral("要收验证码"));
    expect("登录时看不到确认密码栏", confirmEdit != nullptr && !confirmEdit->isVisible());
    expect("登录时看不到邮箱栏", mailEdit != nullptr && !mailEdit->isVisible());

    // ── 注册页签：确认密码 + 密码强度 + 邮箱 + 验证码 ──
    if (tabRegister) {
        tabRegister->click();
        settle(wiz, 220);
    }
    expect("切到注册页签", tabRegister && tabRegister->isChecked());
    expect("注册露出确认密码栏", confirmEdit && confirmEdit->isVisible());
    expect("注册露出邮箱栏", mailEdit && mailEdit->isVisible());
    expect("注册露出邮箱验证码栏",
           findEditByPlaceholder(wiz, QStringLiteral("6 位验证码")) != nullptr
               && findEditByPlaceholder(wiz, QStringLiteral("6 位验证码"))->isVisible());
    expect("注册时「忘记密码？」收起", forgot && !forgot->isVisible());
    expect("注册页签下提交按钮写「注册并登录」",
           findButtonByText(wiz, QStringLiteral("注册并登录"), QStringLiteral("fbPrimaryBlock"))
               != nullptr);

    // 密码强度：输入一个像样的密码，四段小条应点亮并按等级换文字
    if (QLineEdit *pass = findEditByPlaceholder(wiz, QStringLiteral("至少 6 位"))) {
        pass->setText(QStringLiteral("BlockBox#2026"));
        settle(wiz, 160);
    }
    int litSegments = 0;
    for (auto *seg : wiz->findChildren<QFrame *>(QStringLiteral("fbPwSeg"))) {
        if (seg->property("on").toBool())
            ++litSegments;
    }
    expect("密码强度小条跟着密码点亮", litSegments >= 3);
    grab(wiz, outDir + QStringLiteral("/08_register") + suffix + QStringLiteral(".png"));

    // 空表单提交：本地校验先挡一道，错误条要显示出来
    if (auto *submit =
            findButtonByText(wiz, QStringLiteral("注册并登录"), QStringLiteral("fbPrimaryBlock"))) {
        if (QLineEdit *name = findEditByPlaceholder(wiz, QStringLiteral("中文、字母、数字"))) {
            name->clear();
            settle(wiz, 60);
        }
        submit->click();
        settle(wiz, 120);
    }
    expect("注册空表单先提示填用户名",
           findVisibleError(wiz, QStringLiteral("请输入用户名")) != nullptr);

    // ── 忘记密码：换到找回表单，页签与扫码栏收起 ──
    // 「忘记密码？」在注册页签下是收起的，先回登录页签再点
    if (tabLogin) {
        tabLogin->click();
        settle(wiz, 160);
    }
    if (forgot) {
        forgot->click();
        settle(wiz, 220);
    }
    expect("找回密码露出新密码栏",
           findEditByPlaceholder(wiz, QStringLiteral("设置新密码")) != nullptr
               && findEditByPlaceholder(wiz, QStringLiteral("设置新密码"))->isVisible());
    expect("找回密码露出注册邮箱栏",
           findEditByPlaceholder(wiz, QStringLiteral("注册账号时填的那个邮箱"))->isVisible());
    expect("找回密码时「登录 / 注册」页签收起", !tabRegister->isVisible());
    auto *qrPanel = wiz->findChild<QFrame *>(QStringLiteral("fbAuthQrPanel"));
    expect("找回密码时左栏扫码收起", qrPanel && !qrPanel->isVisible());
    grab(wiz, outDir + QStringLiteral("/09_recover") + suffix + QStringLiteral(".png"));

    if (auto *recSubmit =
            findButtonByText(wiz, QStringLiteral("重设密码并登录"), QStringLiteral("fbPrimaryBlock"))) {
        recSubmit->click();
        settle(wiz, 120);
    }
    expect("找回空表单先提示填注册邮箱",
           findVisibleError(wiz, QStringLiteral("请填写注册时用的邮箱")) != nullptr);

    // ── 返回登录：页签与扫码栏回来 ──
    if (auto *back = findButtonByText(wiz, QStringLiteral("返回登录"), QString())) {
        back->click();
        settle(wiz, 180);
    }
    expect("「返回登录」回到登录页签", tabLogin && tabLogin->isChecked() && tabLogin->isVisible());
    expect("回到登录后扫码栏重新露出", qrPanel && qrPanel->isVisible());
}

/** 端到端：找回密码走通（发验证码 → 填码 → 重设 → 直接登录） */
void runRecoverFlow(QWidget *wiz)
{
    if (auto *forgot = findVisibleButtonByText(wiz, QStringLiteral("忘记密码"))) {
        forgot->click();
        settle(wiz, 200);
    }

    QLineEdit *mail = findVisibleEditByPlaceholder(wiz, QStringLiteral("注册账号时填的那个邮箱"));
    expect("找回：注册邮箱栏可见", mail != nullptr);
    if (mail)
        mail->setText(QStringLiteral("probe@example.com"));

    if (auto *send = findVisibleButtonByText(wiz, QStringLiteral("发送验证码"))) {
        send->click();
        settle(wiz, 700);
    }
    expect("找回：发码后进入 60 秒重发冷却",
           findVisibleButtonByText(wiz, QStringLiteral("重新发送")) != nullptr);

    if (auto *code = findVisibleEditByPlaceholder(wiz, QStringLiteral("6 位验证码")))
        code->setText(QStringLiteral("123456"));
    if (auto *pass = findVisibleEditByPlaceholder(wiz, QStringLiteral("设置新密码")))
        pass->setText(QStringLiteral("Probe#2026abc"));
    if (auto *confirm = findVisibleEditByPlaceholder(wiz, QStringLiteral("再输一次")))
        confirm->setText(QStringLiteral("Probe#2026abc"));
    settle(wiz, 120);

    if (auto *submit = findButtonByText(wiz, QStringLiteral("重设密码并登录"),
                                        QStringLiteral("fbPrimaryBlock"))) {
        submit->click();
        settle(wiz, 1200);
    }
    expect("找回密码成功后登录卡换成「已登录」", loggedInCardShown(wiz));
}

/** 端到端：注册走通（邮箱验证码 → 注册并登录） */
void runRegisterFlow(QWidget *wiz)
{
    if (auto *tab = findButtonByText(wiz, QStringLiteral("注册"), QStringLiteral("fbAuthTab"))) {
        tab->click();
        settle(wiz, 200);
    }

    if (auto *name = findVisibleEditByPlaceholder(wiz, QStringLiteral("中文、字母、数字")))
        name->setText(QStringLiteral("probe_register"));
    if (auto *pass = findVisibleEditByPlaceholder(wiz, QStringLiteral("至少 6 位")))
        pass->setText(QStringLiteral("Probe#2026abc"));
    if (auto *confirm = findVisibleEditByPlaceholder(wiz, QStringLiteral("再输一次")))
        confirm->setText(QStringLiteral("Probe#2026abc"));
    if (auto *mail = findVisibleEditByPlaceholder(wiz, QStringLiteral("要收验证码")))
        mail->setText(QStringLiteral("probe@example.com"));
    settle(wiz, 120);

    if (auto *send = findVisibleButtonByText(wiz, QStringLiteral("发送验证码"))) {
        send->click();
        settle(wiz, 700);
    }
    if (auto *code = findVisibleEditByPlaceholder(wiz, QStringLiteral("6 位验证码")))
        code->setText(QStringLiteral("654321"));
    settle(wiz, 120);

    if (auto *submit = findButtonByText(wiz, QStringLiteral("注册并登录"),
                                        QStringLiteral("fbPrimaryBlock"))) {
        submit->click();
        settle(wiz, 1200);
    }
    expect("注册成功后登录卡换成「已登录」", loggedInCardShown(wiz));
}

} // namespace

int main(int argc, char *argv[])
{
    qInstallMessageHandler(stderrMessageHandler);

    const QString outDir = QStringLiteral("D:/BlockBox/_out/onboarding_probe");
    QDir().mkpath(outDir);

    // 配置重定向到探针目录：不吃本机真实的论坛登录态
    const QString settingsDir = outDir + QStringLiteral("/probe_settings");
    QDir().mkpath(settingsDir);
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir);

    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("BlockBox"));

    // 真实加载主程序样式（ThemeManager 内会解析 style.qss + token）
    ThemeManager::instance()->setTheme(&app, ThemeManager::LightTheme);
    ThemeManager::instance()->setThemeColor(QStringLiteral("#2E7D32"));
    settle(nullptr, 80);

    // 样式表来自 qrc：先确认打包进去的版本包含协议页样式（旧资源会让新页面没样式）
    {
        QFile qssFile(QStringLiteral(":/styles/style.qss"));
        const bool ok = qssFile.open(QIODevice::ReadOnly);
        const QByteArray qss = ok ? qssFile.readAll() : QByteArray();
        expect("样式表包含协议页样式",
               qss.contains("obwAgreementDocRow") && qss.contains("obwAgreementCheck"));
    }

    // 论坛接口用本地假服务端顶着，别把引导探针打到线上论坛
    FakeForum forum;
    if (forum.listen(QHostAddress::LocalHost, 0))
        SettingsManager::instance()->setForumBaseUrl(
            QStringLiteral("http://127.0.0.1:%1").arg(forum.serverPort()));

    // 论坛协议在探针里直接视为已同意，避免提交时弹出模态确认框卡住
    // （键名与 UserAgreementDialog 内部一致：legal/forumAgreementVersion，版本号给个足够大的值）
    SettingsManager::instance()->setProperty(QStringLiteral("legal/forumAgreementVersion"), 99);
    // 应用本体协议：从「未同意」开始，便于验证协议页在未勾选时卡住下一步
    SettingsManager::instance()->setProperty(QStringLiteral("legal/appAgreementVersion"), 0);

    QWidget host;
    host.setWindowTitle(QStringLiteral("onboarding probe host"));
    host.resize(1280, 900);
    host.show();
    settle(&host, 200);

    // 浅色 · 默认绿
    {
        OnboardingWizard *wiz = new OnboardingWizard(&host);
        // 新手引导已是主窗口里的独立整页：探针里手动铺满宿主窗口
        wiz->setGeometry(host.rect());
        wiz->show();
        settle(wiz, 250);
        grab(wiz, outDir + QStringLiteral("/01_lang_light.png"));

        // 第二步「使用协议」：没勾选同意时不能进下一步，也不给跳过入口
        invoke(wiz, "onNextClicked"); settle(wiz, 160);
        QCheckBox *agree = wiz->findChild<QCheckBox *>(QStringLiteral("obwAgreementCheck"));
        QPushButton *nextBtn = footerButton(wiz, QStringLiteral("obwBtnPrimary"));
        QPushButton *skipBtn = footerButton(wiz, QStringLiteral("obwSkipBtn"));
        grab(wiz, outDir + QStringLiteral("/01b_agreement_light.png"));
        expect("协议页有同意勾选框", agree != nullptr);
        expect("未勾选同意时「下一步」不可用", nextBtn && !nextBtn->isEnabled());
        expect("未同意协议时「跳过引导」不出现", skipBtn && !skipBtn->isVisible());
        if (agree) {
            agree->setChecked(true);
            settle(wiz, 120);
        }
        expect("勾选同意后「下一步」可用", nextBtn && nextBtn->isEnabled());

        invoke(wiz, "onNextClicked"); settle(wiz, 160);
        grab(wiz, outDir + QStringLiteral("/02_method_light.png"));
        invoke(wiz, "onNextClicked"); settle(wiz, 160);
        grab(wiz, outDir + QStringLiteral("/03_account_light.png"));
        invoke(wiz, "onNextClicked"); settle(wiz, 160);
        grab(wiz, outDir + QStringLiteral("/04_java_light.png"));
        invoke(wiz, "onNextClicked"); settle(wiz, 160);
        grab(wiz, outDir + QStringLiteral("/05_folder_light.png"));
        invoke(wiz, "onNextClicked"); settle(wiz, 160);
        grab(wiz, outDir + QStringLiteral("/06_style_light.png"));
        invoke(wiz, "onNextClicked"); settle(wiz, 900);

        checkLoginPanes(wiz, outDir, QString());

        invoke(wiz, "onNextClicked"); settle(wiz, 160);
        grab(wiz, outDir + QStringLiteral("/10_done_light.png"));

        wiz->close();
        wiz->deleteLater();
        settle(&host, 80);
    }

    // 最小窗口（1200×800）：注册 / 找回表单更长，看看滚动区里的实际观感
    host.resize(1200, 800);
    settle(&host, 200);
    {
        OnboardingWizard *wiz = new OnboardingWizard(&host);
        wiz->setGeometry(host.rect());
        wiz->show();
        settle(wiz, 250);
        gotoLoginStep(wiz);
        checkLoginPanes(wiz, outDir, QStringLiteral("_1200x800"));
        wiz->close();
        wiz->deleteLater();
        settle(&host, 80);
    }
    host.resize(1280, 900);
    settle(&host, 200);

    // 深色 · 默认绿
    ThemeManager::instance()->setTheme(&app, ThemeManager::DarkTheme);
    settle(&host, 200);
    {
        OnboardingWizard *wiz = new OnboardingWizard(&host);
        wiz->setGeometry(host.rect());
        wiz->show();
        settle(wiz, 250);
        grab(wiz, outDir + QStringLiteral("/11_lang_dark.png"));
        invoke(wiz, "onNextClicked"); settle(wiz, 160);
        grab(wiz, outDir + QStringLiteral("/11b_agreement_dark.png"));
        gotoLoginStep(wiz, true);
        grab(wiz, outDir + QStringLiteral("/12_login_dark.png"));
        checkLoginPanes(wiz, outDir, QStringLiteral("_dark"));
        wiz->close();
        wiz->deleteLater();
        settle(&host, 80);
    }

    // ── 端到端：找回密码 → 退出 → 注册（都走真实的登录服务与假论坛） ──
    ThemeManager::instance()->setTheme(&app, ThemeManager::LightTheme);
    settle(&host, 200);
    {
        OnboardingWizard *wiz = new OnboardingWizard(&host);
        wiz->setGeometry(host.rect());
        wiz->show();
        settle(wiz, 250);
        gotoLoginStep(wiz);
        runRecoverFlow(wiz);
        grab(wiz, outDir + QStringLiteral("/13_recover_success.png"));
        wiz->close();
        wiz->deleteLater();
        settle(&host, 80);
    }
    ForumAccountService::instance()->logout();
    settle(&host, 200);
    {
        OnboardingWizard *wiz = new OnboardingWizard(&host);
        wiz->setGeometry(host.rect());
        wiz->show();
        settle(wiz, 250);
        gotoLoginStep(wiz);
        runRegisterFlow(wiz);
        grab(wiz, outDir + QStringLiteral("/14_register_success.png"));
        wiz->close();
        wiz->deleteLater();
        settle(&host, 80);
    }

    ThemeManager::instance()->setTheme(&app, ThemeManager::LightTheme);
    fprintf(stderr, "[probe] %s (failures=%d)\n",
            g_failures == 0 ? "PROBE-PASS" : "PROBE-FAIL", g_failures);
    fflush(stderr);
    app.quit();
    return g_failures == 0 ? 0 : 1;
}
