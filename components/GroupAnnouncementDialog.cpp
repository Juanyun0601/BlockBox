/**
 * @file   GroupAnnouncementDialog.cpp
 * @brief  群公告弹窗实现：群主可编辑的多行输入，其他人只读展示
 * @author BlockBox Team
 * @date   2026-12-13
 */
#include "GroupAnnouncementDialog.h"

#include "utils/StyleKit.h"
#include "utils/ThemeManager.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTextCursor>
#include <QTextEdit>
#include <QVBoxLayout>

namespace {

const char kCardName[] = "groupAnnouncementCard";

/** 按「字符数」数长度（中文算 1 个，emoji 这类代理对也只算 1 个，与服务端一致） */
int codePointCount(const QString &text)
{
    int count = 0;
    for (qsizetype i = 0; i < text.size(); ++i)
    {
        if (text.at(i).isHighSurrogate() && i + 1 < text.size() && text.at(i + 1).isLowSurrogate())
            ++i;
        ++count;
    }
    return count;
}

/** 截到最多 max 个字符，不从 emoji 中间劈开 */
QString clampCodePoints(const QString &text, int max)
{
    int count = 0;
    for (qsizetype i = 0; i < text.size(); ++i)
    {
        if (text.at(i).isHighSurrogate() && i + 1 < text.size() && text.at(i + 1).isLowSurrogate())
            ++i;
        ++count;
        if (count == max)
            return text.left(int(i) + 1);
    }
    return text;
}

} // namespace

bool GroupAnnouncementDialog::edit(QWidget *parent, const ForumGroupInfo &group,
                                   const std::function<void(const ForumGroupInfo &)> &onSaved)
{
    if (!group.isValid())
        return false;

    GroupAnnouncementDialog dialog(parent, group);
    dialog.exec();
    // 只有群主真的保存过才把最新群信息交给页面
    if (dialog.m_saved && onSaved)
        onSaved(dialog.m_group);
    return dialog.m_saved;
}

GroupAnnouncementDialog::GroupAnnouncementDialog(QWidget *parent, const ForumGroupInfo &group)
    : AppDialogBase(parent)
    , m_group(group)
    , m_owner(!group.official
              && group.ownerId > 0
              && group.ownerId == ForumAccountService::instance()->user().id)
{
    setObjectName(QStringLiteral("groupAnnouncementDialog"));
    setWindowTitle(tr("群公告"));

    initUI();
    initStyle();
    refreshState();
}

// ───────────────────────────── UI ─────────────────────────────

