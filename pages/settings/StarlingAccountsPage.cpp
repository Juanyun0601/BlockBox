/**
 * @file   StarlingAccountsPage.cpp
 * @brief  安卓端内置 Rust 版（Starling/Sunrise）账户管理页实现
 * @author BlockBox Team
 * @date   2026-12-26
 */
#include "StarlingAccountsPage.h"

#include <QDialog>
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPushButton>
#include <QRadialGradient>
#include <QShowEvent>
#include <QUrl>
#include <QVBoxLayout>
#include <functional>

#include "components/AppMessageBox.h"
#include "components/NotificationManager.h"
#include "layouts/MasonryLayout.h"
#include "pages/settings/StarlingElyLoginDialog.h"
#include "pages/settings/StarlingMicrosoftLoginDialog.h"
#include "utils/SkinDownloader.h"
#include "utils/ThemeManager.h"
#include "utils/ForumAccountService.h"
#include "utils/horizon/HorizonAndroidApp.h"

namespace {

constexpr int kCardWidth = 214;
constexpr int kCoverHeight = 190;

QString providerLabel(const HorizonAndroidApp::AccountInfo &account)
{
    if (account.offline)
        return QObject::tr("离线");
    if (account.provider == QStringLiteral("ely"))
        return QObject::tr("Ely.by");
    return QObject::tr("微软正版");
}

bool isAllowedSkinHost(const QString &host)
{
    return host == QStringLiteral("textures.minecraft.net")
           || host == QStringLiteral("ely.by")
           || host == QStringLiteral("skinsystem.ely.by");
}

/** 把一张皮肤纹理拼成 16×32 的正面角色图（像素风）。 */
QImage composeFrontModel(const QImage &skin)
{
    if (skin.isNull() || skin.width() < 64)
        return QImage();

    const bool modern = skin.height() >= 64;
    QImage model(16, 32, QImage::Format_ARGB32_Premultiplied);
    model.fill(Qt::transparent);

    QPainter painter(&model);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, false);

    auto blit = [&](int sx, int sy, int sw, int sh, int dx, int dy, bool mirror = false) {
        QImage part = skin.copy(sx, sy, sw, sh);
        if (part.isNull())
            return;
        if (mirror)
            part = part.flipped(Qt::Horizontal);
        painter.drawImage(QRect(dx, dy, sw, sh), part);
    };

    blit(8, 8, 8, 8, 4, 0);
    if (modern)
        blit(40, 8, 8, 8, 4, 0);

    blit(20, 20, 8, 12, 4, 8);
    if (modern)
        blit(20, 36, 8, 12, 4, 8);

    blit(44, 20, 4, 12, 0, 8);
    if (modern) {
        blit(44, 36, 4, 12, 0, 8);
        blit(36, 52, 4, 12, 12, 8);
        blit(52, 52, 4, 12, 12, 8);
    } else {
        blit(44, 20, 4, 12, 12, 8, true);
    }

    blit(4, 20, 4, 12, 4, 20);
    if (modern) {
        blit(4, 36, 4, 12, 4, 20);
        blit(20, 52, 4, 12, 8, 20);
        blit(4, 52, 4, 12, 8, 20);
    } else {
        blit(4, 20, 4, 12, 8, 20, true);
    }

    return model;
}

QPixmap makeLetterAvatar(const QString &name, int size)
{
    QColor background(ThemeManager::instance()->currentThemeColor());
    if (!background.isValid())
        background = QColor(QStringLiteral("#2e7d32"));
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(Qt::NoPen);
    painter.setBrush(background);
    painter.drawRoundedRect(QRectF(0, 0, size, size), size * 0.22, size * 0.22);
    const QString trimmed = name.trimmed();
    const QString letter = trimmed.isEmpty() ? QStringLiteral("方") : trimmed.left(1).toUpper();
    QFont font;
    font.setPixelSize(qMax(12, size / 2));
    font.setBold(true);
    painter.setFont(font);
    painter.setPen(background.lightness() > 160 ? QColor(QStringLiteral("#10240f"))
                                                : QColor(Qt::white));
    painter.drawText(pixmap.rect(), Qt::AlignCenter, letter);
    painter.end();
    return pixmap;
}

