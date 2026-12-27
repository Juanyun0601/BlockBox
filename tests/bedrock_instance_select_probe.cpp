/**
 * @file   bedrock_instance_select_probe.cpp
 * @brief  基岩版实例选择页探针：验证分组下拉、折叠标题、无左侧栏与卡片视图
 *
 * 数据落在探针自己的目录（Platform::getBedrockDataDirectory() 跟随 exe），
 * 并把 LOCALAPPDATA 指向临时目录，避免读写真实的基岩版游戏数据。
 */
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QElapsedTimer>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QThread>
#include <QWidget>

#include <cstdio>

#include "components/ContentViewSwitch.h"
#include "pages/BedrockInstanceSelectPage.h"
#include "platform.h"
#include "utils/ThemeManager.h"
#include "utils/bedrock/BedrockInstanceManager.h"

namespace {

void spin(int ms)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < ms) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 15);
        QThread::msleep(10);
    }
}

int headerCount(QWidget *page)
{
    int count = 0;
    for (QPushButton *btn : page->findChildren<QPushButton *>(
             QStringLiteral("instanceGroupHeaderBtn"))) {
        if (btn->isVisible())
            ++count;
    }
    return count;
}

QPushButton *findHeaderButton(QWidget *page, const QString &title)
{
    for (QPushButton *btn : page->findChildren<QPushButton *>(
             QStringLiteral("instanceGroupHeaderBtn"))) {
        const QList<QLabel *> labels =
            btn->findChildren<QLabel *>(QStringLiteral("instanceGroupHeaderTitle"));
        if (!labels.isEmpty() && labels.first()->text() == title && btn->isVisible())
            return btn;
    }
    return nullptr;
}

} // namespace

int main(int argc, char **argv)
{
    QTemporaryDir localAppData;
    if (localAppData.isValid())
        qputenv("LOCALAPPDATA", localAppData.path().toUtf8());

    // 探针结束时会还原分组设置，避免把用户正在用的配置留在测试状态
    QTemporaryDir settingsDir;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir.path());
    QSettings probeSettings(QStringLiteral("BlockBox"), QStringLiteral("BlockBox"));
    const QString groupModeKey = QStringLiteral("bedrock_instance_select/groupMode");
    const bool hadGroupMode = probeSettings.contains(groupModeKey);
    const QVariant oldGroupMode = probeSettings.value(groupModeKey);

    QApplication app(argc, argv);
    ThemeManager::setTheme(&app, ThemeManager::LightTheme);
    QCoreApplication::processEvents();

    const QString dataRoot = Platform::getDataDirectory();
    const QString bedrockRoot = Platform::getBedrockDataDirectory();
    QDir(dataRoot + QStringLiteral("/bedrock")).removeRecursively();
    QDir(bedrockRoot).removeRecursively();
    QDir().mkpath(bedrockRoot);

    BedrockInstanceManager *manager = BedrockInstanceManager::instance();
    manager->ensureInitialized();
    const BedrockInstance oldInst = manager->createInstance(QStringLiteral("旧版探险"));
    manager->refreshVersionInfo(oldInst.id, QStringLiteral("1.20.80"));
    const BedrockInstance tenInst = manager->createInstance(QStringLiteral("基岩 10"));
    manager->refreshVersionInfo(tenInst.id, QStringLiteral("1.21.100"));
    const BedrockInstance twoInst = manager->createInstance(QStringLiteral("基岩 2"));
    manager->refreshVersionInfo(twoInst.id, QStringLiteral("1.21.100"));
    manager->createInstance(QStringLiteral("还没启动的新实例"));

    const QString outDir = QCoreApplication::applicationDirPath();
    BedrockInstanceSelectPage page;
    page.resize(1200, 780);
    page.show();
    spin(900);

    auto *list = page.findChild<QListWidget *>(QStringLiteral("instanceListWidget"));
    auto *groupCombo = page.findChild<QComboBox *>(QStringLiteral("instanceGroupCombo"));
    QPushButton *dataDirBtn = page.findChild<QPushButton *>(QStringLiteral("instanceBindFolderBtn"));
    const bool hasLeftSidebar =
        page.findChild<QWidget *>(QStringLiteral("instanceLeftSidebar")) != nullptr;

    std::printf("左侧栏=%d 列表行数=%d 分组下拉=%d 默认分组标题数=%d 数据目录按钮=%d\n",
                hasLeftSidebar, list ? list->count() : -1, groupCombo != nullptr,
                headerCount(&page), dataDirBtn != nullptr);
    std::printf("数据目录按钮文字=%s 分组下拉项数=%d 当前分组=%d\n",
                dataDirBtn ? qUtf8Printable(dataDirBtn->text()) : "(无)",
                groupCombo ? groupCombo->count() : -1,
                groupCombo ? groupCombo->currentData().toInt() : -1);
    std::fflush(stdout);
    page.grab().save(outDir + QStringLiteral("/bedrock_inst_01_group_version.png"));

    // 折叠 1.21.100 分组：标题保留，组内两张卡片隐藏
    if (QPushButton *header = findHeaderButton(&page, QStringLiteral("1.21.100"))) {
        const int before = list ? list->count() : -1;
        header->click();
        spin(350);
        std::printf("折叠 1.21.100 后列表行数=%d（之前 %d）标题数=%d\n",
                    list ? list->count() : -1, before, headerCount(&page));
        std::fflush(stdout);
        page.grab().save(outDir + QStringLiteral("/bedrock_inst_02_collapsed.png"));
    }

    // 切到不分组：实例卡片全部平铺，分组标题消失
    if (groupCombo) {
        groupCombo->setCurrentIndex(groupCombo->findData(0));
        spin(300);
        std::printf("不分组后列表行数=%d 标题数=%d\n", list ? list->count() : -1,
                    headerCount(&page));
        std::fflush(stdout);
        page.grab().save(outDir + QStringLiteral("/bedrock_inst_03_ungrouped.png"));
    }

    // 瀑布流视图隐藏分组下拉，切回列表恢复
    if (ContentViewSwitch *viewSwitch = page.findChild<ContentViewSwitch *>()) {
        viewSwitch->setViewMode(ContentViewSwitch::Masonry);
        spin(500);
        std::printf("瀑布流：分组下拉可见=%d\n", groupCombo && groupCombo->isVisible());
        page.grab().save(outDir + QStringLiteral("/bedrock_inst_04_masonry.png"));
        viewSwitch->setViewMode(ContentViewSwitch::List);
        spin(500);
        std::printf("切回列表：分组下拉可见=%d\n", groupCombo && groupCombo->isVisible());
        std::fflush(stdout);
    }

    page.close();
    if (hadGroupMode)
        probeSettings.setValue(groupModeKey, oldGroupMode);
    else
        probeSettings.remove(groupModeKey);
    probeSettings.sync();
    QDir(dataRoot + QStringLiteral("/bedrock")).removeRecursively();
    QDir(bedrockRoot).removeRecursively();
    return 0;
}
