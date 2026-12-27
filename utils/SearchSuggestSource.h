#ifndef SEARCHSUGGESTSOURCE_H
#define SEARCHSUGGESTSOURCE_H

#include <QString>
#include <QStringList>
#include <QVector>

#include "utils/SearchSuggestTypes.h"

class SearchQueryResolver;

/**
 * @brief 搜索框联想词的公共数据源
 *
 * 全局搜索页、资源下载页和各在线资源列表页共用这一套。点进空搜索框时
 * 给「历史搜索 + 猜你想搜」，输入后候选只来自本地已有的东西——最近搜过
 * 的词、当前列表里已经有的条目、内置名称表里的中英文项目名，不额外发
 * 网络请求，所以随打随出、断网也一样。
 *
 * 这里只负责本地这一层；本地候选不足时，展示候选的弹窗会通过
 * SearchSuggestRemote 再向外部联想词接口补几条。
 */
namespace SearchSuggest {

/** 某个搜索框的「最近搜索」（按 key 存在 QSettings，各页面互不干扰） */
QStringList recentKeywords(const QString &key, int maxCount = 8);

/** 记一条搜索词并返回更新后的列表（重复项提到最前，超出的丢掉最旧的） */
QStringList rememberKeyword(const QString &key, const QString &keyword, int maxCount = 8);

/**
 * @brief 内置名称表联想：中文名 / 英文名双向匹配
 *
 * 输入中文时展示中文名（右侧小字给英文名），输入英文时反过来——
 * 这样用户既知道自己敲的中文对应哪个项目，也能顺手把英文名认下来。
 */
QVector<SearchSuggestEntry> nameTableEntries(const SearchQueryResolver *resolver,
                                             const QString &text, int limit = 6);

/**
 * @brief 资源下载页的完整候选
 *
 * 顺序即优先级：最近搜索 → 当前列表里已有的名字 → 内置名称表；
 * 同一文本只留第一条，最多 limit 条。
 *
 * @param text         当前输入
 * @param recent       最近搜索（SearchSuggest::recentKeywords 读出来的）
 * @param loadedTitles 当前页已经加载出来的资源名
 * @param resolver     名称表来源（页面自己的 SearchQueryResolver 实例）
 */
QVector<SearchSuggestEntry> buildContentEntries(const QString &text,
                                                const QStringList &recent,
                                                const QStringList &loadedTitles,
                                                const SearchQueryResolver *resolver,
                                                int limit = 8);

/**
 * @brief 搜索框还没输入时的「猜你想搜」
 *
 * 按内容类型给一批常用搜索词；不联网，也不会因为没历史就空着。
 * @param categoryKey mod / modpack / resourcepack / shader / datapack / world /
 *                    bedrock / plugin / schematic / skin
 */
QStringList guessKeywords(const QString &categoryKey);

/**
 * @brief 搜索框刚点到时的完整候选：历史搜索 + 猜你想搜
 *
 * 返回的每条都带 section（「历史搜索」或「猜你想搜」），弹窗据此画分组标题。
 * 没历史时只出「猜你想搜」；limit 统计的是可选中的行数，不含组标题。
 */
QVector<SearchSuggestEntry> buildIdleContentEntries(const QStringList &recent,
                                                    const QString &categoryKey,
                                                    int limit = 10);

} // namespace SearchSuggest

#endif // SEARCHSUGGESTSOURCE_H
