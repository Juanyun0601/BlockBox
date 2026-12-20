/**
 * @file   WebPageWindow.cpp
 * @brief  方块盒子自己的网页窗口实现
 */
#include "WebPageWindow.h"

#include <QApplication>
#include <QColor>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPointer>
#include <QPushButton>
#include <QScreen>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include "EmbeddedBrowserWidget.h"
#include "HorizonWebTranslate.h"
#include "utils/AndroidBridge.h"
#include "utils/IconHelper.h"
#include "utils/Safety.h"
#include "utils/ThemeManager.h"

namespace {

QString trText(const char *text)
{
    return QCoreApplication::translate("WebPageWindow", text);
}

/// 地址栏只显示一截，避免超长链接把标题区撑破
QString shortenUrl(const QUrl &url, int maxLength = 120)
{
    const QString text = url.toDisplayString();
    if (text.size() <= maxLength)
        return text;
    const int head = maxLength / 2 - 1;
    const int tail = maxLength - head - 1;
    return text.left(head) + QChar(0x2026) + text.right(tail);
}

QString defaultTitle(const QUrl &url)
{
    if (!url.host().isEmpty())
        return url.host();
    return trText("打开网页");
}

QColor accentColor()
{
    QColor accent(QStringLiteral("#2E7D32"));
    if (ThemeManager *theme = ThemeManager::instance()) {
        const QColor color(theme->currentThemeColor());
        if (color.isValid())
            accent = color;
    }
    return accent;
}

/// pageUrl 是否来自 allowedHosts（留空表示不限制）
bool hostMatchesAny(const QUrl &pageUrl, const QStringList &allowedHosts)
{
    if (allowedHosts.isEmpty())
        return true;
    const QString host = pageUrl.host().toLower();
    if (host.isEmpty())
        return false;
    for (const QString &allowed : allowedHosts) {
        const QString trimmed = allowed.trimmed().toLower();
        if (trimmed.isEmpty())
            continue;
        if (host == trimmed || host.endsWith(QLatin1Char('.') + trimmed))
            return true;
    }
    return false;
}

} // namespace

struct WebPageWindow::Impl
{
    WebPageWindow *owner = nullptr;
    QUrl url;
    bool unavailable = false;
    QString downloadDirectory;
    QStringList downloadSourceHosts;

    bool shouldSaveDownload(const QUrl &pageUrl) const
    {
        return !downloadDirectory.trimmed().isEmpty()
               && hostMatchesAny(pageUrl, downloadSourceHosts);
    }

#if defined(Q_OS_WIN)
    QDialog *dialog = nullptr;
    EmbeddedBrowserWidget *browser = nullptr;
    QLabel *titleLabel = nullptr;
    QLabel *urlLabel = nullptr;
    QLabel *footerHint = nullptr;
    QUrl pageUrl;   ///< 最近一个真正的项目页地址（点下载时 currentUrl 会变成下载地址）
    bool open = false;
    bool programmaticClose = false;

