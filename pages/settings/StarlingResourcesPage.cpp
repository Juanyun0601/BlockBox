/**
 * @file   StarlingResourcesPage.cpp
 * @brief  安卓端内置 Rust 版（Starling/Sunrise）版本与资源页实现
 * @author BlockBox Team
 * @date   2026-12-26
 */
#include "StarlingResourcesPage.h"

#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QUrl>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

#include "components/CollapsibleSectionCard.h"
#include "components/NotificationManager.h"
#include "utils/horizon/HorizonAndroidApp.h"
#include "utils/horizon/HorizonPaths.h"

namespace {

qint64 directorySize(const QString &path)
{
    if (path.isEmpty())
        return 0;
    qint64 total = 0;
    QDirIterator it(path, QDir::Files | QDir::Hidden | QDir::NoDotAndDotDot,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        total += it.fileInfo().size();
    }
    return total;
}

} // namespace

StarlingResourcesPage::StarlingResourcesPage(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(14);

    // 标题和说明由实例控制台的 Builds 分节提供。
    // ── 引擎版本 ──
    CollapsibleSectionCard *engineCard = new CollapsibleSectionCard(tr("内置引擎"), false, this);
    layout->addWidget(engineCard);
    QVBoxLayout *engineLayout = engineCard->contentLayout();

    auto appendRow = [](QVBoxLayout *cardLayout, const QString &title, QLabel **value) {
        QFrame *row = new QFrame();
        row->setObjectName("settingRow");
        row->setAttribute(Qt::WA_StyledBackground, true);
        QHBoxLayout *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(24, 14, 24, 14);
        rowLayout->setSpacing(20);
        QLabel *name = new QLabel(title, row);
        name->setObjectName("settingTitle");
        rowLayout->addWidget(name);
        rowLayout->addStretch();
        QLabel *valueLabel = new QLabel(row);
        valueLabel->setObjectName("settingValueLabel");
        valueLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        valueLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        valueLabel->setWordWrap(true);
        rowLayout->addWidget(valueLabel, 1);
        cardLayout->addWidget(row);
        if (value)
            *value = valueLabel;
    };

    appendRow(engineLayout, tr("引擎版本"), &m_versionLabel);
    appendRow(engineLayout, tr("应用包名"), &m_packageLabel);
    appendRow(engineLayout, tr("设备 ABI"), &m_abiLabel);
    QLabel *updateMode = nullptr;
    appendRow(engineLayout, tr("更新方式"), &updateMode);
    if (updateMode)
        updateMode->setText(tr("随方块盒子安装包更新"));

    // ── 26.3 资源 ──
    CollapsibleSectionCard *resourceCard = new CollapsibleSectionCard(tr("26.3 版本资源"), false, this);
    layout->addWidget(resourceCard);
    QVBoxLayout *resourceLayout = resourceCard->contentLayout();

    appendRow(resourceLayout, tr("准备状态"), &m_stateLabel);
    appendRow(resourceLayout, tr("资源清单"), &m_manifestLabel);
    appendRow(resourceLayout, tr("已准备资源目录"), &m_resourcesPath);
    appendRow(resourceLayout, tr("26.3 数据目录"), &m_minecraftPath);
    appendRow(resourceLayout, tr("目录占用"), &m_sizeLabel);

    QLabel *manifestName = new QLabel(
        tr("点「进入 26.3 资源准备」会直接进入内置引擎的安装 / 准备界面，不需要先经过启动器。"
           "准备完成后，方块盒子的「启动游戏」会直接进入游戏。"),
        resourceCard);
    manifestName->setObjectName("settingDesc");
    manifestName->setWordWrap(true);
    resourceLayout->addWidget(manifestName);

    QHBoxLayout *buttons = new QHBoxLayout();
    buttons->setContentsMargins(14, 8, 14, 10);
    buttons->setSpacing(8);

    m_prepareBtn = new QPushButton(tr("进入 26.3 资源准备"), resourceCard);
    m_prepareBtn->setObjectName("primaryButton");
    connect(m_prepareBtn, &QPushButton::clicked, this, [this]() {
        QString error;
        if (!HorizonAndroidApp::prepareResources(&error)) {
            NotificationManager::showError(this, error);
            return;
        }
        NotificationManager::showInfo(
            this, tr("已进入 26.3 资源准备界面；准备完成后可以返回方块盒子直接启动游戏。"));
    });
    buttons->addWidget(m_prepareBtn);

    QPushButton *mcdirBtn = new QPushButton(tr("打开 26.3 数据目录"), resourceCard);
    mcdirBtn->setObjectName("browseBtn");
    connect(mcdirBtn, &QPushButton::clicked, this, []() {
        const QString dir = HorizonAndroidApp::privateFolder() + QStringLiteral("/minecraft");
        QDir().mkpath(dir);
        QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
    });
    buttons->addWidget(mcdirBtn);

    QPushButton *resdirBtn = new QPushButton(tr("打开资源目录"), resourceCard);
    resdirBtn->setObjectName("browseBtn");
    connect(resdirBtn, &QPushButton::clicked, this, []() {
        const QString dir = HorizonAndroidApp::privateFolder() + QStringLiteral("/resources");
        QDir().mkpath(dir);
        QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
    });
    buttons->addWidget(resdirBtn);

    QPushButton *refreshBtn = new QPushButton(tr("刷新状态"), resourceCard);
    refreshBtn->setObjectName("browseBtn");
    connect(refreshBtn, &QPushButton::clicked, this, &StarlingResourcesPage::refresh);
    buttons->addWidget(refreshBtn);
    buttons->addStretch();
    resourceLayout->addLayout(buttons);

    layout->addStretch();

    connect(&m_sizeWatcher, &QFutureWatcher<QPair<qint64, qint64>>::finished, this, [this]() {
        if (!m_sizeLabel)
            return;
        const QPair<qint64, qint64> sizes = m_sizeWatcher.result();
        m_sizeLabel->setText(tr("资源 %1 · 26.3 数据 %2")
                                 .arg(HorizonPaths::humanSize(sizes.first),
                                      HorizonPaths::humanSize(sizes.second)));
    });

    refresh();
}