class AccountCard : public QFrame
{
public:
    explicit AccountCard(QWidget *parent = nullptr)
        : QFrame(parent)
    {
    }

    std::function<void()> onClick;

protected:
    void mouseReleaseEvent(QMouseEvent *event) override
    {
        if (onClick && event->button() == Qt::LeftButton
            && rect().contains(event->pos())) {
            onClick();
        }
        QFrame::mouseReleaseEvent(event);
    }
};

} // namespace

StarlingAccountsPage::StarlingAccountsPage(QWidget *parent, bool embedded)
    : QWidget(parent), m_embedded(embedded)
{
    QVBoxLayout *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(12);

    if (!m_embedded) {
    // 方块盒子账户（论坛账号）是另一套身份，单独放在页面顶部；详细功能在账户管理页里。
    QFrame *blockBoxCard = new QFrame(this);
    blockBoxCard->setObjectName(QStringLiteral("starlingBlockBoxCard"));
    blockBoxCard->setAttribute(Qt::WA_StyledBackground, true);
    QHBoxLayout *blockBoxLayout = new QHBoxLayout(blockBoxCard);
    blockBoxLayout->setContentsMargins(16, 12, 16, 12);
    blockBoxLayout->setSpacing(12);

    m_blockBoxAvatar = new QLabel(blockBoxCard);
    m_blockBoxAvatar->setFixedSize(48, 48);
    m_blockBoxAvatar->setAlignment(Qt::AlignCenter);
    blockBoxLayout->addWidget(m_blockBoxAvatar);

    QVBoxLayout *blockBoxTextLayout = new QVBoxLayout();
    blockBoxTextLayout->setContentsMargins(0, 0, 0, 0);
    blockBoxTextLayout->setSpacing(2);
    QLabel *blockBoxTitle = new QLabel(tr("方块盒子账户"), blockBoxCard);
    blockBoxTitle->setObjectName(QStringLiteral("starlingSectionTitle"));
    blockBoxTextLayout->addWidget(blockBoxTitle);
    m_blockBoxStatus = new QLabel(blockBoxCard);
    m_blockBoxStatus->setObjectName(QStringLiteral("starlingNote"));
    m_blockBoxStatus->setWordWrap(true);
    blockBoxTextLayout->addWidget(m_blockBoxStatus);
    blockBoxLayout->addLayout(blockBoxTextLayout, 1);

    m_blockBoxButton = new QPushButton(blockBoxCard);
    m_blockBoxButton->setObjectName(QStringLiteral("browseBtn"));
    m_blockBoxButton->setCursor(Qt::PointingHandCursor);
    connect(m_blockBoxButton, &QPushButton::clicked, this, [this]() {
        ForumAccountService *service = ForumAccountService::instance();
        emit blockBoxAccountRequested(!(service && service->isLoggedIn()));
    });
    blockBoxLayout->addWidget(m_blockBoxButton);
    outer->addWidget(blockBoxCard);

    ForumAccountService *forumService = ForumAccountService::instance();
    if (forumService) {
        connect(forumService, &ForumAccountService::userChanged, this,
                [this](const ForumUser &) { refreshBlockBoxAccount(); });
        if (forumService->hasSession() && !forumService->isLoggedIn())
            forumService->refreshProfile();
    }
    refreshBlockBoxAccount();
    }

    if (!m_embedded) {
    // 与电脑端账户管理页一样：顶部是页签（角色当前选中）和账户统计。
    QHBoxLayout *tabsRow = new QHBoxLayout();
    tabsRow->setContentsMargins(0, 0, 0, 0);
    tabsRow->setSpacing(10);
    QWidget *tabsTrack = new QWidget(this);
    tabsTrack->setObjectName(QStringLiteral("starlingTabsTrack"));
    QHBoxLayout *tabsLayout = new QHBoxLayout(tabsTrack);
    tabsLayout->setContentsMargins(4, 4, 4, 4);
    tabsLayout->setSpacing(4);
    const QStringList tabLabels = {tr("角色"), tr("内容"), tr("消息"),
                                   tr("钱包"), tr("游玩"), tr("账号设置")};
    for (int i = 0; i < tabLabels.size(); ++i) {
        QPushButton *tab = new QPushButton(tabLabels.at(i), tabsTrack);
        tab->setObjectName(QStringLiteral("starlingTab"));
        if (i == 0) {
            tab->setCheckable(true);
            tab->setChecked(true);
        }
        tab->setFixedHeight(32);
        tab->setCursor(Qt::PointingHandCursor);
        if (i > 0) {
            connect(tab, &QPushButton::clicked, this,
                    [this, i]() { emit blockBoxAccountSectionRequested(i); });
        }
        tabsLayout->addWidget(tab);
    }
    tabsRow->addWidget(tabsTrack);
    m_currentLabel = new QLabel(this);
    m_currentLabel->setObjectName(QStringLiteral("starlingTabHint"));
    m_currentLabel->setWordWrap(true);
    tabsRow->addWidget(m_currentLabel, 1);
    outer->addLayout(tabsRow);
    }

    // 角色页标题行：提示 + 制作皮肤 / 添加角色。
    QHBoxLayout *header = new QHBoxLayout();
    header->setContentsMargins(0, 0, 0, 0);
    header->setSpacing(8);
    QLabel *hint = new QLabel(tr("点卡片切换当前账户"), this);
    hint->setObjectName(QStringLiteral("starlingNote"));
    hint->setWordWrap(true);
    header->addWidget(hint, 1);

    auto makeTextButton = [this](const QString &text) {
        QPushButton *button = new QPushButton(text, this);
        button->setObjectName(QStringLiteral("starlingTextButton"));
        button->setCursor(Qt::PointingHandCursor);
        button->setMinimumHeight(34);
        return button;
    };

    QPushButton *skinBtn = makeTextButton(tr("制作皮肤"));
    connect(skinBtn, &QPushButton::clicked, this, [this]() { emit skinsRequested(); });
    header->addWidget(skinBtn);

    QPushButton *addBtn = makeTextButton(tr("添加角色"));
    connect(addBtn, &QPushButton::clicked, this, [this]() {
        if (m_embedded)
            emit addRoleRequested();
        else
            toggleAddPanel();
    });
    header->addWidget(addBtn);
    outer->addLayout(header);

    // 角色卡片：瀑布流，与电脑端账户管理页的「角色」页一致。
    m_cardsContainer = new QWidget(this);
    m_cardsLayout = new MasonryLayout(m_cardsContainer, 0, 12, 12);
    outer->addWidget(m_cardsContainer);

    // 「添加角色」面板：点上面的按钮展开，统一放离线、微软正版和 Ely.by 入口。
    m_addPanel = new QFrame(this);
    m_addPanel->setObjectName(QStringLiteral("starlingAddPanel"));
    m_addPanel->setAttribute(Qt::WA_StyledBackground, true);
    QVBoxLayout *addLayout = new QVBoxLayout(m_addPanel);
    addLayout->setContentsMargins(18, 16, 18, 18);
    addLayout->setSpacing(8);

    QLabel *addTitle = new QLabel(tr("添加角色"), m_addPanel);
    addTitle->setObjectName(QStringLiteral("starlingSectionTitle"));
    addLayout->addWidget(addTitle);

    QLabel *offlineTitle = new QLabel(tr("离线角色"), m_addPanel);
    offlineTitle->setObjectName(QStringLiteral("starlingCardTitle"));
    addLayout->addWidget(offlineTitle);
    QLabel *offlineHint = new QLabel(
        tr("离线角色只能用于单人游戏和离线模式服务器；名字是 1-16 位字母、数字或下划线。"),
        m_addPanel);
    offlineHint->setObjectName(QStringLiteral("starlingNote"));
    offlineHint->setWordWrap(true);
    addLayout->addWidget(offlineHint);

    QHBoxLayout *offlineRow = new QHBoxLayout();
    offlineRow->setContentsMargins(0, 0, 0, 0);
    offlineRow->setSpacing(8);
    m_nameEdit = new QLineEdit(m_addPanel);
    m_nameEdit->setObjectName(QStringLiteral("instanceNameEdit"));
    m_nameEdit->setPlaceholderText(tr("例如 Player_123"));
    m_nameEdit->setMaxLength(16);
    offlineRow->addWidget(m_nameEdit, 1);
    QPushButton *offlineAddBtn = new QPushButton(tr("添加并设为当前"), m_addPanel);
    offlineAddBtn->setObjectName(QStringLiteral("primaryButton"));
    connect(offlineAddBtn, &QPushButton::clicked, this,
            &StarlingAccountsPage::addOfflineAccount);
    connect(m_nameEdit, &QLineEdit::returnPressed, this,
            &StarlingAccountsPage::addOfflineAccount);
    offlineRow->addWidget(offlineAddBtn);
    addLayout->addLayout(offlineRow);

    QLabel *loginTitle = new QLabel(tr("正版账号"), m_addPanel);
    loginTitle->setObjectName(QStringLiteral("starlingCardTitle"));
    addLayout->addWidget(loginTitle);
    QLabel *loginHint = new QLabel(
        tr("微软正版和 Ely.by 账号都由内置引擎保存；登录后会像离线角色一样出现在角色卡片里。"),
        m_addPanel);
    loginHint->setObjectName(QStringLiteral("starlingNote"));
    loginHint->setWordWrap(true);
    addLayout->addWidget(loginHint);

    QHBoxLayout *loginRow = new QHBoxLayout();
    loginRow->setContentsMargins(0, 0, 0, 0);
    loginRow->setSpacing(8);
    QPushButton *msLoginBtn = new QPushButton(tr("登录微软正版"), m_addPanel);
    msLoginBtn->setObjectName(QStringLiteral("primaryButton"));
    connect(msLoginBtn, &QPushButton::clicked, this, [this]() {
        StarlingMicrosoftLoginDialog dialog(this);
        if (dialog.exec() == QDialog::Accepted) {
            if (m_addPanel)
                m_addPanel->hide();
            NotificationManager::showSuccess(this, tr("微软正版账号登录成功。"));
            emit accountsChanged();
            refresh();
        }
    });
    loginRow->addWidget(msLoginBtn);
    QPushButton *elyLoginBtn = new QPushButton(tr("登录 Ely.by"), m_addPanel);
    elyLoginBtn->setObjectName(QStringLiteral("primaryButton"));
    connect(elyLoginBtn, &QPushButton::clicked, this, [this]() {
        StarlingElyLoginDialog dialog(this);
        if (dialog.exec() == QDialog::Accepted) {
            if (m_addPanel)
                m_addPanel->hide();
            NotificationManager::showSuccess(this, tr("Ely.by 账号登录成功。"));
            emit accountsChanged();
            refresh();
        }
    });
    loginRow->addWidget(elyLoginBtn);
    loginRow->addStretch();
    addLayout->addLayout(loginRow);

    m_addPanel->hide();
    outer->addWidget(m_addPanel);

    m_network = new QNetworkAccessManager(this);
    applyTheme();
    refresh();
}

