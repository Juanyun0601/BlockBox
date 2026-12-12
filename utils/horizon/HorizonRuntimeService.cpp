/**
 * @file   HorizonRuntimeService.cpp
 * @brief  Horizon 运行时的检测、下载、校验与安装实现
 * @author BlockBox Team
 * @date   2026-12-05
 */
#include "HorizonRuntimeService.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkRequest>
#include <QProcess>
#include <QRegularExpression>
#include <QTimer>
#include <QUrl>

#include "HorizonDownload.h"
#include "HorizonPaths.h"
#include "utils/RuntimeArchive.h"

namespace {

QNetworkRequest makeRequest(const QUrl &url)
{
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("BlockBox/1.0"));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(30000);
    return request;
}

} // namespace

HorizonRuntimeService *HorizonRuntimeService::s_instance = nullptr;

HorizonRuntimeService *HorizonRuntimeService::instance()
{
    if (!s_instance)
        s_instance = new HorizonRuntimeService();
    return s_instance;
}

HorizonRuntimeService::HorizonRuntimeService(QObject *parent)
    : QObject(parent)
    , m_manager(new QNetworkAccessManager(this))
    , m_download(new HorizonDownload(this))
{
    connect(m_download, &HorizonDownload::progress, this, &HorizonRuntimeService::onDownloadProgress);
    connect(m_download, &HorizonDownload::finished, this, &HorizonRuntimeService::onDownloadFinished);
    connect(m_download, &HorizonDownload::sourceChanged, this, [this](const QString &url) {
        emit logLine(tr("方块盒子镜像不可用，改用：%1").arg(url));
    });
}

bool HorizonRuntimeService::isBusy() const
{
    return m_download->isRunning() || m_phase != Phase::Idle;
}

void HorizonRuntimeService::setState(State state)
{
    if (m_state == state)
        return;
    m_state = state;
    emit stateChanged();
}

void HorizonRuntimeService::refresh()
{
    locateExistingLauncher();
    if (m_exePath.isEmpty()) {
        setState(State::Missing);
        return;
    }
    queryVersion();
}

void HorizonRuntimeService::locateExistingLauncher()
{
    const QString expected = HorizonPaths::launcherExe();
    if (QFileInfo::exists(expected)) {
        m_exePath = expected;
        return;
    }
    // macOS 的启动器在 Horizon.app 里，Windows/Linux 个别版本会多套一层目录
    const QString found = findLauncherBinary(HorizonPaths::runtimeRoot());
    if (!found.isEmpty())
        m_exePath = found;
}

QString HorizonRuntimeService::findLauncherBinary(const QString &rootDir)
{
    const QString exeName = QStringLiteral("horizon-launcher") + HorizonPaths::binarySuffix();
    QDirIterator it(rootDir, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString path = it.next();
        const QString name = QFileInfo(path).fileName();
        if (name.compare(exeName, Qt::CaseInsensitive) == 0
            || name.compare(QStringLiteral("horizon-launcher"), Qt::CaseInsensitive) == 0)
            return path;
    }
    return QString();
}

void HorizonRuntimeService::queryVersion()
{
    if (m_exePath.isEmpty() || !QFileInfo::exists(m_exePath)) {
        setState(State::Missing);
        return;
    }

    auto *proc = new QProcess(this);
    HorizonPaths::hideConsoleWindow(proc);
    proc->setProcessChannelMode(QProcess::MergedChannels);
    proc->setProgram(m_exePath);
    proc->setArguments({QStringLiteral("--version")});

    const bool probeForInstall = m_pendingInstall;
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this, proc, probeForInstall](int exitCode, QProcess::ExitStatus status) {
                const QString output = QString::fromUtf8(proc->readAll()).trimmed();
                proc->deleteLater();

                QString version;
                static const QRegularExpression versionRe(QStringLiteral("horizon-launcher\\s+(\\S+)"));
                const QRegularExpressionMatch match = versionRe.match(output);
                if (match.hasMatch())
                    version = match.captured(1).trimmed();

                if (status == QProcess::NormalExit && exitCode == 0 && !version.isEmpty()) {
                    m_version = version;
                    if (m_exePath != HorizonPaths::launcherExe())
                        m_exePath = QFileInfo(m_exePath).absoluteFilePath();
                    setState(State::Ready);
                    if (probeForInstall) {
                        m_pendingInstall = false;
                        finishInstall(true, tr("运行时已就绪：%1").arg(version));
                    }
                } else {
                    setState(State::Broken);
                    if (probeForInstall) {
                        m_pendingInstall = false;
                        finishInstall(false, tr("运行时文件跑不起来：%1").arg(output));
                    }
                }
            });

    connect(proc, &QProcess::errorOccurred, this, [this, proc, probeForInstall](QProcess::ProcessError) {
        if (proc->state() != QProcess::NotRunning)
            return;
        const QString error = proc->errorString();
        proc->deleteLater();
        setState(State::Broken);
        if (probeForInstall) {
            m_pendingInstall = false;
            finishInstall(false, tr("无法启动运行时：%1").arg(error));
        }
    });

    // 自检最多等 10 秒，卡住就当作不可用
    QTimer::singleShot(10000, proc, [proc]() {
        if (proc->state() != QProcess::NotRunning)
            proc->kill();
    });

    proc->start();
}

