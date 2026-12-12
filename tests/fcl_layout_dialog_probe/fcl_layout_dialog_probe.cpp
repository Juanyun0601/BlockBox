/**
 * @file   fcl_layout_dialog_probe.cpp
 * @brief  「下载 FCL 布局」弹窗尺寸探针
 *
 * 现象：安卓上这个弹窗的居中卡片写死成最小 520x340，手机整屏又按 0.6 缩放，
 * 换算到应用逻辑坐标后横屏可用区约 1333x600，卡片只占屏宽三成多、屏高一半多，
 * 列表只露一两行，用户反馈「居中窗口太小」。
 *
 * 这里按手机横屏 / 竖屏 / 平板 / 桌面四种宿主尺寸各开一次弹窗，量卡片与列表的
 * 实际尺寸并截图：
 *   probe_out/fcl_dialog_mobile_land.png  （手机横屏 1333x600）
 *   probe_out/fcl_dialog_mobile_port.png  （手机竖屏 600x1333）
 *   probe_out/fcl_dialog_tablet.png       （平板 1700x1100）
 *   probe_out/fcl_dialog_desktop.png      （桌面对照 1600x900）
 *
 * 判定：手机 / 平板上卡片铺满可用区（>= 宿主 0.85），列表高度占卡片 45% 以上；
 * 桌面端尺寸与改动前一致（520x340 ~ 780x660）。退出码 0 = 全部断言通过。
 */
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QTest>
#include <QWidget>

#include "components/AppDialogBase.h"
#include "utils/FclLayout.h"
#include "utils/MobileControlSettings.h"

#define private public
#include "components/FclLayoutDownloadDialog.h"
#undef private

#include <cstdio>

