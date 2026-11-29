/**
 * @file   BrowserBridgeServer.cpp
 * @brief  浏览器扩展本地桥接实现
 * @author BlockBox Team
 * @date   2026-11-28
 */
#include "BrowserBridgeServer.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QProcess>
#include <QStandardPaths>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>
#include <QUuid>

#include "components/NotificationManager.h"
#include "components/ProgressDialog.h"
#include "mainwindow.h"
#include "utils/AppVersion.h"
#include "utils/Safety.h"
#include "utils/SegmentedDownloader.h"
#include "utils/SettingsManager.h"
#include "utils/modpack/ModpackDetector.h"
#include "utils/modpack/ModpackImporter.h"
#include "utils/plugin/PluginManager.h"
#include "utils/plugin/PluginSafetyGuard.h"

namespace {

/** HTTP 头最多收到这么大，防止有人拿超长头把内存撑爆 */
constexpr int kMaxHeaderBytes = 64 * 1024;

/** 请求体上限：扩展只发 JSON，2MB 足够了 */
constexpr int kMaxBodyBytes = 2 * 1024 * 1024;

/** 任务列表最多留这么多个，旧的（已结束的）会被丢掉 */
constexpr int kMaxJobs = 60;

/** 允许扩展指定的线程数范围 */
constexpr int kMinThreads = 1;
constexpr int kMaxThreads = 32;

/** 浏览器桥接专属 UA：不少站点会拒绝 BlockBox/1.0 这类陌生 UA */
const char *const kUserAgent =
    "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) "
    "Chrome/131.0.0.0 Safari/537.36 BlockBox-BrowserBridge/1.0";

/** 支持的内容类型（和扩展端的 type 字段一一对应） */
bool isKnownType(const QString &type)
{
    static const QStringList types = {
        QStringLiteral("mod"),
        QStringLiteral("resourcepack"),
        QStringLiteral("shaderpack"),
        QStringLiteral("datapack"),
        QStringLiteral("world"),
        QStringLiteral("schematic"),
        QStringLiteral("modpack"),
        QStringLiteral("plugin"),
        QStringLiteral("blockbox"),
        QStringLiteral("bedrock"),
    };
    return types.contains(type);
}

/** 直接在实例里落盘、不需要二次处理的类型 */
bool isDirectType(const QString &type)
{
    return type == QLatin1String("mod")
        || type == QLatin1String("resourcepack")
        || type == QLatin1String("shaderpack")
        || type == QLatin1String("datapack")
        || type == QLatin1String("schematic");
}

QString contentFolder(const QString &type)
{
    if (type == QLatin1String("mod"))
        return QStringLiteral("mods");
    if (type == QLatin1String("resourcepack"))
        return QStringLiteral("resourcepacks");
    if (type == QLatin1String("shaderpack"))
        return QStringLiteral("shaderpacks");
    if (type == QLatin1String("datapack"))
        return QStringLiteral("datapacks");
    if (type == QLatin1String("world"))
        return QStringLiteral("saves");
    if (type == QLatin1String("schematic"))
        return QStringLiteral("schematics");
    return QString();
}

/** 实例下某个子目录是不是游戏目录（版本隔离时 mods / saves 就在实例根下） */
QString tempRoot()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
                        + QStringLiteral("/BlockBoxBrowser");
    QDir().mkpath(dir);
    return dir;
}

/** 生成一个不重名的文件路径：foo.jar -> foo (1).jar */
QString uniquePathInDir(const QString &dir, const QString &fileName)
{
    QDir().mkpath(dir);
    const QFileInfo info(fileName);
    const QString base = info.completeBaseName().isEmpty() ? QStringLiteral("download")
                                                           : info.completeBaseName();
    const QString suffix = info.suffix();
    QString candidate = QDir(dir).filePath(fileName);
    int index = 1;
    while (QFile::exists(candidate)) {
        const QString name = suffix.isEmpty()
                                 ? QStringLiteral("%1 (%2)").arg(base).arg(index)
                                 : QStringLiteral("%1 (%2).%3").arg(base).arg(index).arg(suffix);
        candidate = QDir(dir).filePath(name);
        ++index;
    }
    return candidate;
}

/** 读版本 JSON，拿游戏版本与加载器（与实例列表页保持同一套判断） */
void readVersionInfo(const QString &jsonPath, QString *version, QString *loader)
{
    version->clear();
    loader->clear();
    QFile file(jsonPath);
    if (!file.open(QIODevice::ReadOnly))
        return;

    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject())
        return;
    const QJsonObject root = doc.object();

    if (root.contains(QStringLiteral("inheritsFrom")))
        *version = root.value(QStringLiteral("inheritsFrom")).toString();
    else if (root.contains(QStringLiteral("clientVersion")))
        *version = root.value(QStringLiteral("clientVersion")).toString();
    else
        *version = root.value(QStringLiteral("id")).toString();

    auto detectLoader = [](const QString &text) -> QString {
        const QString lower = text.toLower();
        if (lower.contains(QStringLiteral("neoforge")))
            return QStringLiteral("NeoForge");
        if (lower.contains(QStringLiteral("forge")))
            return QStringLiteral("Forge");
        if (lower.contains(QStringLiteral("fabric")))
            return QStringLiteral("Fabric");
        if (lower.contains(QStringLiteral("quilt")))
            return QStringLiteral("Quilt");
        return QString();
    };
    for (auto it = root.constBegin(); it != root.constEnd(); ++it) {
        *loader = detectLoader(it.key());
        if (!loader->isEmpty())
            return;
        if (it.value().isString()) {
            *loader = detectLoader(it.value().toString());
            if (!loader->isEmpty())
                return;
        }
    }
    if (loader->isEmpty())
        *loader = detectLoader(root.value(QStringLiteral("inheritsFrom")).toString());
    if (loader->isEmpty())
        *loader = detectLoader(root.value(QStringLiteral("id")).toString());
}

