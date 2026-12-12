/**
 * @file   ai_ask_dialog_probe.cpp
 * @brief  AI「向用户提问」弹窗的显示耗时、居中与回填自测
 *
 * 复刻真实调用：emit AiService::userQuestionAsked，量「弹窗何时可见 / 何时画出第一帧」，
 * 检查居中卡片的位置、点选项/输入后的回填是否正确。对照组是 AppMessageBox。
 *
 * 输出：.tmp_ai_ask/out/report.txt 与截图
 */
#include <QApplication>
#include <QDialog>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QFontDatabase>
#include <QLineEdit>
#include <QPushButton>
#include <QScreen>
#include <QStackedWidget>
#include <QTextStream>
#include <QThread>
#include <QTimer>
#include <QWindow>

#include <functional>

#include "components/AiAskUserDialog.h"
#include "components/AppMessageBox.h"
#include "components/InstanceAssistantWindow.h"
#include "pages/AiChatPage.h"
#include "utils/AiService.h"

namespace {

QTextStream *g_out = nullptr;

void logLine(const QString &line)
{
    if (g_out)
    {
        *g_out << line << QLatin1Char('\n');
        g_out->flush();
    }
    std::fprintf(stderr, "%s\n", qUtf8Printable(line));
}

void pump(int rounds = 10)
{
    for (int i = 0; i < rounds; ++i)
        QApplication::processEvents(QEventLoop::AllEvents, 16);
}

void waitMs(int ms)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < ms)
    {
        QApplication::processEvents(QEventLoop::AllEvents, 10);
        QThread::msleep(5);
    }
}

/// 等条件成立，最多 timeoutMs；返回耗时，超时返回 -1
qint64 waitUntil(const std::function<bool()> &pred, int timeoutMs = 3000)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < timeoutMs)
    {
        if (pred())
            return timer.elapsed();
        pump(1);
        QThread::msleep(2);
    }
    return pred() ? timer.elapsed() : -1;
}

void shotScreen(const QString &name)
{
    if (QScreen *screen = QGuiApplication::primaryScreen())
        screen->grabWindow(0).save(QStringLiteral(".tmp_ai_ask/out/%1.png").arg(name));
}

struct AskMeasure
{
    qint64 visibleMs = -1;   ///< emit 之后到弹窗 isVisible
    qint64 exposedMs = -1;   ///< 到窗口真正映射到屏幕
    qint64 paintMs = -1;     ///< 到第一帧事件循环跑完（近似首帧）
    QRect cardGlobal;
    QRect hostGlobal;
    QString answer;
    bool answered = false;
    bool closed = false;
};

