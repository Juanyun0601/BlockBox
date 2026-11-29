/**
 * @file   CardActionBar.cpp
 * @brief  本地资源卡片动作按钮组实现：「常用 4 个 + 更多」
 */
#include "CardActionBar.h"

#include "utils/ThemeManager.h"

#include <QApplication>
#include <QEvent>
#include <QFontMetrics>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHideEvent>
#include <QIcon>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QStyle>

namespace {

// 「更多」按钮图标：三个圆点，按设备像素比绘制，高分屏不糊
QIcon makeMoreIcon(const QColor &color, qreal dpr, int boxSize = 18)
{
    const int px = qMax(1, qRound(boxSize * dpr));
    QPixmap pm(px, px);
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(dpr, dpr);
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    const qreal radius = boxSize * 0.085;
    const qreal gap = boxSize * 0.22;
    const qreal cy = boxSize / 2.0;
    for (int i = -1; i <= 1; ++i)
        p.drawEllipse(QPointF(boxSize / 2.0 + i * gap, cy), radius, radius);
    p.end();
    return QIcon(pm);
}

QColor themedIconColor()
{
    QColor c(ThemeManager::instance()->currentThemeColor());
    if (ThemeManager::instance()->currentTheme() == ThemeManager::DarkTheme)
        c = c.lighter(135);
    return c;
}

} // namespace

