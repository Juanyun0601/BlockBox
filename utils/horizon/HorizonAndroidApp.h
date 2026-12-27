/**
 * @file   HorizonAndroidApp.h
 * @brief  安卓端 Rust 版：内置 Starling/Sunrise 引擎（原 Horizon Android）的启动
 * @author BlockBox Team
 * @date   2026-12-11
 *
 * Horizon 官方只发 Windows / macOS / Linux 的桌面包。手机上的 Rust 本体现在直接
 * 内置在方块盒子里了：原生引擎、游戏本体和启动器都在同一个 APK 里，不再需要
 * 用户另装 Starling，也不在运行时下载 APK。
 *
 * 方块盒子在安卓上只负责把用户带进这个内置的 Rust 版启动器；账号、实例、存档、
 * 模组、资源包、光影、皮肤和设置都由内置启动器统一管理。
 *
 * 桌面平台下所有接口安全返回「没有安卓运行时」，调用方无需平台判断。
 */

#ifndef HORIZONANDROIDAPP_H
#define HORIZONANDROIDAPP_H

#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVector>

namespace HorizonAndroidApp {

/** 当前是否安卓运行时（桌面恒为 false） */
bool isAndroidRuntime();

/** 兼容旧调用：已知的上游包名（内置后不再用于检测） */
QStringList knownPackageIds();

/** 内置移植版信息 */
struct InstalledInfo
{
    bool installed = false;
    QString packageId;   ///< 当前应用包名（内置后就是方块盒子自己）
    QString versionName; ///< 内置引擎版本，例如 0.9.3
};

/** 内置引擎版本信息 */
struct ReleaseInfo
{
    bool valid = false;
    bool bundled = true; ///< 随方块盒子安装包内置
    QString tag;         ///< 例如 0.9.3
    QString apkAssetName;///< 保留字段（内置后不再使用）
    qint64 apkSize = 0;  ///< 保留字段（内置后不再使用）
};

/** 查询内置 Rust 版状态（安卓上恒为已内置，桌面返回未安装） */
InstalledInfo installed();

/** 本机 CPU 架构对应的 ABI，例如 arm64-v8a / x86_64 */
QString deviceAbi();

/** 发行页地址（浏览器打开用） */
QString releasesPageUrl();

/** Rust 版数据目录（安卓上是 Starling 共享目录） */
QString downloadDir();

/** 内置引擎实际使用的游戏根目录（有共享存储权限时是 /sdcard/Starling，否则是应用私有目录） */
QString gameFolder();

/** 内置引擎的私有数据目录（资源准备、账号、日志等） */
QString privateFolder();

/** 引擎自己准备的 26.3 资源是否已经就绪 */
bool resourcesReady();

/** 一个 Starling 配置（相当于电脑版的 Rust 实例） */
struct ProfileInfo
{
    quint32 id = 0;       ///< android-launcher.json 里的 profile 值
    QString name;         ///< 例如 Profile 1
    QString dir;          ///< profile 的存档 / 模组目录
    bool active = false;  ///< 当前选中的配置
};

/** 列出内置 Rust 版的配置，默认配置（id 0）排在最前 */
QVector<ProfileInfo> profiles();

/** 当前选中的配置 id */
quint32 activeProfileId();

/** 某个配置的存档 / 模组目录 */
QString profileDir(quint32 id);

/** 切换配置；不会启动游戏 */
bool selectProfile(quint32 id, QString *error = nullptr);

/** 新建下一个配置并设为当前配置 */
bool createProfile(quint32 *newId = nullptr, QString *error = nullptr);

/** 删除一个配置（默认配置不可删）；若删的是当前配置会切回默认配置 */
bool deleteProfile(quint32 id, QString *error = nullptr);

/** 直接启动指定配置；资源未准备好时返回 false，由界面改为打开启动器 */
bool launchProfile(quint32 id, QString *error = nullptr);

/**
 * 直接进入内置引擎的 26.3 资源准备 / 安装界面（跳过启动器的 Play 页）。
 * 资源已经准备好时不执行，返回 false 方便界面提示。
 */
bool prepareResources(QString *error = nullptr);

/** 打开内置 Rust 版启动器（不直接进游戏） */
bool openLauncher(QString *error = nullptr);

/** 内置引擎的 android-launcher.json 设置（只读副本） */
QJsonObject launcherSettings();

/** 修改内置引擎设置：把 values 里的键合并进 android-launcher.json，其它字段保持不变 */
bool updateLauncherSettings(const QJsonObject &values, QString *error = nullptr);

/** Starling 账户列表里的一项（不含任何令牌） */
struct AccountInfo
{
    QString key;       ///< 用于 selected / offline_selected 的键
    QString name;      ///< 显示名
    QString provider;  ///< microsoft / ely / offline
    QString uuid;      ///< 正版 / Ely.by 账户的 UUID；离线账户为空
    QString skinUrl;   ///< 云端皮肤地址（如果账号资料里有）
    QString skinModel; ///< classic / slim
    bool selected = false;
    bool offline = false;
};

/** 列出 accounts.json 里的正版、Ely.by 和离线角色（不读取也不返回令牌） */
QVector<AccountInfo> starlingAccounts();

/** 当前选中的在线账号（只含资料，不含令牌）；离线或未登录时返回空对象 */
QJsonObject currentStarlingAccount();

/** 读取指定账号的已保存令牌（只给云端外观等内部操作用，不写日志） */
bool readStarlingSecrets(const QString &key, QJsonObject *secrets, QString *error = nullptr);

/** 更新一个已有账号的角色资料（名字、皮肤、披风），不改令牌和当前选中项 */
bool updateStarlingAccountInfo(const QJsonObject &account, QString *error = nullptr);

/** 切换当前角色；离线角色传 offline:<name>，正版角色传账户键 */
bool selectStarlingAccount(const QString &key, QString *error = nullptr);

/** 添加并选中一个离线角色（1-16 位字母、数字、下划线） */
bool addStarlingOfflineAccount(const QString &name, QString *error = nullptr);

/** 删除一个离线角色；正版账户的令牌不在方块盒子这边处理 */
bool removeStarlingOfflineAccount(const QString &name, QString *error = nullptr);

/** 本地衣柜里的一张皮肤（不包含云端皮肤） */
struct LocalSkinInfo
{
    QString id;
    QString title;
};

/** 列出本地衣柜（wardrobe）里的皮肤 */
QVector<LocalSkinInfo> localSkins();

/** 当前账号在本地衣柜里选中的皮肤 / 手臂模型；没有则返回空 / classic */
QString currentWardrobeAccountKey();
QString currentLocalSkinId();
QString currentLocalSkinModel();

/** 本地皮肤图片的绝对路径 */
QString localSkinImagePath(const QString &id);

/** 某个账号在本地衣柜里选中的皮肤图片路径；没有则为空 */
QString localSkinImagePathForAccount(const QString &accountKey);

/** 导入一张 64×64 或 64×32 的 PNG 皮肤到本地衣柜 */
bool importLocalSkin(const QString &filePath, const QString &title, QString *error = nullptr);

/** 把本地皮肤设为当前账号的外观（engine 在下次启动时读取） */
bool selectLocalSkin(const QString &id, const QString &model, QString *error = nullptr);

/**
 * 保存一个已登录的正版 / Ely.by 账号：把令牌用与引擎一致的 Android Keystore 密钥
 * 密封进 accounts/<key>.sealed，并把账号写进 accounts.json 设为当前角色。
 * account 与 secrets 的结构与 starling-account crate 的 Account / Secrets 相同。
 */
bool saveStarlingAccount(const QJsonObject &account, const QJsonObject &secrets,
                         QString *error = nullptr);

/**
 * @brief 单例服务：内置 Rust 版状态与启动
 *
 * 只在安卓上有实际动作；桌面下 stateChanged 之类信号不会触发，
 * 界面读取 installed() / latest() 也会得到「未安装 / 无数据」。
 */
class Service : public QObject
{
    Q_OBJECT

public:
    static Service *instance();