void StarlingAccountsPage::refresh()
{
    rebuildList();
}

void StarlingAccountsPage::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    applyTheme();
    refreshBlockBoxAccount();
    refresh();
    ForumAccountService *service = ForumAccountService::instance();
    if (service && service->hasSession() && !service->isLoggedIn())
        service->refreshProfile();
}

void StarlingAccountsPage::refreshBlockBoxAccount()
{
    if (!m_blockBoxStatus)
        return;
    ForumAccountService *service = ForumAccountService::instance();
    const bool loggedIn = service && service->isLoggedIn();
    QString label;
    QString status;
    if (loggedIn) {
        const ForumUser user = service->user();
        label = user.displayName.trimmed();
        if (label.isEmpty())
            label = user.username.trimmed();
        if (label.isEmpty())
            label = QStringLiteral("方");
        status = tr("已登录：%1 · 用于方块盒子论坛、收藏、好友和联机").arg(label);
    } else if (service && service->hasSession()) {
        label = QStringLiteral("方");
        status = tr("正在读取方块盒子账户…");
    } else {
        label = QStringLiteral("方");
        status = tr("未登录 · 方块盒子账户用于论坛、收藏、好友和联机，和游戏角色相互独立。");
    }
    m_blockBoxStatus->setText(status);
    if (m_blockBoxAvatar)
        m_blockBoxAvatar->setPixmap(makeLetterAvatar(label, 48));
    if (m_blockBoxButton)
        m_blockBoxButton->setText(loggedIn ? tr("管理方块盒子账户")
                                           : tr("登录 / 注册方块盒子账户"));
}

