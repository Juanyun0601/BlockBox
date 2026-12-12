/**
 * @file   main.cpp
 * @brief  Rust 版「安装新实例」全流程探针（真实网络、真实下载、无界面）
 * @author BlockBox Team
 * @date   2026-12-11
 *
 * 复现界面上「安装」按钮做的事：建一条任务 → 跑
 * HorizonInstallFlow（运行时 → nightly → 26.3 资源 → 生成资源 → 建实例），
 * 每一步都对着磁盘核对结果。
 *
 * 数据全部落在本探针自己的目录里（<探针目录>/BlockBox/horizon），
 * 不会碰用户正在用的那份数据。
 *
 * 用法：
 *   rust_install_flow_probe.exe            跑一遍完整安装
 *   rust_install_flow_probe.exe --cycles 2 连跑两遍（验证第二步会跳过已装好的东西）
 *   rust_install_flow_probe.exe --cancel   下载运行时途中取消，验证取消路径
 */

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFileInfo>
#include <QTextStream>
#include <QTimer>

#include "platform.h"
#include "utils/DownloadTaskManager.h"
#include "utils/horizon/HorizonCatalog.h"
#include "utils/horizon/HorizonGameInstaller.h"
#include "utils/horizon/HorizonInstallFlow.h"
#include "utils/horizon/HorizonInstanceManager.h"
#include "utils/horizon/HorizonPaths.h"
#include "utils/horizon/HorizonRuntimeService.h"

namespace {

QTextStream g_out(stdout);
int g_failures = 0;

void logLine(const QString &tag, const QString &text)
{
    g_out << QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"))
          << QStringLiteral(" [%1] ").arg(tag, -5)
          << text << Qt::endl;
    g_out.flush();
}

void expect(bool ok, const QString &what)
{
    if (!ok)
        ++g_failures;
    logLine(ok ? QStringLiteral("OK") : QStringLiteral("FAIL"), what);
}

QString human(qint64 bytes)
{
    return HorizonPaths::humanSize(bytes);
}

qint64 dirSize(const QString &path)
{
    qint64 total = 0;
    QDirIterator it(path, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        total += it.fileInfo().size();
    }
    return total;
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("BlockBoxRustInstallProbe"));
    QCoreApplication::setOrganizationName(QStringLiteral("BlockBoxProbe"));

    int cycles = 1;
    bool cancelMode = false;
    const QStringList args = app.arguments();
    for (int i = 1; i < args.size(); ++i) {
        if (args.at(i) == QStringLiteral("--cycles") && i + 1 < args.size())
            cycles = qMax(1, args.at(++i).toInt());
        else if (args.at(i) == QStringLiteral("--cancel"))
            cancelMode = true;
    }

    const QString dataRoot = HorizonPaths::dataRoot();
    logLine(QStringLiteral("PROBE"), QStringLiteral("Rust 版安装新实例全流程探针"));
    logLine(QStringLiteral("PROBE"), QStringLiteral("数据目录：%1").arg(QDir::toNativeSeparators(dataRoot)));
    logLine(QStringLiteral("PROBE"), QStringLiteral("目标：运行时 + nightly + 26.3 资源 + 实例"));

    if (!HorizonPaths::isSupportedPlatform() || !HorizonPaths::hasPlatformBuild()) {
        logLine(QStringLiteral("FAIL"), QStringLiteral("当前平台不在 Horizon 支持范围内，探针无法继续"));
        return 2;
    }

    QElapsedTimer totalTimer;
    totalTimer.start();

    HorizonInstallFlow *flow = HorizonInstallFlow::instance();
    HorizonInstanceManager *instances = HorizonInstanceManager::instance();
    DownloadTaskManager *tasks = DownloadTaskManager::instance();

    int lastPercent = -1;
    QString taskId;
    bool finishedOk = false;
    QString finishedMessage;
    QString finishedInstanceId;

