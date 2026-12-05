/**
 * @file   HorizonSession.cpp
 * @brief  Rust 版（Horizon）的账号、准备资源与启动流程实现
 * @author BlockBox Team
 * @date   2026-12-05
 */
#include "HorizonSession.h"

#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QTimer>
#include <QUrl>

#include "HorizonInstanceManager.h"
#include "HorizonPaths.h"
#include "HorizonRuntimeService.h"

HorizonSession *HorizonSession::s_instance = nullptr;

HorizonSession *HorizonSession::instance()
{
    if (!s_instance)
        s_instance = new HorizonSession();
    return s_instance;
}

HorizonSession::HorizonSession(QObject *parent)
    : QObject(parent)
{
}

QString HorizonSession::launcherPath() const
{
    // 与运行时服务保持一致：macOS 的启动器在 Horizon.app 里，只有它能找到
    const QString detected = HorizonRuntimeService::instance()->launcherPath();
    if (!detected.isEmpty() && QFileInfo::exists(detected))
        return detected;

    const QString path = HorizonPaths::launcherExe();
    return QFileInfo::exists(path) ? path : QString();
}

void HorizonSession::fail(const QString &message)
{
    emit errorOccurred(message);
}

void HorizonSession::appendLines(QByteArray &buffer, const QByteArray &chunk,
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

// ───────────────────────────── 账号 ─────────────────────────────

void HorizonSession::refreshAccount()
{
    if (m_accountProcess)
        return;

    const QString exe = launcherPath();
    if (exe.isEmpty()) {
        m_accounts.clear();
        m_signInConfigured = false;
        emit accountChanged();
        return;
    }

    auto *process = new QProcess(this);
    HorizonPaths::hideConsoleWindow(process);
    process->setProcessChannelMode(QProcess::MergedChannels);
    process->setProcessEnvironment(HorizonPaths::processEnvironment());
    process->setWorkingDirectory(HorizonPaths::runtimeRoot());

    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this, process](int, QProcess::ExitStatus) {
                const QByteArray output = process->readAll();
                process->deleteLater();
                m_accountProcess = nullptr;

                QVector<HorizonAccount> accounts;
                bool signInConfigured = false;

                const int start = output.indexOf('{');
                if (start >= 0) {
                    const QJsonDocument doc = QJsonDocument::fromJson(output.mid(start));
                    if (doc.isObject()) {
                        const QJsonObject root = doc.object();
                        signInConfigured = root.contains(QStringLiteral("sign_in_configured"))
                                               ? root.value(QStringLiteral("sign_in_configured")).toBool()
                                               : true;
                        const QJsonArray array = root.value(QStringLiteral("accounts")).toArray();
                        for (const QJsonValue &value : array) {
                            const QJsonObject obj = value.toObject();
                            HorizonAccount account;
                            account.name = obj.value(QStringLiteral("name")).toString();
                            account.uuid = obj.value(QStringLiteral("uuid")).toString();
                            account.selected = obj.value(QStringLiteral("selected")).toBool();
                            if (!account.name.isEmpty())
                                accounts.append(account);
                        }
                    }
                }

                m_accounts = accounts;
                m_signInConfigured = signInConfigured;
                emit accountChanged();
            });

    connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError) {
        if (process->state() != QProcess::NotRunning)
            return;
        process->deleteLater();
        m_accountProcess = nullptr;
        emit accountChanged();
    });

    m_accountProcess = process;
    process->start(exe, {QStringLiteral("account"), QStringLiteral("--json")});
}

QString HorizonSession::accountName() const
{
    for (const HorizonAccount &account : m_accounts) {
        if (account.selected)
            return account.name;
    }
    return m_accounts.isEmpty() ? QString() : m_accounts.first().name;
}

bool HorizonSession::isSigningIn() const
{
    return m_signInProcess != nullptr;
}

