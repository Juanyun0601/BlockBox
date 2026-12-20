/**
 * @file   HorizonModsService.cpp
 * @brief  Rust 版资源搜索 / 安装实现
 * @author BlockBox Team
 * @date   2026-12-06
 */
#include "HorizonModsService.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QStringList>
#include <QTimer>
#include <QUrl>

#include <algorithm>
#include <functional>
#include <memory>

#include "HorizonAndroidApp.h"
#include "HorizonDownload.h"
#include "HorizonInstanceManager.h"
#include "HorizonPaths.h"
#include "HorizonRuntimeService.h"
#include "utils/DownloadTaskManager.h"

namespace {

void consumeLines(QByteArray &buffer, const QByteArray &chunk,
                  const std::function<void(const QString &)> &onLine)
{
    buffer.append(chunk);
    int index = buffer.indexOf('\n');
    while (index >= 0) {
        QByteArray line = buffer.left(index);
        buffer.remove(0, index + 1);
        if (line.endsWith('\r'))
            line.chop(1);
        onLine(QString::fromUtf8(line));
        index = buffer.indexOf('\n');
    }
}

const char *kRegistryIndexUrl = "https://horizon-rust.github.io/horizon-mods/index.json";
const qint64 kRegistryIndexFreshMs = 10 * 60 * 1000;

QString indexCachePath()
{
    return HorizonPaths::dataRoot() + QStringLiteral("/mods-index.json");
}

QString joinStringArray(const QJsonValue &value)
{
    QStringList parts;
    if (value.isArray()) {
        const QJsonArray array = value.toArray();
        for (const QJsonValue &entry : array) {
            const QString text = entry.toString().trimmed();
            if (!text.isEmpty())
                parts << text;
        }
    } else if (value.isString()) {
        const QString text = value.toString().trimmed();
        if (!text.isEmpty())
            parts << text;
    }
    return parts.join(QStringLiteral(", "));
}

bool indexKindMatches(HorizonModsService::Kind kind, const QString &indexKind)
{
    if (kind == HorizonModsService::Kind::Mod)
        return indexKind == QLatin1String("mod") || indexKind == QLatin1String("native-mod");
    if (kind == HorizonModsService::Kind::ResourcePack)
        return indexKind == QLatin1String("resourcepack");
    if (kind == HorizonModsService::Kind::ShaderPack)
        return indexKind == QLatin1String("shader") || indexKind == QLatin1String("shaderpack");
    if (kind == HorizonModsService::Kind::DataPack)
        return indexKind == QLatin1String("datapack");
    if (kind == HorizonModsService::Kind::Modpack)
        return indexKind == QLatin1String("modpack");
    return false;
}

QString contentLabelForKind(HorizonModsService::Kind kind)
{
    switch (kind) {
    case HorizonModsService::Kind::Mod:
        return QCoreApplication::translate("HorizonModsService", "模组");
    case HorizonModsService::Kind::ResourcePack:
        return QCoreApplication::translate("HorizonModsService", "资源包");
    case HorizonModsService::Kind::ShaderPack:
        return QCoreApplication::translate("HorizonModsService", "光影包");
    case HorizonModsService::Kind::DataPack:
        return QCoreApplication::translate("HorizonModsService", "数据包");
    case HorizonModsService::Kind::Modpack:
        return QCoreApplication::translate("HorizonModsService", "整合包");
    }
    return QString();
}

QString fileNameForKind(HorizonModsService::Kind kind, const HorizonModItem &item)
{
    QString base = item.slug.trimmed().isEmpty() ? item.id : item.slug;
    switch (kind) {
    case HorizonModsService::Kind::Mod:          return base + QStringLiteral(".hmod");
    case HorizonModsService::Kind::ShaderPack:   return base + QStringLiteral(".hshader");
    case HorizonModsService::Kind::Modpack:      return base + QStringLiteral(".mrpack");
    case HorizonModsService::Kind::ResourcePack:
    case HorizonModsService::Kind::DataPack:     return base + QStringLiteral(".zip");
    }
    return base;
}

/// 从启动器缓存的注册表索引里找这个项目当前游戏版本要下的文件（名称和大小，用来算下载进度）
struct RegistryTargetFile
{
    QString name;
    qint64 size = 0;
    bool found = false;
};

RegistryTargetFile findRegistryTargetFile(const QString &homeDir, const QString &projectId)
{
    const QStringList indexPaths = {
        homeDir + QStringLiteral("/mod-browser/horizon-index.json"),
        HorizonPaths::runtimeRoot() + QStringLiteral("/mod-browser/horizon-index.json")
    };
    const QString gameVersion = HorizonPaths::gameVersion();
    for (const QString &path : indexPaths) {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly))
            continue;
        const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
        if (!document.isObject())
            continue;

        const QJsonObject root = document.object();
        QSet<QString> revokedShas;
        const QJsonArray revoked = root.value(QStringLiteral("revoked")).toArray();
        for (const QJsonValue &value : revoked) {
            const QJsonObject entry = value.toObject();
            if (entry.value(QStringLiteral("id")).toString() != projectId)
                continue;
            const QString sha = entry.value(QStringLiteral("sha256")).toString();
            if (!sha.isEmpty())
                revokedShas.insert(sha);
        }

