#include "SearchSuggestRemote.h"

#include <QDateTime>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QSet>
#include <QUrl>
#include <QUrlQuery>

#include <limits>

namespace {

constexpr int kMaxSuggestions = 10;
constexpr int kCacheTtlMs = 10 * 60 * 1000;
constexpr int kCacheMaxEntries = 200;
constexpr int kReplyTimeoutMs = 2200;

struct CacheItem
{
    qint64 savedAt = 0;
    QStringList words;
};

/** 联想词缓存是全局的：同一次运行里各个搜索框可以复用，不必重复联网 */
QHash<QString, CacheItem> &cacheStore()
{
    static QHash<QString, CacheItem> entries;
    return entries;
}

/** 查缓存用的归一化：忽略大小写与全角 / 半角差异 */
QString cacheKey(const QString &text)
{
    return text.trimmed().normalized(QString::NormalizationForm_KC).toLower();
}

QStringList cacheGet(const QString &query)
{
    const QString key = cacheKey(query);
    if (key.isEmpty())
        return QStringList();

    QHash<QString, CacheItem> &entries = cacheStore();
    auto it = entries.find(key);
    if (it == entries.end())
        return QStringList();

    if (QDateTime::currentMSecsSinceEpoch() - it->savedAt > kCacheTtlMs) {
        entries.erase(it);
        return QStringList();
    }
    return it->words;
}

void cachePut(const QString &query, const QStringList &words)
{
    const QString key = cacheKey(query);
    if (key.isEmpty() || words.isEmpty())
        return;

    QHash<QString, CacheItem> &entries = cacheStore();
    if (!entries.contains(key) && entries.size() >= kCacheMaxEntries) {
        // 缓存满了先丢最老的一条：联想词价值随时间下降，简单淘汰就够
        QString oldestKey;
        qint64 oldest = std::numeric_limits<qint64>::max();
        for (auto it = entries.cbegin(); it != entries.cend(); ++it) {
            if (it->savedAt < oldest) {
                oldest = it->savedAt;
                oldestKey = it.key();
            }
        }
        if (!oldestKey.isEmpty())
            entries.remove(oldestKey);
    }

    CacheItem item;
    item.savedAt = QDateTime::currentMSecsSinceEpoch();
    item.words = words;
    entries.insert(key, item);
}

} // namespace

QStringList SearchSuggestRemote::filterSuggestions(const QString &query, const QStringList &raw)
{
    QStringList out;
    QSet<QString> seen;
    const QString queryKey = cacheKey(query);
    for (const QString &item : raw) {
        const QString word = item.trimmed();
        if (word.isEmpty() || word.size() > 80)
            continue;
        const QString key = cacheKey(word);
        if (key.isEmpty() || key == queryKey || seen.contains(key))
            continue;
        seen.insert(key);
        out.append(word);
        if (out.size() >= kMaxSuggestions)
            break;
    }
    return out;
}

SearchSuggestRemote::SearchSuggestRemote(QObject *parent)
    : QObject(parent)
    , m_manager(new QNetworkAccessManager(this))
{
}

SearchSuggestRemote::~SearchSuggestRemote()
{
    cancel();
}

QStringList SearchSuggestRemote::cached(const QString &query) const
{
    return cacheGet(query);
}

void SearchSuggestRemote::request(const QString &query)
{
    const QString trimmed = query.trimmed();
    if (trimmed.isEmpty())
        return;
    // 同一个查询还在路上：不重复发，等结果回来即可
    if (m_active && m_currentQuery == trimmed)
        return;
    if (m_active)
        cancel();

    const QStringList hit = cacheGet(trimmed);
    if (!hit.isEmpty()) {
        emit suggestionsReady(trimmed, hit);
        return;
    }

    m_currentQuery = trimmed;
    sendRequest(trimmed, false);
}

void SearchSuggestRemote::cancel()
{
    m_active = false;
    m_currentQuery.clear();
    if (!m_reply)
        return;

    QNetworkReply *reply = m_reply;
    m_reply = nullptr;
    // 先断开再 abort：abort 可能同步触发 finished，旧请求的结果不能再送出去
    QObject::disconnect(reply, nullptr, this, nullptr);
    reply->abort();
    reply->deleteLater();
}

