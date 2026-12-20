/**
 * @file   WebLoginWindow.cpp
 * @brief  方块盒子自己的网页登录窗口实现
 */
#include "WebLoginWindow.h"

#include <QClipboard>
#include <QColor>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDialog>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QPointer>
#include <QPushButton>
#include <QScreen>
#include <QUrlQuery>
#include <QVBoxLayout>
#include <QWidget>

#include "EmbeddedBrowserWidget.h"
#include "utils/AndroidBridge.h"
#include "utils/IconHelper.h"
#include "utils/ThemeManager.h"

namespace {

QString trText(const char *text)
{
    return QCoreApplication::translate("WebLoginWindow", text);
}

bool isMicrosoftDevicePage(const QUrl &url)
{
    const QString host = url.host().toLower();
    const QString path = url.path().toLower();
    if ((host == QLatin1String("www.microsoft.com") || host == QLatin1String("microsoft.com"))
        && (path == QLatin1String("/link") || path.startsWith(QLatin1String("/devicelogin"))))
        return true;
    if (host == QLatin1String("login.live.com") && path.contains(QLatin1String("remoteconnect")))
        return true;
    return host.endsWith(QLatin1String("microsoftonline.com"))
           && path.contains(QLatin1String("deviceauth"));
}

/// 验证页若支持 otc 参数，把用户验证码直接带进去，免去手动输入
QUrl verificationUrlWithCode(const QUrl &source, const QString &userCode)
{
    if (!source.isValid() || userCode.isEmpty() || !isMicrosoftDevicePage(source))
        return source;
    QUrl target = source;
    QUrlQuery query(target);
    if (query.hasQueryItem(QStringLiteral("otc")))
        return target;
    query.addQueryItem(QStringLiteral("otc"), userCode);
    target.setQuery(query);
    return target;
}

/// 验证页不认 otc 时的兜底：自动把验证码填进页面并点下一步
QString autoFillScript(const QString &userCode)
{
    QJsonArray array;
    array.append(userCode);
    QString literal = QString::fromUtf8(QJsonDocument(array).toJson(QJsonDocument::Compact));
    if (literal.size() >= 2)
        literal = literal.mid(1, literal.size() - 2);

    return QStringLiteral(
               "(function(){"
               "var code=")
           + literal
           + QStringLiteral(
               ";"
               "if(window.__bbLoginCodeFilled)return;"
               "function vis(el){if(!el||el.disabled||el.readOnly)return false;var st=window.getComputedStyle(el);"
               "if(!st||st.display==='none'||st.visibility==='hidden')return false;var r=el.getBoundingClientRect();"
               "return r.width>0&&r.height>0;}"
               "function fill(){var list=document.querySelectorAll('input');for(var i=0;i<list.length;i++){var el=list[i];"
               "var t=(el.type||'text').toLowerCase();if(t!=='text'&&t!=='tel'&&t!=='search')continue;if(!vis(el))continue;"
               "var meta=((el.getAttribute('aria-label')||'')+' '+(el.placeholder||'')+' '+(el.name||'')+' '+(el.id||'')).toLowerCase();"
               "if(meta.indexOf('email')>=0||meta.indexOf('phone')>=0||meta.indexOf('password')>=0||meta.indexOf('邮件')>=0||meta.indexOf('电话')>=0||meta.indexOf('密码')>=0)continue;"
               "var proto=el.tagName==='TEXTAREA'?window.HTMLTextAreaElement.prototype:window.HTMLInputElement.prototype;"
               "var setter=Object.getOwnPropertyDescriptor(proto,'value');if(!setter||!setter.set)continue;"
               "setter.set.call(el,code);el.dispatchEvent(new Event('input',{bubbles:true}));el.dispatchEvent(new Event('change',{bubbles:true}));"
               "window.__bbLoginCodeFilled=true;setTimeout(function(){var btn=document.querySelector('#idSIButton9,button[type=submit],input[type=submit]');"
               "if(btn&&vis(btn))btn.click();},350);return true;}return false;}"
               "fill();var n=0;var timer=setInterval(function(){if(window.__bbLoginCodeFilled||++n>30)clearInterval(timer);else fill();},400);"
               "})();");
}

} // namespace

bool webLoginIsDeviceCodePage(const QUrl &url)
{
    return isMicrosoftDevicePage(url);
}

