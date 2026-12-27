// 粗测 ai_conversations.json 规模下的序列化/写盘耗时
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>
#include <cstdio>

static QJsonArray toolPhase(int calls, const QString &payload)
{
    QJsonArray arr;
    QJsonObject assistant;
    assistant["role"] = "assistant";
    assistant["content"] = QString();
    QJsonArray tcs;
    for (int i = 0; i < calls; ++i) {
        QJsonObject tc;
        tc["id"] = QStringLiteral("call_%1").arg(i);
        tc["type"] = QStringLiteral("function");
        QJsonObject fn;
        fn["name"] = QStringLiteral("search_resources");
        fn["arguments"] = QStringLiteral("{\"query\":\"x\"}");
        tc["function"] = fn;
        tcs.append(tc);
    }
    assistant["tool_calls"] = tcs;
    arr.append(assistant);
    for (int i = 0; i < calls; ++i) {
        QJsonObject tool;
        tool["role"] = QStringLiteral("tool");
        tool["tool_call_id"] = QStringLiteral("call_%1").arg(i);
        tool["name"] = QStringLiteral("search_resources");
        tool["content"] = payload;
        arr.append(tool);
    }
    return arr;
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    const bool cumulative = !(argc > 1 && QByteArray(argv[1]) == "incremental");
    const int convCount = 10;
    const int rounds = 30;
    const int callsPerRound = 1;
    const QString payload = QString(4000, QChar('a'));
    QJsonArray convs;
    for (int c = 0; c < convCount; ++c) {
        QJsonObject conv;
        conv["id"] = QStringLiteral("conv-%1").arg(c);
        conv["title"] = QStringLiteral("长对话 %1").arg(c);
        conv["mode"] = 1;
        QJsonArray msgs;
        QJsonArray cumPhase; // 整个工作回合累积的工具回放序列
        for (int r = 0; r < rounds; ++r) {
            QJsonObject user;
            user["role"] = "user";
            user["content"] = QStringLiteral("请帮我检查第 %1 个问题并处理一下").arg(r);
            msgs.append(user);
            const QJsonArray roundPhase = toolPhase(callsPerRound, payload);
            for (const QJsonValue &v : roundPhase)
                cumPhase.append(v);
            QJsonObject ai;
            ai["role"] = "assistant";
            ai["content"] = QStringLiteral("已完成第 %1 步，继续下一步。").arg(r);
            QJsonArray tcs;
            QJsonObject tc;
            tc["name"] = QStringLiteral("search_resources");
            tc["arguments"] = QStringLiteral("{\"query\":\"x\"}");
            tc["result"] = payload;
            tc["resultSummary"] = payload.left(60);
            tc["durationMs"] = 123;
            tc["success"] = true;
            tcs.append(tc);
            ai["toolCalls"] = tcs;
            const bool last = (r == rounds - 1);
            ai["roundTriggeredTools"] = !last;
            if (cumulative || last)
                ai["toolPhase"] = cumPhase; // 旧实现：每轮都存整轮累计；新实现：只存最终轮
            msgs.append(ai);
        }
        conv["messages"] = msgs;
        convs.append(conv);
    }
    QElapsedTimer t;
    t.start();
    QJsonDocument doc(convs);
    const QByteArray compact = doc.toJson(QJsonDocument::Compact);
    const double compactMs = t.nsecsElapsed() / 1e6;
    t.restart();
    const QByteArray indented = doc.toJson(QJsonDocument::Indented);
    const double indentedMs = t.nsecsElapsed() / 1e6;
    QFile f(QStringLiteral("bench_conversations.json"));
    f.open(QIODevice::WriteOnly | QIODevice::Truncate);
    t.restart();
    f.write(indented);
    f.close();
    const double writeMs = t.nsecsElapsed() / 1e6;
    std::printf("bytes compact=%lld indented=%lld compactMs=%.1f indentedMs=%.1f writeMs=%.1f\n",
                (long long)compact.size(), (long long)indented.size(), compactMs, indentedMs, writeMs);
    return 0;
}
