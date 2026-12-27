/**
 * @file   TrayPopup.cpp
 * @brief  托盘右键快捷菜单（圆角卡片弹窗）实现
 * @author BlockBox Team
 * @date   2026-12-27
 */
#include "components/TrayPopup.h"

#include <QAbstractButton>
#include <QEvent>
#include <QFontMetrics>
#include <QGraphicsDropShadowEffect>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLayout>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QRadialGradient>
#include <QScreen>
#include <QVBoxLayout>
#include <QVariant>

#include "utils/AppVersion.h"
#include "utils/IconHelper.h"
#include "utils/ThemeManager.h"

namespace {

/** 卡片四周留给投影的透明边距 */
constexpr int kShadowMargin = 16;
/** 卡片本体宽度（弹窗总宽 = 卡片宽 + 两侧投影边距） */
constexpr int kCardWidth = 340;

QColor tokenColor(const char *token)
{
    ThemeManager *tm = ThemeManager::instance();
    if (!tm)
        return QColor();
    QColor color(tm->resolveTokens(QString::fromLatin1(token)).trimmed());
    return color.isValid() ? color : QColor(Qt::black);
}

void drawIcon(QPainter *painter, const QString &iconPath, const QColor &color, int size,
              const QPointF &center)
{
    if (iconPath.isEmpty())
        return;
    const QPixmap pixmap = IconHelper::loadColoredIcon(iconPath, color, size).pixmap(size, size);
    if (pixmap.isNull())
        return;
    painter->drawPixmap(QRectF(center.x() - size / 2.0, center.y() - size / 2.0, size, size),
                        pixmap, QRectF(pixmap.rect()));
}

} // namespace

/// 托盘弹窗里的统一按钮：启动主按钮、宫格入口、普通行、危险行
class TrayActionButton : public QAbstractButton
{
public:
    enum class Kind { Launch, Tile, Row };
    enum class Tone { Primary, Info, Warning, Success, Danger, Neutral };

    TrayActionButton(Kind kind, Tone tone, QWidget *parent = nullptr)
        : QAbstractButton(parent)
        , m_kind(kind)
        , m_tone(tone)
    {
        setCursor(Qt::PointingHandCursor);
        setFocusPolicy(Qt::NoFocus);
        setAttribute(Qt::WA_Hover, true);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        switch (kind) {
        case Kind::Launch: setFixedHeight(60); break;
        case Kind::Tile: setFixedHeight(44); break;
        case Kind::Row: setFixedHeight(36); break;
        }
        // 按下 / 松开时 QAbstractButton 会改 isDown()，这里补一次重绘
        connect(this, &QAbstractButton::pressed, this, [this]() { update(); });
        connect(this, &QAbstractButton::released, this, [this]() { update(); });
    }

    void setIconPath(const QString &path)
    {
        m_iconPath = path;
        update();
    }

    void setSubtitle(const QString &text)
    {
        if (m_subtitle == text)
            return;
        m_subtitle = text;
        update();
    }

    QSize sizeHint() const override
    {
        switch (m_kind) {
        case Kind::Launch: return QSize(280, 60);
        case Kind::Tile: return QSize(140, 44);
        case Kind::Row: return QSize(280, 36);
        }
        return QSize(200, 40);
    }

    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    bool event(QEvent *event) override
    {
        switch (event->type()) {
        case QEvent::Enter:
        case QEvent::Leave:
        case QEvent::HoverEnter:
        case QEvent::HoverLeave:
            update();
            break;
        default:
            break;
        }
        return QAbstractButton::event(event);
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

        switch (m_kind) {
        case Kind::Launch: paintLaunch(&painter); break;
        case Kind::Tile: paintTile(&painter); break;
        case Kind::Row: paintRow(&painter); break;
        }
    }

private:
    QColor toneColor(bool hovered) const
    {
        ThemeManager *tm = ThemeManager::instance();
        if (!tm)
            return QColor(Qt::darkGray);
        switch (m_tone) {
        case Tone::Primary: return tm->accentTextColor();
        case Tone::Info: return tokenColor("@INFO@");
        case Tone::Warning: return tokenColor("@WARNING_TEXT@");
        case Tone::Success: return tokenColor("@SUCCESS@");
        case Tone::Danger: return tokenColor("@DANGER_TEXT@");
        case Tone::Neutral:
            return hovered ? tm->accentTextColor() : tokenColor("@TEXT_SECONDARY@");
        }
        return tm->accentTextColor();
    }

