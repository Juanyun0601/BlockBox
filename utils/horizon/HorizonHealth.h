/**
 * @file   HorizonHealth.h
 * @brief  Rust 版（Horizon）的启动体检、崩溃解释与本地维护
 * @author BlockBox Team
 * @date   2026-12-06
 *
 * 官方启动器只负责「装 / 准备 / 启动」，失败时给的多是一行英文或直接退出。
 * 这里把方块盒子能自己判断的东西统一收在一处：
 *   - 启动前体检：运行时、版本、资源、账号、目录权限、磁盘空间
 *   - 崩溃解释：按日志/崩溃报告里的常见原因翻成人话
 *   - 本地维护：存档备份/恢复、资源包/数据包/模组快速装入
 */

#ifndef HORIZONHEALTH_H
#define HORIZONHEALTH_H

#include <QString>
#include <QStringList>
#include <QVector>

/** 体检中的一项 */
struct HorizonCheck
{
    QString id;        ///< 稳定标识，界面按它决定按钮
    QString title;     ///< 一行标题，例如「运行时」
    QString detail;    ///< 当前状态说明
    QString fix;       ///< 不通过时建议怎么做（可为空）
    bool ok = false;
    bool blocking = true; ///< 不通过是否阻止启动
};

namespace HorizonHealth {

/** 实例启动前体检（requireAccount=false 用于只看环境） */
QVector<HorizonCheck> preflight(const QString &instanceId, bool requireAccount = true);

/** 所有阻塞项是否都通过 */
bool readyToLaunch(const QVector<HorizonCheck> &checks);

/** 体检结果压成一段可直接粘贴的文本 */
QString checksToText(const QVector<HorizonCheck> &checks);

/** 最新一份崩溃报告的原因（读 Description 行；没有报告返回空） */
QString newestCrashReason(const QString &instanceId);

/** 崩溃报告文件列表（按时间倒序，绝对路径） */
QStringList crashReportFiles(const QString &instanceId);

/** 读取指定崩溃报告（截断到 maxChars） */
QString crashReportText(const QString &instanceId, const QString &filePath,
                        int maxChars = 20000);

/** 读取游戏日志尾部（latest.log，不存在时退回 blockbox-horizon.log） */
QString latestLogTail(const QString &instanceId, int lines = 200);

/** 把一段日志/报错翻译成用户能看懂的原因与下一步 */
QString explainFailure(const QString &text);

/** 一键诊断文本：环境、路径、体检、崩溃原因、日志尾部 */
QString diagnostics(const QString &instanceId);

} // namespace HorizonHealth

namespace HorizonMaintenance {

enum class ContentKind {
    ResourcePack,
    ShaderPack,
    DataPack,
    Mod
};

/** 实例里的世界名（含 level.dat 或 region/ 的目录） */
QStringList worldNames(const QString &instanceId);

/** 某个世界的本地备份（zip 绝对路径，按时间倒序） */
QStringList worldBackups(const QString &instanceId, const QString &worldName);

/**
 * @brief 把世界目录打成 zip
 * @param archivePath 输出实际备份文件路径（可为 nullptr）
 * @param error       输出失败原因（可为 nullptr）
 */
bool backupWorld(const QString &instanceId, const QString &worldName, const QString &note,
                 QString *archivePath, QString *error);

/**
 * @brief 从备份恢复世界
 *
 * 恢复前先把当前世界改名为 <世界>.old_<时间戳>，解压成功后再删掉旧目录；
 * 解压失败会把旧目录改名回来，避免一次失败把存档弄丢。
 */
bool restoreWorld(const QString &instanceId, const QString &worldName,
                  const QString &backupPath, QString *error);

/** 删除一份本地备份 */
bool deleteBackup(const QString &backupPath, QString *error);

/** 已安装资源列表（文件名，不含目录） */
QStringList contentFiles(const QString &instanceId, ContentKind kind);

/**
 * @brief 把用户选中的文件复制进实例对应目录
 * @param destPath 输出实际落地路径（可为 nullptr）
 */
bool installContent(const QString &instanceId, ContentKind kind, const QString &sourceFile,
                    QString *destPath, QString *error);

/** 递归计算实例目录大小（字节） */
qint64 instanceSize(const QString &instanceId);

/** 世界数量 */
int worldCount(const QString &instanceId);

} // namespace HorizonMaintenance

#endif // HORIZONHEALTH_H
