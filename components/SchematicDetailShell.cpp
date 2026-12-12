/**
 * @file   SchematicDetailShell.cpp
 * @brief  投影详情页骨架实现
 * @author BlockBox Team
 * @date   2026-12-11
 */

#include "SchematicDetailShell.h"

#include <QBoxLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QResizeEvent>
#include <QScrollArea>
#include <QStyle>
#include <QVBoxLayout>

#include "components/ForumHeroFrame.h"
#include "components/ForumKit.h"

namespace {

/** 右栏正文的最大阅读宽度：一行拉太长不好读（与论坛主题详情页同一套数） */
constexpr int kMaxPageWidth = 1240;
constexpr int kMinSideMargin = 26;
/** 左栏（下载 / 数据）固定宽度 */
constexpr int kRailWidth = 320;
/** 比这个窄就把两栏叠起来 */
constexpr int kStackBelow = 1080;

/**
 * @brief 清空布局里的控件：先藏起来再删
 *
 * 换一份投影时会立刻重建整页，只靠 deleteLater 的话旧控件要等事件循环才真正消失，
 * 中间那一帧会和新建的控件叠在一起（文字重影）。这里先隐藏并从父级摘下，
 * 画面立刻干净，随后再真正释放。
 */
void clearLayoutNow(QLayout *layout)
{
    if (!layout)
        return;
    while (QLayoutItem *item = layout->takeAt(0))
    {
        if (QWidget *widget = item->widget())
        {
            widget->hide();
            widget->setParent(nullptr);
            widget->deleteLater();
        }
        else if (QLayout *child = item->layout())
        {
            clearLayoutNow(child);
        }
        delete item;
    }
}

} // namespace

SchematicDetailShell::SchematicDetailShell(QWidget *parent)
    : QWidget(parent)
{
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    m_scroll = new QScrollArea(this);
    m_scroll->setWidgetResizable(true);
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scroll->setStyleSheet(QStringLiteral("QScrollArea{background:transparent;}"));

    m_content = new QWidget(m_scroll);
    m_content->setAttribute(Qt::WA_StyledBackground, false);
    m_pageLayout = new QVBoxLayout(m_content);
    m_pageLayout->setContentsMargins(kMinSideMargin, 16, kMinSideMargin, 28);
    m_pageLayout->setSpacing(14);

    // ── 状态行：只在加载 / 出错时出现 ──
    m_statusLabel = new QLabel(m_content);
    m_statusLabel->setObjectName(QStringLiteral("forumStatus"));
    m_statusLabel->setWordWrap(true);
    m_statusLabel->hide();
    m_pageLayout->addWidget(m_statusLabel);

    // ── 主题头（通栏，与论坛帖子详情页同一张卡） ──
    m_heroCard = new ForumHeroFrame(m_content);
    m_heroCard->setObjectName(QStringLiteral("forumHero"));
    m_heroBody = new QVBoxLayout(m_heroCard);
    m_heroBody->setContentsMargins(24, 24, 24, 22);
    m_heroBody->setSpacing(10);
    m_heroCard->hide();
    m_pageLayout->addWidget(m_heroCard);

    // ── 两栏主体：左栏下载 / 数据，右栏展示图与介绍 ──
    m_bodyLayout = new QBoxLayout(QBoxLayout::LeftToRight);
    m_bodyLayout->setContentsMargins(0, 0, 0, 0);
    m_bodyLayout->setSpacing(22);

    m_railHost = new QWidget(m_content);
    m_railHost->setAttribute(Qt::WA_StyledBackground, false);
    m_railLayout = new QVBoxLayout(m_railHost);
    m_railLayout->setContentsMargins(0, 0, 0, 0);
    m_railLayout->setSpacing(14);

    m_mainHost = new QWidget(m_content);
    m_mainHost->setAttribute(Qt::WA_StyledBackground, false);
    m_mainLayout = new QVBoxLayout(m_mainHost);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);
    m_mainLayout->setSpacing(14);

    m_bodyLayout->addWidget(m_railHost, 0);
    m_bodyLayout->addWidget(m_mainHost, 1);
    m_pageLayout->addLayout(m_bodyLayout);
    m_pageLayout->addStretch(1);

    m_scroll->setWidget(m_content);
    outer->addWidget(m_scroll, 1);

    applyLayoutMode();
}

QFrame *SchematicDetailShell::heroCard() const
{
    return m_heroCard;
}

