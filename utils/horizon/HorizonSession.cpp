/**
 * @file   HorizonSession.cpp
 * @brief  Rust 版（Horizon）的账号、准备资源与启动流程实现
 * @author BlockBox Team
 * @date   2026-12-05
 */
#include "HorizonSession.h"

#include <QDateTime>
#include <QCryptographicHash>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QTimer>
#include <QUrl>
#include <QUuid>

#include "HorizonHealth.h"
#include "HorizonInstanceManager.h"
#include "HorizonPaths.h"
#include "HorizonRuntimeService.h"
#include "utils/LanguageManager.h"
#include "utils/SettingsManager.h"

namespace {

/** 角色页「正版角色」的选中状态：正版角色不在账户列表里，只能单独记一个开关 */
const char kAuthenticRoleKey[] = "rust/authenticRoleSelected";

/** 启动器界面语言 → 游戏 options.txt 里的语言标签（Horizon 与原版同一套写法） */
QString gameLanguageTag(LanguageManager::Language lang)
{
    switch (lang) {
    case LanguageManager::ChineseTraditional: return QStringLiteral("zh_tw");
    case LanguageManager::English:            return QStringLiteral("en_us");
    case LanguageManager::Spanish:            return QStringLiteral("es_es");
    case LanguageManager::Japanese:           return QStringLiteral("ja_jp");
    case LanguageManager::Russian:            return QStringLiteral("ru_ru");
    case LanguageManager::Chinese:
    default:                                  return QStringLiteral("zh_cn");
    }
}

/**
 * @brief 启动前把界面语言写进实例的 options.txt
 *
 * Horizon 和原版一样只从 options.txt 的 lang:xxx 读语言，第一次进游戏固定是英文。
 * 这里每次启动按启动器当前语言写一遍；文件里其它设置原样保留，不碰玩家的画面音量等选项。
 *
 * @return 写进去的语言标签；写不进去（目录只读、文件被占用等）时返回空字符串
 */
QString syncOptionsLanguage(const QString &instanceDir)
{
    const QString tag = gameLanguageTag(LanguageManager::instance()->currentLanguage());
    const QString path = instanceDir + QStringLiteral("/options.txt");

    QStringList lines;
    QFile file(path);
    if (file.open(QIODevice::ReadOnly)) {
        lines = QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'));
        file.close();
        // 手改过的文件可能是 CRLF：统一去掉行尾回车，写回去仍是 LF（Horizon 自己就是这个写法）
        for (QString &line : lines) {
            if (line.endsWith(QLatin1Char('\r')))
                line.chop(1);
        }
        // 末尾空行由下面统一补一个，先去掉，避免每启动一次就多一行
        while (!lines.isEmpty() && lines.last().trimmed().isEmpty())
            lines.removeLast();
    }

    bool replaced = false;
    for (QString &line : lines) {
        const int separator = line.indexOf(QLatin1Char(':'));
        if (separator <= 0)
            continue;
        if (line.left(separator).trimmed().compare(QStringLiteral("lang"), Qt::CaseInsensitive) != 0)
            continue;
        line = QStringLiteral("lang:") + tag;
        replaced = true;
        break;
    }
    if (!replaced)
        lines << QStringLiteral("lang:") + tag;

    // 先写临时文件再替换：写到一半被打断也不会把玩家原有设置弄没
    QSaveFile out(path);
    if (!out.open(QIODevice::WriteOnly))
        return QString();
    QByteArray data = lines.join(QLatin1Char('\n')).toUtf8();
    data.append('\n');
    if (out.write(data) != data.size() || !out.commit())
        return QString();
    return tag;
}

} // namespace

// ─────────────────────── 启动身份（离线 / 第三方）───────────────────────