/** 世界压缩包解出来之后，如果多套了一层同名文件夹，把内容提上来 */
void flattenWorldDir(const QString &worldDir)
{
    if (QFile::exists(worldDir + QStringLiteral("/level.dat")))
        return;

    QDir dir(worldDir);
    const QStringList subDirs = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    if (subDirs.size() != 1)
        return;

    const QString inner = dir.filePath(subDirs.first());
    if (!QFile::exists(inner + QStringLiteral("/level.dat")))
        return;

    const QDir innerDir(inner);
    const QStringList entries = innerDir.entryList(QDir::AllEntries | QDir::NoDotAndDotDot);
    for (const QString &entry : entries) {
        const QString from = innerDir.filePath(entry);
        const QString to = dir.filePath(entry);
        if (QFile::exists(to))
            continue;
        QDir().rename(from, to);
    }
    QDir().rmdir(inner);
}

} // namespace

BrowserBridgeServer::BrowserBridgeServer(QObject *parent)
    : QObject(parent)
{
}

BrowserBridgeServer::~BrowserBridgeServer()
{
    stop();
}

bool BrowserBridgeServer::isRunning() const
{
    return m_server != nullptr && m_server->isListening();
}

void BrowserBridgeServer::setDefaultThreadCount(int count)
{
    m_defaultThreadCount = qBound(kMinThreads, count, kMaxThreads);
}

bool BrowserBridgeServer::start(quint16 port, const QString &token, QString *errorMessage)
{
    if (errorMessage)
        errorMessage->clear();

    if (token.trimmed().isEmpty()) {
        if (errorMessage)
            *errorMessage = tr("连接码为空，请先在设置里生成");
        return false;
    }

    stop();

    m_token = token.trimmed();
    m_port = port;

    if (!m_server) {
        m_server = new QTcpServer(this);
        connect(m_server, &QTcpServer::newConnection, this, &BrowserBridgeServer::onNewConnection);
    }

    if (!m_server->listen(QHostAddress::LocalHost, port)) {
        const QString reason = m_server->errorString();
        m_port = 0;
        if (errorMessage)
            *errorMessage = reason;
        emit statusChanged(false, 0, reason);
        return false;
    }

    m_port = m_server->serverPort();
    emit statusChanged(true, m_port, QString());
    return true;
}

void BrowserBridgeServer::stop()
{
    const bool wasRunning = isRunning();

    const QList<QTcpSocket *> sockets = m_connections.keys();
    for (QTcpSocket *socket : sockets) {
        if (Connection *conn = m_connections.take(socket))
            delete conn;
        if (socket) {
            socket->disconnect(this);
            socket->disconnectFromHost();
            socket->deleteLater();
        }
    }

    for (Job *job : m_jobs) {
        if (job->downloader) {
            // 先断信号再取消：避免停服 / 改端口时把「下载失败」弹到用户脸上
            job->downloader->disconnect();
            job->downloader->cancel();
            job->downloader->deleteLater();
            job->downloader = nullptr;
        }
        delete job;
    }
    m_jobs.clear();

    if (m_server)
        m_server->close();
    m_port = 0;

    if (wasRunning)
        emit statusChanged(false, 0, QString());
}

void BrowserBridgeServer::onNewConnection()
{
    while (m_server && m_server->hasPendingConnections()) {
        QTcpSocket *socket = m_server->nextPendingConnection();
        if (!socket)
            continue;

        auto *conn = new Connection;
        conn->socket = socket;
        m_connections.insert(socket, conn);

        connect(socket, &QTcpSocket::readyRead, this, [this, socket]() { onReadyRead(socket); });
        connect(socket, &QTcpSocket::disconnected, this, [this, socket]() {
            destroyConnection(socket);
        });
        connect(socket, &QTcpSocket::errorOccurred, this, [this, socket](QAbstractSocket::SocketError) {
            destroyConnection(socket);
        });
    }
}

void BrowserBridgeServer::destroyConnection(QTcpSocket *socket)
{
    if (!socket)
        return;
    if (Connection *conn = m_connections.take(socket))
        delete conn;
    socket->deleteLater();
}