void SearchSuggestRemote::sendRequest(const QString &query, bool fallback)
{
    QUrl url;
    url.setScheme(QStringLiteral("https"));
    QUrlQuery params;
    if (!fallback) {
        // 百度搜索联想：返回 JSONP，里面的 s 数组就是候选词
        url.setHost(QStringLiteral("suggestion.baidu.com"));
        url.setPath(QStringLiteral("/su"));
        params.addQueryItem(QStringLiteral("wd"), query);
        params.addQueryItem(QStringLiteral("cb"), QStringLiteral("cb"));
        params.addQueryItem(QStringLiteral("ie"), QStringLiteral("utf-8"));
        params.addQueryItem(QStringLiteral("oe"), QStringLiteral("utf-8"));
    } else {
        // 360 搜索联想：返回标准 JSON，接口一直支持 UTF-8 输入输出
        url.setHost(QStringLiteral("sug.so.360.cn"));
        url.setPath(QStringLiteral("/suggest"));
        params.addQueryItem(QStringLiteral("word"), query);
        params.addQueryItem(QStringLiteral("encodein"), QStringLiteral("utf-8"));
        params.addQueryItem(QStringLiteral("encodeout"), QStringLiteral("utf-8"));
    }
    url.setQuery(params);

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("BlockBox/1.0"));
    request.setRawHeader("Accept", "application/json, text/javascript, */*; q=0.01");
    request.setTransferTimeout(kReplyTimeoutMs);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);

    QNetworkReply *reply = m_manager->get(request);
    m_reply = reply;
    m_active = true;
    connect(reply, &QNetworkReply::finished, this, [this, reply, query, fallback]() {
        handleReply(reply, query, fallback);
    });
}

void SearchSuggestRemote::handleReply(QNetworkReply *reply, const QString &query, bool fallback)
{
    if (reply != m_reply || !m_active || query != m_currentQuery) {
        reply->deleteLater();
        return;
    }
    m_reply = nullptr;
    m_active = false;

    QStringList parsed;
    const QVariant status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute);
    const bool ok = reply->error() == QNetworkReply::NoError
                    && (!status.isValid() || status.toInt() == 200);
    if (ok) {
        const QByteArray data = reply->readAll();
        parsed = fallback ? parse360Reply(data) : parseBaiduReply(data);
    }
    reply->deleteLater();

    const QStringList words = filterSuggestions(query, parsed);
    if (!words.isEmpty()) {
        cachePut(query, words);
        m_currentQuery.clear();
        emit suggestionsReady(query, words);
        return;
    }

    // 百度没结果 / 请求失败：换 360 再试一次；360 也不行就安静放弃
    if (!fallback) {
        sendRequest(query, true);
        return;
    }
    m_currentQuery.clear();
}

QStringList SearchSuggestRemote::parseBaiduReply(const QByteArray &data)
{
    // 形如：cb({q:"...",p:false,s:["词1","词2"]});
    const QString text = QString::fromUtf8(data).trimmed();
    if (text.isEmpty())
        return QStringList();

    static const QRegularExpression arrayPattern(
        QStringLiteral(R"re((?:^|[,{\s])"?s"?\s*:\s*(\[[^\]]*\]))re"));
    const QRegularExpressionMatch match = arrayPattern.match(text);
    if (!match.hasMatch())
        return QStringList();

    const QJsonDocument doc = QJsonDocument::fromJson(match.captured(1).toUtf8());
    QStringList out;
    if (!doc.isArray())
        return out;
    const QJsonArray array = doc.array();
    for (const QJsonValue &value : array) {
        if (value.isString())
            out.append(value.toString());
    }
    return out;
}

QStringList SearchSuggestRemote::parse360Reply(const QByteArray &data)
{
    // 形如：{"errorcode":0,"result":[{"word":"词1"},{"word":"词2"}]}
    const QJsonDocument doc = QJsonDocument::fromJson(data);
    QStringList out;
    if (!doc.isObject())
        return out;

    const QJsonArray array = doc.object().value(QStringLiteral("result")).toArray();
    for (const QJsonValue &value : array) {
        if (!value.isObject())
            continue;
        const QString word = value.toObject().value(QStringLiteral("word")).toString();
        if (!word.isEmpty())
            out.append(word);
    }
    return out;
}

void SearchSuggestRemote::clearCache()
{
    cacheStore().clear();
}
