/**
 * @file   HorizonHealth.cpp
 * @brief  Rust 版（Horizon）启动体检、崩溃解释与本地维护实现
 * @author BlockBox Team
 * @date   2026-12-06
 */
#include "HorizonHealth.h"

#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QObject>
#include <QRegularExpression>
#include <QStorageInfo>
#include <QSysInfo>

#include "HorizonInstanceManager.h"
#include "HorizonPaths.h"
#include "HorizonRuntimeService.h"
#include "HorizonSession.h"
#include "utils/plugin/PluginZip.h"

namespace {

constexpr qint64 kMinFreeBytes = 200LL * 1024 * 1024; // 200 MB 以下不给启动

QString describeSize(qint64 bytes)
{
    return HorizonPaths::humanSize(bytes);
}

/** 目录是否可写：真的写一个临时文件，失败就当作不可写 */
bool directoryWritable(const QString &dirPath, QString *reason)
{
    QDir dir(dirPath);
    if (!dir.exists() && !QDir().mkpath(dirPath)) {
        if (reason)
            *reason = QObject::tr("目录不存在，也无法创建");
        return false;
    }

    const QString probe = dirPath + QStringLiteral("/.blockbox-write-test");
    QFile file(probe);
    if (!file.open(QIODevice::WriteOnly)) {
        if (reason)
            *reason = file.errorString();
        return false;
    }
    file.write("ok");
    file.close();
    QFile::remove(probe);
    return true;
}

QString readFileLimited(const QString &path, int maxChars)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return QString();
    return QString::fromUtf8(file.read(maxChars));
}

QString newestFileIn(const QString &dirPath)
{
    QDir dir(dirPath);
    if (!dir.exists())
        return QString();
    const QFileInfoList files = dir.entryInfoList(QDir::Files, QDir::Time);
    return files.isEmpty() ? QString() : files.first().absoluteFilePath();
}

} // namespace