namespace HorizonIdentity {

HorizonLaunchRole roleOfType(const QString &type)
{
    const QString value = type.trimmed();
    // 微软正版的类型名历史上存过 "Microsoft" / "microsoft" / 「微软正版」
    if (value.contains(QStringLiteral("Microsoft"), Qt::CaseInsensitive)
        || value.contains(QStringLiteral("微软")))
        return HorizonLaunchRole::Microsoft;
    if (value.isEmpty())
        return HorizonLaunchRole::Offline;
    // 离线账户的类型名是运行时翻译过的（简中「离线」、英文「Offline」……）
    if (value.contains(QStringLiteral("离线"))
        || value.contains(QStringLiteral("offline"), Qt::CaseInsensitive))
        return HorizonLaunchRole::Offline;
    return HorizonLaunchRole::ThirdParty;
}

bool authenticRoleSelected()
{
    if (!SettingsManager::instance())
        return false;
    return SettingsManager::instance()
        ->getProperty(QString::fromLatin1(kAuthenticRoleKey), false)
        .toBool();
}

void setAuthenticRoleSelected(bool selected)
{
    if (!SettingsManager::instance())
        return;
    SettingsManager::instance()->setProperty(QString::fromLatin1(kAuthenticRoleKey), selected);
}

QString currentAccountName()
{
    if (!SettingsManager::instance())
        return QString();
    // 选中正版角色时，进游戏用的是 Horizon 里的微软账号名，不在游戏账户列表里
    if (authenticRoleSelected())
        return HorizonSession::instance()->accountName();
    return SettingsManager::instance()->getDefaultAccount().username;
}

QString currentAccountType()
{
    if (!SettingsManager::instance())
        return QString();
    return SettingsManager::instance()->getDefaultAccount().type;
}

HorizonLaunchRole currentRole()
{
    // 角色页明确选中了「正版角色」：Rust 版交给 Horizon 用那个微软账号做正版校验
    if (authenticRoleSelected())
        return HorizonLaunchRole::Microsoft;
    if (!SettingsManager::instance() || SettingsManager::instance()->getAccounts().isEmpty())
        return HorizonLaunchRole::Microsoft; // 一个游戏账户都没有：保持原来的正版校验流程
    return roleOfType(currentAccountType());
}

QString roleLabel(HorizonLaunchRole role)
{
    switch (role) {
    case HorizonLaunchRole::Offline:    return QObject::tr("离线账户");
    case HorizonLaunchRole::ThirdParty: return QObject::tr("第三方账户");
    case HorizonLaunchRole::Microsoft:
    default:                            return QObject::tr("微软正版");
    }
}

bool isValidPlayerName(const QString &name)
{
    // 与 Horizon 的校验一致：3-16 位，只认字母、数字和下划线
    static const QRegularExpression valid(QStringLiteral("^[A-Za-z0-9_]{3,16}$"));
    return valid.match(name).hasMatch();
}

QString offlineUuid(const QString &name)
{
    // 和 Java 版 UUID.nameUUIDFromBytes("OfflinePlayer:" + 名字) 完全一致
    QByteArray hash = QCryptographicHash::hash(QStringLiteral("OfflinePlayer:").toUtf8()
                                                   + name.toUtf8(),
                                               QCryptographicHash::Md5);
    if (hash.size() != 16)
        return QString();
    hash[6] = static_cast<char>((hash[6] & 0x0f) | 0x30); // version 3
    hash[8] = static_cast<char>((hash[8] & 0x3f) | 0x80); // RFC 4122 variant
    return QString::fromLatin1(hash.toHex());
}

} // namespace HorizonIdentity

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
        m_accountLoaded = true;
        emit accountChanged();
        resumePendingPlay();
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
                m_accountLoaded = true;
                emit accountChanged();
                resumePendingPlay();
            });

    connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError) {
        if (process->state() != QProcess::NotRunning)
            return;
        process->deleteLater();
        m_accountProcess = nullptr;
        m_accountLoaded = true;
        emit accountChanged();
        resumePendingPlay();
    });

    m_accountProcess = process;
    process->start(exe, {QStringLiteral("account"), QStringLiteral("--json")});
}

