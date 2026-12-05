/**
 * @file   HorizonRuntimeService.h
 * @brief  Horizon 运行时（官方启动器）的检测、下载、校验与安装
 * @author BlockBox Team
 * @date   2026-12-05
 *
 * 方块盒子只把官方启动器当无窗口运行时用，不改它、也不二次分发：
 *   - 从官方镜像 https://dl.playhorizon.dev 下载对应系统的 zip
 *   - 用同一目录下的 SHA256SUMS 校验，再解压
 *   - 用 `horizon-launcher --version` 自检，读出实际版本号
 */

#ifndef HORIZONRUNTIMESERVICE_H
#define HORIZONRUNTIMESERVICE_H

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QObject>
#include <QString>

class HorizonDownload;

class HorizonRuntimeService : public QObject
{
    Q_OBJECT

public:
    enum class State {
        Unknown,  ///< 还没检测
        Missing,  ///< 没有运行时
        Ready,    ///< 可用
        Broken    ///< 找到文件但跑不起来
    };
    Q_ENUM(State)

    static HorizonRuntimeService *instance();

    State state() const { return m_state; }
    /** 启动器版本号，例如 0.2.109-mirror.3 */
    QString launcherVersion() const { return m_version; }
    /** 实际使用的启动器可执行文件 */
    QString launcherPath() const { return m_exePath; }
    bool isReady() const { return m_state == State::Ready; }
    bool isBusy() const;

    /** 检测运行时（存在则跑 --version 自检） */
    void refresh();

    /** 查询官方镜像上的最新启动器版本 */
    void fetchLatest();

    /** 下载并安装最新启动器（会先查询最新版本） */
    void installLatest();

    void abortInstall();

    /** 最新版本信息（供界面显示；空字符串表示还没查到） */
    QString latestVersion() const { return m_latestVersion; }
    QString latestError() const { return m_latestError; }

signals:
    void stateChanged();
    void latestChanged();
    /** 安装进度：stage 为阶段描述，percent 为 0-100（未知时为 -1） */
    void installProgress(const QString &stage, int percent);
    void installFinished(bool ok, const QString &message);
    void logLine(const QString &line);

private slots:
    void onNetworkFinished();
    void onDownloadProgress(qint64 received, qint64 total);
    void onDownloadFinished(bool ok, const QString &error, const QString &path);

private:
    explicit HorizonRuntimeService(QObject *parent = nullptr);

    void setState(State state);
    void queryVersion();
    void locateExistingLauncher();
    void fetchSums(const QString &sumsUrl, const QString &assetName);
    void parseReleasesPage(const QByteArray &html);
    void parseReleasesJson(const QByteArray &json);
    void beginDownload();
    void extractAndInstall(const QString &archivePath);
    void finishInstall(bool ok, const QString &message);
    static QString findLauncherBinary(const QString &rootDir);

    static HorizonRuntimeService *s_instance;

    QNetworkAccessManager *m_manager = nullptr;
    QNetworkReply *m_reply = nullptr;
    HorizonDownload *m_download = nullptr;

    enum class Phase { Idle, Page, Json, Sums };
    Phase m_phase = Phase::Idle;

    State m_state = State::Unknown;
    QString m_version;
    QString m_exePath;

    // 待安装的最新启动器
    QString m_latestVersion;
    QString m_latestUrl;
    QString m_latestSha;
    QString m_latestAssetName;
    QString m_latestError;
    QString m_pendingSumsBase;
    bool m_pendingInstall = false;
    bool m_fetchingLatest = false;
};

#endif // HORIZONRUNTIMESERVICE_H
