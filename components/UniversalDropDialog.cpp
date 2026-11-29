/**
 * @file   UniversalDropDialog.cpp
 * @brief  万能拖确认弹窗实现
 * @author BlockBox Team
 * @date   2026-11-28
 */
#include "UniversalDropDialog.h"

#include "InstanceSelectDialog.h"
#include "utils/UiMetrics.h"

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
{
    initUI();
}

bool UniversalDropDialog::confirm(QWidget *parent, const Request &request,
                                  QString *instancePath)
{
    UniversalDropDialog dialog(parent, request);
    if (dialog.exec() != QDialog::Accepted)
        return false;
    if (instancePath)
        *instancePath = dialog.m_instancePath;
    return true;
}

void UniversalDropDialog::initUI()
{
    QWidget *card = new QWidget(this);
    card->setObjectName(QStringLiteral("appDialogCard"));
    card->setFixedSize(UiMetrics::fitToScreen(this, QSize(560, 520)));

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
        item->setText(row.detail.isEmpty() ? row.title
                                           : row.title + QLatin1Char('\n') + row.detail);
        item->setToolTip(row.title + QLatin1Char('\n') + row.detail);
        item->setSizeHint(QSize(0, row.detail.isEmpty() ? 34 : 52));
    }
    cardLayout->addWidget(m_list, 1);

    if (!m_request.warning.isEmpty()) {
        auto *warningLabel = new QLabel(m_request.warning, card);
        warningLabel->setWordWrap(true);
        warningLabel->setStyleSheet(QStringLiteral("color: #E6A23C; font-size: 12px;"));
        cardLayout->addWidget(warningLabel);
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
    primaryBtn->setFixedSize(112, 34);
    primaryBtn->setDefault(true);
    connect(primaryBtn, &QPushButton::clicked, this, &QDialog::accept);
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
