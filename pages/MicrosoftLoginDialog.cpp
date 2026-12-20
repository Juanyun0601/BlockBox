/**
 * @file   MicrosoftLoginDialog.cpp
 * @brief  微软登录对话框实现
 * @author BlockBox Team
 * @date   2026-05-10
 */
#include "MicrosoftLoginDialog.h"

#include "components/AppMessageBox.h"
#include "components/EmbeddedBrowserWidget.h"
#include "components/WebLoginWindow.h"
#include "utils/AndroidBridge.h"
#include "utils/IconHelper.h"
#include "utils/ThemeManager.h"
#include <QClipboard>
#include <QColor>
#include <QFont>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QPointer>
#include <QScreen>
#include <QUrlQuery>

bool MicrosoftLoginDialog::isLoginUnavailable()
{
    // 已改用微软官方 Java 版启动器的公开 client_id（legacy Live 设备码登录），
    // 不再依赖 Mojang 审批；保留接口只为兼容旧的调用点。
    return false;
}

QString MicrosoftLoginDialog::loginUnavailableMessage()
{
    return tr("当前暂不可用，已向 Mojang 申请登录 API，请等待。");
}

void MicrosoftLoginDialog::showUnavailableNotice(QWidget *parent)
{
    AppMessageBox::information(parent, tr("微软登录暂不可用"), loginUnavailableMessage());
}

MicrosoftLoginDialog::MicrosoftLoginDialog(QWidget *parent) : QDialog(parent)
{
    m_authManager = AuthManager::instance();
    m_isLoginInProgress = false;
    m_deviceCodeWidget = nullptr;
    m_deviceCodeHint = nullptr;
    m_deviceCodeLabel = nullptr;
    m_copyCodeButton = nullptr;
    setObjectName(QStringLiteral("microsoftLoginDialog"));
    setupUI();

    // 连接信号和槽（AuthManager 可能为 null）
    if (m_authManager) {
        connect(m_authManager, &AuthManager::microsoftDeviceCodeReceived,
                this, &MicrosoftLoginDialog::onDeviceCodeReady);
        connect(m_authManager, &AuthManager::microsoftLoginProgressChanged,
                this, &MicrosoftLoginDialog::onLoginProgressChanged);
        connect(m_authManager, &AuthManager::microsoftLoginSucceeded,
                this, &MicrosoftLoginDialog::onLoginSuccess);
        connect(m_authManager, &AuthManager::microsoftLoginFailed,
                this, &MicrosoftLoginDialog::onLoginFailed);
        connect(m_authManager, &AuthManager::microsoftLoginCanceled,
                this, &MicrosoftLoginDialog::onLoginCanceled);
    }
    // 在setupUI()之后连接，因为m_cancelButton是在setupUI()中创建的
    connect(m_cancelButton, &QPushButton::clicked, this, &MicrosoftLoginDialog::onCancelButtonClicked);
    connect(m_openBrowserButton, &QPushButton::clicked, this, [this]() {
        openVerificationPage();
    });
}

MicrosoftLoginDialog::~MicrosoftLoginDialog()
{
#if defined(Q_OS_ANDROID)
    // 安卓覆盖层不随窗口销毁自动消失，先关掉
    AndroidBridge::closeWebLogin();
#endif
    if (m_isLoginInProgress && m_authManager) {
        // 先断开信号，避免析构过程中槽函数再访问已销毁的子控件
        disconnect(m_authManager, nullptr, this, nullptr);
        m_isLoginInProgress = false;
        m_authManager->cancelMicrosoftLogin();
    }
}

void MicrosoftLoginDialog::reject()
{
    stopEmbeddedPage();
    if (m_isLoginInProgress && m_authManager) {
        m_isLoginInProgress = false;
        m_authManager->cancelMicrosoftLogin();
    }
    QDialog::reject();
}

