// AI 助手「工作模式」UI 性能探针：
// 用真实 AiChatPage 复刻一次长工具链任务，测每一步工具卡片、任务清单、
// 长回答收尾、历史消息重建、对话保存各自在主线程上的耗时。
#include <algorithm>
#include <QApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QFontDatabase>
#include <QHash>
#include <QLabel>
#include <QPaintEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QTextEdit>
#include <QThread>
#include <QVBoxLayout>
#include <QWidget>

#include <cstdio>
#include <vector>

#define private public
#include "utils/AiMarkdownStyle.h"
#include "utils/ThemeManager.h"
#include "pages/AiChatPage.h"
#undef private

namespace
{
void pump()
{
    for (int i = 0; i < 6; ++i)
        QApplication::processEvents();
}

void waitMs(int ms)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < ms)
    {
        QApplication::processEvents(QEventLoop::AllEvents, 10);
        QThread::msleep(2);
    }
}

QString longMarkdown(int targetChars)
{
    // 用现成的真实结构样本，避免合成内容里表格密度远高于真实回答导致测量失真
    QFile sample(QStringLiteral("D:/BlockBox/C-BlockBox/tests/ai_markdown_perf_probe/sample_reply.md"));
    QString piece;
    if (sample.open(QIODevice::ReadOnly))
    {
        piece = QString::fromUtf8(sample.readAll());
        sample.close();
    }
    if (piece.isEmpty())
    {
        piece = QStringLiteral(
            "## 检查结果\n\n"
            "| 项目 | 当前 | 建议 | 状态 |\n| --- | --- | --- | --- |\n"
            "| 游戏版本 | 1.21.1 | 1.21.4 | 可升级 |\n"
            "| 加载器 | Fabric 0.16.9 | Fabric 0.17.2 | 建议升级 |\n\n"
            "**结论**：先升级加载器，再分批替换模组，保留旧版本以便回退。\n\n"
            "- 备份 `saves/` 与 `config/`\n"
            "- 更新 6 个基础库\n"
            "- 启动一次确认没有崩溃\n\n"
            "```powershell\n"
            "Copy-Item -Recurse .\\saves .\\backups\\saves-1.21.1\n"
            "```\n\n"
            "> 服务器探测失败与升级无关，但记得升级完成后重新测试。\n\n");
    }
    QString s;
    while (s.size() < targetChars)
        s += piece + QStringLiteral("\n\n");
    return s.left(targetChars);
}

struct Stat
{
    double sum = 0, max = 0;
    int n = 0;
    void add(double ms)
    {
        sum += ms;
        max = qMax(max, ms);
        ++n;
    }
    double avg() const { return n ? sum / n : 0; }
};