        const QJsonArray projects = root.value(QStringLiteral("projects")).toArray();
        for (const QJsonValue &projectValue : projects) {
            const QJsonObject project = projectValue.toObject();
            if (project.value(QStringLiteral("id")).toString() != projectId)
                continue;
            const QJsonArray versions = project.value(QStringLiteral("versions")).toArray();
            for (const QJsonValue &versionValue : versions) {
                const QJsonObject version = versionValue.toObject();
                if (version.value(QStringLiteral("game")).toString() != gameVersion)
                    continue;
                const QJsonObject file = version.value(QStringLiteral("file")).toObject();
                if (revokedShas.contains(file.value(QStringLiteral("sha256")).toString()))
                    continue;
                RegistryTargetFile target;
                target.name = file.value(QStringLiteral("name")).toString();
                target.size = static_cast<qint64>(file.value(QStringLiteral("size")).toDouble());
                target.found = !target.name.isEmpty();
                if (target.found)
                    return target;
            }
        }
    }
    return {};
}

struct InstallProgressState
{
    bool lookedUp = false;
    int lookupAttempts = 0;
    QString expectedName;
    qint64 expectedSize = 0;
    qint64 lastBytes = -1;
    int lastPercent = 1;
};

/// 启动器把资源先下到 <实例>/mod-browser/downloads/.<文件名>.part，这里按已经写入的字节数估算进度
qint64 stagingPartBytes(const QString &homeDir, QString *partName = nullptr)
{
    QDir dir(homeDir + QStringLiteral("/mod-browser/downloads"));
    if (!dir.exists())
        return 0;
    qint64 total = 0;
    const QFileInfoList entries =
        dir.entryInfoList(QDir::Files | QDir::Hidden | QDir::NoDotAndDotDot);
    for (const QFileInfo &entry : entries) {
        const QString name = entry.fileName();
        if (!name.endsWith(QLatin1String(".part")))
            continue;
        total += entry.size();
        if (partName) {
            QString clean = name;
            if (clean.startsWith(QLatin1Char('.')))
                clean.remove(0, 1);
            if (clean.endsWith(QLatin1String(".part")))
                clean.chop(5);
            *partName = clean;
        }
    }
    return total;
}

/// 网页里点下载拿到的文件，在本地注册表索引里对应的那一条
struct LocalInstallPlan
{
    bool ok = false;
    QString projectId;
    QString version;
    QString fileName;
    QString sha256;
    qint64 size = 0;
    QString indexSourcePath;
    QString originalUrl;
};

QString localFileUrlForPath(const QString &path)
{
    QString normalized = QDir::fromNativeSeparators(QFileInfo(path).absoluteFilePath());
    if (!normalized.startsWith(QLatin1Char('/')))
        normalized.prepend(QLatin1Char('/'));
    return QStringLiteral("file://") + normalized;
}

LocalInstallPlan planLocalHorizonInstall(const QString &instanceDir,
                                         const HorizonModItem &item,
                                         const QString &requestedFileName)
{
    if (requestedFileName.isEmpty())
        return {};

    const QStringList indexPaths = {
        instanceDir + QStringLiteral("/mod-browser/horizon-index.json"),
        HorizonPaths::runtimeRoot() + QStringLiteral("/mod-browser/horizon-index.json"),
        HorizonPaths::dataRoot() + QStringLiteral("/mods-index.json")
    };
    const QString gameVersion = HorizonPaths::gameVersion();
    const QStringList wantedIds = {item.id, item.slug};

    for (const QString &path : indexPaths) {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly))
            continue;
        const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
        if (!document.isObject())
            continue;
        const QJsonObject root = document.object();
        const QJsonArray projects = root.value(QStringLiteral("projects")).toArray();
        const QJsonArray revoked = root.value(QStringLiteral("revoked")).toArray();

        for (const QJsonValue &projectValue : projects) {
            const QJsonObject project = projectValue.toObject();
            const QString id = project.value(QStringLiteral("id")).toString();
            bool idMatches = false;
            for (const QString &wanted : wantedIds) {
                if (!wanted.isEmpty() && wanted == id) {
                    idMatches = true;
                    break;
                }
            }
            if (!idMatches)
                continue;

            bool revokedProject = false;
            QSet<QString> revokedShas;
            for (const QJsonValue &revokedValue : revoked) {
                const QJsonObject entry = revokedValue.toObject();
                if (entry.value(QStringLiteral("id")).toString() != id)
                    continue;
                const QString sha = entry.value(QStringLiteral("sha256")).toString();
                if (sha.isEmpty())
                    revokedProject = true;
                else
                    revokedShas.insert(sha);
            }
            if (revokedProject)
                continue;

            const QJsonArray versions = project.value(QStringLiteral("versions")).toArray();
            for (const QJsonValue &versionValue : versions) {
                const QJsonObject version = versionValue.toObject();
                if (version.value(QStringLiteral("game")).toString() != gameVersion)
                    continue;
                const QJsonObject file = version.value(QStringLiteral("file")).toObject();
                if (file.value(QStringLiteral("name")).toString() != requestedFileName)
                    continue;
                const QString sha = file.value(QStringLiteral("sha256")).toString();
                if (revokedShas.contains(sha))
                    continue;

                LocalInstallPlan plan;
                plan.ok = true;
                plan.projectId = id;
                plan.version = version.value(QStringLiteral("version")).toString();
                plan.fileName = requestedFileName;
                plan.sha256 = sha;
                plan.size = static_cast<qint64>(file.value(QStringLiteral("size")).toDouble());
                plan.indexSourcePath = path;
                plan.originalUrl = file.value(QStringLiteral("url")).toString();
                return plan;
            }
        }
    }
    return {};
}

