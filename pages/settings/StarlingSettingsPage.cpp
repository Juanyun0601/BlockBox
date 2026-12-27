/**
 * @file   StarlingSettingsPage.cpp
 * @brief  安卓端内置 Rust 版（Starling/Sunrise）设置页实现
 * @author BlockBox Team
 * @date   2026-12-26
 */
#include "StarlingSettingsPage.h"

#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include "components/CollapsibleSectionCard.h"
#include "components/CustomCheckBox.h"
#include "components/NotificationManager.h"
#include "utils/horizon/HorizonAndroidApp.h"

namespace {

QLabel *makeDescLabel(const QString &text, QWidget *parent)
{
    QLabel *label = new QLabel(text, parent);
    label->setObjectName("settingDesc");
    label->setWordWrap(true);
    return label;
}

} // namespace

StarlingSettingsPage::StarlingSettingsPage(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    QScrollArea *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    QWidget *content = new QWidget(scroll);
    QVBoxLayout *layout = new QVBoxLayout(content);
    layout->setContentsMargins(24, 8, 24, 24);
    layout->setSpacing(14);

    QLabel *title = new QLabel(tr("Rust 版设置"), content);
    title->setObjectName("listTitle");
    layout->addWidget(title);

    QLabel *subtitle = new QLabel(
        tr("这些设置直接写进内置 Rust 版的 android-launcher.json，由内置 Starling/Sunrise 引擎使用；"
           "不同配置共用这一份画面和性能设置。"),
        content);
    subtitle->setObjectName("sectionSubtitle");
    subtitle->setWordWrap(true);
    layout->addWidget(subtitle);

    // ── 画面 ──
    QVBoxLayout *displayCard = createCard(layout, tr("画面与显示"));

    m_renderer = makeCombo(displayCard->parentWidget(),
                           {{tr("Vulkan / 兼容性（推荐）"), QStringLiteral("vulkan-compatibility")},
                            {tr("Vulkan / GPU 批处理"), QStringLiteral("vulkan")},
                            {tr("OpenGL ES / 实验性"), QStringLiteral("open-gl")}});
    m_renderer->setToolTip(tr("Vulkan 兼容性适合大多数手机；GPU 批处理适合硬件较好、驱动较新的设备。"));
    appendRow(displayCard, tr("渲染器"), tr("Vulkan 兼容性 / GPU 批处理 / OpenGL ES（实验性）。"))
        ->addWidget(m_renderer);
    bindCombo(m_renderer, QStringLiteral("renderer"));

    m_renderScale = makeCombo(displayCard->parentWidget(),
                              {{QStringLiteral("25%"), QStringLiteral("25")},
                               {QStringLiteral("50%"), QStringLiteral("50")},
                               {QStringLiteral("67%"), QStringLiteral("67")},
                               {QStringLiteral("75%"), QStringLiteral("75")},
                               {QStringLiteral("85%"), QStringLiteral("85")},
                               {QStringLiteral("100%"), QStringLiteral("100")},
                               {QStringLiteral("125%"), QStringLiteral("125")},
                               {QStringLiteral("150%"), QStringLiteral("150")},
                               {QStringLiteral("175%"), QStringLiteral("175")},
                               {QStringLiteral("200%"), QStringLiteral("200")}});
    m_renderScale->setToolTip(tr("降低渲染分辨率可以提升帧率，像素会变少但 UI 保持清晰。"));
    appendRow(displayCard, tr("渲染比例"),
              tr("内部渲染分辨率；越高性能越好，越低越省电。"))
        ->addWidget(m_renderScale);
    bindCombo(m_renderScale, QStringLiteral("render_scale"), true);

    m_uiScale = makeCombo(displayCard->parentWidget(),
                          {{tr("自动（按手机 DPI）"), QStringLiteral("0")},
                           {QStringLiteral("85%"), QStringLiteral("85")},
                           {QStringLiteral("100%"), QStringLiteral("100")},
                           {QStringLiteral("115%"), QStringLiteral("115")},
                           {QStringLiteral("130%"), QStringLiteral("130")}});
    m_uiScale->setToolTip(tr("Starling 启动器自己的界面缩放，不是游戏内 UI 缩放。"));
    appendRow(displayCard, tr("启动器界面缩放"),
              tr("让启动器里的按钮、文字和列表更适合手机屏幕。"))
        ->addWidget(m_uiScale);
    bindCombo(m_uiScale, QStringLiteral("ui_scale_percent"), true);

    m_orientation = makeCombo(displayCard->parentWidget(),
                              {{tr("横屏（跟随传感器）"), QStringLiteral("landscape")},
                               {tr("竖屏（跟随传感器）"), QStringLiteral("portrait")},
                               {tr("横屏（反向）"), QStringLiteral("reverse-landscape")},
                               {tr("竖屏（反向）"), QStringLiteral("reverse-portrait")},
                               {tr("自动旋转"), QStringLiteral("auto")}});
    appendRow(displayCard, tr("屏幕方向"), tr("游戏和启动器使用的屏幕方向。"))
        ->addWidget(m_orientation);
    bindCombo(m_orientation, QStringLiteral("orientation"));

    // ── 操作 ──
    QVBoxLayout *controlCard = createCard(layout, tr("操作"));
    m_inputHost = makeCombo(controlCard->parentWidget(),
                            {{tr("自动（跟随最近使用的设备）"), QStringLiteral("auto")},
                             {tr("触屏"), QStringLiteral("touch")},
                             {tr("键盘和鼠标"), QStringLiteral("keyboard-mouse")},
                             {tr("控制器"), QStringLiteral("controller")}});
    appendRow(controlCard, tr("输入方式"), tr("优先用触屏、键鼠还是手柄控制。"))
        ->addWidget(m_inputHost);
    bindCombo(m_inputHost, QStringLiteral("input_host"));

    m_keypadControls = makeCheck(controlCard->parentWidget());
    appendRow(controlCard, tr("按键控制"), tr("显示屏幕按键，适合没有触屏或外接键鼠时使用。"))
        ->addWidget(m_keypadControls);
    bindCheck(m_keypadControls, QStringLiteral("keypad_controls"));

    m_disableLauncherAnimations = makeCheck(controlCard->parentWidget());
    appendRow(controlCard, tr("关闭启动器动画"), tr("减少启动器界面动画，让低性能手机更流畅。"))
        ->addWidget(m_disableLauncherAnimations);
    bindCheck(m_disableLauncherAnimations, QStringLiteral("disable_launcher_animations"));

    m_disableGameAnimations = makeCheck(controlCard->parentWidget());
    appendRow(controlCard, tr("关闭游戏动画"), tr("关闭游戏里的界面动画。"))
        ->addWidget(m_disableGameAnimations);
    bindCheck(m_disableGameAnimations, QStringLiteral("disable_game_animations"));

    // ── 性能 ──
    QVBoxLayout *perfCard = createCard(layout, tr("性能"));
    m_superPerf = makeCheck(perfCard->parentWidget());
    appendRow(perfCard, tr("极限性能模式"), tr("优先最高帧率，可能增加耗电和发热。"))
        ->addWidget(m_superPerf);
    bindCheck(m_superPerf, QStringLiteral("super_perf_mode"));

    m_batteryPerf = makeCheck(perfCard->parentWidget());
    appendRow(perfCard, tr("省电模式"), tr("限制性能来降低耗电。"))
        ->addWidget(m_batteryPerf);
    bindCheck(m_batteryPerf, QStringLiteral("battery_perf_mode"));

    m_maxFps = makeCheck(perfCard->parentWidget());
    appendRow(perfCard, tr("解除帧率限制"), tr("允许游戏使用更高帧率，可能增加耗电和发热。"))
        ->addWidget(m_maxFps);
    bindCheck(m_maxFps, QStringLiteral("max_fps_mode"));

    m_fastChunkUpload = makeCheck(perfCard->parentWidget());
    appendRow(perfCard, tr("快速上传区块"), tr("加快区块数据上传（默认开启）。"))
        ->addWidget(m_fastChunkUpload);
    bindCheck(m_fastChunkUpload, QStringLiteral("fast_chunk_upload"));

    m_leafCulling = makeCheck(perfCard->parentWidget());
    appendRow(perfCard, tr("树叶剔除（实验性）"),
              tr("减少看不见的树叶绘制，可能影响部分树叶外观。"))
        ->addWidget(m_leafCulling);
    bindCheck(m_leafCulling, QStringLiteral("experimental_leaf_culling"));

    m_recordPerformance = makeCheck(perfCard->parentWidget());
    appendRow(perfCard, tr("记录性能数据"), tr("记录性能样本，方便诊断卡顿。"))
        ->addWidget(m_recordPerformance);
    bindCheck(m_recordPerformance, QStringLiteral("record_performance"));

    m_gpuProfile = makeCheck(perfCard->parentWidget());
    appendRow(perfCard, tr("GPU 性能配置"), tr("使用引擎的 GPU 性能配置。"))
        ->addWidget(m_gpuProfile);
    bindCheck(m_gpuProfile, QStringLiteral("gpu_profile"));

    // ── 资源来源 ──
    QVBoxLayout *sourceCard = createCard(layout, tr("资源下载源"));
    m_shaderSource = makeCombo(sourceCard->parentWidget(),
                               {{tr("Starling / Sunrise"), QStringLiteral("sunrise")},
                                {tr("Modrinth"), QStringLiteral("modrinth")}});
    appendRow(sourceCard, tr("光影包来源"), tr("在 Starling 的 Shaders 页里优先显示哪个站点的光影。"))
        ->addWidget(m_shaderSource);
    bindCombo(m_shaderSource, QStringLiteral("shader_source"));

    m_modSource = makeCombo(sourceCard->parentWidget(),
                            {{tr("Starling / Sunrise"), QStringLiteral("sunrise")},
                             {tr("Modrinth"), QStringLiteral("modrinth")}});
    appendRow(sourceCard, tr("模组来源"), tr("在 Starling 的 Mods 页里优先显示哪个站点的模组。"))
        ->addWidget(m_modSource);
    bindCombo(m_modSource, QStringLiteral("mod_source"));

    m_status = new QLabel(content);
    m_status->setObjectName("hintLabel");
    layout->addWidget(m_status);
    layout->addStretch();

    setStatus(tr("修改会立即保存；重新进入游戏或启动器后生效。"));

    scroll->setWidget(content);
    outer->addWidget(scroll);

    refresh();
}