struct PaintCounter : QObject
{
    QHash<QString, qint64> areaByKey;
    QHash<QObject *, qint64> areaByPtr;
    int total = 0;
    bool eventFilter(QObject *obj, QEvent *ev) override
    {
        if (ev->type() == QEvent::Paint)
        {
            if (auto *w = qobject_cast<QWidget *>(obj))
            {
                const QString key = QString::fromLatin1(w->metaObject()->className())
                    + QLatin1Char(':') + w->objectName();
                if (auto *pe = static_cast<QPaintEvent *>(ev))
                {
                    const qint64 a = qint64(pe->rect().width()) * pe->rect().height();
                    areaByKey[key] += a;
                    areaByPtr[w] += a;
                }
                ++total;
            }
        }
        return QObject::eventFilter(obj, ev);
    }
    void reset()
    {
        areaByKey.clear();
        areaByPtr.clear();
        total = 0;
    }
    QString describe(QWidget *w) const
    {
        if (!w)
            return QString();
        QWidget *p = w->parentWidget();
        QString s = QString::fromLatin1(w->metaObject()->className()) + QLatin1Char('#') + w->objectName()
                    + QLatin1Char('(') + QString::number(w->width()) + QLatin1Char('x')
                    + QString::number(w->height()) + QStringLiteral(") parent=");
        if (p)
            s += QString::fromLatin1(p->metaObject()->className()) + QLatin1Char('#') + p->objectName();
        return s;
    }
};
} // namespace

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("BlockBoxWorkPerfProbe"));
    QCoreApplication::setApplicationName(QStringLiteral("BlockBoxWorkPerfProbe"));

    for (const QString &path : {QStringLiteral("C:/Windows/Fonts/msyh.ttc"),
                                QStringLiteral("C:/Windows/Fonts/msyhbd.ttc"),
                                QStringLiteral("C:/Windows/Fonts/consola.ttf")})
    {
        QFontDatabase::addApplicationFont(path);
    }
    QFont probeFont(QStringLiteral("Microsoft YaHei"));
    probeFont.setPixelSize(13);
    app.setFont(probeFont);

    ThemeManager::instance()->loadTheme(ThemeManager::LightTheme);
    ThemeManager::instance()->setThemeColor(QStringLiteral("#2E7D32"));

    auto *host = new QWidget;
    host->resize(1280, 920);
    auto *hostLayout = new QVBoxLayout(host);
    hostLayout->setContentsMargins(0, 0, 0, 0);
    auto *page = new AiChatPage(host);
    hostLayout->addWidget(page, 1);
    page->setCompactMode(false);
    page->setChatOnlyMode(false);
    if (qEnvironmentVariableIntValue("PROBE_STATIC"))
    {
        page->m_messageContainer->setAttribute(Qt::WA_StaticContents, true);
        page->m_messageArea->viewport()->setAttribute(Qt::WA_StaticContents, true);
        page->m_messageArea->setAttribute(Qt::WA_StaticContents, true);
    }
    host->show();
    pump();
    waitMs(400);
    page->showWelcome(false);

    Conversation conv;
    conv.id = QStringLiteral("work-perf");
    conv.title = QStringLiteral("工作模式性能探针");
    conv.mode = 1;
    page->m_conversations.clear();
    page->m_conversations.append(conv);
    page->m_currentConvIndex = 0;

    ChatMessage userMsg;
    userMsg.role = QStringLiteral("user");
    userMsg.content = QStringLiteral("帮我把实例升级到 1.21.4，先做体检再给最小改动方案。");
    page->addMessageBubble(userMsg);
    pump();

    // ---- 1) 连续工具调用：每一步的卡片创建/回填 + 布局 ----
    PaintCounter paintCounter;
    app.installEventFilter(&paintCounter);

    page->m_isStreaming = true;
    const QString args = QStringLiteral(
        R"({"instance_path":"D:/BlockBox/instances/MechanicalAge","lines":200})");
    const QString largeArgs = QStringLiteral(
        R"({"instance_path":"D:/BlockBox/instances/MechanicalAge","files":["a.jar","b.jar","c.jar","d.jar","e.jar","f.jar","g.jar","h.jar","i.jar","j.jar"],"note":"批量禁用前请确认列表完整"})");
    Stat startCall, startPump, finishCall, finishPump, startTotal, finishTotal;
    const int toolSteps = 30;
    for (int i = 0; i < toolSteps; ++i)
    {
        const bool large = (i % 3 == 0);
        const QString name = large ? QStringLiteral("manage_mods")
                                   : QStringLiteral("read_game_log");
        const QString &toolArgs = large ? largeArgs : args;

        const bool paintedStep = (i == 15);
        if (paintedStep)
            paintCounter.reset();

        QElapsedTimer t;
        t.start();
        page->onAgentToolCallStarted(name, toolArgs);
        const double startCallMs = t.nsecsElapsed() / 1e6;
        startCall.add(startCallMs);
        t.restart();
        pump();
        const double startPumpMs = t.nsecsElapsed() / 1e6;
        startPump.add(startPumpMs);
        startTotal.add(startCallMs + startPumpMs);

        t.restart();
        page->onAgentToolCallFinished(name,
                                     QStringLiteral("latest.log 末尾 200 行，含 1 条 Mixin 错误。"),
                                     830, true);
        const double finishCallMs = t.nsecsElapsed() / 1e6;
        finishCall.add(finishCallMs);
        t.restart();
        pump();
        const double finishPumpMs = t.nsecsElapsed() / 1e6;
        finishPump.add(finishPumpMs);
        finishTotal.add(finishCallMs + finishPumpMs);

        if (paintedStep)
        {
            QList<QPair<QString, qint64>> keys;
            for (auto it = paintCounter.areaByKey.constBegin(); it != paintCounter.areaByKey.constEnd(); ++it)
                keys.append(qMakePair(it.key(), it.value()));
            std::sort(keys.begin(), keys.end(),
                      [](const QPair<QString, qint64> &a, const QPair<QString, qint64> &b) { return a.second > b.second; });
            printf("step15 paintEvents=%d topKeys:", paintCounter.total);
            for (int k = 0; k < qMin(5, keys.size()); ++k)
                printf(" %s=%lld", qPrintable(keys.at(k).first), (long long)keys.at(k).second);
            printf("\n");

            QList<QPair<QObject *, qint64>> ptrs;
            for (auto it = paintCounter.areaByPtr.constBegin(); it != paintCounter.areaByPtr.constEnd(); ++it)
                ptrs.append(qMakePair(it.key(), it.value()));
            std::sort(ptrs.begin(), ptrs.end(),
                      [](const QPair<QObject *, qint64> &a, const QPair<QObject *, qint64> &b) { return a.second > b.second; });
            for (int k = 0; k < qMin(5, ptrs.size()); ++k)
                printf("step15 topWidget %d: %s area=%lld\n", k,
                       qPrintable(paintCounter.describe(qobject_cast<QWidget *>(ptrs.at(k).first))),
                       (long long)ptrs.at(k).second);
        }
    }
    printf("tool_start total avg=%.2fms max=%.2fms | call avg=%.2fms max=%.2fms | pump avg=%.2fms max=%.2fms\n",
           startTotal.avg(), startTotal.max, startCall.avg(), startCall.max,
           startPump.avg(), startPump.max);
    printf("tool_finish total avg=%.2fms max=%.2fms | call avg=%.2fms max=%.2fms | pump avg=%.2fms max=%.2fms\n",
           finishTotal.avg(), finishTotal.max, finishCall.avg(), finishCall.max,
           finishPump.avg(), finishPump.max);

    // ---- 2) 任务清单反复刷新 ----
    QList<AgentTask> tasks;
    for (int i = 0; i < 8; ++i)
        tasks << AgentTask{QString::number(i + 1),
                           QStringLiteral("第 %1 项任务：检查实例、日志与模组兼容性").arg(i + 1),
                           QStringLiteral("pending"), QStringLiteral("medium")};
    Stat taskStat;
    for (int round = 0; round < 30; ++round)
    {
        for (int i = 0; i < tasks.size(); ++i)
            tasks[i].status = (i <= round % tasks.size()) ? QStringLiteral("completed")
                                                           : QStringLiteral("pending");
        QElapsedTimer t;
        t.start();
        page->onTaskListUpdated(tasks);
        pump();
        taskStat.add(t.nsecsElapsed() / 1e6);
    }
    printf("task_list_update avg=%.2fms max=%.2fms (n=%d)\n",
           taskStat.avg(), taskStat.max, taskStat.n);

    // ---- 3) 长回答流式收尾：切回 Markdown 标签并完成排版 ----
    page->onAgentToolCallFinished(QStringLiteral("read_game_log"), QStringLiteral("done"), 100, true);
    const QString longText = longMarkdown(30000);
    QElapsedTimer streamTimer;
    streamTimer.start();
    {
        const int chunk = 40;
        for (int pos = 0; pos < longText.size(); pos += chunk)
        {
            page->onStreamContent(longText.mid(pos, chunk));
            if (pos == chunk)
                pump(); // 让流式气泡/正文标签先进入布局，拿到真实宽度
        }
    }
    // 可选：先预热 Markdown→HTML 缓存，用来把「HTML 转换」与「切换/排版」拆开看
    double warmMs = -1;
    if (qEnvironmentVariableIntValue("PROBE_WARM"))
    {
        QElapsedTimer warmTimer;
        warmTimer.start();
        const QString html = AiMarkdownStyle::toRichText(
            longText, false, false, QColor(ThemeManager::instance()->currentThemeColor()));
        warmMs = warmTimer.nsecsElapsed() / 1e6;
        Q_UNUSED(html);
    }

    // 模拟节流刷新已经把正文写进编辑器，再测「收尾切到 Markdown」这一步本身
    const double feedMs = streamTimer.nsecsElapsed() / 1e6;
    QElapsedTimer flushTimer;
    flushTimer.start();
    page->appendStreamText(page->m_currentContentEdit, longText, page->m_streamFlushedLen);
    const double flushMs = flushTimer.nsecsElapsed() / 1e6;
    QElapsedTimer feedPumpTimer;
    feedPumpTimer.start();
    pump();
    const double feedPumpMs = feedPumpTimer.nsecsElapsed() / 1e6;
    QElapsedTimer finTimer;
    finTimer.start();
    double splitAppendMs = -1, splitHideMs = -1, splitApplyMs = -1, splitShowMs = -1;
    if (qEnvironmentVariableIntValue("PROBE_SPLIT") && page->m_currentContentEdit
        && page->m_currentContentLabel)
    {
        page->appendStreamText(page->m_currentContentEdit, longText, page->m_streamFlushedLen);
        splitAppendMs = finTimer.nsecsElapsed() / 1e6;
        finTimer.restart();
        page->m_currentContentEdit->hide();
        splitHideMs = finTimer.nsecsElapsed() / 1e6;
        finTimer.restart();
        page->m_currentContentLabel->setMinimumHeight(0);
        page->m_currentContentLabel->setMaximumHeight(QWIDGETSIZE_MAX);
        const double splitUnclampMs = finTimer.nsecsElapsed() / 1e6;
        finTimer.restart();
        AiMarkdownStyle::applyToLabel(page->m_currentContentLabel, longText, false, false,
                                      QColor(ThemeManager::instance()->currentThemeColor()));
        splitApplyMs = finTimer.nsecsElapsed() / 1e6;
        finTimer.restart();
        const int labelW = page->m_currentContentLabel->width();
        const int labelHfw = page->m_currentContentLabel->heightForWidth(labelW > 0 ? labelW : 900);
        const double splitHfwMs = finTimer.nsecsElapsed() / 1e6;
        finTimer.restart();
        printf("split_label_state hidden=%d visible=%d h=%d maxH=%d width=%d\n",
               int(page->m_currentContentLabel->isHidden()),
               int(page->m_currentContentLabel->isVisible()),
               page->m_currentContentLabel->height(),
               page->m_currentContentLabel->maximumHeight(),
               page->m_currentContentLabel->width());
        if (page->m_currentContentLabel->isHidden())
            page->m_currentContentLabel->show();
        splitShowMs = finTimer.nsecsElapsed() / 1e6;
        printf("split_finalize append=%.2fms hide=%.2fms unclamp=%.2fms applyToLabel=%.2fms "
               "labelW=%d heightForWidth=%.2fms(h=%d) show=%.2fms\n",
               splitAppendMs, splitHideMs, splitUnclampMs, splitApplyMs, labelW, splitHfwMs, labelHfw, splitShowMs);
    }
    else
    {
        page->finalizeStreamWidgets();
    }
    const double finalizeCallMs = finTimer.nsecsElapsed() / 1e6;
    finTimer.restart();
    pump();
    const double finalizePumpMs = finTimer.nsecsElapsed() / 1e6;
    printf("stream_feed_total=%.2fms (chars=%d) flush_edit=%.2fms feed_pump=%.2fms warm_html=%.2fms finalize_call=%.2fms finalize_pump=%.2fms\n",
           feedMs, int(longText.size()), flushMs, feedPumpMs, warmMs, finalizeCallMs, finalizePumpMs);

    // ---- 4) 历史对话重建：旧的一次性全量重建 vs 新的分帧补齐 ----
    {
        QList<ChatMessage> history;
        for (int i = 0; i < 60; ++i)
        {
            ChatMessage m;
            m.role = (i % 2 == 0) ? QStringLiteral("user") : QStringLiteral("assistant");
            m.content = (i % 2 == 0)
                ? QStringLiteral("请继续处理第 %1 个问题，并告诉我最新结论。").arg(i)
                : QStringLiteral("已完成第 %1 步：检查了实例、日志与模组，暂未发现新的冲突。"
                                 "这一步还需要继续核对若干配置文件，确保版本与加载器匹配。").arg(i);
            if (i % 4 == 1)
            {
                // 每 4 条消息带 4 个工具调用，模拟工作模式下的真实历史
                for (int t = 0; t < 4; ++t)
                {
                    AgentToolCall tc;
                    tc.name = QStringLiteral("read_game_log");
                    tc.arguments = QStringLiteral("{\"instance_path\":\"D:/inst\",\"lines\":200}");
                    tc.resultSummary = QStringLiteral("日志末尾 200 行");
                    tc.result = QStringLiteral("latest.log 末尾 200 行，含 1 条 Mixin 错误。");
                    tc.durationMs = 830 + t;
                    tc.success = true;
                    m.toolCalls.append(tc);
                }
            }
            history.append(m);
        }
        page->m_conversations[0].messages = history;
        page->m_currentConvIndex = 0;

        page->clearMessageArea();
        QElapsedTimer syncTimer;
        syncTimer.start();
        for (const ChatMessage &m : page->m_conversations[0].messages)
            page->addMessageBubble(m);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::LayoutRequest);
        pump();
        printf("history_sync_rebuild n=%d cost=%.1fms\n",
               int(history.size()), syncTimer.nsecsElapsed() / 1e6);

        page->clearMessageArea();
        QElapsedTimer progTimer;
        progTimer.start();
        page->startProgressiveHistoryRender();
        const double firstScreenMs = progTimer.nsecsElapsed() / 1e6;
        double eventLoopMs = 0;
        QElapsedTimer deadline;
        deadline.start();
        while (page->m_historyRenderNext >= 0 && deadline.elapsed() < 15000)
        {
            QElapsedTimer e;
            e.start();
            QCoreApplication::processEvents(QEventLoop::AllEvents, 5);
            eventLoopMs += e.nsecsElapsed() / 1e6;
        }
        const double totalMs = progTimer.nsecsElapsed() / 1e6;
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        pump();
        const int bubbles = page->findChildren<QFrame *>(QStringLiteral("aiChatAiBubble")).size();
        const int steps = page->findChildren<QWidget *>(QStringLiteral("agentStepsContainer")).size();
        printf("history_progressive n=%d firstScreen=%.1fms total=%.1fms eventLoop=%.1fms "
               "aiBubbles=%d steps=%d expectSteps=%d\n",
               int(history.size()), firstScreenMs, totalMs, eventLoopMs,
               bubbles, steps, 15);
    }

    // ---- 5) 保存对话在主线程上的代价（现在应只有快照+派发） ----
    {
        Stat saveStat;
        for (int i = 0; i < 10; ++i)
        {
            QElapsedTimer t;
            t.start();
            page->doSaveConversations();
            saveStat.add(t.nsecsElapsed() / 1e6);
            QThread::msleep(30);
        }
        printf("save_dispatch avg=%.2fms max=%.2fms (n=%d)\n",
               saveStat.avg(), saveStat.max, saveStat.n);
    }

    printf("WORK-PERF-PROBE-DONE\n");
    host->close();
    return 0;
}