void HorizonSession::resumePendingPlay()
{
    if (!m_pendingPlay || m_accountProcess)
        return;
    const QString instanceId = m_pendingPlayInstanceId;
    const QString quickSaveName = m_pendingPlaySaveName;
    const QString quickServer = m_pendingPlayServer;
    m_pendingPlay = false;
    m_pendingPlayInstanceId.clear();
    m_pendingPlaySaveName.clear();
    m_pendingPlayServer.clear();
    startPlay(instanceId, quickSaveName, quickServer);
}

QString HorizonSession::accountName() const
{
    for (const HorizonAccount &account : m_accounts) {
        if (account.selected)
            return account.name;
    }
    return m_accounts.isEmpty() ? QString() : m_accounts.first().name;
}

QString HorizonSession::accountUuid() const
{
    for (const HorizonAccount &account : m_accounts) {
        if (account.selected)
            return account.uuid;
    }
    return m_accounts.isEmpty() ? QString() : m_accounts.first().uuid;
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
                // abortPrepare() 已经把这次准备摘掉了：不再当成一次「准备失败」广播
                if (m_prepareProcess != process)
                    return;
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
        if (m_prepareProcess != process)
            return;
        m_prepareProcess = nullptr;
        m_prepareTag.clear();
        emit prepareFinished(false, error);
    });

    m_prepareProcess = process;
    process->start(exe, args);
}

void HorizonSession::abortPrepare()
{
    if (!m_prepareProcess)
        return;

    QProcess *process = m_prepareProcess;
    m_prepareProcess = nullptr;
    m_prepareTag.clear();
    m_prepareBuffer.clear();

    if (process->state() != QProcess::NotRunning) {
        process->kill();
        process->waitForFinished(3000);
    }
    process->deleteLater();
}

// ─────────────────────────── 整合包导入 ───────────────────────────

bool HorizonSession::isImportingModpack() const
{
    return m_modpackProcess != nullptr;
}

void HorizonSession::importModpack(const QString &archivePath)
{
    if (m_modpackProcess)
        return;

    const QString exe = launcherPath();
    if (exe.isEmpty()) {
        emit modpackFinished(false, tr("还没有安装 Rust 版运行时。"));
        return;
    }
    if (!QFileInfo::exists(archivePath)) {
        emit modpackFinished(false, tr("整合包文件不存在。"));
        return;
    }

    auto *process = new QProcess(this);
    HorizonPaths::hideConsoleWindow(process);
    process->setProcessChannelMode(QProcess::MergedChannels);
    process->setProcessEnvironment(HorizonPaths::processEnvironment());
    process->setWorkingDirectory(HorizonPaths::runtimeRoot());

    m_modpackBuffer.clear();

    connect(process, &QProcess::readyRead, this, [this, process]() {
        appendLines(m_modpackBuffer, process->readAll(), [this](const QString &line) {
            emit modpackLog(line);
        });
    });

    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this, process](int exitCode, QProcess::ExitStatus) {
                const QString tail = QString::fromUtf8(process->readAll()).trimmed();
                process->deleteLater();
                m_modpackProcess = nullptr;

                if (exitCode == 0) {
                    emit modpackFinished(true, tr("整合包已导入，可在 Horizon 的模组包里启动。"));
                } else {
                    emit modpackFinished(false,
                                         tail.isEmpty() ? tr("整合包导入失败。") : tail);
                }
            });

    connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError) {
        if (process->state() != QProcess::NotRunning)
            return;
        const QString error = process->errorString();
        process->deleteLater();
        m_modpackProcess = nullptr;
        emit modpackFinished(false, error);
    });

    m_modpackProcess = process;
    emit modpackLog(tr("正在导入整合包：%1").arg(QDir::toNativeSeparators(archivePath)));
    process->start(exe, {QStringLiteral("modpack"), QStringLiteral("import"), archivePath});
}

