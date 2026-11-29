/**
 * @file   AiSearchSummary.h
 * @brief  顶栏搜索结果的 AI 总结（一次性、非流式请求）
 * @author BlockBox Team
 * @date   2026-11-28
 *
 * 与 AI 助手页解耦：不共用 AiService 的流式状态，避免「搜索页在总结、聊天页
 * 在回复」互相打断。模型沿用设置里的「默认模型」，没配模型时 available()
 * 返回 false，调用方据此不显示入口 / 不发请求。
 */
#pragma once

#include <QObject>
#include <QString>

class QNetworkAccessManager;
class QNetworkReply;
class QTimer;

class AiSearchSummary : public QObject
{
    Q_OBJECT

public:
    explicit AiSearchSummary(QObject *parent = nullptr);
    ~AiSearchSummary() override;

    /** 当前配置里有没有可用的模型（有 ID 且有密钥） */
    static bool available();
    /** 会用来做总结的模型展示名；没配模型时返回空 */
    static QString modelLabel();

    /**
     * @brief 请求一段总结（同一时刻只保留最后一个请求，旧的会被取消）
     * @param keyword 用户搜索的关键词
     * @param digest  结果清单文本（调用方拼好，已截断）
     */
    void request(const QString &keyword, const QString &digest);

    /** 取消在途请求（结果仍可能晚到，由调用方按关键词丢弃） */
    void cancel();

    bool busy() const { return m_reply != nullptr; }

signals:
    /** 总结完成；keyword 用于调用方判断结果是否已过期 */
    void finished(const QString &keyword, const QString &summary);
    /** 请求失败（未配置模型 / 网络错误 / 返回为空） */
    void failed(const QString &keyword, const QString &error);

private:
    struct ResolvedModel
    {
        QString id;
        QString apiUrl;
        QString apiKey;
        QString label;
        bool ok = false;
    };

    /** 按「默认模型 → 任一已配置模型」的顺序挑一个可用模型 */
    static ResolvedModel resolveModel();

    void onReplyFinished();
    void cleanupReply();

    QNetworkAccessManager *m_network = nullptr;
    QNetworkReply *m_reply = nullptr;
    QTimer *m_timeout = nullptr;
    QString m_keyword;
};
