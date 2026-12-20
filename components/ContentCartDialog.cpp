/**
 * @file   ContentCartDialog.cpp
 * @brief  在线资源购物车弹窗实现
 * @author BlockBox Team
 * @date   2026-12-05
 */

#include "ContentCartDialog.h"
#include "components/CardMetaLabel.h"

#include "utils/IconHelper.h"
#include "utils/McimHelper.h"
#include "utils/ThemeManager.h"

#include <QCheckBox>
#include <QColor>
#include <QDialog>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPair>
#include <QHash>
#include <QLayoutItem>
#include <QNetworkAccessManager>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QVBoxLayout>

namespace
{
constexpr int kRowIconSize = 42;

/** 购物车行的首字渐变占位图标 */
QPixmap makeLetterIcon(const QString &text, const QColor &c1, const QColor &c2, int size)
{
    QPixmap pix(size, size);
    pix.fill(Qt::transparent);

    QPainter painter(&pix);
    painter.setRenderHint(QPainter::Antialiasing);
    QLinearGradient gradient(0, 0, size, size);
    gradient.setColorAt(0.0, c1);
    gradient.setColorAt(1.0, c2);
    painter.setPen(Qt::NoPen);
    painter.setBrush(gradient);
    painter.drawRoundedRect(QRectF(0, 0, size, size), size * 0.23, size * 0.23);

    const QString letter = text.trimmed().isEmpty() ? QStringLiteral("?")
                                                    : text.trimmed().left(1).toUpper();
    painter.setPen(Qt::white);
    QFont font;
    font.setBold(true);
    font.setPixelSize(qRound(size * 0.42));
    painter.setFont(font);
    painter.drawText(pix.rect(), Qt::AlignCenter, letter);
    painter.end();
    return pix;
}

/** 按名称散列出一对稳定的渐变色，同一资源每次打开颜色一致 */
void paletteForName(const QString &seed, QColor &c1, QColor &c2)
{
    static const QList<QPair<QColor, QColor>> kPalette = {
        { QColor(16, 185, 129), QColor(4, 120, 87) },
        { QColor(99, 102, 241), QColor(67, 56, 202) },
        { QColor(245, 158, 11), QColor(217, 119, 6) },
        { QColor(236, 72, 153), QColor(190, 24, 93) },
        { QColor(139, 92, 246), QColor(109, 40, 217) },
        { QColor(6, 182, 212), QColor(14, 116, 144) },
        { QColor(132, 204, 22), QColor(77, 124, 15) },
        { QColor(239, 68, 68), QColor(185, 28, 28) },
        { QColor(14, 165, 233), QColor(3, 105, 161) },
        { QColor(249, 115, 22), QColor(194, 65, 12) },
    };
    const uint h = qHash(seed);
    const auto &pair = kPalette.at(h % kPalette.size());
    c1 = ThemeManager::instance()->currentTheme() == ThemeManager::DarkTheme
             ? pair.first.darker(130) : pair.first.lighter(115);
    c2 = ThemeManager::instance()->currentTheme() == ThemeManager::DarkTheme
             ? pair.second.darker(130) : pair.second.darker(112);
}
} // namespace

ContentCartDialog::ContentCartDialog(QWidget *parent)
    : AppDialogBase(parent)
{
    buildUi();
}