void BrowserBridgeServer::onReadyRead(QTcpSocket *socket)
{
    Connection *conn = m_connections.value(socket);
    if (!conn || conn->busy)
        return;

    conn->buffer.append(socket->readAll());

    const int headerEnd = conn->buffer.indexOf("\r\n\r\n");
    if (headerEnd < 0) {
        if (conn->buffer.size() > kMaxHeaderBytes) {
            sendJson(socket, 431, QJsonObject{{QStringLiteral("ok"), false},
                                              {QStringLiteral("error"), QStringLiteral("请求头太长")}},
                     QString(), false);
        }
        return;
    }
    if (headerEnd > kMaxHeaderBytes) {
        sendJson(socket, 431, QJsonObject{{QStringLiteral("ok"), false},
                                          {QStringLiteral("error"), QStringLiteral("请求头太长")}},
                 QString(), false);
        return;
    }

    const QByteArray head = conn->buffer.left(headerEnd);
    const QList<QByteArray> lines = head.split('\n');
    if (lines.isEmpty())
        return;

    const QByteArray requestLine = lines.first().trimmed();
    const int firstSpace = requestLine.indexOf(' ');
    if (firstSpace <= 0)
        return;
    const QByteArray method = requestLine.left(firstSpace);
    const int secondSpace = requestLine.indexOf(' ', firstSpace + 1);
    const QByteArray target = secondSpace > 0
                                  ? requestLine.mid(firstSpace + 1, secondSpace - firstSpace - 1)
                                  : requestLine.mid(firstSpace + 1);

    QHash<QByteArray, QByteArray> headers;
    for (int i = 1; i < lines.size(); ++i) {
        const QByteArray line = lines.at(i).trimmed();
        const int colon = line.indexOf(':');
        if (colon <= 0)
            continue;
        headers.insert(line.left(colon).trimmed().toLower(), line.mid(colon + 1).trimmed());
    }

    if (headers.value("transfer-encoding").toLower().contains("chunked")) {
        sendJson(socket, 411, QJsonObject{{QStringLiteral("ok"), false},
                                          {QStringLiteral("error"), QStringLiteral("不支持分块请求")}},
                 QString::fromLatin1(headers.value("origin")), false);
        return;
    }

    bool lengthOk = false;
    const int contentLength = headers.value("content-length").toInt(&lengthOk);
    if (contentLength < 0 || contentLength > kMaxBodyBytes) {
        sendJson(socket, 413, QJsonObject{{QStringLiteral("ok"), false},
                                          {QStringLiteral("error"), QStringLiteral("请求体太大")}},
                 QString::fromLatin1(headers.value("origin")), false);
        return;
    }

    if (conn->buffer.size() < headerEnd + 4 + contentLength)
        return;

    const QByteArray body = conn->buffer.mid(headerEnd + 4, contentLength);
    conn->buffer.clear();
    conn->busy = true;

    handleRequest(socket, method, target, headers, body,
                  QString::fromLatin1(headers.value("origin")));
}

void BrowserBridgeServer::handleRequest(QTcpSocket *socket, const QByteArray &method,
                                        const QByteArray &target,
                                        const QHash<QByteArray, QByteArray> &headers,
                                        const QByteArray &body, const QString &origin)
{
    const QUrl url(QString::fromLatin1(target));
    const QString path = url.path();

    // 扩展的预检请求：不带令牌，只回 CORS 头
    if (method == QByteArrayLiteral("OPTIONS")) {
        sendText(socket, 204, QByteArrayLiteral("text/plain"), QByteArray(), origin, true);
        return;
    }

    if (method != QByteArrayLiteral("GET") && method != QByteArrayLiteral("POST")) {
        sendJson(socket, 405,
                 QJsonObject{{QStringLiteral("ok"), false},
                             {QStringLiteral("error"), QStringLiteral("只支持 GET / POST")}},
                 origin, true);
        return;
    }

    // 探活：网页也能调，但只回版本信息，不暴露实例与令牌
    if (path == QLatin1String("/health")) {
        handleHealth(socket, origin);
        return;
    }

    if (!isExtensionOrigin(origin)) {
        sendJson(socket, 403,
                 QJsonObject{{QStringLiteral("ok"), false},
                             {QStringLiteral("error"), QStringLiteral("只接受浏览器扩展的请求")}},
                 QString(), false);
        return;
    }

    if (!tokenMatches(headers, target)) {
        sendJson(socket, 401,
                 QJsonObject{{QStringLiteral("ok"), false},
                             {QStringLiteral("error"), QStringLiteral("连接码不对，请在扩展设置里重新填写")}},
                 origin, true);
        return;
    }

    if (path == QLatin1String("/api/instances")) {
        handleInstances(socket, origin);
        return;
    }
    if (path == QLatin1String("/api/transfer") && method == QByteArrayLiteral("POST")) {
        handleTransfer(socket, origin, body);
        return;
    }
    if (path == QLatin1String("/api/jobs")) {
        handleJobs(socket, origin);
        return;
    }
    if (path.startsWith(QLatin1String("/api/jobs/"))) {
        const QString rest = path.mid(int(qstrlen("/api/jobs/")));
        if (rest.endsWith(QLatin1String("/cancel"))) {
            const QString jobId = rest.left(rest.size() - int(qstrlen("/cancel")));
            if (method != QByteArrayLiteral("POST")) {
                sendJson(socket, 405,
                         QJsonObject{{QStringLiteral("ok"), false},
                                     {QStringLiteral("error"), QStringLiteral("请用 POST")}},
                         origin, true);
                return;
            }
            handleCancel(socket, origin, jobId);
            return;
        }
        handleJobDetail(socket, origin, rest);
        return;
    }

    sendJson(socket, 404,
             QJsonObject{{QStringLiteral("ok"), false},
                         {QStringLiteral("error"), QStringLiteral("没有这个接口")}},
             origin, true);
}

void BrowserBridgeServer::handleHealth(QTcpSocket *socket, const QString &origin)
{
    QJsonObject reply;
    reply.insert(QStringLiteral("ok"), true);
    reply.insert(QStringLiteral("app"), QStringLiteral("BlockBox"));
    reply.insert(QStringLiteral("version"), AppVersion::current());
    reply.insert(QStringLiteral("bridge"), 1);
    sendJson(socket, 200, reply, origin, isExtensionOrigin(origin));
}

void BrowserBridgeServer::handleInstances(QTcpSocket *socket, const QString &origin)
{
    QJsonObject reply;
    reply.insert(QStringLiteral("ok"), true);
    reply.insert(QStringLiteral("current"), m_window ? m_window->currentInstancePath() : QString());
    reply.insert(QStringLiteral("instances"), collectInstances());
    sendJson(socket, 200, reply, origin, true);
}