QUrl webLoginVerificationUrl(const QUrl &url, const QString &userCode)
{
    return verificationUrlWithCode(url, userCode);
}

QString webLoginAutoFillScript(const QString &userCode)
{
    return autoFillScript(userCode);
}

struct WebLoginWindow::Impl
{
    WebLoginWindow *owner = nullptr;
    QUrl url;
    QString userCode;
    QString title;
    bool unavailable = false;

#if defined(Q_OS_WIN)
    QDialog *dialog = nullptr;
    EmbeddedBrowserWidget *browser = nullptr;
    QFrame *browserCard = nullptr;
    QLabel *titleLabel = nullptr;
    QLabel *codeLabel = nullptr;
    QPushButton *copyButton = nullptr;
    QWidget *codeRow = nullptr;
    bool open = false;
    bool programmaticClose = false;

    void ensureDialog()
    {
        if (dialog)
            return;
        QWidget *parentWidget = qobject_cast<QWidget *>(owner->parent());
        dialog = new QDialog(parentWidget);
        dialog->setObjectName(QStringLiteral("webLoginDialog"));
        dialog->setWindowTitle(title.isEmpty() ? trText("登录微软账号") : title);
        dialog->setWindowModality(Qt::NonModal);
        dialog->setMinimumSize(780, 620);
        if (QScreen *screen = QGuiApplication::primaryScreen()) {
            const QRect available = screen->availableGeometry();
            dialog->resize(qBound(780, available.width() - 160, 1020),
                           qBound(620, available.height() - 140, 780));
        } else {
            dialog->resize(960, 720);
        }

        auto *layout = new QVBoxLayout(dialog);
        layout->setContentsMargins(20, 18, 20, 16);
        layout->setSpacing(14);

        // 顶部：微软图标 + 标题 + 说明
        auto *header = new QWidget(dialog);
        auto *headerLayout = new QHBoxLayout(header);
        headerLayout->setContentsMargins(0, 0, 0, 0);
        headerLayout->setSpacing(12);
        auto *iconTile = new QLabel(header);
        iconTile->setObjectName(QStringLiteral("loginHeaderIconTile"));
        iconTile->setFixedSize(40, 40);
        iconTile->setAlignment(Qt::AlignCenter);
        iconTile->setPixmap(IconHelper::loadColoredIcon(QStringLiteral(":/Images/Icons/grid.svg"),
                                                        QColor(QStringLiteral("#00A4EF")), 22)
                                .pixmap(22, 22));
        headerLayout->addWidget(iconTile, 0, Qt::AlignTop);
        auto *titleColumn = new QVBoxLayout();
        titleColumn->setContentsMargins(0, 0, 0, 0);
        titleColumn->setSpacing(3);
        titleLabel = new QLabel(title.isEmpty() ? trText("登录微软账号") : title, header);
        titleLabel->setObjectName(QStringLiteral("loginHeaderTitle"));
        titleLabel->setWordWrap(true);
        auto *subtitle = new QLabel(
            trText("在方块盒子里完成微软登录，成功后会自动回到启动器。"), header);
        subtitle->setObjectName(QStringLiteral("loginHeaderSubtitle"));
        subtitle->setWordWrap(true);
        titleColumn->addWidget(titleLabel);
        titleColumn->addWidget(subtitle);
        headerLayout->addLayout(titleColumn, 1);
        layout->addWidget(header);

        // 验证码卡片：小标题 + 验证码 + 复制按钮
        codeRow = new QWidget(dialog);
        codeRow->setObjectName(QStringLiteral("loginCodeCard"));
        auto *codeRowLayout = new QHBoxLayout(codeRow);
        codeRowLayout->setContentsMargins(14, 10, 12, 10);
        codeRowLayout->setSpacing(12);
        auto *codeColumn = new QVBoxLayout();
        codeColumn->setContentsMargins(0, 0, 0, 0);
        codeColumn->setSpacing(2);
        auto *caption = new QLabel(trText("验证码"), codeRow);
        caption->setObjectName(QStringLiteral("loginCodeCaption"));
        codeLabel = new QLabel(codeRow);
        codeLabel->setObjectName(QStringLiteral("loginCodeValue"));
        codeLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        codeLabel->setCursor(Qt::IBeamCursor);
        codeColumn->addWidget(caption);
        codeColumn->addWidget(codeLabel);
        codeRowLayout->addLayout(codeColumn);
        codeRowLayout->addStretch();
        copyButton = new QPushButton(trText("复制验证码"), codeRow);
        copyButton->setObjectName(QStringLiteral("loginCopyBtn"));
        copyButton->setCursor(Qt::PointingHandCursor);
        QObject::connect(copyButton, &QPushButton::clicked, owner, [this]() {
            if (!userCode.isEmpty() && qApp)
                QGuiApplication::clipboard()->setText(userCode);
            if (copyButton)
                copyButton->setText(trText("已复制"));
        });
        codeRowLayout->addWidget(copyButton, 0, Qt::AlignVCenter);
        codeRow->setVisible(false);
        layout->addWidget(codeRow);

        // 内嵌登录页卡片
        browserCard = new QFrame(dialog);
        browserCard->setObjectName(QStringLiteral("loginBrowserCard"));
        auto *browserLayout = new QVBoxLayout(browserCard);
        browserLayout->setContentsMargins(1, 1, 1, 1);
        browserLayout->setSpacing(0);
        browser = new EmbeddedBrowserWidget(browserCard);
        browser->setMinimumHeight(360);
        browserLayout->addWidget(browser);
        layout->addWidget(browserCard, 1);

        // 底部：说明 + 兜底入口 + 关闭
        auto *buttonRow = new QHBoxLayout();
        buttonRow->setSpacing(10);
        auto *footerHint = new QLabel(trText("登录页由微软提供"), dialog);
        footerHint->setObjectName(QStringLiteral("loginFooterHint"));
        buttonRow->addWidget(footerHint);
        buttonRow->addStretch();
        auto *openInBrowser = new QPushButton(trText("在浏览器中打开"), dialog);
        openInBrowser->setObjectName(QStringLiteral("loginSecondaryBtn"));
        openInBrowser->setCursor(Qt::PointingHandCursor);
        QObject::connect(openInBrowser, &QPushButton::clicked, owner, [this]() {
            if (url.isValid())
                QDesktopServices::openUrl(verificationUrlWithCode(url, userCode));
        });
        buttonRow->addWidget(openInBrowser);
        auto *closeButton = new QPushButton(trText("关闭"), dialog);
        closeButton->setObjectName(QStringLiteral("cancelButton"));
        closeButton->setCursor(Qt::PointingHandCursor);
        QObject::connect(closeButton, &QPushButton::clicked, dialog, &QDialog::reject);
        buttonRow->addWidget(closeButton);
        layout->addLayout(buttonRow);

        QObject::connect(dialog, &QDialog::rejected, owner, [this]() {
            if (programmaticClose)
                return;
            open = false;
            emit owner->closed();
        });

        QObject::connect(browser, &EmbeddedBrowserWidget::failed, owner,
                         [this](const QString &message) {
                             unavailable = true;
                             open = false;
                             if (dialog) {
                                 programmaticClose = true;
                                 dialog->close();
                                 programmaticClose = false;
                             }
                             emit owner->failed(message);
                         });
        QObject::connect(browser, &EmbeddedBrowserWidget::loadFinished, owner,
                         [this](bool ok) {
                             if (!ok || userCode.isEmpty() || !browser)
                                 return;
                             const QUrl current = browser->currentUrl();
                             if (isMicrosoftDevicePage(current))
                                 browser->runJavaScript(autoFillScript(userCode));
                         });
        QObject::connect(dialog, &QObject::destroyed, owner, [this]() {
            dialog = nullptr;
            browser = nullptr;
            browserCard = nullptr;
            titleLabel = nullptr;
            codeLabel = nullptr;
            copyButton = nullptr;
            codeRow = nullptr;
            open = false;
        });
    }
#elif defined(Q_OS_ANDROID)
    bool open = false;
#endif
};