void ContentCartDialog::buildUi()
{
    setObjectName(QStringLiteral("contentCartDialog"));

    QWidget *card = new QWidget(this);
    card->setObjectName(QStringLiteral("appDialogCard"));
    card->setMinimumSize(560, 420);
    card->setMaximumSize(860, 640);

    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(24, 20, 24, 20);
    cardLayout->setSpacing(12);

    auto *titleLabel = new QLabel(tr("购物车"), card);
    titleLabel->setObjectName(QStringLiteral("appDialogTitleLabel"));
    cardLayout->addWidget(titleLabel);

    auto *hintLabel = new QLabel(
        tr("勾选要下载的资源后点「批量下载」：模组、资源包、光影包等会存进当前实例，"
           "整合包会装成新实例。"),
        card);
    hintLabel->setObjectName(QStringLiteral("appDialogPromptLabel"));
    hintLabel->setWordWrap(true);
    cardLayout->addWidget(hintLabel);

    // ── 工具条：全选 / 已选数量 / 清空 ──
    auto *toolbar = new QWidget(card);
    toolbar->setObjectName(QStringLiteral("cartToolbar"));
    auto *toolbarLayout = new QHBoxLayout(toolbar);
    toolbarLayout->setContentsMargins(0, 0, 0, 0);
    toolbarLayout->setSpacing(10);

    m_selectAll = new QCheckBox(tr("全选"), toolbar);
    m_selectAll->setCursor(Qt::PointingHandCursor);
    toolbarLayout->addWidget(m_selectAll);

    m_summaryLabel = new QLabel(toolbar);
    m_summaryLabel->setObjectName(QStringLiteral("appDialogPromptLabel"));
    toolbarLayout->addWidget(m_summaryLabel);
    toolbarLayout->addStretch();

    m_clearBtn = new QPushButton(tr("清空购物车"), toolbar);
    m_clearBtn->setObjectName(QStringLiteral("appDialogBtn"));
    m_clearBtn->setCursor(Qt::PointingHandCursor);
    toolbarLayout->addWidget(m_clearBtn);

    cardLayout->addWidget(toolbar);

    // ── 资源列表 ──
    m_scrollArea = new QScrollArea(card);
    m_scrollArea->setObjectName(QStringLiteral("cartScrollArea"));
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    m_rowContainer = new QWidget();
    m_rowContainer->setObjectName(QStringLiteral("cartRowContainer"));
    m_rowLayout = new QVBoxLayout(m_rowContainer);
    m_rowLayout->setContentsMargins(2, 2, 2, 2);
    m_rowLayout->setSpacing(6);
    m_rowLayout->addStretch();
    m_scrollArea->setWidget(m_rowContainer);

    cardLayout->addWidget(m_scrollArea, 1);

    m_emptyHint = new QLabel(tr("购物车还是空的：去资源页点卡片上的购物车图标，把想装的一起加进来吧。"),
                             card);
    m_emptyHint->setObjectName(QStringLiteral("appDialogPromptLabel"));
    m_emptyHint->setAlignment(Qt::AlignCenter);
    m_emptyHint->setWordWrap(true);
    m_emptyHint->hide();
    cardLayout->addWidget(m_emptyHint, 1);

    // ── 底部按钮 ──
    auto *btnRow = new QHBoxLayout();
    btnRow->setSpacing(10);
    btnRow->addStretch();

    auto *cancelBtn = new QPushButton(tr("关闭"), card);
    cancelBtn->setObjectName(QStringLiteral("appDialogBtn"));
    cancelBtn->setCursor(Qt::PointingHandCursor);
    btnRow->addWidget(cancelBtn);

    m_downloadBtn = new QPushButton(tr("批量下载"), card);
    m_downloadBtn->setObjectName(QStringLiteral("appDialogBtnPrimary"));
    m_downloadBtn->setCursor(Qt::PointingHandCursor);
    m_downloadBtn->setDefault(true);
    btnRow->addWidget(m_downloadBtn);

    cardLayout->addLayout(btnRow);

    auto *main = new QGridLayout(this);
    main->setContentsMargins(0, 0, 0, 0);
    main->addWidget(card, 0, 0, Qt::AlignCenter);

    m_networkManager = new QNetworkAccessManager(this);

    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_downloadBtn, &QPushButton::clicked, this, [this]() {
        if (selectedItems().isEmpty())
            return;
        accept();
    });
    connect(m_selectAll, &QCheckBox::toggled, this, &ContentCartDialog::setAllChecked);
    connect(m_clearBtn, &QPushButton::clicked, this, [this]() {
        if (m_items.isEmpty())
            return;
        CartManager::instance()->clear();
        m_items.clear();
        m_rowChecks.clear();
        m_rowWidgets.clear();
        m_rowRemoveButtons.clear();
        // 逐个摘下控件，避免在按钮自己的点击回调里直接 delete 自己
        while (m_rowLayout->count() > 1)
        {
            QLayoutItem *layoutItem = m_rowLayout->takeAt(0);
            if (QWidget *w = layoutItem->widget())
            {
                w->hide();
                w->deleteLater();
            }
            delete layoutItem;
        }
        refreshEmptyState();
        updateSelectionSummary();
    });

    rebuildRows();
}