void HorizonRuntimeService::fetchLatest()
{
    if (m_fetchingLatest)
        return;
    m_fetchingLatest = true;
    m_latestError.clear();

    // 官方页面只认 playhorizon.dev；用户换了镜像时直接走镜像的 releases.json，
    // 不再先去撞一个很可能是墙外/不可达的网页。
    const bool customMirror =
        HorizonPaths::mirrorBase() != QStringLiteral("https://dl.playhorizon.dev");
    m_phase = customMirror ? Phase::Json : Phase::Page;
    const QUrl url(customMirror ? HorizonPaths::releasesJsonUrl()
                                : HorizonPaths::releasesPageUrl());
    m_reply = m_manager->get(makeRequest(url));
    connect(m_reply, &QNetworkReply::finished, this, &HorizonRuntimeService::onNetworkFinished);
}

void HorizonRuntimeService::onNetworkFinished()
{
    if (!m_reply)
        return;

    QNetworkReply *reply = m_reply;
    m_reply = nullptr;
    reply->deleteLater();

    const Phase phase = m_phase;
    m_phase = Phase::Idle;

    if (reply->error() != QNetworkReply::NoError) {
        if (reply->error() == QNetworkReply::OperationCanceledError) {
            m_fetchingLatest = false;
            m_pendingInstall = false;
            return;
        }
        if (phase == Phase::Page) {
            // 官网打不开时退回 GitHub 风格的 release 列表
            m_phase = Phase::Json;
            m_reply = m_manager->get(makeRequest(QUrl(HorizonPaths::releasesJsonUrl())));
            connect(m_reply, &QNetworkReply::finished, this, &HorizonRuntimeService::onNetworkFinished);
            return;
        }
        m_fetchingLatest = false;
        m_latestError = tr("查询运行时最新版本失败：%1").arg(reply->errorString());
        emit latestChanged();
        if (m_pendingInstall) {
            m_pendingInstall = false;
            finishInstall(false, m_latestError);
        }
        return;
    }

    const QByteArray body = reply->readAll();
    switch (phase) {
    case Phase::Page:
        parseReleasesPage(body);
        break;
    case Phase::Json:
        parseReleasesJson(body);
        break;
    case Phase::Sums:
        break;
    default:
        break;
    }
}

void HorizonRuntimeService::parseReleasesPage(const QByteArray &html)
{
    const QString text = QString::fromUtf8(html);
    const QString assetName = HorizonPaths::launcherAssetName();

    static const QRegularExpression linkRe(
        QStringLiteral("https://dl\\.playhorizon\\.dev/(launcher%40[^/\"'<>\\s]+)/([^/\"'<>\\s]+)"));
    QRegularExpressionMatchIterator it = linkRe.globalMatch(text);
    while (it.hasNext()) {
        const QRegularExpressionMatch match = it.next();
        const QString file = match.captured(2);
        if (file.compare(assetName, Qt::CaseInsensitive) != 0)
            continue;

        QString version = match.captured(1);
        version.remove(QStringLiteral("launcher%40"));

        const QString url = HorizonPaths::mirrorBase() + QLatin1Char('/')
                            + match.captured(1) + QLatin1Char('/') + file;
        const QString sumsUrl = url.left(url.lastIndexOf(QLatin1Char('/')) + 1) + QStringLiteral("SHA256SUMS");

        m_latestVersion = version;
        m_latestUrl = url;
        m_latestAssetName = file;
        fetchSums(sumsUrl, file);
        return;
    }

    // 页面上没有本平台的包：退回 release 列表再试一次
    m_phase = Phase::Json;
    m_reply = m_manager->get(makeRequest(QUrl(HorizonPaths::releasesJsonUrl())));
    connect(m_reply, &QNetworkReply::finished, this, &HorizonRuntimeService::onNetworkFinished);
}