void BrowserBridgeServer::handleTransfer(QTcpSocket *socket, const QString &origin,
                                         const QByteArray &body)
{
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(body, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        sendJson(socket, 400,
                 QJsonObject{{QStringLiteral("ok"), false},
                             {QStringLiteral("error"), QStringLiteral("请求内容不是合法 JSON")}},
                 origin, true);
        return;
    }

    QString error;
    const QString jobId = createJob(doc.object(), &error);
    if (jobId.isEmpty()) {
        sendJson(socket, 400,
                 QJsonObject{{QStringLiteral("ok"), false}, {QStringLiteral("error"), error}},
                 origin, true);
        return;
    }

    Job *job = findJob(jobId);
    QJsonObject reply;
    reply.insert(QStringLiteral("ok"), true);
    reply.insert(QStringLiteral("job"), job ? jobToJson(*job) : QJsonObject());
    sendJson(socket, 200, reply, origin, true);
}

void BrowserBridgeServer::handleJobs(QTcpSocket *socket, const QString &origin)
{
    QJsonArray jobs;
    for (Job *job : m_jobs)
        jobs.append(jobToJson(*job));

    QJsonObject reply;
    reply.insert(QStringLiteral("ok"), true);
    reply.insert(QStringLiteral("jobs"), jobs);
    sendJson(socket, 200, reply, origin, true);
}

void BrowserBridgeServer::handleJobDetail(QTcpSocket *socket, const QString &origin,
                                          const QString &jobId)
{
    Job *job = findJob(jobId);
    if (!job) {
        sendJson(socket, 404,
                 QJsonObject{{QStringLiteral("ok"), false},
                             {QStringLiteral("error"), QStringLiteral("没有这个任务")}},
                 origin, true);
        return;
    }
    QJsonObject reply;
    reply.insert(QStringLiteral("ok"), true);
    reply.insert(QStringLiteral("job"), jobToJson(*job));
    sendJson(socket, 200, reply, origin, true);
}

void BrowserBridgeServer::handleCancel(QTcpSocket *socket, const QString &origin,
                                       const QString &jobId)
{
    Job *job = findJob(jobId);
    if (!job) {
        sendJson(socket, 404,
                 QJsonObject{{QStringLiteral("ok"), false},
                             {QStringLiteral("error"), QStringLiteral("没有这个任务")}},
                 origin, true);
        return;
    }

    if (job->state == QLatin1String("installing") || job->state == QLatin1String("extracting")) {
        sendJson(socket, 409,
                 QJsonObject{{QStringLiteral("ok"), false},
                             {QStringLiteral("error"),
                              QStringLiteral("已经进入安装阶段，请到方块盒子里取消")}},
                 origin, true);
        return;
    }

    if (job->state == QLatin1String("done") || job->state == QLatin1String("failed")
        || job->state == QLatin1String("cancelled")) {
        sendJson(socket, 409,
                 QJsonObject{{QStringLiteral("ok"), false},
                             {QStringLiteral("error"), QStringLiteral("这个任务已经结束")}},
                 origin, true);
        return;
    }

    if (job->downloader) {
        job->downloader->disconnect();
        job->downloader->cancel();
        job->downloader->deleteLater();
        job->downloader = nullptr;
    }
    job->state = QStringLiteral("cancelled");
    job->message = tr("已取消");
    if (!job->workPath.isEmpty() && QFile::exists(job->workPath))
        QFile::remove(job->workPath);

    QJsonObject reply;
    reply.insert(QStringLiteral("ok"), true);
    reply.insert(QStringLiteral("job"), jobToJson(*job));
    sendJson(socket, 200, reply, origin, true);
}

QString BrowserBridgeServer::createJob(const QJsonObject &request, QString *errorMessage)
{
    const QString type = request.value(QStringLiteral("type")).toString().trimmed().toLower();
    if (!isKnownType(type)) {
        if (errorMessage)
            *errorMessage = tr("不认识的类型：%1").arg(type);
        return QString();
    }

    const QString instancePath = QDir::fromNativeSeparators(
        request.value(QStringLiteral("instancePath")).toString().trimmed());
    const bool needsInstance = isDirectType(type) || type == QLatin1String("world");
    if (needsInstance && !isValidInstancePath(instancePath)) {
        if (errorMessage)
            *errorMessage = tr("实例路径无效，请先在方块盒子里选中一个实例");
        return QString();
    }

    QString fileName = Safety::safeFileName(
        request.value(QStringLiteral("fileName")).toString(), QString());
    QString urlText = request.value(QStringLiteral("url")).toString().trimmed();
    if (fileName.isEmpty() && !urlText.isEmpty())
        fileName = Safety::safeFileName(QUrl(urlText).fileName(), QString());
    if (fileName.isEmpty())
        fileName = QStringLiteral("download");

    auto *job = new Job;
    job->id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    job->url = urlText;
    job->fileName = fileName;
    job->type = type;
    job->instancePath = instancePath;
    job->state = QStringLiteral("queued");

    int threadCount = request.value(QStringLiteral("threadCount")).toInt();
    if (threadCount <= 0)
        threadCount = m_defaultThreadCount;
    threadCount = qBound(kMinThreads, threadCount, kMaxThreads);
    job->receivedBytes = 0;
    job->totalBytes = -1;
    job->bytesPerSecond = 0;

    // 先清理太老的已结束任务，保证列表不会无限长
    if (m_jobs.size() >= kMaxJobs) {
        QStringList removable;
        for (Job *old : m_jobs) {
            if (old->state == QLatin1String("done") || old->state == QLatin1String("failed")
                || old->state == QLatin1String("cancelled"))
                removable.append(old->id);
        }
        while (m_jobs.size() >= kMaxJobs && !removable.isEmpty())
            m_jobs.remove(removable.takeFirst());
    }

    m_jobs.insert(job->id, job);

    // 浏览器已经下完的文件：直接搬过去，不用再下一遍
    const QString localPath = QDir::fromNativeSeparators(
        request.value(QStringLiteral("localPath")).toString().trimmed());
    if (!localPath.isEmpty()) {
        const QFileInfo info(localPath);
        const QString home = QDir::fromNativeSeparators(
            QStandardPaths::writableLocation(QStandardPaths::HomeLocation));
        const QString temp = QDir::fromNativeSeparators(
            QStandardPaths::writableLocation(QStandardPaths::TempLocation));
        const bool underUserDir = (!home.isEmpty() && Safety::isPathInside(home, localPath))
                                  || (!temp.isEmpty() && Safety::isPathInside(temp, localPath));
        if (info.isFile() && info.size() > 0 && underUserDir) {
            handleLocalFile(job, localPath);
            return job->id;
        }
    }

    if (urlText.isEmpty()) {
        failJob(job, tr("没有下载地址，也没有可以直接导入的本地文件"));
        return job->id;
    }

    const QUrl url(urlText);
    if (!url.isValid() || (url.scheme() != QLatin1String("http")
                           && url.scheme() != QLatin1String("https"))) {
        failJob(job, tr("只支持 http/https 直链"));
        return job->id;
    }

    job->threadCount = threadCount;
    startDownload(job);
    return job->id;
}

