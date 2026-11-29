/**
 * @file   SearchMatch.h
 * @brief  顶栏全局搜索的关键词切分与匹配打分
 * @author BlockBox Team
 * @date   2026-11-28
 *
 * 搜索页与本地数据源共用这套规则，保证「同一个关键词，各处判断一致」：
 *
 *  - splitTerms()：把「光影 1.20」「内存,设置」这类输入切成若干关键词，
 *    去重、丢掉「的 / 怎么 / 如何」这类虚词，最多取前几个；
 *  - score()：每个关键词都要在某个字段里命中（少量关键词时全中，关键词多时
 *    允许命中大部分），按「整串相等 > 前缀 > 词首 > 包含」给分，标题权重最高；
 *  - 分数用来在同一分区里把最像的结果排到最前面，而不是靠数据原本的顺序。
 *
 * 纯头文件实现，不依赖 moc，方便被搜索页与数据源（以及独立自测程序）复用。
 */
#ifndef SEARCHMATCH_H
#define SEARCHMATCH_H

#include <QChar>
#include <QString>
#include <QStringList>
#include <QVector>

namespace SearchMatch {

/** 一次搜索最多认的关键词个数：再多就不是「搜」而是「筛」了 */
constexpr int kMaxTerms = 5;

/** 字段权重：标题 > 别名 > 芯片（版本/加载器等信息）> 简介 > 路径 */
constexpr int kWeightTitle = 120;
constexpr int kWeightAlias = 90;
constexpr int kWeightChip = 60;
constexpr int kWeightSummary = 45;
constexpr int kWeightPath = 25;

/**
 * @brief 参与匹配的一段文本 + 它的权重
 *
 * 同一份数据里字段很多（名称 / 英文名 / 文件名 / 简介 / 芯片），
 * 命中标题和命中简介的意义完全不同，用权重把差距拉出来。
 */
struct Field
{
    QString text;
    int weight = kWeightSummary;