QVBoxLayout *StarlingSettingsPage::createCard(QVBoxLayout *parentLayout, const QString &title)
{
    CollapsibleSectionCard *card = new CollapsibleSectionCard(title, false);
    parentLayout->addWidget(card);
    return card->contentLayout();
}

QComboBox *StarlingSettingsPage::makeCombo(QWidget *parent,
                                           const QVector<QPair<QString, QString>> &items)
{
    QComboBox *combo = new QComboBox(parent);
    combo->setMinimumWidth(230);
    for (const QPair<QString, QString> &item : items)
        combo->addItem(item.first, item.second);
    return combo;
}

CustomCheckBox *StarlingSettingsPage::makeCheck(QWidget *parent)
{
    CustomCheckBox *check = new CustomCheckBox(QString(), parent);
    check->setFixedWidth(44);
    return check;
}

QHBoxLayout *StarlingSettingsPage::appendRow(QVBoxLayout *cardLayout, const QString &title,
                                             const QString &desc, const QString &help)
{
    Q_UNUSED(help)
    QFrame *row = new QFrame();
    row->setObjectName("settingRow");
    row->setAttribute(Qt::WA_StyledBackground, true);

    QHBoxLayout *rowLayout = new QHBoxLayout(row);
    rowLayout->setContentsMargins(24, 16, 24, 16);
    rowLayout->setSpacing(20);

    QWidget *info = new QWidget(row);
    info->setObjectName("settingInfo");
    QVBoxLayout *infoLayout = new QVBoxLayout(info);
    infoLayout->setContentsMargins(0, 0, 0, 0);
    infoLayout->setSpacing(4);

    QLabel *titleLabel = new QLabel(title, info);
    titleLabel->setObjectName("settingTitle");
    infoLayout->addWidget(titleLabel);

    QLabel *descLabel = makeDescLabel(desc, info);
    infoLayout->addWidget(descLabel);

    rowLayout->addWidget(info, 1);
    cardLayout->addWidget(row);

    Row filterRow;
    filterRow.widget = row;
    filterRow.searchText = title + QLatin1Char(' ') + desc;
    m_rows.append(filterRow);
    return rowLayout;
}

