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
 * 两处搜索都复用这一套：全局搜索页（顶栏搜索）与资源下载页。候选只来自
 * 本地已有的东西——最近搜过的词、当前列表里已经有的条目、内置名称表里的
 * 中英文项目名，不额外发网络请求，所以随打随出、断网也一样。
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

} // namespace SearchSuggest

#endif // SEARCHSUGGESTSOURCE_H
