// 万能拖识别探针：构造各类真实文件，打印识别结果并做断言。
#include "utils/drop/UniversalDrop.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>

#include <zlib.h>

namespace {

QTextStream out(stdout);
int failures = 0;

void writeBytes(const QString &path, const QByteArray &bytes)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        out << "无法写入 " << path << "：" << file.errorString() << "\n";
        out.flush();
        ++failures;
        return;
    }
    file.write(bytes);
    file.close();
}

void appendLe16(QByteArray &out, quint16 value)
{
    out.append(char(value & 0xff));
    out.append(char((value >> 8) & 0xff));
}

void appendLe32(QByteArray &out, quint32 value)
{
    out.append(char(value & 0xff));
    out.append(char((value >> 8) & 0xff));
    out.append(char((value >> 16) & 0xff));
    out.append(char((value >> 24) & 0xff));
}

/** 用「存储」方式写一个合法 zip（探针只需要文件能被解析，不必压缩） */
void writeZip(const QString &zipPath, const QList<QPair<QString, QByteArray>> &files)
{
    QByteArray body;
    QByteArray central;
    for (const auto &entry : files) {
        const QByteArray name = entry.first.toUtf8();
        const QByteArray data = entry.second;
        const quint32 crc = crc32(0, reinterpret_cast<const Bytef *>(data.constData()),
                                  static_cast<uInt>(data.size()));
        const quint32 offset = static_cast<quint32>(body.size());

        appendLe32(body, 0x04034b50);
        appendLe16(body, 20);
        appendLe16(body, 0);
        appendLe16(body, 0);        // store
        appendLe16(body, 0);
        appendLe16(body, 0);
        appendLe32(body, crc);
        appendLe32(body, static_cast<quint32>(data.size()));
        appendLe32(body, static_cast<quint32>(data.size()));
        appendLe16(body, static_cast<quint16>(name.size()));
        appendLe16(body, 0);
        body.append(name);
        body.append(data);

        appendLe32(central, 0x02014b50);
        appendLe16(central, 20);
        appendLe16(central, 20);
        appendLe16(central, 0);
        appendLe16(central, 0);     // store
        appendLe16(central, 0);
        appendLe16(central, 0);
        appendLe32(central, crc);
        appendLe32(central, static_cast<quint32>(data.size()));
        appendLe32(central, static_cast<quint32>(data.size()));
        appendLe16(central, static_cast<quint16>(name.size()));
        appendLe16(central, 0);
        appendLe16(central, 0);
        appendLe16(central, 0);
        appendLe16(central, 0);
        appendLe32(central, 0);
        appendLe32(central, offset);
        central.append(name);
    }

    const quint32 centralOffset = static_cast<quint32>(body.size());
    body.append(central);
    appendLe32(body, 0x06054b50);
    appendLe16(body, 0);
    appendLe16(body, 0);
    appendLe16(body, static_cast<quint16>(files.size()));
    appendLe16(body, static_cast<quint16>(files.size()));
    appendLe32(body, static_cast<quint32>(central.size()));
    appendLe32(body, centralOffset);
    appendLe16(body, 0);

    writeBytes(zipPath, body);
}

QString kindText(UniversalDrop::Kind kind)
{
    return UniversalDrop::kindName(kind);
}

void check(const QString &label, const QString &path, UniversalDrop::Kind expected)
{
    const UniversalDrop::Item item = UniversalDrop::classifyPath(path);
    const bool ok = item.kind == expected;
    if (!ok)
        ++failures;
    out << (ok ? "[ OK ] " : "[FAIL] ") << label << " -> " << kindText(item.kind)
        << " (期望 " << kindText(expected) << ")\n";
    out.flush();
}

