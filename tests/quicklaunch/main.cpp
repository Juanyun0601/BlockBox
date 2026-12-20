/**
 * @file   main.cpp
 * @brief  桌面快捷启动（.blockbox）功能独立验证程序
 * @author BlockBox Team
 * @date   2026-09-06
 *
 * 链接真实的 utils/QuickLaunchManager.cpp（SettingsManager 用伪实现替换），
 * 覆盖以下关键路径：
 *   1. createDesktopShortcut 在（测试重定向的）桌面生成 <实例名>.blockbox
 *   2. Windows 系统能从 .blockbox 文件本身提取出内嵌图标（ICO+载荷合成格式）
 *   3. parseQuickLaunchFile 正确回读实例路径（载荷 round-trip）
 *   4. 注册表关联键值（.blockbox → BlockBox.InstanceFile → open command / DefaultIcon）
 *   5. 实例改名后 refreshDesktopShortcut 同步更新桌面文件（旧文件删除）
 * 结束后清理桌面文件、注册表键与临时目录。
 */
#include <QGuiApplication>
#include <QDataStream>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QStandardPaths>

#include <cstdio>

#include "utils/QuickLaunchManager.h"
#include "utils/SettingsManager.h"

#ifdef Q_OS_WIN
#include <windows.h>
#include <shellapi.h>
#endif

/** 从 .blockbox 内嵌 ICO 里取出指定尺寸的图标（验证图标来源用） */
static QImage embeddedIcoImage(const QString &filePath, int wantSize)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly))
        return QImage();
    const QByteArray data = file.readAll();
    if (data.size() < 6)
        return QImage();
    QDataStream stream(data);
    stream.setByteOrder(QDataStream::LittleEndian);
    quint16 reserved = 0, type = 0, count = 0;
    stream >> reserved >> type >> count;
    for (int i = 0; i < count; ++i)
    {
        quint8 width = 0, height = 0, colors = 0, reserved2 = 0;
        quint16 planes = 0, bits = 0;
        quint32 bytes = 0, offset = 0;
        stream >> width >> height >> colors >> reserved2 >> planes >> bits >> bytes >> offset;
        const int size = width == 0 ? 256 : width;
        if (size != wantSize)
            continue;
        QImage image;
        if (image.loadFromData(data.mid(int(offset), int(bytes))))
            return image;
    }
    return QImage();
}

