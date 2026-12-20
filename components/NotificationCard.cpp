#include "NotificationCard.h"

#include <QApplication>
#include <QClipboard>
#include <QCursor>
#include <QFontMetrics>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QPainter>
#include <QPainterPath>
#include <QPropertyAnimation>
#include <QVBoxLayout>

#include "utils/IconHelper.h"
#include "utils/ThemeManager.h"

#include "platform.h"

namespace {

/// 左右留白与右侧操作区宽度：算卡片宽度和文字最大宽度时统一用这一套数
constexpr int kCardPadLeft = 18;
constexpr int kCardPadRight = 10;
constexpr int kCardGap = 10;
constexpr int kRightControlsWidth = 18 + 4 + 28; // 复制按钮 + 间距 + 倒计时

/// 提示卡文字 / 边框用色：标题、详情和倒计时共用一套，按类型与深浅主题取值
struct CardPalette {
    QColor accent;
    QColor background;
    QColor border;
    QColor text;
    QColor detailText;
    QColor mutedText;
};

QColor mixColor(const QColor &front, const QColor &back, qreal frontWeight)
{
    const qreal w = qBound(0.0, frontWeight, 1.0);
    return QColor::fromRgbF(front.redF() * w + back.redF() * (1.0 - w),
                            front.greenF() * w + back.greenF() * (1.0 - w),
                            front.blueF() * w + back.blueF() * (1.0 - w));
}

CardPalette paletteFor(NotificationCard::Type type)
{
    ThemeManager *tm = ThemeManager::instance();
    const bool isDark = (tm->currentTheme() == ThemeManager::DarkTheme);

    CardPalette p;
    switch (type) {
    case NotificationCard::Success:
        p.accent     = QColor("#4CAF50");
        p.background = isDark ? QColor("#1b3d1b") : QColor("#e8f5e9");
        p.border     = isDark ? QColor("#2d5d2d") : QColor("#c8e6c9");
        p.text       = isDark ? QColor("#a5d6a7") : QColor("#2e7d32");
        break;
    case NotificationCard::Info:
        p.accent     = QColor(tm->currentInfoAccentColor());
        p.background = isDark ? QColor("#1a2d3d") : QColor(tm->getInfoColorLight());
        p.border     = isDark ? QColor("#2d3d5d") : QColor(tm->getInfoColorLightAccent());
        p.text       = isDark ? QColor(tm->getInfoColorMediumAccent()) : QColor(tm->getInfoColorPressed());
        break;
    case NotificationCard::Error:
        p.accent     = QColor("#F44336");
        p.background = isDark ? QColor("#3d1a1a") : QColor("#ffebee");
        p.border     = isDark ? QColor("#5d2d2d") : QColor("#ffcdd2");
        p.text       = isDark ? QColor("#ef9a9a") : QColor("#c62828");
        break;
    }
    // 详情和倒计时用同一色相、低一档的对比度，层级清楚又不抢标题
    p.detailText = mixColor(p.text, p.background, 0.80);
    p.mutedText  = mixColor(p.text, p.background, 0.72);
    return p;
}

/// 把提示文案拆成「标题 + 详情」：首行当标题，换行后的内容当详情
void splitTitleDetail(const QString &text, QString *title, QString *detail)
{
    QString normalized = text;
    normalized.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    normalized.replace(QLatin1Char('\r'), QLatin1Char('\n'));

    const int firstBreak = normalized.indexOf(QLatin1Char('\n'));
    if (firstBreak < 0) {
        *title = normalized;
        detail->clear();
        return;
    }

    const QString firstLine = normalized.left(firstBreak);
    QString rest = normalized.mid(firstBreak + 1);
    while (rest.startsWith(QLatin1Char('\n')))
        rest.remove(0, 1);

    // 首行为空或后面没内容时不硬拆，整段按一条文字显示，避免把正文塞进小号详情里
    if (firstLine.trimmed().isEmpty() || rest.trimmed().isEmpty()) {
        *title = normalized;
        detail->clear();
        return;
    }
    *title = firstLine;
    *detail = rest;
}

} // namespace