WebLoginWindow::WebLoginWindow(QObject *parent) : QObject(parent), m_impl(new Impl)
{
    m_impl->owner = this;
}

WebLoginWindow::~WebLoginWindow()
{
    close();
#if defined(Q_OS_WIN)
    if (m_impl && m_impl->dialog) {
        QDialog *dialog = m_impl->dialog;
        m_impl->dialog = nullptr;
        dialog->disconnect(this);
        dialog->hide();
        dialog->deleteLater();
    }
#endif
}

bool WebLoginWindow::isSupported()
{
#if defined(Q_OS_WIN) || defined(Q_OS_ANDROID)
    return true;
#else
    return false;
#endif
}

bool WebLoginWindow::open(const QString &url, const QString &title, const QString &userCode)
{
    if (url.trimmed().isEmpty() || !isSupported())
        return false;

#if defined(Q_OS_WIN)
    if (m_impl->unavailable)
        return false;
    if (!EmbeddedBrowserWidget::isRuntimeAvailable()) {
        m_impl->unavailable = true;
        return false;
    }
    m_impl->url = QUrl(url);
    m_impl->userCode = userCode;
    m_impl->title = title.isEmpty() ? trText("登录微软账号") : title;
    m_impl->ensureDialog();
    if (!m_impl->dialog || !m_impl->browser)
        return false;
    m_impl->dialog->setWindowTitle(m_impl->title);
    if (m_impl->titleLabel)
        m_impl->titleLabel->setText(m_impl->title);
    if (m_impl->codeRow) {
        m_impl->codeRow->setVisible(!userCode.isEmpty());
        if (m_impl->codeLabel)
            m_impl->codeLabel->setText(userCode);
        if (m_impl->copyButton)
            m_impl->copyButton->setText(trText("复制验证码"));
    }
    m_impl->open = true;
    m_impl->browser->load(verificationUrlWithCode(m_impl->url, userCode));
    m_impl->dialog->show();
    m_impl->dialog->raise();
    m_impl->dialog->activateWindow();
    return true;
#elif defined(Q_OS_ANDROID)
    m_impl->url = QUrl(url);
    m_impl->userCode = userCode;
    m_impl->title = title;

    QPointer<WebLoginWindow> self(this);
    AndroidBridge::WebLoginCallbacks callbacks;
    callbacks.onClosed = [self]() {
        if (!self)
            return;
        self->m_impl->open = false;
        emit self->closed();
    };
    callbacks.onError = [self](const QString &message) {
        if (!self)
            return;
        self->m_impl->open = false;
        emit self->failed(message);
    };
    // 安卓覆盖层的标题栏用方块盒子当前主题色，和启动器界面同一个品牌色
    QString accentColor = QStringLiteral("#2E7D32");
    if (ThemeManager *theme = ThemeManager::instance()) {
        const QColor color(theme->currentThemeColor());
        if (color.isValid())
            accentColor = color.name();
    }
    const bool started = AndroidBridge::openWebLogin(
        url,
        title.isEmpty() ? trText("登录微软账号") : title,
        userCode,
        trText("请在下面的 Microsoft 页面里完成登录，全程都在方块盒子窗口内；完成后会自动继续。"),
        accentColor,
        callbacks);
    m_impl->open = started;
    return started;
#else
    return false;
#endif
}