namespace HorizonHealth {

QVector<HorizonCheck> preflight(const QString &instanceId, bool requireAccount)
{
    QVector<HorizonCheck> checks;
    auto add = [&checks](const QString &id, const QString &title, bool ok,
                         const QString &detail, const QString &fix, bool blocking = true) {
        HorizonCheck check;
        check.id = id;
        check.title = title;
        check.ok = ok;
        check.detail = detail;
        check.fix = fix;
        check.blocking = blocking;
        checks.append(check);
    };

    // 1) 平台
    const bool platformOk = HorizonPaths::isSupportedPlatform() && HorizonPaths::hasPlatformBuild();
    add(QStringLiteral("platform"), QObject::tr("设备支持"),
        platformOk,
        platformOk ? QObject::tr("当前系统（%1）在官方支持范围内。").arg(HorizonPaths::platformName())
                   : QObject::tr("当前系统（%1）没有官方构建。").arg(HorizonPaths::platformName()),
        QObject::tr("Rust 版只支持 Windows x64、macOS 与 Linux x86_64，手机与 ARM Windows 无法运行。"));

    // 2) 运行时
    HorizonRuntimeService *runtime = HorizonRuntimeService::instance();
    // 刚打开页面时 --version 自检是异步的，状态可能还是 Unknown；
    // 只要文件在就先当作可用，避免用户点得快被误拦一次。
    QString launcherPath = runtime->launcherPath();
    if (launcherPath.isEmpty())
        launcherPath = HorizonPaths::launcherExe();
    const bool runtimeReady =
        runtime->isReady()
        || (runtime->state() == HorizonRuntimeService::State::Unknown
            && QFileInfo::exists(launcherPath));
    QString runtimeDetail;
    if (runtimeReady && !runtime->isReady()) {
        runtimeDetail = QObject::tr("运行时文件已找到，正在自检。");
    } else if (runtimeReady) {
        runtimeDetail = runtime->launcherVersion().isEmpty()
                            ? QObject::tr("运行时已就绪。")
                            : QObject::tr("运行时 %1 已就绪。").arg(runtime->launcherVersion());
    } else if (runtime->state() == HorizonRuntimeService::State::Broken) {
        runtimeDetail = QObject::tr("运行时文件在，但跑不起来。");
    } else {
        runtimeDetail = QObject::tr("还没有安装运行时。");
    }
    add(QStringLiteral("runtime"), QObject::tr("运行时"), runtimeReady, runtimeDetail,
        QObject::tr("回 Rust 版首页点「下载并安装运行时」，装完再体检一次。"));

    // 3) 实例
    HorizonInstanceManager *manager = HorizonInstanceManager::instance();
    const HorizonInstance instance = manager->instanceById(instanceId);
    const bool instanceOk = !instance.id.isEmpty();
    add(QStringLiteral("instance"), QObject::tr("实例"), instanceOk,
        instanceOk ? QObject::tr("实例「%1」存在。").arg(instance.name)
                   : QObject::tr("找不到这个实例，可能已被删除。"),
        QObject::tr("在实例列表里重新选一个，或新建一个 Rust 版实例。"));

    if (!instanceOk) {
        // 实例都不存在时后面的路径检查没有意义
        return checks;
    }

    // 4) 版本本体
    const bool tagInstalled = !instance.tag.isEmpty() && HorizonPaths::isTagInstalled(instance.tag);
    add(QStringLiteral("build"), QObject::tr("游戏版本"), tagInstalled,
        tagInstalled ? QObject::tr("版本 %1 已安装。").arg(instance.tag)
                     : QObject::tr("实例使用的版本 %1 还没安装。").arg(instance.tag),
        QObject::tr("在版本列表里安装这个版本，或者把实例切到一个已安装的版本。"));

    // 5) 资源准备
    const bool prepared = tagInstalled && HorizonPaths::isTagPrepared(instance.tag);
    add(QStringLiteral("prepared"), QObject::tr("游戏资源"), prepared,
        prepared ? QObject::tr("这个版本的资源已准备好。")
                 : QObject::tr("还没用你自己的 26.3 准备过资源。"),
        QObject::tr("选一个包含 26.3 的游戏文件夹，点「开始准备资源」（第一次会比较久）。"));

    // 6) 音效：缺了能进游戏，但会静音，只提示不拦
    if (tagInstalled && prepared) {
        const bool sounds = HorizonPaths::hasTagSounds(instance.tag);
        add(QStringLiteral("sounds"), QObject::tr("音效资源"), sounds,
            sounds ? QObject::tr("音效资源完整。")
                   : QObject::tr("资源准备好了，但缺音效。"),
            QObject::tr("重新准备一次资源即可补上音效。"), false);
    }

    // 7) 启动身份：微软正版要看 Horizon 登录，离线 / 第三方看选的游戏角色
    HorizonSession *session = HorizonSession::instance();
    session->refreshAccount();
    const HorizonLaunchRole role = HorizonIdentity::currentRole();
    const QString playerName = HorizonIdentity::currentAccountName();

    bool accountOk = true;
    QString accountDetail;
    QString accountFix;
    if (role == HorizonLaunchRole::Microsoft) {
        accountOk = !requireAccount || session->hasAccount();
        accountDetail = accountOk
                            ? (session->hasAccount()
                                   ? QObject::tr("用微软正版启动，Horizon 已登录：%1。")
                                         .arg(session->accountName())
                                   : QObject::tr("本次启动不需要账号。"))
                            : QObject::tr("选中的是微软正版角色，但还没有登录微软账号。");
        accountFix = QObject::tr("点「登录微软账号」输入验证码即可；"
                                 "也可以在「账户管理 > 角色」里选离线 / 第三方账户直接玩。");
    } else if (playerName.isEmpty()) {
        accountOk = false;
        accountDetail = QObject::tr("选中的角色已经不在账户列表里了。");
        accountFix = QObject::tr("去「账户管理 > 角色」重新选一个账户。");
    } else if (!HorizonIdentity::isValidPlayerName(playerName)) {
        accountOk = false;
        accountDetail = QObject::tr("角色名「%1」Rust 版不接受。").arg(playerName);
        accountFix = QObject::tr("Rust 版只接受 3-16 位字母、数字或下划线的角色名，"
                                 "换一个账户或改个名字再来。");
    } else {
        accountDetail = role == HorizonLaunchRole::Offline
                            ? QObject::tr("用离线账户「%1」启动。").arg(playerName)
                            : QObject::tr("用第三方账户「%1」启动。").arg(playerName);
        accountFix = QObject::tr("进需要正版验证的线上服务器，要在「账户管理 > 角色」里"
                                 "切回微软正版账户并登录。");
    }
    // 账号读取是异步的：刚打开页面就点启动时可能还没读完，微软正版这一项不拿它拦人，
    // 真正的拦截留给官方 play 自己（失败信息同样会显示出来）；离线 / 第三方是本地判断，可以直接拦。
    add(QStringLiteral("account"), QObject::tr("启动身份"), accountOk, accountDetail, accountFix,
        !accountOk && role != HorizonLaunchRole::Microsoft);

    // 8) 目录可写
    QString writeReason;
    const bool writable = directoryWritable(HorizonPaths::instanceDir(instance.id), &writeReason);
    add(QStringLiteral("writable"), QObject::tr("实例目录可写"), writable,
        writable ? QObject::tr("可以往实例目录写入存档与日志。")
                 : QObject::tr("实例目录写不进去：%1").arg(writeReason),
        QObject::tr("检查目录权限，或把方块盒子换到用户目录下再试。"));

    // 9) 磁盘空间
    const QStorageInfo storage(HorizonPaths::instanceDir(instance.id));
    if (storage.isValid()) {
        const qint64 freeBytes = storage.bytesAvailable();
        const bool enough = freeBytes >= kMinFreeBytes;
        add(QStringLiteral("disk"), QObject::tr("磁盘空间"), enough,
            enough ? QObject::tr("剩余 %1。").arg(describeSize(freeBytes))
                   : QObject::tr("只剩 %1，可能不够写存档与日志。").arg(describeSize(freeBytes)),
            QObject::tr("清理一些空间后再启动；Rust 版的存档和日志也会占用磁盘。"), false);
    }

    // 10) 26.3 来源：只作为提示，准备过一次之后源目录可以删
    if (!instance.minecraftDir.isEmpty()) {
        const bool sourceExists = QFileInfo(instance.minecraftDir).isDir();
        add(QStringLiteral("source"), QObject::tr("26.3 来源"), sourceExists,
            sourceExists ? QObject::tr("上次准备资源用的目录还在：%1")
                               .arg(QDir::toNativeSeparators(instance.minecraftDir))
                         : QObject::tr("上次准备资源用的目录已经不在了（不影响已准备好的实例）。"),
            QObject::tr("以后要重新准备资源时，再选一次 26.3 文件夹即可。"), false);
    }

    return checks;
}

bool readyToLaunch(const QVector<HorizonCheck> &checks)
{
    for (const HorizonCheck &check : checks) {
        if (!check.ok && check.blocking)
            return false;
    }
    return true;
}

QString checksToText(const QVector<HorizonCheck> &checks)
{
    QStringList lines;
    for (const HorizonCheck &check : checks) {
        lines << QStringLiteral("%1 %2：%3")
                     .arg(check.ok ? QStringLiteral("[通过]") : QStringLiteral("[未通过]"),
                          check.title, check.detail);
        if (!check.ok && !check.fix.isEmpty())
            lines << QStringLiteral("      建议：%1").arg(check.fix);
    }
    return lines.join(QLatin1Char('\n'));
}

QString newestCrashReason(const QString &instanceId)
{
    const QString newest = newestFileIn(HorizonPaths::crashReportsDir(instanceId));
    if (newest.isEmpty())
        return QString();

    const QString text = readFileLimited(newest, 32 * 1024);
    const QStringList lines = text.split(QLatin1Char('\n'));
    for (const QString &line : lines) {
        if (line.startsWith(QStringLiteral("Description:"))) {
            const QString description = line.mid(12).trimmed();
            if (!description.isEmpty())
                return description;
        }
    }
    const QString explained = explainFailure(text);
    return explained.isEmpty() ? QFileInfo(newest).fileName() : explained;
}

QStringList crashReportFiles(const QString &instanceId)
{
    QDir dir(HorizonPaths::crashReportsDir(instanceId));
    if (!dir.exists())
        return {};
    QStringList paths;
    const QFileInfoList files = dir.entryInfoList(QDir::Files, QDir::Time);
    for (const QFileInfo &file : files)
        paths << file.absoluteFilePath();
    return paths;
}

QString crashReportText(const QString &instanceId, const QString &filePath, int maxChars)
{
    Q_UNUSED(instanceId)
    if (filePath.isEmpty())
        return QString();

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly))
        return QObject::tr("打不开这份崩溃报告：%1").arg(file.errorString());

    const QByteArray data = file.read(maxChars);
    QString text = QString::fromUtf8(data);
    if (file.size() > maxChars)
        text += QStringLiteral("\n\n…（报告较长，只显示前 %1 KB）").arg(maxChars / 1024);
    return text;
}

