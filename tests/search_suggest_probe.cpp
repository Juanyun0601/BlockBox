/**
 * @file   search_suggest_probe.cpp
 * @brief  搜索联想词数据源探针（无界面）
 *
 * 验证「搜索时出联想词」背后的数据层，不渲染窗口：
 *  - 内置名称表：中文单字 / 英文前缀 / 完全命中 都能联想出条目
 *  - 空输入、纯空格不联想（避免弹窗闪一下空的）
 *  - 最近搜索：去重、最新在最前、上限条数
 *  - 下载页候选：最近搜索排最前并带「最近搜索」标签、当前列表条目能补上、
 *    内置名称表兜底、同名候选只出现一次、总数不超过上限
 *  - 外部联想词：百度 JSONP / 360 JSON 两种响应都能解析，原始候选会去掉
 *    与输入完全相同的项和重复项
 *
 * 用法：
 *   cd tests
 *   qmake search_suggest_probe.pro && mingw32-make release
 *   release/search_suggest_probe.exe
 */
#include <QCoreApplication>
#include <QDir>
#include <QSet>
#include <QSettings>
#include <QStringList>

#include <cstdio>

#include "utils/SearchSuggestRemote.h"
#include "utils/SearchSuggestSource.h"
#include "utils/SettingsManager.h"
#include "utils/mod/SearchQueryResolver.h"

