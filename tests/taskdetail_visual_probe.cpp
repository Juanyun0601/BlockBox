/**
 * @file   taskdetail_visual_probe.cpp
 * @brief  任务详情页视觉探针：渲染「下载整合包」这类任务的实际样子
 *
 * 用真实构建产物链接，把一条在线整合包安装任务灌进 TaskDetailPage，
 * 按浅色 / 深色各截一张，再补一张文件清单很长的截图，用来盯着看
 * 信息层级、阶段步条与文件清单在真实数据下是否还说得过去。
 *
 * 输出：D:/BlockBox/_out/td_*.png
 */
#include <QApplication>
#include <QElapsedTimer>
#include <QSettings>
#include <QScrollArea>
#include <QScrollBar>
#include <QTimer>
#include <QWidget>

#include <cmath>
#include <cstdio>

#include "pages/TaskDetailPage.h"
#include "utils/DownloadTaskManager.h"
#include "utils/ThemeManager.h"

namespace {

int g_fail = 0;

void settle(int ms)
{
    QElapsedTimer t;
    t.start();
    while (t.elapsed() < ms)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
}

void expect(bool ok, const QString &what)
{
    std::fprintf(stderr, "[%s] %s\n", ok ? "PASS" : "FAIL", qUtf8Printable(what));
    if (!ok)
        ++g_fail;
}

bool saveShot(QWidget *w, const QString &path)
{
    const bool ok = w->grab().save(path);
    std::fprintf(stderr, "[%s] save %s\n", ok ? "ok" : "FAIL", qUtf8Printable(path));
    return ok;
}

void clearTasks()
{
    DownloadTaskManager *mgr = DownloadTaskManager::instance();
    const auto all = mgr->getAllTasks();
    for (const DownloadTask &t : all)
        mgr->removeTask(t.taskId);
    settle(120);
}

/// 按 mainwindow.cpp 里 installOnlineModpack 的做法建一条在线整合包任务
QString makeModpackTask(const QString &packName)
{
    DownloadTaskManager *mgr = DownloadTaskManager::instance();
    const QString taskId = mgr->addTaskWithType(packName, QString(), QString(), QStringList(),
                                                TaskType::ModpackInstall);
    mgr->updateTaskStatus(taskId, DownloadTaskStatus::Downloading,
                          QStringLiteral("下载整合包: ") + packName);
    mgr->updateTaskCurrentFile(taskId, QStringLiteral("Fabulously.Optimized-v12.0.1.mrpack"));
    mgr->updateTaskStage(taskId, DownloadStage::ClientJar, 0);
    // 压缩包解析完才知道版本 / 加载器：真实链路里由 mainwindow 补进来
    mgr->updateTaskMeta(taskId, QStringLiteral("1.21.1"),
                        QStringList{QStringLiteral("Fabric 0.16.0")});
    mgr->updateTaskStep(taskId, QStringLiteral("正在安装加载器 Fabric..."));
    return taskId;
}

/// 安装新实例（七阶段的老页面）：确认改动没有把它带坏
QString makeInstanceTask(const QString &instanceName)
{
    DownloadTaskManager *mgr = DownloadTaskManager::instance();
    const QString taskId = mgr->addTaskWithType(instanceName, QStringLiteral("D:/BlockBox/versions/") + instanceName,
                                                QStringLiteral("1.21.1"),
                                                QStringList{QStringLiteral("NeoForge 21.1.72")},
                                                TaskType::InstanceInstall);
    mgr->updateTaskStatus(taskId, DownloadTaskStatus::Downloading,
                          QStringLiteral("下载依赖库"));
    mgr->updateTaskCurrentFile(taskId, QStringLiteral("libraries/org/lwjgl/lwjgl/3.3.3/lwjgl-3.3.3.jar"));
    mgr->updateTaskStage(taskId, DownloadStage::Libraries, 42);
    mgr->updateTaskStep(taskId, QStringLiteral("下载依赖库"));
    return taskId;
}

void feedFiles(const QString &taskId, int count, int doneCount)
{
    DownloadTaskManager *mgr = DownloadTaskManager::instance();
    static const char *names[] = {
        "sodium-fabric-0.6.5+mc1.21.1.jar",
        "iris-fabric-1.8.8+mc1.21.1.jar",
        "indium-1.0.36+mc1.21.1.jar",
        "lithium-fabric-0.14.3+mc1.21.1.jar",
        "ferrite-core-7.0.1.jar",
        "krypton-0.2.8.jar",
        "entityculling-1.7.3-mc1.21.1.jar",
        "ferritecore-7.0.1-fabric.jar",
        "c2me-fabric-0.3.0.jar",
        "modernfix-fabric-5.19.4.jar",
        "noisium-2.3.0.jar",
        "yosbr-0.1.2.jar",
        "reeses-sodium-options-1.8.6.jar",
        "sodium-extra-0.6.0+mc1.21.1.jar",
        "animatica-0.6.1.jar",
        "continuity-3.0.0+1.21.jar",
        "indium-1.0.36.jar",
        "fabric-api-0.115.0+1.21.1.jar",
        "cloth-config-15.0.140-fabric.jar",
        "capes-1.5.3+1.21.jar",
        "puzzle-1.6.2+1.21.jar",
        "emi-1.1.19+1.21.1.jar",
        "roughly-enough-items-1.21.jar",
        "model-gap-fix-5.0.0.jar",
        "lambda-better-block-outlines-1.5.jar",
    };
    const int totalBytes = 4200000;
    for (int i = 0; i < count; ++i)
    {
        const QString name = QString::fromLatin1(names[i % (sizeof(names) / sizeof(names[0]))]);
        if (i < doneCount)
            mgr->updateTaskFileProgress(taskId, name, totalBytes, totalBytes);
        else if (i == doneCount)
            mgr->updateTaskFileProgress(taskId, name, totalBytes / 2, totalBytes);
        else
            mgr->updateTaskFileProgress(taskId, name, 0, totalBytes);
    }
}

void applyProgress(const QString &taskId, int percent)
{
    DownloadTaskManager *mgr = DownloadTaskManager::instance();
    const qint64 total = 780LL * 1024 * 1024;
    mgr->updateTaskProgressDouble(taskId, percent, total * percent / 100, total,
                                  6LL * 1024 * 1024);
    mgr->updateTaskSpeed(taskId, 6LL * 1024 * 1024);
}

/// 速度曲线要有历史采样才画得出来：补一串起伏的采样
void feedSpeedSamples(const QString &taskId, double baseMbps)
{
    DownloadTaskManager *mgr = DownloadTaskManager::instance();
    for (int i = 0; i < 48; ++i)
    {
        const double wave = 0.55 + 0.45 * std::sin(i * 0.42)
                            + 0.18 * std::sin(i * 1.27 + 0.8);
        const double mbps = baseMbps * qMax(0.05, wave);
        mgr->updateTaskSpeed(taskId, static_cast<qint64>(mbps * 1024 * 1024));
    }
}

struct ShotCase
{
    QString tag;
    ThemeManager::ThemeType theme;
    int percent;
    int files;
    int doneFiles;
    QSize size;
    bool instanceTask = false;
};

void runCase(const ShotCase &c)
{
    ThemeManager::instance()->loadTheme(c.theme);
    settle(260);
    clearTasks();

    const QString taskId = c.instanceTask
                               ? makeInstanceTask(QStringLiteral("机械动力生存 1.21.1"))
                               : makeModpackTask(QStringLiteral("Fabulously Optimized"));
    applyProgress(taskId, c.percent);

    auto *host = new QWidget();
    host->setObjectName(QStringLiteral("tdProbeHost"));
    host->resize(c.size);
    auto *page = new TaskDetailPage(host);
    page->resize(c.size);
    page->setTaskId(taskId);

    // 信号连上之后再灌文件清单与速度采样，否则页面拿不到这些行
    feedFiles(taskId, c.files, c.doneFiles);
    feedSpeedSamples(taskId, 6.4);
    applyProgress(taskId, c.percent);

    host->show();
    settle(700);
    std::fprintf(stderr, "[probe] page size=%dx%d host=%dx%d\n",
                 page->width(), page->height(), host->width(), host->height());

    const QString base = QStringLiteral("D:/BlockBox/_out/td_%1").arg(c.tag);
    expect(saveShot(page, base + QStringLiteral(".png")),
           QStringLiteral("截图 %1").arg(c.tag));

    // 页面滚到底再看一眼：日志 / 操作栏 / 文件清单尾部
    if (QScrollArea *scroll = page->findChild<QScrollArea *>(QStringLiteral("tdScroll")))
    {
        if (scroll->verticalScrollBar())
        {
            scroll->verticalScrollBar()->setValue(scroll->verticalScrollBar()->maximum());
            settle(320);
            expect(saveShot(page, base + QStringLiteral("_bottom.png")),
                   QStringLiteral("截图 %1 底部").arg(c.tag));
        }
    }

    host->hide();
    delete host;
    clearTasks();
    settle(120);
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // 探针不改用户主题设置
    QSettings themeSettings(QStringLiteral("BlockBox"), QStringLiteral("Settings"));
    const QString savedTheme = themeSettings.value(QStringLiteral("theme"),
                                                   QStringLiteral("light")).toString();
    const auto restoreTheme = [&]() {
        if (savedTheme == QLatin1String("dark"))
            ThemeManager::instance()->loadTheme(ThemeManager::DarkTheme);
        else if (savedTheme == QLatin1String("custom"))
            ThemeManager::instance()->loadTheme(ThemeManager::CustomTheme);
        else
            ThemeManager::instance()->loadTheme(ThemeManager::LightTheme);
        settle(200);
    };

    const QList<ShotCase> cases = {
        {QStringLiteral("light"), ThemeManager::LightTheme, 46, 8, 5, QSize(1120, 900)},
        {QStringLiteral("dark"), ThemeManager::DarkTheme, 46, 8, 5, QSize(1120, 900)},
        {QStringLiteral("wide_light"), ThemeManager::LightTheme, 72, 8, 6, QSize(1460, 900)},
        {QStringLiteral("many_light"), ThemeManager::LightTheme, 68, 72, 54, QSize(1120, 900)},
        {QStringLiteral("narrow_light"), ThemeManager::LightTheme, 46, 8, 5, QSize(940, 900)},
        {QStringLiteral("instance_light"), ThemeManager::LightTheme, 52, 30, 18, QSize(1460, 900), true},
    };

    for (const ShotCase &c : cases)
        runCase(c);

    restoreTheme();

    std::fprintf(stderr, "[probe] %s\n", g_fail == 0 ? "ALL PASS" : "FAILURES");
    return g_fail == 0 ? 0 : 1;
}