QString latestLogTail(const QString &instanceId, int lines)
{
    const QStringList candidates = {
        HorizonPaths::logsDir(instanceId) + QStringLiteral("/latest.log"),
        HorizonPaths::logsDir(instanceId) + QStringLiteral("/blockbox-horizon.log")
    };
    for (const QString &path : candidates) {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly))
            continue;
        const QStringList all = QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'));
        const int start = qMax(0, all.size() - qMax(1, lines));
        return all.mid(start).join(QLatin1Char('\n'));
    }
    return QString();
}

QString explainFailure(const QString &text)
{
    const QString lower = text.toLower();
    if (lower.trimmed().isEmpty())
        return QString();

    auto containsAny = [&lower](const QStringList &needles) {
        for (const QString &needle : needles) {
            if (lower.contains(needle))
                return true;
        }
        return false;
    };

    if (containsAny({QStringLiteral("outofmemory"), QStringLiteral("out of memory"),
                     QStringLiteral("java heap space"), QStringLiteral("内存不足")})) {
        return QObject::tr("内存不够用：存档或资源一次要加载的内容太多。关掉其它占内存的软件，"
                           "或换一台内存更大的机器再试。");
    }
    if (containsAny({QStringLiteral("vulkan"), QStringLiteral("d3d12"), QStringLiteral("dx12"),
                     QStringLiteral("graphics device"), QStringLiteral("renderer"),
                     QStringLiteral("no suitable gpu"), QStringLiteral("驱动")})) {
        return QObject::tr("显卡/图形接口初始化失败：更新显卡驱动，或确认显卡支持 Vulkan / DX12。"
                           "笔记本双显卡时可以试着强制用独显运行。");
    }
    if (containsAny({QStringLiteral("prepare"), QStringLiteral("horizon-resources"),
                     QStringLiteral("missing assets"), QStringLiteral("resource pack"),
                     QStringLiteral("26.3")})
        && containsAny({QStringLiteral("missing"), QStringLiteral("not found"),
                        QStringLiteral("failed"), QStringLiteral("缺少")})) {
        return QObject::tr("游戏资源不完整：多半是还没准备资源，或准备时用的 26.3 文件不全。"
                           "回 Rust 版首页重新准备一次资源。");
    }
    if (containsAny({QStringLiteral("sign in"), QStringLiteral("signin"), QStringLiteral("token"),
                     QStringLiteral("401"), QStringLiteral("unauthorized"),
                     QStringLiteral("account"), QStringLiteral("登录")})) {
        return QObject::tr("账号校验没过：微软登录可能过期了。重新登录一次微软账号再启动。");
    }
    if (containsAny({QStringLiteral("failed to download"), QStringLiteral("timed out"),
                     QStringLiteral("timeout"), QStringLiteral("connection refused"),
                     QStringLiteral("network"), QStringLiteral("dns"), QStringLiteral("网络")})) {
        return QObject::tr("联网失败：检查网络或代理，也可以在设置里换一个 Rust 版镜像后重试。");
    }
    if (containsAny({QStringLiteral("permission denied"), QStringLiteral("access is denied"),
                     QStringLiteral("拒绝访问"), QStringLiteral("权限")})) {
        return QObject::tr("没有写入权限：可能是杀毒软件或目录权限拦住了。把方块盒子换到用户目录，"
                           "或把安装目录加入杀毒软件白名单。");
    }
    if (containsAny({QStringLiteral("missing dll"), QStringLiteral("could not load"),
                     QStringLiteral("找不到指定的模块")})) {
        return QObject::tr("缺少系统组件：安装最新的 Visual C++ 运行库后重试。");
    }
    if (containsAny({QStringLiteral("panicked at"), QStringLiteral("rust panic"),
                     QStringLiteral("panic")})) {
        return QObject::tr("游戏本体发生 Rust 层崩溃：这通常是这个版本自身的 bug。"
                           "可以回滚到上一个版本，或在官方仓库反馈这份崩溃报告。");
    }
    if (containsAny({QStringLiteral("mod"), QStringLiteral("模组")})
        && containsAny({QStringLiteral("incompatible"), QStringLiteral("failed to load"),
                        QStringLiteral("unsupported")})) {
        return QObject::tr("有模组和当前版本不兼容：先移除最近加的模组再试。"
                           "注意 Rust 版不加载 Java 版的 Fabric / Forge 模组。");
    }
    if (containsAny({QStringLiteral("java"), QStringLiteral("jdk"), QStringLiteral("jre")})
        && containsAny({QStringLiteral("not found"), QStringLiteral("missing"),
                        QStringLiteral("missing java")})) {
        return QObject::tr("准备资源需要 Java，但机器上没找到：装一个 Java 25 后重新准备资源。");
    }
    if (containsAny({QStringLiteral(".installed"), QStringLiteral("not installed"),
                     QStringLiteral("尚未安装")})) {
        return QObject::tr("这个版本没装完整：删掉它在版本列表里重新安装一次。");
    }

    // 没命中规则就取最长的一行有效信息，至少给用户一个原话
    QString best;
    for (const QString &line : text.split(QLatin1Char('\n'))) {
        const QString trimmed = line.trimmed();
        if (trimmed.size() > best.size() && trimmed.size() < 300)
            best = trimmed;
    }
    return best;
}