void StarlingAccountsPage::applyTheme()
{
    const QColor brand = []() {
        const QColor color(ThemeManager::instance()->currentThemeColor());
        return color.isValid() ? color : QColor(QStringLiteral("#16A34A"));
    }();
    const bool dark = ThemeManager::instance()->currentTheme() == ThemeManager::DarkTheme;
    const QColor brandInk = dark ? brand.lighter(150) : brand;
    const QColor brandSoft = dark ? brand.darker(220) : brand.lighter(210);
    const QColor card = palette().color(QPalette::Base);
    const QColor ink = palette().color(QPalette::WindowText);
    const QColor line = palette().color(QPalette::Midlight);
    const QColor muted = palette().color(QPalette::PlaceholderText);

    const QString style = QStringLiteral(
        "QWidget#starlingTabsTrack { background: %6; border-radius: 15px; }\n"
        "QPushButton#starlingTab { background: transparent; color: %2; border: 1px solid transparent;"
        " border-radius: 12px; padding: 0 14px; font-size: 13px; font-weight: 700; }\n"
        "QPushButton#starlingTab:hover { color: %3; }\n"
        "QPushButton#starlingTab:checked { background: %4; color: %1; border-color: %5; }\n"
        "QLabel#starlingTabHint, QLabel#starlingNote { color: %2; }\n"
        "QLabel#starlingSectionTitle { color: %3; font-size: 15px; font-weight: 800; }\n"
        "QLabel#starlingCardTitle { color: %3; font-size: 13px; font-weight: 700; }\n"
        "QLabel#starlingAccountName { color: %3; font-size: 14px; font-weight: 800; }\n"
        "QLabel#starlingAccountTypeChip { background: %6; color: %1; border-radius: 10px;"
        " padding: 1px 8px; font-size: 11.5px; font-weight: 700; }\n"
        "QLabel#starlingAccountCurrentChip { background: %6; color: %1; border-radius: 11px;"
        " padding: 2px 10px; font-size: 12px; font-weight: 700; }\n"
        "QLabel#starlingAccountIdle { color: %2; font-size: 12.5px; }\n"
        "QFrame#starlingAccountCard { background: %4; border: 1px solid %5; border-radius: 14px; }\n"
        "QFrame#starlingAccountCard[inUse=\"true\"] { border: 2px solid %1; }\n"
        "QFrame#starlingCharEmpty { background: %4; border: 1px dashed %5; border-radius: 14px; }\n"
        "QFrame#starlingBlockBoxCard { background: %4; border: 1px solid %5; border-radius: 14px; }\n"
        "QFrame#starlingAddPanel { background: %4; border: 1px solid %5; border-radius: 14px; }\n"
        "QPushButton#starlingTextButton { background: transparent; border: none; color: %1;"
        " font-weight: 700; padding: 4px 8px; }\n"
        "QPushButton#starlingTextButton:hover { background: %6; border-radius: 6px; }\n"
        "QPushButton#starlingDeleteButton { background: transparent; border: none; color: #DC2626;"
        " font-weight: 600; padding: 0; text-align: left; }\n");
    setStyleSheet(style.arg(brandInk.name(), muted.name(), ink.name(), card.name(), line.name(),
                           brandSoft.name()));
}

