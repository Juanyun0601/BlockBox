/*
 * HarmonyJavaProbe 主机回归（不需要鸿蒙设备）
 *
 * 目的：证明「鸿蒙端不 exec、只按文件认 JDK」这条判据是对的——版本号能从 release
 * 读出来、release 缺失时能按目录名兜底、libjvm.so 缺失的目录会被拒绝、ELF 位数
 * 认得出来。判据错了的话，设备上就会表现为「运行依赖装好了，启动器却一直说
 * 没检测到 Java」。
 *
 * 编译期定义 HARMONY_OS 让探测头生效，并给 JvmHost::ValidateJdkTree 打一个
 * 只认文件的最小桩（真实实现在鸿蒙构建里）。
 */
#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QTextStream>

#include <cstdio>
#include <string>

#include "utils/harmony/HarmonyJavaProbe.h"

namespace bb {
namespace harmony {

// 桩：与鸿蒙实现同样的判据（libjvm.so + lib/modules 或 rt.jar）
std::string JvmHost::ValidateJdkTree(const std::string& jdkRoot)
{
    if (jdkRoot.empty()) {
        return "JDK 目录为空";
    }
    const QString root = QString::fromStdString(jdkRoot);
    if (!QDir(root).exists()) {
        return "JDK 目录不存在";
    }
    const bool libjvm = QFile::exists(root + QStringLiteral("/lib/server/libjvm.so"))
        || QFile::exists(root + QStringLiteral("/jre/lib/aarch64/server/libjvm.so"));
    if (!libjvm) {
        return "找不到 libjvm.so";
    }
    if (!QFile::exists(root + QStringLiteral("/lib/modules"))
        && !QFile::exists(root + QStringLiteral("/jre/lib/rt.jar"))) {
        return "缺少 lib/modules";
    }
    return std::string();
}

} // namespace harmony
} // namespace bb

static int g_failures = 0;

static void expect(bool ok, const QString& what)
{
    QTextStream out(stdout);
    out << (ok ? "  PASS  " : "  FAIL  ") << what << Qt::endl;
    if (!ok) {
        ++g_failures;
    }
}

static void writeFile(const QString& path, const QByteArray& data)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(data);
        file.close();
    }
}

int main()
{
    QTemporaryDir temp;
    if (!temp.isValid()) {
        QTextStream(stdout) << "无法创建临时目录" << Qt::endl;
        return 2;
    }
    const QString root = temp.path();

    // ── 用例 1：标准 JDK 17 布局 + release 里有版本号 ──
    const QString jdk17 = root + QStringLiteral("/jdk17-ohos");
    writeFile(jdk17 + QStringLiteral("/release"),
              "IMPLEMENTOR=\"OpenJDK\"\nJAVA_VERSION=\"17.0.19\"\nJAVA_RUNTIME_VERSION=\"17.0.19+7\"\n");
    writeFile(jdk17 + QStringLiteral("/lib/server/libjvm.so"), QByteArray("x"));
    writeFile(jdk17 + QStringLiteral("/lib/modules"), QByteArray("x"));
    writeFile(jdk17 + QStringLiteral("/bin/java"), QByteArray("x"));

    expect(bb::harmony::JdkRootOfJavaExecutable(jdk17 + QStringLiteral("/bin/java")) == jdk17,
           "从 bin/java 反推 JDK 根目录");
    expect(bb::harmony::JavaVersionOfJdkRoot(jdk17) == QStringLiteral("17.0.19"),
           "release 里的 JAVA_VERSION 读成 17.0.19");

    QString version;
    expect(bb::harmony::ValidateJavaOnHarmony(jdk17 + QStringLiteral("/bin/java"), &version)
               && version == QStringLiteral("17.0.19"),
           "ValidateJavaOnHarmony 通过并带回版本号");

    // ── 用例 2：release 缺失，按目录名兜底（jre21） ──
    const QString jre21 = root + QStringLiteral("/jre21");
    writeFile(jre21 + QStringLiteral("/lib/server/libjvm.so"), QByteArray("x"));
    writeFile(jre21 + QStringLiteral("/lib/modules"), QByteArray("x"));
    writeFile(jre21 + QStringLiteral("/bin/java"), QByteArray("x"));
    expect(bb::harmony::JavaVersionOfJdkRoot(jre21) == QStringLiteral("21"),
           "release 缺失时按目录名兜底成 21");

    // ── 用例 3：空目录 / 安卓或桌面 JDK（没有 libjvm.so）必须被拒 ──
    const QString empty = root + QStringLiteral("/empty-jdk");
    QDir().mkpath(empty + QStringLiteral("/bin"));
    writeFile(empty + QStringLiteral("/bin/java"), QByteArray("x"));
    expect(!bb::harmony::ValidateJavaOnHarmony(empty + QStringLiteral("/bin/java"), nullptr),
           "缺 libjvm.so 的目录判为不可用");
    expect(bb::harmony::JdkRootOfJavaExecutable(root + QStringLiteral("/not-exists/bin/java")).isEmpty(),
           "不存在的 java 路径返回空");

    // ── 用例 4：ELF 位数识别（鸿蒙上的 java 是 ELF，不是 PE） ──
    QByteArray elf64("\x7f", 1);
    elf64.append("ELF");
    elf64.append(char(2));            // EI_CLASS = 64 位
    elf64.append(char(1));            // EI_DATA
    elf64.append(QByteArray(16, '\0'));
    const QString elf64Path = root + QStringLiteral("/elf64");
    writeFile(elf64Path, elf64);
    expect(bb::harmony::BitnessOfElfBinary(elf64Path) == 64, "ELF64 识别为 64 位");

    QByteArray elf32 = elf64;
    elf32[4] = char(1);
    const QString elf32Path = root + QStringLiteral("/elf32");
    writeFile(elf32Path, elf32);
    expect(bb::harmony::BitnessOfElfBinary(elf32Path) == 32, "ELF32 识别为 32 位");

    const QString junkPath = root + QStringLiteral("/junk");
    writeFile(junkPath, QByteArray("not an elf file at all"));
    expect(bb::harmony::BitnessOfElfBinary(junkPath) == 0, "非 ELF 文件返回 0");

    QTextStream(stdout) << (g_failures == 0 ? "ALL PASS" : "FAILURES") << " (" << g_failures << ")"
                        << Qt::endl;
    return g_failures == 0 ? 0 : 1;
}
