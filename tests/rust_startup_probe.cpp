/**
 * @file   rust_startup_probe.cpp
 * @brief  探针：上次停在 Rust 版时重启，顶栏/首页显示的是哪个“当前实例”
 *
 * 构造真实 MainWindow，读取顶栏游戏卡与首页经典启动面板上的实例名，
 * 确认 Rust 版启动后不会被 Java 版的 current_instance.txt 覆盖。
 */

#include "mainwindow.h"

#include <QApplication>
#include <QDebug>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QSettings>
#include <QTimer>

#include "platform.h"
#include "utils/SettingsManager.h"
#include "utils/horizon/HorizonPaths.h"

#include <cstdio>

namespace {

void spin(int ms)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < ms)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 30);
}

void writeText(const QString &path, const QByteArray &data)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        file.write(data);
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    const QString edition = argc > 1 ? QString::fromLatin1(argv[1]) : QStringLiteral("rust");

    // 备份并在结束时恢复本机注册表里的启动器设置，别把开发机设置改坏
    QSettings raw("BlockBox", "BlockBox");
    const QString oldEdition = raw.value("edition/current").toString();
    const QVariant oldLastInstance = raw.value("horizon/lastInstance");

    const QString dataDir = Platform::getDataDirectory();
    qInfo() << "dataDir =" << dataDir;

    // Java 版上次停留的实例
    const QString javaDir = dataDir + "/.minecraft/versions/JAVA-PROBE-INSTANCE";
    QDir().mkpath(javaDir);
    writeText(javaDir + "/JAVA-PROBE-INSTANCE.json",
              QByteArrayLiteral("{\"id\":\"JAVA-PROBE-INSTANCE\",\"type\":\"release\"}"));
    writeText(dataDir + "/current_instance.txt", javaDir.toUtf8());

    // Rust 版实例
    const QString rustId = QStringLiteral("rust-probe-1");
    const QString rustName = QStringLiteral("RustProbeA");
    QDir().mkpath(HorizonPaths::instanceDir(rustId));
    QJsonObject inst;
    inst.insert("id", rustId);
    inst.insert("name", rustName);
    inst.insert("tag", "");
    inst.insert("createdAt", "2026-12-18T10:00:00");
    inst.insert("lastPlayed", "2026-12-18T12:00:00");
    QJsonObject meta;
    meta.insert("version", 1);
    meta.insert("activeInstance", rustId);
    meta.insert("instances", QJsonArray{inst});
    writeText(HorizonPaths::metaFile(), QJsonDocument(meta).toJson(QJsonDocument::Indented));

    // 上次停在选择的版本
    raw.setValue("edition/current", edition);
    // 版本切换不再依赖设置页的实验开关，这里故意把旧开关写成关闭
    raw.setValue("experimental/rust", false);
    raw.setValue("experimental/bedrock", false);
    raw.setValue("horizon/lastInstance", rustId);
    raw.sync();

    {
        MainWindow w;
        w.resize(1280, 800);
        w.show();
        spin(1500);

        auto *topLabel = w.findChild<QLabel *>("instanceNameLabel");
        auto *homeLabel = w.findChild<QLabel *>("homeClassicInstanceName");
        auto *editionCard = w.findChild<QWidget *>("editionCard");
        std::printf("edition(property)=%s\n",
                    editionCard ? qUtf8Printable(editionCard->property("edition").toString())
                                : "(missing)");
        std::printf("topbar label text=%s tooltip=%s\n",
                    topLabel ? qUtf8Printable(topLabel->text()) : "(missing)",
                    topLabel ? qUtf8Printable(topLabel->toolTip()) : "");
        std::printf("home label text=%s tooltip=%s\n",
                    homeLabel ? qUtf8Printable(homeLabel->text()) : "(missing)",
                    homeLabel ? qUtf8Printable(homeLabel->toolTip()) : "");
        std::printf("expected rust instance name=%s java instance name=JAVA-PROBE-INSTANCE\n",
                    qUtf8Printable(rustName));
        std::fflush(stdout);
    }

    raw.setValue("edition/current", oldEdition);
    if (oldLastInstance.isValid())
        raw.setValue("horizon/lastInstance", oldLastInstance);
    else
        raw.remove("horizon/lastInstance");
    raw.remove("experimental/rust");
    raw.remove("experimental/bedrock");
    raw.sync();

    return 0;
}
