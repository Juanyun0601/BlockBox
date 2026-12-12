/**
 * @file   res_search_probe.cpp
 * @brief  AI 助手「搜索资源」工具（search_resources）复现探针
 *
 * 复现路径与工作模式完全一致：executeSearchResources 在 QtConcurrent 工作线程
 * 里创建 ModrinthAPI / CurseForgeAPI，用嵌套 QEventLoop 等网络回包。
 * 打印每一步进度，若崩溃可定位到具体资源类型。
 */

#define private public
#define protected public
#include "utils/AiService.h"
#undef private
#undef protected

#include <QApplication>
#include <QCoreApplication>
#include <QDebug>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFuture>
#include <QJsonDocument>
#include <QJsonObject>
#include <QThread>
#include <QTimer>
#include <QtConcurrent>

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

QJsonObject makeArgs(const QString &query, const QString &contentType, const QString &source)
{
    QJsonObject args;
    args["query"] = query;
    args["content_type"] = contentType;
    args["source"] = source;
    args["page"] = 0;
    return args;
}

QString runOnce(AiService &svc, const QJsonObject &args, bool workerThread, int timeoutMs)
{
    QElapsedTimer timer;
    timer.start();

    QString result;
    if (workerThread)
    {
        // 与 dispatchToolCall 一致：本地工具走 QtConcurrent
        QFuture<QString> future = QtConcurrent::run([&svc, args]() {
            return svc.executeSearchResources(args);
        });
        future.waitForFinished();
        result = future.result();
    }
    else
    {
        result = svc.executeSearchResources(args);
    }

    fprintf(stderr, "  -> done in %lld ms, %lld chars\n", static_cast<long long>(timer.elapsed()),
            static_cast<long long>(result.size()));
    fflush(stderr);
    Q_UNUSED(timeoutMs);
    return result;
}

} // namespace

int main(int argc, char *argv[])
{
    qInstallMessageHandler(msgHandler);

    QApplication app(argc, argv);

    fprintf(stderr, "=== search_resources probe start ===\n");
    fflush(stderr);

    AiService svc;

    struct Case
    {
        const char *label;
        QJsonObject args;
        bool worker;
    };

    const QList<Case> cases = {
        { "mod / auto / worker", makeArgs(QStringLiteral("sodium"), QStringLiteral("mod"),
                                          QStringLiteral("auto")), true },
        { "resourcepack / modrinth / worker",
          makeArgs(QStringLiteral("faithful"), QStringLiteral("resourcepack"),
                   QStringLiteral("modrinth")), true },
        { "shaderpack / auto / worker",
          makeArgs(QStringLiteral("bsl"), QStringLiteral("shaderpack"),
                   QStringLiteral("auto")), true },
        { "world / curseforge / worker",
          makeArgs(QStringLiteral("adventure"), QStringLiteral("world"),
                   QStringLiteral("curseforge")), true },
        { "mod / auto / main-thread", makeArgs(QStringLiteral("jei"), QStringLiteral("mod"),
                                               QStringLiteral("auto")), false },
    };

    int failCount = 0;
    for (int i = 0; i < cases.size(); ++i)
    {
        const Case &c = cases.at(i);
        fprintf(stderr, "\n[%d/%lld] %s\n", i + 1, static_cast<long long>(cases.size()), c.label);
        fflush(stderr);

        QString out;
        try
        {
            out = runOnce(svc, c.args, c.worker, 45000);
        }
        catch (...)
        {
            fprintf(stderr, "  !! exception thrown\n");
            fflush(stderr);
            ++failCount;
            continue;
        }

        const QString head = out.section('\n', 0, 0).left(120);
        fprintf(stderr, "  result head: %s\n", head.toLocal8Bit().constData());
        fflush(stderr);
        if (out.contains(QStringLiteral("错误：")))
        {
            ++failCount;
        }
    }

    // ---- 论坛来源（plugin / schematic）：dispatchToolCall 的主线程异步路径 ----
    fprintf(stderr, "\n[forum] plugin / 论坛搜索（dispatchToolCall）\n");
    fflush(stderr);

    {
        QJsonObject call;
        call["id"] = QStringLiteral("call_probe_1");
        QJsonObject fn;
        fn["name"] = QStringLiteral("search_resources");
        QJsonObject fargs = makeArgs(QStringLiteral("投影"), QStringLiteral("plugin"),
                                     QStringLiteral("auto"));
        fn["arguments"] = QString::fromUtf8(QJsonDocument(fargs).toJson(QJsonDocument::Compact));
        call["function"] = fn;

        svc.m_toolCallsAccumulator = QJsonArray{call};
        svc.m_pendingModel.apiUrl = QStringLiteral("http://127.0.0.1:9/v1");
        svc.m_pendingModel.id = QStringLiteral("probe-model");
        svc.m_pendingMode = WebSearchMode::Off;
        svc.m_pendingAssistantMode = AssistantMode::Chat;

        QEventLoop waitLoop;
        int finishedSignals = 0;
        QObject::connect(&svc, &AiService::agentToolCallFinished,
                         [&](const QString &name, const QString &summary, qint64, bool ok) {
                             fprintf(stderr, "  SIG finished: %s | %s | ok=%d\n",
                                     name.toLocal8Bit().constData(),
                                     summary.toLocal8Bit().constData(), ok ? 1 : 0);
                             fflush(stderr);
                             ++finishedSignals;
                             waitLoop.quit();
                         });
        QObject::connect(&svc, &AiService::errorOccurred, [&](const QString &err) {
            fprintf(stderr, "  SIG error: %s\n", err.left(160).toLocal8Bit().constData());
            fflush(stderr);
        });

        QTimer::singleShot(50000, &waitLoop, &QEventLoop::quit);
        svc.dispatchToolCall(call);
        waitLoop.exec();
        fprintf(stderr, "  forum case settled: %d finishing signals\n", finishedSignals);
        fflush(stderr);
    }

    fprintf(stderr, "\n=== probe end, hard errors: %d ===\n", failCount);
    fflush(stderr);
    return 0;
}