void MicrosoftLoginDialog::setupUI()
{
    if (objectName().isEmpty())
        setObjectName(QStringLiteral("microsoftLoginDialog"));
    setWindowTitle(tr("登录微软账号"));
    setMinimumSize(560, 400);

    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(20, 18, 20, 16);
    m_mainLayout->setSpacing(14);

    // ── 顶部：微软图标 + 标题 + 当前阶段状态 ──
    auto *header = new QWidget(this);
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
    auto *titleLabel = new QLabel(tr("登录微软账号"), header);
    titleLabel->setObjectName(QStringLiteral("loginHeaderTitle"));
    m_statusLabel = new QLabel(tr("准备登录..."), header);
    m_statusLabel->setObjectName(QStringLiteral("loginStatusLabel"));
    m_statusLabel->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    m_statusLabel->setWordWrap(true);
    titleColumn->addWidget(titleLabel);
    titleColumn->addWidget(m_statusLabel);
    headerLayout->addLayout(titleColumn, 1);
    m_mainLayout->addWidget(header);

    // 进度条
    m_progressBar = new QProgressBar(this);
    m_progressBar->setObjectName(QStringLiteral("loginProgressBar"));
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setVisible(false);
    m_progressBar->setFixedHeight(8);
    m_progressBar->setTextVisible(false);
    m_mainLayout->addWidget(m_progressBar);

    // 验证码卡片：小标题 + 验证码 + 复制按钮同一行
    m_deviceCodeWidget = new QWidget(this);
    m_deviceCodeWidget->setObjectName(QStringLiteral("loginCodeCard"));
    auto *codeLayout = new QHBoxLayout(m_deviceCodeWidget);
    codeLayout->setContentsMargins(14, 10, 12, 10);
    codeLayout->setSpacing(12);

    auto *codeColumn = new QVBoxLayout();
    codeColumn->setContentsMargins(0, 0, 0, 0);
    codeColumn->setSpacing(2);
    m_deviceCodeHint = new QLabel(tr("验证码（会自动填入登录页）"), m_deviceCodeWidget);
    m_deviceCodeHint->setObjectName(QStringLiteral("loginCodeCaption"));
    m_deviceCodeHint->setAlignment(Qt::AlignLeft);
    m_deviceCodeHint->setWordWrap(false);
    m_deviceCodeLabel = new QLabel(m_deviceCodeWidget);
    m_deviceCodeLabel->setObjectName(QStringLiteral("loginCodeValue"));
    m_deviceCodeLabel->setAlignment(Qt::AlignLeft);
    m_deviceCodeLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_deviceCodeLabel->setCursor(Qt::IBeamCursor);
    codeColumn->addWidget(m_deviceCodeHint);
    codeColumn->addWidget(m_deviceCodeLabel);
    codeLayout->addLayout(codeColumn);
    codeLayout->addStretch();

    m_copyCodeButton = new QPushButton(tr("复制验证码"), m_deviceCodeWidget);
    m_copyCodeButton->setObjectName(QStringLiteral("loginCopyBtn"));
    m_copyCodeButton->setCursor(Qt::PointingHandCursor);
    connect(m_copyCodeButton, &QPushButton::clicked, this, [this]() {
        if (!m_userCode.isEmpty() && QGuiApplication::clipboard())
            QGuiApplication::clipboard()->setText(m_userCode);
        m_copyCodeButton->setText(tr("已复制"));
    });
    codeLayout->addWidget(m_copyCodeButton, 0, Qt::AlignVCenter);

    m_deviceCodeWidget->setVisible(false);
    m_mainLayout->addWidget(m_deviceCodeWidget);

    // 没用内嵌登录页时由这块撑开剩余高度；登录页出现后它让位
    m_stretchWidget = new QWidget(this);
    m_stretchWidget->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    m_mainLayout->addWidget(m_stretchWidget, 1);

#if defined(Q_OS_WIN)
    // Windows 桌面端：系统 WebView2 嵌进这个窗口，登录全程不出方块盒子
    m_browserCard = new QFrame(this);
    m_browserCard->setObjectName(QStringLiteral("loginBrowserCard"));
    auto *browserLayout = new QVBoxLayout(m_browserCard);
    browserLayout->setContentsMargins(1, 1, 1, 1);
    browserLayout->setSpacing(0);
    m_browser = new EmbeddedBrowserWidget(m_browserCard);
    m_browser->setMinimumHeight(360);
    browserLayout->addWidget(m_browser);
    m_browserCard->setVisible(false);
    m_mainLayout->addWidget(m_browserCard, 1);
    connect(m_browser, &EmbeddedBrowserWidget::loadFinished, this, [this](bool ok) {
        if (ok && m_browser && !m_userCode.isEmpty()
            && webLoginIsDeviceCodePage(m_browser->currentUrl()))
            m_browser->runJavaScript(webLoginAutoFillScript(m_userCode));
    });
    connect(m_browser, &EmbeddedBrowserWidget::failed, this, [this](const QString &) {
        fallbackToSystemBrowser();
    });
#endif

    // 底部：说明 + 兜底入口 + 取消
    auto *buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(10);
    auto *footerHint = new QLabel(tr("登录页由微软提供"), this);
    footerHint->setObjectName(QStringLiteral("loginFooterHint"));
    buttonLayout->addWidget(footerHint);
    buttonLayout->addStretch();

    m_openBrowserButton = new QPushButton(tr("在浏览器中打开"), this);
    m_openBrowserButton->setObjectName(QStringLiteral("loginSecondaryBtn"));
    m_openBrowserButton->setVisible(false);
    m_openBrowserButton->setCursor(Qt::PointingHandCursor);

    m_cancelButton = new QPushButton(tr("取消"), this);
    m_cancelButton->setObjectName(QStringLiteral("cancelButton"));
    m_cancelButton->setCursor(Qt::PointingHandCursor);

    buttonLayout->addWidget(m_openBrowserButton);
    buttonLayout->addWidget(m_cancelButton);
    m_mainLayout->addLayout(buttonLayout);
}

