/**
 * @file   PromoSharePage.cpp
 * @brief  推荐分享页实现（第三次启动方块盒子时展示的独立整页）
 * @author BlockBox Team
 * @date   2026-12-27
 *
 * 页面沿用新手引导的品牌视觉：顶部品牌渐变横幅 + 白色卡片 + 主题色按钮，
 * 全部颜色走全局主题占位符，浅色 / 深色 / 自定义主题色都能自动跟随。
 */

#include "PromoSharePage.h"

#include "utils/IconHelper.h"
#include "utils/ThemeManager.h"

#include <QClipboard>
#include <QDesktopServices>
#include <QFrame>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPolygonF>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QShowEvent>
#include <QStyle>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QtMath>

namespace {
/** 与设置「关于」、官网保持一致 */
const char *const kWebsiteUrl = "https://mcblockbox.top";
const char *const kGithubUrl = "https://github.com/Juanyun0601/BlockBox";
const char *const kBilibiliUrl = "https://space.bilibili.com/3690986001664040";
const char *const kDouyinUrl = "https://v.douyin.com/BrpxKtD1NJI/";

/// 白字压在品牌色上要读得清：把主题色压到足够深的明度，白 / 灰主题色则退成深灰
QColor promoHeroColor()
{
    QColor color(ThemeManager::instance()->currentThemeColor());
    if (!color.isValid())
        color = QColor(QStringLiteral("#10B981"));
    if (color.hsvSaturation() < 40)
        return QColor(63, 68, 76);
    return QColor::fromHsv(color.hue(), color.hsvSaturation(), qMin(color.value(), 145));
}

/**
 * 顶部横幅：品牌渐变底 + 柔光 + 等距小方块装饰。
 * 背景用 QPainter 画，标题、说明、logo 仍交给布局和 QSS；
 * 主题或主题色变化时 update() 重绘即可，颜色跟着用户当前设置。
 */
class PromoHero : public QWidget
{
public:
    using QWidget::QWidget;

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);

        const QRectF bounds = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        QPainterPath shape;
        shape.addRoundedRect(bounds, 24.0, 24.0);

        const QColor base = promoHeroColor();
        QLinearGradient background(bounds.topLeft(), bounds.bottomRight());
        background.setColorAt(0.0, base.lighter(122));
        background.setColorAt(0.55, base);
        background.setColorAt(1.0, base.darker(132));
        painter.fillPath(shape, background);

        painter.save();
        painter.setClipPath(shape);

        // 右上角柔光；装饰小方块只放在足够宽的位置，避免挡到左侧文字
        const QPointF glowCenter(bounds.right() - bounds.width() * 0.15,
                                 bounds.top() + bounds.height() * 0.2);
        QRadialGradient glow(glowCenter, bounds.width() * 0.46);
        glow.setColorAt(0.0, QColor(255, 255, 255, 46));
        glow.setColorAt(1.0, QColor(255, 255, 255, 0));
        painter.fillRect(bounds, glow);

        if (width() >= 760) {
            paintCube(painter, QPointF(width() - 92.0, height() * 0.42), 34.0, 30);
            paintCube(painter, QPointF(width() - 164.0, height() * 0.72), 21.0, 20);
            paintCube(painter, QPointF(width() - 72.0, height() * 0.78), 15.0, 16);
        }
        painter.restore();

