/**
 * @file   ModpackImporter.h
 * @brief  整合包导入器类声明 — MultiMC 模式：导入流程是一个 Task，
 *         进度/状态经 Task 信号对外展示，可随时取消
 * @author BlockBox Team
 * @date   2026-06-10
 */

#pragma once

#include "ModpackInfo.h"
#include "../net/Task.h"
#include "../net/NetJob.h"
#include <QObject>
#include <QString>

#include <atomic>

class QNetworkAccessManager;
class QNetworkReply;

namespace modpack {

class ModpackImporter : public Task
{
  Q_OBJECT

public:
  explicit ModpackImporter(QObject* parent = nullptr);
  ~ModpackImporter();

  void setModpackInfo(const ModpackInfo& info) { m_info = info; }
  void setZipFilePath(const QString& path) { m_zipPath = path; }
  void setInstanceName(const QString& name) { m_instanceName = name; }
  void setInstancePath(const QString& path) { m_instancePath = path; }
  /// 安装完成后实例真正落到的目录（带加载器时是加载器版本目录，可能不是预设值）
  QString installedInstancePath() const { return m_instancePath; }

  /**
   * 任务栏里那条「安装整合包」任务的 id（在线安装时由主窗口建好再交进来）。
   * 有它时整段流程只更新这一条任务：版本下载不再自己建任务，
   * 任务栏里不会出现同一次安装的第二条记录。
   */
  void setDownloadTaskId(const QString& taskId) { m_downloadTaskId = taskId; }
  /// 这条任务里安装阶段的起始百分比（前面已经用掉「下载整合包」的那一段）
  void setTaskProgressBase(int percent) { m_taskProgressBase = qBound(0, percent, 100); }

  signals:
  void installProgressChanged(int progress, const QString& message);
  void installFinished(bool success, const QString& instancePath);
  void stageChanged(const QString& stage);

  /// 取消（Task::abort 本来就是公开槽，这里不能收窄成 protected，
  /// 否则任务栏的取消回调调不到）
public slots:
  bool abort() override;

public:
  bool canAbort() const override;

protected:
  void executeTask() override;

private:
  void installVersion();
  void installLoader();
  void installMods();
  /// 模组下载主体：带直接地址的进 NetJob 并发下载，其余进串行队列
  void startModDownloads();
  void downloadNextMod();
  void extractOverrides();
  void createInstance();
  void failInstall(const QString& error);

  /**
   * CurseForge 清单里每个条目只有项目/文件 ID，没有下载地址和文件名：
   * 先按 ID 批量向 CurseForge（或 MCIM 镜像）换取真实地址，
   * 全部换完再进 startModDownloads，避免几百个模组只能一个个合成地址。
   */
  void sendNextCurseForgeBatch();
  /// 解析阶段收尾：无论成功失败都继续往下走（失败时退回旧的串行下载路径）
  void finishCurseForgeResolve();

  /** CurseForge OpenAPI 基址（跟随 use_mcim 设置，镜像端免 API Key） */
  QString curseForgeApiBase() const;
  /** 请求用 API Key（镜像端返回空） */
  QString curseForgeApiKey() const;

  /// Task 进度/状态对外展示（安装页对话框直接绑定）
  void emitStage(const QString& stage);
  void emitProgress(int percent, const QString& message);
  /// 把安装进度换算到整条任务上（含前面已经走过的下载部分）
  void reportTaskProgress(int percent, const QString& message);
  /// 模组下载计数刷新（NetJob 并发回调与串行路径共用）
  void reportModProgress();
  /// 加载器装完后定位其版本目录（新装出的目录优先，其次按 JSON id 匹配已存在目录）
  QString resolveLoaderVersionDir() const;

  QString getCurseForgeDownloadUrl(const QString& projectId, const QString& fileId) const;

  /// Modrinth 包文件候选地址（MultiMC mrpack 语义：downloads 列表顺序 + 镜像展开）
  QStringList buildModCandidates(const ModInfo& mod) const;
  /// 从清单 path / 下载地址推导安全的 jar 文件名
  QString modFileName(const ModInfo& mod, const QStringList& candidates) const;

  /// MultiMC net 层：整合包全部模组文件放进一个 NetJob，并发下载 + 校验
  NetJob::Ptr m_modJob;

  /// CurseForge 清单（只有项目/文件 ID）保留旧下载路径：
  /// 其文件名需要从响应 Content-Disposition 取，引擎路径拿不到
  QNetworkAccessManager* m_networkManager;
  QNetworkReply* m_currentModReply;

  /// 无直接下载地址、走串行下载的 mod 下标队列
  QList<int> m_serialModIndices;
  int m_serialPos = 0;

  /// CurseForge 文件地址解析：待解析的 mod 下标与批内游标
  QList<int> m_cfResolvePending;
  int m_cfResolvePos = 0;
  /// 镜像接口异常后强行走官方接口重试一次
  bool m_cfForceOfficial = false;
  QNetworkReply* m_cfResolveReply = nullptr;

  ModpackInfo m_info;
  QString m_zipPath;
  QString m_instanceName;
  QString m_instancePath;
  /// 任务栏里那条「安装整合包」任务（空 = 没人要，进度只走 Task 信号）
  QString m_downloadTaskId;
  /// 该任务里安装阶段从百分之几开始（下载整合包已经用掉前面一段）
  int m_taskProgressBase = 0;
  /// 游戏根目录（<root>/versions 是实例列表唯一扫描处）
  QString m_gameRoot;
  /// 加载器安装前 versions/ 目录快照，用于定位本次新装出的加载器版本目录
  QStringList m_versionsBefore;
  /// 本包加载器是否受支持且已给版本号（否则按原版安装）
  bool m_useLoader = false;
  /// 当前正在安装的加载器类型（forge/fabric/neoforge），空表示不在加载器阶段
  QString m_activeLoaderType;

  int m_totalMods;
  int m_modsDownloaded;
  int m_modsFailed;

  /// 用户通过进度对话框请求取消
  // 解压覆盖文件时由工作线程轮询，必须是原子的
  std::atomic<bool> m_abortRequested{false};
};

} // namespace modpack
