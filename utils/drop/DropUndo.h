/**
 * @file   DropUndo.h
 * @brief  万能拖的撤销记录：这次装了什么、覆盖了哪些原文件
 * @author BlockBox Team
 * @date   2026-12-06
 *
 * 拖入安装前先开一个会话：新写进去的文件记一笔，被覆盖的旧文件先挪进备份目录。
 * 用户点提示里的「撤销」时，删掉新文件、把旧文件放回去——拖错实例、装错版本
 * 都不用自己去文件夹里翻。
 */
#ifndef DROPUNDO_H
#define DROPUNDO_H

#include <QList>
#include <QPair>
#include <QString>
#include <QStringList>

namespace DropUndo {

/** 一次拖入产生的改动 */
struct Session
{
    QString dir;            ///< 备份与会话目录
    QString instancePath;   ///< 目标实例（提示用）
    QStringList created;    ///< 本次新建的文件 / 目录
    QList<QPair<QString, QString>> backups; ///< 被覆盖的原路径 → 备份路径

    bool isEmpty() const { return created.isEmpty() && backups.isEmpty(); }
};

/** 开一次撤销会话（同时清理太旧的会话目录） */
Session start(const QString &instancePath = QString());

/** 记录一个本次新建的路径（安装成功后调用） */
void noteCreated(Session &session, const QString &path);

/**
 * @brief 覆盖前把现有文件 / 目录挪进备份区
 *
 * 路径本来就不存在时直接返回 true（无需备份）。
 * 备份失败返回 false，调用方应当放弃这次覆盖，别把用户的文件弄丢。
 */
bool backupExisting(Session &session, const QString &path, QString *error = nullptr);

/**
 * @brief 只还原一条备份，并从会话里摘掉
 *
 * 备份完、写入却失败时马上调用，把原文件放回去；不必等用户点撤销。
 */
bool restoreOne(Session &session, const QString &originalPath, QString *error = nullptr);

/** 撤销：删掉新文件、还原备份；成功后会话目录会被清掉 */
bool undo(const Session &session, QStringList *removed = nullptr,
          QStringList *restored = nullptr, QString *error = nullptr);

/** 丢弃会话（用户不撤销、或已经处理完），只删备份目录不动实例 */
void discard(const Session &session);

} // namespace DropUndo

#endif // DROPUNDO_H