    /** 刷新内置状态 */
    void refresh();

    /** 兼容旧接口：重新读取内置引擎版本（不再联网） */
    void fetchLatest(bool force = false);

    /** 兼容旧接口：打开内置 Rust 版启动器（不再下载/安装 APK） */
    void installLatest();

    /** 兼容旧接口：没有复制/下载可取消 */
    void cancelInstall();

    /** 启动内置 Rust 版，失败时返回 false 并给出原因 */
    bool launch(QString *error = nullptr);

    const InstalledInfo &installedInfo() const { return m_installed; }
    const ReleaseInfo &latest() const { return m_latest; }
    bool isFetching() const { return false; }
    bool isDownloading() const { return false; }
    bool updateAvailable() const { return false; }
    QString lastError() const { return m_error; }

signals:
    /** 内置状态或版本信息发生变化 */
    void stateChanged();
    /** 读取内置引擎信息失败 */
    void releaseFailed(const QString &message);
    /** 兼容旧接口：内置后不再有下载进度 */
    void downloadProgress(qint64 received, qint64 total);
    /** 打开内置 Rust 版结束（ok 为 false 时 message 是原因） */
    void installFinished(bool ok, const QString &message);

private:
    explicit Service(QObject *parent = nullptr);

    void setError(const QString &message);

    InstalledInfo m_installed;
    ReleaseInfo m_latest;
    QString m_error;
};

} // namespace HorizonAndroidApp

using HorizonAndroidAppService = HorizonAndroidApp::Service;

#endif // HORIZONANDROIDAPP_H