NotificationCard::NotificationCard(const QString &text, Type type, int duration,
                                   const QString &actionText, QWidget *parent)
    : QWidget(parent)
    , m_text(text)
    , m_actionText(actionText)
    , m_type(type)
    , m_totalMs(duration)
    , m_remainingMs(duration)
    , m_dismissed(false)
    , m_finished(false)
    , m_textLabel(nullptr)
    , m_detailLabel(nullptr)
    , m_copyButton(nullptr)
    , m_actionButton(nullptr)
    , m_countdownLabel(nullptr)
    , m_opacityEffect(nullptr)
    , m_countdownTimer(nullptr)
    , m_hoverWatchdog(nullptr)
{
    setAttribute(Qt::WA_TranslucentBackground, true);

    // 先定字体再排版：initUI 里的文字宽度测量要和最终显示用同一套字体，
    // 否则长提示换行后的高度会估小，最后一行被裁掉
    setFont(QFont("Microsoft YaHei", 10));
    initUI();
    initStyle();

    // 倒计时用毫秒计时、40ms 刷新一次：文字每秒只换一次，但进度环是连续走的
    m_countdownTimer = new QTimer(this);
    m_countdownTimer->setInterval(40);
    connect(m_countdownTimer, &QTimer::timeout, this, &NotificationCard::onCountdownTick);
    m_countdownClock.start();
    m_countdownTimer->start();

    // 悬停暂停的看门狗：触屏、卡片被重排移走、窗口被切走时 leave 都可能收不到，
    // 没有它倒计时会永久停住，卡片就再也不会消失
    m_hoverWatchdog = new QTimer(this);
    m_hoverWatchdog->setInterval(400);
    connect(m_hoverWatchdog, &QTimer::timeout, this, &NotificationCard::onHoverWatchdog);

    // 滑入动画交给 NotificationManager 在所有卡片排好位之后再启动，
    // 否则会和「堆叠重排」的动画同时抢这个卡片的 pos
}

NotificationCard::~NotificationCard()
{
}