void HorizonRuntimeService::parseReleasesJson(const QByteArray &json)
{
    const QJsonDocument doc = QJsonDocument::fromJson(json);
    if (!doc.isArray()) {
        m_fetchingLatest = false;
        m_latestError = tr("官方发布列表无法识别。");
        emit latestChanged();
        if (m_pendingInstall) {
            m_pendingInstall = false;
            finishInstall(false, m_latestError);
        }
        return;
    }

    const QString assetName = HorizonPaths::launcherAssetName();
    const QJsonArray releases = doc.array();
    for (const QJsonValue &value : releases) {
        const QJsonObject release = value.toObject();
        const QString tag = release.value(QStringLiteral("tag_name")).toString();
        if (!tag.startsWith(QStringLiteral("launcher@")))
            continue;

        QString downloadUrl;
        QString sumsUrl;
        const QJsonArray assets = release.value(QStringLiteral("assets")).toArray();
        for (const QJsonValue &assetValue : assets) {
            const QJsonObject asset = assetValue.toObject();
            const QString name = asset.value(QStringLiteral("name")).toString();
            const QString url = asset.value(QStringLiteral("browser_download_url")).toString();
            if (name.compare(assetName, Qt::CaseInsensitive) == 0)
                downloadUrl = url;
            else if (name == QStringLiteral("SHA256SUMS"))
                sumsUrl = url;
        }

        if (downloadUrl.isEmpty())
            continue;

        QString version = tag;
        version.remove(QStringLiteral("launcher@"));
        m_latestVersion = version;
        m_latestUrl = downloadUrl;
        m_latestAssetName = assetName;

        if (sumsUrl.isEmpty()) {
            // 没有校验文件时拒绝安装：宁可让用户手动装
            m_fetchingLatest = false;
            m_latestError = tr("官方发布里没有校验文件（SHA256SUMS），为安全起见不自动安装。");
            emit latestChanged();
            if (m_pendingInstall) {
                m_pendingInstall = false;
                finishInstall(false, m_latestError);
            }
            return;
        }

        fetchSums(sumsUrl, assetName);
        return;
    }

    m_fetchingLatest = false;
    m_latestError = tr("官方还没有为当前系统准备 Rust 版运行时。");
    emit latestChanged();
    if (m_pendingInstall) {
        m_pendingInstall = false;
        finishInstall(false, m_latestError);
    }
}

void HorizonRuntimeService::fetchSums(const QString &sumsUrl, const QString &assetName)
{
    m_phase = Phase::Sums;
    m_pendingSumsBase = sumsUrl;

    m_reply = m_manager->get(makeRequest(QUrl(sumsUrl)));
    connect(m_reply, &QNetworkReply::finished, this, [this, assetName]() {
        if (!m_reply)
            return;
        QNetworkReply *reply = m_reply;
        m_reply = nullptr;
        reply->deleteLater();
        m_phase = Phase::Idle;

        if (reply->error() != QNetworkReply::NoError) {
            m_fetchingLatest = false;
            m_latestError = tr("读取校验文件失败：%1").arg(reply->errorString());
            emit latestChanged();
            if (m_pendingInstall) {
                m_pendingInstall = false;
                finishInstall(false, m_latestError);
            }
            return;
        }

        const QStringList lines = QString::fromUtf8(reply->readAll()).split(QLatin1Char('\n'));
        static const QRegularExpression hashRe(QStringLiteral("^[0-9a-fA-F]{64}$"));
        QString sha;
        for (const QString &line : lines) {
            const QStringList parts = line.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
            if (parts.size() < 2)
                continue;
            QString name = parts.last();
            if (name.startsWith(QLatin1Char('*')))
                name.remove(0, 1);
            if (name.compare(assetName, Qt::CaseInsensitive) != 0)
                continue;
            for (const QString &part : parts) {
                if (hashRe.match(part).hasMatch()) {
                    sha = part.toLower();
                    break;
                }
            }
            if (!sha.isEmpty())
                break;
        }

        m_fetchingLatest = false;
        if (sha.isEmpty()) {
            m_latestError = tr("校验文件里没有当前系统运行时的记录，为安全起见不自动安装。");
            emit latestChanged();
            if (m_pendingInstall) {
                m_pendingInstall = false;
                finishInstall(false, m_latestError);
            }
            return;
        }

        m_latestSha = sha;
        m_latestError.clear();
        emit latestChanged();

        if (m_pendingInstall)
            beginDownload();
    });
}

void HorizonRuntimeService::installLatest()
{
    if (m_download->isRunning() || m_pendingInstall) {
        emit installFinished(false, tr("已经有下载任务在进行中。"));
        return;
    }

    m_pendingInstall = true;
    if (m_latestUrl.isEmpty() || m_latestSha.isEmpty()) {
        // 正在查最新版本时不必打断：查完会直接接着下载
        if (!m_fetchingLatest)
            fetchLatest();
        return;
    }
    beginDownload();
}