    void paintLaunch(QPainter *p)
    {
        ThemeManager *tm = ThemeManager::instance();
        const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        const bool hovered = underMouse();
        const bool down = isDown();

        QColor base = tm ? QColor(tm->currentThemeColor()) : QColor(QStringLiteral("#2E7D32"));
        if (!base.isValid())
            base = QColor(QStringLiteral("#2E7D32"));
        if (down)
            base = base.darker(112);
        else if (hovered)
            base = base.lighter(112);

        QPainterPath shape;
        shape.addRoundedRect(r, 14, 14);
        QLinearGradient gradient(r.topLeft(), r.bottomRight());
        gradient.setColorAt(0.0, base.lighter(118));
        gradient.setColorAt(0.55, base);
        gradient.setColorAt(1.0, base.darker(112));
        p->fillPath(shape, gradient);

        // 右上角柔光：让色块有一点层次，不那么平
        p->save();
        p->setClipPath(shape);
        QRadialGradient glow(r.right() - 12, r.top() + 6, qMax(r.width(), r.height()) * 0.8);
        glow.setColorAt(0.0, QColor(255, 255, 255, 46));
        glow.setColorAt(1.0, QColor(255, 255, 255, 0));
        p->fillRect(r, glow);
        p->restore();

        p->setPen(QPen(QColor(255, 255, 255, hovered ? 82 : 52), 1));
        p->setBrush(Qt::NoBrush);
        p->drawPath(shape);

        const QRectF badge(r.left() + 13, r.center().y() - 19, 38, 38);
        p->setPen(Qt::NoPen);
        p->setBrush(QColor(255, 255, 255, hovered ? 66 : 44));
        p->drawRoundedRect(badge, 12, 12);
        drawIcon(p, m_iconPath, QColor(Qt::white), 22, badge.center());

        const qreal textLeft = r.left() + 63;
        const qreal textRight = r.right() - 30;

        QFont titleFont = font();
        titleFont.setPixelSize(15);
        titleFont.setWeight(QFont::DemiBold);
        p->setFont(titleFont);
        p->setPen(QColor(255, 255, 255, 248));
        const QFontMetrics titleMetrics(titleFont);
        const QRectF titleRect(textLeft, r.top() + 10, textRight - textLeft, 22);
        p->drawText(titleRect, Qt::AlignLeft | Qt::AlignVCenter,
                    titleMetrics.elidedText(text(), Qt::ElideRight,
                                            qMax(0, qRound(titleRect.width()))));

        QFont subFont = font();
        subFont.setPixelSize(11);
        p->setFont(subFont);
        p->setPen(QColor(255, 255, 255, 208));
        const QFontMetrics subMetrics(subFont);
        const QRectF subRect(textLeft, r.top() + 31, textRight - textLeft, 16);
        p->drawText(subRect, Qt::AlignLeft | Qt::AlignVCenter,
                    subMetrics.elidedText(m_subtitle, Qt::ElideRight,
                                          qMax(0, qRound(subRect.width()))));

        p->save();
        p->setOpacity(hovered ? 0.95 : 0.72);
        drawIcon(p, QStringLiteral(":/Images/Icons/chevron_right.svg"), QColor(Qt::white), 16,
                 QPointF(r.right() - 19, r.center().y()));
        p->restore();
    }