void NotificationCard::initUI()
{
    QString title;
    QString detail;
    splitTitleDetail(m_text, &title, &detail);

    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(kCardPadLeft, 9, kCardPadRight, 9);
    mainLayout->setSpacing(kCardGap);

    // 两段式文案竖着排：标题粗一点、详情小一号，长提示一眼能分出主次
    QVBoxLayout *textLayout = new QVBoxLayout;
    textLayout->setContentsMargins(0, 0, 0, 0);
    textLayout->setSpacing(3);

    m_textLabel = new QLabel(title, this);
    m_textLabel->setWordWrap(true);
    // 提示里常带路径、文件名和各种符号，固定按纯文本显示，
    // 免得文案里的 < > 被当成富文本标签吃掉
    m_textLabel->setTextFormat(Qt::PlainText);
    m_textLabel->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    m_textLabel->setMinimumWidth(100);
    m_textLabel->setMaximumWidth(360);
    textLayout->addWidget(m_textLabel);

    if (!detail.isEmpty()) {
        m_detailLabel = new QLabel(detail, this);
        m_detailLabel->setWordWrap(true);
        m_detailLabel->setTextFormat(Qt::PlainText);
        m_detailLabel->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
        m_detailLabel->setMinimumWidth(100);
        m_detailLabel->setMaximumWidth(360);
        textLayout->addWidget(m_detailLabel);
    }

    // 字号 / 字重直接设到 QFont 上，宽度和高度都按最终字体来量，别等样式表生效后才变
    QFont titleFont = m_textLabel->font();
    titleFont.setPixelSize(13);
    titleFont.setWeight(m_detailLabel ? QFont::DemiBold : QFont::Normal);
    m_textLabel->setFont(titleFont);
    if (m_detailLabel) {
        QFont detailFont = m_detailLabel->font();
        detailFont.setPixelSize(12);
        m_detailLabel->setFont(detailFont);
    }

    QHBoxLayout *rightLayout = new QHBoxLayout;
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(4);

    m_copyButton = new QPushButton(this);
    m_copyButton->setFixedSize(18, 18);
    m_copyButton->setCursor(Qt::PointingHandCursor);
    m_copyButton->setToolTip(tr("复制"));
    connect(m_copyButton, &QPushButton::clicked, this, &NotificationCard::onCopyClicked);

    QString themeColor = ThemeManager::instance()->currentThemeColor();
    m_copyButton->setIcon(IconHelper::loadColoredIcon(":/Images/Icons/copy.svg", QColor(themeColor), 14));

    if (!m_actionText.isEmpty()) {
        m_actionButton = new QPushButton(m_actionText, this);
        m_actionButton->setCursor(Qt::PointingHandCursor);
        m_actionButton->setToolTip(m_actionText);
        connect(m_actionButton, &QPushButton::clicked, this, [this]() {
            emit actionClicked(this);
        });
    }

    m_countdownLabel = new QLabel(QString("%1s").arg(remainingSeconds()), this);
    m_countdownLabel->setAlignment(Qt::AlignCenter);
    m_countdownLabel->setFixedWidth(28);
    m_countdownLabel->setCursor(Qt::PointingHandCursor);
    m_countdownLabel->setToolTip(tr("点击增加15秒"));
    m_countdownLabel->installEventFilter(this);
    QFont countdownFont = m_countdownLabel->font();
    countdownFont.setPixelSize(11);
    countdownFont.setWeight(QFont::DemiBold);
    m_countdownLabel->setFont(countdownFont);

    if (m_actionButton)
        rightLayout->addWidget(m_actionButton, 0, Qt::AlignVCenter);
    rightLayout->addWidget(m_copyButton, 0, Qt::AlignVCenter);
    rightLayout->addWidget(m_countdownLabel, 0, Qt::AlignVCenter);

    mainLayout->addLayout(textLayout, 1);
    mainLayout->addLayout(rightLayout);
    // 右侧按钮比文字高时，整块文字垂直居中，不会贴在卡片上沿
    mainLayout->setAlignment(textLayout, Qt::AlignVCenter);

    setLayout(mainLayout);

    // 按最长一行量文字宽度：wordWrap 打开后 QLabel::sizeHint 的宽度不可靠，
    // 直接用字体度量，长提示卡片才不会挤成一条窄条
    int contentWidth = 0;
    {
        const QFontMetrics titleMetrics(m_textLabel->font());
        const QStringList titleLines = title.split(QLatin1Char('\n'));
        for (const QString &line : titleLines)
            contentWidth = qMax(contentWidth, titleMetrics.horizontalAdvance(line));
        if (m_detailLabel) {
            const QFontMetrics detailMetrics(m_detailLabel->font());
            const QStringList detailLines = detail.split(QLatin1Char('\n'));
            for (const QString &line : detailLines)
                contentWidth = qMax(contentWidth, detailMetrics.horizontalAdvance(line));
        }
    }
    contentWidth = qBound(120, contentWidth, 360);

    // 宽度按所在窗口收窄：小窗 / 手机竖屏里 420px 的卡片会顶出屏幕右边
    // 附加操作按钮（如「网络自检」）会占掉右侧约 66px，也要算进排版宽度
    const int actionExtra = m_actionButton ? 66 : 0;
    const int frameExtra = kCardPadLeft + kCardGap + kRightControlsWidth + kCardPadRight;
    QWidget *host = parentWidget();
    const int hostWidth = host ? host->width() : 0;
    const int maxWidth = hostWidth > 0 ? qBound(160, hostWidth - 32, 420) : 420;
    const int w = qMin(maxWidth, qMax(160, contentWidth + frameExtra + actionExtra));
    setFixedWidth(w);
    const int textWidth = qMax(100, w - frameExtra - actionExtra);

    // 宽度固定后按实际宽度量文字高度：QLabel 自动换行时只调 adjustSize() 会按旧宽度
    // 估出偏高 / 偏低的高度，卡片要么底部空一大块，要么最后一行被裁掉
    m_textLabel->setFixedWidth(textWidth);
    int titleHeight = m_textLabel->heightForWidth(textWidth);
    if (titleHeight <= 0)
        titleHeight = m_textLabel->sizeHint().height();
    m_textLabel->setFixedHeight(titleHeight);
    int detailHeight = 0;
    if (m_detailLabel) {
        m_detailLabel->setFixedWidth(textWidth);
        detailHeight = m_detailLabel->heightForWidth(textWidth);
        if (detailHeight <= 0)
            detailHeight = m_detailLabel->sizeHint().height();
        m_detailLabel->setFixedHeight(detailHeight);
    }
    const int textHeight = titleHeight + (m_detailLabel ? 3 + detailHeight : 0);
    // 单行文字只有 17~18px，比右侧的按钮矮；留一个下限，按钮不会被压掉一截
    const int minContentHeight = m_actionButton ? 22 : 18;
    setFixedHeight(qMax(textHeight, minContentHeight) + 9 + 9);
}