bool writeLocalInstallIndex(const LocalInstallPlan &plan, const QString &localFilePath,
                            const QString &outputPath, QString *error)
{
    QFile source(plan.indexSourcePath);
    if (!source.open(QIODevice::ReadOnly)) {
        if (error)
            *error = QObject::tr("读取 Horizon 注册表索引失败。");
        return false;
    }
    const QJsonDocument document = QJsonDocument::fromJson(source.readAll());
    if (!document.isObject()) {
        if (error)
            *error = QObject::tr("Horizon 注册表索引数据读不出来。");
        return false;
    }

    QJsonObject root = document.object();
    QJsonArray projects = root.value(QStringLiteral("projects")).toArray();
    const QString localUrl = localFileUrlForPath(localFilePath);
    bool found = false;
    for (int i = 0; i < projects.size(); ++i) {
        QJsonObject project = projects.at(i).toObject();
        if (project.value(QStringLiteral("id")).toString() != plan.projectId)
            continue;
        const QJsonArray versions = project.value(QStringLiteral("versions")).toArray();
        QJsonArray selected;
        for (const QJsonValue &versionValue : versions) {
            QJsonObject version = versionValue.toObject();
            if (version.value(QStringLiteral("version")).toString() != plan.version)
                continue;
            if (version.value(QStringLiteral("game")).toString() != HorizonPaths::gameVersion())
                continue;
            QJsonObject file = version.value(QStringLiteral("file")).toObject();
            if (file.value(QStringLiteral("name")).toString() != plan.fileName)
                continue;
            file.insert(QStringLiteral("url"), localUrl);
            version.insert(QStringLiteral("file"), file);
            selected.append(version);
            found = true;
            break;
        }
        if (found) {
            project.insert(QStringLiteral("versions"), selected);
            projects[i] = project;
        }
        break;
    }
    if (!found) {
        if (error)
            *error = QObject::tr("Horizon 注册表索引里找不到要安装的版本。");
        return false;
    }
    root.insert(QStringLiteral("projects"), projects);

    QSaveFile output(outputPath);
    if (!output.open(QIODevice::WriteOnly)) {
        if (error)
            *error = QObject::tr("无法写入 Horizon 安装索引：%1").arg(output.fileName());
        return false;
    }
    const QByteArray payload = QJsonDocument(root).toJson(QJsonDocument::Compact);
    if (output.write(payload) != payload.size()) {
        output.cancelWriting();
        if (error)
            *error = QObject::tr("无法写入 Horizon 安装索引：%1").arg(output.fileName());
        return false;
    }
    if (!output.commit()) {
        if (error)
            *error = QObject::tr("无法保存 Horizon 安装索引：%1").arg(output.fileName());
        return false;
    }
    return true;
}

QStringList localInstallCandidateUrls(const HorizonModItem &item, const LocalInstallPlan &plan)
{
    QStringList candidates;
    auto addCandidates = [&candidates](const QString &url) {
        const QString trimmed = url.trimmed();
        if (trimmed.isEmpty())
            return;
        const QStringList list = HorizonPaths::downloadCandidates(trimmed);
        for (const QString &candidate : list) {
            if (!candidate.isEmpty() && !candidates.contains(candidate))
                candidates << candidate;
        }
    };

    // 网页里点到的那个地址（dl.playhorizon.dev 镜像）优先
    addCandidates(item.fileUrl);
    const QString original = plan.originalUrl.trimmed();
    if (!original.isEmpty()) {
        const QString marker = QStringLiteral("/releases/download/");
        const int markerIndex = original.indexOf(marker);
        if (markerIndex >= 0) {
            const QString suffix = original.mid(markerIndex + marker.size());
            if (!suffix.isEmpty())
                addCandidates(HorizonPaths::mirrorBase()
                              + QStringLiteral("/mods/releases/") + suffix);
        }
        if (!candidates.contains(original))
            candidates << original;
    }
    return candidates;
}

} // namespace

HorizonModsService *HorizonModsService::instance()
{
    static HorizonModsService *service = new HorizonModsService();
    return service;
}

HorizonModsService::HorizonModsService(QObject *parent)
    : QObject(parent)
{
}

QString HorizonModsService::launcherPath() const
{
    const QString detected = HorizonRuntimeService::instance()->launcherPath();
    if (!detected.isEmpty() && QFileInfo::exists(detected))
        return detected;
    const QString path = HorizonPaths::launcherExe();
    return QFileInfo::exists(path) ? path : QString();
}