namespace {

int g_fail = 0;

void expect(bool ok, const QString &what)
{
    std::printf("[%s] %s\n", ok ? "PASS" : "FAIL", what.toUtf8().constData());
    if (!ok) {
        ++g_fail;
        std::fflush(stdout);
    }
}

QString suggestLabel(const char *text)
{
    return QCoreApplication::translate("SearchSuggest", text);
}

} // namespace

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);

    // 探针自己的配置目录：不要写到用户在用的方块盒子设置里
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope,
                       QDir::tempPath() + QStringLiteral("/bb_suggest_probe"));

    SearchQueryResolver resolver;

    // ── 内置名称表 ────────────────────────────────────────────────
    const QVector<SearchQueryResolver::NameSuggestion> zh =
        resolver.suggestNames(QStringLiteral("机"), 6);
    expect(!zh.isEmpty(), QStringLiteral("中文「机」能在名称表里联想出候选"));

    bool hasEnglish = false;
    for (const SearchQueryResolver::NameSuggestion &item : zh) {
        if (!item.english.isEmpty())
            hasEnglish = true;
    }
    expect(hasEnglish, QStringLiteral("中文联想的条目都带对应的英文项目名"));

    const QVector<SearchQueryResolver::NameSuggestion> en =
        resolver.suggestNames(QStringLiteral("jade"), 5);
    expect(!en.isEmpty() && en.first().english.compare(QStringLiteral("Jade"), Qt::CaseInsensitive) == 0,
           QStringLiteral("英文前缀「jade」第一条就是 Jade"));

    const QVector<SearchQueryResolver::NameSuggestion> exact =
        resolver.suggestNames(QStringLiteral("Create"), 5);
    expect(!exact.isEmpty()
               && exact.first().english.compare(QStringLiteral("Create"), Qt::CaseInsensitive) == 0,
           QStringLiteral("完全命中的英文名排在第一条"));

    expect(resolver.suggestNames(QString(), 5).isEmpty(),
           QStringLiteral("空输入不联想"));
    expect(resolver.suggestNames(QStringLiteral("   "), 5).isEmpty(),
           QStringLiteral("纯空格不联想"));

    // ── 最近搜索 ──────────────────────────────────────────────────
    const QString key = QStringLiteral("probe/searchRecent/mod");
    SearchSuggest::rememberKeyword(key, QStringLiteral("OptiFine"));
    SearchSuggest::rememberKeyword(key, QStringLiteral("Sodium"));
    const QStringList recent = SearchSuggest::rememberKeyword(key, QStringLiteral("optifine"));
    expect(recent.size() == 2, QStringLiteral("最近搜索里重复的词只留一条"));
    expect(!recent.isEmpty() && recent.first().compare(QStringLiteral("optifine"), Qt::CaseInsensitive) == 0,
           QStringLiteral("刚搜过的词排在最前"));

    QStringList many;
    for (int i = 0; i < 12; ++i)
        many = SearchSuggest::rememberKeyword(key, QStringLiteral("keyword%1").arg(i), 8);
    expect(many.size() == 8, QStringLiteral("最近搜索最多记 8 条"));

    // 清掉探针写进去的键，别留在设置里
    SettingsManager::instance()->removeProperty(key);

    // ── 下载页候选合成 ────────────────────────────────────────────
    const QStringList recentForPick = {QStringLiteral("optifine")};
    const QStringList loaded = {QStringLiteral("OptiFine"), QStringLiteral("OptiXray")};
    const QVector<SearchSuggestEntry> entries =
        SearchSuggest::buildContentEntries(QStringLiteral("opti"), recentForPick, loaded, &resolver, 8);
    expect(!entries.isEmpty(), QStringLiteral("下载页输入「opti」能给出候选"));
    expect(!entries.isEmpty() && entries.first().hint == suggestLabel("最近搜索"),
           QStringLiteral("候选第一条是最近搜索，带「最近搜索」标签"));
    expect(!entries.isEmpty()
               && entries.first().text.compare(QStringLiteral("optifine"), Qt::CaseInsensitive) == 0,
           QStringLiteral("点选最近搜索会把这个词填回搜索框"));

    bool hasLoaded = false;
    for (const SearchSuggestEntry &entry : entries) {
        if (entry.hint == suggestLabel("当前列表")
            && entry.text.contains(QStringLiteral("OptiXray"), Qt::CaseInsensitive)) {
            hasLoaded = true;
        }
    }
    expect(hasLoaded, QStringLiteral("当前列表里已有的名字也能补进候选"));

    // 中文输入走名称表兜底
    const QStringList emptyList;
    const QVector<SearchSuggestEntry> zhEntries =
        SearchSuggest::buildContentEntries(QStringLiteral("机"), emptyList, emptyList, &resolver, 8);
    expect(!zhEntries.isEmpty(), QStringLiteral("中文输入在下载页也能联想（名称表兜底）"));
    bool zhHintIsEnglish = false;
    for (const SearchSuggestEntry &entry : zhEntries) {
        if (!entry.hint.isEmpty() && entry.display == entry.text)
            zhHintIsEnglish = true;
    }
    expect(zhHintIsEnglish, QStringLiteral("中文候选右侧给出英文项目名"));

    // 去重 + 上限
    QSet<QString> seen;
    bool duplicated = false;
    for (const SearchSuggestEntry &entry : entries) {
        const QString normalized = entry.text.trimmed().toLower();
        if (seen.contains(normalized))
            duplicated = true;
        seen.insert(normalized);
    }
    expect(!duplicated, QStringLiteral("同名候选只出现一次"));
    expect(SearchSuggest::buildContentEntries(QStringLiteral("o"), recentForPick, loaded, &resolver, 3).size() <= 3,
           QStringLiteral("候选数量不超过上限"));

    expect(SearchSuggest::buildContentEntries(QString(), recentForPick, loaded, &resolver, 8).isEmpty(),
           QStringLiteral("没输入时不弹空联想"));

    // ── 点到空搜索框：历史搜索 + 猜你想搜 ──────────────────────────
    const QVector<SearchSuggestEntry> idle =
        SearchSuggest::buildIdleContentEntries(recentForPick, QStringLiteral("mod"), 10);
    expect(idle.size() >= 2, QStringLiteral("点开空搜索框能同时给出历史搜索和猜你想搜"));
    expect(!idle.isEmpty() && idle.first().section == suggestLabel("历史搜索"),
           QStringLiteral("候选第一组标题是「历史搜索」"));
    expect(!idle.isEmpty() && idle.first().text.compare(QStringLiteral("optifine"),
                                                        Qt::CaseInsensitive) == 0,
           QStringLiteral("历史搜索排在猜你想搜前面"));
    bool hasGuessSection = false;
    for (const SearchSuggestEntry &entry : idle) {
        if (entry.section == suggestLabel("猜你想搜"))
            hasGuessSection = true;
    }
    expect(hasGuessSection, QStringLiteral("历史后面跟着「猜你想搜」分组"));

    const QVector<SearchSuggestEntry> noHistory =
        SearchSuggest::buildIdleContentEntries(QStringList(), QStringLiteral("shader"), 10);
    expect(!noHistory.isEmpty() && noHistory.first().section == suggestLabel("猜你想搜"),
           QStringLiteral("没有历史时直接显示猜你想搜"));
    expect(noHistory.size() <= 10, QStringLiteral("空搜索框候选不超过上限"));

    // 历史与猜你想搜撞名时只留历史那条
    const QStringList trickyRecent = {QStringLiteral("机械动力")};
    const QVector<SearchSuggestEntry> deduped =
        SearchSuggest::buildIdleContentEntries(trickyRecent, QStringLiteral("mod"), 10);
    int mechanical = 0;
    for (const SearchSuggestEntry &entry : deduped) {
        if (entry.text == QStringLiteral("机械动力"))
            ++mechanical;
    }
    expect(mechanical == 1, QStringLiteral("历史搜索和猜你想搜撞名时只显示一次"));

    // ── 外部联想词解析 ────────────────────────────────────────────
    const QByteArray baiduBody =
        R"json(cb({q:"我的世界",p:false,s:["我的世界","我的世界·移动版","我的世界官方版下载"]});)json";
    const QStringList baiduWords = SearchSuggestRemote::parseBaiduReply(baiduBody);
    expect(baiduWords.size() == 3, QStringLiteral("百度 JSONP 里的 s 数组能全部解析出来"));
    expect(!baiduWords.isEmpty() && baiduWords.first() == QStringLiteral("我的世界"),
           QStringLiteral("百度联想词的顺序保持不变"));

    const QStringList filtered = SearchSuggestRemote::filterSuggestions(QStringLiteral("我的世界"),
                                                                        baiduWords);
    expect(filtered.size() == 2, QStringLiteral("外部候选会去掉和输入完全相同的项"));
    expect(!filtered.contains(QStringLiteral("我的世界")),
           QStringLiteral("清洗后不会再出现用户刚敲的字"));
    expect(SearchSuggestRemote::filterSuggestions(QStringLiteral("opti"),
                                                   {QStringLiteral("OptiFine"),
                                                    QStringLiteral("optifine")})
                   .size() == 1,
           QStringLiteral("外部候选忽略大小写去重"));
    expect(SearchSuggestRemote::filterSuggestions(QStringLiteral("x"),
                                                   {QStringLiteral("  "), QStringLiteral("x")})
               .isEmpty(),
           QStringLiteral("外部候选会去掉空项和只剩输入的项"));

    const QByteArray so360Body =
        R"json({"errorcode":0,"query":"我的世界","result":[{"word":"我的世界网页版"},{"word":"我的世界网易"},{"word":"我的世界java版下载"}]})json";
    const QStringList words360 = SearchSuggestRemote::parse360Reply(so360Body);
    expect(words360.size() == 3, QStringLiteral("360 联想返回的 result 数组能解析出来"));
    expect(!words360.isEmpty() && words360.first() == QStringLiteral("我的世界网页版"),
           QStringLiteral("360 联想词的顺序保持不变"));
    expect(SearchSuggestRemote::parse360Reply("not json").isEmpty(),
           QStringLiteral("异常响应不会崩，直接当没有结果"));
    expect(SearchSuggestRemote::parseBaiduReply("not json").isEmpty(),
           QStringLiteral("百度异常响应不会崩，直接当没有结果"));

    std::printf("\n%s（失败 %d 项）\n", g_fail == 0 ? "ALL PASS" : "SOME FAILED", g_fail);
    return g_fail == 0 ? 0 : 1;
}
