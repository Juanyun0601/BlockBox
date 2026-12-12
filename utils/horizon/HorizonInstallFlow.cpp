/**
 * @file   HorizonInstallFlow.cpp
 * @brief  Rust 版（Horizon）「安装新实例」整条流水线的实现
 * @author BlockBox Team
 * @date   2026-12-11
 */
#include "HorizonInstallFlow.h"

#include <QDir>
#include <QFileInfo>
#include <QTimer>

#include "platform.h"
#include "HorizonCatalog.h"
#include "HorizonGameInstaller.h"
#include "HorizonInstanceManager.h"
#include "HorizonPaths.h"
#include "HorizonRuntimeService.h"
#include "HorizonSession.h"
#include "utils/VersionDownloader.h"

namespace {

// 整条流水线的进度区间：每个步骤各占一段，界面只需要看总进度
const int kRuntimeBandStart = 0;
const int kRuntimeBandEnd = 25;
const int kBuildBandStart = 25;
const int kBuildBandEnd = 60;
const int kMinecraftBandStart = 60;
const int kMinecraftBandEnd = 85;
const int kPrepareBandStart = 85;
const int kPrepareBandEnd = 97;

/** 把某一步内部的 0-100 折算成整条流水线的百分比 */
int bandPercent(int start, int end, int inner)
{
    if (inner < 0)
        return start;
    return qBound(start, start + (end - start) * qBound(0, inner, 100) / 100, end);
}

} // namespace

HorizonInstallFlow *HorizonInstallFlow::s_instance = nullptr;

HorizonInstallFlow *HorizonInstallFlow::instance()
{
    if (!s_instance)
        s_instance = new HorizonInstallFlow();
    return s_instance;
}

QString HorizonInstallFlow::managedMinecraftDir()
{
    return HorizonPaths::dataRoot() + QStringLiteral("/minecraft");
}

bool HorizonInstallFlow::hasGameFiles(const QString &gameDir, const QString &gameVersion)
{
    if (gameDir.isEmpty() || gameVersion.isEmpty())
        return false;
    const QDir dir(gameDir);
    if (!dir.exists())
        return false;

    // 原版布局：<游戏目录>/versions/<版本>/<版本>.jar
    const QString versionDir = dir.absoluteFilePath(QStringLiteral("versions/") + gameVersion);
    const QFileInfo jar(versionDir + QLatin1Char('/') + gameVersion + QStringLiteral(".jar"));
    if (!jar.exists() || jar.size() <= 0)
        return false;

    // prepare 还要读资源索引：缺少 assets/indexes 时当作没准备好，
    // 免得后面对着一堆缺文件准备失败
    const QDir indexes(dir.absoluteFilePath(QStringLiteral("assets/indexes")));
    if (!indexes.exists())
        return false;
    return !indexes.entryList(QDir::Files).isEmpty();
}

QString HorizonInstallFlow::stepTitle(int step)
{
    switch (static_cast<Step>(step)) {
    case Step::Runtime:   return tr("安装运行时");
    case Step::Build:     return tr("游戏版本");
    case Step::Minecraft: return tr("26.3 资源");
    case Step::Prepare:   return tr("准备资源");
    case Step::Instance:  return tr("创建实例");
    case Step::Done:      return tr("完成");
    case Step::Idle:
        break;
    }
    return tr("等待中");
}

