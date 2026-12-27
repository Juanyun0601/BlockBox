/**
 * @file   rust_instance_manage_probe.cpp
 * @brief  Rust 版实例管理页探针：用假数据把页面画出来，检查搜索 / 分类 / 批量条
 *
 * 数据落在探针自己的 BlockBox 目录（Platform::getDataDirectory() 跟随 exe），
 * 不碰用户真实的 Rust 实例。
 *
 * 构建 / 运行见 tests/build_rust_instance_manage_probe.ps1。
 */
#include <QApplication>
#include <QColor>
#include <QComboBox>
#include <QContextMenuEvent>
#include <QDialog>
#include <QDir>
#include <QDirIterator>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMimeData>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QStackedWidget>
#include <QStringList>
#include <QTemporaryDir>
#include <QTimer>
#include <QUrl>
#include <QWidget>

#include <cstdio>
#include <cstdlib>

#include "components/ContentViewSwitch.h"
#include "components/SideBar.h"
#include "components/SubNavPanel.h"
#include "pages/RustEditionPage.h"
#include "pages/RustInstanceSelectPage.h"
#include "pages/RustInstanceWorkspacePage.h"
#include "pages/settings/RustInstanceSettingsPage.h"
#include "utils/ThemeManager.h"
#include "utils/horizon/HorizonPaths.h"

namespace {

void spin(int ms)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < ms)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
}

void writeText(const QString &path, const QByteArray &data = QByteArray())
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return;
    file.write(data);
}

/** 造一个「装好并且资源齐全」的版本 */
void fakeVersion(const QString &tag)
{
    const QString versionDir = HorizonPaths::versionDir(tag);
    writeText(versionDir + QStringLiteral("/.installed"));
    writeText(HorizonPaths::preparedResourcesDir(tag) + QStringLiteral("/resources.json"),
              QByteArray("{}"));
    writeText(HorizonPaths::preparedResourcesDir(tag)
                  + QStringLiteral("/assets/minecraft/sounds.json"),
              QByteArray("{}"));
}

void fakeInstanceDirs(const QString &id)
{
    for (const QString &sub : {QStringLiteral("logs"), QStringLiteral("saves"),
                               QStringLiteral("crash-reports"), QStringLiteral("resourcepacks"),
                               QStringLiteral("shaderpacks"), QStringLiteral("datapacks"),
                               QStringLiteral("mods"), QStringLiteral("backups"),
                               QStringLiteral("screenshots")}) {
        QDir().mkpath(HorizonPaths::instanceDir(id) + QLatin1Char('/') + sub);
    }
    writeText(HorizonPaths::instanceDir(id) + QStringLiteral("/saves/生存世界/level.dat"),
              QByteArray(4096, 'x'));
}

QJsonObject makeInstance(const QString &id, const QString &name, const QString &tag,
                         const QString &category, const QString &previousTag,
                         const QString &lastPlayed)
{
    QJsonObject obj;
    obj.insert(QStringLiteral("id"), id);
    obj.insert(QStringLiteral("name"), name);
    obj.insert(QStringLiteral("tag"), tag);
    obj.insert(QStringLiteral("category"), category);
    obj.insert(QStringLiteral("previousTag"), previousTag);
    obj.insert(QStringLiteral("minecraftDir"), QString());
    obj.insert(QStringLiteral("lastPlayed"), lastPlayed);
    obj.insert(QStringLiteral("createdAt"), QStringLiteral("2026-12-10T12:00:00"));
    return obj;
}

