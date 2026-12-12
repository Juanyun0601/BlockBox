/**
 * @file   SettingsGraphicsPage.cpp
 * @brief  安卓端「图形层」设置页实现（渲染层 / 画面优化 / 图形层安装与自检）
 * @author BlockBox Team
 * @date   2026-12-12
 *
 * 安卓上跑 Java 版必须有一层图形层：窗口层（libglfw.so）把画面画到启动器给的
 * Surface 上，GL 翻译层把电脑版 OpenGL 翻译成手机的 OpenGL ES，再带上 LWJGL 的
 * 安卓原生库。这一页负责：看它现在能不能用、换一套渲染层、调画面参数，
 * 以及从依赖清单里安装它自己的更新包。
 */
#include "pages/SettingsPage.h"

#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPair>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>

#include <initializer_list>

#include "components/CustomCheckBox.h"
#include "components/OutlinedLabel.h"
#include "utils/MobileGraphicsSettings.h"
#include "utils/RuntimeDependencyManager.h"
#include "utils/android/AndroidGraphicsLayer.h"

namespace {

/** 图形层来源的说明文字 */
QString sourceText(const AndroidGraphicsLayer::Layer &layer)
{
    if (layer.dir.isEmpty())
        return QObject::tr("未找到");
    if (layer.source == AndroidGraphicsLayer::Source::Bundled)
        return QObject::tr("启动器内置");
    if (!layer.version.isEmpty())
        return QObject::tr("已安装图形层包 %1").arg(layer.version);
    return QObject::tr("已安装图形层包");
}

} // namespace

