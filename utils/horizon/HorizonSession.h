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
    bool signInConfigured() const { return m_signInConfigured; }
    bool isSigningIn() const;
    QString signInUrl() const { return m_signInUrl; }
    QString signInCode() const { return m_signInCode; }
    void startSignIn();
    void cancelSignIn();

    // ── 准备资源 ──
    bool isPreparing() const;
    void startPrepare(const QString &tag, const QString &minecraftDir);

    // ── 启动 ──
    bool isGameRunning() const;
    QString runningInstanceId() const { return m_gameInstanceId; }
    void startPlay(const QString &instanceId);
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

    void gameStarted(const QString &instanceId);
    void gameLog(const QString &line);
    void gameStopped(const QString &instanceId, int exitCode, bool stoppedByUser,
                     const QString &summary);

    void errorOccurred(const QString &message);

private:
    explicit HorizonSession(QObject *parent = nullptr);

    QString launcherPath() const;
    void fail(const QString &message);

    static void appendLines(QByteArray &buffer, const QByteArray &chunk,
                            const std::function<void(const QString &)> &onLine);

    static HorizonSession *s_instance;

    QVector<HorizonAccount> m_accounts;
    bool m_signInConfigured = false;

    QProcess *m_accountProcess = nullptr;
    QProcess *m_signInProcess = nullptr;
    QProcess *m_prepareProcess = nullptr;
    QProcess *m_gameProcess = nullptr;
    QFile *m_gameLogFile = nullptr;

    QByteArray m_signInBuffer;
    QByteArray m_prepareBuffer;
    QByteArray m_gameBuffer;
    QString m_signInUrl;
    QString m_signInCode;
    QString m_gameInstanceId;
    QString m_prepareTag;
    bool m_userStopped = false;
};

#endif // HORIZONSESSION_H
