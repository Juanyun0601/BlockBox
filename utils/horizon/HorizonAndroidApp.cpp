/**
 * @file   HorizonAndroidApp.cpp
 * @brief  安卓端 Rust 版（Starling / 原 Horizon Android）的检测、下载与启动实现
 * @author BlockBox Team
 * @date   2026-12-11
 */
#include "HorizonAndroidApp.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QStandardPaths>
#include <QSysInfo>
#include <QUrl>
#include <QVersionNumber>

#include "utils/AndroidBridge.h"
#include "utils/horizon/HorizonDownload.h"

#ifdef Q_OS_ANDROID
#include <QJniObject>
#endif

namespace HorizonAndroidApp {

namespace {

/** 一小时内不重复请求发行版接口，避免来回切页把 GitHub 限额刷光 */
const qint64 kReleaseCacheMs = 60 * 60 * 1000;

QString normaliseTag(const QString &tag)
{
    QString value = tag.trimmed();
    if (value.startsWith(QLatin1Char('v')) || value.startsWith(QLatin1Char('V')))
        value.remove(0, 1);
    return value;
}

bool looksLikePort(const QString &packageId)
{
    if (knownPackageIds().contains(packageId))
        return true;

    // 包名再改时的兜底：名字里同时带 starling，或者同时带 horizon 与 android/minecraft
    const QString lower = packageId.toLower();
    if (lower.contains(QStringLiteral("starling")))
        return true;
    if (lower.contains(QStringLiteral("horizon"))
        && (lower.contains(QStringLiteral("android"))
            || lower.contains(QStringLiteral("minecraft"))))
        return true;
    return false;
}

#ifdef Q_OS_ANDROID

QJniObject activityContext()
{
    return QNativeInterface::QAndroidApplication::context();
}

QJniObject packageManager()
{
    QJniObject activity = activityContext();
    if (!activity.isValid())
        return {};
    return activity.callObjectMethod("getPackageManager",
                                     "()Landroid/content/pm/PackageManager;");
}

/** 系统里所有可见应用的包名（安卓 11+ 需要清单里的 <queries> 才看得见） */
QStringList visiblePackages()
{
    QStringList result;
    QJniObject pm = packageManager();
    if (!pm.isValid())
        return result;

    QJniObject list = pm.callObjectMethod("getInstalledPackages",
                                          "(I)Ljava/util/List;", jint(0));
    if (!list.isValid())
        return result;

    const jint count = list.callMethod<jint>("size");
    for (jint i = 0; i < count; ++i) {
        QJniObject info = list.callObjectMethod("get", "(I)Ljava/lang/Object;", i);
        if (!info.isValid())
            continue;
        QJniObject name = info.getObjectField("packageName", "Ljava/lang/String;");
        if (!name.isValid())
            continue;
        const QString packageId = name.toString();
        if (!packageId.isEmpty())
            result.append(packageId);
    }
    return result;
}

QString packageVersionName(const QString &packageId)
{
    QJniObject pm = packageManager();
    if (!pm.isValid())
        return {};

    QJniObject info = pm.callObjectMethod(
        "getPackageInfo",
        "(Ljava/lang/String;I)Landroid/content/pm/PackageInfo;",
        QJniObject::fromString(packageId).object<jstring>(), jint(0));
    if (!info.isValid())
        return {};

    QJniObject version = info.getObjectField("versionName", "Ljava/lang/String;");
    return version.isValid() ? version.toString() : QString();
}

#else // 桌面：没有安卓运行时，下面几个函数只作为占位

QStringList visiblePackages() { return {}; }
QString packageVersionName(const QString &) { return {}; }

#endif // Q_OS_ANDROID

} // namespace

bool isAndroidRuntime()
{
#ifdef Q_OS_ANDROID
    return true;
#else
    return false;
#endif
}

QStringList knownPackageIds()
{
    // 第一行是上游现在的包名；其余是改名 / 开发版可能用的写法，
    // 真正判断时还会走 looksLikePort() 的模糊匹配兜底
    return {QStringLiteral("dev.horizon.android"),
            QStringLiteral("dev.horizon.android.dev"),
            QStringLiteral("dev.starling.android"),
            QStringLiteral("com.starling.android"),
            QStringLiteral("io.github.starling.android")};
}

InstalledInfo installed()
{
    InstalledInfo info;
    if (!isAndroidRuntime())
        return info;

    const QStringList packages = visiblePackages();
    QString hit;
    for (const QString &known : knownPackageIds()) {
        if (packages.contains(known)) {
            hit = known;
            break;
        }
    }
    if (hit.isEmpty()) {
        for (const QString &packageId : packages) {
            if (looksLikePort(packageId)) {
                hit = packageId;
                break;
            }
        }
    }
    if (hit.isEmpty())
        return info;

    info.installed = true;
    info.packageId = hit;
    info.versionName = packageVersionName(hit);
    return info;
}

QString deviceAbi()
{
    const QString arch = QSysInfo::currentCpuArchitecture().toLower();
    if (arch.contains(QStringLiteral("arm64")) || arch.contains(QStringLiteral("aarch64")))
        return QStringLiteral("arm64-v8a");
    if (arch.startsWith(QStringLiteral("arm")))
        return QStringLiteral("armeabi-v7a");
    if (arch.contains(QStringLiteral("x86_64")) || arch.contains(QStringLiteral("x64")))
        return QStringLiteral("x86_64");
    if (arch.contains(QStringLiteral("x86")) || arch.contains(QStringLiteral("i386"))
        || arch.contains(QStringLiteral("i686")))
        return QStringLiteral("x86");
    return arch;
}

QString releasesPageUrl()
{
    return QStringLiteral("https://github.com/starling-client/starling/releases");
}

QString releaseApiUrl()
{
    return QStringLiteral("https://api.github.com/repos/starling-client/starling/releases/latest");
}

QString downloadDir()
{
    // 优先落到外置存储，用户能在文件管理器里找到安装包，系统安装器也直接读得到；
    // 没有「所有文件访问」权限（安卓 11+ 常见）时退到应用私有目录，FileProvider 同样能分享
    const QString external =
        QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
        + QStringLiteral("/BlockBox/horizon-android");
    if (QDir(external).exists() || QDir().mkpath(external))
        return external;

    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
           + QStringLiteral("/horizon-android");
}

// ───────────────────────────── 服务 ─────────────────────────────

Service *Service::instance()
{
    static Service *service = new Service(qApp);
    return service;
}

Service::Service(QObject *parent)
    : QObject(parent)
{
    m_network = new QNetworkAccessManager(this);
}

bool Service::isDownloading() const
{
    return m_download && m_download->isRunning();
}

bool Service::updateAvailable() const
{
    if (!m_installed.installed || !m_latest.valid)
        return false;

    const QString current = normaliseTag(m_installed.versionName);
    const QString target = normaliseTag(m_latest.tag);
    if (current.isEmpty() || target.isEmpty())
        return true;

    const QVersionNumber lhs = QVersionNumber::fromString(current);
    const QVersionNumber rhs = QVersionNumber::fromString(target);
    if (!lhs.isNull() && !rhs.isNull())
        return QVersionNumber::compare(lhs, rhs) < 0;
    return current != target;
}

void Service::refresh()
{
    const InstalledInfo info = installed();
    const bool changed = info.installed != m_installed.installed
                         || info.packageId != m_installed.packageId
                         || info.versionName != m_installed.versionName;
    m_installed = info;

    if (changed)
        emit stateChanged();

    fetchLatest(false);
}

void Service::fetchLatest(bool force)
{
    if (!isAndroidRuntime())
        return;
    if (m_reply)
        return;
    if (!force && m_latest.valid && m_lastFetch.isValid()
        && m_lastFetch.msecsTo(QDateTime::currentDateTime()) < kReleaseCacheMs) {
        return;
    }

    QNetworkRequest request{QUrl(releaseApiUrl())};
    request.setRawHeader("User-Agent", "BlockBox");
    request.setRawHeader("Accept", "application/vnd.github+json");

    m_reply = m_network->get(request);
    connect(m_reply, &QNetworkReply::finished, this, [this]() {
        QNetworkReply *reply = m_reply;
        m_reply = nullptr;
        if (!reply)
            return;

        const QByteArray payload = reply->readAll();
        const QNetworkReply::NetworkError error = reply->error();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        reply->deleteLater();

        if (error != QNetworkReply::NoError || status >= 400) {
            QString message;
            if (status == 403)
                message = tr("GitHub 接口访问太频繁，稍后再试，或直接到发布页手动下载。");
            else if (status == 404)
                message = tr("上游仓库或发行版不存在，可能又改名了。");
            else
                message = tr("查询最新版本失败：%1").arg(reply->errorString());
            setError(message);
            emit releaseFailed(message);
            return;
        }

        applyReleaseJson(payload);
    });
}

void Service::applyReleaseJson(const QByteArray &payload)
{
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(payload, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        const QString message = tr("发行版信息解析失败，上游格式可能变了。");
        setError(message);
        emit releaseFailed(message);
        return;
    }

    const QJsonObject object = document.object();
    ReleaseInfo release;
    release.tag = object.value(QStringLiteral("tag_name")).toString();
    release.name = object.value(QStringLiteral("name")).toString();
    release.pageUrl = object.value(QStringLiteral("html_url")).toString();
    release.publishedAt = QDateTime::fromString(
        object.value(QStringLiteral("published_at")).toString(), Qt::ISODate);

    const QString abi = deviceAbi();
    const QJsonArray assets = object.value(QStringLiteral("assets")).toArray();
    // 先按本机 ABI 精确挑，挑不到再退到任意 APK（至少能装上，架构不对时装不上系统会提示）
    for (const QJsonValue &value : assets) {
        const QJsonObject asset = value.toObject();
        const QString name = asset.value(QStringLiteral("name")).toString();
        if (!name.endsWith(QStringLiteral(".apk"), Qt::CaseInsensitive))
            continue;
        if (!name.contains(abi, Qt::CaseInsensitive))
            continue;
        release.apkAssetName = name;
        release.apkUrl = asset.value(QStringLiteral("browser_download_url")).toString();
        release.apkSize = static_cast<qint64>(
            asset.value(QStringLiteral("size")).toDouble());
        break;
    }
    if (release.apkUrl.isEmpty()) {
        for (const QJsonValue &value : assets) {
            const QJsonObject asset = value.toObject();
            const QString name = asset.value(QStringLiteral("name")).toString();
            if (!name.endsWith(QStringLiteral(".apk"), Qt::CaseInsensitive))
                continue;
            release.apkAssetName = name;
            release.apkUrl = asset.value(QStringLiteral("browser_download_url")).toString();
            release.apkSize = static_cast<qint64>(
                asset.value(QStringLiteral("size")).toDouble());
            break;
        }
    }

    if (release.tag.isEmpty() || release.apkUrl.isEmpty()) {
        const QString message = tr("最新发行版里没有安卓安装包（可能只发了别的平台）。");
        setError(message);
        emit releaseFailed(message);
        return;
    }

    release.valid = true;
    m_latest = release;
    m_lastFetch = QDateTime::currentDateTime();
    setError(QString());
    emit stateChanged();
}

void Service::installLatest()
{
    if (!isAndroidRuntime()) {
        emit installFinished(false, tr("只有安卓端需要下载安卓安装包。"));
        return;
    }
    if (isDownloading()) {
        emit installFinished(false, tr("安装包正在下载，请稍候。"));
        return;
    }
    if (!m_latest.valid || m_latest.apkUrl.isEmpty()) {
        emit installFinished(false,
                             tr("还没有拿到下载地址，请先点「检查更新」再试。"));
        return;
    }

    QDir dir(downloadDir());
    if (!dir.exists() && !QDir().mkpath(dir.absolutePath())) {
        emit installFinished(false, tr("无法创建下载目录：%1").arg(dir.absolutePath()));
        return;
    }

    QString fileName = m_latest.apkAssetName;
    if (fileName.isEmpty())
        fileName = QStringLiteral("starling-%1.apk").arg(normaliseTag(m_latest.tag));
    fileName.replace(QStringLiteral("/"), QStringLiteral("_"));
    fileName.replace(QStringLiteral("\\"), QStringLiteral("_"));

    const QString target = QDir::cleanPath(dir.filePath(fileName));
    // 已经下过同一个包就别再下一次
    if (QFileInfo::exists(target) && m_latest.apkSize > 0
        && QFileInfo(target).size() == m_latest.apkSize) {
        onDownloadFinished(true, QString(), target);
        return;
    }

    if (m_download) {
        m_download->deleteLater();
        m_download = nullptr;
    }
    m_download = new HorizonDownload(this);
    connect(m_download, &HorizonDownload::progress, this, &Service::downloadProgress);
    connect(m_download, &HorizonDownload::finished, this,
            [this](bool ok, const QString &error, const QString &path) {
        onDownloadFinished(ok, error, path);
    });

    m_download->start(QStringList{m_latest.apkUrl}, target, QString(), m_latest.apkSize);
}

void Service::cancelInstall()
{
    if (m_download && m_download->isRunning())
        m_download->abort();
}

void Service::onDownloadFinished(bool ok, const QString &error, const QString &path)
{
    if (m_download) {
        m_download->deleteLater();
        m_download = nullptr;
    }

    if (!ok) {
        const QString message = tr("下载安装包失败：%1").arg(error);
        setError(message);
        emit installFinished(false, message);
        return;
    }

    if (!AndroidBridge::installApk(path)) {
        // 拿不到系统安装器时至少把包分享出去，用户可以从文件管理器手动装
        AndroidBridge::shareFile(path, QStringLiteral("application/vnd.android.package-archive"));
        const QString message =
            tr("安装包已下载到：%1\n无法直接唤起安装器，已尝试分享该文件，"
               "也可以到文件管理器里手动安装。").arg(QDir::toNativeSeparators(path));
        setError(message);
        emit installFinished(false, message);
        return;
    }

    setError(QString());
    emit installFinished(true, tr("安装包已下载，请在弹出的系统安装器里确认安装。"));
}

bool Service::launch(QString *error)
{
    if (!isAndroidRuntime()) {
        if (error)
            *error = tr("安卓安装包只能在安卓设备上启动。");
        return false;
    }

    m_installed = installed();
    if (!m_installed.installed) {
        if (error)
            *error = tr("还没有安装手机版 Rust 版，先点「下载并安装」。");
        return false;
    }

    if (!AndroidBridge::launchApp(m_installed.packageId)) {
        if (error)
            *error = tr("启动失败：系统拒绝打开 %1。").arg(m_installed.packageId);
        return false;
    }
    return true;
}

void Service::setError(const QString &message)
{
    m_error = message;
}

} // namespace HorizonAndroidApp