void HorizonSession::startSignIn()
{
    if (m_signInProcess)
        return;

    const QString exe = launcherPath();
    if (exe.isEmpty()) {
        emit signInFinished(false, tr("还没有安装 Rust 版运行时。"));
        return;
    }

    auto *process = new QProcess(this);
    HorizonPaths::hideConsoleWindow(process);
    process->setProcessChannelMode(QProcess::MergedChannels);
    process->setProcessEnvironment(HorizonPaths::processEnvironment());
    process->setWorkingDirectory(HorizonPaths::runtimeRoot());

    m_signInBuffer.clear();
    m_signInUrl.clear();
    m_signInCode.clear();

    connect(process, &QProcess::readyRead, this, [this, process]() {
        appendLines(m_signInBuffer, process->readAll(), [this](const QString &line) {
            static const QRegularExpression urlRe(
                QStringLiteral("(https://[^\\s]+)"));
            static const QRegularExpression codeRe(
                QStringLiteral("code\\s+([A-Z0-9-]{4,})"));
            const QRegularExpressionMatch urlMatch = urlRe.match(line);
            if (urlMatch.hasMatch() && m_signInUrl.isEmpty()) {
                m_signInUrl = urlMatch.captured(1);
                if (!m_signInCode.isEmpty())
                    emit signInCodeReady(m_signInUrl, m_signInCode);
            }
            const QRegularExpressionMatch codeMatch = codeRe.match(line);
            if (codeMatch.hasMatch() && m_signInCode.isEmpty()) {
                m_signInCode = codeMatch.captured(1);
                if (!m_signInUrl.isEmpty())
                    emit signInCodeReady(m_signInUrl, m_signInCode);
            }
        });
    });

    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this, process](int exitCode, QProcess::ExitStatus) {
                if (m_signInProcess != process)
                    return; // 已被取消
                const QString tail = QString::fromUtf8(process->readAll()).trimmed();
                process->deleteLater();
                m_signInProcess = nullptr;

                if (exitCode == 0) {
                    refreshAccount();
                    emit signInFinished(true, tr("微软账号已登录。"));
                } else {
                    emit signInFinished(false,
                                        tail.isEmpty() ? tr("登录没有完成。") : tail);
                }
            });

    connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError) {
        if (process->state() != QProcess::NotRunning || m_signInProcess != process)
            return;
        const QString error = process->errorString();
        process->deleteLater();
        m_signInProcess = nullptr;
        emit signInFinished(false, error);
    });

    m_signInProcess = process;
    process->start(exe, {QStringLiteral("account"), QStringLiteral("sign-in")});
}

void HorizonSession::cancelSignIn()
{
    if (!m_signInProcess)
        return;
    auto *process = m_signInProcess;
    m_signInProcess = nullptr;
    process->kill();
    process->deleteLater();
    emit signInFinished(false, tr("已取消登录。"));
}

// ─────────────────────────── 准备资源 ───────────────────────────

bool HorizonSession::isPreparing() const
{
    return m_prepareProcess != nullptr;
}

void HorizonSession::startPrepare(const QString &tag, const QString &minecraftDir)
{
    if (m_prepareProcess)
        return;

    const QString exe = launcherPath();
    if (exe.isEmpty()) {
        emit prepareFinished(false, tr("还没有安装 Rust 版运行时。"));
        return;
    }
    if (!HorizonPaths::isTagInstalled(tag)) {
        emit prepareFinished(false, tr("这个版本还没安装：%1").arg(tag));
        return;
    }
    if (!minecraftDir.isEmpty() && !QFileInfo(minecraftDir).isDir()) {
        emit prepareFinished(false, tr("选择的 26.3 文件夹不存在。"));
        return;
    }

    auto *process = new QProcess(this);
    HorizonPaths::hideConsoleWindow(process);
    process->setProcessChannelMode(QProcess::MergedChannels);
    process->setProcessEnvironment(HorizonPaths::processEnvironment());
    process->setWorkingDirectory(HorizonPaths::runtimeRoot());

    m_prepareBuffer.clear();
    m_prepareTag = tag;

    QStringList args{QStringLiteral("prepare"), QStringLiteral("--version"), tag};
    if (!minecraftDir.isEmpty()) {
        args << QStringLiteral("--minecraft") << QDir::toNativeSeparators(minecraftDir);
    }

    connect(process, &QProcess::readyRead, this, [this, process]() {
        appendLines(m_prepareBuffer, process->readAll(), [this](const QString &line) {
            emit prepareLog(line);
        });
    });

    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this, process](int exitCode, QProcess::ExitStatus) {
                const QString tail = QString::fromUtf8(process->readAll()).trimmed();
                process->deleteLater();
                m_prepareProcess = nullptr;
                m_prepareTag.clear();

                if (exitCode == 0) {
                    emit prepareFinished(true, tr("资源已准备好，可以启动游戏了。"));
                } else {
                    emit prepareFinished(false,
                                         tail.isEmpty() ? tr("准备资源失败。") : tail);
                }
            });

    connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError) {
        if (process->state() != QProcess::NotRunning)
            return;
        const QString error = process->errorString();
        process->deleteLater();
        m_prepareProcess = nullptr;
        m_prepareTag.clear();
        emit prepareFinished(false, error);
    });

    m_prepareProcess = process;
    process->start(exe, args);
}

