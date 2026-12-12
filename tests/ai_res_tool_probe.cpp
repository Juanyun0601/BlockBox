/**
 * @file   ai_res_tool_probe.cpp
 * @brief  AI 助手页内触发「搜索资源」工具的崩溃复现探针
 *
 * 两条路径：
 *   A. 正常等待工具结果（页面步骤卡片 + 回填 + 续请求）
 *   B. 工具执行中途点「停止」（用户很可能这么干，工具要跑好几秒）
 */

#define private public
#define protected public
#include "pages/AiChatPage.h"
#undef private
#undef protected

#include "mainwindow.h"

#include <QApplication>
#include <QDebug>
#include <QEventLoop>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMetaObject>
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

QJsonObject makeToolCall(const QString &id, const QString &query, const QString &contentType)
{
    QJsonObject args;
    args["query"] = query;
    args["content_type"] = contentType;
    args["source"] = QStringLiteral("auto");
    args["page"] = 0;

    QJsonObject fn;
    fn["name"] = QStringLiteral("search_resources");
    fn["arguments"] = QString::fromUtf8(QJsonDocument(args).toJson(QJsonDocument::Compact));

    QJsonObject call;
    call["id"] = id;
    call["type"] = QStringLiteral("function");
    call["function"] = fn;
    return call;
}

} // namespace

int main(int argc, char *argv[])
{
    qInstallMessageHandler(msgHandler);
    QApplication app(argc, argv);

    fprintf(stderr, "=== ai_res_tool_probe start ===\n");
    fflush(stderr);

    MainWindow w;
    w.resize(1280, 820);
    w.show();
    settle(2500);

    QMetaObject::invokeMethod(&w, "onParentNavClicked", Q_ARG(int, 3));
    settle(2000);

    auto *page = w.findChild<AiChatPage *>();
    if (!page || !page->m_aiService)
    {
        fprintf(stderr, "!! AiChatPage not found\n");
        return 2;
    }
    fprintf(stderr, "AI page ready\n");
    fflush(stderr);

    AiService *svc = page->m_aiService;
    svc->m_pendingModel.apiUrl = QStringLiteral("http://127.0.0.1:9/v1");
    svc->m_pendingModel.id = QStringLiteral("probe-model");
    svc->m_pendingMode = WebSearchMode::Off;
    svc->m_pendingAssistantMode = AssistantMode::Work;

    // ---- A：正常等待 ----
    fprintf(stderr, "\n--- A: dispatch then wait ---\n");
    fflush(stderr);
    page->m_isStreaming = true;
    svc->m_toolCallsAccumulator = QJsonArray{makeToolCall(QStringLiteral("call_a"),
                                                          QStringLiteral("sodium"),
                                                          QStringLiteral("mod"))};
    svc->dispatchToolCall(makeToolCall(QStringLiteral("call_a"), QStringLiteral("sodium"),
                                       QStringLiteral("mod")));
    settle(12000);
    fprintf(stderr, "A done: pendingToolCalls=%lld stepCards=%lld\n",
            static_cast<long long>(svc->m_pendingToolCalls.size()),
            static_cast<long long>(page->m_currentToolStepCards.size()));
    fflush(stderr);

    // ---- B：中途停止 ----
    fprintf(stderr, "\n--- B: dispatch then stop mid-flight ---\n");
    fflush(stderr);
    page->m_isStreaming = true;
    const QJsonObject callB = makeToolCall(QStringLiteral("call_b"), QStringLiteral("投影"),
                                           QStringLiteral("plugin"));
    svc->m_toolCallsAccumulator = QJsonArray{callB};
    svc->dispatchToolCall(callB);
    settle(300);
    fprintf(stderr, "  user hits stop now\n");
    fflush(stderr);
    page->onStopStreaming();
    settle(15000);
    fprintf(stderr, "B done: pendingToolCalls=%lld stepCards=%lld\n",
            static_cast<long long>(svc->m_pendingToolCalls.size()),
            static_cast<long long>(page->m_currentToolStepCards.size()));
    fflush(stderr);

    fprintf(stderr, "\n=== probe end (no crash) ===\n");
    fflush(stderr);
    return 0;
}