    QObject::connect(flow, &HorizonInstallFlow::logLine, &app, [](const QString &line) {
        logLine(QStringLiteral("FLOW"), line);
    });
    QObject::connect(flow, &HorizonInstallFlow::stepChanged, &app, [](int step) {
        logLine(QStringLiteral("STEP"), HorizonInstallFlow::stepTitle(step));
    });
    QObject::connect(flow, &HorizonInstallFlow::progressChanged, &app,
                     [&](int percent, const QString &stage, const QString &detail) {
                         if (percent == lastPercent)
                             return;
                         lastPercent = percent;
                         logLine(QStringLiteral("PROG"), QStringLiteral("%1% · %2 · %3")
                                                            .arg(percent)
                                                            .arg(stage, detail));
                         if (!taskId.isEmpty()) {
                             tasks->updateTaskProgressPercent(taskId, percent);
                             tasks->updateTaskStep(taskId, detail.isEmpty() ? stage
                                                                            : QStringLiteral("%1 · %2")
                                                                                  .arg(stage, detail));
                         }
                     });
    QObject::connect(flow, &HorizonInstallFlow::finished, &app,
                     [&](bool ok, const QString &message, const QString &instanceId) {
                         finishedOk = ok;
                         finishedMessage = message;
                         finishedInstanceId = instanceId;
                         logLine(QStringLiteral("END"), QStringLiteral("ok=%1 id=%2 · %3")
                                                           .arg(ok ? QStringLiteral("true") : QStringLiteral("false"),
                                                                instanceId, message));
                         if (!taskId.isEmpty()) {
                             tasks->unbindTaskController(taskId);
                             if (ok) {
                                 tasks->updateTaskProgressPercent(taskId, 100);
                                 tasks->updateTaskStatus(taskId, DownloadTaskStatus::Completed, message);
                             } else {
                                 tasks->updateTaskStatus(taskId,
                                                         flow->wasCancelled()
                                                             ? DownloadTaskStatus::Cancelled
                                                             : DownloadTaskStatus::Failed,
                                                         message);
                             }
                         }
                     });

    bool allOk = true;
    QString firstTag;