        painter.setPen(QPen(QColor(255, 255, 255, 46), 1.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(shape);
    }

private:
    static void paintCube(QPainter &painter, const QPointF &center, qreal radius, int alpha)
    {
        const qreal half = radius * 0.866;
        QPolygonF top;
        top << QPointF(center.x(), center.y() - radius)
            << QPointF(center.x() + half, center.y() - radius * 0.5)
            << QPointF(center.x(), center.y())
            << QPointF(center.x() - half, center.y() - radius * 0.5);
        QPolygonF left;
        left << QPointF(center.x() - half, center.y() - radius * 0.5)
             << QPointF(center.x(), center.y())
             << QPointF(center.x(), center.y() + radius)
             << QPointF(center.x() - half, center.y() + radius * 0.5);
        QPolygonF right;
        right << QPointF(center.x() + half, center.y() - radius * 0.5)
              << QPointF(center.x(), center.y())
              << QPointF(center.x(), center.y() + radius)
              << QPointF(center.x() + half, center.y() + radius * 0.5);

        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(255, 255, 255, alpha));
        painter.drawPolygon(top);
        painter.setBrush(QColor(255, 255, 255, alpha * 0.62));
        painter.drawPolygon(left);
        painter.setBrush(QColor(255, 255, 255, alpha * 0.36));
        painter.drawPolygon(right);
    }
};
} // namespace

PromoSharePage::PromoSharePage(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("PromoSharePage"));
    buildUI();

    connect(ThemeManager::instance(), &ThemeManager::themeChanged, this,
            [this](ThemeManager::ThemeType) { applyTheme(); });
    connect(ThemeManager::instance(), &ThemeManager::themeColorChanged, this,
            [this](const QString &) { applyTheme(); });

    resetFeedback();
    applyTheme();
}

