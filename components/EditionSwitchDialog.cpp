/**
 * @file   EditionSwitchDialog.cpp
 * @brief  游戏版本选择弹窗实现
 * @author BlockBox Team
 * @date   2026-12-04
 */
#include "EditionSwitchDialog.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "utils/ResourceManager.h"
#include "utils/ThemeManager.h"
#include "utils/UiMetrics.h"

namespace {

/**
 * @brief 版本徽标的内联样式
 *
 * 徽标贴在各版本卡片（QPushButton）里面，宿主控件自带的样式表会压掉
 * 全局 QSS 里的同名规则，所以这里直接把圆角药丸样式写在标签上。
 */
QString badgeStyle(const QColor &tone, const QColor &textLight, const QColor &textDark,
                   int bgAlpha)
{
    const bool dark = (ThemeManager::instance()->currentTheme() == ThemeManager::DarkTheme);
    return QStringLiteral(
               "QLabel { background-color: rgba(%1, %2, %3, %4); color: %5;"
               " border: 1px solid rgba(%1, %2, %3, %6); border-radius: 8px;"
               " padding: 1px 8px; font-size: 11px; font-weight: 600; }")
        .arg(tone.red())
        .arg(tone.green())
        .arg(tone.blue())
        .arg(dark ? bgAlpha + 24 : bgAlpha)
        .arg((dark ? textDark : textLight).name())
        .arg(dark ? 150 : 110);
}

} // namespace

EditionSwitchDialog::EditionSwitchDialog(QWidget *parent, GameEdition current)
    : AppDialogBase(parent)
    , m_current(current)
    , m_selected(current)
{
    initUI();
}

bool EditionSwitchDialog::choose(QWidget *parent, GameEdition current, GameEdition *selected)
{
    EditionSwitchDialog dialog(parent, current);
    // 以「用户点没点版本卡」为准，不依赖弹窗返回码：安卓覆盖层弹窗走的是
    // 嵌套事件循环，结果码曾经在这里丢掉（点了版本被当成取消），表现为
    // 「点基岩版 / Rust 版没反应、切不过去」。点过就按点的那个版本算，
    // 只有点「取消」或点卡片外面才当没选。
    dialog.exec();
    if (!dialog.m_selectionMade)
        return false;
    if (selected)
        *selected = dialog.selectedEdition();
    return true;
}

void EditionSwitchDialog::initUI()
{
    // 弹窗自身铺满宿主窗口，居中的卡片靠这层布局摆正
    QVBoxLayout *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    QWidget *card = new QWidget(this);
    card->setObjectName(QStringLiteral("appDialogCard"));
    card->setFixedSize(UiMetrics::fitToScreen(this, QSize(620, 462)));

    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(24, 20, 24, 18);
    layout->setSpacing(12);

    QLabel *titleLabel = new QLabel(tr("选择游戏版本"), card);
    titleLabel->setObjectName(QStringLiteral("appDialogTitleLabel"));
    layout->addWidget(titleLabel);

    QLabel *promptLabel = new QLabel(
        tr("三种版本各自管理实例、资源与设置，切换后顶栏、侧边栏和资源页会跟着更新。"), card);
    promptLabel->setObjectName(QStringLiteral("appDialogPromptLabel"));
    promptLabel->setWordWrap(true);
    layout->addWidget(promptLabel);

    // 三个版本：Java 版 / 基岩版 / Rust 版
    const GameEdition editions[3] = {
        GameEdition::Java, GameEdition::Bedrock, GameEdition::Rust
    };
    for (int i = 0; i < 3; ++i)
        layout->addWidget(createEditionOption(editions[i]));

    layout->addStretch();

    QHBoxLayout *footer = new QHBoxLayout();
    footer->setContentsMargins(0, 0, 0, 0);
    footer->setSpacing(10);

    QLabel *hintLabel = new QLabel(
        tr("基岩版与 Rust 版仍是实验性功能，部分页面可能还不完整。"), card);
    hintLabel->setObjectName(QStringLiteral("editionDialogHint"));
    hintLabel->setWordWrap(true);
    footer->addWidget(hintLabel, 1);

    QPushButton *cancelBtn = new QPushButton(tr("取消"), card);
    cancelBtn->setObjectName(QStringLiteral("appDialogBtn"));
    cancelBtn->setCursor(Qt::PointingHandCursor);
    cancelBtn->setMinimumWidth(84);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    footer->addWidget(cancelBtn);

    layout->addLayout(footer);

    rootLayout->addWidget(card, 0, Qt::AlignCenter);
}