void GroupAnnouncementDialog::initUI()
{
    QWidget *card = new QWidget(this);
    card->setObjectName(QString::fromLatin1(kCardName));
    card->setMinimumWidth(420);
    card->setMaximumWidth(500);

    QVBoxLayout *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(22, 18, 22, 18);
    cardLayout->setSpacing(10);

    // ── 标题栏：喇叭图标 + 「群公告」 ──
    QWidget *header = new QWidget(card);
    QHBoxLayout *headerRow = new QHBoxLayout(header);
    headerRow->setContentsMargins(2, 2, 2, 2);
    headerRow->setSpacing(10);

    QLabel *icon = new QLabel(QStringLiteral("📢"), header);
    icon->setObjectName(QStringLiteral("groupAnnouncementIcon"));
    icon->setFixedSize(32, 32);
    icon->setAlignment(Qt::AlignCenter);
    icon->setAttribute(Qt::WA_StyledBackground, true);
    headerRow->addWidget(icon);

    QVBoxLayout *titleColumn = new QVBoxLayout();
    titleColumn->setSpacing(1);
    QLabel *title = new QLabel(tr("群公告"), header);
    title->setObjectName(QStringLiteral("groupAnnouncementTitle"));
    titleColumn->addWidget(title);
    m_subtitle = new QLabel(header);
    m_subtitle->setObjectName(QStringLiteral("groupAnnouncementSubtitle"));
    m_subtitle->setWordWrap(true);
    titleColumn->addWidget(m_subtitle);
    headerRow->addLayout(titleColumn, 1);
    cardLayout->addWidget(header);

    // ── 公告正文：群主可编辑，其他人只读 ──
    m_edit = new QTextEdit(card);
    m_edit->setObjectName(QStringLiteral("groupAnnouncementEdit"));
    m_edit->setAcceptRichText(false);
    m_edit->setMinimumHeight(140);
    m_edit->setMaximumHeight(220);
    m_edit->setPlainText(m_group.announcement);
    if (m_owner)
    {
        m_edit->setPlaceholderText(tr("写点群规、活动安排或者最新通知，群里所有人都能看到"));
    }
    else
    {
        m_edit->setReadOnly(true);
        if (m_group.announcement.trimmed().isEmpty())
            m_edit->setPlaceholderText(tr("群主还没有写群公告"));
    }
    connect(m_edit, &QTextEdit::textChanged, this, [this]() {
        if (!m_owner)
            return;
        // 超过上限就地截断（按字符数算，不把 emoji 劈成半个）
        const QString text = m_edit->toPlainText();
        if (codePointCount(text) > kMaxLength)
        {
            const int position = m_edit->textCursor().position();
            const QString clipped = clampCodePoints(text, kMaxLength);
            const QSignalBlocker blocker(m_edit);
            m_edit->setPlainText(clipped);
            QTextCursor cursor = m_edit->textCursor();
            cursor.setPosition(qMin(position, int(clipped.size())));
            m_edit->setTextCursor(cursor);
        }
        refreshState();
    });
    cardLayout->addWidget(m_edit);

    // ── 状态说明 + 字数 ──
    QWidget *metaRow = new QWidget(card);
    QHBoxLayout *metaLayout = new QHBoxLayout(metaRow);
    metaLayout->setContentsMargins(2, 0, 2, 0);
    metaLayout->setSpacing(8);
    m_statusLabel = new QLabel(metaRow);
    m_statusLabel->setObjectName(QStringLiteral("groupAnnouncementStatus"));
    m_statusLabel->setWordWrap(true);
    metaLayout->addWidget(m_statusLabel, 1);
    m_countLabel = new QLabel(metaRow);
    m_countLabel->setObjectName(QStringLiteral("groupAnnouncementCount"));
    m_countLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    metaLayout->addWidget(m_countLabel);
    cardLayout->addWidget(metaRow);

    // ── 底部按钮：群主「保存」，其他人「关闭」 ──
    QWidget *footer = new QWidget(card);
    QHBoxLayout *footerRow = new QHBoxLayout(footer);
    footerRow->setContentsMargins(2, 4, 2, 2);
    footerRow->setSpacing(8);
    footerRow->addStretch();

    m_saveBtn = new QPushButton(tr("保存公告"), footer);
    m_saveBtn->setObjectName(QStringLiteral("primaryButton"));
    m_saveBtn->setCursor(Qt::PointingHandCursor);
    connect(m_saveBtn, &QPushButton::clicked, this, [this]() { submit(); });
    footerRow->addWidget(m_saveBtn);

    m_closeBtn = new QPushButton(tr("关闭"), footer);
    m_closeBtn->setObjectName(QStringLiteral("primaryButton"));
    m_closeBtn->setCursor(Qt::PointingHandCursor);
    connect(m_closeBtn, &QPushButton::clicked, this, [this]() { accept(); });
    footerRow->addWidget(m_closeBtn);
    footerRow->addStretch();
    cardLayout->addWidget(footer);

    m_saveBtn->setVisible(m_owner);
    m_closeBtn->setVisible(!m_owner);

    QGridLayout *main = new QGridLayout(this);
    main->setContentsMargins(18, 18, 18, 18);
    main->addWidget(card, 0, 0);
}

