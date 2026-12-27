/**
 * @file   content_list_group_probe.cpp
 * @brief  本地资源管理页分组显示探针（不参与主程序构建）
 *
 * 验证「资源 > 模组 > 本地管理」按启用状态分组后的标题、数量、折叠展开，
 * 以及不分组、瀑布流切换和旧手动分类入口移除。
 *
 * 构建：参考 build_instance_server_probe.bat，只替换目标源文件。
 */

#include "pages/ContentListPage.h"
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
#include <QLabel>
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
                             .arg(what, detail.isEmpty() ? QString() : QStringLiteral(" — ") + detail);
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

struct HeaderInfo {
    QString title;
    int count = 0;
};

QList<HeaderInfo> readHeaders(QWidget *page)
{
    QList<HeaderInfo> result;
    const QList<QWidget *> headers = page->findChildren<QWidget *>("contentGroupHeader");
    for (QWidget *header : headers) {
        if (!header->isVisible())
            continue;
        QLabel *title = header->findChild<QLabel *>("instanceGroupHeaderTitle");
        QLabel *count = header->findChild<QLabel *>("instanceGroupHeaderCount");
        if (!title || !count)
            continue;
        HeaderInfo info;
        info.title = title->text();
        info.count = count->text().toInt();
        result.append(info);
    }
    return result;
}

int visibleCardCount(QWidget *page)
{
    int count = 0;
    const QList<QWidget *> cards = page->findChildren<QWidget *>("modCardListItem");
    for (QWidget *card : cards) {
        if (card->isVisible())
            ++count;
    }
    return count;
}

QPushButton *findHeaderButton(QWidget *page, const QString &title)
{
    const QList<QPushButton *> buttons = page->findChildren<QPushButton *>("instanceGroupHeaderBtn");
    for (QPushButton *button : buttons) {
        if (!button->isVisible())
            continue;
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

void saveShot(QWidget *window, const QString &name)
{
    const QString path = QDir(qApp->applicationDirPath()).filePath(name);
    const bool ok = window->grab().save(path);
    qInfo().noquote() << QStringLiteral("  [shot] %1 (%2)").arg(path, ok ? "ok" : "failed");
}

bool waitForCards(QWidget *page, int expected, int timeoutMs = 6000)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < timeoutMs) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 40);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        if (visibleCardCount(page) >= expected)
            return true;
        QThread::msleep(20);
    }
    return false;
}

void touchFile(const QString &path)
{
    QFile file(path);
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        file.write("probe");
        file.close();
    }
}

} // namespace