    void paintTile(QPainter *p)
    {
        const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        const bool hovered = underMouse();
        const bool down = isDown();
        const QColor card = tokenColor("@BG_CARD@");
        const bool dark = card.lightness() < 128;

        QPainterPath shape;
        shape.addRoundedRect(r, 11, 11);
        QColor fill = card;
        QColor border = tokenColor("@BORDER@");
        border.setAlphaF(dark ? 0.55 : 0.9);
        if (down) {
            fill = tokenColor("@BG_PRESSED@");
        } else if (hovered) {
            fill = tokenColor("@BG_HOVER@");
            border = tokenColor("@BORDER_STRONG@");
        }
        p->fillPath(shape, fill);
        p->setPen(QPen(border, 1));
        p->setBrush(Qt::NoBrush);
        p->drawPath(shape);

        const QRectF badge(r.left() + 9, r.center().y() - 15, 30, 30);
        const QColor tone = toneColor(hovered);
        QColor badgeBg = tone;
        badgeBg.setAlphaF(dark ? (hovered ? 0.30 : 0.20) : (hovered ? 0.18 : 0.11));
        p->setPen(Qt::NoPen);
        p->setBrush(badgeBg);
        p->drawRoundedRect(badge, 9, 9);
        drawIcon(p, m_iconPath, tone, 17, badge.center());

        QFont textFont = font();
        textFont.setPixelSize(13);
        textFont.setWeight(QFont::Medium);
        p->setFont(textFont);
        p->setPen(tokenColor("@TEXT_PRIMARY@"));
        const QRectF textRect(r.left() + 46, r.top(), r.width() - 46 - 8, r.height());
        const QFontMetrics metrics(textFont);
        p->drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter,
                    metrics.elidedText(text(), Qt::ElideRight,
                                       qMax(0, qRound(textRect.width()))));
    }

    void paintRow(QPainter *p)
    {
        const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        const bool hovered = underMouse();
        const bool down = isDown();
        const bool danger = (m_tone == Tone::Danger);

        if (hovered || down) {
            QPainterPath shape;
            shape.addRoundedRect(r, 9, 9);
            QColor fill;
            if (danger)
                fill = tokenColor("@DANGER_BG@");
            else if (down)
                fill = tokenColor("@BG_PRESSED@");
            else
                fill = tokenColor("@BG_HOVER@");
            p->fillPath(shape, fill);
        }

        const QPointF iconCenter(r.left() + 17, r.center().y());
        drawIcon(p, m_iconPath, toneColor(hovered), 18, iconCenter);

        QFont textFont = font();
        textFont.setPixelSize(13);
        textFont.setWeight(QFont::Medium);
        p->setFont(textFont);
        p->setPen(danger ? tokenColor("@DANGER_TEXT@") : tokenColor("@TEXT_PRIMARY@"));
        const QRectF textRect(r.left() + 34, r.top(), r.width() - 34 - 8, r.height());
        const QFontMetrics metrics(textFont);
        p->drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter,
                    metrics.elidedText(text(), Qt::ElideRight,
                                       qMax(0, qRound(textRect.width()))));
    }

    Kind m_kind;
    Tone m_tone;
    QString m_iconPath;
    QString m_subtitle;
};

TrayPopup::TrayPopup(QWidget *parent)
    : QWidget(parent, Qt::Popup | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint)
{
    setObjectName(QStringLiteral("trayPopup"));
    setAttribute(Qt::WA_TranslucentBackground, true);
    setFocusPolicy(Qt::StrongFocus);
    setFixedWidth(kCardWidth + kShadowMargin * 2);

    buildUi();
    retranslateUi();
    refreshTheme();

    if (ThemeManager *tm = ThemeManager::instance()) {
        // 主题、主题色、文字色、边框色都会改变卡片颜色，统一重刷
        connect(tm, &ThemeManager::themeChanged, this, [this](ThemeManager::ThemeType) { refreshTheme(); });
        connect(tm, &ThemeManager::themeColorChanged, this, [this](const QString &) { refreshTheme(); });
        connect(tm, &ThemeManager::textColorChanged, this, [this](const QString &) { refreshTheme(); });
        connect(tm, &ThemeManager::secondaryThemeColorChanged, this, [this](const QString &) { refreshTheme(); });
        connect(tm, &ThemeManager::borderColorChanged, this, [this](const QString &) { refreshTheme(); });
    }
}

TrayPopup::~TrayPopup() = default;