void PromoSharePage::buildUI()
{
    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    QFrame *card = new QFrame(this);
    card->setObjectName(QStringLiteral("promoShareCard"));
    card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    root->addWidget(card);

    QVBoxLayout *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(0, 0, 0, 0);
    cardLayout->setSpacing(0);

    QScrollArea *scroll = new QScrollArea(card);
    scroll->setObjectName(QStringLiteral("promoShareScroll"));
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    QWidget *content = new QWidget(scroll);
    content->setObjectName(QStringLiteral("promoShareContent"));
    scroll->setWidget(content);
    cardLayout->addWidget(scroll);

    QVBoxLayout *lay = new QVBoxLayout(content);
    lay->setContentsMargins(44, 26, 44, 24);
    lay->setSpacing(14);
    // 内容整体居中：窗口够高时上下留白均匀，窗口矮时交给滚动区
    lay->addStretch(1);

    // ── 顶部品牌横幅（自绘渐变 + 等距小方块）──
    m_hero = new PromoHero(content);
    m_hero->setObjectName(QStringLiteral("promoShareHero"));
    m_hero->setMinimumHeight(176);
    m_hero->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    QHBoxLayout *heroLay = new QHBoxLayout(m_hero);
    heroLay->setContentsMargins(28, 20, 28, 20);
    heroLay->setSpacing(22);

    QLabel *logo = new QLabel(m_hero);
    logo->setObjectName(QStringLiteral("promoShareLogo"));
    logo->setFixedSize(88, 88);
    logo->setAlignment(Qt::AlignCenter);
    const QPixmap cube(QStringLiteral(":/Images/blockbox_cube.png"));
    if (!cube.isNull()) {
        logo->setPixmap(cube.scaled(64, 64, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
    heroLay->addWidget(logo, 0, Qt::AlignVCenter);

    QVBoxLayout *heroText = new QVBoxLayout();
    heroText->setContentsMargins(0, 0, 0, 0);
    heroText->setSpacing(5);

    QLabel *heroTag = new QLabel(tr("感谢使用 · 一起推广"), m_hero);
    heroTag->setObjectName(QStringLiteral("promoShareHeroTag"));
    heroTag->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
    heroText->addWidget(heroTag, 0, Qt::AlignLeft);

    QLabel *heroTitle = new QLabel(tr("把方块盒子，推荐给更多朋友"), m_hero);
    heroTitle->setObjectName(QStringLiteral("promoShareHeroTitle"));
    heroTitle->setWordWrap(true);
    heroText->addWidget(heroTitle);

    QLabel *heroDesc = new QLabel(
        tr("你的每一次分享，都会让更多玩家发现这个方块世界。选一种顺手的方式，帮我们个小忙吧。"),
        m_hero);
    heroDesc->setObjectName(QStringLiteral("promoShareHeroDesc"));
    heroDesc->setWordWrap(true);
    heroText->addWidget(heroDesc);

    heroLay->addLayout(heroText, 1);
    lay->addWidget(m_hero);

    // ── 卡片区标题 ──
    QHBoxLayout *sectionRow = new QHBoxLayout();
    sectionRow->setContentsMargins(4, 2, 4, 0);
    sectionRow->setSpacing(10);
    QLabel *sectionTitle = new QLabel(tr("选一种顺手的方式"), content);
    sectionTitle->setObjectName(QStringLiteral("promoShareSectionTitle"));
    m_sectionHint = new QLabel(tr("都能帮上忙"), content);
    m_sectionHint->setObjectName(QStringLiteral("promoShareSectionHint"));
    sectionRow->addWidget(sectionTitle);
    sectionRow->addStretch(1);
    sectionRow->addWidget(m_sectionHint);
    lay->addLayout(sectionRow);

    // ── 四张卡片 ──
    auto makeCard = [this, content](const QString &iconPath, const QString &titleText,
                                    const QString &descText) -> QFrame * {
        QFrame *card = new QFrame(content);
        card->setObjectName(QStringLiteral("promoShareCardItem"));
        card->setMinimumHeight(164);
        card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

        QVBoxLayout *cardLay = new QVBoxLayout(card);
        cardLay->setContentsMargins(18, 15, 18, 15);
        cardLay->setSpacing(8);

        QLabel *icon = new QLabel(card);
        icon->setObjectName(QStringLiteral("promoShareIconBadge"));
        icon->setFixedSize(40, 40);
        icon->setAlignment(Qt::AlignCenter);
        m_iconLabels.append(icon);
        m_iconPaths.append(iconPath);
        cardLay->addWidget(icon, 0, Qt::AlignLeft);

        QLabel *title = new QLabel(titleText, card);
        title->setObjectName(QStringLiteral("promoShareCardTitle"));
        title->setWordWrap(true);
        cardLay->addWidget(title);

        QLabel *desc = new QLabel(descText, card);
        desc->setObjectName(QStringLiteral("promoShareCardDesc"));
        desc->setWordWrap(true);
        cardLay->addWidget(desc);
        cardLay->addStretch(1);

        return card;
    };

    auto makeActionBtn = [](const QString &text, QWidget *parent) -> QPushButton * {
        QPushButton *button = new QPushButton(text, parent);
        button->setObjectName(QStringLiteral("promoShareActionBtn"));
        button->setCursor(Qt::PointingHandCursor);
        button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        return button;
    };

    auto openLink = [this](const QString &url) {
        if (!QDesktopServices::openUrl(QUrl(url))) {
            // 系统没浏览器可用时别让用户白点：把链接放进剪贴板
            if (QClipboard *clipboard = QGuiApplication::clipboard())
                clipboard->setText(url);
            if (m_note) {
                m_note->setText(tr("链接没能直接打开，已复制到剪贴板"));
                m_note->setProperty("state", QStringLiteral("ok"));
                m_note->style()->unpolish(m_note);
                m_note->style()->polish(m_note);
            }
            if (m_resetTimer)
                m_resetTimer->start(3200);
        }
    };

    // 1. 推荐给朋友
    QFrame *friendCard = makeCard(
        QStringLiteral(":/Images/Icons/share.svg"),
        tr("推荐给朋友"),
        tr("我已经帮你写好一段介绍，复制后发给好友、群聊或社区就行。"));
    {
        QHBoxLayout *row = new QHBoxLayout();
        row->setContentsMargins(0, 0, 0, 0);
        row->setSpacing(8);
        m_copyBtn = makeActionBtn(tr("复制推荐文案"), friendCard);
        connect(m_copyBtn, &QPushButton::clicked, this, &PromoSharePage::copyRecommendText);
        row->addWidget(m_copyBtn);
        row->addStretch(1);
        static_cast<QVBoxLayout *>(friendCard->layout())->addLayout(row);
    }

    // 2. 关注官方账号
    QFrame *followCard = makeCard(
        QStringLiteral(":/Images/Icons/like.svg"),
        tr("关注官方账号"),
        tr("在 B 站或抖音关注方块盒子，第一时间看到更新、教程和幕后。"));
    {
        QHBoxLayout *row = new QHBoxLayout();
        row->setContentsMargins(0, 0, 0, 0);
        row->setSpacing(8);
        QPushButton *biliBtn = makeActionBtn(tr("哔哩哔哩"), followCard);
        QPushButton *douyinBtn = makeActionBtn(tr("抖音"), followCard);
        connect(biliBtn, &QPushButton::clicked, this,
                [openLink]() { openLink(QString::fromLatin1(kBilibiliUrl)); });
        connect(douyinBtn, &QPushButton::clicked, this,
                [openLink]() { openLink(QString::fromLatin1(kDouyinUrl)); });
        row->addWidget(biliBtn);
        row->addWidget(douyinBtn);
        row->addStretch(1);
        static_cast<QVBoxLayout *>(followCard->layout())->addLayout(row);
    }

    // 3. GitHub Star
    QFrame *starCard = makeCard(
        QStringLiteral(":/Images/Icons/star.svg"),
        tr("GitHub 点个 Star"),
        tr("方块盒子在 GitHub 开源。点亮 Star，能让更多开发者看见它。"));
    {
        QHBoxLayout *row = new QHBoxLayout();
        row->setContentsMargins(0, 0, 0, 0);
        row->setSpacing(8);
        QPushButton *githubBtn = makeActionBtn(tr("去 GitHub"), starCard);
        connect(githubBtn, &QPushButton::clicked, this,
                [openLink]() { openLink(QString::fromLatin1(kGithubUrl)); });
        row->addWidget(githubBtn);
        row->addStretch(1);
        static_cast<QVBoxLayout *>(starCard->layout())->addLayout(row);
    }

    // 4. 存在问题？→ 去软件内反馈页
    QFrame *feedbackCard = makeCard(
        QStringLiteral(":/Images/Icons/feedback.svg"),
        tr("存在问题？"),
        tr("遇到 Bug、启动失败或有新的想法，都可以告诉我们，我们会尽快查看。"));
    {
        QHBoxLayout *row = new QHBoxLayout();
        row->setContentsMargins(0, 0, 0, 0);
        row->setSpacing(8);
        QPushButton *feedbackBtn = makeActionBtn(tr("前去反馈问题"), feedbackCard);
        connect(feedbackBtn, &QPushButton::clicked, this, &PromoSharePage::feedbackRequested);
        row->addWidget(feedbackBtn);
        row->addStretch(1);
        static_cast<QVBoxLayout *>(feedbackCard->layout())->addLayout(row);
    }

    m_cards = {friendCard, followCard, starCard, feedbackCard};
    m_cardGrid = new QGridLayout();
    m_cardGrid->setContentsMargins(0, 0, 0, 0);
    m_cardGrid->setHorizontalSpacing(14);
    m_cardGrid->setVerticalSpacing(14);
    lay->addLayout(m_cardGrid);

    // 复制 / 打开链接后的反馈；默认就是一行简短的官网说明
    m_note = new QLabel(content);
    m_note->setObjectName(QStringLiteral("promoShareNote"));
    m_note->setAlignment(Qt::AlignCenter);
    m_note->setWordWrap(true);
    lay->addWidget(m_note);

    // ── 收尾按钮：不分享也能直接回到主界面 ──
    QHBoxLayout *finalRow = new QHBoxLayout();
    finalRow->setContentsMargins(0, 0, 0, 0);
    finalRow->setSpacing(12);
    finalRow->addStretch(1);
    QPushButton *startBtn = new QPushButton(tr("继续使用方块盒子"), content);
    startBtn->setObjectName(QStringLiteral("promoShareStartBtn"));
    startBtn->setCursor(Qt::PointingHandCursor);
    connect(startBtn, &QPushButton::clicked, this, &PromoSharePage::finished);
    finalRow->addWidget(startBtn);
    finalRow->addStretch(1);
    lay->addLayout(finalRow);
    lay->addStretch(1);

    m_resetTimer = new QTimer(this);
    m_resetTimer->setSingleShot(true);
    connect(m_resetTimer, &QTimer::timeout, this, &PromoSharePage::resetFeedback);

    updateCardLayout();
}

QString PromoSharePage::recommendText() const
{
    return tr("推荐一个 Minecraft 启动器——方块盒子 BlockBox！\n"
              "Windows、Linux、安卓和鸿蒙都能用，Java 版、基岩版甚至Rust版都能玩；"
              "模组、实例、联机、论坛也都在一个盒子里，AI助手全程加持。\n"
              "官网：")
           + QString::fromLatin1(kWebsiteUrl);
}

void PromoSharePage::copyRecommendText()
{
    if (QClipboard *clipboard = QGuiApplication::clipboard())
        clipboard->setText(recommendText());

    if (m_copyBtn)
        m_copyBtn->setText(tr("已复制，去粘贴吧"));
    if (m_note) {
        m_note->setText(tr("推荐文案已复制到剪贴板，发给朋友或群聊就行"));
        m_note->setProperty("state", QStringLiteral("ok"));
        m_note->style()->unpolish(m_note);
        m_note->style()->polish(m_note);
    }
    if (m_resetTimer)
        m_resetTimer->start(3200);
}

void PromoSharePage::resetFeedback()
{
    if (m_resetTimer)
        m_resetTimer->stop();
    if (m_copyBtn)
        m_copyBtn->setText(tr("复制推荐文案"));
    if (m_note) {
        m_note->setText(tr("官网：%1 · 感谢你愿意帮方块盒子被更多人看见")
                            .arg(QUrl(QString::fromLatin1(kWebsiteUrl)).host()));
        m_note->setProperty("state", QString());
        m_note->style()->unpolish(m_note);
        m_note->style()->polish(m_note);
    }
}

void PromoSharePage::updateCardLayout()
{
    if (!m_cardGrid || m_cards.isEmpty())
        return;

    // 两列排成 2×2；窄屏单列，避免卡片里的说明和按钮被横向挤爆
    const int columns = (width() > 0 && width() < 900) ? 1 : 2;
    if (columns == m_columns)
        return;
    m_columns = columns;

    while (QLayoutItem *item = m_cardGrid->takeAt(0))
        delete item;
    for (int i = 0; i < 4; ++i) {
        m_cardGrid->setColumnStretch(i, 0);
        m_cardGrid->setRowStretch(i, 0);
    }
    for (int i = 0; i < m_cards.size(); ++i) {
        if (columns == 1)
            m_cardGrid->addWidget(m_cards.at(i), i, 0);
        else
            m_cardGrid->addWidget(m_cards.at(i), i / columns, i % columns);
    }
    for (int i = 0; i < columns; ++i)
        m_cardGrid->setColumnStretch(i, 1);
    if (m_sectionHint)
        m_sectionHint->setVisible(columns > 1);
}

void PromoSharePage::applyTheme()
{
    if (m_hero)
        m_hero->update();
    const QColor iconColor = ThemeManager::instance()->accentTextColor();
    for (int i = 0; i < m_iconLabels.size() && i < m_iconPaths.size(); ++i) {
        QLabel *label = m_iconLabels.at(i);
        if (!label)
            continue;
        label->setPixmap(IconHelper::loadColoredIcon(m_iconPaths.at(i), iconColor, 20)
                             .pixmap(20, 20));
    }
}

void PromoSharePage::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    updateCardLayout();
}

void PromoSharePage::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    resetFeedback();
}
