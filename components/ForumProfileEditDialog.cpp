/**
 * @file   ForumProfileEditDialog.cpp
 * @brief  编辑资料弹窗实现（账户管理页「编辑资料」按钮的居中卡片）
 * @author BlockBox Team
 * @date   2026-11-28
 */

#include "ForumProfileEditDialog.h"

#include <QFileDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>

#include "utils/ForumAccountService.h"
#include "utils/ThemeManager.h"

namespace
{

constexpr int kAvatarSize = 56;
constexpr int kBioLimit = 300;

/** 圆形裁切头像（与账户管理页同款） */
QPixmap roundPixmap(const QPixmap &source, int size)
{
    if (source.isNull() || size <= 0)
        return QPixmap();

    QPixmap canvas(size, size);
    canvas.fill(Qt::transparent);

    QPainter painter(&canvas);
    painter.setRenderHint(QPainter::Antialiasing, true);
    QPainterPath clip;
    clip.addEllipse(QRectF(0, 0, size, size));
    painter.setClipPath(clip);

    const QPixmap scaled =
        source.scaled(size, size, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    painter.drawPixmap((size - scaled.width()) / 2, (size - scaled.height()) / 2, scaled);
    return canvas;
}

/** 首字母头像（没有站内头像时的占位：品牌色圆底 + 首字） */
QPixmap letterAvatar(const QString &name, int size, const QColor &background)
{
    QPixmap canvas(size, size);
    canvas.fill(Qt::transparent);

    QPainter painter(&canvas);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(Qt::NoPen);
    painter.setBrush(background);
    painter.drawEllipse(QRectF(0.5, 0.5, size - 1.0, size - 1.0));

    QFont font = painter.font();
    font.setBold(true);
    font.setPixelSize(size / 2);
    painter.setFont(font);
    painter.setPen(Qt::white);

    const QString trimmed = name.trimmed();
    const QString letter = trimmed.isEmpty()
                               ? QStringLiteral("?")
                               : QString(trimmed.at(0).toUpper());
    painter.drawText(QRectF(0, 0, size, size), Qt::AlignCenter, letter);
    return canvas;
}

} // namespace

ForumProfileEditDialog::ForumProfileEditDialog(ForumAccountService *service, QWidget *parent)
    : AppDialogBase(parent)
    , m_service(service)
    , m_network(new QNetworkAccessManager(this))
{
    buildUi();
    applyStyle();

    // 头像上传 / 删除成功后 userChanged 会带着新账号信息来，直接重画预览
    connect(m_service, &ForumAccountService::userChanged, this, &ForumProfileEditDialog::refreshAvatar);
    connect(m_service, &ForumAccountService::requestSucceeded, this, [this](const QString &) {
        // 只有自己按下的「保存资料」才关弹窗；头像上传等其他操作的成功提示归页面管
        if (m_pendingSave)
        {
            m_pendingSave = false;
            accept();
        }
    });
    connect(m_service, &ForumAccountService::requestFailed, this, [this](const QString &message, int) {
        if (!m_pendingSave)
            return;
        m_pendingSave = false;
        if (m_statusLabel)
        {
            m_statusLabel->setText(message);
            m_statusLabel->show();
        }
    });

    const ForumUser user = m_service->user();
    if (m_displayNameEdit)
        m_displayNameEdit->setText(user.displayName);
    if (m_emailEdit)
        m_emailEdit->setText(user.email);
    if (m_bioEdit)
        m_bioEdit->setPlainText(user.bio);
    refreshAvatar();
}

void ForumProfileEditDialog::showDialog(QWidget *parent, ForumAccountService *service)
{
    if (!service || !service->isLoggedIn())
        return;
    ForumProfileEditDialog dialog(service, parent);
    dialog.exec();
}

void ForumProfileEditDialog::buildUi()
{
    auto *main = new QVBoxLayout(this);
    main->setContentsMargins(18, 18, 18, 18);

    auto *card = new QFrame(this);
    card->setObjectName(QStringLiteral("forumProfileEditCard"));
    card->setFixedWidth(480);
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(20, 18, 20, 18);
    layout->setSpacing(10);

    auto *title = new QLabel(tr("编辑资料"), card);
    title->setObjectName(QStringLiteral("forumProfileEditTitle"));
    layout->addWidget(title);

    // ── 头像行：预览 + 更换 / 删除 ──
    auto *avatarRow = new QHBoxLayout();
    avatarRow->setSpacing(12);
    m_avatarLabel = new QLabel(card);
    m_avatarLabel->setFixedSize(kAvatarSize + 2, kAvatarSize + 2);
    m_avatarLabel->setAlignment(Qt::AlignCenter);
    avatarRow->addWidget(m_avatarLabel, 0, Qt::AlignVCenter);

    auto *avatarButtons = new QVBoxLayout();
    avatarButtons->setSpacing(6);
    m_changeAvatarButton = new QPushButton(tr("更换头像"), card);
    m_changeAvatarButton->setObjectName(QStringLiteral("forumProfileEditGhost"));
    m_changeAvatarButton->setFixedHeight(28);
    m_changeAvatarButton->setCursor(Qt::PointingHandCursor);
    connect(m_changeAvatarButton, &QPushButton::clicked, this, &ForumProfileEditDialog::pickAvatar);
    avatarButtons->addWidget(m_changeAvatarButton);

    m_removeAvatarButton = new QPushButton(tr("删除头像"), card);
    m_removeAvatarButton->setObjectName(QStringLiteral("forumProfileEditDanger"));
    m_removeAvatarButton->setFixedHeight(28);
    m_removeAvatarButton->setCursor(Qt::PointingHandCursor);
    connect(m_removeAvatarButton, &QPushButton::clicked, this, [this]() { m_service->removeAvatar(); });
    avatarButtons->addWidget(m_removeAvatarButton);

    avatarRow->addLayout(avatarButtons, 1);
    layout->addLayout(avatarRow);

    // ── 昵称 ──
    auto *nameLabel = new QLabel(tr("昵称"), card);
    nameLabel->setObjectName(QStringLiteral("forumProfileEditLabel"));
    layout->addWidget(nameLabel);
    m_displayNameEdit = new QLineEdit(card);
    m_displayNameEdit->setObjectName(QStringLiteral("forumProfileEditInput"));
    m_displayNameEdit->setPlaceholderText(tr("别人看到的名字，最多 24 个字"));
    m_displayNameEdit->setMaxLength(24);
    layout->addWidget(m_displayNameEdit);

    // ── 邮箱 ──
    auto *emailLabel = new QLabel(tr("邮箱"), card);
    emailLabel->setObjectName(QStringLiteral("forumProfileEditLabel"));
    layout->addWidget(emailLabel);
    m_emailEdit = new QLineEdit(card);
    m_emailEdit->setObjectName(QStringLiteral("forumProfileEditInput"));
    m_emailEdit->setPlaceholderText(tr("选填，方便找回账号"));
    layout->addWidget(m_emailEdit);

    // ── 个人简介 ──
    auto *bioLabel = new QLabel(tr("个人简介"), card);
    bioLabel->setObjectName(QStringLiteral("forumProfileEditLabel"));
    layout->addWidget(bioLabel);
    m_bioEdit = new QPlainTextEdit(card);
    m_bioEdit->setObjectName(QStringLiteral("forumProfileEditInput"));
    m_bioEdit->setPlaceholderText(tr("介绍一下自己，最多 300 个字，支持 Markdown"));
    m_bioEdit->setFixedHeight(88);
    layout->addWidget(m_bioEdit);

    m_statusLabel = new QLabel(card);
    m_statusLabel->setObjectName(QStringLiteral("forumProfileEditStatus"));
    m_statusLabel->setWordWrap(true);
    m_statusLabel->hide();
    layout->addWidget(m_statusLabel);

    auto *actions = new QHBoxLayout();
    actions->addStretch(1);
    auto *cancel = new QPushButton(tr("取消"), card);
    cancel->setObjectName(QStringLiteral("forumProfileEditGhost"));
    cancel->setCursor(Qt::PointingHandCursor);
    cancel->setFixedHeight(32);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    actions->addWidget(cancel);
    m_saveButton = new QPushButton(tr("保存资料"), card);
    m_saveButton->setObjectName(QStringLiteral("forumProfileEditPrimary"));
    m_saveButton->setCursor(Qt::PointingHandCursor);
    m_saveButton->setFixedHeight(32);
    connect(m_saveButton, &QPushButton::clicked, this, &ForumProfileEditDialog::save);
    actions->addWidget(m_saveButton);
    layout->addLayout(actions);

    main->addWidget(card, 0, Qt::AlignCenter);
}

void ForumProfileEditDialog::applyStyle()
{
    ThemeManager *tm = ThemeManager::instance();
    const bool light = (tm->currentTheme() == ThemeManager::LightTheme);
    const QString cardBg = light ? QStringLiteral("rgba(255,255,255,250)")
                                 : QStringLiteral("rgba(44,44,48,250)");
    const QString border = light ? QStringLiteral("#dcdcdc") : QStringLiteral("#5a5a60");
    const QString titleColor = light ? QStringLiteral("#1a1a1a") : QStringLiteral("#f2f2f2");
    const QString labelColor = light ? QStringLiteral("#333333") : QStringLiteral("#e8e8e8");
    const QString mutedColor = light ? QStringLiteral("#64748B") : QStringLiteral("#9aa3b2");
    const QString fieldBg = light ? QStringLiteral("#f4f4f4") : QStringLiteral("#3b3b40");
    const QString fieldBorder = light ? QStringLiteral("#d4d4d4") : QStringLiteral("#55555a");
    const QString ghostHoverBorder = tm->currentThemeColor();

    setStyleSheet(
        QStringLiteral(
            "QDialog { background-color: transparent; border: none; }"
            "QFrame#forumProfileEditCard { background-color: %1; border: 1px solid %2;"
            " border-radius: 18px; }"
            "QLabel#forumProfileEditTitle { color: %3; font-size: 15px; font-weight: 700;"
            " background: transparent; }"
            "QLabel#forumProfileEditLabel { color: %4; font-size: 12.5px; font-weight: 700;"
            " background: transparent; }"
            "QLabel#forumProfileEditStatus { color: #dc2626; font-size: 12px;"
            " background: transparent; }"
            "QLineEdit#forumProfileEditInput, QPlainTextEdit#forumProfileEditInput"
            " { background: %5; color: %6; border: 1px solid %7; border-radius: 10px;"
            " padding: 6px 8px; font-size: 13px; }"
            "QLineEdit#forumProfileEditInput:focus, QPlainTextEdit#forumProfileEditInput:focus"
            " { border-color: %8; }"
            "QPushButton#forumProfileEditGhost { background: transparent; color: %4;"
            " border: 1px solid %7; border-radius: 14px; padding: 0 14px; font-size: 12.5px;"
            " font-weight: 700; }"
            "QPushButton#forumProfileEditGhost:hover { border-color: %8; color: %8; }"
            "QPushButton#forumProfileEditPrimary { background: %8; color: #ffffff; border: none;"
            " border-radius: 14px; padding: 0 16px; font-size: 12.5px; font-weight: 700; }"
            "QPushButton#forumProfileEditDanger { background: transparent; color: %4;"
            " border: 1px solid %7; border-radius: 14px; padding: 0 14px; font-size: 12.5px;"
            " font-weight: 700; }"
            "QPushButton#forumProfileEditDanger:hover { background: rgba(220,38,38,32);"
            " color: #dc2626; border-color: transparent; }"
        )
            .arg(cardBg, border, titleColor, labelColor, fieldBg, mutedColor, fieldBorder,
                 ghostHoverBorder));
}

void ForumProfileEditDialog::refreshAvatar()
{
    if (!m_avatarLabel)
        return;

    const ForumUser user = m_service->user();
    const QColor brand(ThemeManager::instance()->currentThemeColor());
    if (!m_service->isLoggedIn() || user.avatar.isEmpty())
    {
        // 没有站内头像：画一张首字母头像占位（本来就是圆形，不用再裁）
        m_avatarLabel->setPixmap(letterAvatar(user.displayName, kAvatarSize, brand));
        return;
    }

    // 站内头像按路径现拉一张；拉不到就先落回首字母头像，不打断编辑
    QNetworkRequest request{QUrl(m_service->absoluteUrl(user.avatar))};
    request.setTransferTimeout(12000);
    QNetworkReply *reply = m_network->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError)
            return;
        QPixmap pixmap;
        if (!pixmap.loadFromData(reply->readAll()))
            return;
        m_avatarLabel->setPixmap(roundPixmap(pixmap, kAvatarSize));
    });
}