void BrowserBridgeServer::startDownload(Job *job)
{
    QString target;
    if (isDirectType(job->type)) {
        const QString dir = destinationDir(job->instancePath, job->type);
        target = uniquePathInDir(dir, Safety::safeFileName(job->fileName, QStringLiteral("download")));
        job->savePath = target;
    } else {
        const QString dir = tempRoot() + QStringLiteral("/") + job->id;
        QDir().mkpath(dir);
        target = QDir(dir).filePath(
            Safety::safeFileName(job->fileName, QStringLiteral("download")));
        job->workPath = target;
        job->savePath = target;
    }

    auto *downloader = new SegmentedDownloader(this);
    downloader->setSegmentCount(job->threadCount);
    downloader->setUserAgent(QString::fromLatin1(kUserAgent));
    job->downloader = downloader;
    job->state = QStringLiteral("probing");
    job->message = tr("正在连接服务器…");

    connect(downloader, &SegmentedDownloader::prepared, this,
            [this, job](qint64 totalBytes, bool rangeSupported) {
        onJobPrepared(job, totalBytes, rangeSupported);
    });
    connect(downloader, &SegmentedDownloader::progress, this,
            [this, job](qint64 received, qint64 total, qint64 speed, int) {
        onJobProgress(job, received, total, speed);
    });
    connect(downloader, &SegmentedDownloader::finished, this,
            [this, job](const QString &savePath) { onJobFinished(job, savePath); });
    connect(downloader, &SegmentedDownloader::failed, this,
            [this, job](const QString &message) { onJobFailed(job, message); });

    downloader->start(QUrl(job->url), target);
}

void BrowserBridgeServer::handleLocalFile(Job *job, const QString &localPath)
{
    const QFileInfo source(localPath);
    if (!source.isFile() || source.size() <= 0) {
        failJob(job, tr("本地文件不存在或为空"));
        return;
    }

    if (isDirectType(job->type)) {
        const QString target = uniquePathInDir(destinationDir(job->instancePath, job->type),
                                               Safety::safeFileName(job->fileName,
                                                                    source.fileName()));
        if (!QFile::copy(localPath, target)) {
            failJob(job, tr("复制到实例失败：%1").arg(target));
            return;
        }
        job->savePath = target;
        job->receivedBytes = source.size();
        job->totalBytes = source.size();
        job->state = QStringLiteral("importing");
        job->message = tr("正在写入实例…");
        finishDirect(job);
        return;
    }

    const QString tempDir = tempRoot() + QStringLiteral("/") + job->id;
    QDir().mkpath(tempDir);
    const QString target = QDir(tempDir).filePath(
        Safety::safeFileName(job->fileName, source.fileName()));
    if (QFile::exists(target))
        QFile::remove(target);
    if (!QFile::copy(localPath, target)) {
        failJob(job, tr("读取浏览器下载的文件失败"));
        return;
    }
    job->workPath = target;
    job->receivedBytes = source.size();
    job->totalBytes = source.size();
    job->state = QStringLiteral("importing");
    job->message = tr("正在导入…");

    if (job->type == QLatin1String("world")) {
        finishWorld(job);
    } else if (job->type == QLatin1String("modpack")) {
        finishModpack(job);
    } else if (job->type == QLatin1String("plugin")) {
        finishPlugin(job);
    } else if (job->type == QLatin1String("bedrock")) {
        finishBedrock(job);
    } else {
        finishAuto(job);
    }
}

void BrowserBridgeServer::onJobPrepared(Job *job, qint64 totalBytes, bool rangeSupported)
{
    job->totalBytes = totalBytes;
    job->state = QStringLiteral("downloading");
    job->message = rangeSupported
                       ? tr("正在多线程下载…")
                       : tr("服务器不支持分段，已改为单连接下载…");
}