QString diagnostics(const QString &instanceId)
{
    HorizonInstanceManager *manager = HorizonInstanceManager::instance();
    const HorizonInstance instance = manager->instanceById(instanceId);
    HorizonRuntimeService *runtime = HorizonRuntimeService::instance();
    HorizonSession *session = HorizonSession::instance();

    QStringList lines;
    lines << QObject::tr("=== 方块盒子 Rust 版诊断 ===");
    lines << QObject::tr("时间：%1").arg(QDateTime::currentDateTime().toString(Qt::ISODate));
    lines << QObject::tr("系统：%1 / %2")
                 .arg(HorizonPaths::platformName(), QSysInfo::prettyProductName());
    lines << QObject::tr("镜像：%1").arg(HorizonPaths::mirrorBase());
    lines << QObject::tr("运行时：%1（%2）")
                 .arg(runtime->launcherVersion().isEmpty() ? QObject::tr("未安装")
                                                           : runtime->launcherVersion(),
                      runtime->launcherPath());
    lines << QObject::tr("实例：%1（%2）").arg(instance.name, instance.id);
    lines << QObject::tr("版本：%1（上一版：%2）")
                 .arg(instance.tag.isEmpty() ? QObject::tr("未设置") : instance.tag,
                      instance.previousTag.isEmpty() ? QObject::tr("无") : instance.previousTag);
    const HorizonLaunchRole role = HorizonIdentity::currentRole();
    const QString playerName = HorizonIdentity::currentAccountName();
    lines << QObject::tr("启动身份：%1").arg(
        role == HorizonLaunchRole::Microsoft
            ? QObject::tr("微软正版（Horizon 账号：%1）")
                  .arg(session->hasAccount() ? session->accountName() : QObject::tr("未登录"))
            : QObject::tr("%1「%2」").arg(HorizonIdentity::roleLabel(role), playerName));
    lines << QObject::tr("实例目录：%1").arg(QDir::toNativeSeparators(HorizonPaths::instanceDir(instance.id)));
    lines << QObject::tr("存档目录：%1").arg(QDir::toNativeSeparators(HorizonPaths::savesDir(instance.id)));

    lines << QString();
    lines << QObject::tr("--- 启动体检 ---");
    lines << checksToText(preflight(instanceId, true));

    const QString crash = newestCrashReason(instanceId);
    if (!crash.isEmpty()) {
        lines << QString();
        lines << QObject::tr("--- 最近一次崩溃 ---");
        lines << crash;
    }

    const QString log = latestLogTail(instanceId, 120);
    if (!log.trimmed().isEmpty()) {
        lines << QString();
        lines << QObject::tr("--- 日志尾部 ---");
        lines << log;
    }

    return lines.join(QLatin1Char('\n'));
}

} // namespace HorizonHealth

