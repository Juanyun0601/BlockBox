/**
 * @file   main.cpp
 * @brief  FCL 布局解析探针：用真实布局文件检查坐标 / 尺寸 / 键值换算
 *
 * 运行方式：qmake && make && ./fcl_layout_probe
 */

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>

#include "utils/FclLayout.h"

namespace {

int g_failures = 0;

void check(bool condition, const QString &what)
{
    if (condition) {
        qInfo().noquote() << "  OK  " << what;
    } else {
        ++g_failures;
        qWarning().noquote() << "  FAIL" << what;
    }
}

QByteArray readFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "cannot open" << path;
        return QByteArray();
    }
    return file.readAll();
}

void dump(const FclLayout::ImportResult &result)
{
    qInfo().noquote() << "  name =" << result.name << " group =" << result.groupName
                      << " cv =" << result.controllerVersion
                      << " controls =" << result.controls.size();
    for (const auto &control : result.controls) {
        qInfo().noquote() << QStringLiteral("    %1 %2 (%3,%4) size=%5 op=%6 keys=[%7] action=%8 joystick=%9")
                                 .arg(control.id, control.label)
                                 .arg(control.x, 0, 'f', 3).arg(control.y, 0, 'f', 3)
                                 .arg(control.size).arg(control.opacity)
                                 .arg(control.comboKeys.join(QLatin1Char('/')), control.action)
                                 .arg(control.joystick);
    }
    for (const QString &warning : result.warnings)
        qInfo().noquote() << "    warn:" << warning;
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    // 也可以直接把布局文件路径当参数传进来，批量检查仓库里的布局能不能读
    if (argc > 1) {
        for (int i = 1; i < argc; ++i) {
            const QString path = QString::fromLocal8Bit(argv[i]);
            const FclLayout::ImportResult result = FclLayout::importFile(path);
            if (result.ok) {
                qInfo().noquote() << "OK" << path << "controls=" << result.controls.size()
                                  << "group=" << result.groupName << "warnings=" << result.warnings.size();
            } else {
                ++g_failures;
                qWarning().noquote() << "FAIL" << path << result.error;
            }
        }
        return g_failures == 0 ? 0 : 1;
    }

    const QString dir = QCoreApplication::applicationDirPath() + QStringLiteral("/data");

    qInfo() << "== FCL 默认布局 ==";
    {
        const FclLayout::ImportResult result =
            FclLayout::importLayout(readFile(dir + QStringLiteral("/fcl_default.json")));
        dump(result);
        check(result.ok, QStringLiteral("默认布局解析成功"));
        int joysticks = 0, buttons = 0;
        for (const auto &control : result.controls)
            control.joystick ? ++joysticks : ++buttons;
        check(joysticks == 1, QStringLiteral("只有一个摇杆"));
        check(buttons >= 8, QStringLiteral("按键数量合理"));
        for (const auto &control : result.controls) {
            if (!control.joystick)
                continue;
            check(control.x < 0.25 && control.y > 0.6,
                  QStringLiteral("摇杆落在左下角 (%1,%2)").arg(control.x).arg(control.y));
            check(control.size >= 100, QStringLiteral("摇杆尺寸被夹到合法区间：%1").arg(control.size));
        }
    }

    qInfo() << "== Pojav-lite 布局（无摇杆、鼠标键、clickEvent 键值）==";
    {
        const FclLayout::ImportResult result =
            FclLayout::importLayout(readFile(dir + QStringLiteral("/fcl_pojav_lite.json")));
        dump(result);
        check(result.ok, QStringLiteral("布局解析成功"));
        check(result.groupName.contains(QStringLiteral("2")),
              QStringLiteral("可见的两个布局组被合并：%1").arg(result.groupName));
        bool hasAttack = false, hasUse = false, hasSpace = false, hasInventory = false;
        for (const auto &control : result.controls) {
            if (control.action == QLatin1String("attack")) hasAttack = true;
            if (control.action == QLatin1String("use")) hasUse = true;
            if (control.comboKeys.contains(QStringLiteral("Space"))) hasSpace = true;
            if (control.comboKeys.contains(QStringLiteral("E"))) hasInventory = true;
        }
        check(hasAttack, QStringLiteral("鼠标左键按钮转成攻击"));
        check(hasUse, QStringLiteral("鼠标右键按钮转成使用"));
        check(hasSpace, QStringLiteral("空格按钮保留为空格键"));
        check(hasInventory, QStringLiteral("背包按钮保留为 E"));
        check(!result.warnings.isEmpty(), QStringLiteral("有提示信息（无摇杆/换算说明）"));
    }

    qInfo() << "== 旧格式 / 坏文件 ==";
    {
        const FclLayout::ImportResult legacy = FclLayout::importLayout(
            QByteArrayLiteral("{\"mControlDataList\":[]}"));
        check(!legacy.ok && legacy.error.contains(QStringLiteral("早期")),
              QStringLiteral("旧版 mControlDataList 给出明确提示"));

        const FclLayout::ImportResult broken = FclLayout::importLayout(QByteArrayLiteral("not json"));
        check(!broken.ok, QStringLiteral("坏文件解析失败"));

        const FclLayout::ImportResult empty = FclLayout::importLayout(
            QByteArrayLiteral("{\"name\":\"x\",\"viewGroups\":[]}"));
        check(!empty.ok, QStringLiteral("没有 viewGroups 时失败"));
    }

    qInfo() << "== 本机 FCL 布局目录 ==";
    {
        const QString fakeRoot = QDir::tempPath() + QStringLiteral("/bb_fcl_probe_root");
        QDir().mkpath(fakeRoot + QStringLiteral("/FCL/control"));
        qputenv("BLOCKBOX_ANDROID_STORAGE", fakeRoot.toUtf8());
        const QString dirPath = FclLayout::localLayoutDir();
        check(!dirPath.isEmpty() && dirPath.endsWith(QStringLiteral("/FCL/control")),
              QStringLiteral("按共享存储根找到 FCL 布局目录：%1").arg(dirPath));
        qunsetenv("BLOCKBOX_ANDROID_STORAGE");
        QDir(fakeRoot).removeRecursively();
    }

    qInfo() << "== 仓库列表 ==";
    {
        const QVector<FclLayout::RepoEntry> entries =
            FclLayout::parseRepoIndex(readFile(dir + QStringLiteral("/repo_index.json")));
        check(entries.size() > 100, QStringLiteral("index.json 条目数：%1").arg(entries.size()));
        check(!entries.isEmpty() && entries.first().id == QLatin1String("00000000"),
              QStringLiteral("第一条是默认布局"));

        const QVector<FclLayout::RepoCategory> categories =
            FclLayout::parseRepoCategories(readFile(dir + QStringLiteral("/repo_category.json")));
        check(categories.size() == 6, QStringLiteral("分类数量：%1").arg(categories.size()));
        check(!categories.isEmpty() && categories.first().displayName() == QStringLiteral("通用"),
              QStringLiteral("分类中文名可用"));

        check(FclLayout::repoLayoutUrl(true, QStringLiteral("91a8c076"), 3)
                  .endsWith(QStringLiteral("repo_json/91a8c076/versions/3.json")),
              QStringLiteral("版本地址拼接正确"));
    }

    qInfo() << (g_failures == 0 ? "全部通过" : QStringLiteral("失败 %1 项").arg(g_failures));
    return g_failures == 0 ? 0 : 1;
}
