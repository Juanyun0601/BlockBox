/**
 * @file   DownloadTaskManager.h
 * @brief  下载任务管理器类定义
 * @author BlockBox Team
 * @date   2026-05-09
 */

#pragma once

#include <QAtomicInt>
#include <QHash>
#include <QList>
#include <QRecursiveMutex>
#include <QMap>
#include <QMutex>
#include <QObject>
#include <QString>
#include <QStringList>

#include <functional>

enum class DownloadStage {
    ManifestFetch,
    VersionJson,
    ClientJar,
    Libraries,
    Assets,
    LoaderInstall,
    Completed
};

/// 任务类型：决定任务详情页按哪套阶段与文案渲染（安装新实例之外的
/// 任务不再复用实例安装的阶段名）
enum class TaskType
{
    Generic,           ///< 通用下载
    InstanceInstall,   ///< 安装新实例
    LoaderInstall,     ///< 安装加载器（Forge / NeoForge 等）
    ContentDownload,   ///< 实例资源下载（模组 / 资源包 / 光影 / 存档等）
    ModpackInstall,    ///< 在线整合包装成新实例（下载压缩包 → 装本体 / 加载器 →
                       ///< 下载模组 → 解压覆盖），详情页按这条流水线分阶段显示
    JavaDownload,      ///< Java 运行时下载
    LanTransfer,       ///< 局域网传输
    ChatP2P,           ///< 聊天文件直传（好友私聊 P2P）
    AiModel,           ///< AI 模型下载
    SystemTool,        ///< 系统组件下载
    DirectDownload,    ///< 直链下载（更多 > 多线程下载）
    RuntimeDependency, ///< 运行依赖安装
    RustInstall        ///< Rust 版（Horizon）安装新实例：运行时 → 版本 → 26.3 资源 → 实例
};

/// 任务控制动作：任务栏 / 任务列表 / 任务详情页上的「暂停 / 继续 / 取消」
enum class TaskControlAction
{
    Pause,
    Resume,
    Cancel
};

/// 任务拥有者注册的控制回调：返回 true 表示已接手（例如页面里的直链下载器）
using TaskControlHandler = std::function<bool(TaskControlAction)>;

/// 各任务类型在详情页的展示名
QString taskTypeDisplayName(TaskType type);

/// 阶段权重配置（参考 HMCL 做法，各阶段有明确的百分比范围）
struct StageWeight
{
    DownloadStage stage;
    int startPercent;   ///< 阶段起始百分比
    int endPercent;     ///< 阶段结束百分比
    int weight;         ///< 阶段权重（endPercent - startPercent）
};

enum class DownloadTaskStatus {
    Queued,
    Downloading,
    Paused,
    Completed,
    Failed,
    Cancelled
};

struct DownloadTask {
    QString taskId;
    QString instanceName;
    QString instancePath;
    QString mcVersion;
    QStringList loaders;
    TaskType type = TaskType::Generic;
    QString contentLabel; ///< 资源类任务的资源类别（模组 / 资源包 / 光影包 / 数据包 / 存档）
    QString contentName;  ///< 资源类任务的资源名称（卡片标题、详情页标题用）
    int progress;
    double progressDouble;
    DownloadTaskStatus status;
    QString statusMessage;
    QString displayStatus; ///< 卡片显示用短状态（传输中/已完成/失败/已取消）
    qint64 bytesReceived;
    qint64 bytesTotal;
    qint64 downloadSpeed;
    QString currentStep;
    QString currentFile;
    DownloadStage stage;
    int stageProgress;
    int totalStages;
    QStringList fileQueue;
    int retryCount;
    int maxRetries;
    qint64 startTime;
    qint64 estimatedEndTime;

    DownloadTask()
        : progress(0)
        , progressDouble(0.0)
        , status(DownloadTaskStatus::Queued)
        , bytesReceived(0)
        , bytesTotal(0)
        , downloadSpeed(0)
        , stage(DownloadStage::ManifestFetch)
        , stageProgress(0)
        , totalStages(7)
        , retryCount(0)
        , maxRetries(3)
        , startTime(0)
        , estimatedEndTime(0)
    {}

    /// 卡片 / 列表展示用的名字：资源类任务显示资源名，其余显示实例名
    QString displayTitle() const
    {
        if (type == TaskType::ContentDownload && !contentName.isEmpty())
            return contentName;
        return instanceName;
    }
};

class DownloadTaskManager : public QObject
{
    Q_OBJECT

public:
    static DownloadTaskManager* instance();

