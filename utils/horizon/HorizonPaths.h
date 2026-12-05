/**
 * @file   HorizonPaths.h
 * @brief  Rust 版（Horizon）的目录约定、平台判定与状态检查
 * @author BlockBox Team
 * @date   2026-12-05
 *
 * Horizon 官方启动器把数据分成两套目录，都可以用环境变量重定向：
 *   HORIZON_LAUNCHER_HOME —— 启动器自己的数据（versions/、设置、账号）
 *   HORIZON_HOME          —— 游戏数据（saves/、logs/、options）
 *
 * 方块盒子把它们都放在自己的数据目录里，卸载即净，也不碰用户在
 * %APPDATA% 下的官方启动器数据：
 *   <数据目录>/horizon/runtime/            启动器 + versions/<tag>/
 *   <数据目录>/horizon/instances/<id>/     每个实例一套游戏数据
 *   <数据目录>/horizon/meta.json           实例注册表
 */

#ifndef HORIZONPATHS_H
#define HORIZONPATHS_H

#include <QDateTime>
#include <QJsonObject>
#include <QProcessEnvironment>
#include <QString>
#include <QStringList>
#include <QVector>

class QProcess;

namespace HorizonPaths {

/** Horizon 对应的原版版本（准备资源时要用它自己的 26.3 文件） */
QString gameVersion();

/** 当前设备能不能跑 Horizon（官方只提供桌面版 x64 构建） */
bool isSupportedPlatform();

/** 官方是否给当前系统提供了构建 */
bool hasPlatformBuild();

/** 下载/安装时认的压缩包名，例如 horizon-launcher-windows-x64.zip */
QString launcherAssetName();

/** 游戏包名，例如 horizon-windows-x64.zip */
QString gameAssetName();

/** <数据目录>/horizon */
QString dataRoot();

/** 启动器数据目录（HORIZON_LAUNCHER_HOME）：<数据目录>/horizon/runtime */
QString runtimeRoot();

/** 已安装版本目录：runtime/versions */
QString versionsRoot();

/** 实例目录根：<数据目录>/horizon/instances */
QString instancesRoot();

/** 实例的游戏数据目录（HORIZON_HOME） */
QString instanceDir(const QString &instanceId);

/** 实例注册表文件 */
QString metaFile();

/** 下载临时目录 */
QString downloadsRoot();

/** 启动器可执行文件（找不到时返回默认位置，不保证存在） */
QString launcherExe();

/** 某个版本 tag 的目录 */
QString versionDir(const QString &tag);

/** 版本是否装好（官方用 versions/<tag>/.installed 作为完成标记） */
bool isTagInstalled(const QString &tag);

/** 版本是否已准备资源 */
bool isTagPrepared(const QString &tag);

/** 版本是否连音效都准备好了（旧版本可能缺，缺了重新准备一次） */
bool hasTagSounds(const QString &tag);

/** 版本对应的原版版本：读版本目录里的 research-lock.json，读不到用 26.3 */
QString gameVersionOfTag(const QString &tag);

/** 版本目录里的 research-lock.json（读不到返回空对象） */
QJsonObject researchLock(const QString &tag);

/** 已安装的版本 tag（按目录名倒序，最近的在前） */
QStringList installedTags();

/** 准备资源后放资源清单的目录 */
QString preparedResourcesDir(const QString &tag);

/** 组装 CLI 进程环境：启动器目录 + 可选的 HORIZON_HOME */
QProcessEnvironment processEnvironment(const QString &gameHome = QString());

/** 建好基础目录（幂等） */
void ensureBaseDirs();

/** 当前平台的文件名后缀：exe 版还是无后缀 */
QString binarySuffix();

/** 平台显示名（用于"当前系统不受支持"这类提示） */
QString platformName();

/** 字节数转人类可读大小 */
QString humanSize(qint64 bytes);

/** 让子进程不弹出控制台黑窗（Windows 专用，其他平台空操作） */
void hideConsoleWindow(QProcess *process);

} // namespace HorizonPaths

#endif // HORIZONPATHS_H