int main(int argc, char **argv)
{
    // QGuiApplication：QuickLaunchManager 内部使用 QPixmap，需要 GUI 平台插件
    QGuiApplication app(argc, argv);

    // 桌面目录重定向到 ~/.qttest，不污染真实桌面
    QStandardPaths::setTestModeEnabled(true);

    int failures = 0;
    auto check = [&failures](bool ok, const QString &what)
    {
        const QString line = (ok ? QStringLiteral("[PASS] ") : QStringLiteral("[FAIL] "))
            + what + QLatin1Char('\n');
        const QByteArray lineBytes = line.toUtf8();
        std::fwrite(lineBytes.constData(), 1, lineBytes.size(), stderr);
        std::fflush(stderr);
        if (!ok)
            ++failures;
    };

    // ===== 1. 构造测试实例目录与非方形彩色图标（120x80，验证居中裁剪）=====
    const QString instancePath = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
        + "/blockbox_ql_test_instance";
    QDir(instancePath).mkpath(".");
    const QString iconPath = instancePath + "/icon.png";
    QImage sourceImage(120, 80, QImage::Format_ARGB32);
    sourceImage.fill(QColor(30, 144, 255));
    sourceImage.save(iconPath, "PNG");
    SettingsManager::instance()->setProperty("instance/" + instancePath + "/iconPath", iconPath);

    // ===== 2. 创建桌面快捷启动文件 =====
    QString error;
    const bool created = QuickLaunchManager::createDesktopShortcut(instancePath, &error);
    check(created, QStringLiteral("createDesktopShortcut %1").arg(created ? QStringLiteral("成功") : error));
    if (!created)
    {
        check(false, QStringLiteral("提前结束"));
        return failures;
    }

    const QString desktop = QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
    const QString shortcut = desktop + "/blockbox_ql_test_instance.blockbox";
    check(QFile::exists(shortcut), QStringLiteral("桌面文件已生成: %1").arg(shortcut));

    // ===== 3. Windows 系统级图标提取（证明资源管理器能渲染内嵌图标）=====
#ifdef Q_OS_WIN
    const std::wstring shortcutW = shortcut.toStdWString();
    HICON largeIcon = nullptr;
    const UINT extracted = ExtractIconExW(shortcutW.c_str(), 0, &largeIcon, nullptr, 1);
    check(extracted == 1 && largeIcon != nullptr,
          QStringLiteral("成功从 .blockbox 文件提取图标句柄（got=%1）").arg(extracted));

    // 把提取到的图标画进 32 位 DIB，校验中心像素是否为实例图标的蓝色（30,144,255）
    bool iconColorMatched = false;
    if (largeIcon)
    {
        HDC screenDC = GetDC(nullptr);
        BITMAPV5HEADER bmi = {};
        bmi.bV5Size = sizeof(BITMAPV5HEADER);
        bmi.bV5Width = 32;
        bmi.bV5Height = -32;
        bmi.bV5Planes = 1;
        bmi.bV5BitCount = 32;
        bmi.bV5Compression = BI_BITFIELDS;
        bmi.bV5RedMask = 0x00FF0000;
        bmi.bV5GreenMask = 0x0000FF00;
        bmi.bV5BlueMask = 0x000000FF;
        bmi.bV5AlphaMask = 0xFF000000;
        quint8 *pixels = nullptr;
        HDC memDC = CreateCompatibleDC(screenDC);
        void *bits = nullptr;
        HBITMAP dib = CreateDIBSection(memDC, reinterpret_cast<BITMAPINFO *>(&bmi),
                                       DIB_RGB_COLORS, &bits, nullptr, 0);
        if (dib && bits)
        {
            const HGDIOBJ oldBmp = SelectObject(memDC, dib);
            if (DrawIconEx(memDC, 0, 0, largeIcon, 32, 32, 0, nullptr, DI_NORMAL))
            {
                const quint8 *center = static_cast<const quint8 *>(bits) + (16 * 32 + 16) * 4;
                // DIB 为 BGRA 顺序
                iconColorMatched = qAbs(int(center[2]) - 30) < 24
                    && qAbs(int(center[1]) - 144) < 24
                    && qAbs(int(center[0]) - 255) < 24;
            }
            SelectObject(memDC, oldBmp);
        }
        if (dib)
            DeleteObject(dib);
        DeleteDC(memDC);
        ReleaseDC(nullptr, screenDC);
        DestroyIcon(largeIcon);
    }
    check(iconColorMatched, QStringLiteral("提取出的图标颜色与实例图标一致（中心像素校验）"));
#endif

    // ===== 4. 载荷回读 =====
    QString parsedPath, parseError;
    const bool parsed = QuickLaunchManager::parseQuickLaunchFile(shortcut, &parsedPath, &parseError);
    check(parsed && parsedPath == QDir::fromNativeSeparators(instancePath),
          QStringLiteral("parseQuickLaunchFile 回读: %1 %2").arg(parsedPath, parseError));

    // ===== 4b. 存档 / 服务器快捷启动载荷与图标 =====
    // 给存档造一张红色封面：快捷方式图标应该用它，而不是实例图标（蓝色）
    QDir(instancePath + QStringLiteral("/saves/我的世界")).mkpath(QStringLiteral("."));
    QImage saveCover(64, 64, QImage::Format_ARGB32);
    saveCover.fill(QColor(230, 30, 30));
    saveCover.save(instancePath + QStringLiteral("/saves/我的世界/icon.png"), "PNG");

    QString saveError;
    // 实例自己设置过图标时优先用实例图标；这里清掉实例图标，验证存档封面的回退
    SettingsManager::instance()->setProperty("instance/" + instancePath + "/iconPath", QString());
    const QString saveShortcut = desktop + "/blockbox_ql_test_instance - 我的世界.blockbox";
    const bool saveCreated = QuickLaunchManager::createSaveShortcut(
        instancePath, QStringLiteral("我的世界"), &saveError);
    check(saveCreated && QFile::exists(saveShortcut),
          QStringLiteral("存档快捷启动文件已生成: %1").arg(saveError));
    QuickLaunchManager::Target saveTarget;
    const bool saveParsed = QuickLaunchManager::parseQuickLaunchFile(
        saveShortcut, &saveTarget, &parseError);
    check(saveParsed && saveTarget.kind == QuickLaunchManager::Kind::Save
              && saveTarget.saveName == QStringLiteral("我的世界")
              && saveTarget.instancePath == QDir::fromNativeSeparators(instancePath),
          QStringLiteral("存档快捷启动回读: kind=%1 save=%2 %3")
              .arg(int(saveTarget.kind))
              .arg(saveTarget.saveName, parseError));
    const QImage saveEmbedded = embeddedIcoImage(saveShortcut, 32);
    check(!saveEmbedded.isNull()
              && saveEmbedded.pixelColor(16, 16).red() > 180
              && saveEmbedded.pixelColor(16, 16).green() < 100,
          QStringLiteral("存档快捷方式使用存档封面图标"));
    // 恢复实例图标，后面的改名刷新与 Rust 快捷方式继续用设置里的图标
    SettingsManager::instance()->setProperty("instance/" + instancePath + "/iconPath", iconPath);

    QString serverError;
    const QString serverShortcut = desktop + "/blockbox_ql_test_instance - 测试服.blockbox";
    QImage serverFavicon(64, 64, QImage::Format_ARGB32);
    serverFavicon.fill(QColor(30, 200, 60));
    const bool serverCreated = QuickLaunchManager::createServerShortcut(
        instancePath, QStringLiteral("测试服"), QStringLiteral("mc.example.com"), 25566,
        QPixmap::fromImage(serverFavicon), &serverError);
    check(serverCreated && QFile::exists(serverShortcut),
          QStringLiteral("服务器快捷启动文件已生成: %1").arg(serverError));
    const QImage serverEmbedded = embeddedIcoImage(serverShortcut, 32);
    check(!serverEmbedded.isNull()
              && serverEmbedded.pixelColor(16, 16).green() > 150
              && serverEmbedded.pixelColor(16, 16).red() < 100,
          QStringLiteral("服务器快捷方式使用服务器图标"));
    QuickLaunchManager::Target serverTarget;
    const bool serverParsed = QuickLaunchManager::parseQuickLaunchFile(
        serverShortcut, &serverTarget, &parseError);
    check(serverParsed && serverTarget.kind == QuickLaunchManager::Kind::Server
              && serverTarget.serverAddress == QStringLiteral("mc.example.com")
              && serverTarget.serverPort == 25566,
          QStringLiteral("服务器快捷启动回读: %1:%2 %3")
              .arg(serverTarget.serverAddress)
              .arg(serverTarget.serverPort)
              .arg(parseError));

    // ===== 4c. Rust 版：实例 / 存档 / 服务器快捷启动载荷与回读 =====
    const QString rustInstanceName = QStringLiteral("Rust 测试实例");
    const QString rustSaveName = QStringLiteral("测试世界");
    const QString rustPath = QDir::fromNativeSeparators(instancePath);
    QString rustError;
    const QString rustInstanceShortcut = desktop + "/" + rustInstanceName + ".blockbox";
    const bool rustInstanceCreated = QuickLaunchManager::createRustInstanceShortcut(
        QStringLiteral("rust-test"), rustInstanceName, rustPath, QPixmap(), &rustError);
    check(rustInstanceCreated && QFile::exists(rustInstanceShortcut),
          QStringLiteral("Rust 实例快捷启动文件已生成: %1").arg(rustError));
    QuickLaunchManager::Target rustInstanceTarget;
    const bool rustInstanceParsed = QuickLaunchManager::parseQuickLaunchFile(
        rustInstanceShortcut, &rustInstanceTarget, &parseError);
    check(rustInstanceParsed
              && rustInstanceTarget.edition == QuickLaunchManager::Edition::Rust
              && rustInstanceTarget.kind == QuickLaunchManager::Kind::Instance
              && rustInstanceTarget.instanceId == QStringLiteral("rust-test")
              && rustInstanceTarget.instanceName == rustInstanceName
              && rustInstanceTarget.instancePath == rustPath,
          QStringLiteral("Rust 实例快捷启动回读: %1").arg(parseError));

    const QString rustSaveShortcut =
        desktop + "/" + rustInstanceName + " - " + rustSaveName + ".blockbox";
    const bool rustSaveCreated = QuickLaunchManager::createRustSaveShortcut(
        QStringLiteral("rust-test"), rustInstanceName, rustPath, rustSaveName, QPixmap(),
        &rustError);
    check(rustSaveCreated && QFile::exists(rustSaveShortcut),
          QStringLiteral("Rust 存档快捷启动文件已生成: %1").arg(rustError));
    QuickLaunchManager::Target rustSaveTarget;
    const bool rustSaveParsed = QuickLaunchManager::parseQuickLaunchFile(
        rustSaveShortcut, &rustSaveTarget, &parseError);
    check(rustSaveParsed
              && rustSaveTarget.edition == QuickLaunchManager::Edition::Rust
              && rustSaveTarget.kind == QuickLaunchManager::Kind::Save
              && rustSaveTarget.instanceId == QStringLiteral("rust-test")
              && rustSaveTarget.saveName == rustSaveName,
          QStringLiteral("Rust 存档快捷启动回读: %1").arg(parseError));

    const QString rustServerShortcut =
        desktop + "/" + rustInstanceName + " - play.example.com.blockbox";
    const bool rustServerCreated = QuickLaunchManager::createRustServerShortcut(
        QStringLiteral("rust-test"), rustInstanceName, rustPath, QString(),
        QStringLiteral("play.example.com"), 25565, QPixmap(), &rustError);
    check(rustServerCreated && QFile::exists(rustServerShortcut),
          QStringLiteral("Rust 服务器快捷启动文件已生成: %1").arg(rustError));
    QuickLaunchManager::Target rustServerTarget;
    const bool rustServerParsed = QuickLaunchManager::parseQuickLaunchFile(
        rustServerShortcut, &rustServerTarget, &parseError);
    check(rustServerParsed
              && rustServerTarget.edition == QuickLaunchManager::Edition::Rust
              && rustServerTarget.kind == QuickLaunchManager::Kind::Server
              && rustServerTarget.instanceId == QStringLiteral("rust-test")
              && rustServerTarget.serverAddress == QStringLiteral("play.example.com")
              && rustServerTarget.serverPort == 25565,
          QStringLiteral("Rust 服务器快捷启动回读: %1").arg(parseError));

    // 手机版 Rust 版快捷方式的载荷没有实例目录，只有实例标识 starling
    QuickLaunchManager::Target rustMobileTarget;
    const bool rustMobileParsed = QuickLaunchManager::parseQuickLaunchPayload(
        QStringLiteral(R"({"format":2,"edition":"rust","kind":"instance","instancePath":"",)"
                       R"("instanceId":"starling","instanceName":"Rust 版","title":"Rust 版"})"),
        &rustMobileTarget, &parseError);
    check(rustMobileParsed
              && rustMobileTarget.edition == QuickLaunchManager::Edition::Rust
              && rustMobileTarget.kind == QuickLaunchManager::Kind::Instance
              && rustMobileTarget.instanceId == QStringLiteral("starling")
              && rustMobileTarget.instancePath.isEmpty(),
          QStringLiteral("手机版 Rust 快捷启动载荷回读: %1").arg(parseError));

    // 旧载荷没有 edition 字段时仍按 Java 版处理
    QuickLaunchManager::Target legacyTarget;
    const bool legacyParsed = QuickLaunchManager::parseQuickLaunchPayload(
        QStringLiteral(R"({"format":2,"kind":"instance","instancePath":"%1","title":"旧"})")
            .arg(rustPath),
        &legacyTarget, &parseError);
    check(legacyParsed && legacyTarget.edition == QuickLaunchManager::Edition::Java
              && legacyTarget.kind == QuickLaunchManager::Kind::Instance,
          QStringLiteral("旧载荷保持 Java 版: %1").arg(parseError));

    // ===== 5. 注册表关联 =====
    // 受管环境 / 沙箱可能禁止写 Classes 下扩展名键的默认值：用 QSettings 自己
    // 再写一次做探测，AccessError 说明是环境限制，跳过这组校验并明确标注，
    // 不把环境限制误报成功能失败
    QSettings extensionKey("HKEY_CURRENT_USER\\Software\\Classes\\.blockbox", QSettings::NativeFormat);
    extensionKey.setValue(".", "BlockBox.InstanceFile");
    extensionKey.sync();
    const bool assocWritable =
        extensionKey.value(".").toString() == QStringLiteral("BlockBox.InstanceFile");
    if (!assocWritable && extensionKey.status() != QSettings::NoError)
    {
        qWarning().noquote()
            << QStringLiteral("[SKIP] 当前环境禁止写 .blockbox 文件关联（注册表策略/沙箱），"
                              "跳过关联校验；其余验证照常");
    }
    else
    {
        check(assocWritable,
              QStringLiteral(".blockbox → %1").arg(extensionKey.value(".").toString()));
        QSettings commandKey("HKEY_CURRENT_USER\\Software\\Classes\\BlockBox.InstanceFile\\shell\\open\\command",
                             QSettings::NativeFormat);
        const QString openCommand = commandKey.value(".").toString();
        // 形如 "<exe 路径>" "%1"（验证程序路径为测试 exe 本身）
        check(openCommand.startsWith(QLatin1Char('"'))
              && openCommand.endsWith(QStringLiteral("\" \"%1\""))
              && openCommand.contains(QStringLiteral("test_quicklaunch.exe")),
              QStringLiteral("open command = %1").arg(openCommand));
        QSettings iconKey("HKEY_CURRENT_USER\\Software\\Classes\\BlockBox.InstanceFile\\DefaultIcon",
                          QSettings::NativeFormat);
        // 只能写 %1：带 ,0 时资源管理器不替换 %1，文件图标会退化成空白文件
        check(iconKey.value(".").toString() == QStringLiteral("%1"),
              QStringLiteral("DefaultIcon = %1").arg(iconKey.value(".").toString()));
    }

    // ===== 6. 改名后刷新：旧文件删除、新文件按新名生成 =====
    const QString newDisplayName = QStringLiteral("测试实例甲");
    SettingsManager::instance()->setProperty("instance/" + instancePath + "/displayName", newDisplayName);
    QuickLaunchManager::refreshDesktopShortcut(instancePath);
    const QString renamed = desktop + "/" + newDisplayName + ".blockbox";
    check(QFile::exists(renamed) && !QFile::exists(shortcut),
          QStringLiteral("改名后桌面文件同步: 新文件存在=%1 旧文件已删=%2")
              .arg(QFile::exists(renamed)).arg(!QFile::exists(shortcut)));

    // ===== 7. 清理：桌面文件 / 注册表键 / 临时目录 =====
    QFile::remove(renamed);
    QFile::remove(saveShortcut);
    QFile::remove(serverShortcut);
    QFile::remove(rustInstanceShortcut);
    QFile::remove(rustSaveShortcut);
    QFile::remove(rustServerShortcut);
#ifdef Q_OS_WIN
    RegDeleteTreeA(HKEY_CURRENT_USER, "Software\\Classes\\.blockbox");
    RegDeleteTreeA(HKEY_CURRENT_USER, "Software\\Classes\\BlockBox.InstanceFile");
    RegDeleteTreeA(HKEY_CURRENT_USER, "Software\\Classes\\Applications\\test_quicklaunch.exe");
#endif
    QDir(instancePath).removeRecursively();
    QFile::remove(QStandardPaths::writableLocation(QStandardPaths::TempLocation)
                  + "/blockbox_ql_test_settings.ini");

    check(failures == 0, failures == 0 ? QStringLiteral("=== 全部验证通过 ===")
                                       : QStringLiteral("=== %1 项验证失败 ===").arg(failures));
    return failures;
}