void ForumProfileEditDialog::pickAvatar()
{
    // 系统文件选择器；压缩和上传都在服务里做，成功后 userChanged 会来刷新预览
    const QString path = QFileDialog::getOpenFileName(
        this, tr("选择头像"), QString(),
        tr("图片 (*.png *.jpg *.jpeg *.webp *.gif);;所有文件 (*.*)"));
    if (path.isEmpty())
        return;
    m_service->uploadAvatar(path);
}

void ForumProfileEditDialog::save()
{
    if (!m_service || !m_service->isLoggedIn())
        return;

    const QString displayName = m_displayNameEdit ? m_displayNameEdit->text().trimmed() : QString();
    const QString email = m_emailEdit ? m_emailEdit->text().trimmed() : QString();
    const QString bio = m_bioEdit ? m_bioEdit->toPlainText().trimmed() : QString();

    if (bio.size() > kBioLimit)
    {
        if (m_statusLabel)
        {
            m_statusLabel->setText(tr("个人简介最多 %1 个字").arg(kBioLimit));
            m_statusLabel->show();
        }
        return;
    }

    if (m_statusLabel)
        m_statusLabel->hide();
    // 保存成败的信号是全局的，先立个标记：成功关弹窗，失败把原因写在卡片里
    m_pendingSave = true;
    m_service->updateProfile(displayName, bio, email);
}
