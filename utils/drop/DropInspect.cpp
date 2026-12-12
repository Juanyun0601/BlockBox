/**
 * @file   DropInspect.cpp
 * @brief  万能拖的装前检查实现
 * @author BlockBox Team
 * @date   2026-12-06
 */
#include "DropInspect.h"

#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QRegularExpression>

#include "utils/ErrorAnalyzer.h"
#include "utils/FileImportRouter.h"
#include "utils/JarUtils.h"
#include "utils/ServersDatIO.h"

namespace DropInspect {
namespace {

QString tr(const char *text)
{
    return QCoreApplication::translate("DropInspect", text);
}

/** 按点分段比较版本号；缺的段按 0 处理，非数字段退化成字符串比较 */
int compareVersions(const QString &lhs, const QString &rhs)
{
    const QStringList a = lhs.split(QLatin1Char('.'));
    const QStringList b = rhs.split(QLatin1Char('.'));
    const int count = qMax(a.size(), b.size());
    for (int i = 0; i < count; ++i) {
        const QString pa = i < a.size() ? a.at(i) : QStringLiteral("0");
        const QString pb = i < b.size() ? b.at(i) : QStringLiteral("0");
        bool okA = false;
        bool okB = false;
        const int na = pa.toInt(&okA);
        const int nb = pb.toInt(&okB);
        if (okA && okB) {
            if (na != nb)
                return na < nb ? -1 : 1;
            continue;
        }
        const int cmp = pa.compare(pb, Qt::CaseInsensitive);
        if (cmp != 0)
            return cmp < 0 ? -1 : 1;
    }
    return 0;
}

/** 1.20.x / 1.* 这种带通配的写法 */
bool wildcardAllows(const QString &pattern, const QString &version)
{
    const QStringList parts = pattern.split(QLatin1Char('.'));
    const QStringList actual = version.split(QLatin1Char('.'));
    for (int i = 0; i < parts.size(); ++i) {
        const QString part = parts.at(i).trimmed();
        if (part == QLatin1String("*") || part.compare(QStringLiteral("x"), Qt::CaseInsensitive) == 0)
            return true;
        if (i >= actual.size())
            return false;
        if (compareVersions(part, actual.at(i)) != 0)
            return false;
    }
    return true;
}

/** 形如 [1.20,1.21) / [1.20.1] / (,1.21] 的区间 */
bool mavenAllows(const QString &range, const QString &version)
{
    const bool lowInclusive = range.startsWith(QLatin1Char('['));
    const bool highInclusive = range.endsWith(QLatin1Char(']'));
    const QString inner = range.mid(1, range.size() - 2).trimmed();
    const QStringList parts = inner.split(QLatin1Char(','));
    const QString low = parts.value(0).trimmed();
    QString high = parts.size() > 1 ? parts.at(1).trimmed() : low;
    if (parts.size() == 1)
        high = low;

    if (!low.isEmpty()) {
        const int cmp = compareVersions(version, low);
        if (cmp < 0 || (cmp == 0 && !lowInclusive))
            return false;
    }
    if (!high.isEmpty()) {
        const int cmp = compareVersions(version, high);
        if (cmp > 0 || (cmp == 0 && !highInclusive))
            return false;
    }
    return true;
}

/** 从一段键值文本里取字符串值：key = "value" */
QString tomlString(const QString &block, const QString &key)
{
    const QRegularExpression re(
        QStringLiteral("(?:^|\\n)\\s*%1\\s*=\\s*\"([^\"]*)\"").arg(QRegularExpression::escape(key)));
    const QRegularExpressionMatch match = re.match(block);
    return match.hasMatch() ? match.captured(1).trimmed() : QString();
}

/** 取「[[表格]]」到下一个表格头之间的内容 */
QString tableBlock(const QString &text, int headerIndex, int headerLength)
{
    const int from = headerIndex + headerLength;
    const int next = text.indexOf(QStringLiteral("\n[["), from);
    return next > from ? text.mid(from, next - from) : text.mid(from);
}

/** mods.toml / neoforge.mods.toml */
void parseModsToml(const QByteArray &data, bool neoforge, ModMeta &meta)
{
    const QString text = QString::fromUtf8(data);
    if (text.trimmed().isEmpty())
        return;

    const int modsIndex = text.indexOf(QStringLiteral("[[mods]]"));
    if (modsIndex < 0)
        return;
    const QString mods = tableBlock(text, modsIndex, QStringLiteral("[[mods]]").size());

    meta.modId = tomlString(mods, QStringLiteral("modId"));
    meta.name = tomlString(mods, QStringLiteral("displayName"));
    meta.version = tomlString(mods, QStringLiteral("version"));

    // 依赖里的 minecraft 版本范围
    int searchFrom = 0;
    while (true) {
        const int depIndex = text.indexOf(QStringLiteral("[[dependencies."), searchFrom);
        if (depIndex < 0)
            break;
        const int headerEnd = text.indexOf(QStringLiteral("]]"), depIndex);
        if (headerEnd < 0)
            break;
        const QString depHeader = text.mid(depIndex, headerEnd - depIndex + 2);
        const QString depBlock = tableBlock(text, depIndex, depHeader.size());
        if (tomlString(depBlock, QStringLiteral("modId")) == QLatin1String("minecraft")) {
            meta.mcRange = tomlString(depBlock, QStringLiteral("versionRange"));
            if (!meta.mcRange.isEmpty())
                break;
        }
        searchFrom = headerEnd + 2;
    }

    const bool looksNeoForge = neoforge
        || text.contains(QStringLiteral("neoforge"), Qt::CaseInsensitive);
    meta.loader = looksNeoForge ? QStringLiteral("neoforge") : QStringLiteral("forge");
    meta.ok = !meta.modId.isEmpty() || !meta.name.isEmpty();
}

/** fabric.mod.json */
void parseFabricJson(const QByteArray &data, ModMeta &meta)
{
    const QJsonObject root = QJsonDocument::fromJson(data).object();
    if (root.isEmpty())
        return;

    meta.modId = root.value(QStringLiteral("id")).toString().trimmed();
    meta.name = root.value(QStringLiteral("name")).toString().trimmed();
    meta.version = root.value(QStringLiteral("version")).toString().trimmed();
    meta.loader = QStringLiteral("fabric");

    const QJsonObject depends = root.value(QStringLiteral("depends")).toObject();
    if (depends.contains(QStringLiteral("quilt_loader"))
        || root.contains(QStringLiteral("quilt_loader")))
        meta.loader = QStringLiteral("quilt");

    const QJsonValue mc = depends.value(QStringLiteral("minecraft"));
    if (mc.isString()) {
        meta.mcRange = mc.toString().trimmed();
    } else if (mc.isArray()) {
        QStringList parts;
        for (const QJsonValue &value : mc.toArray()) {
            if (value.isString() && !value.toString().trimmed().isEmpty())
                parts.append(value.toString().trimmed());
        }
        meta.mcRange = parts.join(QStringLiteral(" || "));
    }

    meta.ok = !meta.modId.isEmpty() || !meta.name.isEmpty();
}

/** 老的 mcmod.info（1.12 及以前） */
void parseMcmodInfo(const QByteArray &data, ModMeta &meta)
{
    const QJsonDocument doc = QJsonDocument::fromJson(data);
    QJsonObject root;
    if (doc.isArray() && !doc.array().isEmpty())
        root = doc.array().at(0).toObject();
    else if (doc.isObject())
        root = doc.object();
    if (root.isEmpty())
        return;

    meta.modId = root.value(QStringLiteral("modid")).toString().trimmed();
    meta.name = root.value(QStringLiteral("name")).toString().trimmed();
    meta.version = root.value(QStringLiteral("version")).toString().trimmed();

    const QJsonValue accepted = root.value(QStringLiteral("acceptedMinecraftVersions"));
    if (accepted.isString())
        meta.mcRange = accepted.toString().trimmed();
    else if (accepted.isArray()) {
        QStringList parts;
        for (const QJsonValue &value : accepted.toArray()) {
            if (value.isString() && !value.toString().trimmed().isEmpty())
                parts.append(value.toString().trimmed());
        }
        meta.mcRange = parts.join(QStringLiteral(" || "));
    }

    meta.loader = QStringLiteral("forge");
    meta.ok = !meta.modId.isEmpty() || !meta.name.isEmpty();
}

} // namespace

ModMeta readModMeta(const QString &jarPath)
{
    ModMeta meta;
    if (jarPath.isEmpty() || !QFileInfo::exists(jarPath))
        return meta;

    QMap<QString, QByteArray> extracted;
    JarUtils::extractMultipleFromJarToMemory(
        jarPath,
        {QStringLiteral("fabric.mod.json"),
         QStringLiteral("META-INF/neoforge.mods.toml"),
         QStringLiteral("META-INF/mods.toml"),
         QStringLiteral("mcmod.info")},
        extracted);

    if (extracted.contains(QStringLiteral("fabric.mod.json")))
        parseFabricJson(extracted.value(QStringLiteral("fabric.mod.json")), meta);
    else if (extracted.contains(QStringLiteral("META-INF/neoforge.mods.toml")))
        parseModsToml(extracted.value(QStringLiteral("META-INF/neoforge.mods.toml")), true, meta);
    else if (extracted.contains(QStringLiteral("META-INF/mods.toml")))
        parseModsToml(extracted.value(QStringLiteral("META-INF/mods.toml")), false, meta);
    else if (extracted.contains(QStringLiteral("mcmod.info")))
        parseMcmodInfo(extracted.value(QStringLiteral("mcmod.info")), meta);

    return meta;
}

QString loaderMismatch(const ModMeta &meta, const QString &instanceLoader)
{
    const QString modLoader = meta.loader.trimmed().toLower();
    const QString inst = instanceLoader.trimmed().toLower();
    if (modLoader.isEmpty() || inst.isEmpty())
        return QString();

    const bool modFabricFamily = modLoader == QLatin1String("fabric")
                                 || modLoader == QLatin1String("quilt");
    const bool instFabricFamily = inst == QLatin1String("fabric") || inst == QLatin1String("quilt");

    if (modFabricFamily) {
        if (instFabricFamily)
            return QString();
        return tr("这是 Fabric 模组，当前实例用的是 %1，装进去不会生效").arg(instanceLoader);
    }

    const bool modForgeFamily = modLoader == QLatin1String("forge")
                                || modLoader == QLatin1String("neoforge");
    if (modForgeFamily) {
        if (!instFabricFamily) {
            if (modLoader == QLatin1String("neoforge") && inst == QLatin1String("forge"))
                return tr("这是 NeoForge 模组，当前实例用的是 Forge，可能无法启动");
            return QString();
        }
        return tr("这是 Forge 模组，当前实例用的是 %1，装进去不会生效").arg(instanceLoader);
    }
    return QString();
}

bool versionRangeAllows(const QString &range, const QString &version)
{
    const QString r = range.trimmed();
    const QString v = version.trimmed();
    if (r.isEmpty() || v.isEmpty())
        return true;
    if (r == QLatin1String("*") || r.compare(QStringLiteral("any"), Qt::CaseInsensitive) == 0)
        return true;

    // Fabric 的 depends 允许数组：1.20.x || 1.21.x
    if (r.contains(QStringLiteral("||"))) {
        const QStringList alternatives = r.split(QStringLiteral("||"));
        for (const QString &alternative : alternatives) {
            if (versionRangeAllows(alternative, v))
                return true;
        }
        return false;
    }

    if (r.startsWith(QLatin1Char('[')) || r.startsWith(QLatin1Char('(')))
        return mavenAllows(r, v);

    // 比较表达式 / 单个版本号
    static const QRegularExpression tokenRe(
        QStringLiteral("(>=|<=|>|<|=)?\\s*([0-9][0-9A-Za-z._+\\-]*)"));
    QRegularExpressionMatchIterator it = tokenRe.globalMatch(r);
    bool anyToken = false;
    bool allPass = true;
    while (it.hasNext()) {
        const QRegularExpressionMatch match = it.next();
        const QString op = match.captured(1);
        const QString token = match.captured(2).trimmed();
        if (token.isEmpty())
            continue;
        anyToken = true;

        if (token.contains(QLatin1Char('*')) || token.contains(QLatin1Char('x'))
            || token.contains(QLatin1Char('X'))) {
            if (!wildcardAllows(token, v)) {
                allPass = false;
                break;
            }
            continue;
        }

        // 1.20.1-1.20.4 这种连字符区间、1.20.1-pre1 这类预发布号：看不懂就跳过，
        // 宁可少提示也不要误报「版本不符」
        if (token.contains(QLatin1Char('-')))
            continue;

        const int cmp = compareVersions(v, token);
        if (op.isEmpty() || op == QLatin1String("=")) {
            if (cmp != 0 && !v.startsWith(token + QLatin1Char('.'))) {
                allPass = false;
                break;
            }
        } else if (op == QLatin1String(">=")) {
            if (cmp < 0) {
                allPass = false;
                break;
            }
        } else if (op == QLatin1String("<=")) {
            if (cmp > 0) {
                allPass = false;
                break;
            }
        } else if (op == QLatin1String(">")) {
            if (cmp <= 0) {
                allPass = false;
                break;
            }
        } else if (op == QLatin1String("<")) {
            if (cmp >= 0) {
                allPass = false;
                break;
            }
        }
    }
    return anyToken ? allPass : true;
}

int countServerEntries(const QString &serversDatPath)
{
    if (serversDatPath.isEmpty() || !QFileInfo::exists(serversDatPath))
        return 0;
    return ServersDatIO::read(serversDatPath).size();
}

QStringList configEntries(const QString &zipPath)
{
    QStringList result;
    const QStringList entries = FileImportRouter::listZipEntries(zipPath);
    for (const QString &entry : entries) {
        if (entry.endsWith(QLatin1Char('/')))
            continue;
        if (entry.startsWith(QStringLiteral("config/"), Qt::CaseInsensitive)
            || entry.startsWith(QStringLiteral("defaultconfigs/"), Qt::CaseInsensitive)) {
            result.append(entry);
        }
    }
    return result;
}

CrashSummary summarizeCrashLog(const QString &path)
{
    CrashSummary summary;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return summary;

    // 崩溃原因基本都在前几百 KB，别整份读进内存
    const QByteArray data = file.read(384 * 1024);
    file.close();
    if (data.isEmpty())
        return summary;

    const QString text = QString::fromUtf8(data);
    if (text.trimmed().isEmpty())
        return summary;

    const ErrorAnalyzer::ErrorInfo info = ErrorAnalyzer::instance()->analyzeLog(text, -1);
    summary.title = !info.ruleName.isEmpty() ? info.ruleName : info.errorMessage;
    summary.cause = info.cause;
    summary.solution = info.solution;
    summary.evidence = info.evidence;

    if (summary.title.isEmpty() && summary.solution.isEmpty()) {
        // 规则库没命中：至少认出这是一份什么日志
        if (text.contains(QStringLiteral("---- Minecraft Crash Report ----")))
            summary.title = tr("Minecraft 崩溃报告");
        else if (text.contains(QStringLiteral("Minecraft")))
            summary.title = tr("游戏日志");
    } else if (summary.title.isEmpty()) {
        summary.title = tr("可能的问题");
    }

    summary.ok = !summary.title.isEmpty();
    return summary;
}

} // namespace DropInspect