CardActionBar::CardActionBar(QWidget *parent)
    : QWidget(parent)
{
    m_layout = new QHBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(4);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

CardActionBar::~CardActionBar()
{
    if (qApp && m_appFilterInstalled)
        qApp->removeEventFilter(this);
    // 面板挂在窗口上，不随动作组销毁，这里手动回收
    delete m_panel;
    m_panel = nullptr;
}

void CardActionBar::setActionButtonStyle(const QString &objectName,
                                         const QString &roleProperty,
                                         const QVariant &roleValue)
{
    m_buttonObjectName = objectName;
    m_roleProperty = roleProperty;
    m_roleValue = roleValue;
    if (m_moreBtn)
        applyButtonStyle(m_moreBtn);
}

void CardActionBar::applyButtonStyle(QPushButton *btn) const
{
    if (!btn)
        return;
    if (!m_buttonObjectName.isEmpty())
        btn->setObjectName(m_buttonObjectName);
    if (!m_roleProperty.isEmpty())
        btn->setProperty(m_roleProperty.toLatin1().constData(), m_roleValue);
}

void CardActionBar::setMaxVisible(int count)
{
    m_maxVisible = qMax(1, count);
}

void CardActionBar::addAction(QPushButton *action)
{
    if (!action)
        return;
    // 已 finish 后又加动作：允许，但要重新折叠
    m_actions.append(action);
    m_layout->addWidget(action);
    action->show();
    if (m_finished)
        finish();
}

void CardActionBar::finish()
{
    m_finished = true;
    // 动作集合变了：旧面板里的条目作废，下次展开时按新集合重建
    if (m_panel)
    {
        hidePanel();
        delete m_panel;
        m_panel = nullptr;
    }
    m_hidden.clear();

    const int total = m_actions.size();
    for (int i = 0; i < total; ++i)
    {
        QPushButton *btn = m_actions.at(i);
        if (i < m_maxVisible)
        {
            btn->show();
        }
        else
        {
            btn->hide();
            m_hidden.append(btn);
        }
    }

    if (m_hidden.isEmpty())
    {
        if (m_moreBtn)
            m_moreBtn->hide();
        return;
    }

    if (!m_moreBtn)
    {
        m_moreBtn = new QPushButton(this);
        // 尺寸/图标跟同排动作按钮一致（不同卡片分别是 32/28）
        const QSize btnSize = m_actions.isEmpty() ? QSize(32, 32) : m_actions.first()->size();
        const QSize iconSize = m_actions.isEmpty() ? QSize(18, 18) : m_actions.first()->iconSize();
        m_moreBtn->setFixedSize(btnSize);
        m_moreBtn->setCursor(Qt::PointingHandCursor);
        m_moreBtn->setToolTip(tr("更多功能"));
        m_moreBtn->setIconSize(iconSize);
        m_moreBtn->setProperty("moreBtn", true);
        applyButtonStyle(m_moreBtn);
        refreshMoreIcon();
        m_layout->addWidget(m_moreBtn);
        connect(m_moreBtn, &QPushButton::clicked, this, [this]() {
            if (m_expanded)
                hidePanel();
            else
                showPanel();
        });
    }

    m_moreBtn->show();
    updateMoreButtonState();
    // 卡片按新的按钮数重新估算宽度
    updateGeometry();
}

void CardActionBar::refreshMoreIcon()
{
    if (!m_moreBtn)
        return;
    const int box = qMax(12, m_moreBtn->iconSize().width());
    m_moreBtn->setIcon(makeMoreIcon(themedIconColor(), devicePixelRatioF(), box));
}

void CardActionBar::updateMoreButtonState()
{
    if (!m_moreBtn)
        return;
    m_moreBtn->setProperty("panelOpen", m_expanded);
    // objectName 选择器比属性选择器更具体，这里直接按状态刷新图标颜色
    const int box = qMax(12, m_moreBtn->iconSize().width());
    m_moreBtn->setIcon(makeMoreIcon(m_expanded ? QColor(ThemeManager::instance()->currentThemeColor())
                                               : themedIconColor(),
                                   devicePixelRatioF(), box));
}

void CardActionBar::setExpanded(bool expanded)
{
    if (m_expanded == expanded)
        return;
    if (expanded)
        showPanel();
    else
        hidePanel();
}

void CardActionBar::buildPanel()
{
    if (m_panel)
        return;

    // 面板挂在卡片所在窗口上：跟着应用样式表走（弹窗式顶层窗口拿不到卡片体系样式），
    // 也不会被卡片/滚动区裁掉
    QWidget *host = window();
    m_host = host;
    m_panel = new QFrame(host);
    m_panel->setObjectName("cardActionPanel");
    m_panel->installEventFilter(this);
    m_panel->hide();
    if (host)
        host->installEventFilter(this);

    auto *grid = new QGridLayout(m_panel);
    grid->setContentsMargins(8, 8, 8, 8);
    grid->setHorizontalSpacing(4);
    grid->setVerticalSpacing(2);

    const int columns = (m_hidden.size() > 4) ? 2 : 1;
    int maxTextWidth = 0;
    QFontMetrics fm(m_panel->font());

    for (int i = 0; i < m_hidden.size(); ++i)
    {
        QPushButton *action = m_hidden.at(i);
        QString label = action->toolTip().isEmpty() ? action->text() : action->toolTip();
        if (label.isEmpty())
            label = tr("操作");

        auto *item = new QPushButton(m_panel);
        item->setObjectName("cardActionPanelItem");
        item->setCursor(Qt::PointingHandCursor);
        item->setIcon(action->icon());
        item->setIconSize(QSize(16, 16));
        item->setText(label);
        item->setFixedHeight(34);
        item->setMinimumWidth(132);
        connect(item, &QPushButton::clicked, this, [this, action]() {
            hidePanel();
            if (action)
                action->click();
        });
        grid->addWidget(item, i / columns, i % columns);
        maxTextWidth = qMax(maxTextWidth, fm.horizontalAdvance(label));
    }

    // 面板宽度跟随最长功能名，避免文字被截断
    const int itemWidth = qMax(132, maxTextWidth + 16 + 16 + 24);
    for (QPushButton *item : m_panel->findChildren<QPushButton *>())
        item->setFixedWidth(itemWidth);

    auto *shadow = new QGraphicsDropShadowEffect(m_panel);
    shadow->setBlurRadius(26);
    shadow->setOffset(0, 6);
    shadow->setColor(QColor(0, 0, 0, 90));
    m_panel->setGraphicsEffect(shadow);
}

void CardActionBar::showPanel()
{
    if (!m_moreBtn || m_hidden.isEmpty())
        return;
    buildPanel();

    QWidget *host = window();
    if (!host)
        return;

    m_expanded = true;
    updateMoreButtonState();

    m_panel->adjustSize();
    const QSize panelSize = m_panel->sizeHint();

    // 默认贴在「更多」按钮下方、右边缘对齐；下方放不下就翻到上方
    const QPoint anchor = m_moreBtn->mapTo(host, QPoint(m_moreBtn->width(), m_moreBtn->height() + 4));
    const QRect hostRect = host->rect();

    int x = anchor.x() - panelSize.width();
    int y = anchor.y();
    if (x < hostRect.left() + 4)
        x = hostRect.left() + 4;
    if (x + panelSize.width() > hostRect.right() - 4)
        x = hostRect.right() - 4 - panelSize.width();
    if (y + panelSize.height() > hostRect.bottom() - 4)
        y = m_moreBtn->mapTo(host, QPoint(0, 0)).y() - panelSize.height() - 4;
    if (y < hostRect.top() + 4)
        y = hostRect.top() + 4;

    m_panel->setGeometry(QRect(QPoint(x, y), panelSize));
    m_panel->show();
    m_panel->raise();
    if (qApp && !m_appFilterInstalled)
    {
        qApp->installEventFilter(this);
        m_appFilterInstalled = true;
    }
    emit expandedChanged(true);
}

void CardActionBar::hidePanel()
{
    const bool wasExpanded = m_expanded;
    m_expanded = false;
    if (m_panel)
        m_panel->hide();
    if (qApp && m_appFilterInstalled)
    {
        qApp->removeEventFilter(this);
        m_appFilterInstalled = false;
    }
    updateMoreButtonState();
    if (wasExpanded)
        emit expandedChanged(false);
}

bool CardActionBar::eventFilter(QObject *watched, QEvent *event)
{
    // 面板打开期间盯住整个应用：点面板外、滚轮滚动、Esc、窗口关闭都收起
    if (m_panel && m_expanded)
    {
        if (event->type() == QEvent::MouseButtonPress)
        {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);
            const QPoint globalPos = mouseEvent->globalPosition().toPoint();
            const bool insidePanel = m_panel->rect().contains(m_panel->mapFromGlobal(globalPos));
            QWidget *clicked = qobject_cast<QWidget *>(watched);
            const bool onMoreBtn = clicked && (clicked == m_moreBtn
                                               || m_moreBtn->isAncestorOf(clicked));
            if (!insidePanel && !onMoreBtn)
                hidePanel();
        }
        else if (event->type() == QEvent::Wheel)
        {
            hidePanel();
        }
        else if (event->type() == QEvent::KeyPress)
        {
            auto *keyEvent = static_cast<QKeyEvent *>(event);
            if (keyEvent->key() == Qt::Key_Escape)
            {
                hidePanel();
                return true;
            }
        }
        else if (watched == m_host)
        {
            // 宿主窗口挪动/缩放/关闭时浮层位置就错了，直接收起
            if (event->type() == QEvent::Resize
                || event->type() == QEvent::Move
                || event->type() == QEvent::Hide
                || event->type() == QEvent::WindowDeactivate)
                hidePanel();
        }
    }
    return QWidget::eventFilter(watched, event);
}

void CardActionBar::hideEvent(QHideEvent *event)
{
    // 卡片被筛掉或销毁前先收起面板，避免浮层留在屏幕上
    hidePanel();
    QWidget::hideEvent(event);
}