void StarlingAccountsPage::toggleAddPanel()
{
    if (!m_addPanel)
        return;
    const bool show = !m_addPanel->isVisible();
    m_addPanel->setVisible(show);
    if (show && m_nameEdit)
        m_nameEdit->setFocus();
}

QPixmap StarlingAccountsPage::renderCover(const QImage &skin, int width, int height) const
{
    if (width <= 0 || height <= 0)
        return QPixmap();

    QColor brand(ThemeManager::instance()->currentThemeColor());
    if (!brand.isValid())
        brand = QColor(QStringLiteral("#16A34A"));
    const bool dark = ThemeManager::instance()->currentTheme() == ThemeManager::DarkTheme;

    QPixmap cover(width, height);
    cover.fill(Qt::transparent);
    QPainter painter(&cover);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const qreal radius = 14.0;
    QPainterPath clip;
    clip.moveTo(0, height);
    clip.lineTo(0, radius);
    clip.quadTo(0, 0, radius, 0);
    clip.lineTo(width - radius, 0);
    clip.quadTo(width, 0, width, radius);
    clip.lineTo(width, height);
    clip.closeSubpath();
    painter.setClipPath(clip);

    QLinearGradient bg(0, 0, width * 0.35, height);
    bg.setColorAt(0.0, brand.lighter(dark ? 118 : 174));
    bg.setColorAt(1.0, brand.darker(dark ? 158 : 110));
    painter.fillRect(QRectF(0, 0, width, height), bg);

    QRadialGradient glow(QPointF(width * 0.5, height * 0.26), width * 0.9);
    glow.setColorAt(0.0, QColor(255, 255, 255, dark ? 26 : 78));
    glow.setColorAt(1.0, QColor(255, 255, 255, 0));
    painter.fillRect(QRectF(0, 0, width, height), glow);

    const QImage model = composeFrontModel(skin);
    if (!model.isNull()) {
        const int maxWidth = qMax(16, int(width * 0.60));
        const int maxHeight = qMax(32, int(height * 0.82));
        const int scale = qMax(1, qMin(maxWidth / 16, maxHeight / 32));
        const QSize target(16 * scale, 32 * scale);
        painter.setRenderHint(QPainter::SmoothPixmapTransform, false);
        painter.drawPixmap(QRect((width - target.width()) / 2,
                                 (height - target.height()) / 2,
                                 target.width(), target.height()),
                           QPixmap::fromImage(model));
    }

    QLinearGradient shade(0, height * 0.70, 0, height);
    shade.setColorAt(0.0, QColor(0, 0, 0, 0));
    shade.setColorAt(1.0, QColor(0, 0, 0, dark ? 88 : 46));
    painter.fillRect(QRectF(0, height * 0.70, width, height * 0.30), shade);
    painter.end();
    return cover;
}

