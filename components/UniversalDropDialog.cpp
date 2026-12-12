/**
 * @file   UniversalDropDialog.cpp
 * @brief  万能拖确认弹窗实现
 * @author BlockBox Team
 * @date   2026-11-28
 */
#include "UniversalDropDialog.h"

#include "InstanceSelectDialog.h"
#include "utils/UiMetrics.h"

#include <QCheckBox>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

UniversalDropDialog::UniversalDropDialog(QWidget *parent, const Request &request)
    : AppDialogBase(parent)
    , m_request(request)
    , m_instancePath(request.instancePath)
    , m_checkboxChecked(request.checkboxChecked)
{
    initUI();
}

bool UniversalDropDialog::confirm(QWidget *parent, const Request &request,
                                  QString *instancePath, bool *checkboxChecked)
{
    UniversalDropDialog dialog(parent, request);
    if (dialog.exec() != QDialog::Accepted)
        return false;
    if (instancePath)
        *instancePath = dialog.m_instancePath;
    if (checkboxChecked)
        *checkboxChecked = dialog.m_checkboxChecked;
    return true;
}

void UniversalDropDialog::initUI()
{
    QWidget *card = new QWidget(this);
    card->setObjectName(QStringLiteral("appDialogCard"));
    card->setFixedSize(UiMetrics::fitToScreen(this, QSize(600, 540)));

    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(24, 20, 24, 20);
    cardLayout->setSpacing(12);

    auto *titleLabel = new QLabel(m_request.title, card);
    titleLabel->setObjectName(QStringLiteral("appDialogTitleLabel"));
    titleLabel->setWordWrap(true);
    cardLayout->addWidget(titleLabel);

    auto *summaryLabel = new QLabel(m_request.summary, card);
    summaryLabel->setObjectName(QStringLiteral("appDialogPromptLabel"));
    summaryLabel->setWordWrap(true);
    cardLayout->addWidget(summaryLabel);

    // 目标实例一行：告诉用户会装到哪个实例，并允许当场换一个
    if (!m_request.instancePath.isEmpty() || m_request.allowChooseInstance) {
        auto *instanceRow = new QWidget(card);
        auto *instanceLayout = new QHBoxLayout(instanceRow);
        instanceLayout->setContentsMargins(0, 0, 0, 0);
        instanceLayout->setSpacing(8);

        m_instanceLabel = new QLabel(instanceRow);
        m_instanceLabel->setObjectName(QStringLiteral("appDialogPromptLabel"));
        m_instanceLabel->setWordWrap(true);
        instanceLayout->addWidget(m_instanceLabel, 1);

        if (m_request.allowChooseInstance) {
            m_changeInstanceBtn = new QPushButton(tr("更换实例"), instanceRow);
            m_changeInstanceBtn->setObjectName(QStringLiteral("appDialogBtn"));
            m_changeInstanceBtn->setCursor(Qt::PointingHandCursor);
            m_changeInstanceBtn->setFixedHeight(30);
            connect(m_changeInstanceBtn, &QPushButton::clicked, this,
                    &UniversalDropDialog::chooseInstance);
            instanceLayout->addWidget(m_changeInstanceBtn, 0, Qt::AlignVCenter);
        }

        cardLayout->addWidget(instanceRow);
        refreshInstanceLabel();
    }

    m_list = new QListWidget(card);
    m_list->setObjectName(QStringLiteral("instanceListWidget"));
    m_list->setSelectionMode(QAbstractItemView::NoSelection);
    m_list->setFocusPolicy(Qt::NoFocus);
    for (const Row &row : m_request.rows) {
        auto *item = new QListWidgetItem(m_list);
        QString title = row.title;
        // 颜色之外再给个符号：提醒 / 做不了都要一眼看到，不只靠颜色区分
        if (row.severity == 1)
            title.prepend(tr("⚠ "));
        else if (row.severity >= 2)
            title.prepend(tr("✕ "));

        item->setText(row.detail.isEmpty() ? title : title + QLatin1Char('\n') + row.detail);
        item->setToolTip(title + QLatin1Char('\n') + row.detail);
        item->setSizeHint(QSize(0, row.detail.isEmpty() ? 34 : 56));
        if (row.severity == 1)
            item->setForeground(QColor(QStringLiteral("#E6A23C")));
        else if (row.severity >= 2)
            item->setForeground(QColor(QStringLiteral("#F56C6C")));
    }
    cardLayout->addWidget(m_list, 1);

    if (!m_request.warning.isEmpty()) {
        auto *warningLabel = new QLabel(m_request.warning, card);
        warningLabel->setWordWrap(true);
        warningLabel->setStyleSheet(QStringLiteral("color: #E6A23C; font-size: 12px;"));
        cardLayout->addWidget(warningLabel);
    }

    if (!m_request.checkboxText.isEmpty()) {
        m_checkbox = new QCheckBox(m_request.checkboxText, card);
        m_checkbox->setChecked(m_request.checkboxChecked);
        m_checkbox->setCursor(Qt::PointingHandCursor);
        cardLayout->addWidget(m_checkbox);
    }

    if (!m_request.hint.isEmpty()) {
        auto *hintLabel = new QLabel(m_request.hint, card);
        hintLabel->setWordWrap(true);
        hintLabel->setStyleSheet(QStringLiteral("color: palette(mid); font-size: 12px;"));
        cardLayout->addWidget(hintLabel);
    }

    auto *btnLayout = new QHBoxLayout();
    btnLayout->setContentsMargins(0, 0, 0, 0);
    btnLayout->setSpacing(10);
    btnLayout->addStretch();

    auto *cancelBtn = new QPushButton(tr("取消"), card);
    cancelBtn->setObjectName(QStringLiteral("appDialogBtn"));
    cancelBtn->setCursor(Qt::PointingHandCursor);
    cancelBtn->setFixedSize(88, 34);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    btnLayout->addWidget(cancelBtn);

    auto *primaryBtn = new QPushButton(
        m_request.primaryText.isEmpty() ? tr("继续") : m_request.primaryText, card);
    primaryBtn->setObjectName(QStringLiteral("appDialogBtnPrimary"));
    primaryBtn->setCursor(Qt::PointingHandCursor);
    primaryBtn->setFixedSize(120, 34);
    primaryBtn->setDefault(true);
    connect(primaryBtn, &QPushButton::clicked, this, [this]() {
        if (m_checkbox)
            m_checkboxChecked = m_checkbox->isChecked();
        accept();
    });
    btnLayout->addWidget(primaryBtn);

    cardLayout->addLayout(btnLayout);
}

void UniversalDropDialog::refreshInstanceLabel()
{
    if (!m_instanceLabel)
        return;
    if (m_instancePath.isEmpty()) {
        m_instanceLabel->setText(tr("还没有选择目标实例"));
        return;
    }
    m_instanceLabel->setText(tr("目标实例：%1").arg(QFileInfo(m_instancePath).fileName()));
}

void UniversalDropDialog::chooseInstance()
{
    const QString chosen = InstanceSelectDialog::selectInstance(this, m_instancePath);
    if (chosen.isEmpty())
        return;
    m_instancePath = chosen;
    refreshInstanceLabel();
}