void BrowserBridgeServer::onJobProgress(Job *job, qint64 received, qint64 total, qint64 speed)
{
    job->receivedBytes = received;
    if (total > 0)
        job->totalBytes = total;
    job->bytesPerSecond = speed;
    if (job->state == QLatin1String("probing"))
        job->state = QStringLiteral("downloading");
}

void BrowserBridgeServer::onJobFinished(Job *job, const QString &path)
{
    job->savePath = path;
    if (job->totalBytes > 0)
        job->receivedBytes = job->totalBytes;
    if (job->downloader) {
        job->downloader->deleteLater();
        job->downloader = nullptr;
    }

    if (isDirectType(job->type)) {
        finishDirect(job);
    } else if (job->type == QLatin1String("world")) {
        finishWorld(job);
    } else if (job->type == QLatin1String("modpack")) {
        finishModpack(job);
    } else if (job->type == QLatin1String("plugin")) {
        finishPlugin(job);
    } else if (job->type == QLatin1String("bedrock")) {
        finishBedrock(job);
    } else {
        finishAuto(job);
    }
}

void BrowserBridgeServer::onJobFailed(Job *job, const QString &message)
{
    if (job->downloader) {
        job->downloader->deleteLater();
        job->downloader = nullptr;
    }
    failJob(job, message);
}

void BrowserBridgeServer::finishDirect(Job *job)
{
    completeJob(job, tr("已保存到 %1").arg(QDir::toNativeSeparators(job->savePath)));
}

void BrowserBridgeServer::finishWorld(Job *job)
{
    const QString baseName = QFileInfo(job->fileName).completeBaseName();
    QString worldName = Safety::safeFileName(baseName, QStringLiteral("world"));
    const QString savesDir = destinationDir(job->instancePath, QStringLiteral("world"));
    QDir().mkpath(savesDir);

    QString worldDir = QDir(savesDir).filePath(worldName);
    int index = 1;
    while (QDir(worldDir).exists()) {
        worldDir = QDir(savesDir).filePath(QStringLiteral("%1 (%2)").arg(worldName).arg(index));
        ++index;
    }
    QDir().mkpath(worldDir);

    job->state = QStringLiteral("extracting");
    job->message = tr("正在解压存档…");

    const QString zipPath = job->workPath;
    auto *process = new QProcess(this);
    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this, job, process, worldDir, zipPath](int exitCode, QProcess::ExitStatus) {
        process->deleteLater();
        job->savePath = worldDir;
        if (QFile::exists(zipPath))
            QFile::remove(zipPath);
        if (exitCode != 0) {
            failJob(job, tr("解压存档失败，可以到方块盒子里手动导入"));
            return;
        }
        flattenWorldDir(worldDir);
        if (!QFile::exists(worldDir + QStringLiteral("/level.dat"))) {
            failJob(job, tr("压缩包里没找到 level.dat，可能不是存档"));
            return;
        }
        completeJob(job, tr("存档已放进 %1").arg(QDir::toNativeSeparators(worldDir)));
    });
    connect(process, &QProcess::errorOccurred, this,
            [this, job, process, zipPath](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        process->deleteLater();
        if (QFile::exists(zipPath))
            QFile::remove(zipPath);
        failJob(job, tr("系统解压组件不可用，可以到方块盒子里手动导入"));
    });

#ifdef Q_OS_WIN
    process->start(QStringLiteral("powershell"),
                   QStringList{QStringLiteral("-NoProfile"), QStringLiteral("-Command"),
                               QStringLiteral("Expand-Archive -LiteralPath '%1' -DestinationPath '%2' -Force")
                                   .arg(Safety::psQuote(zipPath), Safety::psQuote(worldDir))});
#else
    process->start(QStringLiteral("unzip"),
                   QStringList{QStringLiteral("-o"), zipPath, QStringLiteral("-d"), worldDir});
#endif
}

void BrowserBridgeServer::finishModpack(Job *job)
{
    modpack::ModpackInfo info = modpack::ModpackDetector::parse(job->workPath);
    if (info.gameVersion.trimmed().isEmpty()) {
        failJob(job, tr("这个压缩包没有带游戏版本，没法自动安装；请在方块盒子里用「导入整合包」手动安装"));
        return;
    }

    QString baseName = info.name.trimmed();
    if (baseName.isEmpty())
        baseName = QFileInfo(job->fileName).completeBaseName();

    // 实例名去重：同一个整合包装两份时依次加 (2)、(3)…
    const QString root = SettingsManager::instance()->getDefaultInstancePath();
    QString instanceName = baseName;
    int index = 2;
    while (QDir(root + QStringLiteral("/versions/") + instanceName).exists()) {
        instanceName = QStringLiteral("%1 (%2)").arg(baseName).arg(index);
        ++index;
    }

    job->state = QStringLiteral("installing");
    job->message = tr("正在安装整合包「%1」…").arg(instanceName);

    auto *importer = new modpack::ModpackImporter(this);
    importer->setModpackInfo(info);
    importer->setZipFilePath(job->workPath);
    importer->setInstanceName(instanceName);

    connect(importer, &Task::finished, this, [this, job, importer, instanceName]() {
        if (importer->wasSuccessful()) {
            completeJob(job, tr("整合包已装成新实例「%1」").arg(instanceName));
            if (m_window)
                m_window->refreshAfterExternalInstall();
        } else if (importer->wasAborted()) {
            job->state = QStringLiteral("cancelled");
            job->message = tr("整合包安装已取消");
        } else {
            failJob(job, importer->failReason().isEmpty()
                            ? tr("整合包安装失败，请到方块盒子里查看日志")
                            : importer->failReason());
        }
        importer->deleteLater();
    });

    if (m_window) {
        auto *dialog = new ProgressDialog(m_window);
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->setSkipButton(true, tr("取消"));
        dialog->showWithTask(importer);
    } else {
        importer->start();
    }
}