void StarlingResourcesPage::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    refresh();
}

void StarlingResourcesPage::refresh()
{
    const HorizonAndroidApp::InstalledInfo info = HorizonAndroidApp::installed();
    if (m_versionLabel)
        m_versionLabel->setText(info.installed ? info.versionName : tr("未安装"));
    if (m_packageLabel)
        m_packageLabel->setText(info.packageId.isEmpty() ? tr("未知") : info.packageId);
    if (m_abiLabel)
        m_abiLabel->setText(HorizonAndroidApp::deviceAbi());

    const bool ready = HorizonAndroidApp::resourcesReady();
    if (m_stateLabel) {
        m_stateLabel->setText(ready ? tr("已准备") : tr("尚未准备"));
        m_stateLabel->setStyleSheet(ready ? QStringLiteral("color:#16A34A;")
                                          : QStringLiteral("color:#D97706;"));
    }
    if (m_prepareBtn) {
        m_prepareBtn->setEnabled(!ready);
        m_prepareBtn->setText(ready ? tr("26.3 资源已准备")
                                    : tr("进入 26.3 资源准备"));
    }

    const QString resourcesDir = HorizonAndroidApp::privateFolder() + QStringLiteral("/resources");
    const QString minecraftDir = HorizonAndroidApp::privateFolder() + QStringLiteral("/minecraft");
    if (m_manifestLabel) {
        const QString manifest = resourcesDir + QStringLiteral("/sunrise-resources.json");
        m_manifestLabel->setText(
            QFileInfo::exists(manifest) ? QDir::toNativeSeparators(manifest)
                                        : tr("缺少 sunrise-resources.json"));
    }
    if (m_resourcesPath) {
        m_resourcesPath->setText(resourcesDir.isEmpty() ? QString()
                                                         : QDir::toNativeSeparators(resourcesDir));
    }
    if (m_minecraftPath) {
        m_minecraftPath->setText(minecraftDir.isEmpty() ? QString()
                                                        : QDir::toNativeSeparators(minecraftDir));
    }

    if (!m_sizeWatcher.isRunning())
        startSizeCalculation();
    else if (m_sizeLabel)
        m_sizeLabel->setText(tr("统计中…"));
}

void StarlingResourcesPage::startSizeCalculation()
{
    if (!m_sizeLabel)
        return;
    m_sizeLabel->setText(tr("统计中…"));
    const QString resourcesDir = HorizonAndroidApp::privateFolder() + QStringLiteral("/resources");
    const QString minecraftDir = HorizonAndroidApp::privateFolder() + QStringLiteral("/minecraft");
    m_sizeWatcher.setFuture(QtConcurrent::run([resourcesDir, minecraftDir]() {
        return QPair<qint64, qint64>(directorySize(resourcesDir), directorySize(minecraftDir));
    }));
}
