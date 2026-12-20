/**
 * @file   ResourceMeta.cpp
 * @brief  资源卡片信息标签文案格式化实现
 */
#include "ResourceMeta.h"

#include "mod/ModData.h"

#include <QCoreApplication>

namespace {

QString translated(const char *text)
{
    return QCoreApplication::translate("ResourceMeta", text);
}

bool looksLikeLoader(const QString &value)
{
    const QString lower = value.trimmed().toLower();
    return lower.contains(QStringLiteral("neoforge"))
        || lower.contains(QStringLiteral("fabric"))
        || lower.contains(QStringLiteral("quilt"))
        || lower.contains(QStringLiteral("forge"))
        || lower.contains(QStringLiteral("liteloader"));
}

} // namespace

namespace ResourceMeta {

QString prettyLoader(const QString &loader)
{
    QString value = loader.trimmed();
    if (value.isEmpty())
        return QString();

    const QString lower = value.toLower();
    if (lower.contains(QStringLiteral("neoforge")))
        return QStringLiteral("NeoForge");
    if (lower.contains(QStringLiteral("fabric")))
        return QStringLiteral("Fabric");
    if (lower.contains(QStringLiteral("quilt")))
        return QStringLiteral("Quilt");
    if (lower.contains(QStringLiteral("forge")))
        return QStringLiteral("Forge");
    if (lower.contains(QStringLiteral("liteloader")))
        return QStringLiteral("LiteLoader");
    value[0] = value[0].toUpper();
    return value;
}

QString loaderVersionText(const ModInfo &info)
{
    QString loader;
    if (!info.loaders.isEmpty())
        loader = prettyLoader(info.loaders.first());
    if (loader.isEmpty()) {
        // 部分来源不单独给加载器，会把它混在分类里
        for (const QString &category : info.categories) {
            if (looksLikeLoader(category)) {
                loader = prettyLoader(category);
                break;
            }
        }
    }

    QString version = info.gameVersions.isEmpty() ? QString() : info.gameVersions.first().trimmed();
    if (!version.isEmpty() && info.gameVersions.size() > 1)
        version += QLatin1Char('+');

    if (loader.isEmpty())
        return version;
    if (version.isEmpty())
        return loader;
    return loader + QLatin1Char(' ') + version;
}

QString sourceName(const QString &source)
{
    const QString value = source.trimmed();
    const QString lower = value.toLower();
    if (lower == QStringLiteral("curseforge"))
        return QStringLiteral("CurseForge");
    if (lower == QStringLiteral("modrinth"))
        return QStringLiteral("Modrinth");
    if (lower == QStringLiteral("blockbox") || lower == QStringLiteral("forum"))
        return translated("方块盒子");
    if (lower == QStringLiteral("mcmod"))
        return QStringLiteral("MC百科");
    if (lower == QStringLiteral("horizon"))
        return QStringLiteral("Horizon");
    return value;
}

QString sourceName(const ModInfo &info)
{
    if (info.isCrossSourceMerged())
        return translated("双源");
    return sourceName(info.source);
}

QString downloadCount(qint64 count)
{
    if (count <= 0)
        return QString();
    if (count >= 100000000)
        return QString::number(count / 100000000.0, 'f', 2) + QLatin1Char(' ')
             + translated("亿");
    if (count >= 10000)
        return QString::number(count / 10000.0, 'f', 1) + QLatin1Char(' ')
             + translated("万");
    return QString::number(count);
}

QString relativeTime(const QDateTime &dateTime)
{
    if (!dateTime.isValid())
        return QString();

    const qint64 seconds =
        qMax<qint64>(0, dateTime.toLocalTime().secsTo(QDateTime::currentDateTime()));
    if (seconds < 60)
        return translated("刚刚");
    if (seconds < 3600)
        return translated("%1 分钟前").arg(seconds / 60);
    if (seconds < 86400)
        return translated("%1 小时前").arg(seconds / 3600);
    if (seconds < 86400 * 30)
        return translated("%1 天前").arg(seconds / 86400);
    if (seconds < 86400 * 365)
        return translated("%1 个月前").arg(seconds / (86400 * 30));
    return translated("%1 年前").arg(seconds / (86400 * 365));
}

} // namespace ResourceMeta
