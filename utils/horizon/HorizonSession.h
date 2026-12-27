/**
 * @file   HorizonSession.h
 * @brief  Rust 版（Horizon）的账号、准备资源与启动流程
 * @author BlockBox Team
 * @date   2026-12-05
 *
 * 这里只做三件官方 CLI 已经做好的事，方块盒子不重复实现游戏逻辑：
 *   1. 账号：`account sign-in` 设备码登录（一次登录，所有实例共用）
 *   2. 准备资源：`prepare --version <tag> --minecraft <26.3 目录>`
 *   3. 启动：`play --version <tag>`，HORIZON_HOME 指向实例目录
 *
 * 命令全部异步执行，输出按行转成信号，界面不卡、日志可追。
 */

#ifndef HORIZONSESSION_H
#define HORIZONSESSION_H

#include <QByteArray>
#include <QObject>
#include <QProcess>
#include <QString>
#include <QVector>

#include <functional>

struct HorizonAccount
{
    QString name;
    QString uuid;
    bool selected = false;
};

/** Rust 版启动时用哪个身份进游戏 */
enum class HorizonLaunchRole
{
    Microsoft,   ///< 微软正版：交给官方 play，由 Horizon 自己校验
    Offline,     ///< 离线账户：方块盒子直接拉起游戏客户端
    ThirdParty   ///< 第三方账户：同上，名字与 UUID 来自第三方皮肤站
};

/**
 * @brief 启动身份：把「账户管理」里的游戏账户翻译成 Rust 版的启动方式
 *
 * 官方 play 命令只认微软账号，离线 / 第三方账户过不了它的正版校验。
 * 这里只做判定与取名，真正的启动在 HorizonSession 里。
 */
namespace HorizonIdentity {

/** 按账户类型字符串判断启动身份（认不出的一律当第三方，空的当离线） */
HorizonLaunchRole roleOfType(const QString &type);

/** 当前选中的游戏账户名（没有默认账户时取第一个；一个都没有返回空串） */
QString currentAccountName();

/** 当前选中的游戏账户对应的类型字符串（没有账户时为空） */
QString currentAccountType();

/**
 * @brief 角色页上的「正版角色」（Horizon 登录的微软账号）是不是当前选中的启动身份
 *
 * 正版角色不在游戏账户列表里，没法靠「默认账户」记下来：角色页选中它时单独存一个开关，
 * 选中之后 Rust 版启动一律按微软正版走，跟列表里的离线 / 第三方账户互不影响。
 */
bool authenticRoleSelected();

/**
 * @brief 选中 / 取消「正版角色」
 *
 * 取消后启动身份回落到账户列表里的默认游戏账户；选中时哪怕列表里还有离线 / 第三方账户，
 * Rust 版也只用 Horizon 里登录的那个微软账号做正版校验。
 */
void setAuthenticRoleSelected(bool selected);

/**
 * @brief 本次启动用哪种身份
 *
 * 角色页选中「正版角色」时按微软正版走（用 Horizon 的微软登录）；
 * 一个游戏账户都没有时也按微软正版走（保持老行为）。
 */
HorizonLaunchRole currentRole();

/** 身份的中文短标签，用于界面与诊断文本 */
QString roleLabel(HorizonLaunchRole role);

/** 角色名是否符合 Horizon 的玩家名校验：3-16 位字母、数字或下划线 */
bool isValidPlayerName(const QString &name);

/** 离线账户的 UUID：与 Java 版 OfflinePlayer 同一算法（MD5，version 3，32 位小写） */
QString offlineUuid(const QString &name);

} // namespace HorizonIdentity

class QFile;

class HorizonSession : public QObject
{
    Q_OBJECT

public:
    static HorizonSession *instance();

    // ── 账号 ──
    void refreshAccount();
    bool hasAccount() const { return !m_accounts.isEmpty(); }
    QString accountName() const;
    /** 当前正版角色（选中的微软账号）的 UUID；没有账号时为空 */
    QString accountUuid() const;
    bool signInConfigured() const { return m_signInConfigured; }
    bool isSigningIn() const;
    QString signInUrl() const { return m_signInUrl; }
    QString signInCode() const { return m_signInCode; }
    void startSignIn();
    void cancelSignIn();

