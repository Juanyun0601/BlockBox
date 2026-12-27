#include "SearchSuggestSource.h"

#include <QCoreApplication>
#include <QSet>

#include "utils/SettingsManager.h"
#include "utils/mod/SearchQueryResolver.h"

namespace {

/** 匹配用的归一化：忽略大小写与全角 / 半角差异 */
QString normalized(const QString &text)
{
    return text.normalized(QString::NormalizationForm_KC).toLower().trimmed();
}

bool matches(const QString &candidate, const QString &query)
{
    return !query.isEmpty() && normalized(candidate).contains(query);
}

bool isCjk(const QString &text)
{
    for (const QChar &ch : text) {
        const ushort code = ch.unicode();
        if ((code >= 0x4E00 && code <= 0x9FFF)     // 基本汉字
            || (code >= 0x3400 && code <= 0x4DBF)  // 扩展 A
            || (code >= 0xF900 && code <= 0xFAFF)) // 兼容汉字
            return true;
    }
    return false;
}

/** 联想词右侧小字的统一翻译上下文 */
QString label(const char *text)
{
    return QCoreApplication::translate("SearchSuggest", text);
}

} // namespace

namespace SearchSuggest {

QStringList recentKeywords(const QString &key, int maxCount)
{
    if (key.isEmpty() || maxCount <= 0)
        return QStringList();

    QStringList stored = SettingsManager::instance()->getProperty(key).toStringList();
    stored.removeAll(QString());
    while (stored.size() > maxCount)
        stored.removeLast();
    return stored;
}

QStringList rememberKeyword(const QString &key, const QString &keyword, int maxCount)
{
    const QString trimmed = keyword.trimmed();
    if (key.isEmpty() || trimmed.isEmpty() || trimmed.length() > 60 || maxCount <= 0)
        return recentKeywords(key, maxCount);

    QStringList keywords = recentKeywords(key, maxCount);
    for (int i = keywords.size() - 1; i >= 0; --i) {
        if (keywords.at(i).compare(trimmed, Qt::CaseInsensitive) == 0)
            keywords.removeAt(i);
    }
    keywords.prepend(trimmed);
    while (keywords.size() > maxCount)
        keywords.removeLast();

    SettingsManager::instance()->setProperty(key, keywords);
    return keywords;
}

QVector<SearchSuggestEntry> nameTableEntries(const SearchQueryResolver *resolver,
                                             const QString &text, int limit)
{
    QVector<SearchSuggestEntry> out;
    if (!resolver || limit <= 0 || normalized(text).isEmpty())
        return out;

    // 输入中文就展示中文名（右侧给英文项目名），输入英文反过来
    const bool chineseInput = isCjk(text);
    const QVector<SearchQueryResolver::NameSuggestion> names = resolver->suggestNames(text, limit);
    for (const SearchQueryResolver::NameSuggestion &name : names) {
        SearchSuggestEntry entry;
        if (chineseInput) {
            entry.text = name.chinese;
            entry.display = name.chinese;
            entry.hint = name.english;
        } else {
            entry.text = name.english;
            entry.display = name.english;
            entry.hint = name.chinese;
        }
        out.append(entry);
        if (out.size() >= limit)
            break;
    }
    return out;
}

QVector<SearchSuggestEntry> buildContentEntries(const QString &text,
                                                const QStringList &recent,
                                                const QStringList &loadedTitles,
                                                const SearchQueryResolver *resolver,
                                                int limit)
{
    QVector<SearchSuggestEntry> out;
    const QString query = normalized(text);
    if (query.isEmpty() || limit <= 0)
        return out;

    QSet<QString> seen;
    auto push = [&](const QString &value, const QString &hint) -> bool {
        if (value.trimmed().isEmpty())
            return true;
        const QString key = normalized(value);
        if (key.isEmpty() || seen.contains(key))
            return true;
        seen.insert(key);
        SearchSuggestEntry entry;
        entry.text = value;
        entry.display = value;
        entry.hint = hint;
        out.append(entry);
        return out.size() < limit;
    };

    for (const QString &keyword : recent) {
        if (!matches(keyword, query))
            continue;
        if (!push(keyword, label("最近搜索")))
            return out;
    }

    for (const QString &title : loadedTitles) {
        if (!matches(title, query))
            continue;
        if (!push(title, label("当前列表")))
            return out;
    }

    const QVector<SearchSuggestEntry> names = nameTableEntries(resolver, text, limit);
    for (const SearchSuggestEntry &entry : names) {
        const QString key = normalized(entry.text);
        if (key.isEmpty() || seen.contains(key))
            continue;
        seen.insert(key);
        out.append(entry);
        if (out.size() >= limit)
            break;
    }
    return out;
}

QStringList guessKeywords(const QString &categoryKey)
{
    const QString key = categoryKey.trimmed().toLower();
    if (key == QLatin1String("mod")) {
        return { label("机械动力"), label("钠"), QStringLiteral("JEI"),
                 label("农夫乐事"), label("暮色森林") };
    }
    if (key == QLatin1String("modpack")) {
        return { QStringLiteral("RLCraft"), QStringLiteral("All the Mods 9"),
                 QStringLiteral("Better Minecraft"), QStringLiteral("SkyFactory"),
                 QStringLiteral("Vault Hunters") };
    }
    if (key == QLatin1String("resourcepack")) {
        return { QStringLiteral("Faithful"), QStringLiteral("Fresh Animations"),
                 QStringLiteral("Stay True"), QStringLiteral("Bare Bones"),
                 QStringLiteral("Vanilla Tweaks") };
    }
    if (key == QLatin1String("shader")) {
        return { QStringLiteral("Complementary"), QStringLiteral("BSL"),
                 QStringLiteral("Sildurs"), QStringLiteral("Solas"),
                 QStringLiteral("Photon") };
    }
    if (key == QLatin1String("datapack")) {
        return { QStringLiteral("Vein Mining"), QStringLiteral("Timber"),
                 QStringLiteral("Graves"), QStringLiteral("Terralith"),
                 QStringLiteral("Incendium") };
    }
    if (key == QLatin1String("world")) {
        return { QStringLiteral("Lucky Block"), QStringLiteral("Parkour"),
                 QStringLiteral("Skyblock"), QStringLiteral("Horror"),
                 QStringLiteral("Adventure") };
    }
    if (key == QLatin1String("bedrock")) {
        return { QStringLiteral("Actions & Stuff"), QStringLiteral("Furniture"),
                 QStringLiteral("Cars"), QStringLiteral("Zombies"),
                 QStringLiteral("Lucky Block") };
    }
    if (key == QLatin1String("plugin")) {
        return { QStringLiteral("Essentials"), QStringLiteral("WorldEdit"),
                 QStringLiteral("LuckPerms"), QStringLiteral("Vault"),
                 QStringLiteral("CoreProtect") };
    }
    if (key == QLatin1String("schematic")) {
        return { label("城堡"), label("房子"), label("别墅"),
                 label("现代"), label("中世纪") };
    }
    if (key == QLatin1String("skin")) {
        return { label("原神"), label("二次元"), label("可爱"),
                 label("动漫"), label("圣诞") };
    }
    return { label("机械动力"), QStringLiteral("JEI"), label("光影"),
             label("整合包"), label("地图") };
}

QVector<SearchSuggestEntry> buildIdleContentEntries(const QStringList &recent,
                                                    const QString &categoryKey,
                                                    int limit)
{
    QVector<SearchSuggestEntry> out;
    if (limit <= 0)
        return out;

    const int perGroup = qMax(1, limit / 2);
    QSet<QString> seen;
    auto push = [&](const QString &section, const QString &value) {
        const QString trimmed = value.trimmed();
        const QString key = normalized(trimmed);
        if (key.isEmpty() || seen.contains(key) || out.size() >= limit)
            return false;
        seen.insert(key);
        SearchSuggestEntry entry;
        entry.text = trimmed;
        entry.display = trimmed;
        entry.section = section;
        out.append(entry);
        return true;
    };

    const QString historyTitle = label("历史搜索");
    const QString guessTitle = label("猜你想搜");

    int historyCount = 0;
    for (const QString &keyword : recent) {
        if (historyCount >= perGroup)
            break;
        if (push(historyTitle, keyword))
            ++historyCount;
    }

    int guessCount = 0;
    const QStringList guesses = guessKeywords(categoryKey);
    for (const QString &keyword : guesses) {
        if (guessCount >= perGroup)
            break;
        if (push(guessTitle, keyword))
            ++guessCount;
    }
    return out;
}

} // namespace SearchSuggest