HorizonInstallFlow::HorizonInstallFlow(QObject *parent)
    : QObject(parent)
{
    m_runtime = HorizonRuntimeService::instance();
    m_catalog = HorizonCatalog::instance();
    m_installer = HorizonGameInstaller::instance();
    m_instances = HorizonInstanceManager::instance();
    m_session = HorizonSession::instance();
    m_downloader = VersionDownloader::instance();

    // ── ① 运行时 ──
    connect(m_runtime, &HorizonRuntimeService::installProgress, this,
            [this](const QString &stage, int percent) {
                if (!m_running || m_step != Step::Runtime)
                    return;
                report(bandPercent(kRuntimeBandStart, kRuntimeBandEnd, percent),
                       stepTitle(static_cast<int>(Step::Runtime)), stage);
            });
    connect(m_runtime, &HorizonRuntimeService::installFinished, this,
            [this](bool ok, const QString &message) {
                if (!m_running || m_step != Step::Runtime)
                    return;
                if (!ok) {
                    fail(tr("运行时安装失败：%1").arg(message));
                    return;
                }
                log(message);
                m_runtime->refresh();
                m_completedSteps = 1;
                beginBuild();
            });

    // ── ② 游戏版本 ──
    connect(m_catalog, &HorizonCatalog::fetchedChanged, this, [this]() {
        if (!m_running || !m_waitingCatalog)
            return;
        m_waitingCatalog = false;
        beginBuild();
    });
    connect(m_catalog, &HorizonCatalog::fetchFailed, this, [this](const QString &message) {
        if (!m_running || !m_waitingCatalog)
            return;
        m_waitingCatalog = false;
        fail(tr("读取官方版本清单失败：%1").arg(message));
    });
    connect(m_installer, &HorizonGameInstaller::progress, this,
            [this](const QString &stage, int percent) {
                if (!m_running || m_step != Step::Build)
                    return;
                report(bandPercent(kBuildBandStart, kBuildBandEnd, percent),
                       stepTitle(static_cast<int>(Step::Build)), stage);
            });
    connect(m_installer, &HorizonGameInstaller::installFinished, this,
            [this](const QString &tag, bool ok, const QString &message) {
                if (!m_running || m_step != Step::Build)
                    return;
                if (!ok) {
                    fail(tr("游戏版本安装失败：%1").arg(message));
                    return;
                }
                log(tr("已装好游戏版本 %1").arg(tag));
                m_completedSteps = 2;
                beginMinecraft();
            });

    // ── ③ 26.3 资源 ──
    connect(m_downloader, &VersionDownloader::downloadProgressUpdated, this,
            [this](qint64 received, qint64 total) {
                if (!m_running || m_step != Step::Minecraft)
                    return;
                int inner = total > 0 ? static_cast<int>(received * 100 / total) : -1;
                report(bandPercent(kMinecraftBandStart, kMinecraftBandEnd, inner),
                       stepTitle(static_cast<int>(Step::Minecraft)),
                       tr("正在下载 26.3 游戏文件：%1 / %2")
                           .arg(HorizonPaths::humanSize(received),
                                total > 0 ? HorizonPaths::humanSize(total) : tr("未知")));
            });
    connect(m_downloader, &VersionDownloader::statusChanged, this,
            [this](const QString &status) {
                if (!m_running || m_step != Step::Minecraft)
                    return;
                report(m_percent, stepTitle(static_cast<int>(Step::Minecraft)), status);
            });
    connect(m_downloader, &VersionDownloader::downloadCompleted, this,
            [this](const QString &versionId, const QString &) {
                if (!m_running || m_step != Step::Minecraft)
                    return;
                // 下载器可能把 assets / libraries 落在版本目录里，prepare 认的是根目录
                liftGameFilesToRoot(m_minecraftDir, m_options.minecraftVersion);
                log(tr("26.3 游戏文件已就绪（%1）").arg(versionId));
                m_completedSteps = 3;
                beginPrepare();
            });
    connect(m_downloader, &VersionDownloader::downloadFailed, this,
            [this](const QString &error) {
                if (!m_running || m_step != Step::Minecraft)
                    return;
                fail(tr("26.3 游戏文件下载失败：%1").arg(error));
            });

    // ── ④ 准备资源 ──
    connect(m_session, &HorizonSession::prepareLog, this, [this](const QString &line) {
        if (!m_running || m_step != Step::Prepare)
            return;
        log(line);
        // 官方 CLI 的输出挺有信息量：拿最后一行当细节文案
        const QString trimmed = line.trimmed();
        if (!trimmed.isEmpty())
            report(m_percent, stepTitle(static_cast<int>(Step::Prepare)), trimmed);
    });
    connect(m_session, &HorizonSession::prepareFinished, this,
            [this](bool ok, const QString &message) {
                if (!m_running || m_step != Step::Prepare)
                    return;
                if (!ok) {
                    fail(tr("准备 26.3 资源失败：%1").arg(message));
                    return;
                }
                log(message);
                m_completedSteps = 4;
                finishWithInstance();
            });
}