void WebLoginWindow::close()
{
    if (!m_impl)
        return;
#if defined(Q_OS_WIN)
    if (m_impl->dialog) {
        m_impl->programmaticClose = true;
        m_impl->dialog->close();
        m_impl->programmaticClose = false;
    }
    m_impl->open = false;
#elif defined(Q_OS_ANDROID)
    if (m_impl->open)
        AndroidBridge::closeWebLogin();
    m_impl->open = false;
#endif
}

void WebLoginWindow::raise()
{
#if defined(Q_OS_WIN)
    if (m_impl && m_impl->dialog) {
        m_impl->dialog->show();
        m_impl->dialog->raise();
        m_impl->dialog->activateWindow();
    }
#endif
}

bool WebLoginWindow::isOpen() const
{
    if (!m_impl)
        return false;
#if defined(Q_OS_WIN)
    return m_impl->dialog && m_impl->dialog->isVisible() && m_impl->open;
#elif defined(Q_OS_ANDROID)
    return m_impl->open;
#else
    return false;
#endif
}

QUrl WebLoginWindow::currentUrl() const
{
    if (!m_impl)
        return QUrl();
#if defined(Q_OS_WIN)
    return m_impl->browser ? m_impl->browser->currentUrl() : m_impl->url;
#else
    return m_impl->url;
#endif
}
