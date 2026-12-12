/**
 * @file   HorizonInstallFlow.h
 * @brief  Rust 版（Horizon）「安装新实例」的整条流水线
 * @author BlockBox Team
 * @date   2026-12-11
 *
 * 以前装一台 Rust 实例要在「版本与更新」里手动点三次：装运行时、装游戏版本、
 * 准备 26.3 资源，最后再去实例管理新建一台。这里把这几步串成一条流水线：
 *
 *   ① 运行时（官方启动器）→ ② 游戏版本（镜像目录里的 nightly）→
 *   ③ 26.3 资源（用已有的游戏目录，没有就下载一份原版 26.3）→
 *   ④ 准备资源（horizon-launcher prepare）→ ⑤ 建实例
 *
 * 每一步都先看本地状态：已经完成的直接跳过（重装/续装都不会白下）。
 * 界面只负责显示进度与日志，实际动作全部交给原有的几个服务。
 */

#ifndef HORIZONINSTALLFLOW_H
#define HORIZONINSTALLFLOW_H

#include <QObject>
#include <QString>

class HorizonCatalog;
class HorizonGameInstaller;
class HorizonInstanceManager;
class HorizonRuntimeService;
class HorizonSession;
class VersionDownloader;

class HorizonInstallFlow : public QObject
{
    Q_OBJECT

public:
    /** 流水线的当前步骤（界面按它点步骤条） */
    enum class Step {
        Idle = 0,
        Runtime,   ///< 安装/检查运行时
        Build,     ///< 下载并安装游戏版本
        Minecraft, ///< 准备 26.3 游戏文件（需要时下载）
        Prepare,   ///< 用 26.3 生成 Horizon 资源
        Instance,  ///< 创建实例
        Done
    };
    Q_ENUM(Step)

    /** 一次安装的参数 */
    struct Options
    {
        QString instanceName;        ///< 新实例名称（空则自动起名）
        QString tag;                 ///< 游戏版本 tag（nightly）
        QString minecraftVersion;    ///< 对应的原版版本，默认 26.3
        QString minecraftDir;        ///< 已有的 26.3 游戏目录（可空）
    };

    static HorizonInstallFlow *instance();

    bool isRunning() const { return m_running; }
    Step step() const { return m_step; }
    int progressPercent() const { return m_percent; }
    QString stageText() const { return m_stageText; }
    QString detailText() const { return m_detailText; }
    /** 上一次结束是不是用户主动取消（任务栏据此把任务记成「已取消」） */
    bool wasCancelled() const { return m_cancelled; }
    /** 已经跑完的步骤（含跳过的），界面据此把步骤条点亮 */
    int completedSteps() const { return m_completedSteps; }

    /** 开始一次安装（重复调用会被忽略并给出提示） */
    void start(const Options &options);
    /** 取消：能停的步骤都停掉，已经下好的东西保留 */
    void cancel();

    /** 方块盒子自己那份 26.3 游戏文件放在哪（<数据目录>/horizon/minecraft） */
    static QString managedMinecraftDir();
    /** 指定版本的原版游戏文件是否已经在本机（只看客户端 jar） */
    static bool hasGameFiles(const QString &gameDir, const QString &gameVersion);

    /** 步骤显示名（界面步骤条与日志共用） */
    static QString stepTitle(int step);

signals:
    /** 0-4 依次对应 运行时/游戏版本/26.3 资源/创建实例/完成 */
    void stepChanged(int step);
    /** percent 为整条流水线的总进度，stage 是当前步骤名，detail 是一句话细节 */
    void progressChanged(int percent, const QString &stage, const QString &detail);
    void logLine(const QString &line);
    /** 结束：ok=false 时 message 是失败/取消原因 */
    void finished(bool ok, const QString &message, const QString &instanceId);

private:
    explicit HorizonInstallFlow(QObject *parent = nullptr);

    void beginRuntime();
    void beginBuild();
    void beginMinecraft();
    void beginPrepare();
    void finishWithInstance();

    void fail(const QString &message);
    void report(int percent, const QString &stage, const QString &detail);
    void enterStep(Step step);
    void log(const QString &line);
    /**
     * @brief 把下载器落进版本目录的 assets / libraries 提到游戏根目录
     *
     * 版本隔离开着时（默认），下载器会把 assets、libraries 放进
     * <游戏根>/versions/<版本>/ 里；而 horizon-launcher prepare 认的是
     * <游戏根>/assets、<游戏根>/libraries 这一套，不挪过去它就报缺文件。
     */
    static void liftGameFilesToRoot(const QString &gameRoot, const QString &gameVersion);

    static HorizonInstallFlow *s_instance;

    HorizonRuntimeService *m_runtime = nullptr;
    HorizonCatalog *m_catalog = nullptr;
    HorizonGameInstaller *m_installer = nullptr;
    HorizonInstanceManager *m_instances = nullptr;
    HorizonSession *m_session = nullptr;
    VersionDownloader *m_downloader = nullptr;

    Options m_options;
    Step m_step = Step::Idle;
    bool m_running = false;
    /** 上一次结束是不是被取消（不是失败） */
    bool m_cancelled = false;
    /** 已跑完（含跳过）的步骤数，用于步骤条 */
    int m_completedSteps = 0;
    int m_percent = 0;
    QString m_stageText;
    QString m_detailText;
    /** 等版本清单时置位，清单回来后接着装 */
    bool m_waitingCatalog = false;
    /** 探测运行时的重试次数（refresh 要跑一次 --version，是异步的） */
    int m_runtimeProbeTries = 0;
    /** 实际使用的 26.3 游戏目录 */
    QString m_minecraftDir;
};

#endif // HORIZONINSTALLFLOW_H
