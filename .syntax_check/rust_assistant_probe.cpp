// 临时视觉探针：真实 RustInstanceAssistantWindow + 真实 style.qss，截图检查 450px 小窗版式
#include <QAbstractButton>
#include <QApplication>
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFrame>
#include <QLabel>
#include <QPushButton>
#include <QTextStream>
#include <QThread>

#include "components/RustInstanceAssistantWindow.h"
#include "pages/RustInstanceAssistantContentPage.h"
#include "pages/settings/RustInstanceSettingsPage.h"
#include "utils/ThemeManager.h"
#include "utils/horizon/HorizonInstanceManager.h"
#include "utils/horizon/HorizonPaths.h"

static void pump(int ms)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < ms)
        QApplication::processEvents(QEventLoop::AllEvents, 20);
}

static void makeFile(const QString &path, qint64 bytes)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return;
    if (bytes > 0)
        file.write(QByteArray(static_cast<int>(qMin<qint64>(bytes, 64 * 1024)), 'x'));
    file.close();
}

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("BlockBox"));
    QApplication::setApplicationName(QStringLiteral("BlockBoxProbe"));
    QApplication::setStyle(QStringLiteral("Fusion"));

    const QString outDir = QStringLiteral("D:/BlockBox/C-BlockBox/.syntax_check/probe_shots");
    QDir().mkpath(outDir);

    HorizonPaths::ensureBaseDirs();
    HorizonInstanceManager *manager = HorizonInstanceManager::instance();
    const HorizonInstance inst = manager->createInstance(QStringLiteral("测试用 Rust 实例"), QString());
    const QString id = inst.id;
    manager->setInstanceIcon(id, QString());
    manager->setLaunchOptions(id, QStringLiteral("play.example.com:25565"),
                              QStringLiteral("--demo"), true, true);
    manager->markLaunched(id);
    manager->setActiveInstanceId(id);

    const QString saves = HorizonPaths::savesDir(id);
    QDir().mkpath(saves + QStringLiteral("/我的世界/region"));
    QDir().mkpath(saves + QStringLiteral("/Hardcore 长期生存存档/region"));
    makeFile(saves + QStringLiteral("/我的世界/level.dat"), 2048);

    const QString mods = HorizonPaths::modsDir(id);
    makeFile(mods + QStringLiteral("/Sodium 超长名字测试模组 0.6.1 for Minecraft 26.3.jar"), 1024 * 512);
    makeFile(mods + QStringLiteral("/Lithium-Old-Version.jar.disabled"), 1024 * 128);
    makeFile(mods + QStringLiteral("/Iris-Shaders-1.8.0.jar"), 1024 * 96);
    makeFile(HorizonPaths::resourcePacksDir(id) + QStringLiteral("/Faithful 32x.zip"), 1024 * 768);
    makeFile(HorizonPaths::resourcePacksDir(id) + QStringLiteral("/Fresh Animations.zip"), 1024 * 256);
    makeFile(HorizonPaths::shaderPacksDir(id) + QStringLiteral("/Complementary Reimagined.zip"), 1024 * 600);
    makeFile(HorizonPaths::datapacksDir(id) + QStringLiteral("/Terralith 数据包.zip"), 1024 * 400);
    makeFile(HorizonPaths::screenshotsDir(id) + QStringLiteral("/2026-12-25_20.00.00.png"), 1024 * 300);

    auto shootWindow = [&](const QString &suffix) {
        RustInstanceAssistantWindow w;
        w.setAttribute(Qt::WA_DontShowOnScreen, true);
        w.setInstanceId(id);
        w.show();
        pump(500);
        if (auto *lb = w.findChild<QPushButton *>(QStringLiteral("rustAssistantLaunchBtn"))) {
            QTextStream(stdout) << "launch enabled=" << lb->isEnabled() << " text=" << lb->text()
                                << " geom=" << lb->geometry().width() << "x"
                                << lb->geometry().height() << " visible=" << lb->isVisible()
                                << Qt::endl;
            QTextStream(stdout) << "token test: "
                                << ThemeManager::instance()->resolveTokens(QStringLiteral("background: @PRIMARY@;"))
                                << Qt::endl;
            if (auto *homePage = qobject_cast<QWidget *>(lb->parentWidget()->parentWidget())) {
                const QString css = homePage->styleSheet();
                const int at = css.indexOf(QStringLiteral("rustAssistantLaunchBtn"));
                QTextStream(stdout) << "home css snippet: " << css.mid(at, 180) << Qt::endl;
            }
            lb->grab().save(outDir + QStringLiteral("/btn") + suffix + QStringLiteral(".png"));
        } else {
            QTextStream(stdout) << "launch button not found" << Qt::endl;
        }

        auto shoot = [&](const QString &name) {
            const QString path = outDir + QLatin1Char('/') + name + suffix + QStringLiteral(".png");
            if (w.grab().save(path))
                QTextStream(stdout) << "saved " << path << Qt::endl;
            else
                QTextStream(stdout) << "FAILED " << path << Qt::endl;
        };

        shoot(QStringLiteral("assistant_home"));
        auto *content = w.findChild<RustInstanceAssistantContentPage *>();
        w.switchToTab(RustInstanceAssistantWindow::Content);
        pump(120);
        if (content) {
            content->setKind(RustInstanceAssistantContentPage::Mods);
            pump(150);
            shoot(QStringLiteral("assistant_content_mods"));
            content->setKind(RustInstanceAssistantContentPage::Saves);
            pump(150);
            shoot(QStringLiteral("assistant_content_saves"));
            content->setKind(RustInstanceAssistantContentPage::Screenshots);
            pump(120);
        }
        w.switchToTab(RustInstanceAssistantWindow::Logs);
        pump(120);
        shoot(QStringLiteral("assistant_logs"));
        w.switchToTab(RustInstanceAssistantWindow::Settings);
        pump(200);
        shoot(QStringLiteral("assistant_settings"));
        if (suffix == QLatin1String("_light")) {
            if (auto *sp = w.findChild<RustInstanceSettingsPage *>()) {
                int rowIdx = 0;
                for (QFrame *row : sp->findChildren<QFrame *>(QStringLiteral("settingRow"))) {
                    if (++rowIdx > 2)
                        break;
                    QTextStream(stdout) << "ROW " << rowIdx << " geom=" << row->geometry().x() << ","
                                        << row->geometry().y() << " " << row->geometry().width() << "x"
                                        << row->geometry().height() << Qt::endl;
                    for (QWidget *child : row->findChildren<QWidget *>(QString(), Qt::FindDirectChildrenOnly)) {
                        QString text;
                        if (auto *label = qobject_cast<QLabel *>(child))
                            text = label->text();
                        else if (auto *button = qobject_cast<QAbstractButton *>(child))
                            text = button->text();
                        QTextStream(stdout) << "  child " << child->metaObject()->className()
                                            << " name=" << child->objectName() << " text=" << text
                                            << " geom=" << child->geometry().x() << ","
                                            << child->geometry().y() << " "
                                            << child->geometry().width() << "x"
                                            << child->geometry().height() << Qt::endl;
                    }
                }
            }
        }
        w.switchToTab(RustInstanceAssistantWindow::AiChat);
        pump(200);
        shoot(QStringLiteral("assistant_ai"));
        w.close();
        pump(60);
    };

    ThemeManager::setTheme(&app, ThemeManager::LightTheme);
    QTextStream(stdout) << "iconPath before light: " << manager->instanceById(id).iconPath << Qt::endl;
    shootWindow(QStringLiteral("_light"));
    QTextStream(stdout) << "iconPath after light: " << manager->instanceById(id).iconPath << Qt::endl;
    ThemeManager::setTheme(&app, ThemeManager::DarkTheme);
    shootWindow(QStringLiteral("_dark"));
    QTextStream(stdout) << "iconPath after dark: " << manager->instanceById(id).iconPath << Qt::endl;

    // 清理探针自己建的实例，避免反复跑时越积越多
    manager->removeInstance(id);
    return 0;
}