QWidget *ContentCartDialog::createItemRow(const CartItem &item, int index)
{
    auto *row = new QWidget(m_rowContainer);
    row->setObjectName(QStringLiteral("cartItemRow"));
    row->setCursor(Qt::ArrowCursor);

    auto *rowLayout = new QHBoxLayout(row);
    rowLayout->setContentsMargins(10, 8, 10, 8);
    rowLayout->setSpacing(10);

    auto *check = new QCheckBox(row);
    check->setCursor(Qt::PointingHandCursor);
    check->setChecked(true);
    m_rowChecks.append(check);
    connect(check, &QCheckBox::toggled, this, [this]() { updateSelectionSummary(); });
    rowLayout->addWidget(check);

    auto *iconLabel = new QLabel(row);
    iconLabel->setFixedSize(kRowIconSize, kRowIconSize);
    iconLabel->setAlignment(Qt::AlignCenter);
    QColor c1, c2;
    paletteForName(item.key().isEmpty() ? item.displayName() : item.key(), c1, c2);
    iconLabel->setPixmap(makeLetterIcon(item.displayName(), c1, c2, kRowIconSize));
    rowLayout->addWidget(iconLabel);
    if (!item.info.iconUrl.isEmpty())
    {
        McimHelper::loadImage(m_networkManager, iconLabel, item.info.iconUrl,
                              QSize(kRowIconSize, kRowIconSize),
                              QStringLiteral("cart_row_icon:%1").arg(item.info.iconUrl));
    }

    auto *infoColumn = new QVBoxLayout();
    infoColumn->setContentsMargins(0, 0, 0, 0);
    infoColumn->setSpacing(4);

    auto *nameLabel = new QLabel(item.displayName(), row);
    nameLabel->setObjectName(QStringLiteral("modCardName"));
    nameLabel->setWordWrap(false);
    infoColumn->addWidget(nameLabel);

    auto *chipRow = new QHBoxLayout();
    chipRow->setContentsMargins(0, 0, 0, 0);
    chipRow->setSpacing(14);

    auto addChip = [&](const QString &iconPath, const QString &text) {
        if (text.trimmed().isEmpty())
            return;
        chipRow->addWidget(new CardMetaLabel(iconPath, text, row));
    };
    QString typeIcon = CardMetaIcons::type();
    switch (item.contentType) {
    case ContentType::Mod:
        typeIcon = QStringLiteral(":/Images/Icons/nav_mods.svg");
        break;
    case ContentType::DataPack:
        typeIcon = QStringLiteral(":/Images/Icons/nav_datapacks.svg");
        break;
    case ContentType::ResourcePack:
        typeIcon = QStringLiteral(":/Images/Icons/nav_resourcepacks.svg");
        break;
    case ContentType::ShaderPack:
        typeIcon = QStringLiteral(":/Images/Icons/nav_shaders.svg");
        break;
    case ContentType::World:
        typeIcon = QStringLiteral(":/Images/Icons/nav_worlds.svg");
        break;
    case ContentType::Modpack:
        typeIcon = QStringLiteral(":/Images/Icons/nav_resources.svg");
        break;
    }
    addChip(typeIcon, item.displayType());
    if (!item.info.gameVersions.isEmpty())
        addChip(CardMetaIcons::version(), item.info.gameVersions.first());
    if (!item.info.loaders.isEmpty())
        addChip(CardMetaIcons::loader(), item.info.loaders.first());
    if (!item.info.latestVersion.isEmpty())
        addChip(CardMetaIcons::version(), item.info.latestVersion);
    chipRow->addStretch();
    infoColumn->addLayout(chipRow);

    rowLayout->addLayout(infoColumn, 1);

    auto *removeBtn = new QPushButton(row);
    removeBtn->setObjectName(QStringLiteral("appDialogIconBtn"));
    removeBtn->setFixedSize(28, 28);
    removeBtn->setCursor(Qt::PointingHandCursor);
    removeBtn->setToolTip(tr("从购物车移除"));
    removeBtn->setIcon(IconHelper::loadColoredIcon(
        QStringLiteral(":/Images/Icons/delete.svg"),
        QColor(QStringLiteral("#e53935")), 15));
    removeBtn->setIconSize(QSize(15, 15));
    connect(removeBtn, &QPushButton::clicked, this, [this, removeBtn]() {
        // 行索引存在按钮属性上：前面有行被移除后统一刷新，避免闭包捕获旧下标
        removeRowAt(removeBtn->property("cartRowIndex").toInt());
    });
    rowLayout->addWidget(removeBtn);

    m_rowWidgets.append(row);
    m_rowRemoveButtons.append(removeBtn);
    removeBtn->setProperty("cartRowIndex", index);

    return row;
}