    Field() = default;
    Field(const QString &textValue, int weightValue)
        : text(textValue)
        , weight(weightValue)
    {
    }
};

/** 一次匹配的结果 */
struct Result
{
    bool matched = false;   ///< 是否达到「算命中」的门槛
    int score = 0;          ///< 总分（含命中个数的加成），越大越靠前
    int hitTerms = 0;       ///< 实际命中的关键词个数
};

/** 查询里的虚词：只在还有别的内容词时才丢 */
inline QStringList stopWords()
{
    return {QStringLiteral("的"),   QStringLiteral("了"),   QStringLiteral("是"),
            QStringLiteral("和"),   QStringLiteral("在"),   QStringLiteral("就"),
            QStringLiteral("我"),   QStringLiteral("想"),   QStringLiteral("要"),
            QStringLiteral("找"),   QStringLiteral("怎么"), QStringLiteral("如何"),
            QStringLiteral("怎样"), QStringLiteral("什么"), QStringLiteral("哪里"),
            QStringLiteral("吗"),   QStringLiteral("呢"),   QStringLiteral("吧"),
            QStringLiteral("the"),  QStringLiteral("and"),  QStringLiteral("for"),
            QStringLiteral("a"),    QStringLiteral("of")};
}

/**
 * @brief 把用户输入切成关键词
 *
 * 按空白与常见中英文分隔符切；不切「.」「-」「_」，因为版本号（1.20.1）、
 * 文件名（my-mod_v2）里它们是内容的一部分。切完去重（忽略大小写），
 * 有多个词时丢掉虚词，最多保留 kMaxTerms 个。
 */
inline QStringList splitTerms(const QString &query)
{
    QStringList parts;
    QString current;
    const auto flush = [&parts, &current]() {
        const QString word = current.trimmed();
        if (!word.isEmpty())
            parts.append(word);
        current.clear();
    };

    for (const QChar ch : query) {
        const bool separator = ch.isSpace() || ch == QLatin1Char(',') || ch == QChar(u'\u3001')   // 、
                               || ch == QChar(u'\uFF0C')                                          // ，
                               || ch == QLatin1Char(';') || ch == QChar(u'\uFF1B')                // ；
                               || ch == QLatin1Char('|') || ch == QChar(u'\u00B7')                // ·
                               || ch == QChar(u'\u3002') || ch == QChar(u'\uFF01')                // 。！
                               || ch == QLatin1Char('!') || ch == QLatin1Char('?')
                               || ch == QChar(u'\uFF1F') || ch == QLatin1Char('"')
                               || ch == QChar(u'\u201C') || ch == QChar(u'\u201D');
        if (separator)
            flush();
        else
            current.append(ch);
    }
    flush();

    // 去重：同一个词打两遍只会把分数算重
    QStringList uniq;
    for (const QString &word : parts) {
        bool seen = false;
        for (const QString &kept : uniq) {
            if (kept.compare(word, Qt::CaseInsensitive) == 0) {
                seen = true;
                break;
            }
        }
        if (!seen)
            uniq.append(word);
    }

    if (uniq.size() > 1) {
        const QStringList stops = stopWords();
        QStringList filtered;
        for (const QString &word : uniq) {
            bool isStop = false;
            for (const QString &stop : stops) {
                if (word.compare(stop, Qt::CaseInsensitive) == 0) {
                    isStop = true;
                    break;
                }
            }
            if (!isStop)
                filtered.append(word);
        }
        // 全是虚词（例如只输入「的」）时保留原样，否则就什么都搜不到了
        if (!filtered.isEmpty())
            uniq = filtered;
    }

    while (uniq.size() > kMaxTerms)
        uniq.removeLast();
    return uniq;
}

/**
 * @brief 单个关键词在一段文本里的得分
 * @return 0 表示没命中；越大越「像」
 */
inline int scoreText(const QString &text, const QString &term, int weight)
{
    if (text.isEmpty() || term.isEmpty() || weight <= 0)
        return 0;

    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty())
        return 0;

    if (trimmed.compare(term, Qt::CaseInsensitive) == 0)
        return weight * 100;
    if (trimmed.startsWith(term, Qt::CaseInsensitive))
        return weight * 80;

    const int index = trimmed.indexOf(term, 0, Qt::CaseInsensitive);
    if (index < 0)
        return 0;

    // 落在词首（前面是分隔符）比落在词中间更可信
    const bool wordStart = index == 0 || !trimmed.at(index - 1).isLetterOrNumber();
    return weight * (wordStart ? 60 : 40);
}

/** 命中多少个关键词才算「这条算数」：关键词少时全中，多时允许差一两个 */
inline int requiredTerms(int total)
{
    if (total <= 2)
        return total;
    return (total + 1) / 2;
}

/** 用一组关键词匹配一组字段：返回是否命中与分数 */
inline Result score(const QStringList &terms, const QVector<Field> &fields)
{
    Result result;
    if (terms.isEmpty()) {
        result.matched = true;
        return result;
    }

    int total = 0;
    int hits = 0;
    for (const QString &term : terms) {
        int best = 0;
        for (const Field &field : fields)
            best = qMax(best, scoreText(field.text, term, field.weight));
        if (best > 0) {
            ++hits;
            total += best;
        }
    }

    result.hitTerms = hits;
    // 命中词数本身也要参与排序：命中两个词的结果应该压过只命中一个的
    result.score = total + hits * kWeightSummary;
    result.matched = hits >= requiredTerms(terms.size());
    return result;
}

/** 关键词是否整体出现在文本里（用于高亮 / 片段判断） */
inline bool containsAny(const QString &text, const QStringList &terms)
{
    for (const QString &term : terms) {
        if (text.contains(term, Qt::CaseInsensitive))
            return true;
    }
    return false;
}

} // namespace SearchMatch

#endif // SEARCHMATCH_H