// ───────────────────────────── 启动 ─────────────────────────────

bool HorizonSession::isGameRunning() const
{
    return m_gameProcess != nullptr;
}

void HorizonSession::startPlay(const QString &instanceId)
{
    if (m_gameProcess) {
        fail(tr("已经有一个 Rust 版实例在运行了。"));
        return;
    }

    const QString exe = launcherPath();
    if (exe.isEmpty()) {
        fail(tr("还没有安装 Rust 版运行时。"));
        return;
    }

    const HorizonInstance instance = HorizonInstanceManager::instance()->instanceById(instanceId);
    if (instance.id.isEmpty()) {
        fail(tr("找不到这个实例。"));
        return;
    }
    if (instance.tag.isEmpty() || !HorizonPaths::isTagInstalled(instance.tag)) {
        fail(tr("这个实例的版本还没安装，先装一个版本。"));
        return;
    }
    if (!HorizonPaths::isTagPrepared(instance.tag)) {
        fail(tr("这个版本的资源还没准备，先准备一次资源（需要你自己的 26.3）。"));
        return;
    }
    if (!hasAccount()) {
        fail(tr("先在下面登录微软账号：Horizon 启动时需要正版账号校验。"));
        return;
    }

    auto *process = new QProcess(this);
    HorizonPaths::hideConsoleWindow(process);
    process->setProcessChannelMode(QProcess::MergedChannels);
    process->setProcessEnvironment(HorizonPaths::processEnvironment(HorizonPaths::instanceDir(instance.id)));
    process->setWorkingDirectory(HorizonPaths::instanceDir(instance.id));

    // 实例目录可能被用户手动删过：启动前补回来
    QDir().mkpath(HorizonPaths::instanceDir(instance.id) + QStringLiteral("/logs"));

    m_gameBuffer.clear();
    m_gameInstanceId = instance.id;
    m_userStopped = false;

    // 启动过程单独留一份日志，游戏自己的日志仍在 <实例>/logs/latest.log
    m_gameLogFile = new QFile(HorizonPaths::instanceDir(instance.id)
                              + QStringLiteral("/logs/blockbox-horizon.log"),
                              this);
    if (m_gameLogFile->open(QIODevice::WriteOnly | QIODevice::Append)) {
        m_gameLogFile->write(QStringLiteral("\n==== %1 启动 %2 ====\n")
                                 .arg(QDateTime::currentDateTime().toString(Qt::ISODate), instance.tag)
                                 .toUtf8());
        m_gameLogFile->flush();
    }

    connect(process, &QProcess::readyRead, this, [this, process]() {
        const QByteArray chunk = process->readAll();
        if (m_gameLogFile && m_gameLogFile->isOpen()) {
            m_gameLogFile->write(chunk);
            m_gameLogFile->flush();
        }
        appendLines(m_gameBuffer, chunk, [this](const QString &line) {
            emit gameLog(line);
        });
    });

    connect(process, &QProcess::started, this, [this, instance]() {
        HorizonInstanceManager::instance()->markLaunched(instance.id);
        emit gameStarted(instance.id);
    });

    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this, process](int exitCode, QProcess::ExitStatus) {
                if (m_gameLogFile) {
                    if (m_gameLogFile->isOpen())
                        m_gameLogFile->close();
                    m_gameLogFile->deleteLater();
                    m_gameLogFile = nullptr;
                }

                const QString instanceId = m_gameInstanceId;
                process->deleteLater();
                m_gameProcess = nullptr;
                m_gameInstanceId.clear();

                const bool stoppedByUser = m_userStopped;
                m_userStopped = false;

                QString summary;
                if (stoppedByUser) {
                    summary = tr("已停止游戏。");
                } else if (exitCode == 0) {
                    summary = tr("游戏已退出。");
                } else {
                    const QString crash = newestCrashReport(instanceId);
                    summary = crash.isEmpty()
                                  ? tr("游戏异常退出（退出码 %1）。").arg(exitCode)
                                  : tr("游戏异常退出（退出码 %1）：%2").arg(exitCode).arg(crash);
                }
                emit gameStopped(instanceId, exitCode, stoppedByUser, summary);
            });

    connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        if (m_gameLogFile) {
            if (m_gameLogFile->isOpen())
                m_gameLogFile->close();
            m_gameLogFile->deleteLater();
            m_gameLogFile = nullptr;
        }
        const QString message = process->errorString();
        process->deleteLater();
        m_gameProcess = nullptr;
        m_gameInstanceId.clear();
        emit errorOccurred(tr("启动失败：%1").arg(message));
    });

    m_gameProcess = process;
    emit gameLog(tr("正在启动 %1 …").arg(instance.tag));
    process->start(exe, {QStringLiteral("play"), QStringLiteral("--version"), instance.tag});
}