    // ── 准备资源 ──
    bool isPreparing() const;
    void startPrepare(const QString &tag, const QString &minecraftDir);
    /**
     * @brief 中止正在进行的准备
     *
     * 只结束进程、不发 prepareFinished：调用方（安装流水线）取消后会自己收尾，
     * 免得两边都当成一次「准备失败」各弹一次提示。
     */
    void abortPrepare();

    // ── 整合包（官方 CLI 负责导入与移植）──
    bool isImportingModpack() const;
    void importModpack(const QString &archivePath);

    // ── 启动 ──
    bool isGameRunning() const;
    QString runningInstanceId() const { return m_gameInstanceId; }
    /**
     * @brief 启动一个实例
     *
     * 选中微软正版角色时走官方 `play`（官方自己校验正版）；
     * 选中离线 / 第三方角色时绕开官方校验，直接拉起游戏客户端并递一份
     * 方块盒子自己写的会话文件，所以单人游戏和离线模式服务器都能进。
     *
     * @param quickSaveName    快捷启动指定的存档名（直接进入该世界；空 = 不指定）
     * @param quickServer      快捷启动指定的服务器地址（临时覆盖实例设置；空 = 不覆盖）
     */
    void startPlay(const QString &instanceId, const QString &quickSaveName = QString(),
                   const QString &quickServer = QString());
    void stopGame();

    // ── 日志辅助 ──
    static QString logTail(const QString &instanceId, int lines);
    static QString newestCrashReport(const QString &instanceId);

signals:
    void accountChanged();
    void signInCodeReady(const QString &url, const QString &code);
    void signInFinished(bool ok, const QString &message);

    void prepareLog(const QString &line);
    void prepareFinished(bool ok, const QString &message);

    void modpackLog(const QString &line);
    void modpackFinished(bool ok, const QString &message);

    void gameStarted(const QString &instanceId);
    void gameLog(const QString &line);
    void gameStopped(const QString &instanceId, int exitCode, bool stoppedByUser,
                     const QString &summary);

    void errorOccurred(const QString &message);

private:
    explicit HorizonSession(QObject *parent = nullptr);

    QString launcherPath() const;
    void fail(const QString &message);

    /**
     * @brief 写一份会话文件交给游戏客户端
     *
     * 格式与官方 `account session` 交出来的一致（name / uuid / access_token /
     * user_type / xuid）。游戏启动时读一次就自己删掉，方块盒子这边留一份兜底删除。
     * @return 写成功返回文件路径，失败返回空字符串
     */
    static QString writeSessionFile(const QString &name, const QString &uuid,
                                    const QString &accessToken);

    /** 删掉兜底逻辑里记录的会话文件（已不存在时静默） */
    void removeSessionFile();

    static void appendLines(QByteArray &buffer, const QByteArray &chunk,
                            const std::function<void(const QString &)> &onLine);

    /** 账号列表读完后，接着执行启动时被要求等待的那一次启动 */
    void resumePendingPlay();

    static HorizonSession *s_instance;

    QVector<HorizonAccount> m_accounts;
    bool m_signInConfigured = false;
    /// 账号列表是否已经查过一次（false 时“没有账号”只代表还没读完，不代表真的没登录）
    bool m_accountLoaded = false;
    /// 启动时账号还没读完：先记下参数，等读完后再启动
    bool m_pendingPlay = false;
    QString m_pendingPlayInstanceId;
    QString m_pendingPlaySaveName;
    QString m_pendingPlayServer;

    QProcess *m_accountProcess = nullptr;
    QProcess *m_signInProcess = nullptr;
    QProcess *m_prepareProcess = nullptr;
    QProcess *m_modpackProcess = nullptr;
    QProcess *m_gameProcess = nullptr;
    QFile *m_gameLogFile = nullptr;

    QByteArray m_signInBuffer;
    QByteArray m_prepareBuffer;
    QByteArray m_modpackBuffer;
    QByteArray m_gameBuffer;
    QString m_signInUrl;
    QString m_signInCode;
    QString m_gameInstanceId;
    QString m_prepareTag;
    QString m_sessionFile; ///< 离线 / 第三方启动时写的会话文件，退出后兜底删除
    bool m_userStopped = false;
};

#endif // HORIZONSESSION_H