void BrowserBridgeServer::finishPlugin(Job *job)
{
    PluginManager *manager = PluginManager::instance();
    const PluginInfo info = manager->inspectPluginFile(job->workPath);
    if (!info.loaded) {
        failJob(job, info.loadError.isEmpty() ? tr("这个文件不是方块盒子插件")
                                             : info.loadError);
        return;
    }

    const QString scripts = manager->collectScriptsContent(job->workPath);
    const bool trusted = PluginSafetyGuard::confirmBeforeInstall(
        m_window, info.name, info.author, info.version, info.permissions,
        PluginSafetyGuard::RiskMedium, QString(), scripts);
    if (!trusted) {
        job->state = QStringLiteral("cancelled");
        job->message = tr("已取消添加插件");
        return;
    }

    QString error;
    if (!manager->importPlugin(job->workPath, &error)) {
        failJob(job, error.isEmpty() ? tr("插件导入失败") : error);
        return;
    }

    if (m_window)
        m_window->refreshAfterExternalInstall();
    completeJob(job, tr("插件「%1」已添加").arg(info.name));
}

void BrowserBridgeServer::finishAuto(Job *job)
{
    // .blockbox 既是插件包也是整合包导出格式：先按插件认，认不出再按整合包
    PluginManager *manager = PluginManager::instance();
    const PluginInfo info = manager->inspectPluginFile(job->workPath);
    if (info.loaded)
        finishPlugin(job);
    else
        finishModpack(job);
}

void BrowserBridgeServer::finishBedrock(Job *job)
{
    if (!m_window) {
        failJob(job, tr("方块盒子主窗口还没准备好，请稍后再试"));
        return;
    }
    job->state = QStringLiteral("installing");
    job->message = tr("正在安装到基岩版实例…");
    if (!m_window->installBedrockPacksFromBridge(QStringList{job->workPath})) {
        failJob(job, tr("没有可用的基岩版实例，请先在方块盒子里安装基岩版并创建实例"));
        return;
    }
    completeJob(job, tr("已安装到当前基岩版实例，启动游戏后即可使用"));
}

void BrowserBridgeServer::completeJob(Job *job, const QString &message)
{
    job->state = QStringLiteral("done");
    job->message = message;
    job->error.clear();
    if (job->totalBytes > 0)
        job->receivedBytes = job->totalBytes;
    job->bytesPerSecond = 0;
    if (!job->workPath.isEmpty() && job->workPath != job->savePath
        && QFile::exists(job->workPath))
        QFile::remove(job->workPath);

    if (m_window)
        NotificationManager::showSuccess(m_window, message);
}

void BrowserBridgeServer::failJob(Job *job, const QString &error)
{
    job->state = QStringLiteral("failed");
    job->error = error;
    job->message = error;
    job->bytesPerSecond = 0;
    if (!job->workPath.isEmpty() && QFile::exists(job->workPath))
        QFile::remove(job->workPath);

    if (m_window)
        NotificationManager::showError(m_window, tr("浏览器扩展：%1").arg(error));
}

QJsonObject BrowserBridgeServer::jobToJson(const Job &job) const
{
    QJsonObject object;
    object.insert(QStringLiteral("id"), job.id);
    object.insert(QStringLiteral("state"), job.state);
    object.insert(QStringLiteral("type"), job.type);
    object.insert(QStringLiteral("fileName"), job.fileName);
    object.insert(QStringLiteral("instancePath"), job.instancePath);
    object.insert(QStringLiteral("savePath"), job.savePath);
    object.insert(QStringLiteral("received"), job.receivedBytes);
    object.insert(QStringLiteral("total"), job.totalBytes);
    object.insert(QStringLiteral("speed"), job.bytesPerSecond);
    object.insert(QStringLiteral("message"), job.message);
    object.insert(QStringLiteral("error"), job.error);
    const int progress = job.totalBytes > 0
                             ? int(qBound<qint64>(0LL, job.receivedBytes * 100 / job.totalBytes, 100LL))
                             : -1;
    object.insert(QStringLiteral("progress"), progress);
    return object;
}

BrowserBridgeServer::Job *BrowserBridgeServer::findJob(const QString &id) const
{
    return m_jobs.value(id, nullptr);
}

