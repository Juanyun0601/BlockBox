/**
 * @file   instance_select_group_probe.cpp
 * @brief  实例选择页分组显示探针（不参与主程序构建）
 *
 * 验证按加载器 / 游戏版本分组后的标题、数量、自然排序、折叠展开，
 * 以及切换到瀑布流时分组下拉的显隐。
 *
 * 构建：参考 build_instance_server_probe.bat，只替换目标源文件。
 */

#include "pages/InstanceSelectPage.h"
#include "components/ContentViewSwitch.h"
#include "utils/SettingsManager.h"
#include "utils/ThemeManager.h"

#include <QApplication>
#include <QComboBox>
#include <QDebug>
#include <QDir>
#include <QElapsedTimer>
#include <QEvent>
#include <QFile>
#include <QFont>
#include <QFontDatabase>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QThread>
#include <QVBoxLayout>
#include <QWidget>

#include <cstdio>

namespace {

int g_failures = 0;

void check(bool ok, const QString &what, const QString &detail = QString())
{
    if (ok) {
        qInfo().noquote() << QStringLiteral("  [PASS] %1").arg(what);
    } else {
        ++g_failures;
        qInfo().noquote() << QStringLiteral("  [FAIL] %1%2")
                             .arg(what,
                                  detail.isEmpty() ? QString() : QStringLiteral(" — ") + detail);
    }
}

void settle(int ms = 200)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < ms) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 40);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QThread::msleep(15);
    }
}

QString jsonText(const QJsonObject &obj)
{
    return QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Indented));
}

void createInstance(const QString &minecraftRoot, const QString &dirName,
                    const QString &id, const QString &mcVersion,
                    const QString &loader, const QString &type = QStringLiteral("release"))
{
    const QString dirPath = minecraftRoot + "/versions/" + dirName;
    QDir().mkpath(dirPath);

    QJsonObject obj;
    obj.insert("id", id);
    obj.insert("type", type);
    if (loader.isEmpty()) {
        obj.insert("mainClass", "net.minecraft.client.main.Main");
    } else if (loader == "Fabric") {
        obj.insert("inheritsFrom", mcVersion);
        obj.insert("mainClass", "net.fabricmc.loader.impl.launch.knot.KnotClient");
        QJsonArray libs;
        libs.append(QJsonObject{{"name", "net.fabricmc:fabric-loader:0.16.14"}});
        obj.insert("libraries", libs);
    } else if (loader == "Quilt") {
        obj.insert("inheritsFrom", mcVersion);
        obj.insert("mainClass", "org.quiltmc.loader.impl.launch.knot.KnotClient");
        QJsonArray libs;
        libs.append(QJsonObject{{"name", "org.quiltmc:quilt-loader:0.27.1"}});
        obj.insert("libraries", libs);
    } else if (loader == "NeoForge") {
        obj.insert("inheritsFrom", mcVersion);
        obj.insert("mainClass", "cpw.mods.bootstraplauncher.BootstrapLauncher");
        QJsonArray libs;
        libs.append(QJsonObject{{"name", "net.neoforged:neoforge:21.1.1"}});
        obj.insert("libraries", libs);
    } else if (loader == "Forge") {
        obj.insert("inheritsFrom", mcVersion);
        obj.insert("mainClass", "cpw.mods.bootstraplauncher.BootstrapLauncher");
        QJsonArray libs;
        libs.append(QJsonObject{{"name", "net.minecraftforge:forge:47.4.23"}});
        obj.insert("libraries", libs);
    }

    QFile file(dirPath + "/" + dirName + ".json");
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        file.write(jsonText(obj).toUtf8());
        file.close();
    }
}

struct HeaderInfo {
    QString title;
    int count = 0;
};

QList<HeaderInfo> readHeaders(QListWidget *list)
{
    QList<HeaderInfo> result;
    for (int i = 0; i < list->count(); ++i) {
        QListWidgetItem *item = list->item(i);
        if (item->data(Qt::UserRole + 1).toString().isEmpty())
            continue;
        QWidget *host = list->itemWidget(item);
        if (!host)
            continue;
        QLabel *title = host->findChild<QLabel *>("instanceGroupHeaderTitle");
        QLabel *count = host->findChild<QLabel *>("instanceGroupHeaderCount");
        if (!title || !count)
            continue;
        HeaderInfo info;
        info.title = title->text();
        info.count = count->text().toInt();
        result.append(info);
    }
    return result;
}