QString HorizonModsService::kindArgument(Kind kind)
{
    switch (kind) {
    case Kind::Mod:          return QStringLiteral("mod");
    case Kind::ResourcePack: return QStringLiteral("resource");
    case Kind::ShaderPack:   return QStringLiteral("shader");
    case Kind::DataPack:     return QStringLiteral("datapack");
    case Kind::Modpack:      return QStringLiteral("modpack");
    }
    return QStringLiteral("resource");
}

QString HorizonModsService::supportText(const HorizonModItem &item)
{
    if (item.support.compare(QStringLiteral("Works"), Qt::CaseInsensitive) == 0)
        return tr("支持");
    if (item.support.compare(QStringLiteral("Partly"), Qt::CaseInsensitive) == 0)
        return tr("部分支持");
    if (item.support.compare(QStringLiteral("No"), Qt::CaseInsensitive) == 0
        || item.support.compare(QStringLiteral("Doesn't run"), Qt::CaseInsensitive) == 0)
        return tr("不支持");
    return item.support;
}

void HorizonModsService::search(Kind kind, const QString &query, const QString &source)
{
    // 手机端官方启动器跑不起来，Horizon 源直接读官方注册表索引
    if (HorizonAndroidApp::isAndroidRuntime()) {
        if (source.trimmed().compare(QStringLiteral("horizon"), Qt::CaseInsensitive) == 0) {
            searchViaIndex(kind, query);
        } else {
            emit searchFinished(false, {},
                                tr("手机端只支持 Horizon 注册表来源；请切换到 Horizon 再搜。"));
        }
        return;
    }

    if (m_searchProcess) {
        m_searchProcess->kill();
        m_searchProcess->deleteLater();
        m_searchProcess = nullptr;
    }

    const QString exe = launcherPath();
    if (exe.isEmpty()) {
        emit searchFinished(false, {}, tr("还没有安装 Rust 版运行时。"));
        return;
    }

    auto *process = new QProcess(this);
    HorizonPaths::hideConsoleWindow(process);
    process->setProcessChannelMode(QProcess::MergedChannels);
    process->setProcessEnvironment(HorizonPaths::processEnvironment());
    process->setWorkingDirectory(HorizonPaths::runtimeRoot());

    QStringList args{QStringLiteral("mods"), QStringLiteral("search")};
    const QStringList terms = QProcess::splitCommand(query.trimmed());
    for (const QString &term : terms) {
        if (!term.isEmpty())
            args << term;
    }
    args << QStringLiteral("--kind") << kindArgument(kind)
         << QStringLiteral("--source") << source
         << QStringLiteral("--json");

    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this, process, kind, source](int exitCode, QProcess::ExitStatus) {
                const QByteArray output = process->readAll();
                process->deleteLater();
                m_searchProcess = nullptr;

                if (exitCode != 0) {
                    const QString message = QString::fromUtf8(output).trimmed();
                    emit searchFinished(false, {},
                                        message.isEmpty() ? tr("搜索失败。") : message);
                    return;
                }

                QVector<HorizonModItem> items;
                const int jsonStart = output.indexOf('[');
                const QJsonDocument doc =
                    QJsonDocument::fromJson(jsonStart >= 0 ? output.mid(jsonStart) : output);
                const QJsonArray array = doc.isArray() ? doc.array()
                                                       : QJsonArray();
                for (const QJsonValue &value : array) {
                    const QJsonObject obj = value.toObject();
                    HorizonModItem item;
                    item.id = obj.value(QStringLiteral("id")).toString();
                    item.slug = obj.value(QStringLiteral("slug")).toString();
                    item.title = obj.value(QStringLiteral("title")).toString();
                    item.summary = obj.value(QStringLiteral("summary")).toString();
                    item.author = obj.value(QStringLiteral("author")).toString();
                    item.support = obj.value(QStringLiteral("support")).toString();
                    item.reason = obj.value(QStringLiteral("reason")).toString();
                    item.page = obj.value(QStringLiteral("page")).toString();
                    item.source = source;
                    item.downloads = static_cast<qint64>(
                        obj.value(QStringLiteral("downloads")).toDouble());
                    if (!item.id.isEmpty())
                        items.append(item);
                }
                Q_UNUSED(kind)
                emit searchFinished(true, items, QString());
            });

    connect(process, &QProcess::errorOccurred, this,
            [this, process](QProcess::ProcessError error) {
                if (error != QProcess::FailedToStart)
                    return;
                const QString message = process->errorString();
                process->deleteLater();
                m_searchProcess = nullptr;
                emit searchFinished(false, {}, message);
            });

    m_searchProcess = process;
    process->start(exe, args);
}