void SettingsPage::initGraphicsSettings()
{
    QVBoxLayout *layout = new QVBoxLayout(m_graphicsSettings);
    layout->setContentsMargins(24, 8, 24, 24);
    layout->setSpacing(16);

    // ── 标题栏（标题 + 恢复默认值）──
    QFrame *headerCard = new QFrame(m_graphicsSettings);
    headerCard->setObjectName(QStringLiteral("settingsHeaderCard"));
    headerCard->setAttribute(Qt::WA_StyledBackground, true);
    QHBoxLayout *headerLayout = new QHBoxLayout(headerCard);
    headerLayout->setContentsMargins(24, 12, 24, 12);
    headerLayout->setSpacing(12);

    OutlinedLabel *titleLabel = new OutlinedLabel(tr("图形层"), headerCard);
    titleLabel->setObjectName(QStringLiteral("sectionTitle"));
    headerLayout->addWidget(titleLabel);
    headerLayout->addStretch();

    QPushButton *restoreBtn = new QPushButton(tr("恢复默认值"), headerCard);
    restoreBtn->setObjectName(QStringLiteral("restoreDefaultsBtn"));
    headerLayout->addWidget(restoreBtn);
    layout->addWidget(headerCard);

    QLabel *hintLabel = new QLabel(
        tr("手机只有 OpenGL ES，电脑版 Minecraft 要跑起来得靠这一层把画面翻译过去。"
           "换渲染层或改画面参数后，下次启动游戏生效。"),
        m_graphicsSettings);
    hintLabel->setObjectName(QStringLiteral("keyBindDesc"));
    hintLabel->setWordWrap(true);
    layout->addWidget(hintLabel);

    auto makeCombo = [](std::initializer_list<QPair<QString, int>> items) {
        auto *combo = new QComboBox();
        for (const auto &item : items)
            combo->addItem(item.first, item.second);
        return combo;
    };
    auto syncCombo = [](QComboBox *combo, int value) {
        const int index = combo->findData(value);
        if (index >= 0)
            combo->setCurrentIndex(index);
    };

    // ── 图形层状态 ──
    QVBoxLayout *statusCard = createSettingsCard(layout, tr("图形层状态"));

    QHBoxLayout *stateRow = appendSettingRow(statusCard,
        tr("当前状态"),
        tr("启动游戏前会用这里的检查结果；缺窗口层或翻译层时游戏出不了画面。"));
    auto *stateBox = new QWidget();
    auto *stateLayout = new QVBoxLayout(stateBox);
    stateLayout->setContentsMargins(0, 0, 0, 0);
    stateLayout->setSpacing(4);
    m_gfxStatusLabel = new QLabel(tr("正在检测…"), stateBox);
    m_gfxStatusLabel->setObjectName(QStringLiteral("settingValueLabel"));
    m_gfxStatusLabel->setWordWrap(true);
    stateLayout->addWidget(m_gfxStatusLabel);
    m_gfxDetailLabel = new QLabel(QString(), stateBox);
    m_gfxDetailLabel->setObjectName(QStringLiteral("settingDescLabel"));
    m_gfxDetailLabel->setWordWrap(true);
    m_gfxDetailLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    stateLayout->addWidget(m_gfxDetailLabel);
    stateRow->addWidget(stateBox, 1);

    m_gfxPrepareBtn = new QPushButton(tr("重新检测"), stateBox);
    m_gfxPrepareBtn->setObjectName(QStringLiteral("settingActionBtn"));
    stateRow->addWidget(m_gfxPrepareBtn, 0, Qt::AlignTop);

    QHBoxLayout *installRow = appendSettingRow(statusCard,
        tr("图形层包"),
        tr("安装包自带一份图形层，开箱可用；这里可以从依赖清单安装更新包。"),
        tr("图形层包放在应用私有目录里，装上后会优先于内置的那一份使用。"), true);
    auto *installBox = new QWidget();
    auto *installLayout = new QHBoxLayout(installBox);
    installLayout->setContentsMargins(0, 0, 0, 0);
    installLayout->setSpacing(8);
    m_gfxInstallLabel = new QLabel(tr("尚未检查"), installBox);
    m_gfxInstallLabel->setObjectName(QStringLiteral("settingValueLabel"));
    m_gfxInstallLabel->setWordWrap(true);
    installLayout->addWidget(m_gfxInstallLabel, 1);
    m_gfxCheckBtn = new QPushButton(tr("检查更新"), installBox);
    m_gfxCheckBtn->setObjectName(QStringLiteral("settingActionBtn"));
    installLayout->addWidget(m_gfxCheckBtn);
    m_gfxInstallBtn = new QPushButton(tr("安装"), installBox);
    m_gfxInstallBtn->setObjectName(QStringLiteral("settingActionBtn"));
    m_gfxInstallBtn->setEnabled(false);
    installLayout->addWidget(m_gfxInstallBtn);
    m_gfxUninstallBtn = new QPushButton(tr("卸载"), installBox);
    m_gfxUninstallBtn->setObjectName(QStringLiteral("settingActionBtn"));
    m_gfxUninstallBtn->setEnabled(false);
    installLayout->addWidget(m_gfxUninstallBtn);
    installRow->addWidget(installBox, 1);

    // ── 渲染层 ──
    QVBoxLayout *renderCard = createSettingsCard(layout, tr("渲染层"));

    m_gfxRendererCombo = makeCombo({
        {tr("自动（推荐）"), static_cast<int>(MobileGraphicsSettings::Renderer::Auto)},
        {tr("GL4ES（老版本 / 低配更稳）"), static_cast<int>(MobileGraphicsSettings::Renderer::Gl4es)},
        {tr("MobileGlues（新版 / 光影）"), static_cast<int>(MobileGraphicsSettings::Renderer::MobileGlues)},
    });
    syncCombo(m_gfxRendererCombo, static_cast<int>(MobileGraphicsSettings::renderer()));
    QHBoxLayout *renderRow = appendSettingRow(renderCard,
        tr("图形翻译层"),
        tr("决定把电脑版 OpenGL 翻译成手机 GLES 的方式。"),
        tr("自动：1.17 及以后的版本用 MobileGlues，更早的版本用 GL4ES。"
           "GL4ES 只支持到 OpenGL 2.1，新版游戏选它会画面异常；"
           "MobileGlues 支持 OpenGL 3.2，新版与光影需要它。"));
    renderRow->addWidget(m_gfxRendererCombo);

    m_gfxRendererHint = new QLabel(QString(), m_graphicsSettings);
    m_gfxRendererHint->setObjectName(QStringLiteral("settingDescLabel"));
    m_gfxRendererHint->setWordWrap(true);
    renderRow->addWidget(m_gfxRendererHint, 1);

    // ── 画面优化（只对 GL4ES 生效）──
    QVBoxLayout *tuningCard = createSettingsCard(layout, tr("画面优化"));

    m_gfxTextureCombo = makeCombo({
        {tr("不压缩（画质最好）"), static_cast<int>(MobileGraphicsSettings::TextureScale::Off)},
        {tr("轻微"), static_cast<int>(MobileGraphicsSettings::TextureScale::Light)},
        {tr("中等（推荐）"), static_cast<int>(MobileGraphicsSettings::TextureScale::Medium)},
        {tr("明显（低配省显存）"), static_cast<int>(MobileGraphicsSettings::TextureScale::Strong)},
    });
    syncCombo(m_gfxTextureCombo, static_cast<int>(MobileGraphicsSettings::textureScale()));
    QHBoxLayout *textureRow = appendSettingRow(tuningCard,
        tr("纹理压缩"),
        tr("把材质压小一点换帧率，压缩越狠画面越糊。"),
        tr("只有 GL4ES 渲染层会用到这个设置；MobileGlues 按原图走。"));
    textureRow->addWidget(m_gfxTextureCombo);

    m_gfxMipmapCombo = makeCombo({
        {tr("关闭"), static_cast<int>(MobileGraphicsSettings::MipmapLevel::Off)},
        {tr("低"), static_cast<int>(MobileGraphicsSettings::MipmapLevel::Low)},
        {tr("标准（推荐）"), static_cast<int>(MobileGraphicsSettings::MipmapLevel::Standard)},
        {tr("高"), static_cast<int>(MobileGraphicsSettings::MipmapLevel::High)},
        {tr("最高"), static_cast<int>(MobileGraphicsSettings::MipmapLevel::Highest)},
    });
    syncCombo(m_gfxMipmapCombo, static_cast<int>(MobileGraphicsSettings::mipmapLevel()));
    QHBoxLayout *mipmapRow = appendSettingRow(tuningCard,
        tr("远景清晰度"),
        tr("等级越高远处方块越清楚，也越吃性能。"),
        tr("对应 GL4ES 的 mipmap 档位；关掉远处会闪，但最省性能。"));
    mipmapRow->addWidget(m_gfxMipmapCombo);

    m_gfxGles3Check = new CustomCheckBox(QString(), m_graphicsSettings);
    m_gfxGles3Check->setChecked(MobileGraphicsSettings::preferGles3());
    QHBoxLayout *gles3Row = appendSettingRow(tuningCard,
        tr("使用 OpenGL ES 3"),
        tr("让画面更接近电脑版的选项；老设备（只有 ES 2.0）别开。"),
        tr("对应 GL4ES 的 LIBGL_ES=3。开着时纹理与画面特性更完整，"
           "少数只支持 ES 2.0 的机器上会出现黑屏，关掉即可恢复。"));
    gles3Row->addWidget(m_gfxGles3Check);

    m_gfxNormalizeCheck = new CustomCheckBox(QString(), m_graphicsSettings);
    m_gfxNormalizeCheck->setChecked(MobileGraphicsSettings::normalizeNormals());
    QHBoxLayout *normalizeRow = appendSettingRow(tuningCard,
        tr("修正光照"),
        tr("部分设备上光照发黑、方块看着脏，勾上这个能修好。"),
        tr("对应 GL4ES 的法线归一（LIBGL_NORMALIZE）。"), true);
    normalizeRow->addWidget(m_gfxNormalizeCheck);

    // ── 启动行为 ──
    QVBoxLayout *launchCard = createSettingsCard(layout, tr("启动行为"));

    m_gfxAutoPrepareCheck = new CustomCheckBox(QString(), m_graphicsSettings);
    m_gfxAutoPrepareCheck->setChecked(MobileGraphicsSettings::autoPrepare());
    QHBoxLayout *autoPrepareRow = appendSettingRow(launchCard,
        tr("启动前检查图形层"),
        tr("每次启动游戏前把图形层加载一遍：缺库时立刻说明缺什么，而不是进游戏后才黑屏。关掉后照旧启动，适合自己排查问题时用。"), QString(), true);
    autoPrepareRow->addWidget(m_gfxAutoPrepareCheck);

    // ── 信号 ──
    connect(restoreBtn, &QPushButton::clicked, this, [this, syncCombo]() {
        MobileGraphicsSettings::resetToDefaults();
        if (m_gfxRendererCombo)
            syncCombo(m_gfxRendererCombo, static_cast<int>(MobileGraphicsSettings::renderer()));
        if (m_gfxTextureCombo)
            syncCombo(m_gfxTextureCombo, static_cast<int>(MobileGraphicsSettings::textureScale()));
        if (m_gfxMipmapCombo)
            syncCombo(m_gfxMipmapCombo, static_cast<int>(MobileGraphicsSettings::mipmapLevel()));
        if (m_gfxGles3Check)
            m_gfxGles3Check->setChecked(MobileGraphicsSettings::preferGles3());
        if (m_gfxNormalizeCheck)
            m_gfxNormalizeCheck->setChecked(MobileGraphicsSettings::normalizeNormals());
        if (m_gfxAutoPrepareCheck)
            m_gfxAutoPrepareCheck->setChecked(MobileGraphicsSettings::autoPrepare());
        refreshGraphicsLayerStatus();
    });

    connect(m_gfxRendererCombo, &QComboBox::currentIndexChanged, this, [this](int) {
        MobileGraphicsSettings::setRenderer(static_cast<MobileGraphicsSettings::Renderer>(
            m_gfxRendererCombo->currentData().toInt()));
        refreshGraphicsLayerStatus();
    });
    connect(m_gfxTextureCombo, &QComboBox::currentIndexChanged, this, [this](int) {
        MobileGraphicsSettings::setTextureScale(
            static_cast<MobileGraphicsSettings::TextureScale>(m_gfxTextureCombo->currentData().toInt()));
    });
    connect(m_gfxMipmapCombo, &QComboBox::currentIndexChanged, this, [this](int) {
        MobileGraphicsSettings::setMipmapLevel(
            static_cast<MobileGraphicsSettings::MipmapLevel>(m_gfxMipmapCombo->currentData().toInt()));
    });
    connect(m_gfxGles3Check, &CustomCheckBox::toggled, this, [](bool checked) {
        MobileGraphicsSettings::setPreferGles3(checked);
    });
    connect(m_gfxNormalizeCheck, &CustomCheckBox::toggled, this, [](bool checked) {
        MobileGraphicsSettings::setNormalizeNormals(checked);
    });
    connect(m_gfxAutoPrepareCheck, &CustomCheckBox::toggled, this, [](bool checked) {
        MobileGraphicsSettings::setAutoPrepare(checked);
    });

    // 重新检测：不只查文件，还真的把库加载一遍，失败原因当场显示
    connect(m_gfxPrepareBtn, &QPushButton::clicked, this, [this]() {
        AndroidGraphicsLayer::Layer layer = AndroidGraphicsLayer::resolve();
        QString error;
        const bool ok = AndroidGraphicsLayer::prepare(layer, &error);
        if (m_gfxStatusLabel) {
            m_gfxStatusLabel->setText(ok ? tr("图形层已就绪：%1").arg(layer.rendererName)
                                         : tr("图形层不可用：%1").arg(error));
        }
        if (m_gfxDetailLabel) {
            m_gfxDetailLabel->setText(ok
                ? tr("来源：%1　目录：%2").arg(sourceText(layer), layer.dir)
                : layer.detail);
        }
    });

    if (AndroidGraphicsLayer::isSupported()) {
        // 依赖通道装的图形层包：检查更新 / 安装 / 卸载
        RuntimeDependencyManager *deps = RuntimeDependencyManager::instance();
        connect(m_gfxCheckBtn, &QPushButton::clicked, this, [this, deps]() {
            if (deps->isChecking()) {
                return;
            }
            if (m_gfxInstallLabel)
                m_gfxInstallLabel->setText(tr("正在检查图形层更新…"));
            connect(deps, &RuntimeDependencyManager::checkFinished, this,
                    [this](bool, const QString &) { refreshGraphicsLayerStatus(); },
                    Qt::SingleShotConnection);
            deps->checkForUpdates(this, true);
        });
        connect(m_gfxInstallBtn, &QPushButton::clicked, this, [deps]() {
            for (const RuntimeDependency &dependency : deps->dependencies()) {
                if (dependency.kind.compare(QStringLiteral("graphics"), Qt::CaseInsensitive) == 0
                    && dependency.isDownloadable()) {
                    deps->install(dependency.id);
                    return;
                }
            }
        });
        connect(m_gfxUninstallBtn, &QPushButton::clicked, this, [this, deps]() {
            for (const RuntimeDependency &dependency : deps->dependencies()) {
                if (dependency.kind.compare(QStringLiteral("graphics"), Qt::CaseInsensitive) == 0
                    && dependency.installed) {
                    deps->remove(dependency.id);
                    refreshGraphicsLayerStatus();
                    return;
                }
            }
        });
        connect(deps, &RuntimeDependencyManager::installFinished, this,
                [this](const QString &, bool, const QString &) { refreshGraphicsLayerStatus(); });
        connect(deps, &RuntimeDependencyManager::dependenciesChanged, this,
                [this]() { refreshGraphicsLayerStatus(); });
    }

    refreshGraphicsLayerStatus();
}