void TrayPopup::buildUi()
{
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(kShadowMargin, kShadowMargin, kShadowMargin, kShadowMargin);
    outer->setSpacing(0);

    m_card = new QWidget(this);
    m_card->setObjectName(QStringLiteral("trayCard"));
    m_card->setAttribute(Qt::WA_StyledBackground, true);
    outer->addWidget(m_card);

    auto *shadow = new QGraphicsDropShadowEffect(m_card);
    shadow->setBlurRadius(30);
    shadow->setOffset(0, 8);
    shadow->setColor(QColor(0, 0, 0, 60));
    m_card->setGraphicsEffect(shadow);

    auto *col = new QVBoxLayout(m_card);
    col->setContentsMargins(14, 14, 14, 14);
    col->setSpacing(0);

    // ── 顶部品牌区 ──
    auto *header = new QWidget(m_card);
    header->setObjectName(QStringLiteral("trayHeader"));
    header->setAttribute(Qt::WA_StyledBackground, true);
    auto *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(12, 10, 12, 10);
    headerLayout->setSpacing(10);

    auto *logoLabel = new QLabel(header);
    logoLabel->setFixedSize(34, 40);
    logoLabel->setAlignment(Qt::AlignCenter);
    const QPixmap cube(QStringLiteral(":/Images/blockbox_cube.png"));
    if (!cube.isNull()) {
        logoLabel->setPixmap(cube.scaled(QSize(32, 38), Qt::KeepAspectRatio,
                                         Qt::SmoothTransformation));
    }
    headerLayout->addWidget(logoLabel);

    auto *titleColumn = new QVBoxLayout;
    titleColumn->setContentsMargins(0, 0, 0, 0);
    titleColumn->setSpacing(1);
    m_titleLabel = new QLabel(header);
    m_titleLabel->setObjectName(QStringLiteral("trayTitle"));
    m_subtitleLabel = new QLabel(header);
    m_subtitleLabel->setObjectName(QStringLiteral("traySubtitle"));
    titleColumn->addWidget(m_titleLabel);
    titleColumn->addWidget(m_subtitleLabel);
    headerLayout->addLayout(titleColumn, 1);

    m_statusLabel = new QLabel(header);
    m_statusLabel->setObjectName(QStringLiteral("trayStatus"));
    m_statusLabel->setTextFormat(Qt::RichText);
    m_statusLabel->setAlignment(Qt::AlignCenter);
    headerLayout->addWidget(m_statusLabel, 0, Qt::AlignVCenter);
    col->addWidget(header);

    col->addSpacing(10);

    // ── 常用功能按钮 ──
    auto makeButton = [this](TrayActionButton::Kind kind, TrayActionButton::Tone tone,
                             const QString &iconPath, TrayAction action) {
        auto *button = new TrayActionButton(kind, tone, m_card);
        button->setProperty("trayAction", static_cast<int>(action));
        button->setIconPath(iconPath);
        button->setText(textForAction(action));
        connect(button, &QAbstractButton::clicked, this,
                [this, action]() { trigger(action); });
        return button;
    };

    m_launchButton = makeButton(TrayActionButton::Kind::Launch,
                                TrayActionButton::Tone::Primary,
                                QStringLiteral(":/Images/Icons/play.svg"),
                                TrayAction::LaunchGame);
    col->addWidget(m_launchButton);

    col->addSpacing(12);

    m_sectionLabel = new QLabel(m_card);
    m_sectionLabel->setObjectName(QStringLiteral("traySection"));
    col->addWidget(m_sectionLabel);
    col->addSpacing(6);

    auto *grid = new QGridLayout;
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(8);
    grid->setVerticalSpacing(8);
    grid->setColumnStretch(0, 1);
    grid->setColumnStretch(1, 1);

    auto addTile = [&](int row, int column, TrayAction action, const QString &iconPath,
                       TrayActionButton::Tone tone) {
        grid->addWidget(makeButton(TrayActionButton::Kind::Tile, tone, iconPath, action),
                        row, column);
    };
    addTile(0, 0, TrayAction::OpenResources,
            QStringLiteral(":/Images/Icons/nav_resources.svg"), TrayActionButton::Tone::Primary);
    addTile(0, 1, TrayAction::OpenInstanceManager,
            QStringLiteral(":/Images/Icons/instance_select.svg"), TrayActionButton::Tone::Info);
    addTile(1, 0, TrayAction::OpenTaskList,
            QStringLiteral(":/Images/Icons/download.svg"), TrayActionButton::Tone::Primary);
    addTile(1, 1, TrayAction::OpenAiAssistant,
            QStringLiteral(":/Images/Icons/brain.svg"), TrayActionButton::Tone::Info);
    addTile(2, 0, TrayAction::OpenMemoryOptimize,
            QStringLiteral(":/Images/Icons/memory.svg"), TrayActionButton::Tone::Warning);
    addTile(2, 1, TrayAction::CheckUpdates,
            QStringLiteral(":/Images/Icons/update.svg"), TrayActionButton::Tone::Success);
    col->addLayout(grid);

    col->addSpacing(10);

    auto makeDivider = [this]() {
        auto *line = new QWidget(m_card);
        line->setObjectName(QStringLiteral("trayDivider"));
        line->setAttribute(Qt::WA_StyledBackground, true);
        line->setFixedHeight(1);
        return line;
    };
    col->addWidget(makeDivider());
    col->addSpacing(8);

    // ── 窗口与设置 ──
    col->addWidget(makeButton(TrayActionButton::Kind::Row, TrayActionButton::Tone::Neutral,
                              QStringLiteral(":/Images/Icons/nav_home.svg"),
                              TrayAction::ShowWindow));
    col->addSpacing(2);
    col->addWidget(makeButton(TrayActionButton::Kind::Row, TrayActionButton::Tone::Neutral,
                              QStringLiteral(":/Images/Icons/nav_settings.svg"),
                              TrayAction::OpenSettings));

    col->addSpacing(8);
    col->addWidget(makeDivider());
    col->addSpacing(6);

    // ── 退出：危险色，悬停变浅红底 ──
    col->addWidget(makeButton(TrayActionButton::Kind::Row, TrayActionButton::Tone::Danger,
                              QStringLiteral(":/Images/Icons/close.svg"),
                              TrayAction::Quit));
}