int instanceItemCount(QListWidget *list)
{
    int count = 0;
    for (int i = 0; i < list->count(); ++i) {
        if (!list->item(i)->data(Qt::UserRole).toString().isEmpty())
            ++count;
    }
    return count;
}

QPushButton *findHeaderButton(QListWidget *list, const QString &title)
{
    const QList<QPushButton *> buttons = list->findChildren<QPushButton *>("instanceGroupHeaderBtn");
    for (QPushButton *button : buttons) {
        QLabel *label = button->findChild<QLabel *>("instanceGroupHeaderTitle");
        if (label && label->text() == title)
            return button;
    }
    return nullptr;
}

QString headersSummary(const QList<HeaderInfo> &headers)
{
    QStringList parts;
    for (const HeaderInfo &header : headers)
        parts << QStringLiteral("%1(%2)").arg(header.title).arg(header.count);
    return parts.join(QStringLiteral(", "));
}

void setGroupMode(QComboBox *combo, int mode, QListWidget *list)
{
    combo->setCurrentIndex(combo->findData(mode));
    settle(250);
    Q_UNUSED(list)
}

void saveShot(QWidget *window, const QString &name)
{
    const QString path = QDir(qApp->applicationDirPath()).filePath(name);
    const bool ok = window->grab().save(path);
    qInfo().noquote() << QStringLiteral("  [shot] %1 (%2)").arg(path, ok ? "ok" : "failed");
}

} // namespace

