/**
 * @file   HorizonAndroidApp.h
 * @brief  安卓端 Rust 版：社区移植版（Starling / 原 Horizon Android）的检测、下载与启动
 * @author BlockBox Team
 * @date   2026-12-11
 *
 * Horizon 官方只发 Windows / macOS / Linux 的桌面包，安卓上没有可直接执行的
 * 二进制。真正能在手机上跑的是社区移植版 Starling（仓库原名 Horizon Android）：
 * 它是一个独立 App，自带启动器、触摸操作和资源下载（首次约 500 MB，从 Mojang
 * 官方地址取），存档与账号都放在它自己的 App 私有目录里。
 *
 * 所以方块盒子在安卓上做的是「壳的壳」：
 *   检测它有没有装 → 没有就按本机 ABI 下对应 APK 并拉起系统安装器 → 装好后一键启动。
 * 游戏内的资源准备、账号登录、存档管理仍然由 Starling 自己负责（方块盒子读不到
 * 它的私有目录，这是安卓系统的限制）。
 *
 * 桌面平台下所有接口安全返回「没有安卓运行时」，调用方无需平台判断。
 */

#ifndef HORIZONANDROIDAPP_H
#define HORIZONANDROIDAPP_H

#include <QDateTime>
#include <QObject>
#include <QString>
#include <QStringList>

class HorizonDownload;
class QNetworkAccessManager;
class QNetworkReply;

namespace HorizonAndroidApp {

/** 当前是否安卓运行时（桌面恒为 false） */
bool isAndroidRuntime();

/**
 * @brief 已知的包名候选
 *
 * 项目从 Horizon Android 改名成 Starling 的过程中包名有可能再变，
 * 这里先按已知包名精确匹配，匹配不到再按「名字像它」兜底扫描。
 */
QStringList knownPackageIds();

/** 已安装的移植版信息 */
struct InstalledInfo
{
    bool installed = false;
    QString packageId;   ///< 实际命中的包名（启动时用）
    QString versionName; ///< 例如 0.9.2，读不到时为空
};

/** 上游发行版信息 */
struct ReleaseInfo
{
    bool valid = false;
    QString tag;         ///< 例如 v0.9.2
    QString name;        ///< 发行标题
    QDateTime publishedAt;
    QString pageUrl;     ///< 发行的网页地址
    QString apkAssetName;///< 选中的 APK 文件名
    QString apkUrl;      ///< 选中的 APK 直链
    qint64 apkSize = 0;  ///< APK 大小（字节，0 表示未知）
};

/** 查询本机是否装了移植版（安卓上现查系统包管理器，桌面返回未安装） */
InstalledInfo installed();

/** 本机 CPU 架构对应的 APK ABI，例如 arm64-v8a / armeabi-v7a / x86_64 / x86 */
QString deviceAbi();

/** 发行页地址（浏览器打开用） */
QString releasesPageUrl();

/** 发行版查询接口（GitHub Releases API） */
QString releaseApiUrl();

/** APK 下载落盘目录：<数据目录>/BlockBox/horizon-android */
QString downloadDir();

/**
 * @brief 单例服务：安装状态 / 上游发行版 / APK 下载与安装
 *
 * 只在安卓上有实际动作；桌面下 stateChanged 之类信号不会触发，
 * 界面读取 installed() / latest() 也会得到「未安装 / 无数据」。
 */
class Service : public QObject
{
    Q_OBJECT

public:
    static Service *instance();

    /** 刷新安装状态，并在需要时拉取上游最新发行版 */
    void refresh();

    /** 只拉取上游最新发行版；minIntervalMs 内重复调用会直接返回缓存 */
    void fetchLatest(bool force = false);

    /** 下载最新版 APK 并在下载完成后拉起系统安装器 */
    void installLatest();

    /** 取消正在进行的下载 */
    void cancelInstall();

    /** 启动已安装的移植版，未安装返回 false 并给出原因 */
    bool launch(QString *error = nullptr);

    const InstalledInfo &installedInfo() const { return m_installed; }
    const ReleaseInfo &latest() const { return m_latest; }
    bool isFetching() const { return m_reply != nullptr; }
    bool isDownloading() const;
    /** 已装版本低于最新发行版（比较版本号字符串，忽略前缀 v） */
    bool updateAvailable() const;
    QString lastError() const { return m_error; }

signals:
    /** 安装状态或最新发行版发生变化 */
    void stateChanged();
    /** 拉取发行版失败（网络 / 限流 / 没有对应架构的包） */
    void releaseFailed(const QString &message);
    /** APK 下载进度（总大小未知时 total 为 -1） */
    void downloadProgress(qint64 received, qint64 total);
    /** 下载 + 拉起安装器结束（ok 为 false 时 message 是原因） */
    void installFinished(bool ok, const QString &message);

private:
    explicit Service(QObject *parent = nullptr);

    void applyReleaseJson(const QByteArray &payload);
    void onDownloadFinished(bool ok, const QString &error, const QString &path);
    void setError(const QString &message);

    InstalledInfo m_installed;
    ReleaseInfo m_latest;
    QDateTime m_lastFetch;
    QNetworkAccessManager *m_network = nullptr;
    QNetworkReply *m_reply = nullptr;
    HorizonDownload *m_download = nullptr;
    QString m_error;
};

} // namespace HorizonAndroidApp

using HorizonAndroidAppService = HorizonAndroidApp::Service;

#endif // HORIZONANDROIDAPP_H