QPushButton *EditionSwitchDialog::createEditionOption(GameEdition edition)
{
    const bool isCurrent = (edition == m_current);

    QPushButton *option = new QPushButton();
    option->setObjectName(QStringLiteral("editionOptionCard"));
    option->setCursor(Qt::PointingHandCursor);
    option->setFixedHeight(84);
    option->setProperty("current", isCurrent);
    option->setAccessibleName(GameEditionInfo::name(edition));
    option->setToolTip(isCurrent ? tr("当前正在使用的版本")
                                 : tr("切换到%1").arg(GameEditionInfo::name(edition)));

    QHBoxLayout *row = new QHBoxLayout(option);
    row->setContentsMargins(14, 12, 14, 12);
    row->setSpacing(12);

    // 图标：版本主色打底 + 版本图标
    QLabel *iconLabel = new QLabel(option);
    iconLabel->setObjectName(QStringLiteral("editionOptionIcon"));
    iconLabel->setFixedSize(48, 48);
    iconLabel->setAlignment(Qt::AlignCenter);
    iconLabel->setPixmap(ResourceManager::instance()
                             ->loadThemedIcon(GameEditionInfo::iconPath(edition))
                             .pixmap(34, 34));
    const QColor accent = GameEditionInfo::accentColor(edition);
    iconLabel->setStyleSheet(
        QStringLiteral("QLabel#editionOptionIcon { background-color: rgba(%1, %2, %3, 38);"
                       " border-radius: 14px; }")
            .arg(accent.red())
            .arg(accent.green())
            .arg(accent.blue()));
    row->addWidget(iconLabel);

    // 名称 + 徽标
    QVBoxLayout *textCol = new QVBoxLayout();
    textCol->setContentsMargins(0, 0, 0, 0);
    textCol->setSpacing(3);

    QHBoxLayout *titleRow = new QHBoxLayout();
    titleRow->setContentsMargins(0, 0, 0, 0);
    titleRow->setSpacing(6);

    QLabel *nameLabel = new QLabel(GameEditionInfo::name(edition), option);
    nameLabel->setObjectName(QStringLiteral("editionOptionName"));
    titleRow->addWidget(nameLabel);

    if (isCurrent) {
        QLabel *currentBadge = new QLabel(tr("当前"), option);
        currentBadge->setObjectName(QStringLiteral("editionBadgeCurrent"));
        currentBadge->setStyleSheet(badgeStyle(QColor(QStringLiteral("#10B981")),
                                               QColor(QStringLiteral("#047857")),
                                               QColor(QStringLiteral("#6EE7B7")), 34));
        titleRow->addWidget(currentBadge);
    } else if (GameEditionInfo::isExperimental(edition)) {
        QLabel *experimentalBadge = new QLabel(tr("实验性"), option);
        experimentalBadge->setObjectName(QStringLiteral("editionBadgeWarn"));
        experimentalBadge->setStyleSheet(badgeStyle(QColor(QStringLiteral("#EA580C")),
                                                    QColor(QStringLiteral("#C2410C")),
                                                    QColor(QStringLiteral("#FDBA74")), 30));
        titleRow->addWidget(experimentalBadge);
    }
    titleRow->addStretch();
    textCol->addLayout(titleRow);

    QLabel *descLabel = new QLabel(GameEditionInfo::description(edition), option);
    descLabel->setObjectName(QStringLiteral("editionOptionDesc"));
    descLabel->setWordWrap(true);
    textCol->addWidget(descLabel);
    textCol->addStretch();
    row->addLayout(textCol, 1);

    QLabel *actionLabel = new QLabel(isCurrent ? tr("已选择") : tr("切换"), option);
    actionLabel->setObjectName(QStringLiteral("editionOptionAction"));
    row->addWidget(actionLabel);

    connect(option, &QPushButton::clicked, this, [this, edition]() {
        m_selectionMade = true;
        m_selected = edition;
        accept();
    });

    return option;
}