void HorizonModsService::searchViaIndex(Kind kind, const QString &query)
{
    if (m_searchProcess) {
        m_searchProcess->kill();
        m_searchProcess->deleteLater();
        m_searchProcess = nullptr;
    }
    if (m_indexReply) {
        QNetworkReply *reply = m_indexReply;
        m_indexReply = nullptr;
        disconnect(reply, nullptr, this, nullptr);
        reply->abort();
        reply->deleteLater();
    }

    m_pendingKind = kind;
    m_pendingQuery = query;

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (!m_indexCache.isEmpty() && now - m_indexFetchedMs < kRegistryIndexFreshMs) {
        applyIndexPayload(m_indexCache);
        return;
    }

    if (!m_indexNetwork)
        m_indexNetwork = new QNetworkAccessManager(this);

    QNetworkRequest request{QUrl(QString::fromLatin1(kRegistryIndexUrl))};
    request.setRawHeader("User-Agent", "BlockBox/1.0");
    request.setRawHeader("Accept", "application/json");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(120000);

    QNetworkReply *reply = m_indexNetwork->get(request);
    m_indexReply = reply;
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (m_indexReply == reply)
            m_indexReply = nullptr;
        const QByteArray payload = reply->readAll();
        const QNetworkReply::NetworkError error = reply->error();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QString errorText = reply->errorString();
        reply->deleteLater();

        QByteArray use;
        const QJsonDocument fetched = QJsonDocument::fromJson(payload);
        const bool fetchedOk = error == QNetworkReply::NoError && status < 400
                               && fetched.isObject()
                               && fetched.object().value(QStringLiteral("projects")).isArray();
        if (fetchedOk) {
            use = payload;
            m_indexCache = payload;
            m_indexFetchedMs = QDateTime::currentMSecsSinceEpoch();
            QDir().mkpath(HorizonPaths::dataRoot());
            QSaveFile file(indexCachePath());
            if (file.open(QIODevice::WriteOnly)) {
                file.write(payload);
                file.commit();
            }
        } else {
            // 网络上拿不到时退回上次留存的索引，至少还能搜索
            QFile cached(indexCachePath());
            if (cached.open(QIODevice::ReadOnly))
                use = cached.readAll();
            if (use.isEmpty()) {
                const QString message =
                    status >= 400
                        ? tr("Horizon 注册表返回 %1，稍后再试。").arg(status)
                        : tr("读取 Horizon 注册表失败：%1").arg(errorText);
                emit searchFinished(false, {}, message);
                return;
            }
            m_indexCache = use;
            m_indexFetchedMs = QDateTime::currentMSecsSinceEpoch();
        }
        applyIndexPayload(use);
    });
}

void HorizonModsService::applyIndexPayload(const QByteArray &payload)
{
    const QJsonDocument document = QJsonDocument::fromJson(payload);
    if (!document.isObject()) {
        emit searchFinished(false, {}, tr("Horizon 注册表数据读不出来。"));
        return;
    }

    const QJsonObject root = document.object();
    const QJsonArray projects = root.value(QStringLiteral("projects")).toArray();
    QSet<QString> revoked;
    const QJsonArray revokedArray = root.value(QStringLiteral("revoked")).toArray();
    for (const QJsonValue &value : revokedArray) {
        const QString id = value.toObject().value(QStringLiteral("id")).toString();
        if (!id.isEmpty())
            revoked.insert(id);
    }
    const QString gameVersion = HorizonPaths::gameVersion();
    const QStringList terms =
        m_pendingQuery.simplified().split(QLatin1Char(' '), Qt::SkipEmptyParts);

    QVector<HorizonModItem> items;
    for (const QJsonValue &value : projects) {
        const QJsonObject project = value.toObject();
        if (!indexKindMatches(m_pendingKind, project.value(QStringLiteral("kind")).toString()))
            continue;
        if (revoked.contains(project.value(QStringLiteral("id")).toString()))
            continue;

        bool forThisGame = false;
        const QJsonArray versions = project.value(QStringLiteral("versions")).toArray();
        for (const QJsonValue &versionValue : versions) {
            if (versionValue.toObject().value(QStringLiteral("game")).toString() == gameVersion) {
                forThisGame = true;
                break;
            }
        }
        if (!forThisGame)
            continue;

        const QString id = project.value(QStringLiteral("id")).toString();
        if (id.isEmpty())
            continue;

        QStringList searchable;
        searchable << id
                   << project.value(QStringLiteral("name")).toString()
                   << project.value(QStringLiteral("summary")).toString()
                   << project.value(QStringLiteral("description")).toString()
                   << joinStringArray(project.value(QStringLiteral("authors")))
                   << joinStringArray(project.value(QStringLiteral("owners")))
                   << joinStringArray(project.value(QStringLiteral("tags")))
                   << joinStringArray(project.value(QStringLiteral("categories")));
        const QString haystack = searchable.join(QLatin1Char(' '));
        bool matches = true;
        for (const QString &term : terms) {
            if (!haystack.contains(term, Qt::CaseInsensitive)) {
                matches = false;
                break;
            }
        }
        if (!matches)
            continue;

        HorizonModItem item;
        item.id = id;
        item.slug = id;
        item.title = project.value(QStringLiteral("name")).toString();
        if (item.title.isEmpty())
            item.title = id;
        item.summary = project.value(QStringLiteral("summary")).toString();
        item.author = joinStringArray(project.value(QStringLiteral("authors")));
        if (item.author.isEmpty())
            item.author = joinStringArray(project.value(QStringLiteral("owners")));
        item.support = QStringLiteral("Works");
        item.page = QStringLiteral("https://playhorizon.dev/mods/") + id;
        item.source = QStringLiteral("horizon");
        item.downloads = static_cast<qint64>(
            project.value(QStringLiteral("downloads")).toDouble());
        items.append(item);
    }

    std::sort(items.begin(), items.end(),
              [](const HorizonModItem &a, const HorizonModItem &b) {
                  return a.downloads > b.downloads;
              });
    // 和官方启动器的默认搜索一样一次给 20 个，搜索框可以继续缩小范围
    if (items.size() > 20)
        items.resize(20);
    emit searchFinished(true, items, QString());
}