void TrayPopup::refreshTheme()
{
    ThemeManager *tm = ThemeManager::instance();
    if (!tm)
        return;

    const QString qss = QStringLiteral(
        "QWidget#trayCard {"
        " background-color: @BG_CARD@;"
        " border: 1px solid @BORDER_STRONG@;"
        " border-radius: 18px;"
        "}"
        "QWidget#trayHeader {"
        " background: qlineargradient(x1:0, y1:0, x2:1, y2:1,"
        " stop:0 @PRIMARY_RGBA_26@, stop:0.55 @PRIMARY_RGBA_12@,"
        " stop:1 @PRIMARY_RGBA_8@);"
        " border: 1px solid @PRIMARY_RGBA_20@;"
        " border-radius: 14px;"
        "}"
        "QLabel#trayTitle {"
        " background: transparent; border: none;"
        " color: @TEXT_PRIMARY@; font-size: 17px; font-weight: 600;"
        "}"
        "QLabel#traySubtitle {"
        " background: transparent; border: none;"
        " color: @TEXT_SECONDARY@; font-size: 11px;"
        "}"
        "QLabel#trayStatus {"
        " background-color: @BG_CARD_GLASS@;"
        " border: 1px solid @BORDER@;"
        " border-radius: 11px;"
        " padding: 4px 10px;"
        " color: @TEXT_SECONDARY@;"
        " font-size: 11px;"
        "}"
        "QLabel#traySection {"
        " background: transparent; border: none;"
        " color: @TEXT_TERTIARY@; font-size: 11px; font-weight: 600;"
        " padding-left: 4px;"
        "}"
        "QWidget#trayDivider {"
        " background-color: @BORDER_LIGHT@;"
        " border: none;"
        " min-height: 1px; max-height: 1px;"
        "}");
    setStyleSheet(tm->resolveTokens(qss));

    if (m_card) {
        if (auto *shadow = qobject_cast<QGraphicsDropShadowEffect *>(m_card->graphicsEffect())) {
            const bool dark = tm->currentTheme() != ThemeManager::LightTheme;
            shadow->setBlurRadius(dark ? 34 : 30);
            shadow->setColor(QColor(0, 0, 0, dark ? 150 : 60));
        }
    }

    updateStatusText();
    // 自绘按钮每次 paint 都从主题取色，这里只需要让它们重画一次
    for (QAbstractButton *button : findChildren<QAbstractButton *>())
        button->update();
    update();
}

