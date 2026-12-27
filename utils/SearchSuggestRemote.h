#ifndef SEARCHSUGGESTREMOTE_H
#define SEARCHSUGGESTREMOTE_H

#include <QObject>
#include <QString>
#include <QStringList>

class QNetworkAccessManager;
class QNetworkReply;

/**
 * @brief 外部联想词补充（百度联想为主，360 联想兜底）
 *
 * 本地候选不够时，弹窗按当前输入来这里要几条联想词。两个接口都不需要
 * 申请 Key，直接用 HTTPS 请求；结果只缓存一小段时间，失败时静默放弃，
 * 不会影响已经展示出来的本地候选。
 *
 * 同一时间只保留一个在途请求：输入变了就取消旧请求，避免迟到的结果
 * 盖到新的输入上。
 */
class SearchSuggestRemote : public QObject
{
    Q_OBJECT

public:
    explicit SearchSuggestRemote(QObject *parent = nullptr);
    ~SearchSuggestRemote() override;

    /** 缓存里的结果；没命中或已过期时返回空列表 */
    QStringList cached(const QString &query) const;

    /** 发起请求；同一个查询还在路上时忽略，换了查询会取消旧请求 */
    void request(const QString &query);

    /** 取消在途请求（弹窗收起或输入变化时调用） */
    void cancel();

    /** 解析两个接口的响应（公开出来方便离线探针校验） */
    static QStringList parseBaiduReply(const QByteArray &data);
    static QStringList parse360Reply(const QByteArray &data);

    /** 清洗接口原始候选：去空、去重、去掉与输入完全相同的项 */
    static QStringList filterSuggestions(const QString &query, const QStringList &raw);

    /** 清空内存缓存 */
    static void clearCache();

signals:
    /** 拿到可用的联想词；没有结果或全部失败时不会发出 */
    void suggestionsReady(const QString &query, const QStringList &suggestions);

private:
    void sendRequest(const QString &query, bool fallback);
    void handleReply(QNetworkReply *reply, const QString &query, bool fallback);

    QNetworkAccessManager *m_manager = nullptr;
    QNetworkReply *m_reply = nullptr;
    QString m_currentQuery;
    bool m_active = false;
};

#endif // SEARCHSUGGESTREMOTE_H
