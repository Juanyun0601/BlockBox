/*
 * HarmonyJavaProbe —— 鸿蒙端的 Java 运行环境探测（纯文件校验，不 exec）。
 *
 * 为什么需要它：桌面端判断「这个 java 能不能用」靠跑一次 `java -version`，
 * 但鸿蒙不允许从应用数据目录 exec 二进制（安卓同样如此），装好的 JDK 一跑就失败。
 * 于是启动器会把已经装好的运行环境全部误判为「不可用」：Java 检测扫不到、
 * 设置页空着、启动游戏时直接卡在「未检测到 Java 运行环境」。
 *
 * 这里改成和进程内 JVM 宿主同一套判据：目录里得有 libjvm.so、lib/modules（或
 * JDK 8 的 rt.jar），版本号从 JDK 自带的 release 文件里读，读不到再按目录名兜底。
 * 判据一致的好处是：探测通过 == 宿主能 dlopen，不会出现「界面说能用、点启动就失败」。
 *
 * 只在 HARMONY_OS 构建里生效；其它平台这个头是空的。
 */
#ifndef BB_HARMONY_JAVA_PROBE_H
#define BB_HARMONY_JAVA_PROBE_H

#if defined(HARMONY_OS) || defined(ANDROID_OS)

#include "utils/harmony/HarmonyJvmHost.h"

#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QString>
#include <QStringList>

namespace bb {
namespace harmony {

/**
 * @brief 从目录名里猜 Java 版本（release 文件缺失时的兜底）
 *
 * 认得出 17.0.19 / jre17 / jdk-21 / jre1.8.0_452 这类常见命名，认不出返回空串。
 */
inline QString VersionFromDirectoryName(const QString &dirPath)
{
    const QString name = QFileInfo(dirPath).fileName();
    if (name.isEmpty()) {
        return QString();
    }

    static const QRegularExpression withPatch(QStringLiteral("(\\d{1,2}\\.\\d+(?:\\.\\d+)?)"));
    QRegularExpressionMatch match = withPatch.match(name);
    if (match.hasMatch()) {
        return match.captured(1);
    }

    static const QRegularExpression majorOnly(QStringLiteral("(?:^|[^0-9])(\\d{1,2})(?:[^0-9.]|$)"));
    match = majorOnly.match(name);
    if (match.hasMatch()) {
        return match.captured(1);
    }
    return QString();
}

/**
 * @brief 读 JDK 根目录下的 release 文件，拿 JAVA_VERSION
 *
 * OpenJDK 8/17/21 的镜像都带这个文件；JDK 9+ 的 jlink 镜像同样有。
 * 读不到时按目录名兜底，最后返回空串（调用方仍可按「目录合法」判为可用）。
 */
inline QString JavaVersionOfJdkRoot(const QString &jdkRoot)
{
    if (jdkRoot.isEmpty()) {
        return QString();
    }

    const QStringList releaseFiles = {
        jdkRoot + QStringLiteral("/release"),
        QFileInfo(jdkRoot).absolutePath() + QStringLiteral("/release"),
    };

    static const QRegularExpression versionLine(
        QStringLiteral("^\\s*JAVA_(?:RUNTIME_)?VERSION\\s*=\\s*\"?([^\"\\r\\n]+)\"?\\s*$"),
        QRegularExpression::MultilineOption);

    for (const QString &path : releaseFiles) {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            continue;
        }
        const QString text = QString::fromUtf8(file.readAll());
        file.close();

        QRegularExpressionMatch match = versionLine.match(text);
        if (!match.hasMatch()) {
            continue;
        }
        QString version = match.captured(1).trimmed();
        // 17.0.19+7 / 21.0.5+11-LTS 这类构建号对启动器无用，截到主版本号为止
        const int plus = version.indexOf(QLatin1Char('+'));
        if (plus > 0) {
            version = version.left(plus);
        }
        if (!version.isEmpty()) {
            return version;
        }
    }

    QString fromName = VersionFromDirectoryName(jdkRoot);
    if (!fromName.isEmpty()) {
        return fromName;
    }
    return QString();
}

/**
 * @brief 从 java 可执行文件反推 JDK 根目录（只在 libjvm.so 存在的那个目录上通过）
 *
 * 兼容两种布局：<根>/bin/java（标准）与 <根>/java（部分移植包把可执行文件放包根）。
 */
inline QString JdkRootOfJavaExecutable(const QString &javaExecutable)
{
    const QFileInfo exe(javaExecutable);
    if (!exe.exists()) {
        return QString();
    }

    QStringList candidates;
    const QString dir = exe.absolutePath();
    candidates << dir;
    const QFileInfo dirInfo(dir);
    if (dirInfo.fileName() == QLatin1String("bin")) {
        candidates << dirInfo.absolutePath();
    }

    for (const QString &candidate : candidates) {
        if (candidate.isEmpty()) {
            continue;
        }
        if (JvmHost::ValidateJdkTree(candidate.toStdString()).empty()) {
            return candidate;
        }
    }
    return QString();
}

/**
 * @brief 鸿蒙端的「这个 java 可用吗」：文件级校验 + 读版本
 *
 * 返回 true 时 version 可能为空（release 缺失且目录名看不出），调用方仍应认为
 * 目录本身可用，只是版本需要人工确认。
 */
inline bool ValidateJavaOnHarmony(const QString &javaExecutable, QString *version)
{
    const QString root = JdkRootOfJavaExecutable(javaExecutable);
    if (root.isEmpty()) {
        return false;
    }
    const QString found = JavaVersionOfJdkRoot(root);
    if (version) {
        *version = found;
    }
    return true;
}

/**
 * @brief 按 ELF 头判断二进制位数：64 / 32，读不到返回 0
 *
 * 鸿蒙上的 java 是 ELF（aarch64），没有桌面端那套 PE 头可读。
 */
inline int BitnessOfElfBinary(const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return 0;
    }
    const QByteArray header = file.read(20);
    file.close();
    if (header.size() < 20) {
        return 0;
    }
    if (static_cast<unsigned char>(header.at(0)) != 0x7F
        || header.at(1) != 'E' || header.at(2) != 'L' || header.at(3) != 'F') {
        return 0;
    }
    const int elfClass = static_cast<unsigned char>(header.at(4));
    if (elfClass == 2) {
        return 64;
    }
    if (elfClass == 1) {
        return 32;
    }
    return 0;
}

} // namespace harmony
} // namespace bb

#endif // HARMONY_OS || ANDROID_OS

#endif // BB_HARMONY_JAVA_PROBE_H