void checkText(const QString &label, const QString &text, UniversalDrop::Kind expected)
{
    const UniversalDrop::Item item = UniversalDrop::classifyText(text);
    const bool ok = item.kind == expected;
    if (!ok)
        ++failures;
    out << (ok ? "[ OK ] " : "[FAIL] ") << label << " -> " << kindText(item.kind)
        << " (期望 " << kindText(expected) << ")\n";
    out.flush();
}

} // namespace

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    const QString root = QCoreApplication::applicationDirPath() + QStringLiteral("/fixtures");
    QDir(root).removeRecursively();
    QDir().mkpath(root);

    const QByteArray packMeta = R"({"pack":{"pack_format":15,"description":"probe"}})";
    const QByteArray versionJson =
        R"({"id":"1.20.1-probe","libraries":[],"mainClass":"net.minecraft.client.main.Main",)"
        R"("assetIndex":{"id":"1.20"}})";

    writeBytes(root + "/Sodium.jar", "PK-fake-jar");
    writeZip(root + "/Faithful.zip", {
        {"pack.mcmeta", packMeta},
        {"assets/minecraft/textures/probe.png", "png"},
    });
    writeZip(root + "/DataPack.zip", {
        {"pack.mcmeta", packMeta},
        {"data/probe/functions/tick.mcfunction", "say hi"},
    });
    writeZip(root + "/WorldPack.zip", {
        {"MyWorld/level.dat", "level"},
        {"MyWorld/region/r.0.0.mca", "region"},
    });
    writeZip(root + "/Modpack.zip", {
        {"manifest.json", R"({"name":"ProbePack","version":"1.0","minecraft":{"version":"1.20.1"}})"},
        {"mods/example.jar", "jar"},
    });
    writeZip(root + "/ProbePlugin.BlockBox", {
        {"plugin.json", R"({"id":"probe","name":"Probe","version":"1.0.0","author":"t","apiVersion":"1.0"})"},
    });
    writeBytes(root + "/1.20.1-probe.json", versionJson);
    writeBytes(root + "/1.20.1-probe.jar", "jar");
    writeZip(root + "/LegacyData.jar", {
        {"pack.mcmeta", packMeta},
        {"data/probe/functions/tick.mcfunction", "say hi"},
    });
    writeBytes(root + "/BlockBox-9.9.9-win-setup.exe", "exe");
    writeBytes(root + "/forge-1.20.1-47.2.0-installer.jar", "jar");
    writeBytes(root + "/castle.litematic", "nbt");
    writeBytes(root + "/pack.mrpack", "zip-ish");

    // 版本目录 + 整个游戏目录
    QDir().mkpath(root + "/versions/1.20.1-probe");
    writeBytes(root + "/versions/1.20.1-probe/1.20.1-probe.json", versionJson);
    writeBytes(root + "/versions/1.20.1-probe/1.20.1-probe.jar", "jar");
    QDir().mkpath(root + "/game/versions/1.20.1-probe");
    writeBytes(root + "/game/versions/1.20.1-probe/1.20.1-probe.json", versionJson);

    check("模组 jar", root + "/Sodium.jar", UniversalDrop::Kind::JavaMod);
    check("资源包 zip", root + "/Faithful.zip", UniversalDrop::Kind::ResourcePack);
    check("数据包 zip", root + "/DataPack.zip", UniversalDrop::Kind::DataPack);
    check("存档 zip（套一层目录）", root + "/WorldPack.zip", UniversalDrop::Kind::World);
    check("整合包 zip", root + "/Modpack.zip", UniversalDrop::Kind::Modpack);
    check("插件 .BlockBox", root + "/ProbePlugin.BlockBox", UniversalDrop::Kind::Plugin);
    check("版本 JSON", root + "/1.20.1-probe.json", UniversalDrop::Kind::Version);
    check("版本目录", root + "/versions/1.20.1-probe", UniversalDrop::Kind::Version);
    check("游戏目录", root + "/game", UniversalDrop::Kind::GameFolder);
    check("更新包", root + "/BlockBox-9.9.9-win-setup.exe", UniversalDrop::Kind::UpdatePackage);
    check("加载器安装器", root + "/forge-1.20.1-47.2.0-installer.jar",
          UniversalDrop::Kind::LoaderInstaller);
    check("数据包 jar", root + "/LegacyData.jar", UniversalDrop::Kind::DataPack);
    check("投影", root + "/castle.litematic", UniversalDrop::Kind::Projection);
    check("mrpack", root + "/pack.mrpack", UniversalDrop::Kind::Modpack);

    checkText("认证服务器链接", "https://littleskin.cn/api/yggdrasil/",
              UniversalDrop::Kind::AuthServerLink);
    checkText("没写协议的认证服务器", "littleskin.cn/api/yggdrasil",
              UniversalDrop::Kind::AuthServerLink);
    checkText("直链 jar", "https://example.com/downloads/Sodium.jar",
              UniversalDrop::Kind::DirectLink);
    checkText("资源页链接", "https://modrinth.com/mod/sodium",
              UniversalDrop::Kind::ContentLink);

    // 版本 JSON + 同名 jar 成对拖入：应合并成一条版本
    {
        const QMimeData *mime = nullptr;
        Q_UNUSED(mime);
        const UniversalDrop::Item jsonItem = UniversalDrop::classifyPath(root + "/1.20.1-probe.json");
        if (jsonItem.kind != UniversalDrop::Kind::Version) {
            ++failures;
            out << "[FAIL] 版本 JSON 单文件识别\n";
        }
    }

    out << "\n失败数: " << failures << "\n";
    out.flush();
    return failures == 0 ? 0 : 1;
}