void HorizonSession::stopGame()
{
    if (!m_gameProcess)
        return;

    m_userStopped = true;
#ifdef Q_OS_WIN
    // play 里再起游戏进程，只杀启动器会留下游戏本体，连子进程一起收掉
    QProcess::startDetached(QStringLiteral("taskkill"),
                            {QStringLiteral("/PID"),
                             QString::number(m_gameProcess->processId()),
                             QStringLiteral("/T"), QStringLiteral("/F")});
#else
    m_gameProcess->terminate();
    QTimer::singleShot(3000, this, [this]() {
        if (m_gameProcess)
            m_gameProcess->kill();
    });
#endif
}

// ───────────────────────────── 日志 ─────────────────────────────

QString HorizonSession::logTail(const QString &instanceId, int lines)
{
    QFile file(HorizonPaths::instanceDir(instanceId) + QStringLiteral("/logs/latest.log"));
    if (!file.open(QIODevice::ReadOnly))
        return QString();

    const QStringList all = QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'));
    const int start = qMax(0, all.size() - qMax(1, lines));
    return all.mid(start).join(QLatin1Char('\n'));
}

QString HorizonSession::newestCrashReport(const QString &instanceId)
{
    QDir dir(HorizonPaths::instanceDir(instanceId) + QStringLiteral("/crash-reports"));
    if (!dir.exists())
        return QString();

    const QFileInfoList reports = dir.entryInfoList(QDir::Files, QDir::Time);
    if (reports.isEmpty())
        return QString();

    const QFileInfo newest = reports.first();
    QFile file(newest.absoluteFilePath());
    if (!file.open(QIODevice::ReadOnly))
        return newest.fileName();

    QString description;
    const QStringList lines = QString::fromUtf8(file.read(16 * 1024)).split(QLatin1Char('\n'));
    for (const QString &line : lines) {
        if (line.startsWith(QStringLiteral("Description:"))) {
            description = line.mid(12).trimmed();
            break;
        }
    }

    return description.isEmpty() ? newest.fileName()
                                 : QStringLiteral("%1（%2）").arg(description, newest.fileName());
}
