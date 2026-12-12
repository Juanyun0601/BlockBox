/**
 * @file   ai_res_e2e_probe.cpp
 * @brief  端到端复现：真实 AI 助手页 + 内置假 OpenAI 服务（不耗真实 token）
 *
 * 假服务第 1 轮返回 search_resources 工具调用（模组搜索），
 * 第 2 轮（带 tool 结果）返回一段普通回答。
 * 全程驱动真实 AiChatPage::onSendMessage，用来复现「工作模式调搜索资源工具闪退」。
 */

#define private public
#define protected public
#include "pages/AiChatPage.h"
#undef private
#undef protected

#include "mainwindow.h"

#include <QApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMetaObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>

#include <cstdio>

namespace {

void msgHandler(QtMsgType type, const QMessageLogContext &, const QString &msg)
{
    const char *lvl = "info";
    switch (type)
    {
    case QtDebugMsg: lvl = "debug"; break;
    case QtInfoMsg: lvl = "info"; break;
    case QtWarningMsg: lvl = "warn"; break;
    case QtCriticalMsg: lvl = "crit"; break;
    case QtFatalMsg: lvl = "fatal"; break;
    }
    fprintf(stderr, "[QT-%s] %s\n", lvl, msg.toLocal8Bit().constData());
    fflush(stderr);
}

void settle(int ms)
{
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
}

/// 极简 OpenAI 兼容服务：按请求内容决定「工具调用轮 / 回答轮 / 标题轮」
class FakeOpenAiServer : public QObject
{
public:
    explicit FakeOpenAiServer(QObject *parent = nullptr) : QObject(parent)
    {
        m_server = new QTcpServer(this);
        QObject::connect(m_server, &QTcpServer::newConnection, this, [this]() {
            while (QTcpSocket *sock = m_server->nextPendingConnection())
            {
                QObject::connect(sock, &QTcpSocket::readyRead, this, [this, sock]() {
                    m_buffers[sock] += sock->readAll();
                    handleIfComplete(sock);
                });
                QObject::connect(sock, &QTcpSocket::disconnected, this, [this, sock]() {
                    m_buffers.remove(sock);
                    sock->deleteLater();
                });
            }
        });
    }

    bool start()
    {
        return m_server->listen(QHostAddress::LocalHost, 0);
    }

    QString baseUrl() const
    {
        return QStringLiteral("http://127.0.0.1:%1/v1").arg(m_server->serverPort());
    }

    int toolRounds = 0;
    int answerRounds = 0;

private:
    void handleIfComplete(QTcpSocket *sock)
    {
        QByteArray &buf = m_buffers[sock];
        const int headerEnd = buf.indexOf("\r\n\r\n");
        if (headerEnd < 0)
            return;

        const QByteArray head = buf.left(headerEnd);
        int contentLength = 0;
        for (const QByteArray &line : head.split('\n'))
        {
            const QByteArray trimmed = line.trimmed();
            if (trimmed.toLower().startsWith("content-length:"))
                contentLength = trimmed.mid(15).trimmed().toInt();
        }
        const int bodyStart = headerEnd + 4;
        if (buf.size() < bodyStart + contentLength)
            return;

        const QByteArray body = buf.mid(bodyStart, contentLength);
        buf.remove(0, bodyStart + contentLength);
        respond(sock, body);
    }

    static QByteArray jsonLine(const QJsonObject &obj)
    {
        return "data: " + QJsonDocument(obj).toJson(QJsonDocument::Compact) + "\n\n";
    }

