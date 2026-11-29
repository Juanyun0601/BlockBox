#include "AiSearchSummary.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>

#include "utils/AiEndpointUrl.h"
#include "utils/AiProviderHeaders.h"
#include "utils/AiProviderPresets.h"
#include "utils/SettingsManager.h"

namespace {

/** 总结请求超时：够慢网络出结果，又不至于让卡片一直转 */
constexpr int kSummaryTimeoutMs = 20000;
/** 总结文本上限：卡片是「几步看完」，不是第二份结果列表 */
constexpr int kMaxSummaryChars = 600;

const char *kSystemPrompt =
    "你是方块盒子（Minecraft 启动器）的搜索助理。用户搜了一个关键词，你会收到搜索结果的清单。"
    "请用中文写 2~4 句总结："
    "1) 这些结果大致是什么（属于哪类内容、面向什么需求）；"
    "2) 哪 2~3 条最值得先看，理由一句话；"
    "3) 如果还想找得更准，建议再补什么关键词。"
    "要求：只依据清单内容，不要编造清单里没有的条目、版本号或数字；"
    "不要使用 Markdown 标题、列表符号或代码块；不要重复罗列全部标题；总长度不超过 200 字。";

/** 把模型返回值收拾成一段干净的中文：去代码块包裹、压掉多余空行 */
QString tidySummary(QString text)
{
    text = text.trimmed();
    if (text.startsWith(QLatin1String("```"))) {
        const int firstLine = text.indexOf(QLatin1Char('\n'));
        if (firstLine >= 0)
            text = text.mid(firstLine + 1);
        const int fence = text.lastIndexOf(QLatin1String("```"));
        if (fence >= 0)
            text = text.left(fence);
        text = text.trimmed();
    }
    while (text.contains(QLatin1String("\n\n\n")))
        text.replace(QLatin1String("\n\n\n"), QLatin1String("\n\n"));
    if (text.length() > kMaxSummaryChars)
        text = text.left(kMaxSummaryChars) + QStringLiteral("…");
    return text;
}

} // namespace

AiSearchSummary::AiSearchSummary(QObject *parent)
    : QObject(parent)
    , m_network(new QNetworkAccessManager(this))
    , m_timeout(new QTimer(this))
{
    m_timeout->setSingleShot(true);
    m_timeout->setInterval(kSummaryTimeoutMs);
    connect(m_timeout, &QTimer::timeout, this, [this]() {
        if (m_reply) {
            // abort() 会触发 finished；错误分支里再统一报错
            m_reply->abort();
        }
    });
}

AiSearchSummary::~AiSearchSummary() = default;

AiSearchSummary::ResolvedModel AiSearchSummary::resolveModel()
{
    ResolvedModel resolved;
    const QList<AiConfiguredModel> models = aiConfiguredModels();
    if (models.isEmpty())
        return resolved;

    const QString preferred =
        SettingsManager::instance()->getProperty(QStringLiteral("ai/defaultModelId")).toString();

    // 先按设置里的默认模型找（同一 ID 可能有多条，优先挑带 Key 的），再退到第一个可用的
    const AiConfiguredModel *picked = nullptr;
    if (!preferred.isEmpty()) {
        for (const AiConfiguredModel &model : models) {
            if (model.id != preferred)
                continue;
            if (!model.apiKey.isEmpty()) {
                picked = &model;
                break;
            }
            if (!picked)
                picked = &model;
        }
    }
    if (!picked || picked->apiKey.isEmpty()) {
        for (const AiConfiguredModel &model : models) {
            if (!model.apiKey.isEmpty()) {
                picked = &model;
                break;
            }
        }
    }
    if (!picked || picked->apiKey.isEmpty())
        return resolved;

    QString apiUrl = picked->apiUrl;
    QString apiKey = picked->apiKey;
    // 服务商配置里的 URL / Key 以设置为准（与聊天页同一套规则）
    aiApplyProviderConfigToModel(apiUrl, picked->displayName, apiUrl, apiKey);

    resolved.id = picked->id;
    resolved.apiUrl = apiUrl;
    resolved.apiKey = apiKey;
    resolved.label = picked->displayName;
    resolved.ok = !resolved.id.isEmpty() && !resolved.apiUrl.isEmpty()
                  && !resolved.apiKey.isEmpty();
    return resolved;
}