void MicrosoftLoginDialog::openVerificationPage()
{
    if (m_verificationUri.isEmpty())
        return;
    QDesktopServices::openUrl(webLoginVerificationUrl(QUrl(m_verificationUri), m_userCode));
}

bool MicrosoftLoginDialog::startEmbeddedPage()
{
    if (m_verificationUri.isEmpty())
        return false;
    const QString target = webLoginVerificationUrl(QUrl(m_verificationUri), m_userCode).toString();
#if defined(Q_OS_WIN)
    if (!m_browser || !m_browserCard || !EmbeddedBrowserWidget::isRuntimeAvailable())
        return false;
    if (m_stretchWidget)
        m_stretchWidget->hide();
    m_browserCard->show();
    setMinimumSize(760, 600);
    if (QScreen *screen = QGuiApplication::primaryScreen()) {
        const QRect available = screen->availableGeometry();
        resize(qBound(780, available.width() - 160, 1000),
               qBound(600, available.height() - 140, 780));
    } else {
        resize(960, 740);
    }
    m_browser->load(QUrl(target));
    return true;
#elif defined(Q_OS_ANDROID)
    QPointer<MicrosoftLoginDialog> self(this);
    AndroidBridge::WebLoginCallbacks callbacks;
    callbacks.onClosed = [self]() {
        if (!self)
            return;
        self->cancelLoginFromWebWindow();
    };
    callbacks.onError = [self](const QString &) {
        if (!self)
            return;
        self->fallbackToSystemBrowser();
    };
    QString accentColor = QStringLiteral("#2E7D32");
    if (ThemeManager *theme = ThemeManager::instance()) {
        const QColor color(theme->currentThemeColor());
        if (color.isValid())
            accentColor = color.name();
    }
    return AndroidBridge::openWebLogin(
        target, tr("登录微软账号"), m_userCode,
        tr("请在下面的 Microsoft 页面里完成登录，全程都在方块盒子窗口内；完成后会自动继续。"),
        accentColor,
        callbacks);
#else
    return false;
#endif
}

void MicrosoftLoginDialog::stopEmbeddedPage()
{
#if defined(Q_OS_WIN)
    if (m_browser) {
        m_browser->hide();
        m_browser->stop();
    }
    if (m_browserCard)
        m_browserCard->hide();
    if (m_stretchWidget)
        m_stretchWidget->show();
#elif defined(Q_OS_ANDROID)
    AndroidBridge::closeWebLogin();
#endif
}

void MicrosoftLoginDialog::cancelLoginFromWebWindow()
{
    if (m_isLoginInProgress && m_authManager) {
        m_isLoginInProgress = false;
        m_authManager->cancelMicrosoftLogin();
    } else {
        QDialog::reject();
    }
}

void MicrosoftLoginDialog::fallbackToSystemBrowser()
{
    stopEmbeddedPage();
    m_statusLabel->setText(tr("请在浏览器里打开微软登录页，输入验证码完成登录…"));
    openVerificationPage();
}