// ───────────────────────────── 启动 ─────────────────────────────

QString HorizonSession::writeSessionFile(const QString &name, const QString &uuid,
                                         const QString &accessToken)
{
    QJsonObject session;
    session.insert(QStringLiteral("name"), name);
    session.insert(QStringLiteral("uuid"), uuid);
    // 离线账户没有真令牌，给个占位值：游戏会跳过正版校验，只把名字和 UUID 当成自己
    session.insert(QStringLiteral("access_token"),
                   accessToken.isEmpty() ? QStringLiteral("0") : accessToken);
    // 官方只认 msa 类型的会话，第三方账户也按这个类型交过去
    session.insert(QStringLiteral("user_type"), QStringLiteral("msa"));
    session.insert(QStringLiteral("xuid"), QJsonValue::Null);

    const QString dir = HorizonPaths::sessionsDir();
    if (!QDir().mkpath(dir))
        return QString();

    const QString path = dir + QStringLiteral("/session-")
                         + QUuid::createUuid().toString(QUuid::Id128)
                         + QStringLiteral(".json");
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return QString();
    const QByteArray data = QJsonDocument(session).toJson(QJsonDocument::Compact);
    if (file.write(data) != data.size() || !file.commit())
        return QString();
#ifndef Q_OS_WIN
    // 里面可能带着账户令牌：只留给自己读写
    QFile::setPermissions(path, QFile::ReadOwner | QFile::WriteOwner);
#endif
    // 游戏读完会自己删掉；万一它没删，过一会儿再兜底清一次
    QTimer::singleShot(10 * 60 * 1000, [path]() { QFile::remove(path); });
    return path;
}

void HorizonSession::removeSessionFile()
{
    if (m_sessionFile.isEmpty())
        return;
    const QString path = m_sessionFile;
    m_sessionFile.clear();
    QFile::remove(path);
}

bool HorizonSession::isGameRunning() const
{
    return m_gameProcess != nullptr;
}