void StarlingAccountsPage::startRemoteSkin(const QString &key, const QString &url)
{
    if (key.isEmpty() || url.isEmpty() || m_pendingSkins.contains(key) || m_skinCache.contains(key))
        return;
    const QUrl parsed(url);
    if (!parsed.isValid() || parsed.scheme() != QStringLiteral("https")
        || !isAllowedSkinHost(parsed.host())) {
        return;
    }
    m_pendingSkins.insert(key);
    QNetworkRequest request{parsed};
    request.setTransferTimeout(10000);
    request.setRawHeader("User-Agent", "BlockBoxLauncher");
    QNetworkReply *reply = m_network->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, key, reply]() {
        reply->deleteLater();
        m_pendingSkins.remove(key);
        if (reply->error() != QNetworkReply::NoError)
            return;
        QImage image;
        if (!image.loadFromData(reply->readAll()))
            return;
        if (image.width() < 64 || (image.height() != 64 && image.height() != 32))
            return;
        m_skinCache.insert(key, image);
        updateCover(key, image);
    });
}

void StarlingAccountsPage::updateCover(const QString &key, const QImage &skin)
{
    QLabel *cover = m_coverLabels.value(key);
    if (!cover)
        return;
    cover->setPixmap(renderCover(skin, kCardWidth, kCoverHeight));
}