void HorizonInstallFlow::start(const Options &options)
{
    if (m_running) {
        emit finished(false, tr("已经有一次安装正在进行，等它结束再试。"), QString());
        return;
    }
    if (!HorizonPaths::isSupportedPlatform() || !HorizonPaths::hasPlatformBuild()) {
        emit finished(false,
                      tr("当前系统没有可用的 Rust 版构建（官方只提供 Windows x64、macOS 与 Linux x86_64）。"),
                      QString());
        return;
    }

    m_options = options;
    if (m_options.minecraftVersion.trimmed().isEmpty())
        m_options.minecraftVersion = HorizonPaths::gameVersion();
    if (m_options.minecraftVersion.trimmed().isEmpty())
        m_options.minecraftVersion = QStringLiteral("26.3");

    m_running = true;
    m_cancelled = false;
    m_waitingCatalog = false;
    m_runtimeProbeTries = 0;
    m_completedSteps = 0;
    m_percent = 0;
    m_stageText.clear();
    m_detailText.clear();
    m_minecraftDir = options.minecraftDir;
    HorizonPaths::ensureBaseDirs();

    beginRuntime();
}

void HorizonInstallFlow::beginRuntime()
{
    enterStep(Step::Runtime);

    // 状态还没探过：先让运行时服务跑一次 --version（异步），
    // 否则会把已经装好的运行时当成没装、白白重下一遍
    if (m_runtime->state() == HorizonRuntimeService::State::Unknown
        && m_runtimeProbeTries < 25) {
        if (m_runtimeProbeTries == 0) {
            m_runtime->refresh();
            log(tr("正在检查运行时…"));
        }
        ++m_runtimeProbeTries;
        report(kRuntimeBandStart, stepTitle(static_cast<int>(Step::Runtime)),
               tr("正在检查已安装的运行时"));
        QTimer::singleShot(300, this, [this]() {
            if (m_running && m_step == Step::Runtime)
                beginRuntime();
        });
        return;
    }

    if (m_runtime->isReady()) {
        log(tr("运行时已就绪（%1），跳过下载。")
                .arg(m_runtime->launcherVersion().isEmpty() ? tr("官方启动器")
                                                            : m_runtime->launcherVersion()));
        m_completedSteps = 1;
        report(kRuntimeBandEnd, stepTitle(static_cast<int>(Step::Runtime)), tr("运行时已就绪"));
        beginBuild();
        return;
    }

    report(kRuntimeBandStart, stepTitle(static_cast<int>(Step::Runtime)),
           tr("正在查询并下载官方运行时"));
    m_runtime->installLatest();
}

void HorizonInstallFlow::beginBuild()
{
    enterStep(Step::Build);

    QString tag = m_options.tag.trimmed();
    if (tag.isEmpty() && m_catalog->isFetched()) {
        const HorizonCatalogRelease newest = m_catalog->newest();
        tag = newest.tag;
    }
    if (tag.isEmpty()) {
        // 还没拿到目录：等 fetch 回来再继续（fetchedChanged 里会回来）
        if (m_catalog->isFetched()) {
            fail(tr("版本清单里没有可安装的版本。"));
            return;
        }
        m_waitingCatalog = true;
        report(kBuildBandStart, stepTitle(static_cast<int>(Step::Build)),
               tr("正在读取官方版本清单"));
        log(tr("正在读取官方版本清单…"));
        m_catalog->fetch(true);
        return;
    }
    m_options.tag = tag;

    if (HorizonPaths::isTagInstalled(tag)) {
        log(tr("游戏版本 %1 已安装，跳过下载。").arg(tag));
        m_completedSteps = 2;
        report(kBuildBandEnd, stepTitle(static_cast<int>(Step::Build)), tr("游戏版本已就绪"));
        beginMinecraft();
        return;
    }

    if (!m_catalog->isFetched()) {
        m_waitingCatalog = true;
        report(kBuildBandStart, stepTitle(static_cast<int>(Step::Build)),
               tr("正在读取官方版本清单"));
        m_catalog->fetch(true);
        return;
    }
    if (m_catalog->releaseByTag(tag).isEmpty()) {
        fail(tr("版本清单里没有 %1，刷新后再试。").arg(tag));
        return;
    }

    report(kBuildBandStart, stepTitle(static_cast<int>(Step::Build)), tr("开始下载 %1").arg(tag));
    log(tr("开始下载游戏版本 %1").arg(tag));
    m_installer->install(tag);
}

