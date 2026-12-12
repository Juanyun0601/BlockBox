/**
 * @file   drop_undo_probe.cpp
 * @brief  万能拖撤销逻辑探针：备份 → 覆盖 → 撤销 的还原是否正确
 *
 * 覆盖场景：
 *   1. 新装一个文件、替换一个同名文件 → 撤销后新文件消失、旧文件内容复原
 *   2. 覆盖一个存档目录 → 撤销后旧存档整份回来、新存档不残留
 *   3. 备份后写入失败 → restoreOne 立刻把原文件放回去
 *   4. 还原路径不会被误删
 */
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>

#include "platform.h"
#include "utils/drop/DropUndo.h"

namespace {
int g_failed = 0;
int g_passed = 0;

void check(bool condition, const QString &what)
{
    if (condition) {
        ++g_passed;
    } else {
        ++g_failed;
        QTextStream(stderr) << "FAIL: " << what << "\n";
    }
}

void writeText(const QString &path, const QString &text)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return;
    file.write(text.toUtf8());
    file.close();
}

QString readText(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return QString();
    return QString::fromUtf8(file.readAll());
}

bool exists(const QString &path)
{
    return QFileInfo::exists(path);
}

} // namespace

// 探针自己提供数据目录，避免动到真实的方块盒子数据
QString Platform::getDataDirectory()
{
    return QDir::tempPath() + QStringLiteral("/bb_drop_probe/data");
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    const QString root = QDir::tempPath() + QStringLiteral("/bb_drop_probe/work");
    QDir(root).removeRecursively();
    QDir().mkpath(root);

    const QString instance = root + QStringLiteral("/instance");
    const QString modsDir = instance + QStringLiteral("/mods");
    const QString aJar = modsDir + QStringLiteral("/a.jar");
    const QString newJar = modsDir + QStringLiteral("/new.jar");

    writeText(aJar, QStringLiteral("old-a"));
    writeText(modsDir + QStringLiteral("/keep.jar"), QStringLiteral("keep"));

    // ── 1. 替换同名文件 + 新装文件 ────────────────────────────────────
    {
        DropUndo::Session session = DropUndo::start(instance);
        check(!session.dir.isEmpty(), QStringLiteral("撤销会话目录已创建"));

        QString error;
        check(DropUndo::backupExisting(session, aJar, &error),
              QStringLiteral("覆盖前备份同名文件") + error);
        writeText(aJar, QStringLiteral("new-a"));
        DropUndo::noteCreated(session, aJar);
        writeText(newJar, QStringLiteral("new-file"));
        DropUndo::noteCreated(session, newJar);

        check(readText(aJar) == QStringLiteral("new-a"), QStringLiteral("覆盖后的内容是新文件"));
        check(!session.backups.isEmpty(), QStringLiteral("记录了一条备份"));

        QStringList removed;
        QStringList restored;
        check(DropUndo::undo(session, &removed, &restored, &error),
              QStringLiteral("撤销执行成功") + error);
        check(readText(aJar) == QStringLiteral("old-a"), QStringLiteral("旧文件内容已还原"));
        check(!exists(newJar), QStringLiteral("新装的文件已删除"));
        check(exists(modsDir + QStringLiteral("/keep.jar")), QStringLiteral("没动过的文件保持原样"));
        check(!QDir(session.dir).exists(), QStringLiteral("撤销后备份目录被清理"));
        check(restored.size() == 1 && removed.size() == 1,
              QStringLiteral("还原 / 删除各记录了 1 项"));
    }

    // ── 2. 覆盖整个存档目录 ───────────────────────────────────────────
    {
        const QString world = instance + QStringLiteral("/saves/world1");
        writeText(world + QStringLiteral("/level.dat"), QStringLiteral("old-level"));
        writeText(world + QStringLiteral("/region/r.0.0.mca"), QStringLiteral("old-region"));

        DropUndo::Session session = DropUndo::start(instance);
        QString error;
        check(DropUndo::backupExisting(session, world, &error),
              QStringLiteral("存档目录整份备份") + error);
        check(!exists(world), QStringLiteral("备份后旧存档已挪走"));

        writeText(world + QStringLiteral("/level.dat"), QStringLiteral("new-level"));
        DropUndo::noteCreated(session, world);

        QStringList removed;
        QStringList restored;
        check(DropUndo::undo(session, &removed, &restored, &error),
              QStringLiteral("存档撤销执行成功") + error);
        check(readText(world + QStringLiteral("/level.dat")) == QStringLiteral("old-level"),
              QStringLiteral("旧存档 level.dat 已还原"));
        check(readText(world + QStringLiteral("/region/r.0.0.mca")) == QStringLiteral("old-region"),
              QStringLiteral("旧存档 region 已还原"));
        check(!readText(world + QStringLiteral("/level.dat")).contains(QStringLiteral("new-level")),
              QStringLiteral("新存档没有残留"));
    }

    // ── 3. 备份后写入失败：restoreOne 立刻还原 ────────────────────────
    {
        const QString bJar = modsDir + QStringLiteral("/b.jar");
        writeText(bJar, QStringLiteral("old-b"));

        DropUndo::Session session = DropUndo::start(instance);
        QString error;
        check(DropUndo::backupExisting(session, bJar, &error),
              QStringLiteral("b.jar 已备份") + error);
        check(!exists(bJar), QStringLiteral("b.jar 已移入备份区"));
        check(DropUndo::restoreOne(session, bJar, &error),
              QStringLiteral("restoreOne 还原成功") + error);
        check(readText(bJar) == QStringLiteral("old-b"), QStringLiteral("b.jar 内容复原"));
        check(session.backups.isEmpty(), QStringLiteral("还原后不再留着备份记录"));

        DropUndo::discard(session);
    }

    // ── 4. 没有要撤销的东西 ───────────────────────────────────────────
    {
        DropUndo::Session session = DropUndo::start(instance);
        check(session.isEmpty(), QStringLiteral("空会话标记为空"));
        QStringList removed;
        QStringList restored;
        QString error;
        check(DropUndo::undo(session, &removed, &restored, &error),
              QStringLiteral("空会话撤销不报错"));
        check(removed.isEmpty() && restored.isEmpty(), QStringLiteral("空会话没有改动"));
    }

    QTextStream(stdout) << "passed=" << g_passed << " failed=" << g_failed << "\n";
    QDir(root).removeRecursively();
    return g_failed == 0 ? 0 : 1;
}