void GroupAnnouncementDialog::initStyle()
{
    ThemeManager *tm = ThemeManager::instance();
    const QString themeColor = tm->currentThemeColor();
    const bool isLight = (tm->currentTheme() == ThemeManager::LightTheme);

    const QString cardBg      = isLight ? "rgba(255, 255, 255, 248)" : "rgba(44, 44, 48, 248)";
    const QString cardBorder  = isLight ? "rgba(210, 210, 210, 230)" : "rgba(90, 90, 96, 230)";
    const QString titleColor  = isLight ? "#1a1a1a" : "#f2f2f2";
    const QString textColor   = isLight ? "#333333" : "#e8e8e8";
    const QString subColor    = isLight ? "#64748B" : "#9aa3b2";
    const QString muted       = isLight ? "#94A3B8" : "#7a8290";
    const QString fieldBg     = isLight ? "#f7f7f8" : "#3b3b40";
    const QString fieldBorder = isLight ? "#d4d4d4" : "#55555a";

    const QString style = QString(
        "QDialog { background-color: transparent; border: none; }"
        "QWidget#%1 {"
        "    background-color: %2;"
        "    border: 1px solid %3;"
        "    border-radius: 18px;"
        "}"
        "QLabel#groupAnnouncementIcon { background: %5; border-radius: 9px; font-size: 16px; }"
        "QLabel#groupAnnouncementTitle { color: %4; font-size: 15px; font-weight: 700; background: transparent; }"
        "QLabel#groupAnnouncementSubtitle { color: %6; font-size: 11.5px; background: transparent; }"
        "QTextEdit#groupAnnouncementEdit {"
        "    background: %7; border: 1px solid %8; border-radius: 10px;"
        "    color: %9; font-size: 12.5px; padding: 8px 10px;"
        "}"
        "QTextEdit#groupAnnouncementEdit:focus { border-color: %5; }"
        "QLabel#groupAnnouncementStatus { color: %10; font-size: 11.5px; background: transparent; }"
        "QLabel#groupAnnouncementCount { color: %10; font-size: 11.5px; background: transparent; }"
    ).arg(QString::fromLatin1(kCardName), cardBg, cardBorder, titleColor, themeColor,
          subColor, fieldBg, fieldBorder, textColor, muted);

    setStyleSheet(style);
}

// ───────────────────────────── 行为 ─────────────────────────────

void GroupAnnouncementDialog::refreshState()
{
    const QString text = m_edit->toPlainText();
    const bool empty = text.trimmed().isEmpty();
    const bool hadAnnouncement = !m_group.announcement.trimmed().isEmpty();
    const int length = codePointCount(text);

    m_countLabel->setText(QStringLiteral("%1/%2").arg(length).arg(kMaxLength));
    m_countLabel->setStyleSheet(StyleKit::resolve(
        length >= kMaxLength ? QStringLiteral("color: @WARNING_TEXT@; font-size: 11.5px;")
                             : QStringLiteral("color: @TEXT_TERTIARY@; font-size: 11.5px;")));

    if (m_owner)
    {
        m_subtitle->setText(tr("「%1」· 群里所有人都能看到，最多 %2 字")
                                .arg(m_group.name)
                                .arg(kMaxLength));
        // 空着保存 = 清空公告，按钮文字跟着变，避免手滑以为在保存
        m_saveBtn->setText(empty ? tr("清空公告") : tr("保存公告"));
        m_saveBtn->setEnabled(!empty || hadAnnouncement);
        m_statusLabel->clear();
    }
    else
    {
        m_subtitle->setText(tr("「%1」· 只有群主能修改").arg(m_group.name));
        m_statusLabel->setText(empty ? tr("群主还没有写群公告")
                                     : tr("群主写的公告，群里所有人都能看到"));
    }
}

void GroupAnnouncementDialog::submit()
{
    if (!m_owner)
        return;

    const QString text = m_edit->toPlainText().trimmed();
    if (text == m_group.announcement.trimmed())
    {
        accept();
        return;
    }

    m_saveBtn->setEnabled(false);
    m_statusLabel->setText(tr("正在保存…"));

    ForumChatService::instance()->updateGroupAnnouncement(
        m_group.id, text,
        [this](const ForumGroupInfo &group) {
            m_group = group;
            m_saved = true;
            m_statusLabel->clear();
            // 成功提示交给页面弹（弹窗马上要关，挂在这里的提示会跟着消失）
            accept();
        },
        [this](const QString &message, int) {
            m_statusLabel->setText(tr("保存失败：%1").arg(message));
            m_saveBtn->setEnabled(true);
        });
}