int main(int argc, char **argv)
{
    QApplication app(argc, argv);

    // 探针使用 offscreen 平台时 Qt 找不到系统字体目录；显式挂上微软雅黑保证截图可读
    const QString fontFile = QStringLiteral("C:/Windows/Fonts/msyh.ttc");
    if (QFile::exists(fontFile)) {
        const int fontId = QFontDatabase::addApplicationFont(fontFile);
        const QStringList families = QFontDatabase::applicationFontFamilies(fontId);
        if (!families.isEmpty())
            app.setFont(QFont(families.first(), 9));
    }

    QTemporaryDir temp;
    if (!temp.isValid()) {
        fprintf(stderr, "cannot create temporary directory\n");
        return 2;
    }

    // 所有设置都落到临时目录，不碰用户正在用的启动器配置
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope,
                       temp.path() + "/settings");

    const QString minecraftRoot = temp.path() + "/.minecraft";
    const QString versionsRoot = minecraftRoot + "/versions";
    QDir().mkpath(versionsRoot);

    // 原版 4 个
    createInstance(minecraftRoot, "1.21", "1.21", "1.21", QString());
    createInstance(minecraftRoot, "1.21.11", "1.21.11", "1.21.11", QString());
    createInstance(minecraftRoot, "26.4", "26.4", "26.4", QString());
    createInstance(minecraftRoot, "26w14a", "26w14a", "26w14a", QString(), "snapshot");

    // Fabric 4 个
    createInstance(minecraftRoot, "1.16.1-Fabric 0.16.14", "1.16.1-Fabric 0.16.14", "1.16.1", "Fabric");
    createInstance(minecraftRoot, "1.20.1-Fabric 0.16.14", "1.20.1-Fabric 0.16.14", "1.20.1", "Fabric");
    createInstance(minecraftRoot, "1.21.4-Fabric 0.17.1", "1.21.4-Fabric 0.17.1", "1.21.4", "Fabric");
    createInstance(minecraftRoot, "1.21.6-Fabric 0.16.14", "1.21.6-Fabric 0.16.14", "1.21.6", "Fabric");

    // Forge 3 个
    createInstance(minecraftRoot, "1.12.2-Forge_14.23.5.2859", "1.12.2-Forge_14.23.5.2859", "1.12.2", "Forge");
    createInstance(minecraftRoot, "1.20.1-Forge_47.4.23", "1.20.1-Forge_47.4.23", "1.20.1", "Forge");
    createInstance(minecraftRoot, "Reign of Nether - BOOSTED", "Reign of Nether - BOOSTED", "1.19.2", "Forge");

    // NeoForge / Quilt 各 1 个
    createInstance(minecraftRoot, "1.21.1-NeoForge_21.1.1", "1.21.1-NeoForge_21.1.1", "1.21.1", "NeoForge");
    createInstance(minecraftRoot, "1.20.1-Quilt 0.27.1", "1.20.1-Quilt 0.27.1", "1.20.1", "Quilt");

    SettingsManager *settings = SettingsManager::instance();
    const QList<InstanceFolderInfo> oldFolders = settings->getInstanceFolders();
    for (const InstanceFolderInfo &folder : oldFolders)
        settings->removeInstanceFolder(folder.path);
    settings->addInstanceFolder(QStringLiteral("分组探针"), minecraftRoot, true);
    settings->setProperty("instance_select/groupMode", 1);
    settings->removeProperty("bb_view_instance_select");

    ThemeManager::instance()->loadTheme(ThemeManager::LightTheme);

    InstanceSelectPage *page = new InstanceSelectPage();
    QWidget window;
    window.setObjectName("instanceGroupProbeWindow");
    auto *windowLayout = new QVBoxLayout(&window);
    windowLayout->setContentsMargins(0, 0, 0, 0);
    windowLayout->addWidget(page);

    qApp->setStyleSheet(qApp->styleSheet()
        + QStringLiteral("\nQWidget#instanceGroupProbeWindow { background-color: #F3F5F8; }\n"));
    window.resize(1120, 760);
    window.show();
    settle(700);

    QListWidget *list = page->findChild<QListWidget *>("instanceListWidget");
    QComboBox *combo = page->findChild<QComboBox *>("instanceGroupCombo");
    check(list != nullptr, QStringLiteral("找到实例列表"));
    check(combo != nullptr, QStringLiteral("找到分组下拉框"));
    if (!list || !combo) {
        fprintf(stderr, "PROBE RESULT: FAIL\n");
        return 1;
    }
    check(combo->isVisible(), QStringLiteral("列表视图显示分组下拉框"));

    bool hasFolderGroupOption = false;
    for (int i = 0; i < combo->count(); ++i) {
        if (combo->itemData(i).toInt() == 3 && combo->itemText(i) == QStringLiteral("按实例目录"))
            hasFolderGroupOption = true;
    }
    check(hasFolderGroupOption, QStringLiteral("分组下拉框包含「按实例目录」"));

    check(page->findChild<QWidget *>("instanceLeftSidebar") == nullptr,
          QStringLiteral("左侧侧栏已整体移除"));
    check(page->findChildren<QLabel *>("instanceSidebarSectionTitle").isEmpty(),
          QStringLiteral("侧栏标题全部移除"));
    QPushButton *bindFolderBtn = page->findChild<QPushButton *>("instanceBindFolderBtn");
    check(bindFolderBtn != nullptr && bindFolderBtn->text() == QStringLiteral("绑定实例文件夹"),
          QStringLiteral("顶部有「绑定实例文件夹」按钮"));

    // ── 默认按加载器分组 ───────────────────────────────────────────────
    const QList<HeaderInfo> loaderHeaders = readHeaders(list);
    check(loaderHeaders.size() == 5, QStringLiteral("按加载器分组有 5 个分组标题"),
          headersSummary(loaderHeaders));
    if (loaderHeaders.size() == 5) {
        check(loaderHeaders[0].title == "原版" && loaderHeaders[0].count == 4,
              QStringLiteral("原版分组 4 个实例"), headersSummary(loaderHeaders));
        check(loaderHeaders[1].title == "Fabric" && loaderHeaders[1].count == 4,
              QStringLiteral("Fabric 分组 4 个实例"), headersSummary(loaderHeaders));
        check(loaderHeaders[2].title == "Forge" && loaderHeaders[2].count == 3,
              QStringLiteral("Forge 分组 3 个实例"), headersSummary(loaderHeaders));
        check(loaderHeaders[3].title == "NeoForge" && loaderHeaders[3].count == 1,
              QStringLiteral("NeoForge 分组 1 个实例"), headersSummary(loaderHeaders));
        check(loaderHeaders[4].title == "Quilt" && loaderHeaders[4].count == 1,
              QStringLiteral("Quilt 分组 1 个实例"), headersSummary(loaderHeaders));
    }
    check(instanceItemCount(list) == 13, QStringLiteral("加载器分组下 13 个实例全部显示"));
    saveShot(&window, "instance_group_loader.png");

    // ── 按游戏版本分组：数量、顺序、折叠展开 ──────────────────────────
    setGroupMode(combo, 2, list);
    const QList<HeaderInfo> versionHeaders = readHeaders(list);
    QStringList versionNames;
    for (const HeaderInfo &header : versionHeaders)
        versionNames << header.title;
    check(versionHeaders.size() == 11, QStringLiteral("按游戏版本分组有 11 个分组标题"),
          headersSummary(versionHeaders));
    check(versionNames == QStringList({"1.12.2", "1.16.1", "1.19.2", "1.20.1", "1.21",
                                        "1.21.1", "1.21.4", "1.21.6", "1.21.11", "26.4",
                                        "26w14a"}),
          QStringLiteral("版本分组按自然顺序排列"), headersSummary(versionHeaders));
    check(versionHeaders.size() > 3 && versionHeaders[3].title == "1.20.1"
              && versionHeaders[3].count == 3,
          QStringLiteral("1.20.1 分组合并 Forge / Fabric / Quilt 共 3 个实例"),
          headersSummary(versionHeaders));
    check(instanceItemCount(list) == 13, QStringLiteral("版本分组下 13 个实例全部显示"));
    saveShot(&window, "instance_group_version.png");

    QPushButton *header1201 = findHeaderButton(list, "1.20.1");
    check(header1201 != nullptr, QStringLiteral("找到 1.20.1 分组标题按钮"));
    if (header1201) {
        header1201->click();
        settle(300);
        check(instanceItemCount(list) == 10, QStringLiteral("收起 1.20.1 后隐藏该组 3 个实例"),
              QStringLiteral("显示 %1 个").arg(instanceItemCount(list)));
        check(readHeaders(list).size() == 11, QStringLiteral("收起分组后标题仍保留"));
        saveShot(&window, "instance_group_collapsed.png");

        QPushButton *header1201Again = findHeaderButton(list, "1.20.1");
        check(header1201Again && header1201Again->toolTip() == "展开分组",
              QStringLiteral("收起后折叠按钮提示「展开分组」"));
        if (header1201Again) {
            header1201Again->click();
            settle(300);
            check(instanceItemCount(list) == 13, QStringLiteral("再次点击后 1.20.1 的 3 个实例恢复显示"));
        }
    }

    // ── 不分组：回到平铺列表 ────────────────────────────────────────────
    setGroupMode(combo, 0, list);
    check(readHeaders(list).isEmpty(), QStringLiteral("不分组时移除所有分组标题"));
    check(instanceItemCount(list) == 13, QStringLiteral("不分组时 13 个实例全部显示"));

    // ── 切到瀑布流：隐藏分组下拉；切回列表恢复 ────────────────────────
    ContentViewSwitch *viewSwitch = page->findChild<ContentViewSwitch *>();
    check(viewSwitch != nullptr, QStringLiteral("找到列表 / 瀑布流切换控件"));
    if (viewSwitch) {
        viewSwitch->setViewMode(ContentViewSwitch::Masonry);
        settle(500);
        check(!combo->isVisible(), QStringLiteral("瀑布流视图隐藏分组下拉框"));
        viewSwitch->setViewMode(ContentViewSwitch::List);
        settle(500);
        check(combo->isVisible(), QStringLiteral("切回列表视图恢复分组下拉框"));
    }

    // ── 按实例目录分组：再加入第二个实例文件夹 ──────────────────────────
    const QString secondRoot = temp.path() + "/.minecraft-second";
    createInstance(secondRoot, "1.20.6", "1.20.6", "1.20.6", QString());
    createInstance(secondRoot, "1.20.6-Fabric 0.16.14", "1.20.6-Fabric 0.16.14", "1.20.6", "Fabric");
    settings->addInstanceFolder(QStringLiteral("第二实例目录"), secondRoot, false);
    page->reloadFolders();
    settle(400);
    combo->setCurrentIndex(combo->findData(3));
    settle(300);

    const QList<HeaderInfo> folderHeaders = readHeaders(list);
    QStringList folderNames;
    for (const HeaderInfo &header : folderHeaders)
        folderNames << header.title;
    check(folderHeaders.size() == 2, QStringLiteral("按实例目录分组有 2 个分组标题"),
          headersSummary(folderHeaders));
    check(folderNames == QStringList({"分组探针", "第二实例目录"}),
          QStringLiteral("目录分组按绑定顺序排列"), headersSummary(folderHeaders));
    check(folderHeaders.size() == 2 && folderHeaders[0].count == 13
              && folderHeaders[1].count == 2,
          QStringLiteral("两个目录的实例数量分别为 13 和 2"), headersSummary(folderHeaders));
    check(instanceItemCount(list) == 15, QStringLiteral("所有绑定目录的 15 个实例都能看到"));
    saveShot(&window, "instance_group_folder.png");

    // 收尾：清掉临时文件夹绑定
    for (const InstanceFolderInfo &folder : settings->getInstanceFolders())
        settings->removeInstanceFolder(folder.path);

    qInfo().noquote() << QStringLiteral("PROBE RESULT: %1")
                         .arg(g_failures == 0 ? "PASS" : "FAIL");
    return g_failures == 0 ? 0 : 1;
}
