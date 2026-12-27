/**
 * @file   CardMetaLabel.cpp
 * @brief  列表卡片「小图标 + 文字」信息标签实现
 */
#include "CardMetaLabel.h"

#include "utils/IconHelper.h"
#include "utils/ThemeManager.h"

#include <QColor>
#include <QPainter>
#include <QPaintEvent>

CardMetaLabel::CardMetaLabel(const QString &iconPath, const QString &text, QWidget *parent)
    : QLabel(parent)
    , m_iconPath(iconPath)
{
    setObjectName(QStringLiteral("modChip"));
    setProperty("cardRole", QStringLiteral("chip"));
    setProperty("chipStyle", QStringLiteral("meta"));
    setText(text);
    setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    setContentsMargins(m_iconSize + m_gap, 0, 0, 0);
    setMinimumHeight(m_iconSize);
    refreshIcon();

    connect(ThemeManager::instance(), &ThemeManager::themeChanged, this,
            [this](ThemeManager::ThemeType) { refreshIcon(); });
}

CardMetaLabel *CardMetaLabel::makeMasonryChip(const QString &iconPath, const QString &text,
                                              QWidget *parent)
{
    auto *label = new CardMetaLabel(iconPath, text, parent);
    label->setObjectName(QStringLiteral("contentChip"));
    return label;
}

void CardMetaLabel::setIconPath(const QString &iconPath)
{
    if (m_iconPath == iconPath)
        return;
    m_iconPath = iconPath;
    refreshIcon();
    updateGeometry();
    update();
}

void CardMetaLabel::refreshIcon()
{
    if (m_iconPath.isEmpty()) {
        m_pixmap = QPixmap();
        update();
        return;
    }
    // 和参考样式一致：浅色主题用偏蓝的灰，深色主题用浅灰
    const QColor color = ThemeManager::instance()->currentTheme() == ThemeManager::DarkTheme
                             ? QColor(QStringLiteral("#9ca3af"))
                             : QColor(QStringLiteral("#7c8794"));
    // 主题/图标变化时才取一次位图并缓存，滚动重绘直接画缓存 Pixmap
    m_pixmap = IconHelper::loadColoredIcon(m_iconPath, color, m_iconSize)
                   .pixmap(QSize(m_iconSize, m_iconSize));
    update();
}

void CardMetaLabel::paintEvent(QPaintEvent *event)
{
    QLabel::paintEvent(event);

    if (m_pixmap.isNull())
        return;

    QPainter painter(this);
    painter.drawPixmap(0, (height() - m_iconSize) / 2, m_pixmap);
}