void NotificationCard::initStyle()
{
    setFont(QFont("Microsoft YaHei", 10));

    const CardPalette colors = paletteFor(m_type);

    // 两段式文案的标题加粗；单行提示保持常规字重，整句加粗反而显得吵
    // 字号和字重在 initUI 里已经按最终字体设过，这里只负责颜色
    m_textLabel->setStyleSheet(QStringLiteral(
        "QLabel {"
        "    color: %1;"
        "    background: transparent;"
        "    border: none;"
        "}"
    ).arg(colors.text.name()));

    if (m_detailLabel) {
        m_detailLabel->setStyleSheet(QStringLiteral(
            "QLabel {"
            "    color: %1;"
            "    background: transparent;"
            "    border: none;"
            "}"
        ).arg(colors.detailText.name()));
    }

    m_copyButton->setStyleSheet(
        "QPushButton {"
        "    background: transparent;"
        "    border: none;"
        "    border-radius: 3px;"
        "    padding: 1px;"
        "}"
        "QPushButton:hover {"
        "    background-color: rgba(128,128,128,0.15);"
        "}"
    );

    if (m_actionButton) {
        m_actionButton->setStyleSheet(QStringLiteral(
            "QPushButton {"
            "    background: transparent;"
            "    border: 1px solid palette(mid);"
            "    border-radius: 9px;"
            "    padding: 1px 8px;"
            "    font-size: 11px;"
            "    color: %1;"
            "}"
            "QPushButton:hover {"
            "    background-color: rgba(128,128,128,0.15);"
            "}"
        ).arg(colors.text.name()));
    }

    m_countdownLabel->setStyleSheet(QStringLiteral(
        "QLabel {"
        "    color: %1;"
        "    background: transparent;"
        "    border: none;"
        "}"
    ).arg(colors.mutedText.name()));
}

void NotificationCard::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const CardPalette colors = paletteFor(m_type);

    QRect r = rect().adjusted(1, 1, -1, -1);
    int radius = 8;

    QPainterPath bodyPath;
    bodyPath.addRoundedRect(r, radius, radius);
    painter.fillPath(bodyPath, colors.background);

    painter.setPen(QPen(colors.border, 1));
    painter.drawPath(bodyPath);

    QPainterPath accentPath;
    accentPath.addRoundedRect(QRectF(r.left(), r.top(), 5, r.height()), 3, 3);
    QPainterPath clipPath;
    clipPath.addRoundedRect(r, radius, radius);
    accentPath = clipPath.intersected(accentPath);
    painter.fillPath(accentPath, colors.accent);

    if (m_totalMs > 0 && m_remainingMs > 0) {
        const qreal progress = qBound(0.0, qreal(m_remainingMs) / qreal(m_totalMs), 1.0);
        if (progress > 0.0) {
            qreal pw = r.width(), ph = r.height();
            qreal perimeter = 2.0 * (pw + ph) - 8.0 * radius + 2.0 * 3.14159265358979323846 * radius;
            qreal drawn = progress * perimeter;

            // 进度环跟着类型主色走，和左侧色条呼应；透明度收一点，不盖过文字
            QColor ringColor = colors.accent;
            ringColor.setAlpha(190);
            QPen ringPen(ringColor, 2);
            ringPen.setDashPattern({drawn, perimeter});
            painter.setPen(ringPen);
            painter.setBrush(Qt::NoBrush);

            QPainterPath ringPath;
            ringPath.addRoundedRect(r, radius, radius);
            painter.drawPath(ringPath);
        }
    }
}

void NotificationCard::startSlideIn()
{
    QWidget *p = parentWidget();
    if (!p) return;

    // 先停掉重排时可能已经给这张卡挂上的位置动画，滑入才是唯一动作者
    stopPosAnimations();
    stopFadeAnimations();

    // 与 NotificationManager::repositionAll 的落点保持一致：
    // 桌面左下角，手机水平居中（左下角是侧边导航）
    const bool mobile = (Platform::getFormFactor() == Platform::FormFactor::Mobile);
    int endX = mobile ? (p->width() - width()) / 2 : 16;
    // 兜底：窗口比卡片还小时把卡片拉回窗口内，别让它露在窗口外面
    endX = qBound(8, endX, qMax(8, p->width() - width() - 8));
    int targetY = qBound(8, p->height() - height() - 16, qMax(8, p->height() - height() - 8));

    int startX = mobile ? endX : -width();
    int startY = mobile ? p->height() : targetY; // 手机端从底部滑入

    move(startX, startY);
    show();
    raise();

    QPropertyAnimation *anim = new QPropertyAnimation(this, "pos", this);
    anim->setDuration(300);
    anim->setStartValue(QPoint(startX, startY));
    anim->setEndValue(QPoint(endX, targetY));
    anim->setEasingCurve(QEasingCurve::OutCubic);
    anim->start(QAbstractAnimation::DeleteWhenStopped);

    // 滑入的同时淡入：卡片不会整块「拍」到屏幕上
    if (!m_opacityEffect) {
        m_opacityEffect = new QGraphicsOpacityEffect(this);
        setGraphicsEffect(m_opacityEffect);
    }
    m_opacityEffect->setOpacity(0.0);
    fadeOpacity(0.0, 1.0, 200, QEasingCurve::OutCubic, true);
}