void HorizonInstallFlow::beginMinecraft()
{
    enterStep(Step::Minecraft);

    const QString gameVersion = m_options.minecraftVersion;

    // 方块盒子自己那份先修一遍布局：上一版把 assets / libraries 落在版本目录里，
    // 这里挪回根目录，就不用为一个 1 GB 的文件重复下一遍
    liftGameFilesToRoot(managedMinecraftDir(), gameVersion);

    // ① 用户自己那份 26.3（在设置里选过 / 实例里记着的）
    if (hasGameFiles(m_minecraftDir, gameVersion)) {
        log(tr("使用已有的 26.3 游戏目录：%1").arg(QDir::toNativeSeparators(m_minecraftDir)));
        m_completedSteps = 3;
        report(kMinecraftBandEnd, stepTitle(static_cast<int>(Step::Minecraft)),
               tr("26.3 游戏文件已就绪"));
        beginPrepare();
        return;
    }

    // ② 本机已经装好的 26.3：用户平时就玩 Java 版，通常已经有一份，
    //    认出来就不用为「26.3 资源」再下一遍近 1 GB 的文件
    QStringList existing;
    existing << Platform::getMinecraftDirectory();
    const QString appData = qEnvironmentVariable("APPDATA");
    if (!appData.isEmpty())
        existing << appData + QStringLiteral("/.minecraft");
    for (const QString &candidate : existing) {
        if (candidate.isEmpty() || candidate == m_minecraftDir)
            continue;
        if (!hasGameFiles(candidate, gameVersion))
            continue;
        m_minecraftDir = candidate;
        log(tr("使用本机已装好的 26.3：%1").arg(QDir::toNativeSeparators(candidate)));
        m_completedSteps = 3;
        report(kMinecraftBandEnd, stepTitle(static_cast<int>(Step::Minecraft)),
               tr("26.3 游戏文件已就绪"));
        beginPrepare();
        return;
    }

    // ③ 方块盒子之前自己下好的那份
    const QString managed = managedMinecraftDir();
    if (hasGameFiles(managed, gameVersion)) {
        m_minecraftDir = managed;
        log(tr("使用方块盒子下载好的 26.3 游戏文件：%1")
                .arg(QDir::toNativeSeparators(managed)));
        m_completedSteps = 3;
        report(kMinecraftBandEnd, stepTitle(static_cast<int>(Step::Minecraft)),
               tr("26.3 游戏文件已就绪"));
        beginPrepare();
        return;
    }

    // ④ 都没有：从 Mojang 下一份原版 26.3 到自己的数据目录
    m_minecraftDir = managed;
    const QString versionPath = managed + QStringLiteral("/versions/") + gameVersion;
    QDir().mkpath(versionPath);
    log(tr("还没有 26.3 的游戏文件，先从 Mojang 下载一份…"));
    report(kMinecraftBandStart, stepTitle(static_cast<int>(Step::Minecraft)),
           tr("开始下载 26.3 游戏文件"));
    // attachTask=false：这次安装由调用方（安装新实例）统一挂在一条任务上
    m_downloader->downloadVanillaTo(gameVersion, versionPath,
                                    tr("Rust 版 %1").arg(gameVersion), QStringList(), false);
}

void HorizonInstallFlow::beginPrepare()
{
    enterStep(Step::Prepare);

    const QString tag = m_options.tag;
    if (m_minecraftDir.isEmpty() || !QFileInfo(m_minecraftDir).isDir()) {
        fail(tr("找不到 26.3 的游戏目录，没法准备资源。"));
        return;
    }

    if (HorizonPaths::isTagPrepared(tag) && HorizonPaths::hasTagSounds(tag)) {
        log(tr("资源已经准备好，跳过准备。"));
        m_completedSteps = 4;
        report(kPrepareBandEnd, stepTitle(static_cast<int>(Step::Prepare)), tr("资源已就绪"));
        finishWithInstance();
        return;
    }

    report(kPrepareBandStart, stepTitle(static_cast<int>(Step::Prepare)),
           tr("正在用 26.3 生成资源（第一次会比较久）"));
    log(tr("开始准备 %1 的资源…").arg(tag));
    m_session->startPrepare(tag, m_minecraftDir);
}