namespace
{

int g_failures = 0;

void expect(const char *label, bool condition)
{
    std::fprintf(stderr, "[probe] %-56s %s\n", label, condition ? "OK" : "FAIL");
    if (!condition)
        ++g_failures;
}

QVector<FclLayout::RepoEntry> fakeEntries()
{
    struct Sample
    {
        const char *id;
        const char *name;
        const char *intro;
        int device;
        int category;
    };
    const Sample samples[] = {
        {"pvp-mobile-01", "PVP 竞技（四指）",
         "左上摇杆 + 右侧攻击、使用，适合手机四指操作，带疾跑和潜行。", 0, 1},
        {"survival-02", "生存常用（六键）",
         "背包、丢弃、下蹲、跳跃集中在右侧，挖矿时手不用来回换位置。", 0, 2},
        {"building-03", "建筑视角（双摇杆）",
         "右摇杆负责视角，放置与破坏分开两个键，盖房子时不容易点错。", 0, 2},
        {"tablet-04", "平板横屏（大按钮）",
         "按平板尺寸放大按钮，摇杆偏心摆放，双手托着平板也能按到。", 1, 3},
        {"minimal-05", "极简（四键）",
         "只留摇杆、跳跃、攻击、使用，界面最干净，适合小屏手机。", 0, 1},
        {"keyboard-06", "键鼠映射参考", "把 FCL 的键鼠映射当模板，方便自己改一套。", 2, 4},
    };

    QVector<FclLayout::RepoEntry> entries;
    for (const Sample &sample : samples)
    {
        FclLayout::RepoEntry entry;
        entry.id = QString::fromLatin1(sample.id);
        entry.name = QString::fromUtf8(sample.name);
        entry.introduction = QString::fromUtf8(sample.intro);
        entry.devices = {sample.device};
        entry.categories = {sample.category};
        entries.append(entry);
    }
    return entries;
}

QVector<FclLayout::RepoCategory> fakeCategories()
{
    QVector<FclLayout::RepoCategory> categories;
    const struct
    {
        int id;
        const char *zh;
        const char *en;
    } samples[] = {
        {1, "PVP", "PVP"}, {2, "生存", "Survival"}, {3, "综合", "General"}, {4, "其他", "Other"}};
    for (const auto &sample : samples)
    {
        FclLayout::RepoCategory category;
        category.id = sample.id;
        category.nameZh = QString::fromUtf8(sample.zh);
        category.nameEn = QString::fromLatin1(sample.en);
        categories.append(category);
    }
    return categories;
}

/// 灌一份假列表并让状态栏说清楚有几条（探针不等网络）
void fillEntries(FclLayoutDownloadDialog &dialog)
{
    if (dialog.m_entries.isEmpty())
        dialog.m_entries = fakeEntries();
    if (dialog.m_categories.isEmpty())
        dialog.m_categories = fakeCategories();
    dialog.m_loadFailed = false;
    dialog.setLoading(false);
    dialog.rebuildList();
}

struct CaseResult
{
    QSize host;
    QSize card;
    QSize list;
};

CaseResult runCase(const QString &label, const QSize &hostSize, bool mobile,
                   const QString &shotPath)
{
    if (mobile)
        qputenv("BLOCKBOX_MOBILE_UI", "1");
    else
        qunsetenv("BLOCKBOX_MOBILE_UI");

    QWidget host;
    host.setObjectName(QStringLiteral("probeHost"));
    host.setStyleSheet(QStringLiteral("QWidget#probeHost { background-color: #10161c; }"));
    host.resize(hostSize);
    host.show();
    QTest::qWait(80);

    FclLayoutDownloadDialog dialog(&host);
    expect(qPrintable(QStringLiteral("%1: 手机形态标记 %2").arg(label, mobile ? "开" : "关")),
           dialog.m_mobileMode == mobile);
    dialog.show();
    QTest::qWait(200);
    fillEntries(dialog);
    QTest::qWait(80);

    QWidget *card = dialog.findChild<QWidget *>(QStringLiteral("fclDownloadCard"));
    expect(qPrintable(QStringLiteral("%1: 卡片存在").arg(label)), card != nullptr);

    CaseResult result{hostSize, QSize(), QSize()};
    if (card)
    {
        result.card = card->size();
        if (dialog.m_scroll)
            result.list = dialog.m_scroll->size();
    }

    std::fprintf(stderr,
                 "[probe] %s 宿主 %dx%d → 卡片 %dx%d，列表 %dx%d（%.0f%% 卡高）\n",
                 qPrintable(label), hostSize.width(), hostSize.height(), result.card.width(),
                 result.card.height(), result.list.width(), result.list.height(),
                 result.card.height() > 0
                     ? 100.0 * result.list.height() / result.card.height()
                     : 0.0);

    const QPixmap shot = dialog.grab();
    const bool saved = shot.save(shotPath);
    std::fprintf(stderr, "[probe] shot %s %dx%d %s\n", qPrintable(shotPath), shot.width(),
                 shot.height(), saved ? "ok" : "FAILED");
    expect(qPrintable(QStringLiteral("%1: 截图已保存").arg(label)), saved);

    const int rows = dialog.m_listBody
                         ? dialog.m_listBody->findChildren<QWidget *>(
                               QStringLiteral("fclDownloadEntry")).size()
                         : 0;
    expect(qPrintable(QStringLiteral("%1: 列表行已铺开（%2 行）").arg(label).arg(rows)), rows > 0);

    dialog.hide();
    host.hide();
    return result;
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QString outDir = QDir::currentPath() + QStringLiteral("/probe_out");
    QDir().mkpath(outDir);
    std::fprintf(stderr, "[probe] 输出目录 %s\n", qPrintable(outDir));

    // ── 手机横屏：800x360dp 的机器整屏按 0.6 缩放 ⇒ 逻辑可用区约 1333x600 ──
    const CaseResult land = runCase(QStringLiteral("手机横屏"), QSize(1333, 600), true,
                                    outDir + QStringLiteral("/fcl_dialog_mobile_land.png"));
    expect("手机横屏: 卡片铺满屏宽（>= 宿主 85%）", land.card.width() >= land.host.width() * 0.85);
    expect("手机横屏: 卡片铺满屏高（>= 宿主 85%）",
           land.card.height() >= land.host.height() * 0.85);
    expect("手机横屏: 列表高度占卡片 45% 以上",
           land.list.height() >= land.card.height() * 0.45);

    // ── 手机竖屏：360x600dp ⇒ 逻辑约 600x1000（更高就被本机显示器高度截断了） ──
    const CaseResult port = runCase(QStringLiteral("手机竖屏"), QSize(600, 1000), true,
                                    outDir + QStringLiteral("/fcl_dialog_mobile_port.png"));
    expect("手机竖屏: 卡片铺满屏宽（>= 宿主 85%）", port.card.width() >= port.host.width() * 0.85);
    expect("手机竖屏: 卡片铺满屏高（>= 宿主 85%）",
           port.card.height() >= port.host.height() * 0.85);
    expect("手机竖屏: 列表高度占卡片 45% 以上",
           port.list.height() >= port.card.height() * 0.45);

    // ── 平板：1024x660dp ⇒ 逻辑约 1700x1100 ──
    const CaseResult tablet = runCase(QStringLiteral("平板"), QSize(1700, 1100), true,
                                      outDir + QStringLiteral("/fcl_dialog_tablet.png"));
    expect("平板: 卡片铺满可用区", tablet.card.width() >= tablet.host.width() * 0.85
                                      && tablet.card.height() >= tablet.host.height() * 0.85);

    // ── 桌面：尺寸不应被手机端的改动带跑 ──
    const CaseResult desk = runCase(QStringLiteral("桌面"), QSize(1600, 900), false,
                                    outDir + QStringLiteral("/fcl_dialog_desktop.png"));
    expect("桌面: 卡片宽度仍在 520~780",
           desk.card.width() >= 520 && desk.card.width() <= 780);
    expect("桌面: 卡片高度仍在 340~660",
           desk.card.height() >= 340 && desk.card.height() <= 660);

    if (g_failures == 0)
        std::fprintf(stderr, "[probe] 全部通过\n");
    else
        std::fprintf(stderr, "[probe] 失败 %d 项\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