void NotificationCard::stopPosAnimations()
{
    const QList<QPropertyAnimation *> anims = findChildren<QPropertyAnimation *>();
    for (QPropertyAnimation *anim : anims) {
        if (anim->propertyName() == QByteArrayLiteral("pos"))
            anim->stop();
    }
}

void NotificationCard::stopFadeAnimations()
{
    const QList<QPropertyAnimation *> anims =
        findChildren<QPropertyAnimation *>(QStringLiteral("opacityFade"));
    for (QPropertyAnimation *anim : anims)
        anim->stop();
}

void NotificationCard::fadeOpacity(qreal from, qreal to, int duration, QEasingCurve::Type easing,
                                   bool clearWhenDone)
{
    if (!m_opacityEffect)
        return;

    stopFadeAnimations();

    QPropertyAnimation *anim = new QPropertyAnimation(m_opacityEffect, "opacity", this);
    anim->setObjectName(QStringLiteral("opacityFade"));
    anim->setDuration(duration);
    anim->setStartValue(from);
    anim->setEndValue(to);
    anim->setEasingCurve(easing);
    if (clearWhenDone) {
        connect(anim, &QPropertyAnimation::finished, this, [this]() {
            if (m_dismissed || m_finished)
                return;
            // 信号还在动画的收尾流程里，延后一拍再摘特效
            QTimer::singleShot(0, this, [this]() {
                if (!m_dismissed && !m_finished)
                    clearOpacityEffect();
            });
        });
    }
    anim->start(QAbstractAnimation::DeleteWhenStopped);
}

void NotificationCard::clearOpacityEffect()
{
    if (!m_opacityEffect)
        return;
    stopFadeAnimations();
    setGraphicsEffect(nullptr);
    m_opacityEffect = nullptr;
}

void NotificationCard::dismiss()
{
    if (m_dismissed) return;
    m_dismissed = true;

    m_countdownTimer->stop();
    m_hoverWatchdog->stop();
    stopPosAnimations();

    // 边滑出边淡出；正在淡入中途被打断时，从当前透明度接着淡
    stopFadeAnimations();
    if (!m_opacityEffect) {
        m_opacityEffect = new QGraphicsOpacityEffect(this);
        setGraphicsEffect(m_opacityEffect);
    }
    fadeOpacity(m_opacityEffect->opacity(), 0.0, 180, QEasingCurve::InCubic, false);

    // 退出方向与滑入方向对称：桌面滑出左边缘，手机滑出底边缘
    QWidget *p = parentWidget();
    const bool mobile = (Platform::getFormFactor() == Platform::FormFactor::Mobile);
    const QPoint exitPos = mobile ? QPoint(pos().x(), p ? p->height() + 8 : pos().y() + height() + 8)
                                  : QPoint(-width(), pos().y());

    QPropertyAnimation *anim = new QPropertyAnimation(this, "pos", this);
    anim->setDuration(220);
    anim->setStartValue(pos());
    anim->setEndValue(exitPos);
    anim->setEasingCurve(QEasingCurve::InCubic);

    connect(anim, &QPropertyAnimation::finished, this, &NotificationCard::finishDismiss);
    anim->start(QAbstractAnimation::DeleteWhenStopped);

    // 兜底：滑出动画万一被外部停掉（重排 / 窗口缩放等），finished 就不再发出，
    // 卡片会永远显示「0s」停在屏幕上。到点直接收尾，宁可少一段动画也不留残影
    QTimer::singleShot(600, this, &NotificationCard::finishDismiss);
}

void NotificationCard::finishDismiss()
{
    if (m_finished) return;
    m_finished = true;

    // 可能还有没跑完的滑出 / 重排 / 淡出动画，先停掉再隐藏销毁
    stopPosAnimations();
    stopFadeAnimations();
    clearOpacityEffect();
    emit dismissRequested(this);
    hide();
    deleteLater();
}