void ContentCartDialog::rebuildRows()
{
    m_items = CartManager::instance()->items();

    while (m_rowLayout->count() > 1)
    {
        QLayoutItem *layoutItem = m_rowLayout->takeAt(0);
        if (QWidget *w = layoutItem->widget())
        {
            w->hide();
            w->deleteLater();
        }
        delete layoutItem;
    }
    m_rowChecks.clear();
    m_rowWidgets.clear();
    m_rowRemoveButtons.clear();

    for (int i = 0; i < m_items.size(); ++i)
        m_rowLayout->insertWidget(i, createItemRow(m_items.at(i), i));

    refreshEmptyState();
    updateSelectionSummary();
}

void ContentCartDialog::removeRowAt(int index)
{
    if (index < 0 || index >= m_items.size())
        return;

    const CartItem item = m_items.at(index);
    CartManager::instance()->removeItem(item.info.source, item.info.id);

    // 先摘下这一行的控件，再移除数据，避免按钮回调里 delete 自己
    QLayoutItem *layoutItem = m_rowLayout->takeAt(index);
    if (layoutItem)
    {
        if (QWidget *w = layoutItem->widget())
        {
            w->hide();
            w->deleteLater();
        }
        delete layoutItem;
    }

    m_items.removeAt(index);
    if (index < m_rowChecks.size())
        m_rowChecks.removeAt(index);
    if (index < m_rowWidgets.size())
        m_rowWidgets.removeAt(index);
    if (index < m_rowRemoveButtons.size())
        m_rowRemoveButtons.removeAt(index);

    // 前面少了一行：剩余行的删除按钮索引整体前移
    for (int i = 0; i < m_rowRemoveButtons.size(); ++i)
    {
        if (m_rowRemoveButtons.at(i))
            m_rowRemoveButtons.at(i)->setProperty("cartRowIndex", i);
    }

    refreshEmptyState();
    updateSelectionSummary();
}

void ContentCartDialog::setAllChecked(bool checked)
{
    for (QCheckBox *check : m_rowChecks)
    {
        if (!check)
            continue;
        QSignalBlocker blocker(check);
        check->setChecked(checked);
    }
    updateSelectionSummary();
}

void ContentCartDialog::updateSelectionSummary()
{
    int selected = 0;
    for (QCheckBox *check : m_rowChecks)
    {
        if (check && check->isChecked())
            ++selected;
    }

    m_summaryLabel->setText(tr("已选 %1 / %2 项").arg(selected).arg(m_items.size()));
    m_downloadBtn->setEnabled(selected > 0);

    if (m_selectAll)
    {
        QSignalBlocker blocker(m_selectAll);
        m_selectAll->setChecked(!m_items.isEmpty() && selected == m_items.size());
        m_selectAll->setEnabled(!m_items.isEmpty());
    }
    m_clearBtn->setEnabled(!m_items.isEmpty());
}

void ContentCartDialog::refreshEmptyState()
{
    const bool empty = m_items.isEmpty();
    m_scrollArea->setVisible(!empty);
    m_emptyHint->setVisible(empty);
}

QList<CartItem> ContentCartDialog::selectedItems() const
{
    QList<CartItem> chosen;
    for (int i = 0; i < m_items.size() && i < m_rowChecks.size(); ++i)
    {
        if (m_rowChecks.at(i) && m_rowChecks.at(i)->isChecked())
            chosen.append(m_items.at(i));
    }
    return chosen;
}