void HorizonSession::startPlay(const QString &instanceId, const QString &quickSaveName,
                               const QString &quickServer)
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

    // 快捷启动临时指定的目标：存档名不能跳出 saves 目录，服务器地址非空时覆盖
    // 实例设置里存的地址；都不指定时完全沿用实例设置。
    const QString saveName = quickSaveName.trimmed();
    if (!saveName.isEmpty()) {
        const bool safe = saveName != QStringLiteral(".") && saveName != QStringLiteral("..")
                          && !saveName.contains(QLatin1Char('/'))
                          && !saveName.contains(QLatin1Char('\\'));
        if (!safe) {
            fail(tr("存档名无效，无法进入这个存档。"));
            return;
        }
        if (!QDir(HorizonPaths::savesDir(instanceId) + QLatin1Char('/') + saveName).exists()) {
            fail(tr("存档「%1」已经不在了，可能被删除或改名了。").arg(saveName));
            return;
        }
    }
    const QString serverAddress = quickServer.trimmed().isEmpty()
                                      ? instance.serverAddress
                                      : quickServer.trimmed();
    // 启动身份：微软正版交给官方 play（官方自己校验正版）；
    // 离线 / 第三方角色绕开官方校验，由方块盒子直接拉起游戏客户端
    const HorizonLaunchRole role = HorizonIdentity::currentRole();
    // 刚打开方块盒子（例如双击桌面快捷启动文件）时，Horizon 的账号列表还在后台读：
    // 这时按「未登录」拦下会误报正版没登录，先等账号状态读完再接着启动
    if (role == HorizonLaunchRole::Microsoft && m_accounts.isEmpty() && !m_accountLoaded) {
        m_pendingPlay = true;
        m_pendingPlayInstanceId = instanceId;
        m_pendingPlaySaveName = quickSaveName;
        m_pendingPlayServer = quickServer;
        if (!m_accountProcess)
            refreshAccount();
        return;
    }
    const bool directLaunch = (role != HorizonLaunchRole::Microsoft);
    const QString playerName = HorizonIdentity::currentAccountName();

    if (directLaunch) {
        if (playerName.isEmpty()) {
            fail(tr("先在「账户管理 > 角色」里选一个离线或第三方账户。"));
            return;
        }
        if (!HorizonIdentity::isValidPlayerName(playerName)) {
            fail(tr("「%1」不能当游戏角色名：Rust 版只接受 3-16 位字母、数字或下划线。")
                     .arg(playerName));
            return;
        }
        if (!QFileInfo::exists(HorizonPaths::clientExe(instance.tag))) {
            fail(tr("这个版本里找不到游戏客户端，重新安装一次版本再试。"));
            return;
        }
    } else if (!hasAccount()) {
        fail(tr("先在下面登录微软账号，或者在「账户管理 > 角色」里选一个离线 / 第三方账户。"));
        return;
    }

    HorizonInstanceManager::instance()->setActiveInstanceId(instance.id);

    // 离线 / 第三方：先写会话文件（游戏启动时读一次就删，方块盒子再兜底删一遍）
    removeSessionFile();
    if (directLaunch) {
        QString uuid;
        QString token = QStringLiteral("0");
        if (role == HorizonLaunchRole::ThirdParty && SettingsManager::instance()) {
            const AccountInfo account = SettingsManager::instance()->getDefaultAccount();
            uuid = account.uuid;
            if (!account.accessToken.isEmpty())
                token = account.accessToken;
        }
        // UUID 必须是 32 位十六进制：第三方皮肤站给的常带横线，这里统一去掉
        uuid.remove(QLatin1Char('-'));
        if (uuid.isEmpty())
            uuid = HorizonIdentity::offlineUuid(playerName);

        m_sessionFile = writeSessionFile(playerName, uuid, token);
        if (m_sessionFile.isEmpty()) {
            fail(tr("没能写入启动用的账号信息，检查一下数据目录的写入权限。"));
            return;
        }
    }

    // 官方 play 在启动器目录里跑；直接拉客户端时工作目录就是实例目录
    const QString program = directLaunch ? HorizonPaths::clientExe(instance.tag) : exe;
    const QString workDir = directLaunch ? HorizonPaths::instanceDir(instance.id)
                                         : HorizonPaths::runtimeRoot();

    auto *process = new QProcess(this);
    HorizonPaths::hideConsoleWindow(process);
    process->setProcessChannelMode(QProcess::MergedChannels);
    process->setProcessEnvironment(HorizonPaths::processEnvironment(HorizonPaths::instanceDir(instance.id)));
    process->setWorkingDirectory(workDir);

    // 实例目录可能被用户手动删过：启动前补回来
    QDir().mkpath(HorizonPaths::instanceDir(instance.id) + QStringLiteral("/logs"));

    // 语言：Horizon 第一次进游戏默认英文，启动前按启动器语言写一次，用户不用每次手动翻设置
    const QString langTag = syncOptionsLanguage(HorizonPaths::instanceDir(instance.id));
    if (langTag.isEmpty()) {
        emit gameLog(tr("没能写入游戏语言设置（options.txt），进游戏后可能还是英文。"));
    } else {
        const QString langName =
            LanguageManager::nativeName(LanguageManager::instance()->currentLanguage());
        emit gameLog(tr("游戏语言已设为%1。").arg(langName));
    }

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
                removeSessionFile();

                const bool stoppedByUser = m_userStopped;
                m_userStopped = false;

                QString summary;
                if (stoppedByUser) {
                    summary = tr("已停止游戏。");
                } else if (exitCode == 0) {
                    summary = tr("游戏已退出。");
                } else {
                    // 游戏自己的退出码会被 play 吞掉，真正的原因要从崩溃报告/日志里找；
                    // 先给一句能看懂的解释，原始报告由界面上的「崩溃报告」按钮打开
                    const QString crash = HorizonHealth::newestCrashReason(instanceId);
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
        removeSessionFile();
        emit errorOccurred(tr("启动失败：%1").arg(message));
    });

    // 实例级启动选项：服务器地址与额外参数，两种启动方式都要带给游戏
    QStringList args;
    if (directLaunch) {
        // 直接拉客户端：资源、游戏目录、日志目录都显式给，位置与官方 play 一致
        args << QStringLiteral("--resources")
             << QDir::toNativeSeparators(HorizonPaths::preparedResourcesDir(instance.tag))
             << QStringLiteral("--game-dir")
             << QDir::toNativeSeparators(HorizonPaths::instanceDir(instance.id))
             << QStringLiteral("--home")
             << QDir::toNativeSeparators(HorizonPaths::instanceDir(instance.id))
             << QStringLiteral("--session-file") << QDir::toNativeSeparators(m_sessionFile);
        if (!saveName.isEmpty()) {
            args << QStringLiteral("--quickPlaySingleplayer") << saveName;
        } else if (!serverAddress.isEmpty()) {
            args << QStringLiteral("--quickPlayMultiplayer") << serverAddress;
        }
        if (!instance.extraArgs.isEmpty()) {
            const QStringList extra = QProcess::splitCommand(instance.extraArgs);
            for (const QString &token : extra) {
                if (token.trimmed().isEmpty())
                    continue;
                args << token;
            }
        }
    } else {
        args << QStringLiteral("play") << QStringLiteral("--version") << instance.tag;
        if (!saveName.isEmpty()) {
            args << QStringLiteral("--arg") << QStringLiteral("--quickPlaySingleplayer")
                 << QStringLiteral("--arg") << saveName;
        } else if (!serverAddress.isEmpty()) {
            args << QStringLiteral("--arg") << QStringLiteral("--server")
                 << QStringLiteral("--arg") << serverAddress;
        }
        if (!instance.extraArgs.isEmpty()) {
            const QStringList extra = QProcess::splitCommand(instance.extraArgs);
            for (const QString &token : extra) {
                if (token.trimmed().isEmpty())
                    continue;
                args << QStringLiteral("--arg") << token;
            }
        }
    }

    m_gameProcess = process;
    emit gameLog(tr("正在启动 %1 …").arg(instance.tag));
    if (directLaunch) {
        if (role == HorizonLaunchRole::Offline) {
            emit gameLog(tr("本次用离线账户「%1」启动：单人游戏和离线模式服务器都能进，"
                            "进需要正版验证的线上服务器要用微软正版账户。")
                             .arg(playerName));
        } else {
            emit gameLog(tr("本次用第三方账户「%1」启动：进游戏用的就是这个角色名，"
                            "进需要正版验证的线上服务器要用微软正版账户。")
                             .arg(playerName));
        }
    }
    if (!saveName.isEmpty())
        emit gameLog(tr("启动后直接进入存档：%1").arg(saveName));
    else if (!serverAddress.isEmpty())
        emit gameLog(tr("启动后直接进入服务器：%1").arg(serverAddress));
    process->start(program, args);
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
    // macOS / Linux：play 也是父进程，游戏在同一个进程组里。
    // 先给整个组发 TERM，几秒后还在就发 KILL，避免只结束启动器、游戏留在后台。
    const qint64 pid = m_gameProcess->processId();
    if (pid > 0)
        QProcess::startDetached(QStringLiteral("kill"),
                                {QStringLiteral("-TERM"), QStringLiteral("-%1").arg(pid)});
    else
        m_gameProcess->terminate();

    QTimer::singleShot(3000, this, [this, pid]() {
        if (!m_gameProcess)
            return;
        if (pid > 0)
            QProcess::startDetached(QStringLiteral("kill"),
                                    {QStringLiteral("-KILL"), QStringLiteral("-%1").arg(pid)});
        else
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