void MicrosoftLoginDialog::startLogin()
{
    // 兜底：任何入口走到这里都先拦一下，避免真的去请求微软授权
    if (isLoginUnavailable())
    {
        m_statusLabel->setText(loginUnavailableMessage());
        showUnavailableNotice(this);
        reject();
        return;
    }

    m_isLoginInProgress = true;
    m_userCode.clear();
    m_verificationUri.clear();
    m_statusLabel->setText(tr("正在向微软申请登录验证码…"));
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setVisible(true);
    m_openBrowserButton->setVisible(false);
    m_deviceCodeWidget->setVisible(false);
    m_copyCodeButton->setText(tr("复制验证码"));

    // 开始Microsoft登录（设备码流程）
    if (m_authManager)
        m_authManager->microsoftAuthenticate();
}

void MicrosoftLoginDialog::onDeviceCodeReady(const QString &userCode,
                                            const QString &verificationUri,
                                            int expiresInSeconds)
{
    Q_UNUSED(expiresInSeconds);
    m_userCode = userCode;
    m_verificationUri = verificationUri;
    m_deviceCodeLabel->setText(userCode);
    m_copyCodeButton->setText(tr("复制验证码"));
    m_deviceCodeWidget->setVisible(true);
    m_openBrowserButton->setVisible(true);
    m_progressBar->setValue(20);
    if (startEmbeddedPage()) {
        m_statusLabel->setText(tr("请在方块盒子里的微软登录页完成登录…"));
    } else {
        m_statusLabel->setText(tr("请在浏览器里打开微软登录页，输入验证码完成登录…"));
        openVerificationPage();
    }
}

void MicrosoftLoginDialog::onLoginProgressChanged(int progress)
{
    m_progressBar->setValue(progress);

    if (progress >= 100) {
        m_statusLabel->setText(tr("登录成功！"));
    } else if (progress >= 80) {
        m_statusLabel->setText(tr("正在读取 Minecraft 角色资料…"));
    } else if (progress >= 70) {
        m_statusLabel->setText(tr("正在核对 Minecraft 正版…"));
    } else if (progress >= 60) {
        m_statusLabel->setText(tr("正在获取 Minecraft 登录令牌…"));
    } else if (progress >= 40) {
        m_statusLabel->setText(tr("正在登录 Xbox 服务…"));
    } else if (progress >= 15) {
        m_statusLabel->setText(tr("正在等待你在微软登录页完成授权…"));
    } else {
        m_statusLabel->setText(tr("正在向微软申请登录验证码…"));
    }
}

void MicrosoftLoginDialog::onLoginSuccess(const QString &username,
                                         const QString &accessToken,
                                         const QString &refreshToken,
                                         const QString &uuid)
{
    stopEmbeddedPage();
    m_isLoginInProgress = false;
    m_statusLabel->setText(tr("登录成功！"));
    m_progressBar->setValue(100);
    m_openBrowserButton->setVisible(false);
    m_deviceCodeWidget->setVisible(false);

    // 发送登录成功信号
    emit loginSucceeded(username, accessToken, refreshToken, uuid);

    // 立即收尾：调用方会在信号里 deleteLater，不能等定时器再关窗
    accept();
}

void MicrosoftLoginDialog::onLoginFailed(const QString &errorMessage)
{
    stopEmbeddedPage();
    m_isLoginInProgress = false;
    m_statusLabel->setText(tr("登录失败"));
    m_progressBar->setVisible(false);
    m_openBrowserButton->setVisible(false);
    m_deviceCodeWidget->setVisible(false);

    // 显示错误信息
    AppMessageBox::warning(this, tr("登录失败"), errorMessage);

    // 发送登录失败信号
    emit loginFailed(errorMessage);

    // 关闭对话框
    QDialog::reject();
}

void MicrosoftLoginDialog::onLoginCanceled()
{
    stopEmbeddedPage();
    m_isLoginInProgress = false;
    m_statusLabel->setText(tr("登录已取消"));
    m_progressBar->setVisible(false);
    m_openBrowserButton->setVisible(false);
    m_deviceCodeWidget->setVisible(false);

    // 发送登录取消信号
    emit loginCanceled();

    // 关闭对话框
    QDialog::reject();
}

void MicrosoftLoginDialog::onCancelButtonClicked()
{
    if (m_isLoginInProgress && m_authManager) {
        // 取消登录（AuthManager 会发 microsoftLoginCanceled，由 onLoginCanceled 收尾）
        m_isLoginInProgress = false;
        m_authManager->cancelMicrosoftLogin();
    } else {
        QDialog::reject();
    }
}