void HorizonRuntimeService::beginDownload()
{
    if (!m_pendingInstall)
        m_pendingInstall = true;

    HorizonPaths::ensureBaseDirs();
    const QString fileName = QStringLiteral("horizon-launcher-%1%2")
                                 .arg(m_latestVersion,
                                      m_latestAssetName.endsWith(QStringLiteral(".tar.gz"))
                                          ? QStringLiteral(".tar.gz")
                                          : QStringLiteral(".zip"));
    const QString dest = HorizonPaths::downloadsRoot() + QLatin1Char('/') + fileName;

    emit installProgress(tr("下载运行时"), 0);
    // 方块盒子镜像优先，失败自动回退到官方源
    m_download->start(HorizonPaths::downloadCandidates(m_latestUrl), dest, m_latestSha);
}

void HorizonRuntimeService::onDownloadProgress(qint64 received, qint64 total)
{
    int percent = -1;
    if (total > 0)
        percent = static_cast<int>(received * 70 / total);
    emit installProgress(tr("下载运行时"), percent);
}

void HorizonRuntimeService::onDownloadFinished(bool ok, const QString &error, const QString &path)
{
    if (!ok) {
        m_pendingInstall = false;
        finishInstall(false, error);
        return;
    }
    extractAndInstall(path);
}

void HorizonRuntimeService::extractAndInstall(const QString &archivePath)
{
    const QString staging = HorizonPaths::runtimeRoot() + QStringLiteral("/.launcher-staging");
    QDir(staging).removeRecursively();
    QDir().mkpath(staging);

    emit installProgress(tr("解压运行时"), 0);
    QString error;
    const bool extracted = RuntimeArchive::extract(
        archivePath, staging, &error, [this](int percent, const QString &stage) {
            emit installProgress(stage.isEmpty() ? tr("解压运行时") : stage, 70 + percent * 20 / 100);
        });
    if (!extracted) {
        QDir(staging).removeRecursively();
        QFile::remove(archivePath);
        m_pendingInstall = false;
        finishInstall(false, tr("解压运行时失败：%1").arg(error));
        return;
    }

    const QString binary = findLauncherBinary(staging);
    if (binary.isEmpty()) {
        QDir(staging).removeRecursively();
        QFile::remove(archivePath);
        m_pendingInstall = false;
        finishInstall(false, tr("运行时压缩包里没有启动器程序。"));
        return;
    }

    QDir().mkpath(HorizonPaths::runtimeRoot());

    const QString target = HorizonPaths::launcherExe();
    // macOS 的启动器在 .app 里，整套一起搬；其他平台只搬可执行文件
    if (binary.contains(QStringLiteral(".app/"))) {
        const int appIndex = binary.indexOf(QStringLiteral(".app/"));
        const QString bundle = binary.left(appIndex + 4);
        const QString bundleName = QFileInfo(bundle).fileName();
        const QString bundleTarget = HorizonPaths::runtimeRoot() + QLatin1Char('/') + bundleName;
        QDir(bundleTarget).removeRecursively();
        if (!QDir().rename(bundle, bundleTarget)) {
            QDir(staging).removeRecursively();
            QFile::remove(archivePath);
            m_pendingInstall = false;
            finishInstall(false, tr("无法把 Horizon.app 放进运行时目录。"));
            return;
        }
        m_exePath = findLauncherBinary(bundleTarget);
    } else {
        if (QFileInfo::exists(target))
            QFile::remove(target);
        if (!QFile::copy(binary, target)) {
            QDir(staging).removeRecursively();
            QFile::remove(archivePath);
            m_pendingInstall = false;
            finishInstall(false, tr("无法把启动器写入 %1。").arg(target));
            return;
        }
#ifndef Q_OS_WIN
        QFile::setPermissions(target, QFile::permissions(target) | QFileDevice::ExeOwner
                                           | QFileDevice::ExeUser | QFileDevice::ExeGroup);
#endif
        m_exePath = target;
    }

    QDir(staging).removeRecursively();
    QFile::remove(archivePath);

    emit installProgress(tr("自检运行时"), 95);

    // 装完立刻自检一次，确认真的能跑
    m_pendingInstall = true;
    m_version.clear();
    queryVersion();
}

void HorizonRuntimeService::finishInstall(bool ok, const QString &message)
{
    m_pendingInstall = false;
    emit installProgress(ok ? tr("运行时已就绪") : tr("安装失败"), ok ? 100 : -1);
    emit installFinished(ok, message);
}

void HorizonRuntimeService::abortInstall()
{
    if (m_download->isRunning())
        m_download->abort();

    // 先摘掉 m_reply 再 abort：abort() 会同步发出 finished，onNetworkFinished
    // 里也会把 m_reply 清空，回头再解引用就成空指针了
    QNetworkReply *reply = m_reply;
    m_reply = nullptr;
    if (reply) {
        reply->abort();
        reply->deleteLater();
    }
    m_phase = Phase::Idle;
    m_fetchingLatest = false;
    m_pendingInstall = false;
    emit installProgress(tr("已取消"), -1);
}