void StarlingAccountsPage::rebuildList()
{
    if (!m_cardsLayout)
        return;
    while (QLayoutItem *item = m_cardsLayout->takeAt(0)) {
        if (QWidget *widget = item->widget())
            widget->deleteLater();
        delete item;
    }
    m_coverLabels.clear();

    const QVector<HorizonAndroidApp::AccountInfo> accounts =
        HorizonAndroidApp::starlingAccounts();
    QString current;
    for (const HorizonAndroidApp::AccountInfo &account : accounts) {
        if (account.selected) {
            current = account.name;
            break;
        }
    }
    if (m_currentLabel) {
        if (accounts.isEmpty())
            m_currentLabel->setText(tr("还没有游戏账户"));
        else if (current.isEmpty())
            m_currentLabel->setText(tr("共 %1 个游戏账户 · 还没有选中角色").arg(accounts.size()));
        else
            m_currentLabel->setText(
                tr("共 %1 个游戏账户 · Rust 版用「%2」启动").arg(accounts.size()).arg(current));
    }

    if (accounts.isEmpty()) {
        QFrame *empty = new QFrame(m_cardsContainer);
        empty->setObjectName(QStringLiteral("starlingCharEmpty"));
        empty->setAttribute(Qt::WA_StyledBackground, true);
        empty->setMinimumWidth(360);
        QVBoxLayout *emptyLayout = new QVBoxLayout(empty);
        emptyLayout->setContentsMargins(26, 24, 26, 24);
        emptyLayout->setSpacing(8);

        QLabel *title = new QLabel(tr("还没有游戏账户"), empty);
        title->setObjectName(QStringLiteral("starlingSectionTitle"));
        emptyLayout->addWidget(title);

        QLabel *hint = new QLabel(
            tr("离线、微软正版和 Ely.by 账户都可以加进来；加好之后这里就能像卡片一样切换。"),
            empty);
        hint->setObjectName(QStringLiteral("starlingNote"));
        hint->setWordWrap(true);
        emptyLayout->addWidget(hint);

        QPushButton *addButton = new QPushButton(tr("添加角色"), empty);
        addButton->setObjectName(QStringLiteral("starlingTextButton"));
        addButton->setCursor(Qt::PointingHandCursor);
        connect(addButton, &QPushButton::clicked, this, [this]() {
            if (m_embedded)
                emit addRoleRequested();
            else
                toggleAddPanel();
        });
        emptyLayout->addWidget(addButton, 0, Qt::AlignLeft);

        m_cardsLayout->addWidget(empty);
        return;
    }

    for (const HorizonAndroidApp::AccountInfo &account : accounts) {
        const QString localKey = account.offline
                                     ? QStringLiteral("offline:") + account.name.toLower()
                                     : account.key;
        QImage skin;
        const QString localPath = HorizonAndroidApp::localSkinImagePathForAccount(localKey);
        if (!localPath.isEmpty()) {
            const QImage localImage(localPath);
            if (!localImage.isNull())
                skin = localImage;
        }
        if (skin.isNull() && m_skinCache.contains(account.key))
            skin = m_skinCache.value(account.key);
        if (skin.isNull() && !account.skinUrl.isEmpty())
            startRemoteSkin(account.key, account.skinUrl);
        if (skin.isNull())
            skin = SkinDownloader::getDefaultSkinForUser(account.name);

        AccountCard *card = new AccountCard(m_cardsContainer);
        card->setObjectName(QStringLiteral("starlingAccountCard"));
        card->setAttribute(Qt::WA_StyledBackground, true);
        card->setFixedWidth(kCardWidth);
        card->setProperty("inUse", account.selected);
        card->setCursor(Qt::PointingHandCursor);
        card->setToolTip(tr("单击切换为该账户"));

        QVBoxLayout *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(0, 0, 0, 0);
        cardLayout->setSpacing(0);

        QLabel *cover = new QLabel(card);
        cover->setFixedSize(kCardWidth, kCoverHeight);
        cover->setPixmap(renderCover(skin, kCardWidth, kCoverHeight));
        cardLayout->addWidget(cover);
        m_coverLabels.insert(account.key, cover);

        QWidget *body = new QWidget(card);
        QVBoxLayout *bodyLayout = new QVBoxLayout(body);
        bodyLayout->setContentsMargins(12, 10, 12, 12);
        bodyLayout->setSpacing(6);

        QLabel *nameLabel = new QLabel(account.name, body);
        nameLabel->setObjectName(QStringLiteral("starlingAccountName"));
        bodyLayout->addWidget(nameLabel);

        QHBoxLayout *metaRow = new QHBoxLayout();
        metaRow->setContentsMargins(0, 0, 0, 0);
        metaRow->setSpacing(6);
        QLabel *typeChip = new QLabel(providerLabel(account), body);
        typeChip->setObjectName(QStringLiteral("starlingAccountTypeChip"));
        metaRow->addWidget(typeChip);
        metaRow->addStretch();
        if (account.selected) {
            QLabel *state = new QLabel(tr("使用中"), body);
            state->setObjectName(QStringLiteral("starlingAccountCurrentChip"));
            metaRow->addWidget(state);
        } else {
            QLabel *state = new QLabel(tr("点击切换"), body);
            state->setObjectName(QStringLiteral("starlingAccountIdle"));
            metaRow->addWidget(state);
        }
        bodyLayout->addLayout(metaRow);

        if (account.offline) {
            QPushButton *deleteBtn = new QPushButton(tr("删除"), body);
            deleteBtn->setObjectName(QStringLiteral("starlingDeleteButton"));
            deleteBtn->setCursor(Qt::PointingHandCursor);
            const QString name = account.name;
            connect(deleteBtn, &QPushButton::clicked, this,
                    [this, name]() { removeOfflineAccount(name); });
            bodyLayout->addWidget(deleteBtn, 0, Qt::AlignLeft);
        }

        cardLayout->addWidget(body);
        const QString key = account.key;
        const bool selected = account.selected;
        card->onClick = [this, key, selected]() {
            if (!selected)
                selectAccount(key);
        };
        m_cardsLayout->addWidget(card);
    }
}

