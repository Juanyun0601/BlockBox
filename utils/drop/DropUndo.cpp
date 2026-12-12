/**
 * @file   DropUndo.cpp
 * @brief  万能拖的撤销记录实现
 * @author BlockBox Team
 * @date   2026-12-06
 */
#include "DropUndo.h"

#include "platform.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSet>

namespace DropUndo {
namespace {

/** 备份目录：数据目录/drop_undo */
QString baseDir()
{
    return Platform::getDataDirectory() + QStringLiteral("/drop_undo");
}

/** 删除一个文件或整个目录；不存在视为已删除 */
bool removePath(const QString &path)
{
    const QFileInfo info(path);
    if (!info.exists() && !info.isSymLink())
        return true;
    if (info.isDir() && !info.isSymLink())
        return QDir(path).removeRecursively();
    return QFile::remove(path);
}

/** 递归复制目录（备份跨盘时用） */
bool copyDirectory(const QString &srcPath, const QString &dstPath, QString *error)
{
    QDir srcDir(srcPath);
    if (!srcDir.exists()) {
        if (error)
            *error = QObject::tr("源目录不存在");
        return false;
    }
    if (!QDir().mkpath(dstPath)) {
        if (error)
            *error = QObject::tr("无法创建备份目录");
        return false;
    }

    const QFileInfoList entries =
        srcDir.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo &entry : entries) {
        const QString dst = dstPath + QLatin1Char('/') + entry.fileName();
        if (entry.isDir()) {
            if (!copyDirectory(entry.absoluteFilePath(), dst, error))
                return false;
        } else {
            if (!QFile::copy(entry.absoluteFilePath(), dst)) {
                if (error)
                    *error = QObject::tr("无法备份 %1").arg(entry.fileName());
                return false;
            }
        }
    }
    return true;
}

/** 移动文件 / 目录，跨盘时退化成复制 + 删除 */
bool movePath(const QString &from, const QString &to, QString *error)
{
    if (QFile::rename(from, to))
        return true;

    const QFileInfo info(from);
    if (info.isDir()) {
        if (!copyDirectory(from, to, error))
            return false;
        QDir(from).removeRecursively();
        return true;
    }

    if (!QDir().mkpath(QFileInfo(to).absolutePath())) {
        if (error)
            *error = QObject::tr("无法创建备份目录");
        return false;
    }
    if (!QFile::copy(from, to)) {
        if (error)
            *error = QObject::tr("无法备份 %1").arg(info.fileName());
        return false;
    }
    QFile::remove(from);
    return true;
}

/** 只保留最近若干个会话，免得备份目录越攒越大 */
void pruneOld(int keep)
{
    QDir base(baseDir());
    if (!base.exists())
        return;

    // 会话目录名是 yyyyMMdd_HHmmss_zzz，倒序就是「新的在前」
    const QFileInfoList dirs =
        base.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name | QDir::Reversed);
    for (int i = keep; i < dirs.size(); ++i)
        QDir(dirs.at(i).absoluteFilePath()).removeRecursively();
}

} // namespace

Session start(const QString &instancePath)
{
    Session session;
    session.instancePath = instancePath;

    const QString base = baseDir();
    QDir().mkpath(base);
    pruneOld(8);

    const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss_zzz"));
    QString dir = base + QLatin1Char('/') + stamp;
    int suffix = 2;
    while (QDir(dir).exists()) {
        dir = base + QLatin1Char('/') + stamp + QLatin1Char('_') + QString::number(suffix++);
        if (suffix > 999)
            break;
    }
    QDir().mkpath(dir);
    session.dir = dir;
    return session;
}

void noteCreated(Session &session, const QString &path)
{
    if (path.isEmpty())
        return;
    if (!session.created.contains(path))
        session.created.append(path);
}

bool backupExisting(Session &session, const QString &path, QString *error)
{
    const QFileInfo info(path);
    if (!info.exists())
        return true;

    if (session.dir.isEmpty()) {
        session.dir = start(session.instancePath).dir;
    }

    const QString backupDir = session.dir + QStringLiteral("/backup");
    if (!QDir().mkpath(backupDir)) {
        if (error)
            *error = QObject::tr("无法创建备份目录");
        return false;
    }

    const QString target = backupDir + QLatin1Char('/') + QString::number(session.backups.size())
                           + QLatin1Char('_') + info.fileName();
    QString moveError;
    if (!movePath(info.absoluteFilePath(), target, &moveError)) {
        if (error)
            *error = moveError.isEmpty() ? QObject::tr("无法备份 %1").arg(info.fileName()) : moveError;
        return false;
    }

    session.backups.append({info.absoluteFilePath(), target});
    return true;
}

bool restoreOne(Session &session, const QString &originalPath, QString *error)
{
    for (int i = 0; i < session.backups.size(); ++i) {
        const auto &pair = session.backups.at(i);
        if (pair.first != originalPath)
            continue;

        removePath(originalPath);
        QString moveError;
        if (!movePath(pair.second, originalPath, &moveError)) {
            if (error)
                *error = moveError.isEmpty() ? QObject::tr("无法还原 %1").arg(originalPath)
                                             : moveError;
            return false;
        }
        session.backups.removeAt(i);
        return true;
    }
    return true;
}

bool undo(const Session &session, QStringList *removed, QStringList *restored, QString *error)
{
    bool ok = true;
    QSet<QString> restoredPaths;

    // 先还原被覆盖的旧文件（安装时写进去的那份要先清掉）
    for (const auto &pair : session.backups) {
        if (pair.second.isEmpty())
            continue;
        removePath(pair.first);
        QString moveError;
        if (movePath(pair.second, pair.first, &moveError)) {
            restoredPaths.insert(pair.first);
            if (restored)
                restored->append(pair.first);
        } else {
            ok = false;
            if (error && error->isEmpty())
                *error = moveError.isEmpty() ? QObject::tr("无法还原 %1").arg(pair.first) : moveError;
        }
    }

    // 再删掉这次新装的东西：倒序删，嵌套目录不会残留。
    // 已经被还原回来的路径不要再删（它现在是用户的旧文件）
    for (int i = session.created.size() - 1; i >= 0; --i) {
        const QString &path = session.created.at(i);
        if (restoredPaths.contains(path))
            continue;
        if (!QFileInfo::exists(path))
            continue;
        if (removePath(path)) {
            if (removed)
                removed->append(path);
        } else {
            ok = false;
            if (error && error->isEmpty())
                *error = QObject::tr("无法删除 %1").arg(path);
        }
    }

    if (ok && !session.dir.isEmpty())
        QDir(session.dir).removeRecursively();

    return ok;
}

void discard(const Session &session)
{
    if (!session.dir.isEmpty())
        QDir(session.dir).removeRecursively();
}

} // namespace DropUndo