QHBoxLayout *SchematicDetailShell::addHeroFlagsRow()
{
    auto *row = new QHBoxLayout();
    row->setSpacing(6);
    m_heroBody->addLayout(row);
    return row;
}

QFrame *SchematicDetailShell::addRailSection(const QString &title)
{
    auto *section = new QFrame(m_railHost);
    section->setObjectName(QStringLiteral("forumPluginSection"));
    auto *layout = new QVBoxLayout(section);
    layout->setContentsMargins(14, 14, 14, 14);
    layout->setSpacing(10);

    auto *titleLabel = new QLabel(title, section);
    titleLabel->setObjectName(QStringLiteral("forumPluginSectionTitle"));
    layout->addWidget(titleLabel);

    m_railLayout->addWidget(section);
    return section;
}

void SchematicDetailShell::addRailKeyValue(QFrame *section, const QString &key,
                                           const QString &value)
{
    if (!section || value.trimmed().isEmpty())
        return;
    auto *layout = qobject_cast<QVBoxLayout *>(section->layout());
    if (!layout)
        return;

    // 与论坛「插件信息」卡同一套行：「键」固定 56 宽，「值」占满剩下的宽度
    auto *row = new QHBoxLayout();
    row->setSpacing(10);

    auto *keyLabel = new QLabel(key, section);
    keyLabel->setObjectName(QStringLiteral("forumPluginKey"));
    keyLabel->setFixedWidth(56);
    row->addWidget(keyLabel, 0, Qt::AlignTop);

    auto *valueLabel = new QLabel(value, section);
    valueLabel->setObjectName(QStringLiteral("forumPluginValue"));
    valueLabel->setWordWrap(true);
    valueLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    row->addWidget(valueLabel, 1);

    layout->addLayout(row);
}

QLabel *SchematicDetailShell::addSectionTitle(const QString &text)
{
    auto *title = new QLabel(text, m_mainHost);
    title->setObjectName(QStringLiteral("forumSectionTitle"));
    m_mainLayout->addWidget(title);
    return title;
}

QFrame *SchematicDetailShell::addBodyCard()
{
    auto *card = new QFrame(m_mainHost);
    card->setObjectName(QStringLiteral("forumBodyCard"));
    m_mainLayout->addWidget(card);
    return card;
}

void SchematicDetailShell::clearSections()
{
    clearLayoutNow(m_heroBody);
    clearLayoutNow(m_railLayout);
    clearLayoutNow(m_mainLayout);
    m_heroCard->hide();
}

void SchematicDetailShell::setHeroVisible(bool visible)
{
    m_heroCard->setVisible(visible && m_heroBody->count() > 0);
}

void SchematicDetailShell::setStatus(const QString &text, bool error)
{
    m_statusLabel->setText(text);
    m_statusLabel->show();
    if (error)
        m_statusLabel->setProperty("error", true);
    m_statusLabel->style()->unpolish(m_statusLabel);
    m_statusLabel->style()->polish(m_statusLabel);
}

void SchematicDetailShell::clearStatus()
{
    m_statusLabel->clear();
    m_statusLabel->setProperty("error", false);
    m_statusLabel->hide();
}

void SchematicDetailShell::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    applyPageWidth();
    applyLayoutMode();
}

void SchematicDetailShell::applyPageWidth()
{
    if (!m_scroll || !m_pageLayout)
        return;

    // 宽屏下把两栏收在一条阅读宽度里居中
    const int available = m_scroll->viewport()->width();
    if (available <= 0)
        return;

    const int side = available > kMaxPageWidth + kMinSideMargin * 2
                         ? (available - kMaxPageWidth) / 2
                         : kMinSideMargin;
    const QMargins margins = m_pageLayout->contentsMargins();
    if (margins.left() == side && margins.right() == side)
        return;
    m_pageLayout->setContentsMargins(side, 16, side, 28);
}

void SchematicDetailShell::applyLayoutMode()
{
    if (!m_bodyLayout)
        return;

    const bool stacked = width() > 0 && width() < kStackBelow;
    const int mode = stacked ? 1 : 0;
    if (mode == m_layoutMode)
        return;
    m_layoutMode = mode;
    m_stacked = stacked;

    m_bodyLayout->setDirection(stacked ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
    m_bodyLayout->setSpacing(stacked ? 16 : 22);

    if (stacked)
    {
        m_railHost->setMinimumWidth(0);
        m_railHost->setMaximumWidth(QWIDGETSIZE_MAX);
        m_railHost->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    }
    else
    {
        m_railHost->setFixedWidth(kRailWidth);
        m_railHost->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    }
}
