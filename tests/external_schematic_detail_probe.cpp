/**
 * @file   external_schematic_detail_probe.cpp
 * @brief  外部站点投影详情页探针：真实页面 + 真实 style.qss，
 *         跑 Reden / BuildSchematics 两条路径，截图并验证下载真的落到实例目录。
 */

#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>

#include <cstdio>

#include "pages/ExternalSchematicDetailPage.h"
#include "pages/ShimuPostDetailPage.h"
#include "utils/StyleKit.h"
#include "utils/ThemeManager.h"

namespace {

void settle(int ms)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < ms)
        QApplication::processEvents(QEventLoop::AllEvents, 20);
}

void applyWorkspaceQss()
{
    QFile qssFile(QStringLiteral("styles/style.qss"));
    if (qssFile.open(QIODevice::ReadOnly | QIODevice::Text))
        qApp->setStyleSheet(StyleKit::resolve(QString::fromUtf8(qssFile.readAll())));
}

void report(bool ok, const QString &what)
{
    std::fprintf(stderr, "[%s] %s\n", ok ? " ok " : "FAIL", qPrintable(what));
}

QPushButton *findButton(QWidget *root, const QString &text)
{
    const QList<QPushButton *> buttons = root->findChildren<QPushButton *>();
    for (QPushButton *button : buttons)
    {
        if (button->text() == text && button->isEnabled())
            return button;
    }
    return nullptr;
}

QStringList schematicsFiles(const QString &instancePath)
{
    QDir dir(instancePath + QStringLiteral("/schematics"));
    QStringList names;
    const QFileInfoList files = dir.entryInfoList(QDir::Files, QDir::Name);
    for (const QFileInfo &info : files)
        names << QStringLiteral("%1 (%2 bytes)").arg(info.fileName()).arg(info.size());
    return names;
}

} // namespace

int main(int argc, char **argv)
{
    QApplication app(argc, argv);

    // 探针不碰用户自己的设置与实例
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope,
                       QDir::tempPath() + QStringLiteral("/blockbox_ext_schematic_probe"));

    QDir().mkpath(QStringLiteral("probe_out"));
    const QString instancePath =
        QDir::tempPath() + QStringLiteral("/blockbox_ext_probe_instance");
    QDir(instancePath).removeRecursively();
    QDir().mkpath(instancePath + QStringLiteral("/schematics"));

    ThemeManager::instance()->applyThemeColor();
    applyWorkspaceQss();
    QApplication::processEvents();

    {
        ExternalSchematicDetailPage page;
        page.resize(1240, 1200);
        page.setInstancePath(instancePath);

        BuildSchematicInfo listed;
        listed.slug = QStringLiteral("roman-style-house");
        listed.title = QStringLiteral("Roman Style House");
        listed.category = QStringLiteral("Structure");
        listed.dimension = QStringLiteral("27 x 21 x 28");
        listed.previewUrl =
            QStringLiteral("https://img.buildschematics.com/cc4dc19d-ed2b-426b-a4ee-a5eb89688120.jpg");

        page.openBuildSchematicItem(listed);
        page.show();
        settle(6000);
        page.grab().save(QStringLiteral("probe_out/external_bs_top.png"));

        // 滚到底看材料清单
        if (auto *scroll = page.findChild<QScrollArea *>()) {
            scroll->verticalScrollBar()->setValue(scroll->verticalScrollBar()->maximum() / 2);
            settle(400);
            page.grab().save(QStringLiteral("probe_out/external_bs_middle.png"));
            scroll->verticalScrollBar()->setValue(scroll->verticalScrollBar()->maximum());
            settle(400);
            page.grab().save(QStringLiteral("probe_out/external_bs_bottom.png"));
            scroll->verticalScrollBar()->setValue(0);
            settle(200);
        }

        QPushButton *download = findButton(&page, QStringLiteral("下载投影"));
        report(download != nullptr, QStringLiteral("BuildSchematics 详情页左栏有下载主按钮"));

        // 窄窗口（手机 / 小窗）应自动叠成一栏
        page.resize(760, 1200);
        settle(600);
        page.grab().save(QStringLiteral("probe_out/external_bs_narrow.png"));
        page.resize(1240, 1200);
        settle(400);

        if (download) {
            download->click();
            settle(15000);
            const QStringList files = schematicsFiles(instancePath);
            report(!files.isEmpty(), QStringLiteral("BuildSchematics 文件落进 schematics：%1")
                                          .arg(files.join(QStringLiteral(", "))));
        }
    }

    QDir(instancePath + QStringLiteral("/schematics")).removeRecursively();

    {
        ExternalSchematicDetailPage page;
        page.resize(1240, 1200);
        page.setInstancePath(instancePath);

        RedenSchematicInfo item;
        item.key = QStringLiteral("29c89d27-6559-49d0-826a-b646ef0d4670");
        item.name = QStringLiteral("史上最小，方便收集，可无脑堆叠的二倍速单片打包机");
        item.type = QStringLiteral("LitematicaShare");
        item.authorName = QStringLiteral("DDPOI");
        item.imageUrl = QStringLiteral(
            "https://static.redenmc.com/hashed/e6990e99f4ed742323d6130256f03b1d.jpg");

        page.openRedenItem(item);
        page.show();
        settle(15000);
        page.grab().save(QStringLiteral("probe_out/external_reden_top.png"));

        if (auto *scroll = page.findChild<QScrollArea *>()) {
            scroll->verticalScrollBar()->setValue(scroll->verticalScrollBar()->maximum());
            settle(400);
            page.grab().save(QStringLiteral("probe_out/external_reden_bottom.png"));
            scroll->verticalScrollBar()->setValue(0);
            settle(200);
        }

        QPushButton *download = findButton(&page, QStringLiteral("下载投影"));
        report(download != nullptr, QStringLiteral("Reden 详情页左栏有下载主按钮"));
        if (download) {
            download->click();
            settle(12000);
            const QStringList files = schematicsFiles(instancePath);
            report(!files.isEmpty(),
                   QStringLiteral("Reden 文件落进 schematics：%1").arg(files.join(QStringLiteral(", "))));
        }
    }

    // ── 拾木空间：与上面两页同一套骨架（左栏下载 + 右栏展示图 / 详细信息）──
    {
        ShimuPostDetailPage page;
        page.resize(1200, 1200);
        page.setInstancePath(QString());

        ShimuPostInfo post;
        post.postId = 1;
        post.title = QStringLiteral("中世纪风车磨坊 · 主世界 + 下界双版本");
        post.categoryName = QStringLiteral("建筑");
        post.authorName = QStringLiteral("建筑木头");
        post.createTime = QStringLiteral("2026-11-20 21:30:00");
        post.viewCount = 1234;
        post.likeCount = 56;
        post.commentCount = 7;
        post.collectCount = 12;
        post.isFeatured = true;
        post.summary = QStringLiteral(
            "一套可以直接放的世界建筑投影：风车主体 35×25×35，带可旋转的风叶与内部楼梯，"
            "主世界与下界各有一份，材料以云杉木和白墙为主。");

        ShimuFileInfo file;
        file.name = QStringLiteral("windmill.litematic");
        file.size = 5242880;
        file.tag = QStringLiteral("投影");
        post.files.append(file);

        page.openPost(post);
        page.show();
        settle(3000);
        page.grab().save(QStringLiteral("probe_out/shimu_detail_top.png"));
        report(true, QStringLiteral("拾木空间详情页渲染完成"));
    }

    return 0;
}
