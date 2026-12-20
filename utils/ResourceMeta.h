/**
 * @file   ResourceMeta.h
 * @brief  在线/本地资源卡片信息标签的文案格式化（加载器、下载量、时间、来源）
 */
#ifndef RESOURCEMETA_H
#define RESOURCEMETA_H

#include <QDateTime>
#include <QString>

struct ModInfo;

namespace ResourceMeta {

/** Fabric / Forge / NeoForge 等加载器的显示名 */
QString prettyLoader(const QString &loader);

/** 加载器 + 版本，如「Fabric 1.14+」；版本有多个时末尾补一个 + */
QString loaderVersionText(const ModInfo &info);

/** 来源显示名（CurseForge / Modrinth / 方块盒子 / Horizon …） */
QString sourceName(const QString &source);
QString sourceName(const ModInfo &info);

/** 下载量：3.05 亿 / 1234.5 万 / 1234 */
QString downloadCount(qint64 count);

/** 相对时间：刚刚 / 12 分钟前 / 23 小时前 / 3 天前 */
QString relativeTime(const QDateTime &dateTime);

} // namespace ResourceMeta

#endif // RESOURCEMETA_H