void prepareFakeData()
{
    const QString root = HorizonPaths::dataRoot();
    QDir(root).removeRecursively();
    QDir().mkpath(root);

    fakeVersion(QStringLiteral("nightly-2026-12-12-a"));
    fakeVersion(QStringLiteral("nightly-2026-12-10-b"));

    const QStringList ids = {QStringLiteral("rust-aaa"), QStringLiteral("rust-bbb"),
                             QStringLiteral("rust-ccc")};
    for (const QString &id : ids)
        fakeInstanceDirs(id);

    QJsonArray instances;
    instances.append(makeInstance(ids.at(0), QStringLiteral("生存存档"), QStringLiteral(
                                                                             "nightly-2026-12-12-a"),
                                  QStringLiteral("生存"), QStringLiteral("nightly-2026-12-10-b"),
                                  QStringLiteral("2026-12-13T09:12:00")));
    instances.append(makeInstance(ids.at(1), QStringLiteral("创作测试"), QStringLiteral(
                                                                             "nightly-2026-12-10-b"),
                                  QStringLiteral("创作"), QString(),
                                  QStringLiteral("2026-12-12T20:40:00")));
    instances.append(makeInstance(ids.at(2), QStringLiteral("老版本实例"), QStringLiteral(
                                                                             "nightly-2026-11-01-x"),
                                  QString(), QString(), QString()));

    QJsonObject meta;
    meta.insert(QStringLiteral("version"), 1);
    meta.insert(QStringLiteral("activeInstance"), ids.at(0));
    meta.insert(QStringLiteral("categories"),
                QJsonArray::fromStringList({QStringLiteral("生存"), QStringLiteral("创作")}));
    meta.insert(QStringLiteral("instances"), instances);

    writeText(HorizonPaths::metaFile(), QJsonDocument(meta).toJson(QJsonDocument::Indented));
}

QPushButton *findButton(QWidget *page, const QString &text)
{
    const auto buttons = page->findChildren<QPushButton *>();
    for (QPushButton *btn : buttons) {
        if (btn->text() == text)
            return btn;
    }
    return nullptr;
}

} // namespace