QJsonArray BrowserBridgeServer::collectInstances() const
{
    QJsonArray result;
    QStringList seen;
    const QString current = m_window ? m_window->currentInstancePath() : QString();

    auto addInstance = [&result, &seen, &current](const QString &name, const QString &path) {
        const QString normalized = QDir::cleanPath(path);
        for (const QString &existing : seen) {
#ifdef Q_OS_WIN
            if (existing.compare(normalized, Qt::CaseInsensitive) == 0)
                return;
#else
            if (existing == normalized)
                return;
#endif
        }
        seen.append(normalized);

        QString version;
        QString loader;
        readVersionInfo(QDir(normalized).filePath(name + QStringLiteral(".json")), &version, &loader);

        QJsonObject entry;
        entry.insert(QStringLiteral("name"), name);
        entry.insert(QStringLiteral("path"), normalized);
        entry.insert(QStringLiteral("version"), version);
        entry.insert(QStringLiteral("loader"), loader);
#ifdef Q_OS_WIN
        entry.insert(QStringLiteral("current"), normalized.compare(current, Qt::CaseInsensitive) == 0);
#else
        entry.insert(QStringLiteral("current"), normalized == current);
#endif
        result.append(entry);
    };

    const QList<InstanceFolderInfo> folders = SettingsManager::instance()->getInstanceFolders();
    for (const InstanceFolderInfo &folder : folders) {
        const QDir versionsDir(folder.path + QStringLiteral("/versions"));
        if (!versionsDir.exists())
            continue;
        const QStringList names = versionsDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QString &name : names) {
            if (name.startsWith(QLatin1Char('.')))
                continue;
            const QString path = versionsDir.filePath(name);
            if (QFile::exists(path + QLatin1Char('/') + name + QStringLiteral(".json")))
                addInstance(name, path);
        }
    }

    // 老版布局：<文件夹>/<实例>/.minecraft/versions/<版本>
    for (const InstanceFolderInfo &folder : folders) {
        const QDir root(folder.path);
        const QStringList names = root.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QString &name : names) {
            const QDir inner(QDir(folder.path).filePath(
                name + QStringLiteral("/.minecraft/versions")));
            if (!inner.exists())
                continue;
            const QStringList versions = inner.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
            for (const QString &version : versions) {
                if (version.startsWith(QLatin1Char('.')))
                    continue;
                const QString path = inner.filePath(version);
                if (QFile::exists(path + QLatin1Char('/') + version + QStringLiteral(".json")))
                    addInstance(version, path);
            }
        }
    }

    return result;
}

bool BrowserBridgeServer::isValidInstancePath(const QString &path) const
{
    if (path.trimmed().isEmpty())
        return false;
    const QString normalized = QDir::cleanPath(path);
    const QJsonArray instances = collectInstances();
    for (const QJsonValue &value : instances) {
        const QString candidate = value.toObject().value(QStringLiteral("path")).toString();
#ifdef Q_OS_WIN
        if (candidate.compare(normalized, Qt::CaseInsensitive) == 0)
            return true;
#else
        if (candidate == normalized)
            return true;
#endif
    }
    return false;
}

QString BrowserBridgeServer::destinationDir(const QString &instancePath, const QString &type) const
{
    const QString folder = contentFolder(type);
    if (folder.isEmpty() || instancePath.trimmed().isEmpty())
        return QString();
    return QDir::cleanPath(instancePath + QLatin1Char('/') + folder);
}

QString BrowserBridgeServer::uniqueFilePath(const QString &dir, const QString &fileName) const
{
    return uniquePathInDir(dir, fileName);
}

bool BrowserBridgeServer::isExtensionOrigin(const QString &origin)
{
    if (origin.isEmpty())
        return true; // 命令行 / 本机脚本：仍然要过令牌
    const QString lower = origin.toLower();
    return lower.startsWith(QStringLiteral("chrome-extension://"))
        || lower.startsWith(QStringLiteral("edge-extension://"))
        || lower.startsWith(QStringLiteral("moz-extension://"));
}

bool BrowserBridgeServer::tokenMatches(const QHash<QByteArray, QByteArray> &headers,
                                       const QByteArray &target) const
{
    if (m_token.isEmpty())
        return false;
    const QByteArray expected = m_token.toUtf8();
    if (headers.value(QByteArrayLiteral("x-blockbox-token")) == expected)
        return true;
    if (headers.value(QByteArrayLiteral("authorization")) == "Bearer " + expected)
        return true;

    const QUrl url(QString::fromLatin1(target));
    const QUrlQuery query(url);
    return query.queryItemValue(QStringLiteral("token")) == m_token;
}

void BrowserBridgeServer::sendJson(QTcpSocket *socket, int status, const QJsonObject &body,
                                   const QString &origin, bool withCors)
{
    const QByteArray payload = QJsonDocument(body).toJson(QJsonDocument::Compact);
    sendText(socket, status, QByteArrayLiteral("application/json; charset=utf-8"), payload,
             origin, withCors);
}

void BrowserBridgeServer::sendText(QTcpSocket *socket, int status, const QByteArray &contentType,
                                   const QByteArray &body, const QString &origin, bool withCors)
{
    if (!socket)
        return;

    QByteArray response;
    response += "HTTP/1.1 " + QByteArray::number(status) + ' ' + reasonPhrase(status) + "\r\n";
    response += "Content-Type: " + contentType + "\r\n";
    response += "Content-Length: " + QByteArray::number(body.size()) + "\r\n";
    response += "Connection: close\r\n";
    response += "Cache-Control: no-store\r\n";
    response += "X-Content-Type-Options: nosniff\r\n";

    if (withCors && !origin.isEmpty()) {
        response += "Access-Control-Allow-Origin: " + origin.toUtf8() + "\r\n";
        response += "Vary: Origin\r\n";
        response += "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n";
        response += "Access-Control-Allow-Headers: content-type, x-blockbox-token\r\n";
        response += "Access-Control-Max-Age: 600\r\n";
        response += "Access-Control-Allow-Private-Network: true\r\n";
    }
    response += "\r\n";
    response += body;

    socket->write(response);
    socket->flush();
    socket->disconnectFromHost();
}

QByteArray BrowserBridgeServer::reasonPhrase(int status)
{
    switch (status) {
    case 200: return "OK";
    case 204: return "No Content";
    case 400: return "Bad Request";
    case 401: return "Unauthorized";
    case 403: return "Forbidden";
    case 404: return "Not Found";
    case 405: return "Method Not Allowed";
    case 409: return "Conflict";
    case 411: return "Length Required";
    case 413: return "Payload Too Large";
    case 431: return "Request Header Fields Too Large";
    default: return "OK";
    }
}
