/**
 * @file   BrowserBridgeServer.h
 * @brief  浏览器扩展本地桥接：让 Chrome / Edge 里的方块盒子扩展把下载交回启动器
 * @author BlockBox Team
 * @date   2026-11-28
 *
 * 浏览器里的扩展只能把文件存进「下载」文件夹，既不知道实例在哪，也没法把整合包
 * 装成实例、把 .BlockBox 收进插件列表。这里在本机回环地址上开一个小型 HTTP
 * 接口，由扩展在用户确认后调用：
 *
 *   GET  /health                     探活（不需要令牌）
 *   GET  /api/instances              列出实例与当前实例
 *   POST /api/transfer               下载 / 导入一个文件到实例或启动器
 *   GET  /api/jobs                   批量查下载任务
 *   GET  /api/jobs/<id>              查单个任务
 *   POST /api/jobs/<id>/cancel       取消任务
 *
 * 设计约束：
 *   - 只监听 127.0.0.1，且除 /health 外都必须带 X-BlockBox-Token；
 *   - 只接受扩展来源（chrome-extension:// / edge-extension:// / moz-extension://）
 *     的跨域请求，网页的 Origin 拿不到令牌，也就调不动；
 *   - 下载走 SegmentedDownloader（分段并发 + 断点重试），线程数取设置里的值，
 *     也可以由扩展在请求里指定；
 *   - 实例路径只允许命中启动器自己扫出来的实例，不接受任意目录。
 */
#pragma once

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QString>

class QTcpServer;
class QTcpSocket;
class SegmentedDownloader;
class MainWindow;

class BrowserBridgeServer : public QObject
{
    Q_OBJECT

public:
    explicit BrowserBridgeServer(QObject *parent = nullptr);
    ~BrowserBridgeServer() override;

    bool isRunning() const;
    quint16 port() const { return m_port; }

    /**
     * @brief 开始监听
     * @param port         端口（1024-65535）
     * @param token        访问令牌；为空时拒绝启动，避免开一个谁都能写的口子
     * @param errorMessage 失败原因
     */
    bool start(quint16 port, const QString &token, QString *errorMessage = nullptr);
    void stop();

    /** 改令牌（扩展那边要同步更新连接码）；顺手让正在跑的任务继续跑完 */
    void setToken(const QString &token) { m_token = token; }

    /** 主窗口：安装整合包 / 添加插件要用它做父窗口和刷新入口 */
    void setMainWindow(MainWindow *window) { m_window = window; }

    /** 默认线程数（请求里没指定时用） */
    void setDefaultThreadCount(int count);

signals:
    void statusChanged(bool running, quint16 port, const QString &detail);

private:
    /** 一条 TCP 连接上解析中的 HTTP 请求 */
    struct Connection
    {
        QTcpSocket *socket = nullptr;
        QByteArray buffer;
        bool busy = false;
    };

    /** 一次「把文件送进方块盒子」的任务 */
    struct Job
    {
        QString id;
        QString url;
        QString fileName;      ///< 原始文件名（来自扩展）
        QString type;          ///< mod / resourcepack / ... / modpack / plugin / blockbox
        QString instancePath;  ///< 目标实例（modpack/plugin 为空）
        QString savePath;      ///< 最终落盘位置（世界是解压后的目录）
        QString workPath;      ///< 下载中的临时文件
        QString state;         ///< queued/probing/downloading/importing/extracting/installing/done/failed/cancelled
        QString message;       ///< 给用户看的一句话
        QString error;
        qint64 receivedBytes = 0;
        qint64 totalBytes = -1;
        qint64 bytesPerSecond = 0;
        int threadCount = 8;
        SegmentedDownloader *downloader = nullptr;
    };

    void onNewConnection();
    void onReadyRead(QTcpSocket *socket);
    void destroyConnection(QTcpSocket *socket);

    void handleRequest(QTcpSocket *socket, const QByteArray &method,
                       const QByteArray &target, const QHash<QByteArray, QByteArray> &headers,
                       const QByteArray &body, const QString &origin);

    void handleHealth(QTcpSocket *socket, const QString &origin);
    void handleInstances(QTcpSocket *socket, const QString &origin);
    void handleTransfer(QTcpSocket *socket, const QString &origin, const QByteArray &body);
    void handleJobs(QTcpSocket *socket, const QString &origin);
    void handleJobDetail(QTcpSocket *socket, const QString &origin, const QString &jobId);
    void handleCancel(QTcpSocket *socket, const QString &origin, const QString &jobId);

    QString createJob(const QJsonObject &request, QString *errorMessage);
    void startDownload(Job *job);
    void handleLocalFile(Job *job, const QString &localPath);
    void onJobPrepared(Job *job, qint64 totalBytes, bool rangeSupported);
    void onJobProgress(Job *job, qint64 received, qint64 total, qint64 speed);
    void onJobFinished(Job *job, const QString &path);
    void onJobFailed(Job *job, const QString &message);

    void finishDirect(Job *job);
    void finishWorld(Job *job);
    void finishModpack(Job *job);
    void finishPlugin(Job *job);
    void finishBedrock(Job *job);
    void finishAuto(Job *job);          ///< .blockbox：先按插件认，认不出再按整合包
    void completeJob(Job *job, const QString &message);
    void failJob(Job *job, const QString &error);

    QJsonObject jobToJson(const Job &job) const;
    Job *findJob(const QString &id) const;

    /** 扫出启动器认得的实例：默认实例文件夹（及用户加的其他文件夹）/versions/<名字> */
    QJsonArray collectInstances() const;
    /** 实例路径是否有效（只允许扫出来的实例） */
    bool isValidInstancePath(const QString &path) const;
    /** 实例路径 -> 某个内容类型的落盘子目录 */
    QString destinationDir(const QString &instancePath, const QString &type) const;
    /** 不覆盖同名文件：foo.jar -> foo (1).jar */
    QString uniqueFilePath(const QString &dir, const QString &fileName) const;

    /** 校验来源：只放行扩展页面 */
    static bool isExtensionOrigin(const QString &origin);
    bool tokenMatches(const QHash<QByteArray, QByteArray> &headers, const QByteArray &target) const;

    void sendJson(QTcpSocket *socket, int status, const QJsonObject &body, const QString &origin,
                  bool withCors);
    void sendText(QTcpSocket *socket, int status, const QByteArray &contentType,
                  const QByteArray &body, const QString &origin, bool withCors);
    static QByteArray reasonPhrase(int status);

    QTcpServer *m_server = nullptr;
    QHash<QTcpSocket *, Connection *> m_connections;
    QHash<QString, Job *> m_jobs;
    MainWindow *m_window = nullptr;
    QString m_token;
    quint16 m_port = 0;
    int m_defaultThreadCount = 8;
};