void HorizonInstallFlow::finishWithInstance()
{
    enterStep(Step::Instance);

    QString name = m_options.instanceName.trimmed();
    if (name.isEmpty())
        name = tr("Rust 版实例 %1").arg(m_instances->instances().size() + 1);

    const HorizonInstance instance = m_instances->createInstance(name, m_options.tag);
    if (instance.id.isEmpty()) {
        fail(tr("创建实例失败：写不进实例目录，检查磁盘空间与目录权限。"));
        return;
    }
    m_instances->setInstanceMinecraftDir(instance.id, m_minecraftDir);
    m_instances->setActiveInstanceId(instance.id);

    enterStep(Step::Done);
    m_completedSteps = 5;
    report(100, stepTitle(static_cast<int>(Step::Done)),
           tr("实例「%1」已创建").arg(name));

    m_running = false;
    m_step = Step::Done;
    const QString message = tr("已装好 Rust 版 %1，实例「%2」可以启动了。")
                                .arg(m_options.tag, name);
    log(message);
    emit finished(true, message, instance.id);
}

void HorizonInstallFlow::cancel()
{
    if (!m_running)
        return;

    const Step step = m_step;
    m_running = false;
    m_cancelled = true;
    m_waitingCatalog = false;
    m_step = Step::Idle;

    switch (step) {
    case Step::Runtime:
        m_runtime->abortInstall();
        break;
    case Step::Build:
        m_installer->abort();
        break;
    case Step::Minecraft:
        m_downloader->cancelDownload();
        break;
    case Step::Prepare:
        m_session->abortPrepare();
        break;
    default:
        break;
    }

    log(tr("已取消安装。"));
    emit finished(false, tr("已取消安装。"), QString());
}

/** 把 from 目录里的内容合并进 to（同盘直接改名，跨盘退回复制后删除） */
static void mergeInto(const QString &from, const QString &to)
{
    const QDir src(from);
    QDir().mkpath(to);
    const QFileInfoList entries =
        src.entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden);
    for (const QFileInfo &entry : entries) {
        const QString target = to + QLatin1Char('/') + entry.fileName();
        if (entry.isDir()) {
            mergeInto(entry.absoluteFilePath(), target);
            continue;
        }
        if (QFileInfo::exists(target)) {
            QFile::remove(entry.absoluteFilePath());
            continue;
        }
        if (QDir().rename(entry.absoluteFilePath(), target))
            continue;
        if (QFile::copy(entry.absoluteFilePath(), target))
            QFile::remove(entry.absoluteFilePath());
    }
    QDir().rmdir(QDir::cleanPath(from));
}

void HorizonInstallFlow::liftGameFilesToRoot(const QString &gameRoot, const QString &gameVersion)
{
    if (gameRoot.isEmpty() || gameVersion.isEmpty())
        return;

    const QString versionDir = gameRoot + QStringLiteral("/versions/") + gameVersion;
    for (const QString &name : {QStringLiteral("assets"), QStringLiteral("libraries")}) {
        const QString inner = versionDir + QLatin1Char('/') + name;
        if (!QFileInfo(inner).isDir())
            continue;

        const QString outer = gameRoot + QLatin1Char('/') + name;
        if (!QFileInfo::exists(outer)) {
            // 同盘改名，瞬间完成，不复制几个 G
            if (QDir().rename(inner, outer))
                continue;
        }
        mergeInto(inner, outer);
    }
}

void HorizonInstallFlow::fail(const QString &message)
{
    m_running = false;
    m_cancelled = false;
    m_waitingCatalog = false;
    m_step = Step::Idle;
    log(message);
    emit finished(false, message, QString());
}

void HorizonInstallFlow::report(int percent, const QString &stage, const QString &detail)
{
    m_percent = qBound(0, percent, 100);
    if (!stage.isEmpty())
        m_stageText = stage;
    if (!detail.isEmpty())
        m_detailText = detail;
    emit progressChanged(m_percent, m_stageText, m_detailText);
}

void HorizonInstallFlow::enterStep(Step step)
{
    m_step = step;
    m_stageText = stepTitle(static_cast<int>(step));
    emit stepChanged(static_cast<int>(step));
}

void HorizonInstallFlow::log(const QString &line)
{
    if (line.isEmpty())
        return;
    emit logLine(line);
}
