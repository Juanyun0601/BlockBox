/**
 * @file   settings_experimental_probe.cpp
 * @brief  实验性内容探针：顶栏版本入口常驻，不需要在设置页手动开启
 *
 * 链接主程序全部目标文件（仅替换 main.cpp），构建真实 MainWindow：
 *   1. 旧实验开关都写成关闭时，顶栏仍直接显示版本切换入口；
 *   2. 进入 设置 > 高级设置，确认「实验性内容」卡片里不再有基岩版 / Rust 版开关；
 *   3. 其余实验项（存档地图立体视图）保持不变。
 */

#include "mainwindow.h"

#include <QApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QSettings>
#include <QStackedWidget>
#include <QTimer>

#include "components/CollapsibleSectionCard.h"
#include "components/CustomCheckBox.h"
#include "components/TopBar.h"
#include "utils/SettingsManager.h"

#include <cstdio>

namespace {

void stderrMessageHandler(QtMsgType type, const QMessageLogContext &, const QString &msg)
{
    const char *tag = "[info ]";
    if (type == QtWarningMsg) tag = "[warn ]";
    else if (type == QtCriticalMsg || type == QtFatalMsg) tag = "[crit ]";
    fprintf(stderr, "%s %s\n", tag, msg.toLocal8Bit().constData());
    fflush(stderr);
}

bool savePng(QWidget *widget, const QString &path)
{
    if (!widget) return false;
    const QPixmap pm = widget->grab();
    const bool ok = pm.save(path);
    qInfo().noquote() << "[shot]" << path << pm.width() << "x" << pm.height() << (ok ? "ok" : "FAILED");
    return ok;
}

CollapsibleSectionCard *findExperimentalCard(QWidget *page, QString *cardTitles = nullptr)
{
    if (!page) return nullptr;
    CollapsibleSectionCard *found = nullptr;
    for (auto *card : page->findChildren<CollapsibleSectionCard *>()) {
        if (cardTitles) cardTitles->append(card->title());
        if (card->title().contains(QStringLiteral("实验性")))
            found = card;
    }
    return found;
}

} // namespace

int main(int argc, char *argv[])
{
    qInstallMessageHandler(stderrMessageHandler);
    QApplication app(argc, argv);

    SettingsManager *settings = SettingsManager::instance();
    // 旧版本留下的实验开关：都写成关闭，顶栏版本入口也必须照常可用
    QSettings raw("BlockBox", "BlockBox");
    raw.setValue("experimental/bedrock", false);
    raw.setValue("experimental/rust", false);
    raw.sync();

    MainWindow w;
    w.resize(1200, 800);
    w.show();
    QApplication::processEvents();

    TopBar *topBar = w.findChild<TopBar *>();
    QWidget *editionCard = topBar ? topBar->findChild<QWidget *>(QStringLiteral("editionCard")) : nullptr;
    if (!editionCard || !editionCard->isVisible()) {
        qCritical() << "PROBE-FAIL: 顶栏版本切换入口没有显示，即使没有在设置页开启实验开关";
        return 1;
    }
    qInfo() << "topbar edition card visible without settings toggle, edition ="
            << editionCard->property("edition").toString();

    const QString dir = QDir::currentPath();

    QTimer::singleShot(1200, &app, [&w]() {
        QMetaObject::invokeMethod(&w, "onParentNavClicked", Qt::DirectConnection, Q_ARG(int, 2));
        QApplication::processEvents();
    });

    QTimer::singleShot(3000, &app, [&app, &w, topBar, settings, dir]() {
        MainWindow *window = &w;
        QWidget *advancedPage = window->findChild<QWidget *>(QStringLiteral("settingsAdvancedContent"));
        if (!advancedPage) {
            qCritical() << "PROBE-FAIL: settingsAdvancedContent not found";
            app.exit(2);
            return;
        }
        if (auto *stack = window->findChild<QStackedWidget *>(
                QStringLiteral("settingsContentStack")))
            stack->setCurrentIndex(stack->indexOf(advancedPage));
        QApplication::processEvents();

        QString cardTitles;
        CollapsibleSectionCard *card = findExperimentalCard(advancedPage, &cardTitles);
        qInfo().noquote() << "cards on advanced page:" << cardTitles;
        if (!card) {
            qCritical() << "PROBE-FAIL: 实验性内容 card not found";
            app.exit(3);
            return;
        }

        const auto toggles = card->findChildren<CustomCheckBox *>();
        qInfo() << "toggles in experimental card =" << toggles.size()
                << "(expected 1: 存档地图立体视图)";
        if (toggles.size() != 1) {
            qCritical() << "PROBE-FAIL: 基岩版 / Rust 版不应再有需要手动开启的开关";
            app.exit(4);
            return;
        }

        savePng(&w, dir + QStringLiteral("/experimental_page.png"));
        savePng(card, dir + QStringLiteral("/experimental_card.png"));
        savePng(topBar, dir + QStringLiteral("/experimental_topbar.png"));

        qInfo() << "map3d experimental setting still present ="
                << settings->isExperimentalMap3dEnabled();
        qInfo() << "EXPERIMENTAL-PROBE-DONE";
        app.quit();
    });

    return app.exec();
}