    void ensureDialog(QWidget *parentWindow)
    {
        if (dialog)
            return;

        dialog = new QDialog(parentWindow);
        dialog->setObjectName(QStringLiteral("webPageDialog"));
        dialog->setWindowTitle(trText("打开网页"));
        dialog->setWindowModality(Qt::NonModal);
        dialog->setMinimumSize(860, 640);
        if (QScreen *screen = QGuiApplication::primaryScreen()) {
            const QRect available = screen->availableGeometry();
            dialog->resize(qBound(860, available.width() - 160, 1180),
                           qBound(640, available.height() - 140, 860));
        } else {
            dialog->resize(1040, 780);
        }

        auto *layout = new QVBoxLayout(dialog);
        layout->setContentsMargins(20, 18, 20, 16);
        layout->setSpacing(14);

        // 顶部：网页图标 + 标题 + 当前地址
        auto *header = new QWidget(dialog);
        auto *headerLayout = new QHBoxLayout(header);
        headerLayout->setContentsMargins(0, 0, 0, 0);
        headerLayout->setSpacing(12);
        auto *iconTile = new QLabel(header);
        iconTile->setObjectName(QStringLiteral("webPageHeaderIconTile"));
        iconTile->setFixedSize(40, 40);
        iconTile->setAlignment(Qt::AlignCenter);
        iconTile->setPixmap(IconHelper::loadColoredIcon(QStringLiteral(":/Images/Icons/globe.svg"),
                                                        accentColor(), 22)
                                .pixmap(22, 22));
        headerLayout->addWidget(iconTile, 0, Qt::AlignTop);

        auto *titleColumn = new QVBoxLayout();
        titleColumn->setContentsMargins(0, 0, 0, 0);
        titleColumn->setSpacing(3);
        titleLabel = new QLabel(header);
        titleLabel->setObjectName(QStringLiteral("webPageHeaderTitle"));
        titleLabel->setWordWrap(true);
        urlLabel = new QLabel(header);
        urlLabel->setObjectName(QStringLiteral("webPageHeaderSubtitle"));
        urlLabel->setWordWrap(true);
        urlLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        titleColumn->addWidget(titleLabel);
        titleColumn->addWidget(urlLabel);
        headerLayout->addLayout(titleColumn, 1);
        layout->addWidget(header);

        // 内嵌网页
        auto *browserCard = new QFrame(dialog);
        browserCard->setObjectName(QStringLiteral("webPageBrowserCard"));
        auto *browserLayout = new QVBoxLayout(browserCard);
        browserLayout->setContentsMargins(1, 1, 1, 1);
        browserLayout->setSpacing(0);
        browser = new EmbeddedBrowserWidget(browserCard);
        browser->setMinimumHeight(380);
        browser->setDownloadDirectoryProvider([this](const QUrl &, const QString &) {
            if (downloadDirectory.trimmed().isEmpty())
                return QString();
            const QUrl source = pageUrl.isValid()
                                    ? pageUrl
                                    : (browser ? browser->currentUrl() : url);
            if (!hostMatchesAny(source, downloadSourceHosts))
                return QString();
            return downloadDirectory;
        });
        browserLayout->addWidget(browser);
        layout->addWidget(browserCard, 1);

        // 底部：说明（下载时在这里显示进度提示） + 切到默认浏览器 + 关闭
        auto *buttonRow = new QHBoxLayout();
        buttonRow->setSpacing(10);
        footerHint = new QLabel(trText("这个网页在方块盒子内置窗口中打开"), dialog);
        footerHint->setObjectName(QStringLiteral("webPageFooterHint"));
        footerHint->setWordWrap(true);
        footerHint->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        buttonRow->addWidget(footerHint, 1);
        auto *openInBrowser = new QPushButton(trText("用默认浏览器打开"), dialog);
        openInBrowser->setObjectName(QStringLiteral("webPageSecondaryBtn"));
        openInBrowser->setCursor(Qt::PointingHandCursor);
        QObject::connect(openInBrowser, &QPushButton::clicked, owner, [this]() {
            const QUrl target = (browser && browser->currentUrl().isValid())
                                    ? browser->currentUrl()
                                    : url;
            if (target.isValid())
                QDesktopServices::openUrl(target);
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
        QObject::connect(browser, &EmbeddedBrowserWidget::titleChanged, owner,
                         [this](const QString &title) {
                             if (title.trimmed().isEmpty())
                                 return;
                             if (titleLabel)
                                 titleLabel->setText(title);
                             if (dialog)
                                 dialog->setWindowTitle(title);
                         });
        QObject::connect(browser, &EmbeddedBrowserWidget::urlChanged, owner,
                         [this](const QUrl &current) {
                             if (urlLabel && current.isValid())
                                 urlLabel->setText(shortenUrl(current));
                             if (!current.isValid())
                                 return;
                             const QString suffix = QFileInfo(current.path()).suffix().toLower();
                             const bool packageFile =
                                 suffix == QLatin1String("hmod")
                                 || suffix == QLatin1String("hshader")
                                 || suffix == QLatin1String("mrpack")
                                 || suffix == QLatin1String("zip")
                                 || suffix == QLatin1String("rar")
                                 || suffix == QLatin1String("7z")
                                 || suffix == QLatin1String("tar")
                                 || suffix == QLatin1String("gz")
                                 || suffix == QLatin1String("mcworld")
                                 || suffix == QLatin1String("mcpack")
                                 || suffix == QLatin1String("mctemplate");
                             if (!packageFile)
                                 pageUrl = current;
                         });
        QObject::connect(browser, &EmbeddedBrowserWidget::downloadRequested, owner,
                         [this](const QUrl &downloadUrl, const QString &fileName) {
                             const QUrl sourcePage =
                                 pageUrl.isValid() ? pageUrl
                                                   : (browser ? browser->currentUrl() : url);
                             if (!WebPageWindow::isHorizonResourceDownload(downloadUrl, sourcePage))
                                 return;
                             // 挡下浏览器自己的下载，由方块盒子按当前实例安装
                             if (browser)
                                 browser->cancelCurrentDownload();
                             // 别在 WebView2 的下载事件里直接弹安装对话框，等事件返回后再说
                             WebPageWindow *window = owner;
                             QTimer::singleShot(0, window,
                                                [window, downloadUrl, fileName, sourcePage]() {
                                 emit window->downloadRequested(downloadUrl, fileName, sourcePage);
                             });
                         });
        QObject::connect(browser, &EmbeddedBrowserWidget::fileDownloadFinished, owner,
                         [this](const QUrl &downloadUrl, const QString &fileName,
                                const QString &filePath, bool success) {
                             if (success) {
                                 owner->setDownloadStatus(
                                     trText("下载完成，已保存到当前存档文件夹：%1")
                                         .arg(QFileInfo(filePath).fileName()),
                                     false);
                             } else {
                                 owner->setDownloadStatus(trText("下载失败或被中断"), false);
                             }
                             emit owner->fileDownloadFinished(downloadUrl, fileName,
                                                              filePath, success);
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
        QObject::connect(dialog, &QObject::destroyed, owner, [this]() {
            dialog = nullptr;
            browser = nullptr;
            titleLabel = nullptr;
            urlLabel = nullptr;
            footerHint = nullptr;
            open = false;
        });
    }
#elif defined(Q_OS_ANDROID)
    bool open = false;
    QNetworkAccessManager *downloadManager = nullptr;

    void downloadFile(const QUrl &downloadUrl, const QString &fileName)
    {
        if (!owner || !downloadUrl.isValid())
            return;
        const QString directory = QDir(downloadDirectory).absolutePath();
        if (!QDir().mkpath(directory) || directory.isEmpty()) {
            owner->setDownloadStatus(trText("下载失败：无法创建存档文件夹"), false);
            return;
        }

        const QDir targetDir(directory);
        const QString safeName = Safety::safeFileName(fileName, QStringLiteral("download"));
        const QFileInfo info(safeName);
        const QString base = info.completeBaseName();
        const QString suffix = info.suffix();
        QString targetPath = targetDir.filePath(safeName);
        int duplicate = 1;
        while (QFileInfo::exists(targetPath)) {
            targetPath = targetDir.filePath(
                suffix.isEmpty()
                    ? QStringLiteral("%1 (%2)").arg(base).arg(duplicate)
                    : QStringLiteral("%1 (%2).%3").arg(base).arg(duplicate).arg(suffix));
            ++duplicate;
        }

        if (!downloadManager)
            downloadManager = new QNetworkAccessManager(owner);
        QNetworkRequest request(downloadUrl);
        request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                             QNetworkRequest::NoLessSafeRedirectPolicy);
        QNetworkReply *reply = downloadManager->get(request);
        auto *file = new QFile(targetPath, reply);
        if (!file->open(QIODevice::WriteOnly)) {
            reply->abort();
            reply->deleteLater();
            owner->setDownloadStatus(trText("下载失败：无法写入存档文件夹"), false);
            return;
        }

        owner->setDownloadStatus(trText("正在下载：%1").arg(safeName), true);
        QObject::connect(reply, &QNetworkReply::readyRead, owner, [reply, file]() {
            file->write(reply->readAll());
        });
        QObject::connect(reply, &QNetworkReply::finished, owner,
                         [this, reply, file, targetPath, safeName, downloadUrl]() {
            const bool ok = reply->error() == QNetworkReply::NoError;
            const QString error = reply->errorString();
            if (ok)
                file->write(reply->readAll());
            file->close();
            file->deleteLater();
            if (!ok)
                QFile::remove(targetPath);
            reply->deleteLater();
            if (!owner)
                return;
            owner->setDownloadStatus(
                ok ? trText("下载完成，已保存到存档文件夹：%1").arg(safeName)
                   : trText("下载失败：%1").arg(error),
                false);
            emit owner->fileDownloadFinished(downloadUrl, safeName, targetPath, ok);
        });
    }
#endif
};

WebPageWindow::WebPageWindow(QObject *parent)
    : QObject(parent), m_impl(new Impl)
{
    m_impl->owner = this;
}

WebPageWindow::~WebPageWindow()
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

bool WebPageWindow::isSupported()
{
#if defined(Q_OS_WIN) || defined(Q_OS_ANDROID)
    return true;
#else
    return false;
#endif
}

void WebPageWindow::setDownloadDirectory(const QString &directory,
                                         const QStringList &sourceHosts)
{
    if (!m_impl)
        return;
    m_impl->downloadDirectory = directory.trimmed();
    m_impl->downloadSourceHosts = sourceHosts;
}

bool WebPageWindow::isHorizonResourceDownload(const QUrl &url, const QUrl &pageUrl)
{
    if (!url.isValid())
        return false;
    const QString scheme = url.scheme().toLower();
    if (scheme != QLatin1String("http") && scheme != QLatin1String("https"))
        return false;

    const QString suffix = QFileInfo(url.path()).suffix().toLower();
    const bool packageFile = suffix == QLatin1String("hmod")
                             || suffix == QLatin1String("hshader")
                             || suffix == QLatin1String("mrpack")
                             || suffix == QLatin1String("zip");

    const QString host = url.host().toLower();
    if (host == QLatin1String("playhorizon.dev")
        || host.endsWith(QLatin1String(".playhorizon.dev"))) {
        // 注册表资源（模组 / 资源包 / 光影）都在 /mods/releases/ 下，启动器安装包不在里面
        if (url.path().startsWith(QLatin1String("/mods/releases/")))
            return true;
        if (suffix == QLatin1String("hmod") || suffix == QLatin1String("hshader"))
            return true;
    }

    // 有些资源页的下载按钮跳到 GitHub 等外部地址；只要是从 Horizon 项目页点出来的
    // 资源包，也接住交给方块盒子装进实例/Starling
    if (packageFile && pageUrl.isValid()) {
        const QString pageHost = pageUrl.host().toLower();
        if ((pageHost == QLatin1String("playhorizon.dev")
             || pageHost.endsWith(QLatin1String(".playhorizon.dev")))
            && pageUrl.path().startsWith(QLatin1String("/mods/"))) {
            return true;
        }
    }
    return false;
}

bool WebPageWindow::open(const QUrl &url, const QString &title, QWidget *parentWindow,
                         const QStringList &stayHosts)
{
    const QString scheme = url.scheme().toLower();
    if (!url.isValid() || (scheme != QLatin1String("http")
                            && scheme != QLatin1String("https"))
        || !isSupported())
    {
        return false;
    }

    m_impl->url = url;
#if defined(Q_OS_WIN)
    m_impl->pageUrl = url;
#endif
    QString displayTitle = title.trimmed();
    if (displayTitle.isEmpty())
        displayTitle = defaultTitle(url);

#if defined(Q_OS_WIN)
    Q_UNUSED(stayHosts)
    if (m_impl->unavailable)
        return false;
    if (!EmbeddedBrowserWidget::isRuntimeAvailable()) {
        m_impl->unavailable = true;
        return false;
    }
    m_impl->ensureDialog(parentWindow ? parentWindow : QApplication::activeWindow());
    if (!m_impl->dialog || !m_impl->browser)
        return false;
    m_impl->dialog->setWindowTitle(displayTitle);
    if (m_impl->titleLabel)
        m_impl->titleLabel->setText(displayTitle);
    if (m_impl->urlLabel)
        m_impl->urlLabel->setText(shortenUrl(url));
    setDownloadStatus(QString(), false);
    m_impl->open = true;
    m_impl->browser->load(url);
    m_impl->dialog->show();
    m_impl->dialog->raise();
    m_impl->dialog->activateWindow();
    return true;
#elif defined(Q_OS_ANDROID)
    m_impl->open = false;
    QPointer<WebPageWindow> self(this);
    AndroidBridge::WebPageCallbacks callbacks;
    callbacks.onDownload = [self](const QString &downloadUrl, const QString &fileName,
                                  const QString &pageUrl) {
        if (!self)
            return;
        const QUrl url(downloadUrl);
        const QUrl page(pageUrl);
        if (WebPageWindow::isHorizonResourceDownload(url, page)) {
            emit self->downloadRequested(url, fileName, page);
            return;
        }
        // 指定了保存目录（如 MinecraftMaps 地图自动存到当前存档文件夹）
        if (self->m_impl->shouldSaveDownload(page)) {
            self->m_impl->downloadFile(url, fileName);
            return;
        }
        // 普通网页里的下载（如基岩版网盘页的直链）：Windows 端由内嵌浏览器自己下载，
        // 安卓端没有默认下载器，交给系统浏览器接着下
        const QString scheme = url.scheme().toLower();
        if ((scheme == QLatin1String("http") || scheme == QLatin1String("https"))
            && url.isValid())
            QDesktopServices::openUrl(url);
    };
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
    AndroidBridge::setWebPageTranslationScript(horizonWebTranslateScript());
    const bool started = AndroidBridge::openWebPage(
        url.toString(),
        displayTitle,
        trText("这个网页在方块盒子内置窗口中打开"),
        accentColor().name(),
        callbacks,
        stayHosts.join(QLatin1Char(',')));
    m_impl->open = started;
    return started;
#else
    Q_UNUSED(stayHosts)
    return false;
#endif
}

void WebPageWindow::close()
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
        AndroidBridge::closeWebPage();
    m_impl->open = false;
#endif
}

void WebPageWindow::raise()
{
#if defined(Q_OS_WIN)
    if (m_impl && m_impl->dialog) {
        m_impl->dialog->show();
        m_impl->dialog->raise();
        m_impl->dialog->activateWindow();
    }
#endif
}

bool WebPageWindow::isOpen() const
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

QUrl WebPageWindow::currentUrl() const
{
    if (!m_impl)
        return QUrl();
#if defined(Q_OS_WIN)
    return m_impl->browser ? m_impl->browser->currentUrl() : m_impl->url;
#else
    return m_impl->url;
#endif
}

void WebPageWindow::setDownloadStatus(const QString &text, bool busy)
{
    if (!m_impl)
        return;
    const QString display = text.trimmed();
#if defined(Q_OS_WIN)
    if (!m_impl->footerHint)
        return;
    m_impl->footerHint->setText(display.isEmpty()
                                    ? trText("这个网页在方块盒子内置窗口中打开")
                                    : display);
    m_impl->footerHint->setProperty("busy", busy);
    if (QStyle *style = m_impl->footerHint->style()) {
        style->unpolish(m_impl->footerHint);
        style->polish(m_impl->footerHint);
    }
#elif defined(Q_OS_ANDROID)
    AndroidBridge::setWebPageStatus(display, busy);
#else
    Q_UNUSED(busy);
#endif
}