void StarlingSettingsPage::bindCombo(QComboBox *combo, const QString &key, bool numeric)
{
    connect(combo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this, combo, key, numeric](int index) {
        const QString value = combo->itemData(index).toString();
        if (value.isEmpty())
            return;
        QJsonObject patch;
        patch.insert(key, numeric ? QJsonValue(value.toInt()) : QJsonValue(value));
        save(patch);
    });
}

void StarlingSettingsPage::bindCheck(CustomCheckBox *check, const QString &key)
{
    connect(check, &CustomCheckBox::toggled, this, [this, key](bool checked) {
        QJsonObject patch;
        patch.insert(key, checked);
        save(patch);
    });
}

void StarlingSettingsPage::setStatus(const QString &text, bool error)
{
    if (!m_status)
        return;
    m_status->setText(text);
    m_status->setStyleSheet(error ? QStringLiteral("color:#DC2626;")
                                  : QStringLiteral("color:#64748B;"));
}

void StarlingSettingsPage::save(const QJsonObject &patch)
{
    QString error;
    if (!HorizonAndroidApp::updateLauncherSettings(patch, &error)) {
        setStatus(error, true);
        NotificationManager::showError(this, error);
        return;
    }
    setStatus(tr("已保存；重新进入游戏或启动器后生效。"));
    emit settingChanged();
}