    for (int cycle = 1; cycle <= cycles; ++cycle) {
        logLine(QStringLiteral("CYCLE"), QStringLiteral("第 %1 / %2 轮").arg(cycle).arg(cycles));

        finishedOk = false;
        finishedMessage.clear();
        lastPercent = -1;

        const QString name = QStringLiteral("探针 Rust 实例 %1").arg(cycle);

        // 与页面上点「安装」等价：先建一条任务，再把流水线跑起来
        taskId = tasks->addTaskWithType(name, HorizonPaths::dataRoot(),
                                        HorizonPaths::gameVersion(), QStringList(),
                                        TaskType::RustInstall);
        tasks->updateTaskStatus(taskId, DownloadTaskStatus::Downloading,
                                QStringLiteral("正在安装"));
        tasks->bindTaskController(taskId, &app, [flow](TaskControlAction action) {
            if (action == TaskControlAction::Cancel) {
                flow->cancel();
                return true;
            }
            return false;
        });
        logLine(QStringLiteral("TASK"), QStringLiteral("任务已创建：%1（%2）")
                                            .arg(taskId, taskTypeDisplayName(TaskType::RustInstall)));

        HorizonInstallFlow::Options options;
        options.instanceName = name;
        options.minecraftVersion = HorizonPaths::gameVersion();
        // 故意不传 tag：让流水线自己去目录里挑最新的 nightly
        options.minecraftDir.clear();

        QEventLoop loop;
        QElapsedTimer cycleTimer;
        cycleTimer.start();
        bool finishedFlag = false;
        // 全部都装好时流水线会同步跑完（一步都不用等）：这时候不能再 exec() 等信号
        QObject::connect(flow, &HorizonInstallFlow::finished, &app,
                         [&finishedFlag](bool, const QString &, const QString &) {
                             finishedFlag = true;
                         });
        QObject::connect(flow, &HorizonInstallFlow::finished, &loop, &QEventLoop::quit);
        flow->start(options);

        if (cancelMode) {
            // 下载运行时开始后 3 秒取消，验证取消路径不会把界面卡住
            QTimer::singleShot(3000, &app, [flow]() {
                logLine(QStringLiteral("CANCEL"), QStringLiteral("模拟用户取消"));
                flow->cancel();
            });
        }

        // 兜底超时：正常网络下一轮不会超过 40 分钟
        QTimer guard;
        guard.setSingleShot(true);
        QObject::connect(&guard, &QTimer::timeout, &loop, &QEventLoop::quit);
        guard.start(40 * 60 * 1000);
        if (!finishedFlag)
            loop.exec();
        guard.stop();

        const qint64 seconds = cycleTimer.elapsed() / 1000;
        logLine(QStringLiteral("CYCLE"), QStringLiteral("第 %1 轮结束：%2 秒，结果 %3")
                                             .arg(cycle)
                                             .arg(seconds)
                                             .arg(finishedOk ? QStringLiteral("成功")
                                                             : QStringLiteral("失败")));

        if (cancelMode) {
            expect(!flow->isRunning(), QStringLiteral("取消后流水线已停下"));
            expect(!finishedOk, QStringLiteral("取消被当成未完成"));
            expect(flow->wasCancelled(), QStringLiteral("流水线记录了「用户取消」"));
            const DownloadTask task = tasks->getTaskCopy(taskId);
            expect(task.status == DownloadTaskStatus::Cancelled,
                   QStringLiteral("任务状态是「已取消」"));
            if (cycle == cycles)
                break;
            // 取消模式只跑一轮
            break;
        }

        expect(finishedOk, QStringLiteral("流水线报告安装成功：%1").arg(finishedMessage));
        if (!finishedOk) {
            allOk = false;
            break;
        }

        // ── 对着磁盘核对每一步的实际结果 ──
        const QString tag = flow->step() == HorizonInstallFlow::Step::Done
                                ? HorizonPaths::installedTags().value(0)
                                : QString();
        if (firstTag.isEmpty())
            firstTag = tag;

        expect(HorizonRuntimeService::instance()->isReady(),
               QStringLiteral("运行时可用：%1").arg(HorizonRuntimeService::instance()->launcherVersion()));
        expect(!tag.isEmpty(), QStringLiteral("装好的版本 tag：%1").arg(tag));
        expect(HorizonPaths::isTagInstalled(tag), QStringLiteral("版本目录带 .installed 标记"));
        expect(HorizonPaths::isTagPrepared(tag), QStringLiteral("资源清单已生成（horizon-resources.json）"));
        expect(HorizonPaths::hasTagSounds(tag), QStringLiteral("音效已准备好（sounds.json）"));

        const HorizonInstance created = instances->instanceById(finishedInstanceId);
        expect(!created.id.isEmpty(), QStringLiteral("实例已创建：%1").arg(created.name));
        expect(created.tag == tag, QStringLiteral("实例绑定的版本是 %1").arg(created.tag));
        expect(QFileInfo(HorizonPaths::instanceDir(created.id)).isDir(),
               QStringLiteral("实例目录已落地：%1")
                   .arg(QDir::toNativeSeparators(HorizonPaths::instanceDir(created.id))));

        const DownloadTask task = tasks->getTaskCopy(taskId);
        expect(task.status == DownloadTaskStatus::Completed, QStringLiteral("任务状态是「已完成」"));
        expect(task.progress >= 100, QStringLiteral("任务进度到 100%"));

        logLine(QStringLiteral("SIZE"),
                QStringLiteral("运行时 %1 · 版本 %2 · 26.3 游戏文件 %3 · 实例 %4")
                    .arg(human(dirSize(HorizonPaths::runtimeRoot())),
                         human(dirSize(HorizonPaths::versionDir(tag))),
                         human(dirSize(HorizonInstallFlow::managedMinecraftDir())),
                         human(dirSize(HorizonPaths::instanceDir(created.id)))));

        if (cycle < cycles) {
            logLine(QStringLiteral("CYCLE"),
                    QStringLiteral("第二轮应当跳过运行时/版本/26.3 的下载，直接准备与建实例"));
        }
    }

    logLine(QStringLiteral("PROBE"),
            QStringLiteral("总耗时 %1 秒").arg(totalTimer.elapsed() / 1000));

    if (g_failures > 0) {
        logLine(QStringLiteral("FAIL"), QStringLiteral("%1 项检查未通过").arg(g_failures));
        return 1;
    }
    logLine(QStringLiteral("DONE"), QStringLiteral("全流程通过，没有发现失败项"));
    return allOk ? 0 : 1;
}
