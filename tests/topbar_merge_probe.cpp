/**
 * @file   topbar_merge_probe.cpp
 * @brief  顶栏账户卡片合并探针（不参与主程序构建）
 *
 * 验证「账户卡片」与「系统消息 / 聊天」快捷区已经合并成一张卡片：
 *  - 账户卡片内包含 forumQuickSection，通知与聊天按钮都在卡片范围内；
 *  - 不再存在独立的 forumQuickCard；
 *  - 去掉独立卡片后整体更紧凑，且账户名、两个按钮可见；
 *  - 分别渲染浅色 / 深色顶栏截图，便于人工查看。
 */

#include "components/TopBar.h"
#include "utils/ThemeManager.h"

#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFontDatabase>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QThread>
#include <QWidget>

#include <cstdio>

namespace {

int g_failures = 0;

void check(bool ok, const QString &what, const QString &detail = QString())
{
    if (ok) {
        qInfo().noquote() << QStringLiteral("  [PASS] %1").arg(what);
    } else {
        ++g_failures;
        qInfo().noquote() << QStringLiteral("  [FAIL] %1%2")
                             .arg(what,
                                  detail.isEmpty() ? QString() : QStringLiteral(" — ") + detail);
    }
}

void settle(int ms = 300)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < ms) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 40);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QThread::msleep(15);
    }
}

void savePng(QWidget *w, const QString &path)
{
    const bool ok = w->grab().save(path);
    qInfo().noquote() << QStringLiteral("  [shot] %1 (%2)").arg(path, ok ? "ok" : "failed");
    if (!ok)
        ++g_failures;
}

QString rectText(const QRect &r)
{
    return QStringLiteral("%1,%2 %3x%4").arg(r.x()).arg(r.y()).arg(r.width()).arg(r.height());
}

} // namespace

int main(int argc, char **argv)
{
    QApplication app(argc, argv);

    const QString fontFile = QStringLiteral("C:/Windows/Fonts/msyh.ttc");
    if (QFile::exists(fontFile)) {
        const int fontId = QFontDatabase::addApplicationFont(fontFile);
        const QStringList families = QFontDatabase::applicationFontFamilies(fontId);
        if (!families.isEmpty())
            app.setFont(QFont(families.first(), 9));
    }

    QTemporaryDir temp;
    if (!temp.isValid())
        return 2;

    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, temp.path() + "/settings");

    ThemeManager::instance()->loadTheme(ThemeManager::LightTheme);

    QWidget window;
    window.setObjectName("topBarMergeProbeWindow");
    window.setStyleSheet(QStringLiteral("QWidget#topBarMergeProbeWindow { background: #dfe5ee; }"));
    window.resize(1000, 56);

    TopBar *bar = new TopBar(&window);
    bar->setGeometry(0, 0, 1000, 56);
    bar->setAccountName(QStringLiteral("探针玩家"));
    bar->setAccountAvatarPlaceholder(QStringLiteral("探针玩家"));

    window.show();
    settle(500);

    QWidget *accountCard = bar->findChild<QWidget *>(QStringLiteral("accountCard"));
    QWidget *section = bar->findChild<QWidget *>(QStringLiteral("forumQuickSection"));
    QPushButton *notify = bar->findChild<QPushButton *>(QStringLiteral("forumNotifyButton"));
    QPushButton *chat = bar->findChild<QPushButton *>(QStringLiteral("forumChatButton"));
    QWidget *oldForumCard = bar->findChild<QWidget *>(QStringLiteral("forumQuickCard"));

    check(accountCard != nullptr, QStringLiteral("找到账户卡片"));
    check(section != nullptr, QStringLiteral("找到快捷区"));
    check(notify != nullptr && chat != nullptr, QStringLiteral("找到通知与聊天按钮"));
    check(oldForumCard == nullptr, QStringLiteral("不再存在独立的 forumQuickCard"));

    if (!accountCard || !section || !notify || !chat)
        return 1;

    check(section->parentWidget() == accountCard, QStringLiteral("快捷区位于账户卡片内部"),
          QStringLiteral("parent=%1").arg(section->parentWidget() ? section->parentWidget()->objectName() : QStringLiteral("<null>")));

    const QRect cardRect = accountCard->rect();
    const QRect notifyRect(notify->mapTo(accountCard, QPoint(0, 0)), notify->size());
    const QRect chatRect(chat->mapTo(accountCard, QPoint(0, 0)), chat->size());
    check(cardRect.contains(notifyRect), QStringLiteral("通知按钮在账户卡片范围内"),
          QStringLiteral("card=%1 notify=%2").arg(rectText(cardRect), rectText(notifyRect)));
    check(cardRect.contains(chatRect), QStringLiteral("聊天按钮在账户卡片范围内"),
          QStringLiteral("card=%1 chat=%2").arg(rectText(cardRect), rectText(chatRect)));
    check(notify->isVisible() && chat->isVisible(), QStringLiteral("通知与聊天按钮可见"));
    check(accountCard->height() == 40, QStringLiteral("账户卡片高度仍为 40"), QStringLiteral("height=%1").arg(accountCard->height()));
    check(accountCard->findChild<QPushButton *>(QStringLiteral("forumNotifyButton")) == notify
              && accountCard->findChild<QPushButton *>(QStringLiteral("forumChatButton")) == chat,
          QStringLiteral("按钮归属合并后的账户卡片"));

    qInfo().noquote() << QStringLiteral("  [geom] accountCard=%1 section=%2 notify=%3 chat=%4")
                             .arg(rectText(accountCard->geometry()), rectText(section->geometry()),
                                  rectText(notifyRect), rectText(chatRect));

    savePng(bar, QDir::currentPath() + QStringLiteral("/probe_out/topbar_merge_light.png"));

    ThemeManager::instance()->loadTheme(ThemeManager::DarkTheme);
    settle(400);
    savePng(bar, QDir::currentPath() + QStringLiteral("/probe_out/topbar_merge_dark.png"));

    qInfo().noquote() << (g_failures == 0 ? QStringLiteral("PROBE RESULT: PASS")
                                         : QStringLiteral("PROBE RESULT: FAIL"));
    return g_failures == 0 ? 0 : 1;
}