void NotificationCard::extendTime(int seconds)
{
    if (m_dismissed) return;

    const int limitMs = 30000;
    m_remainingMs = qMin(limitMs, m_remainingMs + seconds * 1000);
    // 剩余时间比原来的总时长还长时，把总时长一起抬高，进度环重新回满而不是超出一圈
    if (m_remainingMs > m_totalMs)
        m_totalMs = m_remainingMs;
    updateCountdownLabel();
    update();

    if (!m_countdownTimer->isActive()) {
        m_countdownClock.start();
        m_countdownTimer->start();
    }

    emit timeExtended(this);
}

void NotificationCard::updateCountdownLabel()
{
    const int secs = (m_remainingMs + 999) / 1000;
    const QString text = QStringLiteral("%1s").arg(secs);
    if (m_countdownLabel->text() != text)
        m_countdownLabel->setText(text);
}

void NotificationCard::onCountdownTick()
{
    const qint64 elapsed = m_countdownClock.isValid()
        ? m_countdownClock.restart()
        : m_countdownTimer->interval();
    m_remainingMs = int(qMax<qint64>(0, qint64(m_remainingMs) - elapsed));

    updateCountdownLabel();
    update(); // 进度环每 40ms 重画一次，倒计时是连续缩回去的

    if (m_remainingMs <= 0) {
        m_remainingMs = 0;
        m_countdownLabel->setText(QStringLiteral("0s"));
        dismiss();
    }
}

void NotificationCard::onCopyClicked()
{
    QClipboard *clipboard = QApplication::clipboard();
    clipboard->setText(m_text);

    QColor flashColor;
    switch (m_type) {
    case Success: flashColor = QColor("#4CAF50"); break;
    case Info:    flashColor = QColor(ThemeManager::instance()->currentInfoAccentColor()); break;
    case Error:   flashColor = QColor("#F44336"); break;
    }
    m_copyButton->setIcon(IconHelper::loadColoredIcon(":/Images/Icons/copy.svg", flashColor, 16));

    QTimer::singleShot(600, this, [this]() {
        QString themeColor = ThemeManager::instance()->currentThemeColor();
        m_copyButton->setIcon(IconHelper::loadColoredIcon(":/Images/Icons/copy.svg", QColor(themeColor), 16));
    });

    emit copyClicked(m_text);
}

bool NotificationCard::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == m_countdownLabel) {
        if (event->type() == QEvent::MouseButtonPress) {
            extendTime(15);
            return true;
        }
    }
    return QWidget::eventFilter(obj, event);
}

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
void NotificationCard::enterEvent(QEnterEvent *event)
#else
void NotificationCard::enterEvent(QEvent *event)
#endif
{
    QWidget::enterEvent(event);
#ifndef Q_OS_ANDROID
    // 悬停暂停倒计时（鼠标交互）。触屏设备没有悬停，enter/leave 事件
    // 不可靠：leave 收不到会让倒计时永久停住，通知卡成"残影"不消失。
    if (m_dismissed || !m_countdownTimer->isActive())
        return;
    m_countdownTimer->stop();
    m_hoverWatchdog->start();
#endif
}

void NotificationCard::leaveEvent(QEvent *event)
{
    QWidget::leaveEvent(event);
#ifndef Q_OS_ANDROID
    m_hoverWatchdog->stop();
    resumeCountdownIfNeeded();
#endif
}

void NotificationCard::onHoverWatchdog()
{
    if (m_dismissed || !pointerOnCard()) {
        m_hoverWatchdog->stop();
        resumeCountdownIfNeeded();
    }
}

void NotificationCard::resumeCountdownIfNeeded()
{
    if (!m_dismissed && m_remainingMs > 0 && !m_countdownTimer->isActive()) {
        // 重新起表：暂停期间流逝的时间不算进倒计时
        m_countdownClock.start();
        m_countdownTimer->start();
    }
}

bool NotificationCard::pointerOnCard() const
{
#ifdef Q_OS_ANDROID
    return false;
#else
    if (!isVisible())
        return false;
    // 窗口不在前台（切到桌面 / 别的软件）就别再因为指针恰好压在卡片上而暂停，
    // 否则回到软件时会看到一个永远不动的提示卡
    QWidget *top = window();
    if (top && !top->isActiveWindow())
        return false;
    return rect().contains(mapFromGlobal(QCursor::pos()));
#endif
}