    void respond(QTcpSocket *sock, const QByteArray &body)
    {
        const QJsonObject req = QJsonDocument::fromJson(body).object();
        const bool stream = req.value("stream").toBool(false);

        bool hasToolResult = false;
        bool hasTools = req.contains("tools") && req.value("tools").toArray().size() > 0;
        for (const QJsonValue &v : req.value("messages").toArray())
        {
            if (v.toObject().value("role").toString() == QLatin1String("tool"))
                hasToolResult = true;
        }

        if (!stream)
        {
            const QByteArray payload = QJsonDocument(QJsonObject{
                {"choices", QJsonArray{QJsonObject{
                    {"message", QJsonObject{{"role", "assistant"}, {"content", "探测标题"}}},
                    {"finish_reason", "stop"}}}}})
                .toJson(QJsonDocument::Compact);
            send(sock, payload, false);
            return;
        }

        if (hasTools && !hasToolResult)
        {
            ++toolRounds;
            fprintf(stderr, "  [fake] round #%d -> tool_call search_resources\n", toolRounds);
            fflush(stderr);

            QJsonObject fn;
            fn["name"] = QStringLiteral("search_resources");
            fn["arguments"] = QStringLiteral(
                "{\"query\":\"sodium\",\"content_type\":\"mod\",\"source\":\"auto\"}");
            QJsonObject tc;
            tc["index"] = 0;
            tc["id"] = QStringLiteral("call_probe_1");
            tc["type"] = QStringLiteral("function");
            tc["function"] = fn;

            QByteArray out;
            out += jsonLine(QJsonObject{{"choices", QJsonArray{QJsonObject{
                {"index", 0}, {"delta", QJsonObject{{"tool_calls", QJsonArray{tc}}}}}}}});
            out += jsonLine(QJsonObject{{"choices", QJsonArray{QJsonObject{
                {"index", 0}, {"delta", QJsonObject{}}, {"finish_reason", "tool_calls"}}}}});
            out += "data: [DONE]\n\n";
            send(sock, out, true);
            return;
        }

        ++answerRounds;
        fprintf(stderr, "  [fake] round #%d -> text answer (hasToolResult=%d)\n", answerRounds,
                hasToolResult ? 1 : 0);
        fflush(stderr);

        QByteArray out;
        out += jsonLine(QJsonObject{{"choices", QJsonArray{QJsonObject{
            {"index", 0}, {"delta", QJsonObject{{"content", "已找到相关模组。"}}}}}}});
        out += jsonLine(QJsonObject{{"choices", QJsonArray{QJsonObject{
            {"index", 0}, {"delta", QJsonObject{}}, {"finish_reason", "stop"}}}}});
        out += "data: [DONE]\n\n";
        send(sock, out, true);
    }

    static void send(QTcpSocket *sock, const QByteArray &body, bool sse)
    {
        QByteArray resp = "HTTP/1.1 200 OK\r\n";
        resp += "Content-Type: " + QByteArray(sse ? "text/event-stream" : "application/json") + "\r\n";
        resp += "Cache-Control: no-cache\r\n";
        resp += "Content-Length: " + QByteArray::number(body.size()) + "\r\n";
        resp += "Connection: close\r\n\r\n";
        resp += body;
        sock->write(resp);
        sock->flush();
        sock->disconnectFromHost();
    }

    QTcpServer *m_server = nullptr;
    QHash<QTcpSocket *, QByteArray> m_buffers;
};

} // namespace

int main(int argc, char *argv[])
{
    qInstallMessageHandler(msgHandler);
    QApplication app(argc, argv);

    fprintf(stderr, "=== ai_res_e2e_probe start ===\n");
    fflush(stderr);

    FakeOpenAiServer fake;
    if (!fake.start())
    {
        fprintf(stderr, "!! fake server failed to listen\n");
        return 2;
    }
    fprintf(stderr, "fake server at %s\n", fake.baseUrl().toLocal8Bit().constData());
    fflush(stderr);

    MainWindow w;
    w.resize(1280, 820);
    w.show();
    settle(2500);

    QMetaObject::invokeMethod(&w, "onParentNavClicked", Q_ARG(int, 3));
    settle(2000);

    auto *page = w.findChild<AiChatPage *>();
    if (!page)
    {
        fprintf(stderr, "!! AiChatPage not found\n");
        return 2;
    }

    AiModel model;
    model.id = QStringLiteral("probe-model");
    model.displayName = QStringLiteral("Probe Model");
    model.apiUrl = fake.baseUrl();
    model.apiKey = QStringLiteral("probe-key");
    page->m_currentModel = model;
    page->m_currentMode = 1;            // 工作模式（Agent 工具）
    page->m_forumHumanPrompted = true;  // 跳过社区人机验证弹窗
    page->m_currentConvIndex = -1;

    fprintf(stderr, "sending message in work mode...\n");
    fflush(stderr);
    page->m_inputEdit->setPlainText(QStringLiteral("帮我搜一个优化模组"));
    page->onSendMessage();

    // 等足够久：搜索 2~15 秒 + 第二轮回答
    for (int i = 0; i < 12; ++i)
    {
        settle(5000);
        fprintf(stderr, "  t=%ds streaming=%d toolRounds=%d answerRounds=%d msgs=%lld\n",
                (i + 1) * 5, page->m_isStreaming ? 1 : 0, fake.toolRounds, fake.answerRounds,
                static_cast<long long>(page->m_conversations.isEmpty()
                                           ? 0
                                           : page->m_conversations.last().messages.size()));
        fflush(stderr);
        if (!page->m_isStreaming && fake.answerRounds > 0 && fake.toolRounds > 0)
            break;
    }

    fprintf(stderr, "\n=== probe end (no crash) ===\n");
    fflush(stderr);
    return 0;
}