void HorizonModsService::install(const HorizonModItem &item, Kind kind,
                                 const QString &instanceId, const QString &world,
                                 const QString &source)
{
    if (isInstalling()) {
        emit installFinished(false, tr("已经有安装任务在进行中。"));
        return;
    }

    const QString exe = launcherPath();
    if (exe.isEmpty()) {
        emit installFinished(false, tr("还没有安装 Rust 版运行时。"));
        return;
    }
    if (instanceId.isEmpty()) {
        emit installFinished(false, tr("先在实例管理里选择一个 Rust 实例。"));
        return;
    }
    if (kind == Kind::DataPack && world.trimmed().isEmpty()) {
        emit installFinished(false, tr("数据包需要先指定要装进哪个存档。"));
        return;
    }

    cleanupInstallFiles();
    m_installCancelled = false;

    const QString title = item.title.trimmed().isEmpty() ? item.id : item.title.trimmed();
    const QString instanceDir = HorizonPaths::instanceDir(instanceId);
    const HorizonInstance instance = HorizonInstanceManager::instance()->instanceById(instanceId);
    const QString instanceName = instance.name.trimmed().isEmpty() ? instanceId : instance.name;

    DownloadTaskManager *taskManager = DownloadTaskManager::instance();
    m_installTaskId = taskManager->addContentTask(instanceName, instanceDir,
                                                  contentLabelForKind(kind), title,
                                                  fileNameForKind(kind, item));
    taskManager->updateTaskStatus(m_installTaskId, DownloadTaskStatus::Downloading,
                                  tr("正在下载：%1").arg(title));
    taskManager->updateTaskStep(m_installTaskId, tr("正在下载：%1").arg(title));
    taskManager->updateTaskProgressPercent(m_installTaskId, 1);

    const QString taskId = m_installTaskId;
    taskManager->bindTaskController(
        taskId, this, [this, taskId](TaskControlAction action) {
            if (action != TaskControlAction::Cancel)
                return false;
            DownloadTaskManager *manager = DownloadTaskManager::instance();
            if (m_installDownload) {
                HorizonDownload *download = m_installDownload;
                m_installDownload = nullptr;
                download->abort();
                download->deleteLater();
                cleanupInstallFiles();
                m_installTaskId.clear();
                m_installCancelled = false;
                manager->updateTaskStep(taskId, tr("已取消"));
                manager->updateTaskStatus(taskId, DownloadTaskStatus::Cancelled, tr("已取消"));
                manager->unbindTaskController(taskId);
                QMetaObject::invokeMethod(
                    this, [this]() { emit installFinished(false, tr("安装已取消。")); },
                    Qt::QueuedConnection);
                return true;
            }
            m_installCancelled = true;
            if (m_installProcess)
                m_installProcess->kill();
            manager->updateTaskStatus(taskId, DownloadTaskStatus::Cancelled, tr("已取消"));
            return true;
        });

    // 按搜索结果来自哪个源去装：Horizon 注册表与 Modrinth 的项目 ID 不通用
    QString installSource = source.trimmed();
    if (installSource.isEmpty())
        installSource = item.source.trimmed();
    if (installSource.isEmpty())
        installSource = QStringLiteral("modrinth");

    QStringList args{QStringLiteral("mods"), QStringLiteral("install"), item.id,
                     QStringLiteral("--source"), installSource};
    if (kind == Kind::DataPack && !world.trimmed().isEmpty())
        args << QStringLiteral("--world") << world.trimmed();

    const QString itemId = item.id;
    const QString fallbackFileName = fileNameForKind(kind, item);

    // 网页里点下载来的：直接用网页给的下载地址（dl.playhorizon.dev 镜像）把文件下回来，
    // 再把官方启动器指向本地文件校验安装，避开 GitHub release 连不上 / 下载慢的问题
    const QString explicitFileUrl = item.fileUrl.trimmed();
    if (installSource.compare(QStringLiteral("horizon"), Qt::CaseInsensitive) == 0
        && !explicitFileUrl.isEmpty()) {
        const QUrl parsed(explicitFileUrl);
        const QString scheme = parsed.scheme().toLower();
        const QString requestedName = QFileInfo(parsed.fileName()).fileName();
        if ((scheme == QLatin1String("http") || scheme == QLatin1String("https"))
            && !requestedName.isEmpty()) {
            const LocalInstallPlan plan = planLocalHorizonInstall(instanceDir, item, requestedName);
            if (plan.ok) {
                const QStringList candidates = localInstallCandidateUrls(item, plan);
                const QString downloadDir =
                    HorizonPaths::downloadsRoot() + QStringLiteral("/web-install");
                if (!candidates.isEmpty() && QDir().mkpath(downloadDir)) {
                    const QString safeName = QFileInfo(plan.fileName).fileName();
                    const QString destPath = downloadDir + QLatin1Char('/') + safeName;
                    const QString indexPath = destPath + QStringLiteral(".index.json");
                    QFile::remove(indexPath);
                    m_installDownloadPath = destPath;
                    m_installLocalIndexPath = indexPath;

                    auto *download = new HorizonDownload(this);
                    m_installDownload = download;
                    connect(download, &HorizonDownload::progress, this,
                            [this, taskId, safeName, plan](qint64 received, qint64 total) {
                                if (m_installTaskId != taskId || !m_installDownload)
                                    return;
                                const qint64 totalForPct = plan.size > 0 ? plan.size : total;
                                DownloadTaskManager *manager = DownloadTaskManager::instance();
                                manager->updateTaskFileProgress(taskId, safeName, received,
                                                                totalForPct);
                                if (totalForPct > 0) {
                                    const int pct = qBound(
                                        1, static_cast<int>(received * 100 / totalForPct), 99);
                                    manager->updateTaskProgress(taskId, pct, received,
                                                               totalForPct);
                                }
                            });
                    connect(download, &HorizonDownload::finished, this,
                            [this, download, plan, args, instanceDir, exe, taskId, itemId,
                             fallbackFileName, safeName, title](bool ok, const QString &error,
                                                                 const QString &path) {
                                if (m_installDownload == download)
                                    m_installDownload = nullptr;
                                download->deleteLater();
                                if (m_installTaskId != taskId)
                                    return;
                                DownloadTaskManager *manager = DownloadTaskManager::instance();
                                if (!ok) {
                                    const QString message =
                                        error.isEmpty() ? tr("下载失败。") : error;
                                    m_installTaskId.clear();
                                    manager->unbindTaskController(taskId);
                                    manager->updateTaskStep(taskId, tr("下载失败"));
                                    manager->updateTaskStatus(taskId, DownloadTaskStatus::Failed,
                                                              message);
                                    cleanupInstallFiles();
                                    emit installFinished(false, message);
                                    return;
                                }
                                QString writeError;
                                if (!writeLocalInstallIndex(plan, path, m_installLocalIndexPath,
                                                            &writeError)) {
                                    m_installTaskId.clear();
                                    manager->unbindTaskController(taskId);
                                    manager->updateTaskStep(taskId, tr("安装失败"));
                                    manager->updateTaskStatus(taskId, DownloadTaskStatus::Failed,
                                                              writeError);
                                    cleanupInstallFiles();
                                    emit installFinished(false, writeError);
                                    return;
                                }
                                manager->updateTaskFileProgress(taskId, safeName, plan.size,
                                                                plan.size);
                                manager->updateTaskProgressPercent(taskId, 99);
                                manager->updateTaskStep(taskId,
                                                        tr("正在校验并安装：%1").arg(title));
                                emit installLog(tr("正在校验并安装：%1").arg(title));
                                startInstallProcess(exe, args, instanceDir, itemId,
                                                    fallbackFileName, m_installLocalIndexPath,
                                                    false);
                            });
                    emit installLog(tr("正在下载：%1").arg(title));
                    download->start(candidates, destPath, plan.sha256, plan.size);
                    return;
                }
            }
        }
    }

    emit installLog(tr("正在下载：%1").arg(title));
    startInstallProcess(exe, args, instanceDir, itemId, fallbackFileName, QString(), true);
}