    QString addTask(const QString &instanceName, const QString &instancePath, const QString &mcVersion, const QStringList &loaders = QStringList());
    /// 创建带类型标签的任务（详情页按类型渲染）
    QString addTaskWithType(const QString &instanceName, const QString &instancePath,
                            const QString &mcVersion, const QStringList &loaders, TaskType type);
    /// 创建资源下载任务（模组 / 资源包 / 光影包 / 数据包 / 存档等）
    ///
    /// 资源下载是独立的一类任务：详情页只有「下载文件 → 完成」两步，标题与卡片
    /// 都按资源名展示，不再沿用安装新实例的版本清单 / 依赖库 / 加载器等阶段。
    /// 创建后直接进入下载中状态，调用方只需接下载进度。
    QString addContentTask(const QString &instanceName, const QString &instancePath,
                           const QString &contentLabel, const QString &contentName,
                           const QString &fileName);
    void updateTaskProgress(const QString &taskId, int progress, qint64 bytesReceived, qint64 bytesTotal);
    void updateTaskProgressDouble(const QString &taskId, double progress, qint64 bytesReceived, qint64 bytesTotal, qint64 speed);
    void updateTaskCurrentFile(const QString &taskId, const QString &fileName);
    void updateTaskDisplayStatus(const QString &taskId, const QString &display);
    void updateTaskStatus(const QString &taskId, DownloadTaskStatus status, const QString &message = QString());
    /// 补齐任务元信息（游戏版本 / 加载器 / 目标实例目录）
    ///
    /// 在线整合包要等压缩包下载回来解析完才知道装的是哪个版本、哪个加载器，
    /// 安装结束时才知道最终实例目录。空值表示这一项还没确定、保持原样。
    void updateTaskMeta(const QString &taskId, const QString &mcVersion = QString(),
                        const QStringList &loaders = QStringList(),
                        const QString &instancePath = QString());
    void updateTaskStep(const QString &taskId, const QString &step);
    void updateTaskSpeed(const QString &taskId, qint64 speed);
    void updateTaskStage(const QString &taskId, DownloadStage stage, int stageProgress = 0);
    void updateTaskFileProgress(const QString &taskId, const QString &fileName, qint64 bytesReceived, qint64 bytesTotal);
    void updateTaskProgressPercent(const QString &taskId, int percent);
    /// 统一阶段进度更新（参考 HMCL 做法）
    void updateTaskStageProgress(const QString &taskId, DownloadStage stage, int internalProgress);

    /// 阶段权重计算
    static StageWeight getStageWeight(DownloadStage stage);
    static int calculateStageProgress(DownloadStage stage, int internalProgress);
    void removeTask(const QString &taskId);
    void cancelTask(const QString &taskId);
    void pauseTask(const QString &taskId);
    void resumeTask(const QString &taskId);

    /// 让任务拥有者接管「暂停 / 继续 / 取消」：同一个任务再次绑定会替换旧的绑定，
    /// owner 销毁时会自动解绑，避免回调打到已经关掉的页面上
    void bindTaskController(const QString &taskId, QObject *owner,
                            const TaskControlHandler &handler);
    void unbindTaskController(const QString &taskId);
    /// 把控制请求交给任务的拥有者；没人接管时回落到内置安装引擎（历史行为）
    bool requestTaskControl(const QString &taskId, TaskControlAction action);

    bool isTaskCancellable(const QString &taskId) const;
    bool isTaskPausable(const QString &taskId) const;
    QList<DownloadTask> getAllTasks() const;
    const DownloadTask* getTask(const QString &taskId) const;
    DownloadTask getTaskCopy(const QString &taskId) const { return m_tasks.value(taskId); }
    int getActiveTaskCount() const;
    int getTotalTaskCount() const;

signals:
    void taskAdded(const QString &taskId);
    void taskProgressUpdated(const QString &taskId, double progress);
    void taskSpeedUpdated(const QString &taskId, qint64 speed);
    void taskStageChanged(const QString &taskId, DownloadStage stage, int stageProgress);
    void taskFileProgressUpdated(const QString &taskId, const QString &fileName, qint64 bytesReceived, qint64 bytesTotal);
    void taskStatusChanged(const QString &taskId, DownloadTaskStatus status);
    void taskRemoved(const QString &taskId);
    void taskCancelled(const QString &taskId);
    void taskPaused(const QString &taskId);
    void taskResumed(const QString &taskId);
    void activeTaskCountChanged(int count);

private:
    DownloadTaskManager();
    ~DownloadTaskManager();

    /// 一次任务控制绑定的内容（owner 只用来判断绑定是否还有效）
    struct TaskControllerBinding
    {
        QObject *owner = nullptr;
        TaskControlHandler handler;
    };

    QString generateTaskId();
    /// 登记一条已经填好的任务并发出 taskAdded / 活跃数变化信号
    QString registerTask(DownloadTask &task);
    void emitActiveTaskCountChanged();

    static DownloadTaskManager *m_instance;
    static QMutex m_instanceMutex;
    /// 递归互斥：update* 系列在持锁状态下发出信号，同线程的页面槽函数
    /// （详情页 updateButtons → isTaskCancellable）会再次上锁，普通
    /// QMutex 会自死锁（多线程互斥语义不变）
    mutable QRecursiveMutex m_tasksMutex;
    QMap<QString, DownloadTask> m_tasks;
    /// 任务 id → 接管「暂停 / 继续 / 取消」的拥有者（只登记自己管下载的任务）
    QHash<QString, TaskControllerBinding> m_controllers;
    QAtomicInt m_nextTaskId;
};