void TrayPopup::retranslateUi()
{
    if (m_titleLabel)
        m_titleLabel->setText(tr("方块盒子"));
    if (m_sectionLabel)
        m_sectionLabel->setText(tr("常用功能"));

    updateSubtitle();
    updateStatusText();
    updateLaunchSubtitle();

    for (QAbstractButton *button : findChildren<QAbstractButton *>()) {
        const QVariant actionValue = button->property("trayAction");
        if (actionValue.isValid())
            button->setText(textForAction(static_cast<TrayAction>(actionValue.toInt())));
    }
}

void TrayPopup::setLaunchHint(const QString &hint)
{
    if (m_launchHint == hint)
        return;
    m_launchHint = hint;
    updateLaunchSubtitle();
}

void TrayPopup::setEditionLabel(const QString &label)
{
    if (m_editionLabel == label)
        return;
    m_editionLabel = label;
    updateSubtitle();
}

void TrayPopup::updateSubtitle()
{
    if (!m_subtitleLabel)
        return;
    const QString version = AppVersion::current();
    m_subtitleLabel->setText(m_editionLabel.isEmpty()
                                 ? version
                                 : QStringLiteral("%1 · %2").arg(m_editionLabel, version));
}

void TrayPopup::updateLaunchSubtitle()
{
    if (!m_launchButton)
        return;
    m_launchButton->setSubtitle(m_launchHint.isEmpty()
                                    ? tr("选择实例后即可开始游戏")
                                    : m_launchHint);
}

void TrayPopup::updateStatusText()
{
    if (!m_statusLabel)
        return;
    m_statusLabel->setText(QStringLiteral("<span style=\"color:%1\">●</span>&nbsp;%2")
                               .arg(tokenColor("@SUCCESS@").name(),
                                    tr("运行中").toHtmlEscaped()));
}

QString TrayPopup::textForAction(TrayAction action) const
{
    switch (action) {
    case TrayAction::ShowWindow: return tr("显示主界面");
    case TrayAction::LaunchGame: return tr("启动游戏");
    case TrayAction::OpenInstanceManager: return tr("实例管理");
    case TrayAction::OpenResources: return tr("资源中心");
    case TrayAction::OpenTaskList: return tr("下载任务");
    case TrayAction::OpenAiAssistant: return tr("AI 助手");
    case TrayAction::OpenMemoryOptimize: return tr("内存优化");
    case TrayAction::OpenSettings: return tr("打开设置");
    case TrayAction::CheckUpdates: return tr("检查更新");
    case TrayAction::Quit: return tr("退出方块盒子");
    }
    return QString();
}

void TrayPopup::trigger(TrayAction action)
{
    // 先收起弹窗再发信号：接收方可能要弹对话框、切页面甚至退出程序
    hide();
    emit actionRequested(action);
}

void TrayPopup::popupAt(const QPoint &globalPos)
{
    updateGeometry();
    if (QLayout *layout = this->layout())
        layout->activate();
    adjustSize();

    const QSize popupSize = size();
    QScreen *screen = QGuiApplication::screenAt(globalPos);
    if (!screen)
        screen = QGuiApplication::primaryScreen();
    if (!screen) {
        move(globalPos);
        show();
        return;
    }

    const QRect available = screen->availableGeometry();
    const int gap = 8;

    // 默认贴在鼠标上方靠右：托盘图标通常在屏幕右下角；
    // 鼠标在屏幕左半边 / 上半边时再翻到另一侧，避免弹窗跑到屏幕外。
    int x = globalPos.x() - popupSize.width() + 24;
    int y = globalPos.y() - popupSize.height() - gap;
    if (globalPos.x() < available.left() + available.width() / 3)
        x = globalPos.x() - 24;
    if (globalPos.y() < available.top() + available.height() / 2)
        y = globalPos.y() + gap;

    const int minX = available.left() + 4;
    const int maxX = qMax(minX, available.right() - popupSize.width() - 3);
    const int minY = available.top() + 4;
    const int maxY = qMax(minY, available.bottom() - popupSize.height() - 3);
    move(qBound(minX, x, maxX), qBound(minY, y, maxY));

    show();
    raise();
    activateWindow();
}

void TrayPopup::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        hide();
        event->accept();
        return;
    }
    QWidget::keyPressEvent(event);
}