bool AiSearchSummary::available()
{
    return resolveModel().ok;
}

QString AiSearchSummary::modelLabel()
{
    return resolveModel().label;
}

void AiSearchSummary::cancel()
{
    if (!m_reply)
        return;
    QNetworkReply *reply = m_reply;
    m_reply = nullptr;   // 先断开引用：abort 触发的 finished 不再当成本次结果
    reply->disconnect(this);
    reply->abort();
    reply->deleteLater();
    m_timeout->stop();
    m_keyword.clear();
}

void AiSearchSummary::request(const QString &keyword, const QString &digest)
{
    cancel();

    const ResolvedModel model = resolveModel();
    if (!model.ok) {
        emit failed(keyword, tr("还没有配置可用的 AI 模型"));
        return;
    }
    if (digest.trimmed().isEmpty()) {
        emit failed(keyword, tr("没有可供总结的结果"));
        return;
    }

    m_keyword = keyword;

    QJsonObject systemMessage;
    systemMessage[QStringLiteral("role")] = QStringLiteral("system");
    systemMessage[QStringLiteral("content")] = QString::fromUtf8(kSystemPrompt);

    QJsonObject userMessage;
    userMessage[QStringLiteral("role")] = QStringLiteral("user");
    userMessage[QStringLiteral("content")] =
        tr("搜索关键词：%1\n\n搜索结果清单：\n%2").arg(keyword, digest);

    QJsonArray messages;
    messages.append(systemMessage);
    messages.append(userMessage);

    QJsonObject body;
    body[QStringLiteral("model")] = model.id;
    body[QStringLiteral("messages")] = messages;
    body[QStringLiteral("stream")] = false;
    body[QStringLiteral("temperature")] = 0.4;

    const QString url = AiEndpointUrl::buildChatCompletionsUrl(model.apiUrl);
    QNetworkRequest request{QUrl(url)};
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setRawHeader("Authorization", ("Bearer " + model.apiKey).toUtf8());
    AiProviderHeaders::apply(request, model.apiUrl);

    m_reply = m_network->post(request,
                              QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(m_reply, &QNetworkReply::finished, this, &AiSearchSummary::onReplyFinished);
    m_timeout->start();
}

void AiSearchSummary::cleanupReply()
{
    m_timeout->stop();
    if (m_reply) {
        m_reply->deleteLater();
        m_reply = nullptr;
    }
}

void AiSearchSummary::onReplyFinished()
{
    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply || reply != m_reply)
        return;   // 已经被取消 / 过期的回包

    const QString keyword = m_keyword;
    const QByteArray payload = reply->readAll();
    const bool networkOk = (reply->error() == QNetworkReply::NoError);
    const QString networkError = reply->errorString();
    cleanupReply();

    if (!networkOk) {
        emit failed(keyword, networkError.isEmpty() ? tr("网络请求失败") : networkError);
        return;
    }

    const QJsonObject root = QJsonDocument::fromJson(payload).object();
    const QJsonArray choices = root.value(QStringLiteral("choices")).toArray();
    QString content;
    if (!choices.isEmpty()) {
        const QJsonObject message =
            choices.first().toObject().value(QStringLiteral("message")).toObject();
        content = message.value(QStringLiteral("content")).toString();
        // 少数服务商把内容拆成数组（[{type:text,text:...}]）
        if (content.isEmpty()) {
            const QJsonArray parts = message.value(QStringLiteral("content")).toArray();
            for (const QJsonValue &part : parts)
                content += part.toObject().value(QStringLiteral("text")).toString();
        }
    }

    const QString summary = tidySummary(content);
    if (summary.isEmpty()) {
        // 服务端错误通常带一句人能看懂的话
        const QJsonObject errorObject = root.value(QStringLiteral("error")).toObject();
        QString error = errorObject.value(QStringLiteral("message")).toString();
        if (error.isEmpty())
            error = tr("AI 没有返回内容");
        emit failed(keyword, error);
        return;
    }
    emit finished(keyword, summary);
}