void StarlingAccountsPage::selectAccount(const QString &key)
{
    QString error;
    if (!HorizonAndroidApp::selectStarlingAccount(key, &error)) {
        NotificationManager::showError(this, error);
        return;
    }
    NotificationManager::showSuccess(this, tr("已切换 Rust 版当前角色。"));
    emit accountsChanged();
    refresh();
}

void StarlingAccountsPage::addOfflineAccount()
{
    if (!m_nameEdit)
        return;
    QString error;
    if (!HorizonAndroidApp::addStarlingOfflineAccount(m_nameEdit->text(), &error)) {
        NotificationManager::showError(this, error);
        return;
    }
    NotificationManager::showSuccess(
        this, tr("已添加离线角色 %1，并设为当前角色。").arg(m_nameEdit->text().trimmed()));
    m_nameEdit->clear();
    if (m_addPanel)
        m_addPanel->hide();
    emit accountsChanged();
    refresh();
}

void StarlingAccountsPage::removeOfflineAccount(const QString &name)
{
    const AppMessageBox::StandardButton answer = AppMessageBox::question(
        this, tr("删除离线角色"),
        tr("确定删除离线角色「%1」吗？角色数据会从账号列表里移除。").arg(name),
        AppMessageBox::Yes | AppMessageBox::No, AppMessageBox::No);
    if (answer != AppMessageBox::Yes)
        return;
    QString error;
    if (!HorizonAndroidApp::removeStarlingOfflineAccount(name, &error)) {
        NotificationManager::showError(this, error);
        return;
    }
    NotificationManager::showSuccess(this, tr("已删除离线角色 %1。").arg(name));
    emit accountsChanged();
    refresh();
}
