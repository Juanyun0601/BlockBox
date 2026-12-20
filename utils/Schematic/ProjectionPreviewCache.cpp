/**
 * @file   ProjectionPreviewCache.cpp
 * @brief  投影预览 / 材料清单共用的临时取回工具实现
 * @author BlockBox Team
 * @date   2026-12-20
 */

#include "ProjectionPreviewCache.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSharedPointer>

namespace ProjectionPreviewCache {

namespace {

QString trText(const char *text)
{
    return QCoreApplication::translate("ProjectionPreviewCache", text);
}

} // namespace

QString cachePath(const QString &sourceKey, const QString &fileName)
{
    QString name = QFileInfo(fileName).fileName().trimmed();
    if (name.isEmpty())
        name = QStringLiteral("projection.litematic");

    QString key = sourceKey.trimmed();
    // 来源标识里可能有 UUID、中文标题等：只留文件名安全的字符，避免路径跑出缓存目录
    static const QRegularExpression unsafe(QStringLiteral("[^A-Za-z0-9._-]"));
    key.replace(unsafe, QStringLiteral("_"));
    if (key.isEmpty())
        key = QStringLiteral("projection");

    return QDir::tempPath() + QStringLiteral("/blockbox_projection_preview/") + key
           + QLatin1Char('_') + name;
}

QString readyPath(const QString &sourceKey, const QString &fileName)
{
    const QString path = cachePath(sourceKey, fileName);
    return QFileInfo(path).size() > 0 ? path : QString();
}

void fetch(const QString &sourceKey, const QString &fileName, const StartFn &start,
           const ProgressFn &progress, const ReadyFn &ready, const FailFn &fail)
{
    const QString path = cachePath(sourceKey, fileName);

    // 同一份投影已经取回过：直接交给预览 / 材料弹窗，不再走网络
    if (QFileInfo(path).size() > 0)
    {
        if (ready)
            ready(path);
        return;
    }

    if (!QDir().mkpath(QFileInfo(path).absolutePath()))
    {
        if (fail)
            fail(trText("临时目录建不出来，检查一下磁盘空间"), 0);
        return;
    }

    if (!start)
    {
        if (fail)
            fail(trText("这个来源暂时取不了投影文件"), 0);
        return;
    }

    QSharedPointer<bool> finished = QSharedPointer<bool>::create(false);

    const DoneFn done = [path, finished, ready, fail]() {
        if (*finished)
            return;
        *finished = true;
        if (QFileInfo(path).size() <= 0)
        {
            if (fail)
                fail(trText("取回来的投影是空的，稍后再试"), 0);
            return;
        }
        if (ready)
            ready(path);
    };

    const FailFn failed = [path, finished, fail](const QString &message, int httpStatus) {
        if (*finished)
            return;
        *finished = true;
        // 失败时别把半截文件留在缓存里，下次点按钮会当成已取回
        if (QFileInfo(path).size() <= 0)
            QFile::remove(path);
        if (fail)
            fail(message, httpStatus);
    };

    const CancelFn cancelled = [finished]() { *finished = true; };

    const QString downloadId = start(path, progress, done, failed, cancelled);
    if (downloadId.isEmpty() && !*finished)
    {
        // 来源没走到任何回调就返回空：统一给个能看懂的失败说明
        *finished = true;
        if (fail)
            fail(trText("拿不到投影文件，稍后再试"), 0);
    }
}

} // namespace ProjectionPreviewCache