void SettingsPage::refreshGraphicsLayerStatus()
{
    if (!m_gfxStatusLabel) {
        return;
    }

    const AndroidGraphicsLayer::Layer layer = AndroidGraphicsLayer::resolve();

    if (m_gfxStatusLabel) {
        m_gfxStatusLabel->setText(layer.ready
            ? tr("已就绪：%1（%2）").arg(layer.rendererName, sourceText(layer))
            : tr("不可用：%1").arg(layer.detail));
    }
    if (m_gfxDetailLabel) {
        m_gfxDetailLabel->setText(layer.dir.isEmpty()
            ? tr("没有找到窗口层（libglfw.so）或图形翻译层，游戏无法出画面。请重新安装方块盒子。")
            : tr("目录：%1").arg(layer.dir));
        m_gfxDetailLabel->setVisible(!layer.dir.isEmpty());
    }
    if (m_gfxRendererHint) {
        m_gfxRendererHint->setText(layer.missing.isEmpty()
            ? tr("当前实例用到的是 %1。").arg(layer.rendererName)
            : tr("缺少 %1，游戏可能起不来。").arg(layer.missing.join(QStringLiteral("、"))));
    }

    // 图形层包状态：已安装 / 有新版本 / 官方还没发布
    RuntimeDependencyManager *deps = RuntimeDependencyManager::instance();
    const QList<RuntimeDependency> all = deps ? deps->dependencies() : QList<RuntimeDependency>();
    RuntimeDependency graphics;
    for (const RuntimeDependency &dependency : all) {
        if (dependency.kind.compare(QStringLiteral("graphics"), Qt::CaseInsensitive) != 0)
            continue;
        if (!graphics.id.isEmpty() && !dependency.installed)
            continue;
        graphics = dependency;
        if (dependency.installed)
            break;
    }

    if (m_gfxInstallLabel) {
        if (graphics.id.isEmpty()) {
            m_gfxInstallLabel->setText(tr("还没拿到图形层清单，点「检查更新」试试"));
        } else if (!graphics.available) {
            m_gfxInstallLabel->setText(graphics.note.isEmpty()
                ? tr("图形层包尚未发布，当前用启动器内置的那一份")
                : graphics.note);
        } else if (graphics.installed) {
            m_gfxInstallLabel->setText(graphics.needsUpdate()
                ? tr("已装 %1，可更新到 %2").arg(graphics.installedVersion, graphics.version)
                : tr("已是最新版本 %1").arg(graphics.installedVersion));
        } else {
            m_gfxInstallLabel->setText(tr("可安装图形层包 %1（%2）")
                                           .arg(graphics.version, graphics.downloadSizeText()));
        }
    }
    if (m_gfxInstallBtn)
        m_gfxInstallBtn->setEnabled(!graphics.id.isEmpty() && graphics.isDownloadable()
                                    && graphics.isPending());
    if (m_gfxUninstallBtn)
        m_gfxUninstallBtn->setEnabled(!graphics.id.isEmpty() && graphics.installed);
}