QString rectInfo(const QRect &r)
{
    return QStringLiteral("%1,%2 %3x%4").arg(r.x()).arg(r.y()).arg(r.width()).arg(r.height());
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("BlockBox"));

    for (const QString &path : {QStringLiteral("C:/Windows/Fonts/msyh.ttc"),
                                QStringLiteral("C:/Windows/Fonts/msyhbd.ttc")})
        QFontDatabase::addApplicationFont(path);
    QFont probeFont(QStringLiteral("Microsoft YaHei"));
    probeFont.setPixelSize(13);
    app.setFont(probeFont);

    QDir().mkpath(QStringLiteral(".tmp_ai_ask/out"));
    QFile f(QStringLiteral(".tmp_ai_ask/out/report.txt"));
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return 2;
    QTextStream out(&f);
    out.setEncoding(QStringConverter::Utf8);
    g_out = &out;

    logLine(QStringLiteral("=== AI 提问弹窗自测 ==="));

    auto *window = new InstanceAssistantWindow;
    window->resize(1200, 800);
    window->show();
    waitMs(900);
    pump();

    // 切到「AI 助手」标签页，贴近真实使用场景
    if (auto *stack = window->findChild<QStackedWidget *>(QStringLiteral("assistantStackedWidget")))
        stack->setCurrentIndex(1);
    waitMs(600);
    pump();

    auto *page = window->findChild<AiChatPage *>();
    if (!page)
    {
        logLine(QStringLiteral("FATAL: AiChatPage not found"));
        return 2;
    }
    AiService *svc = page->aiService();
    if (!svc)
    {
        logLine(QStringLiteral("FATAL: AiService null"));
        return 2;
    }
    logLine(QStringLiteral("host=%1 page=%2x%3")
                .arg(rectInfo(window->geometry()))
                .arg(page->width()).arg(page->height()));

    QString providedAnswer;
    int providedCount = 0;
    QObject::connect(svc, &AiService::userAnswerProvided, svc,
                     [&](const QString &a) {
                         providedAnswer = a;
                         ++providedCount;
                     });

    const QStringList options{QStringLiteral("选项一：使用 Fabric"),
                              QStringLiteral("选项二：使用 Forge"),
                              QStringLiteral("选项三：先不决定")};

    // ---- 1. 有选项 + 允许自由输入：点第一个选项回答 ----
    for (int round = 1; round <= 3; ++round)
    {
        AskMeasure m;
        providedCount = 0;
        providedAnswer.clear();

        QElapsedTimer t;
        t.start();
        emit svc->userQuestionAsked(QStringLiteral("检测到多个可选的加载器版本，请选择一个："),
                                    options, QString(), true);

        auto *dlg = page->findChild<AiAskUserDialog *>();
        if (!dlg)
        {
            logLine(QStringLiteral("round%1: FAILED 弹窗对象没建出来").arg(round));
            continue;
        }
        m.visibleMs = dlg->isVisible() ? t.elapsed() : waitUntil([dlg]() { return dlg->isVisible(); });
        // 窗口映射到屏幕（真正被合成）才算「看得见」
        m.exposedMs = waitUntil([dlg]() {
            return dlg->windowHandle() && dlg->windowHandle()->isExposed();
        });
        pump(3);
        m.paintMs = t.elapsed();

        if (auto *card = dlg->findChild<QWidget *>(QStringLiteral("aiAskUserCard")))
            m.cardGlobal = QRect(card->mapToGlobal(QPoint(0, 0)), card->size());
        m.hostGlobal = window->geometry();


        // 弹窗自身渲染出来的样子（不受桌面合成影响）
        dlg->grab().save(QStringLiteral(".tmp_ai_ask/out/ask_%1_widget.png").arg(round));
        waitMs(220);
        shotScreen(QStringLiteral("ask_%1").arg(round));

        // 点第一个选项
        QPushButton *firstOpt = nullptr;
        for (QPushButton *b : dlg->findChildren<QPushButton *>(QStringLiteral("aiQuestionOptionBtn")))
        {
            if (!firstOpt || b->text() == options.first())
                firstOpt = b;
        }
        if (firstOpt)
        {
            QElapsedTimer clickTimer;
            clickTimer.start();
            firstOpt->click();
            m.closed = waitUntil([&]() { return providedCount > 0; }) >= 0;
            m.answered = m.closed;
            m.answer = providedAnswer;
            logLine(QStringLiteral("round%1 点击选项耗时=%2ms").arg(round).arg(clickTimer.elapsed()));
        }

        const QPoint cardCenter = m.cardGlobal.isValid() ? m.cardGlobal.center() : QPoint();
        const QPoint hostCenter = m.hostGlobal.center();
        logLine(QStringLiteral(
                    "round%1: visible=%2ms exposed=%3ms paint=%4ms card=%5 host=%6 centerDelta=(%7,%8) "
                    "answer=\"%9\" provided=%10 dialogLeft=%11")
                    .arg(round).arg(m.visibleMs).arg(m.exposedMs).arg(m.paintMs)
                    .arg(rectInfo(m.cardGlobal), rectInfo(m.hostGlobal))
                    .arg(cardCenter.x() - hostCenter.x()).arg(cardCenter.y() - hostCenter.y())
                    .arg(m.answer).arg(providedCount)
                    .arg(page->findChild<AiAskUserDialog *>() ? "yes" : "no"));
        waitMs(180);
    }

    // ---- 2. 只有输入框：输入文本后点确定 ----
    {
        providedCount = 0;
        providedAnswer.clear();
        QElapsedTimer t;
        t.start();
        emit svc->userQuestionAsked(QStringLiteral("请输入要创建的实例名称："), QStringList(),
                                    QStringLiteral("新建实例"), false);
        auto *dlg = page->findChild<AiAskUserDialog *>();
        const qint64 visibleMs = dlg && dlg->isVisible() ? t.elapsed() : -1;
        pump(3);
        waitMs(250);
        if (dlg)
            dlg->grab().save(QStringLiteral(".tmp_ai_ask/out/ask_input_widget.png"));
        shotScreen(QStringLiteral("ask_input"));
        QString inputText;
        if (dlg)
        {
            if (auto *edit = dlg->findChild<QLineEdit *>(QStringLiteral("aiQuestionInput")))
            {
                edit->setText(QStringLiteral("我的整合包"));
                inputText = edit->text();
            }
            if (auto *ok = dlg->findChild<QPushButton *>(QStringLiteral("aiQuestionConfirmBtn")))
                ok->click();
        }
        const bool got = waitUntil([&]() { return providedCount > 0; }) >= 0;
        logLine(QStringLiteral("input: visible=%1ms 输入=\"%2\" answered=%3 answer=\"%4\" provided=%5")
                    .arg(visibleMs).arg(inputText)
                    .arg(got ? "yes" : "no").arg(providedAnswer).arg(providedCount));
        waitMs(180);
    }

    // ---- 3. 取消（点取消按钮）应回填空答案 ----
    {
        providedCount = 0;
        providedAnswer = QStringLiteral("<none>");
        emit svc->userQuestionAsked(QStringLiteral("要不要现在开始下载？"), options, QString(), false);
        auto *dlg = page->findChild<AiAskUserDialog *>();
        pump(2);
        if (dlg)
        {
            if (auto *cancel = dlg->findChild<QPushButton *>(QStringLiteral("aiQuestionCancelBtn")))
                cancel->click();
        }
        waitUntil([&]() { return providedCount > 0; });
        logLine(QStringLiteral("cancel: answer=\"%1\" provided=%2 dialogLeft=%3")
                    .arg(providedAnswer).arg(providedCount)
                    .arg(page->findChild<AiAskUserDialog *>() ? "yes" : "no"));
        waitMs(180);
    }

    // ---- 4. 重复提问：上一个会被按取消收尾，不会叠两个遮罩 ----
    {
        providedCount = 0;
        emit svc->userQuestionAsked(QStringLiteral("第一个问题？"), options, QString(), false);
        pump(2);
        emit svc->userQuestionAsked(QStringLiteral("第二个问题？"), options, QString(), false);
        pump(2);
        int dialogs = page->findChildren<AiAskUserDialog *>().size();
        int visible = 0;
        for (AiAskUserDialog *d : page->findChildren<AiAskUserDialog *>())
            if (d->isVisible())
                ++visible;
        logLine(QStringLiteral("repeat: dialogs=%1 visible=%2 provided=%3")
                    .arg(dialogs).arg(visible).arg(providedCount));
        if (auto *dlg = page->findChild<AiAskUserDialog *>())
            dlg->reject();
        waitMs(180);
    }

    // ---- 5. 对照组：AppMessageBox（阻塞式居中弹窗） ----
    for (int i = 1; i <= 2; ++i)
    {
        QElapsedTimer t;
        t.start();
        qint64 visibleMs = -1;
        QTimer poll;
        poll.setInterval(1);
        bool found = false;
        QObject::connect(&poll, &QTimer::timeout, [&]() {
            for (QWidget *w : QApplication::topLevelWidgets())
            {
                auto *d = qobject_cast<QDialog *>(w);
                if (d && d->isVisible() && !qobject_cast<AiAskUserDialog *>(d))
                {
                    if (visibleMs < 0)
                        visibleMs = t.elapsed();
                    found = true;
                    break;
                }
            }
            if (found)
                QTimer::singleShot(0, []() {
                    for (QWidget *w : QApplication::topLevelWidgets())
                        if (auto *d = qobject_cast<QDialog *>(w); d && d->isVisible())
                        {
                            d->reject();
                            break;
                        }
                });
        });
        poll.start();
        AppMessageBox::information(window, QStringLiteral("基准"), QStringLiteral("对照组弹窗"));
        poll.stop();
        logLine(QStringLiteral("AppMessageBox#%1: visible=%2ms total=%3ms")
                    .arg(i).arg(visibleMs).arg(t.elapsed()));
        waitMs(180);
    }

    logLine(QStringLiteral("=== done ==="));
    f.close();
    window->close();
    QTimer::singleShot(50, &app, &QCoreApplication::quit);
    return app.exec();
}