namespace HorizonMaintenance {

namespace {

QString contentDir(const QString &instanceId, ContentKind kind)
{
    switch (kind) {
    case ContentKind::ResourcePack:
        return HorizonPaths::resourcePacksDir(instanceId);
    case ContentKind::ShaderPack:
        return HorizonPaths::shaderPacksDir(instanceId);
    case ContentKind::DataPack:
        return HorizonPaths::datapacksDir(instanceId);
    case ContentKind::Mod:
        return HorizonPaths::modsDir(instanceId);
    }
    return QString();
}

QString safeBackupName(const QString &worldName)
{
    QString name = worldName;
    name.replace(QRegularExpression(QStringLiteral("[\\\\/:*?\"<>|]")), QStringLiteral("_"));
    return name.isEmpty() ? QStringLiteral("world") : name;
}

} // namespace

QStringList worldNames(const QString &instanceId)
{
    QStringList worlds;
    QDir saves(HorizonPaths::savesDir(instanceId));
    if (!saves.exists())
        return worlds;

    const QFileInfoList entries = saves.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    for (const QFileInfo &entry : entries) {
        if (entry.fileName().contains(QStringLiteral(".old_"))
            || entry.fileName().contains(QStringLiteral(".restoring_"))) {
            continue;
        }
        if (QFileInfo::exists(entry.absoluteFilePath() + QStringLiteral("/level.dat"))
            || QDir(entry.absoluteFilePath() + QStringLiteral("/region")).exists()) {
            worlds << entry.fileName();
        }
    }
    return worlds;
}

QStringList worldBackups(const QString &instanceId, const QString &worldName)
{
    const QString dirPath = HorizonPaths::backupsDir(instanceId) + QLatin1Char('/')
                            + safeBackupName(worldName);
    QDir dir(dirPath);
    if (!dir.exists())
        return {};
    QStringList paths;
    const QFileInfoList files = dir.entryInfoList({QStringLiteral("*.zip")}, QDir::Files, QDir::Time);
    for (const QFileInfo &file : files)
        paths << file.absoluteFilePath();
    return paths;
}

bool backupWorld(const QString &instanceId, const QString &worldName, const QString &note,
                 QString *archivePath, QString *error)
{
    Q_UNUSED(note) // 备注暂时只放在文件名旁边，不单独建清单
    const QString worldPath = HorizonPaths::savesDir(instanceId) + QLatin1Char('/') + worldName;
    if (!QFileInfo(worldPath).isDir()) {
        if (error)
            *error = QObject::tr("存档目录不存在：%1").arg(QDir::toNativeSeparators(worldPath));
        return false;
    }

    const QString dirPath = HorizonPaths::backupsDir(instanceId) + QLatin1Char('/')
                            + safeBackupName(worldName);
    if (!QDir().mkpath(dirPath)) {
        if (error)
            *error = QObject::tr("无法创建备份目录。");
        return false;
    }

    const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"));
    const QString zipPath = dirPath + QLatin1Char('/') + safeBackupName(worldName)
                            + QLatin1Char('_') + stamp + QStringLiteral(".zip");

    bool ok = false;
    const int entries = PluginZip::zipDirectory(worldPath, zipPath, &ok);
    if (!ok || entries < 0) {
        QFile::remove(zipPath);
        if (error)
            *error = QObject::tr("打包存档失败，可能是文件被游戏占用。");
        return false;
    }

    if (archivePath)
        *archivePath = zipPath;
    return true;
}

bool restoreWorld(const QString &instanceId, const QString &worldName,
                  const QString &backupPath, QString *error)
{
    if (!QFileInfo::exists(backupPath)) {
        if (error)
            *error = QObject::tr("备份文件已经找不到了。");
        return false;
    }

    const QString worldPath = HorizonPaths::savesDir(instanceId) + QLatin1Char('/') + worldName;
    const QString oldPath = worldPath + QStringLiteral(".old_")
                            + QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMddHHmmss"));

    const bool hadOld = QFileInfo::exists(worldPath);
    if (hadOld && !QDir().rename(worldPath, oldPath)) {
        if (error)
            *error = QObject::tr("当前存档正被占用，先退出游戏再恢复。");
        return false;
    }

    bool ok = false;
    PluginZip::extractAllToDir(backupPath, worldPath, &ok);
    if (!ok) {
        QDir(worldPath).removeRecursively();
        if (hadOld)
            QDir().rename(oldPath, worldPath);
        if (error)
            *error = QObject::tr("解压备份失败，已把原存档放回原处。");
        return false;
    }

    if (hadOld)
        QDir(oldPath).removeRecursively();
    return true;
}

bool deleteBackup(const QString &backupPath, QString *error)
{
    if (!QFile::remove(backupPath)) {
        if (error)
            *error = QObject::tr("删除失败，文件可能正被占用。");
        return false;
    }
    return true;
}

QStringList contentFiles(const QString &instanceId, ContentKind kind)
{
    QDir dir(contentDir(instanceId, kind));
    if (!dir.exists())
        return {};
    QStringList names;
    const QFileInfoList files = dir.entryInfoList(QDir::Files, QDir::Name);
    for (const QFileInfo &file : files)
        names << file.fileName();
    return names;
}

bool installContent(const QString &instanceId, ContentKind kind, const QString &sourceFile,
                    QString *destPath, QString *error)
{
    const QFileInfo source(sourceFile);
    if (!source.isFile()) {
        if (error)
            *error = QObject::tr("选择的不是一个文件。");
        return false;
    }

    const QString dirPath = contentDir(instanceId, kind);
    if (!QDir().mkpath(dirPath)) {
        if (error)
            *error = QObject::tr("无法创建目标目录：%1").arg(QDir::toNativeSeparators(dirPath));
        return false;
    }

    const QString target = dirPath + QLatin1Char('/') + source.fileName();
    if (QFileInfo::exists(target) && !QFile::remove(target)) {
        if (error)
            *error = QObject::tr("同名文件正被占用，先关掉游戏再试。");
        return false;
    }
    if (!QFile::copy(source.absoluteFilePath(), target)) {
        if (error)
            *error = QObject::tr("复制失败，检查磁盘空间与目录权限。");
        return false;
    }

    if (destPath)
        *destPath = target;
    return true;
}

qint64 instanceSize(const QString &instanceId)
{
    qint64 total = 0;
    QDirIterator it(HorizonPaths::instanceDir(instanceId),
                    QDir::Files | QDir::NoDotAndDotDot | QDir::Hidden,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        total += it.fileInfo().size();
    }
    return total;
}

int worldCount(const QString &instanceId)
{
    return worldNames(instanceId).size();
}

} // namespace HorizonMaintenance