void StarlingSettingsPage::refresh()
{
    const QJsonObject config = HorizonAndroidApp::launcherSettings();

    auto selectData = [](QComboBox *combo, const QString &value, const QString &fallback) {
        if (!combo)
            return;
        QSignalBlocker blocker(combo);
        int index = combo->findData(value);
        if (index < 0)
            index = combo->findData(fallback);
        combo->setCurrentIndex(index >= 0 ? index : 0);
    };
    auto setCheck = [](CustomCheckBox *check, bool checked) {
        if (!check)
            return;
        QSignalBlocker blocker(check);
        check->setChecked(checked);
    };

    const QString renderer = config.value(QStringLiteral("renderer"))
                                 .toString(QStringLiteral("vulkan-compatibility"));
    selectData(m_renderer, renderer, QStringLiteral("vulkan-compatibility"));

    int renderScale = config.contains(QStringLiteral("render_scale"))
                          ? config.value(QStringLiteral("render_scale")).toInt(100)
                          : 100;
    if (renderScale <= 0)
        renderScale = 100;
    selectData(m_renderScale, QString::number(renderScale), QStringLiteral("100"));

    selectData(m_uiScale,
               QString::number(config.value(QStringLiteral("ui_scale_percent")).toInt(0)),
               QStringLiteral("0"));

    selectData(m_orientation,
               config.value(QStringLiteral("orientation")).toString(QStringLiteral("landscape")),
               QStringLiteral("landscape"));

    selectData(m_inputHost,
               config.value(QStringLiteral("input_host")).toString(QStringLiteral("auto")),
               QStringLiteral("auto"));

    QString shaderSource = config.value(QStringLiteral("shader_source"))
                               .toString(QStringLiteral("sunrise"));
    if (shaderSource == QStringLiteral("horizon"))
        shaderSource = QStringLiteral("sunrise");
    selectData(m_shaderSource, shaderSource, QStringLiteral("sunrise"));

    QString modSource = config.value(QStringLiteral("mod_source"))
                            .toString(QStringLiteral("sunrise"));
    if (modSource == QStringLiteral("horizon"))
        modSource = QStringLiteral("sunrise");
    selectData(m_modSource, modSource, QStringLiteral("sunrise"));

    setCheck(m_keypadControls, config.value(QStringLiteral("keypad_controls")).toBool(false));
    setCheck(m_disableLauncherAnimations,
             config.value(QStringLiteral("disable_launcher_animations")).toBool(false));
    setCheck(m_disableGameAnimations,
             config.value(QStringLiteral("disable_game_animations")).toBool(false));
    setCheck(m_superPerf, config.value(QStringLiteral("super_perf_mode")).toBool(false));
    setCheck(m_batteryPerf, config.value(QStringLiteral("battery_perf_mode")).toBool(false));
    setCheck(m_maxFps, config.value(QStringLiteral("max_fps_mode")).toBool(false));
    setCheck(m_fastChunkUpload,
             config.value(QStringLiteral("fast_chunk_upload")).toBool(true));
    setCheck(m_leafCulling,
             config.value(QStringLiteral("experimental_leaf_culling")).toBool(false));
    setCheck(m_recordPerformance,
             config.value(QStringLiteral("record_performance")).toBool(false));
    setCheck(m_gpuProfile, config.value(QStringLiteral("gpu_profile")).toBool(false));
}

void StarlingSettingsPage::applyPageFilter(const QString &query)
{
    const QString needle = query.trimmed();
    for (const Row &row : m_rows) {
        if (row.widget)
            row.widget->setVisible(needle.isEmpty()
                                   || row.searchText.contains(needle, Qt::CaseInsensitive));
    }
}
