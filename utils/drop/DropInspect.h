/**
 * @file   DropInspect.h
 * @brief  万能拖的「松手之前先看一眼」：模组元数据、兼容性、服务器列表、配置包、崩溃日志
 * @author BlockBox Team
 * @date   2026-12-06
 *
 * 只读不写：给拖放确认弹窗提供「这个模组装得进去吗」「这个存档里有多少台服务器」
 * 「这个压缩包会往 config/ 放多少文件」「这份日志大概是什么原因崩的」。
 *
 * 判断都尽量保守：解析不出来就当没问题，宁可少提示也不误报。
 */
#ifndef DROPINSPECT_H
#define DROPINSPECT_H

#include <QString>
#include <QStringList>

namespace DropInspect {

/** 从一个模组 jar 里读出的元数据 */
struct ModMeta
{
    bool ok = false;
    QString modId;     ///< 模组 ID（去重、查重名用）
    QString name;      ///< 显示名
    QString version;   ///< 模组版本
    QString loader;    ///< fabric / quilt / forge / neoforge（空 = 看不出）
    QString mcRange;   ///< 声明的 Minecraft 版本范围原文（空 = 没声明）
};

/** 读模组 jar 的元数据；不是模组 jar 时 ok=false */
ModMeta readModMeta(const QString &jarPath);

/**
 * @brief 这个模组和实例的加载器对不上吗
 * @param instanceLoader 实例加载器名（Forge / Fabric / NeoForge / Quilt，空 = 未知）
 * @return 空字符串表示看不出问题，否则是可以直接展示的提示
 */
QString loaderMismatch(const ModMeta &meta, const QString &instanceLoader);

/** 版本范围（1.20.x / [1.20,1.21) / >=1.20 <1.21 / 1.20.1 / *）是否包含该版本 */
bool versionRangeAllows(const QString &range, const QString &version);

/** servers.dat 里的服务器条数（读不出来返回 -1） */
int countServerEntries(const QString &serversDatPath);

/** 配置包压缩包里 config/、defaultconfigs/ 下的文件（相对路径） */
QStringList configEntries(const QString &zipPath);

/** 崩溃日志的离线分析结果 */
struct CrashSummary
{
    bool ok = false;
    QString title;     ///< 命中的规则名，或崩溃报告标题
    QString cause;     ///< 可能原因
    QString solution;  ///< 建议怎么处理
    QStringList evidence; ///< 命中的日志原文
};

/** 对一份崩溃日志 / 游戏日志做离线规则分析 */
CrashSummary summarizeCrashLog(const QString &path);

} // namespace DropInspect

#endif // DROPINSPECT_H