void HorizonModsService::startInstallProcess(const QString &exe, const QStringList &args,
                                             const QString &instanceDirectory,
                                             const QString &itemId,
                                             const QString &fallbackFileName,
                                             const QString &localIndexPath,
                                             bool trackStagingProgress)
{
    auto *process = new QProcess(this);
    HorizonPaths::hideConsoleWindow(process);
    process->setProcessChannelMode(QProcess::MergedChannels);
    QProcessEnvironment environment = HorizonPaths::processEnvironment(instanceDirectory);
    if (!localIndexPath.isEmpty()) {
        environment.insert(QStringLiteral("HORIZON_MOD_INDEX"),
                           QDir::fromNativeSeparators(localIndexPath));
    }
    process->setProcessEnvironment(environment);
    process->setWorkingDirectory(HorizonPaths::runtimeRoot());

    // 启动器不打印百分比，但会先把文件写成 mod-browser/downloads 下的 .part；
    // 定时看已写入的字节数，任务卡上就能看到真实下载进度（从网页下载时进度已经由下载器报过）
    if (trackStagingProgress) {
        auto progressState = std::make_shared<InstallProgressState>();
        const QString taskIdForTimer = m_installTaskId;
        auto *progressTimer = new QTimer(process);
        progressTimer->setInterval(300);
        m_installProgressTimer = progressTimer;
        connect(progressTimer, &QTimer::timeout, this,
                [this, instanceDirectory, itemId, fallbackFileName, taskIdForTimer,
                 progressState]() {
                    if (m_installTaskId != taskIdForTimer || !m_installProcess)
                        return;
                    if (!progressState->lookedUp && progressState->lookupAttempts < 10) {
                        ++progressState->lookupAttempts;
                        const RegistryTargetFile target =
                            findRegistryTargetFile(instanceDirectory, itemId);
                        if (target.found) {
                            progressState->expectedName = target.name;
                            progressState->expectedSize = target.size;
                            progressState->lookedUp = true;
                        }
                    }
                    QString partName;
                    qint64 received = 0;
                    if (!progressState->expectedName.isEmpty()) {
                        // 只认这次安装要下的那个文件的 .part，别被上次失败留下的残片带偏进度
                        const QString partPath =
                            instanceDirectory + QStringLiteral("/mod-browser/downloads/.")
                            + progressState->expectedName + QStringLiteral(".part");
                        const QFileInfo partInfo(partPath);
                        if (partInfo.exists()) {
                            received = partInfo.size();
                            partName = progressState->expectedName;
                        }
                    } else {
                        received = stagingPartBytes(instanceDirectory, &partName);
                    }
                    if (received <= 0 || received == progressState->lastBytes)
                        return;
                    progressState->lastBytes = received;

                    DownloadTaskManager *manager = DownloadTaskManager::instance();
                    manager->updateTaskFileProgress(
                        taskIdForTimer, partName.isEmpty() ? fallbackFileName : partName,
                        received, progressState->expectedSize);
                    int percent = 1;
                    if (progressState->expectedSize > 0) {
                        percent = qBound(1, static_cast<int>(
                                                    received * 100
                                                    / progressState->expectedSize),
                                         99);
                    }
                    if (percent > progressState->lastPercent)
                        progressState->lastPercent = percent;
                    manager->updateTaskProgress(taskIdForTimer, progressState->lastPercent,
                                                received, progressState->expectedSize);
                });
        progressTimer->start();
    }

    m_installBuffer.clear();
    connect(process, &QProcess::readyRead, this, [process, this]() {
        consumeLines(m_installBuffer, process->readAll(), [this](const QString &line) {
            emit installLog(line);
        });
    });

    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this, process](int exitCode, QProcess::ExitStatus) {
                const QByteArray tail = process->readAll();
                consumeLines(m_installBuffer, tail, [this](const QString &line) {
                    emit installLog(line);
                });
                const QString message = QString::fromUtf8(tail).trimmed();
                if (m_installProgressTimer) {
                    m_installProgressTimer->stop();
                    m_installProgressTimer = nullptr;
                }
                const QString taskId = m_installTaskId;
                m_installTaskId.clear();
                const bool cancelled = m_installCancelled;
                m_installCancelled = false;
                if (!taskId.isEmpty()) {
                    DownloadTaskManager *taskManager = DownloadTaskManager::instance();
                    taskManager->unbindTaskController(taskId);
                    if (cancelled) {
                        taskManager->updateTaskStep(taskId, tr("已取消"));
                        taskManager->updateTaskStatus(taskId, DownloadTaskStatus::Cancelled,
                                                      tr("已取消"));
                    } else if (exitCode == 0) {
                        taskManager->updateTaskStage(taskId, DownloadStage::Completed, 100);
                        taskManager->updateTaskProgressPercent(taskId, 100);
                        taskManager->updateTaskStep(taskId, tr("安装完成"));
                        taskManager->updateTaskStatus(taskId, DownloadTaskStatus::Completed,
                                                      tr("安装完成"));
                    } else {
                        taskManager->updateTaskStep(taskId, tr("安装失败"));
                        taskManager->updateTaskStatus(
                            taskId, DownloadTaskStatus::Failed,
                            message.isEmpty() ? tr("安装失败。") : message);
                    }
                }
                process->deleteLater();
                m_installProcess = nullptr;
                cleanupInstallFiles();

                if (cancelled) {
                    emit installFinished(false, tr("安装已取消。"));
                } else if (exitCode == 0) {
                    emit installFinished(true, tr("已下载并安装。"));
                } else {
                    emit installFinished(false,
                                         message.isEmpty() ? tr("安装失败。") : message);
                }
            });

    connect(process, &QProcess::errorOccurred, this,
            [this, process](QProcess::ProcessError error) {
                if (error != QProcess::FailedToStart)
                    return;
                const QString message = process->errorString();
                if (m_installProgressTimer) {
                    m_installProgressTimer->stop();
                    m_installProgressTimer = nullptr;
                }
                const QString taskId = m_installTaskId;
                m_installTaskId.clear();
                const bool cancelled = m_installCancelled;
                m_installCancelled = false;
                if (!taskId.isEmpty()) {
                    DownloadTaskManager *taskManager = DownloadTaskManager::instance();
                    taskManager->unbindTaskController(taskId);
                    taskManager->updateTaskStep(
                        taskId, cancelled ? tr("已取消") : tr("安装失败"));
                    taskManager->updateTaskStatus(
                        taskId,
                        cancelled ? DownloadTaskStatus::Cancelled : DownloadTaskStatus::Failed,
                        cancelled ? tr("已取消") : message);
                }
                process->deleteLater();
                m_installProcess = nullptr;
                cleanupInstallFiles();
                emit installFinished(false, cancelled ? tr("安装已取消。") : message);
            });

    m_installProcess = process;
    process->start(exe, args);
}

void HorizonModsService::cleanupInstallFiles()
{
    if (!m_installLocalIndexPath.isEmpty()) {
        QFile::remove(m_installLocalIndexPath);
        m_installLocalIndexPath.clear();
    }
    if (!m_installDownloadPath.isEmpty()) {
        QFile::remove(m_installDownloadPath);
        m_installDownloadPath.clear();
    }
}
