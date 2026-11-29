#include "HarmonyBootstrap.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>

namespace bb {
namespace harmony {
namespace {

const char* kResourcePath = ":/harmony/bootstrap.jar";

QString TargetDir()
{
    QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (base.isEmpty()) {
        base = QDir::homePath();
    }
    return base;
}

}  // namespace

std::string EnsureBootstrapJar(std::string* error)
{
    const auto fail = [error](const QString& message) {
        if (error) {
            *error = message.toStdString();
        }
        return std::string();
    };

    QFile bundled(QString::fromLatin1(kResourcePath));
    if (!bundled.exists()) {
        return fail(QStringLiteral("程序内没有内嵌 bootstrap.jar（资源缺失）"));
    }
    if (!bundled.open(QIODevice::ReadOnly)) {
        return fail(QStringLiteral("打开内嵌 bootstrap.jar 失败: %1").arg(bundled.errorString()));
    }
    const QByteArray payload = bundled.readAll();
    bundled.close();

    const QString dir = TargetDir();
    QDir().mkpath(dir);
    const QString target = dir + QStringLiteral("/bootstrap.jar");

    // 已经是一模一样的一份就直接复用，避免每次启动都重写
    const QFileInfo existing(target);
    if (existing.exists() && existing.size() == payload.size()) {
        return target.toStdString();
    }

    QFile output(target);
    if (!output.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return fail(QStringLiteral("写出 bootstrap.jar 失败: %1").arg(output.errorString()));
    }
    const qint64 written = output.write(payload);
    output.close();
    if (written != payload.size()) {
        return fail(QStringLiteral("bootstrap.jar 写入不完整（%1/%2 字节）").arg(written).arg(payload.size()));
    }
    return target.toStdString();
}

}  // namespace harmony
}  // namespace bb
