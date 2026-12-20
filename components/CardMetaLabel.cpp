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
        m_icon = QIcon();
        update();
        return;
    }
    // 和参考样式一致：浅色主题用偏蓝的灰，深色主题用浅灰
    const QColor color = ThemeManager::instance()->currentTheme() == ThemeManager::DarkTheme
                             ? QColor(QStringLiteral("#9ca3af"))
                             : QColor(QStringLiteral("#7c8794"));
    m_icon = IconHelper::loadColoredIcon(m_iconPath, color, m_iconSize);
    update();
}

void CardMetaLabel::paintEvent(QPaintEvent *event)
{
    QLabel::paintEvent(event);

    if (m_icon.isNull())
        return;

    QPainter painter(this);
    const QPixmap pixmap = m_icon.pixmap(QSize(m_iconSize, m_iconSize));
    painter.drawPixmap(0, (height() - m_iconSize) / 2, pixmap);
}