int main(int argc, char *argv[])
{
    // 探针结束时会还原分组设置，避免把用户正在用的配置留在测试状态
    QTemporaryDir settingsDir;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir.path());
    QSettings probeSettings(QStringLiteral("BlockBox"), QStringLiteral("BlockBox"));
    const QString groupModeKey = QStringLiteral("rust_instance_select/groupMode");
    const bool hadGroupMode = probeSettings.contains(groupModeKey);
    const QVariant oldGroupMode = probeSettings.value(groupModeKey);

    QApplication app(argc, argv);
    ThemeManager::setTheme(&app, ThemeManager::LightTheme);
    QCoreApplication::processEvents();

    prepareFakeData();

    const QString outDir = QCoreApplication::applicationDirPath();
    RustInstanceSelectPage page;
    page.resize(1200, 780);
    page.show();
    spin(900);

    auto *list = page.findChild<QListWidget *>(QStringLiteral("instanceListWidget"));
    auto *search = page.findChild<QLineEdit *>(QStringLiteral("modSearchEdit"));
    auto *batchBar = page.findChild<QWidget *>(QStringLiteral("instanceBatchBar"));
    std::printf("列表实例数=%d 搜索框=%d 批量条=%d\n", list ? list->count() : -1,
                search != nullptr, batchBar != nullptr);
    std::fflush(stdout);

    page.grab().save(outDir + QStringLiteral("/rust_inst_01_list.png"));

    if (search) {
        search->setText(QStringLiteral("创作"));
        spin(350);
        std::printf("搜索“创作”后实例数=%d\n", list ? list->count() : -1);
        std::fflush(stdout);
        page.grab().save(outDir + QStringLiteral("/rust_inst_02_search.png"));
        search->clear();
        spin(250);
    }

    if (QPushButton *batchBtn = findButton(&page, QStringLiteral("批量管理"))) {
        batchBtn->click();
        spin(350);
        if (list)
            list->selectAll();
        spin(250);
        auto *label = page.findChild<QLabel *>(QStringLiteral("instanceBatchLabel"));
        std::printf("批量模式：批量条可见=%d，%s\n", batchBar && batchBar->isVisible(),
                    label ? qUtf8Printable(label->text()) : "(没有计数标签)");
        std::fflush(stdout);
        page.grab().save(outDir + QStringLiteral("/rust_inst_03_batch.png"));
        batchBtn->click();
        spin(250);
    }

    // 分组显示：默认按版本，切到按分类后应出现「生存 / 创作 / 未分类」三个可折叠标题
    QComboBox *groupCombo = page.findChild<QComboBox *>(QStringLiteral("instanceGroupCombo"));
    int headerBtnCount = 0;
    for (QPushButton *btn : page.findChildren<QPushButton *>(QStringLiteral("instanceGroupHeaderBtn")))
        if (btn->isVisible())
            ++headerBtnCount;
    std::printf("分组下拉=%d 默认按版本分组标题数=%d 列表总行数=%d\n",
                groupCombo != nullptr, headerBtnCount, list ? list->count() : -1);
    std::fflush(stdout);

    if (groupCombo) {
        groupCombo->setCurrentIndex(groupCombo->findData(2)); // 按分类
        spin(350);
        int categoryHeaderCount = 0;
        for (QPushButton *btn : page.findChildren<QPushButton *>(
                 QStringLiteral("instanceGroupHeaderBtn")))
            if (btn->isVisible())
                ++categoryHeaderCount;
        std::printf("按分类分组标题数=%d 列表总行数=%d\n", categoryHeaderCount,
                    list ? list->count() : -1);
        std::fflush(stdout);
        page.grab().save(outDir + QStringLiteral("/rust_inst_05_group_category.png"));

        // 折叠第一个分组：标题还在，该组卡片隐藏
        QPushButton *firstHeaderBtn = nullptr;
        for (QPushButton *btn : page.findChildren<QPushButton *>(
                 QStringLiteral("instanceGroupHeaderBtn"))) {
            if (btn->isVisible()) {
                firstHeaderBtn = btn;
                break;
            }
        }
        if (firstHeaderBtn && list) {
            const int before = list->count();
            firstHeaderBtn->click();
            spin(350);
            std::printf("折叠首组后列表行数=%d（之前 %d）\n", list->count(), before);
            std::fflush(stdout);
            page.grab().save(outDir + QStringLiteral("/rust_inst_05_group_collapsed.png"));
        }

        // 恢复不分组，后续右键 / 批量 / 复制测试按平铺实例操作
        groupCombo->setCurrentIndex(groupCombo->findData(0)); // 不分组
        spin(300);
    }

    // 空结果状态
    if (search) {
        search->setText(QStringLiteral("不存在的实例"));
        spin(300);
        page.grab().save(outDir + QStringLiteral("/rust_inst_06_empty.png"));
        search->clear();
        spin(250);
    }

    // 右键菜单：确认条目齐、版本子菜单里有本机已装的两个版本
    if (list && list->count() > 0) {
        QListWidgetItem *rowItem = list->item(0);
        const QPoint local = list->visualItemRect(rowItem).center();
        const QPoint global = list->viewport()->mapToGlobal(local);
        bool menuSeen = false;
        QTimer::singleShot(250, [&menuSeen]() {
            auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
            if (!menu)
                return;
            menuSeen = true;
            QStringList texts;
            for (QAction *action : menu->actions()) {
                if (!action->text().isEmpty())
                    texts << action->text();
            }
            std::printf("右键菜单共 %d 项：%s\n", texts.size(),
                        qUtf8Printable(texts.join(QStringLiteral(" / "))));
            for (QAction *action : menu->actions()) {
                if (action->menu()) {
                    QStringList subs;
                    for (QAction *sub : action->menu()->actions()) {
                        if (!sub->text().isEmpty())
                            subs << sub->text();
                    }
                    std::printf("子菜单[%s]：%s\n", qUtf8Printable(action->text()),
                                qUtf8Printable(subs.join(QStringLiteral(" / "))));
                }
            }
            std::fflush(stdout);
            menu->close();
        });
        QContextMenuEvent contextEvent(QContextMenuEvent::Mouse, local, global);
        QApplication::sendEvent(list->viewport(), &contextEvent);
        std::printf("右键菜单弹出=%d\n", menuSeen);
        std::fflush(stdout);
    }

    // 分类与复制设置的注册表行为
    {
        HorizonInstanceManager *manager = HorizonInstanceManager::instance();
        manager->addCategory(QStringLiteral("临时分类"));
        manager->setInstanceCategory(QStringLiteral("rust-ccc"), QStringLiteral("临时分类"));
        const QString renamed = manager->renameCategory(QStringLiteral("临时分类"),
                                                        QStringLiteral("改名分类"))
                                    ? QStringLiteral("ok")
                                    : QStringLiteral("fail");
        const QString cccCategory =
            manager->instanceById(QStringLiteral("rust-ccc")).category;
        manager->removeCategory(QStringLiteral("改名分类"));
        const QString afterRemove = manager->instanceById(QStringLiteral("rust-ccc")).category;
        const HorizonInstance copy =
            manager->createInstance(QStringLiteral("设置复制测试"), QStringLiteral("nightly-2026-12-10-b"));
        const bool copied = manager->copyInstanceSettings(QStringLiteral("rust-aaa"), copy.id);
        const HorizonInstance copiedInstance = manager->instanceById(copy.id);
        std::printf("分类改名=%s，实例分类=%s，删分类后=%s，复制设置=%d（图标继承=%d）\n",
                    qUtf8Printable(renamed), qUtf8Printable(cccCategory),
                    afterRemove.isEmpty() ? "已清空" : qUtf8Printable(afterRemove), copied,
                    copiedInstance.category == QStringLiteral("生存"));
        std::fflush(stdout);
        manager->removeInstance(copy.id);
    }

    // 单实例切换 / 回滚版本（Rust 版控制台提供的公共入口）
    {
        RustEditionPage editionPage;
        spin(250);
        HorizonInstanceManager *manager = HorizonInstanceManager::instance();
        const bool switched = editionPage.switchInstanceVersion(QStringLiteral("rust-bbb"),
                                                                QStringLiteral("nightly-2026-12-12-a"));
        const HorizonInstance afterSwitch = manager->instanceById(QStringLiteral("rust-bbb"));
        editionPage.rollbackInstance(QStringLiteral("rust-bbb"));
        const HorizonInstance afterRollback = manager->instanceById(QStringLiteral("rust-bbb"));
        std::printf("切换版本=%d，切后 tag=%s（上一版 %s）；回滚后 tag=%s\n", switched,
                    qUtf8Printable(afterSwitch.tag), qUtf8Printable(afterSwitch.previousTag),
                    qUtf8Printable(afterRollback.tag));
        std::fflush(stdout);
    }

    // 批量备份：真的跑一次后台打包，确认备份文件落盘
    if (list && findButton(&page, QStringLiteral("批量管理"))) {
        findButton(&page, QStringLiteral("批量管理"))->click();
        spin(250);
        list->selectAll();
        spin(200);
        if (QPushButton *backupBtn = findButton(&page, QStringLiteral("备份存档"))) {
            backupBtn->click();
            spin(5000);
        }
        int zipCount = 0;
        QDir backupsRoot(HorizonPaths::backupsDir(QStringLiteral("rust-aaa")));
        const QStringList worldDirs =
            backupsRoot.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QString &worldDir : worldDirs) {
            zipCount += QDir(backupsRoot.filePath(worldDir))
                            .entryList({QStringLiteral("*.zip")}, QDir::Files)
                            .size();
        }
        std::printf("批量备份后 rust-aaa 的备份文件数=%d\n", zipCount);
        std::fflush(stdout);
        if (QPushButton *exitBtn = findButton(&page, QStringLiteral("退出批量")))
            exitBtn->click();
        spin(250);
    }

    // 复制实例：右键菜单 → 复制实例 → 输入名字 → 后台复制目录
    if (list && list->count() > 0) {
        QTimer::singleShot(120000, []() { std::_Exit(9); }); // 看门狗：别把探针卡死
        QTimer::singleShot(250, []() {
            auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
            if (!menu)
                return;
            for (int i = 0; i < 9; ++i) {
                QKeyEvent down(QEvent::KeyPress, Qt::Key_Down, Qt::NoModifier);
                QApplication::sendEvent(menu, &down);
            }
            QKeyEvent enter(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
            QApplication::sendEvent(menu, &enter);
        });
        QTimer::singleShot(700, []() {
            const auto widgets = QApplication::topLevelWidgets();
            for (QWidget *widget : widgets) {
                auto *dialog = qobject_cast<QDialog *>(widget);
                if (!dialog || !dialog->isVisible())
                    continue;
                if (auto *edit = dialog->findChild<QLineEdit *>())
                    edit->setText(QStringLiteral("自动复制实例"));
                for (QPushButton *button : dialog->findChildren<QPushButton *>()) {
                    if (button->objectName() == QStringLiteral("appDialogBtnPrimary")) {
                        button->click();
                        break;
                    }
                }
            }
        });
        const QPoint local(80, 40);
        const QPoint global = list->viewport()->mapToGlobal(local);
        QContextMenuEvent contextEvent(QContextMenuEvent::Mouse, local, global);
        QApplication::sendEvent(list->viewport(), &contextEvent);
        spin(8000);

        HorizonInstanceManager *manager = HorizonInstanceManager::instance();
        HorizonInstance copy;
        for (const HorizonInstance &inst : manager->instances()) {
            if (inst.name == QStringLiteral("自动复制实例"))
                copy = inst;
        }
        const QString copiedWorld = HorizonPaths::instanceDir(copy.id)
                                    + QStringLiteral("/saves/生存世界/level.dat");
        std::printf("复制实例：记录=%d，存档一起复制=%d，分类继承=%d\n", !copy.id.isEmpty(),
                    QFileInfo::exists(copiedWorld),
                    copy.category == QStringLiteral("生存"));
        std::fflush(stdout);
        if (!copy.id.isEmpty())
            manager->removeInstance(copy.id);
    }

    // 实例设置页：用同一个假实例画一遍
    {
        RustInstanceSettingsPage settingsPage;
        settingsPage.resize(1100, 2200);
        settingsPage.setInstanceId(QStringLiteral("rust-aaa"));
        settingsPage.show();
        spin(1200);
        settingsPage.grab().save(outDir + QStringLiteral("/rust_inst_07_settings.png"));
        // 滚动到下面几屏，把启动设置 / 数据与存储 / 维护 / 危险操作也拍下来
        if (auto *area = settingsPage.findChild<QScrollArea *>()) {
            QScrollBar *bar = area->verticalScrollBar();
            bar->setValue(bar->maximum() / 2);
            spin(250);
            settingsPage.grab().save(outDir + QStringLiteral("/rust_inst_08_settings_mid.png"));
            bar->setValue(bar->maximum());
            spin(250);
            settingsPage.grab().save(outDir + QStringLiteral("/rust_inst_09_settings_bottom.png"));
        }
        std::printf("实例设置页：升级按钮=%d，回滚按钮=%d，设置页尺寸=%dx%d\n",
                    findButton(&settingsPage, QStringLiteral("升级到最新版")) != nullptr,
                    findButton(&settingsPage, QStringLiteral("回滚到 nightly-2026-12-10-b")) != nullptr,
                    settingsPage.width(), settingsPage.height());
        std::fflush(stdout);

        // 服务器地址校验：非法地址不落盘，改回空值后能正常保存
        HorizonInstanceManager *manager = HorizonInstanceManager::instance();
        if (auto *serverEdit = settingsPage.findChild<QLineEdit *>(
                QStringLiteral("instanceServerEdit"))) {
            serverEdit->setText(QStringLiteral("这不是地址"));
            QMetaObject::invokeMethod(serverEdit, "editingFinished");
            spin(200);
            const QString saved = manager->instanceById(QStringLiteral("rust-aaa")).serverAddress;
            serverEdit->setText(QStringLiteral("play.example.com:25565"));
            QMetaObject::invokeMethod(serverEdit, "editingFinished");
            spin(200);
            const QString savedOk = manager->instanceById(QStringLiteral("rust-aaa")).serverAddress;
            std::printf("服务器地址校验：非法时保存值=%s，合法时保存值=%s\n",
                        saved.isEmpty() ? "(空，正确)" : qUtf8Printable(saved),
                        qUtf8Printable(savedOk));
            std::fflush(stdout);
        }

        // 备份全部存档：点一下按钮，确认备份数量增加
        if (QPushButton *backupAll = findButton(&settingsPage, QStringLiteral("备份全部存档"))) {
            auto countZips = []() {
                int count = 0;
                QDirIterator it(HorizonPaths::backupsDir(QStringLiteral("rust-aaa")),
                                {QStringLiteral("*.zip")}, QDir::Files,
                                QDirIterator::Subdirectories);
                while (it.hasNext()) {
                    it.next();
                    ++count;
                }
                return count;
            };
            const int before = countZips();
            backupAll->click();
            spin(4000);
            std::printf("设置页备份全部存档：%d → %d 份\n", before, countZips());
            std::fflush(stdout);
        }

        // 清理旧备份：造 5 份额外备份，点按钮后每个世界只留最近 3 份
        if (QPushButton *cleanup = findButton(&settingsPage, QStringLiteral("清理旧备份"))) {
            const QString worldDir =
                HorizonPaths::backupsDir(QStringLiteral("rust-aaa"))
                + QStringLiteral("/生存世界");
            QDir().mkpath(worldDir);
            for (int i = 0; i < 5; ++i) {
                QFile extra(worldDir + QStringLiteral("/extra_%1.zip").arg(i));
                if (extra.open(QIODevice::WriteOnly)) {
                    extra.write("zip");
                    extra.close();
                }
            }
            QTimer::singleShot(300, []() {
                for (QWidget *widget : QApplication::topLevelWidgets()) {
                    auto *dialog = qobject_cast<QDialog *>(widget);
                    if (!dialog || !dialog->isVisible())
                        continue;
                    for (QPushButton *button : dialog->findChildren<QPushButton *>()) {
                        if (button->text() == QStringLiteral("是")) {
                            button->click();
                            return;
                        }
                    }
                }
            });
            cleanup->click();
            spin(2000);
            int remaining = 0;
            QDirIterator it(HorizonPaths::backupsDir(QStringLiteral("rust-aaa")),
                            {QStringLiteral("*.zip")}, QDir::Files,
                            QDirIterator::Subdirectories);
            while (it.hasNext()) {
                it.next();
                ++remaining;
            }
            std::printf("清理旧备份后剩余 %d 份（应为 3）\n", remaining);
            std::fflush(stdout);
        }

        // 升级进度条：从外面推一条进度进来，确认这一页能显示
        if (auto *area = settingsPage.findChild<QScrollArea *>())
            area->verticalScrollBar()->setValue(0);
        settingsPage.onUpgradeStarted(QStringLiteral("rust-aaa"),
                                      QStringLiteral("nightly-2026-12-13-x"));
        spin(200);
        settingsPage.onUpgradeProgress(QStringLiteral("rust-aaa"), QStringLiteral("下载游戏本体"),
                                       42);
        spin(250);
        settingsPage.grab().save(outDir + QStringLiteral("/rust_inst_10_settings_progress.png"));
        settingsPage.onUpgradeFinished(QStringLiteral("rust-aaa"), true, QString());
        spin(300);
    }

    // Rust 版实例管理子导航（和 Java 版同一套 SideBar 分组）
    {
        SideBar bar;
        bar.setRustMode(true);
        for (const NavItem &item : bar.parentItems()) {
            if (item.text != QStringLiteral("实例管理"))
                continue;
            QStringList texts;
            for (const NavItem &section : item.children) {
                if (section.isSectionLabel)
                    texts << QStringLiteral("[%1]").arg(section.text);
                for (const NavItem &child : section.children)
                    texts << child.text;
            }
            std::printf("Rust 实例子导航项（展开）：%s\n",
                        qUtf8Printable(texts.join(QStringLiteral(" / "))));
            std::fflush(stdout);
        }

        // 子导航面板（和 Java 版同一个 SubNavPanel）实际生成出来的按钮
        SubNavPanel panel;
        panel.setSideBar(&bar);
        panel.showForParent(4, false);
        spin(200);
        QStringList buttonTexts;
        for (QPushButton *button : panel.findChildren<QPushButton *>(
                 QStringLiteral("subNavButton"))) {
            buttonTexts << button->text();
        }
        std::printf("SubNavPanel 实例子导航按钮：%s\n",
                    qUtf8Printable(buttonTexts.join(QStringLiteral(" / "))));
        std::fflush(stdout);
    }

    // 实例工作区：概览 + 资源管理（版式对齐 Java 版）
    {
        QDir().mkpath(HorizonPaths::modsDir(QStringLiteral("rust-aaa")));
        writeText(HorizonPaths::modsDir(QStringLiteral("rust-aaa"))
                      + QStringLiteral("/test-mod.jar"),
                  QByteArray(2048, 'm'));
        QDir().mkpath(HorizonPaths::resourcePacksDir(QStringLiteral("rust-aaa")));
        writeText(HorizonPaths::resourcePacksDir(QStringLiteral("rust-aaa"))
                      + QStringLiteral("/test-pack.zip"),
                  QByteArray(1024, 'p'));

        RustInstanceWorkspacePage workspace;
        workspace.setInstanceId(QStringLiteral("rust-aaa"));
        workspace.resize(1120, 780);
        workspace.show();
        spin(800);
        workspace.grab().save(outDir + QStringLiteral("/rust_inst_11_workspace_overview.png"));

        auto visibleCardCount = [&workspace]() {
            int count = 0;
            for (QWidget *w : workspace.findChildren<QWidget *>()) {
                if (w->objectName() == QStringLiteral("modCardListItem") && w->isVisible())
                    ++count;
            }
            return count;
        };

        workspace.setTab(RustInstanceWorkspacePage::Mods);
        spin(450);
        std::printf("工作区-模组卡片=%d\n", visibleCardCount());
        std::fflush(stdout);
        workspace.grab().save(outDir + QStringLiteral("/rust_inst_12_workspace_mods.png"));

        // 卡片右侧功能图标：确认比原来多了，并验证启用/禁用切换
        QStringList actionTips;
        QPushButton *disableBtn = nullptr;
        for (QPushButton *b : workspace.findChildren<QPushButton *>()) {
            if (!b->isVisible() || b->toolTip().isEmpty())
                continue;
            if (b->objectName() == QStringLiteral("modCardActionBtn")
                || b->objectName() == QStringLiteral("contentCardActionBtn"))
                actionTips << b->toolTip();
            if (b->toolTip() == QStringLiteral("禁用"))
                disableBtn = b;
        }
        std::printf("模组卡片功能图标=%s\n", qUtf8Printable(actionTips.join(QStringLiteral(" / "))));

        // 展开「更多」看隐藏动作是否都在
        for (QPushButton *b : workspace.findChildren<QPushButton *>()) {
            if (b->isVisible() && b->toolTip() == QStringLiteral("更多功能")) {
                b->click();
                spin(350);
                break;
            }
        }
        for (QWidget *w : workspace.findChildren<QWidget *>()) {
            if (w->objectName() != QStringLiteral("cardActionPanel") || !w->isVisible())
                continue;
            QStringList panelItems;
            for (QPushButton *item : w->findChildren<QPushButton *>())
                panelItems << item->text();
            std::printf("更多面板=%s\n", qUtf8Printable(panelItems.join(QStringLiteral(" / "))));
            workspace.grab().save(outDir + QStringLiteral("/rust_inst_12b_workspace_mods_more.png"));
            break;
        }
        std::fflush(stdout);

        const QString modPath = HorizonPaths::modsDir(QStringLiteral("rust-aaa"))
                                + QStringLiteral("/test-mod.jar");
        if (disableBtn) {
            disableBtn->click();
            spin(450);
            std::printf("点禁用后已改名=%d 还显示卡片=%d\n",
                        QFileInfo::exists(modPath + QStringLiteral(".disabled")) ? 1 : 0,
                        visibleCardCount());
            for (QPushButton *b : workspace.findChildren<QPushButton *>()) {
                if (b->isVisible() && b->toolTip() == QStringLiteral("启用")) {
                    b->click();
                    spin(450);
                    break;
                }
            }
            std::printf("点启用后恢复=%d\n", QFileInfo::exists(modPath) ? 1 : 0);
        }
        std::fflush(stdout);

        QScrollArea *dropArea = nullptr;
        for (QScrollArea *candidate : workspace.findChildren<QScrollArea *>()) {
            if (candidate->objectName() == QStringLiteral("fileListScroll")
                && candidate->isVisible()) {
                dropArea = candidate;
                break;
            }
        }
        if (dropArea) {
            const QString incoming = QDir::tempPath() + QStringLiteral("/rust_probe_mod.jar");
            {
                QFile f(incoming);
                if (f.open(QIODevice::WriteOnly)) {
                    f.write(QByteArray(1024, 'd'));
                    f.close();
                }
            }
            auto *mime = new QMimeData();
            mime->setUrls({QUrl::fromLocalFile(incoming)});
            QDragEnterEvent dragEnter(QPoint(60, 60), Qt::CopyAction, mime, Qt::LeftButton,
                                      Qt::NoModifier);
            QApplication::sendEvent(dropArea->viewport(), &dragEnter);
            QDropEvent drop(QPointF(60, 60), Qt::CopyAction, mime, Qt::LeftButton,
                            Qt::NoModifier);
            QApplication::sendEvent(dropArea->viewport(), &drop);
            delete mime;
            spin(500);
            std::printf("拖入后模组卡片=%d\n", visibleCardCount());
            std::fflush(stdout);

            QTimer::singleShot(250, []() {
                for (QWidget *widget : QApplication::topLevelWidgets()) {
                    auto *dialog = qobject_cast<QDialog *>(widget);
                    if (!dialog || !dialog->isVisible())
                        continue;
                    for (QPushButton *button : dialog->findChildren<QPushButton *>()) {
                        if (button->text() == QStringLiteral("是")) {
                            button->click();
                            return;
                        }
                    }
                }
            });
            QPushButton *deleteBtn = nullptr;
            for (QPushButton *b : workspace.findChildren<QPushButton *>()) {
                if (b->toolTip() == QStringLiteral("删除") && b->isVisible()) {
                    deleteBtn = b;
                    break;
                }
            }
            if (deleteBtn) {
                deleteBtn->click();
                spin(1200);
            }
            std::printf("删除后模组卡片=%d（拖入的文件已删）\n", visibleCardCount());
            std::fflush(stdout);

            // 搜索过滤
            for (QLineEdit *edit : workspace.findChildren<QLineEdit *>()) {
                if (edit->objectName() == QStringLiteral("modSearchEdit") && edit->isVisible()) {
                    edit->setText(QStringLiteral("不存在的东西"));
                    spin(350);
                    std::printf("搜索无结果后模组卡片=%d\n", visibleCardCount());
                    edit->clear();
                    spin(300);
                    break;
                }
            }
            std::fflush(stdout);
        }

        workspace.setTab(RustInstanceWorkspacePage::Saves);
        spin(400);
        std::printf("工作区-存档卡片=%d\n", visibleCardCount());
        workspace.grab().save(outDir + QStringLiteral("/rust_inst_13_workspace_saves.png"));
        std::fflush(stdout);

        workspace.setTab(RustInstanceWorkspacePage::ResourcePacks);
        spin(400);
        std::printf("工作区-资源包卡片=%d\n", visibleCardCount());
        std::fflush(stdout);

        workspace.setTab(RustInstanceWorkspacePage::Settings);
        spin(400);
        workspace.grab().save(outDir + QStringLiteral("/rust_inst_14_workspace_settings.png"));

        workspace.setTab(RustInstanceWorkspacePage::Logs);
        spin(400);
        workspace.grab().save(outDir + QStringLiteral("/rust_inst_15_workspace_logs.png"));

        // 截图页：放一张真图进去，验证缩略图卡片与瀑布流
        QDir().mkpath(HorizonPaths::screenshotsDir(QStringLiteral("rust-aaa")));
        QPixmap shot(320, 180);
        shot.fill(QColor(60, 120, 200));
        shot.save(HorizonPaths::screenshotsDir(QStringLiteral("rust-aaa"))
                  + QStringLiteral("/probe-shot.png"));
        workspace.setTab(RustInstanceWorkspacePage::Screenshots);
        spin(450);
        std::printf("工作区-截图卡片=%d\n", visibleCardCount());
        workspace.grab().save(outDir + QStringLiteral("/rust_inst_16_workspace_screenshots.png"));
        std::fflush(stdout);
        for (ContentViewSwitch *sw : workspace.findChildren<ContentViewSwitch *>()) {
            if (sw->isVisible()) {
                sw->setViewMode(ContentViewSwitch::Masonry);
                break;
            }
        }
        spin(500);
        workspace.grab().save(outDir + QStringLiteral("/rust_inst_17_workspace_screenshots_flow.png"));
    }

    // 瀑布流视图
    if (auto *switcher = page.findChild<ContentViewSwitch *>()) {
        switcher->setViewMode(ContentViewSwitch::Masonry);
        spin(450);
        page.grab().save(outDir + QStringLiteral("/rust_inst_04_masonry.png"));
    }

    if (hadGroupMode)
        probeSettings.setValue(groupModeKey, oldGroupMode);
    else
        probeSettings.remove(groupModeKey);
    probeSettings.sync();

    std::printf("探针完成，截图在 %s\n", qUtf8Printable(QDir::toNativeSeparators(outDir)));
    std::fflush(stdout);
    std::_Exit(0);
}