int main(int argc, char **argv)
{
    QApplication app(argc, argv);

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

    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope,
                       temp.path() + "/settings");

    const QString root = temp.path() + "/.minecraft";
    QDir().mkpath(root + "/mods");
    touchFile(root + "/mods/Alpha Mod.jar");
    touchFile(root + "/mods/Gamma Mod.jar");
    touchFile(root + "/mods/Beta Mod.jar.disabled");

    SettingsManager *settings = SettingsManager::instance();
    for (const InstanceFolderInfo &folder : settings->getInstanceFolders())
        settings->removeInstanceFolder(folder.path);
    settings->addInstanceFolder(QStringLiteral("本地资源探针"), root, true);
    settings->removeProperty("content_list/groupMode");

    ThemeManager::instance()->loadTheme(ThemeManager::LightTheme);

    ContentListPage *page = new ContentListPage(ContentType::Mod);
    QWidget window;
    window.setObjectName("contentGroupProbeWindow");
    auto *windowLayout = new QVBoxLayout(&window);
    windowLayout->setContentsMargins(0, 0, 0, 0);
    windowLayout->addWidget(page);
    qApp->setStyleSheet(qApp->styleSheet()
        + QStringLiteral("\nQWidget#contentGroupProbeWindow { background-color: #F3F5F8; }\n"));
    window.resize(1120, 760);
    window.show();
    settle(400);

    QComboBox *instanceCombo = page->findChild<QComboBox *>("instanceCombo");
    QComboBox *groupCombo = page->findChild<QComboBox *>("instanceGroupCombo");
    check(instanceCombo != nullptr, QStringLiteral("找到实例选择框"));
    check(groupCombo != nullptr, QStringLiteral("找到本地资源分组下拉框"));
    if (!instanceCombo || !groupCombo) {
        fprintf(stderr, "PROBE RESULT: FAIL\n");
        return 1;
    }
    check(groupCombo->findData(0) >= 0 && groupCombo->findData(1) >= 0,
          QStringLiteral("分组下拉包含不分组 / 按启用状态"));
    check(groupCombo->findData(1) == groupCombo->currentIndex(),
          QStringLiteral("默认按启用状态分组"));

    check(page->findChild<QComboBox *>("categoryCombo") == nullptr,
          QStringLiteral("旧分类下拉框已移除"));
    check(page->findChild<QPushButton *>("categoryManageBtn") == nullptr,
          QStringLiteral("旧管理分类按钮已移除"));

    instanceCombo->setCurrentIndex(1);
    settle(1200);
    check(waitForCards(page, 3), QStringLiteral("扫描出 3 个本地模组"));

    const QList<HeaderInfo> headers = readHeaders(page);
    check(headers.size() == 2, QStringLiteral("按启用状态有 2 个分组标题"),
          headersSummary(headers));
    check(headers.size() == 2 && headers[0].title == QStringLiteral("已启用")
              && headers[0].count == 2,
          QStringLiteral("已启用分组有 2 个"), headersSummary(headers));
    check(headers.size() == 2 && headers[1].title == QStringLiteral("已禁用")
              && headers[1].count == 1,
          QStringLiteral("已禁用分组有 1 个"), headersSummary(headers));
    check(visibleCardCount(page) == 3, QStringLiteral("分组展开时 3 个模组全部可见"));

    bool hasCategoryChip = false;
    const QList<QWidget *> cards = page->findChildren<QWidget *>("modCardListItem");
    for (QWidget *card : cards) {
        for (QLabel *label : card->findChildren<QLabel *>()) {
            if (label->property("categoryChip").toBool())
                hasCategoryChip = true;
        }
    }
    check(!hasCategoryChip, QStringLiteral("卡片上的旧分类标签已移除"));
    saveShot(&window, "content_group_enabled.png");

    QPushButton *enabledHeader = findHeaderButton(page, QStringLiteral("已启用"));
    check(enabledHeader != nullptr, QStringLiteral("找到已启用分组标题按钮"));
    if (enabledHeader) {
        enabledHeader->click();
        settle(350);
        check(readHeaders(page).size() == 2, QStringLiteral("折叠后分组标题仍保留"));
        check(visibleCardCount(page) == 1, QStringLiteral("折叠已启用组后只剩 1 个已禁用模组"),
              QStringLiteral("可见 %1 个").arg(visibleCardCount(page)));
        QPushButton *again = findHeaderButton(page, QStringLiteral("已启用"));
        check(again != nullptr, QStringLiteral("折叠后仍能找到已启用标题"));
        if (again) {
            again->click();
            settle(350);
            check(visibleCardCount(page) == 3, QStringLiteral("再次点击后 3 个模组恢复可见"));
        }
    }

    groupCombo->setCurrentIndex(groupCombo->findData(0));
    settle(350);
    check(readHeaders(page).isEmpty(), QStringLiteral("不分组时移除所有分组标题"));
    check(visibleCardCount(page) == 3, QStringLiteral("不分组时 3 个模组全部可见"));

    groupCombo->setCurrentIndex(groupCombo->findData(1));
    settle(350);
    saveShot(&window, "content_group_disabled_state.png");

    ContentViewSwitch *viewSwitch = page->findChild<ContentViewSwitch *>();
    check(viewSwitch != nullptr, QStringLiteral("找到列表 / 瀑布流切换控件"));
    if (viewSwitch) {
        viewSwitch->setViewMode(ContentViewSwitch::Masonry);
        settle(500);
        check(!groupCombo->isVisible(), QStringLiteral("瀑布流视图隐藏分组下拉框"));
        viewSwitch->setViewMode(ContentViewSwitch::List);
        settle(500);
        check(groupCombo->isVisible(), QStringLiteral("切回列表视图恢复分组下拉框"));
    }

    for (const InstanceFolderInfo &folder : settings->getInstanceFolders())
        settings->removeInstanceFolder(folder.path);

    qInfo().noquote() << QStringLiteral("PROBE RESULT: %1")
                         .arg(g_failures == 0 ? "PASS" : "FAIL");
    return g_failures == 0 ? 0 : 1;
}
