/**
 * @file   CommunitySkinDetailPage.cpp
 * @brief  皮肤库作品详情页实现：与皮肤站网页版详情页对齐
 *         （3D 舞台 + 工具条 / 作品信息 / 同作者作品 / 评论）
 * @author BlockBox Team
 * @date   2026-11-25
 */

#include "CommunitySkinDetailPage.h"

#include <QApplication>
#include <QBoxLayout>
#include <QButtonGroup>
#include <QClipboard>
#include <QColor>
#include <QDateTime>
#include <QDesktopServices>
#include <QDialog>
#include <QDir>
#include <QFileDialog>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPainterPath>
#include <QPixmap>
#include <QPushButton>
#include <QRadioButton>
#include <QRegion>
#include <QRegularExpression>
#include <QResizeEvent>
#include <QSaveFile>
#include <QScrollArea>
#include <QScrollBar>
#include <QSizePolicy>
#include <QStackedLayout>
#include <QStandardPaths>
#include <QStyle>
#include <QTextEdit>
#include <QUrl>
#include <QUrlQuery>
#include <QVBoxLayout>

#include "components/AppMessageBox.h"
#include "components/NotificationManager.h"
#include "components/Skin3DWidget.h"
#include "layouts/FlowLayout.h"
#include "utils/ForumAccountService.h"
#include "utils/SettingsManager.h"
#include "utils/SkinDownloader.h"
#include "utils/StyleKit.h"
#include "utils/ThemeManager.h"

namespace {

/** 正面视角（与编辑页 / 首页 3D 预览同一套约定：theta=0 是正面） */
constexpr float kFrontAngle = 0.0f;
constexpr float kViewPhi = 0.5f;
constexpr float kViewRadius = 3.3f;

/** 窄屏阈值：小于这个宽度改成上下堆叠（手机 / 小窗口） */
constexpr int kStackBelow = 720;

/** 宽屏时左栏宽度（与网页版详情页 360px 左栏对齐） */
constexpr int kPreviewCardWidth = 360;

/** 3D 舞台高度：网页版是 1:1.08 的竖向舞台 */
constexpr int kStageHeight = 390;

/** 账户是不是离线账户（第三方账户有 serverUrl，离线账户没有） */
bool isOfflineAccount(const AccountInfo &account)
{
    if (account.serverUrl.trimmed().isEmpty())
        return true;
    return account.type.contains(QObject::tr("离线"));
}

/** 主文字色（用于事实胶囊里加粗的数值，跟随主题） */
QString textPrimaryColor()
{
    return StyleKit::resolve(QStringLiteral("@TEXT_PRIMARY@"));
}

/** 页面样式：卡片 + 标题 / 说明 / 胶囊 / 小按钮 / 评论区，颜色全部走主题令牌 */
QString pageStyle()
{
    return StyleKit::resolve(QStringLiteral(
        "QFrame#skinDetailCard {"
        "  background-color: @BG_CARD@;"
        "  border: 1px solid @BORDER@;"
        "  border-radius: 14px;"
        "}"
        // 3D 舞台：圆角由遮罩裁切，1px 内缩露出这层描边色当作舞台边框
        "QWidget#skinDetailStage {"
        "  background-color: @BORDER@;"
        "  border-radius: 18px;"
        "}"
        "QLabel#skinDetailName {"
        "  background: transparent; border: none;"
        "  color: @TEXT_PRIMARY@; font-size: 22px; font-weight: 700;"
        "}"
        "QLabel#skinDetailAuthor {"
        "  background: transparent; border: none;"
        "  color: @TEXT_SECONDARY@; font-size: 13px;"
        "}"
        "QLabel#skinDetailMuted {"
        "  background: transparent; border: none;"
        "  color: @TEXT_TERTIARY@; font-size: 11px;"
        "}"
        "QLabel#skinDetailDesc {"
        "  background: transparent; border: none;"
        "  color: @TEXT_SECONDARY@; font-size: 13px;"
        "}"
        "QLabel#skinDetailSectionTitle {"
        "  background: transparent; border: none;"
        "  color: @TEXT_PRIMARY@; font-size: 16px; font-weight: 700;"
        "}"
        // 事实胶囊：网页版 .fact —— 浅底 + 细描边 + 圆角，值加粗
        "QLabel#skinDetailFact {"
        "  background-color: @BG_MUTED@;"
        "  border: 1px solid @BORDER_LIGHT@; border-radius: 10px;"
        "  color: @TEXT_SECONDARY@; font-size: 12px; padding: 5px 10px;"
        "}"
        // 状态胶囊（我的作品 / 已公开）
        "QLabel#skinDetailChip {"
        "  background-color: @PRIMARY_BG@; color: @TEXT_ACCENT@;"
        "  border: none; border-radius: 9px; padding: 3px 10px;"
        "  font-size: 11px; font-weight: 700;"
        "}"
        "QLabel#skinDetailChip[kind=\"private\"] {"
        "  background-color: @BG_MUTED@; color: @TEXT_TERTIARY@;"
        "  border: 1px solid @BORDER_LIGHT@;"
        "}"
        // 3D 舞台上的角标 / 操作提示（半透明胶囊，盖在模型上）
        "QLabel#skinDetailStageBadge {"
        "  background-color: @BG_CARD_GLASS@; color: @TEXT_SECONDARY@;"
        "  border: 1px solid @BORDER@; border-radius: 10px;"
        "  padding: 3px 9px; font-size: 11px; font-weight: 700;"
        "}"
        "QLabel#skinDetailStageHint {"
        "  background-color: @BG_CARD_GLASS@; color: @TEXT_TERTIARY@;"
        "  border: none; border-radius: 9px;"
        "  padding: 2px 9px; font-size: 11px;"
        "}"
        // 工具条按钮（正面 / 左侧 / 背面 / 右侧 / 自动旋转 / 保存预览图）
        "QPushButton#skinDetailTool {"
        "  background-color: @BG_CARD@; border: 1px solid @BORDER_LIGHT@;"
        "  border-radius: 9px; color: @TEXT_SECONDARY@;"
        "  font-size: 12px; font-weight: 600; padding: 5px 11px;"
        "}"
        "QPushButton#skinDetailTool:hover {"
        "  color: @PRIMARY@; border-color: @PRIMARY@;"
        "}"
        "QPushButton#skinDetailTool:checked {"
        "  color: @TEXT_ACCENT@; background-color: @PRIMARY_BG@;"
        "  border-color: @PRIMARY@;"
        "}"
        "QPushButton#skinDetailSmall {"
        "  background: transparent; border: 1px solid @BORDER_LIGHT@;"
        "  border-radius: 8px; color: @TEXT_SECONDARY@;"
        "  font-size: 11px; padding: 4px 10px;"
        "}"
        "QPushButton#skinDetailSmall:hover {"
        "  color: @TEXT_PRIMARY@; border-color: @PRIMARY@; background: @BG_HOVER@;"
        "}"
        // 同作者作品卡片
        "QPushButton#skinRelatedCard {"
        "  background-color: @BG_MUTED@; border: 1px solid @BORDER_LIGHT@;"
        "  border-radius: 12px;"
        "}"
        "QPushButton#skinRelatedCard:hover {"
        "  border-color: @PRIMARY@; background-color: @BG_HOVER@;"
        "}"
        "QLabel#skinRelatedName {"
        "  background: transparent; border: none;"
        "  color: @TEXT_PRIMARY@; font-size: 12px; font-weight: 600;"
        "}"
        "QLabel#skinRelatedMeta {"
        "  background: transparent; border: none;"
        "  color: @TEXT_TERTIARY@; font-size: 11px;"
        "}"
        // 评论
        "QLabel#skinDetailCommentAvatar {"
        "  background-color: @BG_MUTED@; color: @TEXT_SECONDARY@;"
        "  border: 1px solid @BORDER_LIGHT@; border-radius: 15px;"
        "  font-size: 13px; font-weight: 700;"
        "}"
        "QLabel#skinDetailCommentName {"
        "  background: transparent; border: none;"
        "  color: @TEXT_PRIMARY@; font-size: 13px; font-weight: 600;"
        "}"
        "QLabel#skinDetailCommentTime {"
        "  background: transparent; border: none;"
        "  color: @TEXT_TERTIARY@; font-size: 11px;"
        "}"
        "QLabel#skinDetailCommentText {"
        "  background: transparent; border: none;"
        "  color: @TEXT_SECONDARY@; font-size: 13px;"
        "}"
        "QFrame#skinDetailCommentSeparator {"
        "  background-color: @BORDER_LIGHT@; border: none;"
        "}"
        "QTextEdit#skinDetailCommentInput {"
        "  background-color: @BG_MUTED@; border: 1px solid @BORDER_LIGHT@;"
        "  border-radius: 12px; color: @TEXT_PRIMARY@; font-size: 13px;"
        "  padding: 8px 10px;"
        "}"
        "QTextEdit#skinDetailCommentInput:focus {"
        "  border-color: @PRIMARY@; background-color: @BG_CARD@;"
        "}"
        "QLabel#skinDetailStatus {"
        "  background: transparent; border: none;"
        "  color: @TEXT_TERTIARY@; font-size: 12px;"
        "}"
        "QLabel#skinDetailStatus[error=\"true\"] { color: @DANGER_TEXT@; }"));
}

/** 事实胶囊：小标题 + 加粗的值 */
QLabel *makeFactChip(QWidget *parent, const QString &label, const QString &value)
{
    auto *chip = new QLabel(parent);
    chip->setObjectName(QStringLiteral("skinDetailFact"));
    chip->setTextFormat(Qt::RichText);
    chip->setText(QStringLiteral("%1 <b style=\"color:%2\">%3</b>")
                      .arg(label.toHtmlEscaped(), textPrimaryColor(), value.toHtmlEscaped()));
    return chip;
}

/** 状态胶囊（我的作品 / 已公开 / 仅自己可见） */
QLabel *makeStateChip(QWidget *parent, const QString &text, const QString &kind)
{
    auto *chip = new QLabel(text, parent);
    chip->setObjectName(QStringLiteral("skinDetailChip"));
    chip->setProperty("kind", kind);
    return chip;
}

/** 清空流式布局里的控件（注意先隐藏，避免 deleteLater 之前还占着位置） */
void clearFlow(FlowLayout *flow)
{
    if (!flow)
        return;
    while (QLayoutItem *item = flow->takeAt(0))
    {
        if (QWidget *widget = item->widget())
        {
            widget->hide();
            widget->deleteLater();
        }
        delete item;
    }
}

/** 清空纵向布局（评论列表） */
void clearBox(QBoxLayout *layout)
{
    if (!layout)
        return;
    while (QLayoutItem *item = layout->takeAt(0))
    {
        if (QWidget *widget = item->widget())
        {
            widget->hide();
            widget->deleteLater();
        }
        delete item;
    }
}

/** 首字母头像（评论 / 同作者作品用，皮肤站评论没有可直接使用的头像图） */
QLabel *makeLetterAvatar(QWidget *parent, const QString &name, int size)
{
    auto *avatar = new QLabel(parent);
    avatar->setObjectName(QStringLiteral("skinDetailCommentAvatar"));
    avatar->setFixedSize(size, size);
    avatar->setAlignment(Qt::AlignCenter);
    const QString trimmed = name.trimmed();
    avatar->setText(trimmed.isEmpty() ? QStringLiteral("?") : trimmed.left(1).toUpper());
    return avatar;
}

QString formatCommentTime(qint64 seconds)
{
    if (seconds <= 0)
        return QString();
    return QDateTime::fromSecsSinceEpoch(seconds).toString(QStringLiteral("yyyy-MM-dd HH:mm"));
}

/** 表演示文案（与网页版一致） */
QString describeKind(bool cape)
{
    return cape ? QObject::tr("披风会显示在角色背后。穿上后会同步到你的皮肤站账号，用方块盒子登录游戏即可看到。")
                : QObject::tr("使用后会复制到你的衣柜并立即穿上，之后用方块盒子登录游戏时皮肤会自动同步。");
}

} // namespace

CommunitySkinDetailPage::CommunitySkinDetailPage(QWidget *parent)
    : QWidget(parent)
{
    buildUi();

    // 主题 / 主题色变了：卡片、胶囊与 3D 底色跟着换，事实胶囊里的加粗值也要重新上色
    if (ThemeManager::instance())
    {
        connect(ThemeManager::instance(), &ThemeManager::themeChanged, this,
                [this](ThemeManager::ThemeType) {
                    applyStyle();
                    buildFactChips();
                });
        connect(ThemeManager::instance(), &ThemeManager::themeColorChanged, this,
                [this](const QString &) {
                    applyStyle();
                    buildFactChips();
                });
    }
}

void CommunitySkinDetailPage::buildUi()
{
    m_net = new QNetworkAccessManager(this);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    m_scroll = new QScrollArea(this);
    m_scroll->setWidgetResizable(true);
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scroll->setStyleSheet(QStringLiteral("QScrollArea{background:transparent;}"));

    auto *content = new QWidget(m_scroll);
    content->setAttribute(Qt::WA_StyledBackground, false);
    auto *pageLayout = new QVBoxLayout(content);
    pageLayout->setContentsMargins(20, 10, 20, 16);
    pageLayout->setSpacing(16);

    // ── 详情卡：一张卡里左右两栏（与网页版 .detail-card 的 360px + 1fr 两列一致） ──
    auto *detailCard = new QFrame(content);
    detailCard->setObjectName(QStringLiteral("skinDetailCard"));
    auto *detailLayout = new QVBoxLayout(detailCard);
    detailLayout->setContentsMargins(22, 20, 22, 20);
    detailLayout->setSpacing(0);

    m_bodyLayout = new QBoxLayout(QBoxLayout::LeftToRight);
    m_bodyLayout->setContentsMargins(0, 0, 0, 0);
    m_bodyLayout->setSpacing(24);
    detailLayout->addLayout(m_bodyLayout);

    // 左：3D 舞台（舞台 + 角标 + 提示 + 工具条）
    auto *previewCard = new QWidget(detailCard);
    m_previewCard = previewCard;
    auto *previewLayout = new QVBoxLayout(previewCard);
    previewLayout->setContentsMargins(0, 0, 0, 0);
    previewLayout->setSpacing(10);

    auto *stage = new QWidget(previewCard);
    stage->setObjectName(QStringLiteral("skinDetailStage"));
    stage->setAttribute(Qt::WA_StyledBackground, true);
    stage->setFixedHeight(kStageHeight);
    m_stage = stage;
    stage->installEventFilter(this);
    // 舞台上叠放 3D 预览与角标 / 提示：StackAll 让两者铺在同一区域，后加的盖在上面
    auto *stageLayout = new QStackedLayout(stage);
    stageLayout->setStackingMode(QStackedLayout::StackAll);
    // 留 1px 边：舞台自身的描边色透出一圈边线（网页版舞台有 1px 描边）
    stageLayout->setContentsMargins(1, 1, 1, 1);

    m_preview3D = new Skin3DWidget(stage);
    m_preview3D->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_preview3D->setAutoRotate(true);
    m_preview3D->setSkin(SkinDownloader::defaultSkin());
    m_preview3D->setViewAngles(kFrontAngle, kViewPhi, kViewRadius);
    m_preview3D->setBackgroundCornerRadius(0);
    stageLayout->addWidget(m_preview3D);

    // 盖在舞台上的角标与操作提示（透明不挡鼠标，纯展示）
    auto *overlay = new QWidget(stage);
    overlay->setAttribute(Qt::WA_TransparentForMouseEvents);
    overlay->setAttribute(Qt::WA_NoSystemBackground);
    auto *overlayLayout = new QVBoxLayout(overlay);
    overlayLayout->setContentsMargins(12, 12, 12, 10);
    overlayLayout->setSpacing(0);

    auto *badgeRow = new QHBoxLayout();
    badgeRow->setContentsMargins(0, 0, 0, 0);
    m_stageBadge = new QLabel(overlay);
    m_stageBadge->setObjectName(QStringLiteral("skinDetailStageBadge"));
    m_stageBadge->setText(tr("Classic（经典）"));
    badgeRow->addWidget(m_stageBadge, 0, Qt::AlignTop);
    badgeRow->addStretch(1);
    overlayLayout->addLayout(badgeRow);
    overlayLayout->addStretch(1);

    auto *hintRow = new QHBoxLayout();
    hintRow->setContentsMargins(0, 0, 0, 0);
    hintRow->addStretch(1);
    auto *hint = new QLabel(tr("拖动旋转 · 滚轮缩放"), overlay);
    hint->setObjectName(QStringLiteral("skinDetailStageHint"));
    hintRow->addWidget(hint, 0, Qt::AlignBottom);
    hintRow->addStretch(1);
    overlayLayout->addLayout(hintRow);
    stageLayout->addWidget(overlay);
    // StackAll 模式下只有 current 的那个会被 raise：把角标层提到 GL 之上才看得见
    stageLayout->setCurrentIndex(stageLayout->indexOf(overlay));

    previewLayout->addWidget(stage);

    // 工具条：与网页版 viewer-tools 一致（固定视角 + 自动旋转 + 保存预览图，窄卡自动换行）
    auto *tools = new FlowLayout(nullptr, 0, 6, 6);
    constexpr float kHalfTurn = 1.5707964f;
    const QList<QPair<QString, float>> views = {
        {tr("正面"), kFrontAngle},
        {tr("左侧"), kHalfTurn},
        {tr("背面"), kHalfTurn * 2.0f},
        {tr("右侧"), -kHalfTurn}};
    for (const auto &view : views)
    {
        auto *button = new QPushButton(view.first, previewCard);
        button->setObjectName(QStringLiteral("skinDetailTool"));
        button->setCursor(Qt::PointingHandCursor);
        const float angle = view.second;
        connect(button, &QPushButton::clicked, this, [this, angle]() {
            if (!m_preview3D)
                return;
            m_preview3D->setViewAngles(angle, kViewPhi, kViewRadius);
            if (m_rotateButton)
                m_rotateButton->setChecked(false);
        });
        tools->addWidget(button);
    }

    m_rotateButton = new QPushButton(tr("自动旋转"), previewCard);
    m_rotateButton->setObjectName(QStringLiteral("skinDetailTool"));
    m_rotateButton->setCheckable(true);
    m_rotateButton->setChecked(true);
    m_rotateButton->setCursor(Qt::PointingHandCursor);
    connect(m_rotateButton, &QPushButton::toggled, this, [this](bool on) {
        if (m_preview3D)
            m_preview3D->setAutoRotate(on);
    });
    tools->addWidget(m_rotateButton);

    auto *snapshotButton = new QPushButton(tr("保存预览图"), previewCard);
    snapshotButton->setObjectName(QStringLiteral("skinDetailTool"));
    snapshotButton->setCursor(Qt::PointingHandCursor);
    connect(snapshotButton, &QPushButton::clicked, this,
            &CommunitySkinDetailPage::savePreviewImage);
    tools->addWidget(snapshotButton);

    previewLayout->addLayout(tools);
    previewLayout->addStretch(1);
    m_bodyLayout->addWidget(previewCard, 0);

    // 右：作品信息 + 动作
    auto *infoCard = new QWidget(detailCard);
    m_infoCard = infoCard;
    auto *infoLayout = new QVBoxLayout(infoCard);
    infoLayout->setContentsMargins(0, 0, 0, 0);
    infoLayout->setSpacing(10);

    m_nameLabel = new QLabel(infoCard);
    m_nameLabel->setObjectName(QStringLiteral("skinDetailName"));
    m_nameLabel->setWordWrap(true);
    m_nameLabel->setTextFormat(Qt::PlainText);
    m_nameLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    infoLayout->addWidget(m_nameLabel);

    m_authorLabel = new QLabel(infoCard);
    m_authorLabel->setObjectName(QStringLiteral("skinDetailAuthor"));
    m_authorLabel->setWordWrap(true);
    m_authorLabel->setTextFormat(Qt::PlainText);
    m_authorLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    infoLayout->addWidget(m_authorLabel);

    auto *chipRow = new QHBoxLayout();
    chipRow->setContentsMargins(0, 0, 0, 0);
    chipRow->setSpacing(6);
    m_mineChip = makeStateChip(infoCard, tr("我的作品"), QStringLiteral("mine"));
    m_mineChip->hide();
    m_publicChip = makeStateChip(infoCard, tr("已公开"), QStringLiteral("public"));
    chipRow->addWidget(m_mineChip);
    chipRow->addWidget(m_publicChip);
    chipRow->addStretch(1);
    infoLayout->addLayout(chipRow);

    // 事实胶囊：类型 / 模型 / 点赞 / 收藏 / 下载 / 评论 / 发布于
    infoLayout->addSpacing(2);
    m_factLayout = new FlowLayout(nullptr, 0, 8, 8);
    infoLayout->addLayout(m_factLayout);

    m_descLabel = new QLabel(infoCard);
    m_descLabel->setObjectName(QStringLiteral("skinDetailDesc"));
    m_descLabel->setWordWrap(true);
    m_descLabel->setText(describeKind(m_item.kind == QLatin1String("cape")));
    infoLayout->addWidget(m_descLabel);

    infoLayout->addSpacing(4);

    // 动作按钮（网页版 btn-row：主按钮 + 一串次级按钮，窄屏自动换行）
    auto *actions = new FlowLayout(nullptr, 0, 8, 8);
    m_useButton = new QPushButton(tr("使用这套皮肤"), infoCard);
    m_useButton->setCursor(Qt::PointingHandCursor);
    m_useButton->setMinimumHeight(36);
    connect(m_useButton, &QPushButton::clicked, this,
            &CommunitySkinDetailPage::applyToSkinStation);
    actions->addWidget(m_useButton);

    m_downloadBtn = new QPushButton(tr("下载 PNG"), infoCard);
    m_downloadBtn->setCursor(Qt::PointingHandCursor);
    m_downloadBtn->setMinimumHeight(36);
    connect(m_downloadBtn, &QPushButton::clicked, this,
            &CommunitySkinDetailPage::downloadPng);
    actions->addWidget(m_downloadBtn);

    m_likeButton = new QPushButton(tr("点赞"), infoCard);
    m_likeButton->setCursor(Qt::PointingHandCursor);
    m_likeButton->setMinimumHeight(36);
    connect(m_likeButton, &QPushButton::clicked, this, &CommunitySkinDetailPage::toggleLike);
    actions->addWidget(m_likeButton);

    m_favoriteButton = new QPushButton(tr("收藏"), infoCard);
    m_favoriteButton->setCursor(Qt::PointingHandCursor);
    m_favoriteButton->setMinimumHeight(36);
    connect(m_favoriteButton, &QPushButton::clicked, this,
            &CommunitySkinDetailPage::toggleFavorite);
    actions->addWidget(m_favoriteButton);

    m_shareButton = new QPushButton(tr("分享"), infoCard);
    m_shareButton->setCursor(Qt::PointingHandCursor);
    m_shareButton->setMinimumHeight(36);
    connect(m_shareButton, &QPushButton::clicked, this, &CommunitySkinDetailPage::shareLink);
    actions->addWidget(m_shareButton);
    infoLayout->addLayout(actions);

    auto *extraRow = new QHBoxLayout();
    extraRow->setContentsMargins(0, 0, 0, 0);
    extraRow->setSpacing(8);
    // 本机独有的「应用为离线皮肤」：网页版没有，但离线账户玩家离不开它
    m_offlineButton = new QPushButton(tr("应用为离线皮肤"), infoCard);
    m_offlineButton->setObjectName(QStringLiteral("skinDetailSmall"));
    m_offlineButton->setCursor(Qt::PointingHandCursor);
    connect(m_offlineButton, &QPushButton::clicked, this,
            &CommunitySkinDetailPage::applyToOfflineAccount);
    extraRow->addWidget(m_offlineButton);

    m_reportButton = new QPushButton(tr("举报这件皮肤"), infoCard);
    m_reportButton->setObjectName(QStringLiteral("skinDetailSmall"));
    m_reportButton->setCursor(Qt::PointingHandCursor);
    m_reportButton->hide();
    connect(m_reportButton, &QPushButton::clicked, this, &CommunitySkinDetailPage::reportItem);
    extraRow->addWidget(m_reportButton);
    extraRow->addStretch(1);
    infoLayout->addLayout(extraRow);

    m_statusLabel = new QLabel(infoCard);
    m_statusLabel->setObjectName(QStringLiteral("skinDetailStatus"));
    m_statusLabel->setWordWrap(true);
    infoLayout->addWidget(m_statusLabel);
    // 右栏内容靠上，剩余高度留给末尾的弹性空间（否则各条文字会被拉开）
    infoLayout->addStretch(1);

    m_bodyLayout->addWidget(infoCard, 1);

    pageLayout->addWidget(detailCard);

    // ── 同作者的其他作品（网页版 relatedSection：普通分区，不是卡片） ──
    auto *relatedSection = new QWidget(content);
    m_relatedSection = relatedSection;
    auto *relatedLayout = new QVBoxLayout(relatedSection);
    relatedLayout->setContentsMargins(4, 6, 4, 6);
    relatedLayout->setSpacing(12);

    auto *relatedHead = new QHBoxLayout();
    relatedHead->setContentsMargins(0, 0, 0, 0);
    relatedHead->setSpacing(10);
    auto *relatedTitles = new QVBoxLayout();
    relatedTitles->setContentsMargins(0, 0, 0, 0);
    relatedTitles->setSpacing(2);
    auto *relatedTitle = new QLabel(tr("同作者的其他作品"), relatedSection);
    relatedTitle->setObjectName(QStringLiteral("skinDetailSectionTitle"));
    relatedTitles->addWidget(relatedTitle);
    m_relatedSubtitle = new QLabel(tr("这位作者的公开皮肤。"), relatedSection);
    m_relatedSubtitle->setObjectName(QStringLiteral("skinDetailMuted"));
    relatedTitles->addWidget(m_relatedSubtitle);
    relatedHead->addLayout(relatedTitles);
    relatedHead->addStretch(1);
    m_authorPageButton = new QPushButton(tr("查看主页"), relatedSection);
    m_authorPageButton->setObjectName(QStringLiteral("skinDetailSmall"));
    m_authorPageButton->setCursor(Qt::PointingHandCursor);
    connect(m_authorPageButton, &QPushButton::clicked, this,
            &CommunitySkinDetailPage::openAuthorPage);
    relatedHead->addWidget(m_authorPageButton, 0, Qt::AlignVCenter);
    relatedLayout->addLayout(relatedHead);

    m_relatedLayout = new FlowLayout(nullptr, 0, 12, 12);
    relatedLayout->addLayout(m_relatedLayout);
    relatedSection->hide();
    pageLayout->addWidget(relatedSection);

    // ── 评论（网页版 comments-panel） ──
    auto *commentsSection = new QFrame(content);
    commentsSection->setObjectName(QStringLiteral("skinDetailCard"));
    m_commentsSection = commentsSection;
    auto *commentsLayout = new QVBoxLayout(commentsSection);
    commentsLayout->setContentsMargins(20, 16, 20, 18);
    commentsLayout->setSpacing(8);

    auto *commentsHead = new QHBoxLayout();
    commentsHead->setContentsMargins(0, 0, 0, 0);
    commentsHead->setSpacing(8);
    auto *commentsTitle = new QLabel(tr("评论"), commentsSection);
    commentsTitle->setObjectName(QStringLiteral("skinDetailSectionTitle"));
    commentsHead->addWidget(commentsTitle);
    m_commentCountLabel = new QLabel(tr("0 条"), commentsSection);
    m_commentCountLabel->setObjectName(QStringLiteral("skinDetailMuted"));
    commentsHead->addWidget(m_commentCountLabel);
    commentsHead->addStretch(1);
    commentsLayout->addLayout(commentsHead);

    m_commentListLayout = new QVBoxLayout();
    m_commentListLayout->setContentsMargins(0, 0, 0, 0);
    m_commentListLayout->setSpacing(0);
    commentsLayout->addLayout(m_commentListLayout);

    m_composerHost = new QWidget(commentsSection);
    m_composerLayout = new QVBoxLayout(m_composerHost);
    m_composerLayout->setContentsMargins(0, 8, 0, 0);
    m_composerLayout->setSpacing(8);
    commentsLayout->addWidget(m_composerHost);
    pageLayout->addWidget(commentsSection);

    pageLayout->addStretch(1);

    m_scroll->setWidget(content);
    root->addWidget(m_scroll);

    applyStyle();
    applyLayoutMode();
    updateComposer();
}

void CommunitySkinDetailPage::applyStyle()
{
    setStyleSheet(pageStyle());

    if (m_useButton)
        m_useButton->setStyleSheet(StyleKit::primaryButton());
    if (m_downloadBtn)
        m_downloadBtn->setStyleSheet(StyleKit::outlineButton());
    if (m_likeButton)
        m_likeButton->setStyleSheet(StyleKit::outlineButton());
    if (m_favoriteButton)
        m_favoriteButton->setStyleSheet(StyleKit::outlineButton());
    if (m_shareButton)
        m_shareButton->setStyleSheet(StyleKit::outlineButton());
    if (m_commentSendButton)
        m_commentSendButton->setStyleSheet(StyleKit::smallPrimaryButton());

    // 3D 舞台底色：深色主题深绿渐变，浅色主题浅绿渐变，圆角与舞台对齐
    if (m_preview3D)
    {
        const bool dark = ThemeManager::instance()
                          && ThemeManager::instance()->currentTheme() == ThemeManager::DarkTheme;
        if (dark)
            m_preview3D->setBackgroundGradient(QColor(QStringLiteral("#1b2b21")),
                                               QColor(QStringLiteral("#101a14")));
        else
            m_preview3D->setBackgroundGradient(QColor(QStringLiteral("#fbfdfb")),
                                               QColor(QStringLiteral("#e8f5e9")));
        m_preview3D->setBackgroundCornerRadius(0);
    }
}

void CommunitySkinDetailPage::applyLayoutMode()
{
    if (!m_bodyLayout || !m_previewCard)
        return;

    const bool stacked = width() > 0 && width() < kStackBelow;
    const int mode = stacked ? 1 : 0;
    if (mode == m_layoutMode)
        return;
    m_layoutMode = mode;

    m_bodyLayout->setDirection(stacked ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
    m_bodyLayout->setSpacing(stacked ? 14 : 24);

    if (stacked)
    {
        m_previewCard->setMinimumWidth(0);
        m_previewCard->setMaximumWidth(QWIDGETSIZE_MAX);
    }
    else
    {
        m_previewCard->setFixedWidth(kPreviewCardWidth);
    }
    m_bodyLayout->invalidate();
}

void CommunitySkinDetailPage::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    applyLayoutMode();
}

bool CommunitySkinDetailPage::eventFilter(QObject *watched, QEvent *event)
{
    // 3D 舞台按圆角裁切：GL 内容本身是方形，用父控件的遮罩做出网页版舞台的圆角
    if (watched == m_stage && event->type() == QEvent::Resize && m_stage)
    {
        const QRect rect = m_stage->rect();
        if (rect.width() > 0 && rect.height() > 0)
        {
            constexpr int kRadius = 18;
            QPainterPath path;
            path.addRoundedRect(QRectF(rect), kRadius, kRadius);
            m_stage->setMask(QRegion(path.toFillPolygon().toPolygon()));
        }
    }
    return QWidget::eventFilter(watched, event);
}

// ── 打开作品：先铺列表里已有的信息，再拉详情补全 ─────────────────────────

void CommunitySkinDetailPage::openItem(const SkinLibraryItem &item)
{
    m_item = item;
    m_related.clear();
    m_liked = false;
    m_favorited = false;
    m_canManage = false;
    m_favoriteCount = item.favorites;
    m_commentCount = item.comments;

    setBusy(false);
    setStatus(QString());
    // 翻到另一件作品时回到顶部：详情页是整页滚动的，停在评论区会看不到新的 3D 舞台
    if (m_scroll && m_scroll->verticalScrollBar())
        m_scroll->verticalScrollBar()->setValue(0);
    if (m_rotateButton)
        m_rotateButton->setChecked(true);
    if (m_preview3D)
    {
        m_preview3D->setAutoRotate(true);
        m_preview3D->resetView(kViewRadius);
    }

    renderItem();
    renderRelated();
    updateComposer();
    loadPreviewTexture();
    loadDetail();
    loadComments();
}

void CommunitySkinDetailPage::renderItem()
{
    const bool cape = m_item.kind == QLatin1String("cape");

    const QString name = m_item.name.trimmed();
    m_nameLabel->setText(name.isEmpty() ? tr("未命名皮肤") : name);

    const QString owner = m_item.ownerName.trimmed();
    m_authorLabel->setText(owner.isEmpty() ? tr("作者：方块盒子玩家") : tr("作者 %1")
                                                                         .arg(QStringLiteral("@%1").arg(owner)));

    // 状态胶囊：我的作品 / 已公开 / 仅自己可见（与网页版一致：公开状态始终显示）
    m_mineChip->setVisible(m_item.mine);
    m_publicChip->setVisible(true);
    {
        m_publicChip->setText(m_item.isPublic ? tr("已公开") : tr("仅自己可见"));
        m_publicChip->setProperty("kind", m_item.isPublic ? QStringLiteral("public")
                                                          : QStringLiteral("private"));
        m_publicChip->style()->unpolish(m_publicChip);
        m_publicChip->style()->polish(m_publicChip);
    }

    // 舞台角标：皮肤显示模型，披风显示「披风」
    if (m_stageBadge)
    {
        if (cape)
            m_stageBadge->setText(tr("披风"));
        else
            m_stageBadge->setText(m_item.model == QLatin1String("slim") ? tr("Slim（纤细）")
                                                                        : tr("Classic（经典）"));
    }

    m_descLabel->setText(describeKind(cape));

    buildFactChips();
    if (m_commentCountLabel)
        m_commentCountLabel->setText(tr("%1 条").arg(qMax(0, m_commentCount)));

    // 动作按钮文案：自己的作品是「立即穿上」，别人的是「使用这套皮肤」
    m_useButton->setText(m_item.mine ? tr("立即穿上") : tr("使用这套皮肤"));
    m_likeButton->setText(m_liked ? tr("已点赞") : tr("点赞"));
    m_favoriteButton->setText(m_favorited ? tr("已收藏") : tr("收藏"));

    // 自己的作品不显示点赞 / 收藏 / 举报（网页版同样隐藏）
    m_likeButton->setVisible(!m_item.mine);
    m_favoriteButton->setVisible(!m_item.mine);
    m_reportButton->setVisible(!m_item.mine && m_item.isPublic);
    if (m_offlineButton)
        m_offlineButton->setVisible(!cape);
}

void CommunitySkinDetailPage::buildFactChips()
{
    if (!m_factLayout)
        return;
    QWidget *host = m_infoCard ? static_cast<QWidget *>(m_infoCard) : this;
    clearFlow(m_factLayout);

    const bool cape = m_item.kind == QLatin1String("cape");
    const QString model = m_item.model == QLatin1String("slim") ? QStringLiteral("Slim")
                                                                : QStringLiteral("Classic");
    m_factLayout->addWidget(makeFactChip(host, tr("类型"), cape ? tr("披风") : tr("皮肤")));
    m_factLayout->addWidget(makeFactChip(host, tr("模型"), cape ? QStringLiteral("—") : model));
    m_factLayout->addWidget(makeFactChip(host, tr("点赞"), QString::number(m_item.likes)));
    m_factLayout->addWidget(
        makeFactChip(host, tr("收藏"), QString::number(qMax(0, m_favoriteCount))));
    m_factLayout->addWidget(makeFactChip(host, tr("下载"), QString::number(m_item.downloads)));
    m_factLayout->addWidget(
        makeFactChip(host, tr("评论"), QString::number(qMax(0, m_commentCount))));
    if (!m_item.createdAt.trimmed().isEmpty())
        m_factLayout->addWidget(makeFactChip(host, tr("发布于"), m_item.createdAt.trimmed()));
}

void CommunitySkinDetailPage::loadPreviewTexture()
{
    if (!m_preview3D)
        return;

    const bool cape = m_item.kind == QLatin1String("cape");

    // 先给默认皮肤兜底，PNG 下载完成后替换
    m_preview3D->setSkin(SkinDownloader::defaultSkin());
    m_preview3D->clearCape();
    if (!cape)
        m_preview3D->setModelType(m_item.model == QLatin1String("slim") ? SkinModelType::Slim
                                                                        : SkinModelType::Default);

    const QString url = m_item.url;
    if (url.isEmpty())
        return;
    const int id = m_item.id;
    fetchPng(url, [this, id, cape](bool ok, const QByteArray &data) {
        // 期间又点开了别的作品：这次结果直接丢掉
        if (id != m_item.id || !m_preview3D)
            return;
        QImage image;
        if (ok)
            image.loadFromData(data);
        if (image.isNull())
            return;
        if (cape)
            m_preview3D->setCape(image);
        else
            m_preview3D->setSkin(image);
    });
}

void CommunitySkinDetailPage::loadDetail()
{
    const int id = m_item.id;
    if (id <= 0)
        return;

    getJson(QStringLiteral("/api/textures/%1").arg(id),
            [this, id](bool ok, int httpStatus, const QJsonObject &root) {
                if (id != m_item.id)
                    return;

                if (!ok)
                {
                    if (httpStatus == 401 || httpStatus == 403)
                    {
                        setStatus(tr("皮肤站需要登录后才能查看作品详情，请先登录论坛账号。"), true);
                        emit loginRequested();
                    }
                    else if (httpStatus == 404)
                    {
                        setStatus(tr("这件作品已经不在皮肤库了。"), true);
                    }
                    else
                    {
                        setStatus(tr("作品详情没加载出来，检查网络后再试。"), true);
                    }
                    return;
                }

                const QJsonObject texture = root.value(QStringLiteral("texture")).toObject();
                if (texture.isEmpty())
                    return;

                const QString name = texture.value(QStringLiteral("name")).toString();
                if (!name.isEmpty())
                    m_item.name = name;
                const QString kind = texture.value(QStringLiteral("kind")).toString();
                if (!kind.isEmpty())
                    m_item.kind = kind;
                const QString model = texture.value(QStringLiteral("model")).toString();
                if (!model.isEmpty())
                    m_item.model = model;

                m_item.likes = texture.value(QStringLiteral("likes")).toInt(m_item.likes);
                m_item.downloads = texture.value(QStringLiteral("downloads")).toInt(m_item.downloads);
                m_item.comments = texture.value(QStringLiteral("comments")).toInt(m_item.comments);
                m_commentCount = m_item.comments;
                m_favoriteCount = root.value(QStringLiteral("favorite_count")).toInt(m_favoriteCount);
                m_item.favorites = m_favoriteCount;
                m_item.isPublic = texture.value(QStringLiteral("public")).toBool(m_item.isPublic);
                m_liked = texture.value(QStringLiteral("liked")).toBool(false);
                m_favorited = texture.value(QStringLiteral("favorited")).toBool(false);
                m_canManage = root.value(QStringLiteral("can_manage")).toBool(false);

                const qint64 created = qint64(texture.value(QStringLiteral("created_at")).toDouble());
                if (created > 0)
                    m_item.createdAt =
                        QDateTime::fromSecsSinceEpoch(created).toString(QStringLiteral("yyyy-MM-dd"));

                const QJsonObject owner = texture.value(QStringLiteral("owner")).toObject();
                if (!owner.isEmpty())
                {
                    const QString player = owner.value(QStringLiteral("player_name")).toString();
                    const QString display = owner.value(QStringLiteral("display_name")).toString();
                    const QString username = owner.value(QStringLiteral("username")).toString();
                    if (!player.isEmpty())
                        m_item.ownerName = player;
                    else if (!display.isEmpty())
                        m_item.ownerName = display;
                    else if (!username.isEmpty())
                        m_item.ownerName = username;
                    // 归属：详情接口带 owner.id，与当前登录账号一致就是自己的作品
                    const ForumUser me = ForumAccountService::instance()->user();
                    if (me.isValid() && owner.value(QStringLiteral("id")).toInt() == me.id)
                        m_item.mine = true;
                }

                // 同作者的其他作品
                m_related.clear();
                for (const QJsonValue &value : root.value(QStringLiteral("related")).toArray())
                {
                    const QJsonObject object = value.toObject();
                    SkinLibraryItem related = itemFromJson(object);
                    if (related.id > 0 && related.id != m_item.id)
                        m_related.append(related);
                }

                renderItem();
                renderRelated();
                if (m_commentCountLabel)
                    m_commentCountLabel->setText(tr("%1 条").arg(qMax(0, m_commentCount)));

                // 详情里的纹理地址才是最新的（作品换过图时按新地址重下）
                const QString url = texture.value(QStringLiteral("url")).toString();
                if (!url.isEmpty() && url != m_item.url)
                {
                    m_item.url = url;
                    loadPreviewTexture();
                }
            });
}

void CommunitySkinDetailPage::loadComments()
{
    const int id = m_item.id;
    if (id <= 0)
        return;

    getJson(QStringLiteral("/api/textures/%1/comments").arg(id),
            [this, id](bool ok, int httpStatus, const QJsonObject &root) {
                if (id != m_item.id)
                    return;
                if (!ok)
                {
                    // 评论加载失败不影响作品信息：只在评论区留一句说明
                    clearBox(m_commentListLayout);
                    auto *failed = new QLabel(tr("评论加载失败，稍后再试。"), m_commentsSection);
                    failed->setObjectName(QStringLiteral("skinDetailMuted"));
                    failed->setWordWrap(true);
                    m_commentListLayout->addWidget(failed);
                    if (httpStatus == 401 || httpStatus == 403)
                        m_commentCountLabel->setText(tr("需要登录"));
                    else
                        m_commentCountLabel->setText(tr("—"));
                    return;
                }
                const QJsonArray items = root.value(QStringLiteral("items")).toArray();
                const int count = root.value(QStringLiteral("count")).toInt(items.size());
                m_commentCount = count;
                renderComments(items, count);
                buildFactChips();
            });
}

void CommunitySkinDetailPage::renderRelated()
{
    if (!m_relatedSection || !m_relatedLayout)
        return;

    clearFlow(m_relatedLayout);
    m_relatedSection->setVisible(!m_related.isEmpty());
    if (m_related.isEmpty())
        return;

    const QString owner = m_item.ownerName.trimmed();
    m_relatedSubtitle->setText(owner.isEmpty() ? tr("来自同一位作者的公开皮肤。")
                                               : tr("来自 @%1 的公开皮肤。").arg(owner));

    for (const SkinLibraryItem &item : m_related)
    {
        auto *card = new QPushButton(m_relatedSection);
        card->setObjectName(QStringLiteral("skinRelatedCard"));
        card->setCursor(Qt::PointingHandCursor);
        // 卡片里有内嵌布局：按钮自身没有文字，sizeHint 撑不起高度，直接固定尺寸
        card->setFixedSize(132, 146);
        auto *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(10, 10, 10, 10);
        cardLayout->setSpacing(6);

        auto *thumb = new QLabel(card);
        thumb->setFixedSize(72, 72);
        thumb->setAlignment(Qt::AlignCenter);
        thumb->setAttribute(Qt::WA_TransparentForMouseEvents);
        thumb->setText(tr("…"));
        cardLayout->addWidget(thumb, 0, Qt::AlignHCenter);

        auto *name = new QLabel(card);
        name->setObjectName(QStringLiteral("skinRelatedName"));
        name->setAttribute(Qt::WA_TransparentForMouseEvents);
        name->setAlignment(Qt::AlignHCenter);
        QString display = item.name.trimmed();
        if (display.isEmpty())
            display = tr("未命名皮肤");
        if (display.length() > 10)
            display = display.left(9) + QStringLiteral("…");
        name->setText(display);
        cardLayout->addWidget(name);

        auto *meta = new QLabel(tr("♥ %1").arg(item.likes), card);
        meta->setObjectName(QStringLiteral("skinRelatedMeta"));
        meta->setAttribute(Qt::WA_TransparentForMouseEvents);
        meta->setAlignment(Qt::AlignHCenter);
        cardLayout->addWidget(meta);

        const SkinLibraryItem target = item;
        connect(card, &QPushButton::clicked, this,
                [this, target]() { emit itemRequested(target); });
        m_relatedLayout->addWidget(card);

        // 头像异步加载（同一份 PNG 缓存复用）
        const QString url = item.url;
        fetchPng(url, [this, thumb](bool ok, const QByteArray &data) {
            if (!ok)
            {
                thumb->setText(tr("?"));
                return;
            }
            QImage image;
            image.loadFromData(data);
            const QImage head = SkinDownloader::cropHeadPortrait(image, 72);
            if (!head.isNull())
                thumb->setPixmap(QPixmap::fromImage(head));
        });
    }
}

void CommunitySkinDetailPage::renderComments(const QJsonArray &comments, int count)
{
    if (!m_commentListLayout)
        return;
    m_commentCountLabel->setText(tr("%1 条").arg(count));
    clearBox(m_commentListLayout);

    const ForumUser me = ForumAccountService::instance()->user();

    if (comments.isEmpty())
    {
        auto *empty = new QLabel(tr("还没有评论，来说说这件皮肤怎么样吧。"), m_commentsSection);
        empty->setObjectName(QStringLiteral("skinDetailMuted"));
        empty->setWordWrap(true);
        m_commentListLayout->addWidget(empty);
        return;
    }

    bool first = true;
    for (const QJsonValue &value : comments)
    {
        const QJsonObject comment = value.toObject();
        const QJsonObject user = comment.value(QStringLiteral("user")).toObject();
        QString who = user.value(QStringLiteral("player_name")).toString();
        if (who.isEmpty())
            who = user.value(QStringLiteral("display_name")).toString();
        if (who.isEmpty())
            who = user.value(QStringLiteral("username")).toString();
        if (who.isEmpty())
            who = tr("玩家");

        if (!first)
        {
            auto *separator = new QFrame(m_commentsSection);
            separator->setObjectName(QStringLiteral("skinDetailCommentSeparator"));
            separator->setFixedHeight(1);
            m_commentListLayout->addWidget(separator);
        }
        first = false;

        auto *row = new QWidget(m_commentsSection);
        auto *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(0, 10, 0, 10);
        rowLayout->setSpacing(10);
        rowLayout->addWidget(makeLetterAvatar(row, who, 30), 0, Qt::AlignTop);

        auto *main = new QVBoxLayout();
        main->setContentsMargins(0, 0, 0, 0);
        main->setSpacing(3);

        auto *head = new QHBoxLayout();
        head->setContentsMargins(0, 0, 0, 0);
        head->setSpacing(8);
        auto *nameLabel = new QLabel(who, row);
        nameLabel->setObjectName(QStringLiteral("skinDetailCommentName"));
        head->addWidget(nameLabel);
        auto *timeLabel =
            new QLabel(formatCommentTime(qint64(comment.value(QStringLiteral("created_at")).toDouble())),
                       row);
        timeLabel->setObjectName(QStringLiteral("skinDetailCommentTime"));
        head->addWidget(timeLabel);
        head->addStretch(1);

        const int commentId = comment.value(QStringLiteral("id")).toInt();
        if (me.isValid() && me.id == user.value(QStringLiteral("id")).toInt())
        {
            auto *deleteButton = new QPushButton(tr("删除"), row);
            deleteButton->setObjectName(QStringLiteral("skinDetailSmall"));
            deleteButton->setCursor(Qt::PointingHandCursor);
            connect(deleteButton, &QPushButton::clicked, this,
                    [this, commentId]() { deleteComment(commentId); });
            head->addWidget(deleteButton);
        }
        main->addLayout(head);

        auto *content = new QLabel(comment.value(QStringLiteral("content")).toString(), row);
        content->setObjectName(QStringLiteral("skinDetailCommentText"));
        content->setWordWrap(true);
        content->setTextInteractionFlags(Qt::TextSelectableByMouse);
        main->addWidget(content);

        rowLayout->addLayout(main, 1);
        m_commentListLayout->addWidget(row);
    }
}

void CommunitySkinDetailPage::updateComposer()
{
    if (!m_composerLayout)
        return;
    clearBox(m_composerLayout);

    m_commentInput = nullptr;
    m_commentHint = nullptr;
    m_commentSendButton = nullptr;

    auto *form = new QWidget(m_composerHost);
    auto *formLayout = new QVBoxLayout(form);
    formLayout->setContentsMargins(0, 0, 0, 0);
    formLayout->setSpacing(8);

    if (!ForumAccountService::instance()->hasSession())
    {
        auto *notice = new QLabel(tr("登录后就能评论这件皮肤。"), form);
        notice->setObjectName(QStringLiteral("skinDetailMuted"));
        notice->setWordWrap(true);
        formLayout->addWidget(notice);
        auto *loginButton = new QPushButton(tr("去登录"), form);
        loginButton->setCursor(Qt::PointingHandCursor);
        loginButton->setMaximumWidth(120);
        loginButton->setMinimumHeight(32);
        loginButton->setStyleSheet(StyleKit::outlineButton());
        connect(loginButton, &QPushButton::clicked, this,
                [this]() { emit loginRequested(); });
        formLayout->addWidget(loginButton, 0, Qt::AlignLeft);
        m_composerLayout->addWidget(form);
        return;
    }

    m_commentInput = new QTextEdit(form);
    m_commentInput->setObjectName(QStringLiteral("skinDetailCommentInput"));
    m_commentInput->setPlaceholderText(tr("说点什么…"));
    m_commentInput->setFixedHeight(88);
    m_commentInput->setAcceptRichText(false);
    formLayout->addWidget(m_commentInput);

    auto *foot = new QHBoxLayout();
    foot->setContentsMargins(0, 0, 0, 0);
    foot->setSpacing(8);
    m_commentHint = new QLabel(tr("最多 300 字"), form);
    m_commentHint->setObjectName(QStringLiteral("skinDetailMuted"));
    foot->addWidget(m_commentHint);
    foot->addStretch(1);
    m_commentSendButton = new QPushButton(tr("发表评论"), form);
    m_commentSendButton->setCursor(Qt::PointingHandCursor);
    m_commentSendButton->setMinimumHeight(32);
    connect(m_commentSendButton, &QPushButton::clicked, this,
            &CommunitySkinDetailPage::submitComment);
    foot->addWidget(m_commentSendButton);
    formLayout->addLayout(foot);
    m_composerLayout->addWidget(form);

    connect(m_commentInput, &QTextEdit::textChanged, this, [this]() {
        if (!m_commentInput || !m_commentHint)
            return;
        const int length = m_commentInput->toPlainText().length();
        m_commentHint->setText(length > 300 ? tr("已超出 300 字，发不出去")
                                            : tr("%1 / 300").arg(length));
    });
    applyStyle();
}

void CommunitySkinDetailPage::refresh()
{
    if (m_item.id <= 0)
        return;
    setBusy(false);
    setStatus(tr("正在刷新详情…"));
    renderItem();
    loadPreviewTexture();
    loadDetail();
    loadComments();
    updateComposer();
}

void CommunitySkinDetailPage::refreshPreviewAfterTransition()
{
    if (m_preview3D)
        m_preview3D->repaint();
}

void CommunitySkinDetailPage::setStatus(const QString &text, bool error)
{
    if (!m_statusLabel)
        return;
    m_statusLabel->setText(text);
    m_statusLabel->setProperty("error", error ? QStringLiteral("true") : QStringLiteral("false"));
    m_statusLabel->style()->unpolish(m_statusLabel);
    m_statusLabel->style()->polish(m_statusLabel);
}

void CommunitySkinDetailPage::setBusy(bool busy)
{
    m_busy = busy;
    if (m_useButton)
        m_useButton->setEnabled(!busy);
    if (m_downloadBtn)
        m_downloadBtn->setEnabled(!busy);
    if (m_likeButton)
        m_likeButton->setEnabled(!busy);
    if (m_favoriteButton)
        m_favoriteButton->setEnabled(!busy);
    if (m_shareButton)
        m_shareButton->setEnabled(!busy);
}

bool CommunitySkinDetailPage::ensureLoggedIn(const QString &actionText)
{
    if (ForumAccountService::instance()->hasSession())
        return true;
    setStatus(tr("先登录论坛账号，才能%1。").arg(actionText), true);
    emit loginRequested();
    return false;
}

// ── 动作：穿上到皮肤站 ───────────────────────────────────────────────────

void CommunitySkinDetailPage::applyToSkinStation()
{
    if (m_busy)
        return;
    if (!ensureLoggedIn(tr("使用这套皮肤")))
        return;

    const SkinLibraryItem item = m_item;
    setBusy(true);
    setStatus(tr("正在穿上「%1」…").arg(item.name));

    postJson(QStringLiteral("/api/textures/%1/apply").arg(item.id), QJsonObject(),
             [this, item](bool ok, int httpStatus, const QJsonObject &root) {
                 Q_UNUSED(httpStatus);
                 if (ok)
                 {
                     Q_UNUSED(root);
                     setBusy(false);
                     setStatus(tr("皮肤已更新，下次进游戏生效。"));
                     NotificationManager::showSuccess(this,
                                                      tr("已穿上「%1」，下次进游戏生效").arg(item.name));
                     return;
                 }
                 // 他人作品可能不允许直接穿：回退为上传一份副本到自己的衣柜再穿
                 uploadCopyAndApply();
             });
}

void CommunitySkinDetailPage::uploadCopyAndApply()
{
    const SkinLibraryItem item = m_item;
    setStatus(tr("正在把「%1」保存到你的衣柜…").arg(item.name));

    fetchPng(item.url, [this, item](bool ok, const QByteArray &png) {
        if (!ok || png.isEmpty())
        {
            setBusy(false);
            setStatus(tr("下载皮肤失败，稍后再试。"), true);
            return;
        }

        QUrlQuery query;
        query.addQueryItem(QStringLiteral("kind"), QStringLiteral("skin"));
        query.addQueryItem(QStringLiteral("model"),
                           item.model.isEmpty() ? QStringLiteral("classic") : item.model);
        query.addQueryItem(QStringLiteral("name"),
                           (item.name.isEmpty() ? QStringLiteral("skin") : item.name).left(40));
        query.addQueryItem(QStringLiteral("public"), QStringLiteral("0"));

        postPng(QStringLiteral("/api/textures?%1").arg(query.toString(QUrl::FullyEncoded)), png,
                [this, item](bool ok, int httpStatus, const QJsonObject &root) {
                    if (!ok)
                    {
                        setBusy(false);
                        setStatus(tr("上传失败（%1），稍后再试。").arg(httpStatus), true);
                        return;
                    }
                    const int copyId = extractTextureId(root);
                    if (copyId <= 0)
                    {
                        setBusy(false);
                        setStatus(tr("上传成功，但没有拿到皮肤编号，请到皮肤站手动穿上。"), true);
                        return;
                    }
                    setStatus(tr("已保存到你的衣柜，正在穿上…"));
                    postJson(QStringLiteral("/api/textures/%1/apply").arg(copyId), QJsonObject(),
                             [this, item](bool ok, int httpStatus, const QJsonObject &) {
                                 Q_UNUSED(httpStatus);
                                 setBusy(false);
                                 if (ok)
                                 {
                                     setStatus(tr("已保存到你的衣柜并穿上，下次进游戏生效。"));
                                     NotificationManager::showSuccess(
                                         this, tr("已穿上「%1」，下次进游戏生效").arg(item.name));
                                 }
                                 else
                                 {
                                     setStatus(
                                         tr("皮肤已存入你的衣柜，穿上失败，可到皮肤站手动穿上。"), true);
                                 }
                             });
                });
    });
}

// ── 动作：应用为离线皮肤 ─────────────────────────────────────────────────

void CommunitySkinDetailPage::applyToOfflineAccount()
{
    if (m_busy)
        return;

    const SkinLibraryItem item = m_item;

    // 收集离线账户（无 serverUrl 的）
    const QList<AccountInfo> accounts = SettingsManager::instance()->getAccounts();
    QStringList offlineNames;
    for (const AccountInfo &account : accounts)
    {
        if (isOfflineAccount(account) && !account.username.isEmpty())
            offlineNames.append(account.username);
    }

    if (offlineNames.isEmpty())
    {
        AppMessageBox::warning(this, tr("没有离线账户"),
                               tr("先到「社区 → 账户管理」创建一个离线账户，再把皮肤应用过去。"));
        return;
    }

    // 选离线账户
    QDialog picker(this);
    picker.setWindowTitle(tr("选择离线账户"));
    picker.setMinimumWidth(320);
    auto *layout = new QVBoxLayout(&picker);
    auto *list = new QListWidget(&picker);
    for (const QString &name : offlineNames)
        list->addItem(name);
    if (list->count() > 0)
        list->setCurrentRow(0);
    layout->addWidget(list);
    auto *buttons = new QHBoxLayout();
    auto *okBtn = new QPushButton(tr("应用"), &picker);
    auto *cancelBtn = new QPushButton(tr("取消"), &picker);
    buttons->addStretch(1);
    buttons->addWidget(cancelBtn);
    buttons->addWidget(okBtn);
    layout->addLayout(buttons);
    connect(okBtn, &QPushButton::clicked, &picker, &QDialog::accept);
    connect(cancelBtn, &QPushButton::clicked, &picker, &QDialog::reject);
    connect(list, &QListWidget::itemDoubleClicked, &picker, &QDialog::accept);

    if (picker.exec() != QDialog::Accepted || !list->currentItem())
        return;
    const QString username = list->currentItem()->text();

    setBusy(true);
    setStatus(tr("正在把「%1」应用为 %2 的离线皮肤…").arg(item.name, username));

    fetchPng(item.url, [this, item, username](bool ok, const QByteArray &data) {
        QImage image;
        if (ok)
            image.loadFromData(data);
        const QImage skin = SkinDownloader::normalizeSkinTexture(image);
        if (skin.isNull())
        {
            setBusy(false);
            setStatus(tr("这张图不是有效的皮肤文件（需要 64×64 或 64×32）。"), true);
            return;
        }
        if (!SkinDownloader::saveOfflineSkin(username, skin))
        {
            setBusy(false);
            setStatus(tr("保存失败：没有写入权限或磁盘满了。"), true);
            return;
        }
        setBusy(false);
        setStatus(tr("已应用为 %1 的离线皮肤。").arg(username));
        NotificationManager::showSuccess(this, tr("「%1」已应用为 %2 的离线皮肤").arg(item.name, username));
    });
}

// ── 动作：导出 PNG ───────────────────────────────────────────────────────

void CommunitySkinDetailPage::downloadPng()
{
    if (m_busy)
        return;

    const SkinLibraryItem item = m_item;
    QString name = item.name.trimmed();
    if (name.isEmpty())
        name = QStringLiteral("skin");
    // 文件名里的非法字符换成下划线，避免不同平台上保存失败
    name.replace(QRegularExpression(QStringLiteral(R"([\\/:*?"<>|])")), QStringLiteral("_"));

    const QString path = QFileDialog::getSaveFileName(
        this, tr("保存皮肤 PNG"),
        QDir::homePath() + QLatin1Char('/') + name + QStringLiteral(".png"),
        tr("PNG 图片 (*.png)"));
    if (path.isEmpty())
        return;

    setBusy(true);
    setStatus(tr("正在下载「%1」…").arg(name));

    fetchPng(item.url, [this, item, path](bool ok, const QByteArray &data) {
        setBusy(false);
        if (!ok || data.isEmpty())
        {
            setStatus(tr("下载失败，稍后再试。"), true);
            return;
        }
        QSaveFile file(path);
        if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.commit())
        {
            setStatus(tr("保存失败：没有写入权限或磁盘满了。"), true);
            return;
        }
        setStatus(tr("已保存到 %1").arg(path));
        NotificationManager::showSuccess(this, tr("「%1」已保存到 %2").arg(item.name, path));
    });
}

// ── 动作：保存预览图（与网页版「保存预览图」对齐：直接存 3D 画面） ─────────

void CommunitySkinDetailPage::savePreviewImage()
{
    if (!m_preview3D)
        return;

    const QImage frame = m_preview3D->grabFramebuffer();
    if (frame.isNull())
    {
        setStatus(tr("预览图还没渲染好，稍等一下再试。"), true);
        return;
    }

    QString name = m_item.name.trimmed();
    if (name.isEmpty())
        name = QStringLiteral("skin");
    name.replace(QRegularExpression(QStringLiteral(R"([\\/:*?"<>|])")), QStringLiteral("_"));

    QString startDir = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    if (startDir.isEmpty())
        startDir = QDir::homePath();

    const QString path = QFileDialog::getSaveFileName(
        this, tr("保存预览图"),
        startDir + QLatin1Char('/') + name + QStringLiteral("-预览.png"),
        tr("PNG 图片 (*.png)"));
    if (path.isEmpty())
        return;

    if (!frame.save(path))
    {
        setStatus(tr("预览图保存失败：没有写入权限或磁盘满了。"), true);
        return;
    }
    setStatus(tr("预览图已保存到 %1").arg(path));
    NotificationManager::showSuccess(this, tr("预览图已保存"));
}

// ── 动作：点赞 / 收藏 / 分享 / 举报 ──────────────────────────────────────

void CommunitySkinDetailPage::toggleLike()
{
    if (m_busy)
        return;
    if (!ensureLoggedIn(tr("给这件皮肤点赞")))
        return;

    setBusy(true);
    postJson(QStringLiteral("/api/textures/%1/like").arg(m_item.id), QJsonObject(),
             [this](bool ok, int httpStatus, const QJsonObject &root) {
                 setBusy(false);
                 if (!ok)
                 {
                     if (httpStatus == 400)
                         setStatus(tr("不能给自己的皮肤点赞。"), true);
                     else
                         setStatus(tr("点赞失败，稍后再试。"), true);
                     return;
                 }
                 m_liked = root.value(QStringLiteral("liked")).toBool(!m_liked);
                 m_item.likes = root.value(QStringLiteral("likes")).toInt(m_item.likes);
                 renderItem();
                 setStatus(m_liked ? tr("已点赞。") : tr("已取消点赞。"));
             });
}

void CommunitySkinDetailPage::toggleFavorite()
{
    if (m_busy)
        return;
    if (!ensureLoggedIn(tr("收藏这件皮肤")))
        return;

    setBusy(true);
    postJson(QStringLiteral("/api/textures/%1/favorite").arg(m_item.id), QJsonObject(),
             [this](bool ok, int httpStatus, const QJsonObject &root) {
                 setBusy(false);
                 if (!ok)
                 {
                     setStatus(httpStatus == 404 ? tr("这件作品已经不在皮肤库了。")
                                                 : tr("收藏失败，稍后再试。"), true);
                     return;
                 }
                 m_favorited = root.value(QStringLiteral("favorited")).toBool(!m_favorited);
                 m_favoriteCount =
                     qMax(0, m_favoriteCount + (m_favorited ? 1 : -1));
                 m_item.favorites = m_favoriteCount;
                 renderItem();
                 setStatus(m_favorited ? tr("已加入收藏。") : tr("已取消收藏。"));
             });
}

void CommunitySkinDetailPage::shareLink()
{
    if (m_item.id <= 0)
        return;
    const QString url =
        QStringLiteral("%1/skin.html?id=%2").arg(skinSiteBaseUrl()).arg(m_item.id);
    QGuiApplication::clipboard()->setText(url);
    setStatus(tr("作品链接已复制到剪贴板：%1").arg(url));
    NotificationManager::showSuccess(this, tr("作品链接已复制"));
}

void CommunitySkinDetailPage::reportItem()
{
    if (!ensureLoggedIn(tr("举报这件皮肤")))
        return;
    if (m_item.id <= 0)
        return;

    QDialog dialog(this);
    dialog.setWindowTitle(tr("举报这件皮肤"));
    dialog.setMinimumWidth(360);
    auto *layout = new QVBoxLayout(&dialog);
    layout->setSpacing(8);

    auto *title = new QLabel(tr("举报原因"), &dialog);
    title->setObjectName(QStringLiteral("skinDetailDesc"));
    layout->addWidget(title);

    const QList<QPair<QString, QString>> reasons = {
        {QStringLiteral("sexual"), tr("色情低俗")},
        {QStringLiteral("violence"), tr("暴力血腥")},
        {QStringLiteral("hate"), tr("辱骂 / 引战")},
        {QStringLiteral("ad"), tr("垃圾广告")},
        {QStringLiteral("copyright"), tr("盗用他人作品")},
        {QStringLiteral("other"), tr("其他")}};
    auto *group = new QButtonGroup(&dialog);
    QString selected = reasons.first().first;
    for (const auto &reason : reasons)
    {
        auto *radio = new QRadioButton(reason.second, &dialog);
        radio->setProperty("reason", reason.first);
        if (reason.first == selected)
            radio->setChecked(true);
        group->addButton(radio);
        layout->addWidget(radio);
    }
    auto *detail = new QLineEdit(&dialog);
    detail->setPlaceholderText(tr("补充说明（选填，最多 200 字）"));
    layout->addWidget(detail);

    auto *buttons = new QHBoxLayout();
    auto *cancelButton = new QPushButton(tr("取消"), &dialog);
    auto *submitButton = new QPushButton(tr("提交举报"), &dialog);
    submitButton->setStyleSheet(StyleKit::primaryButton());
    buttons->addStretch(1);
    buttons->addWidget(cancelButton);
    buttons->addWidget(submitButton);
    layout->addLayout(buttons);
    connect(cancelButton, &QPushButton::clicked, &dialog, &QDialog::reject);
    connect(submitButton, &QPushButton::clicked, &dialog, &QDialog::accept);

    if (dialog.exec() != QDialog::Accepted)
        return;

    QString reason = selected;
    if (auto *checked = group->checkedButton())
        reason = checked->property("reason").toString();

    QJsonObject body;
    body.insert(QStringLiteral("reason"), reason);
    body.insert(QStringLiteral("detail"), detail->text().left(200));

    setStatus(tr("正在提交举报…"));
    postJson(QStringLiteral("/api/textures/%1/report").arg(m_item.id), body,
             [this](bool ok, int httpStatus, const QJsonObject &root) {
                 Q_UNUSED(root);
                 if (ok)
                 {
                     setStatus(tr("举报已提交，管理员会尽快处理。"));
                     NotificationManager::showSuccess(this, tr("举报已提交"));
                     return;
                 }
                 if (httpStatus == 400)
                     setStatus(tr("这件作品已经被你举报过了。"), true);
                 else
                     setStatus(tr("举报没提交成功，稍后再试。"), true);
             });
}

void CommunitySkinDetailPage::openAuthorPage()
{
    const QString owner = m_item.ownerName.trimmed();
    if (owner.isEmpty())
    {
        setStatus(tr("这件作品没有可展示的作者主页。"), true);
        return;
    }
    const QUrl url(QStringLiteral("%1/profile.html?name=%2")
                       .arg(skinSiteBaseUrl(), QString::fromUtf8(QUrl::toPercentEncoding(owner))));
    if (!QDesktopServices::openUrl(url))
        setStatus(tr("没能打开浏览器，可以手动访问 %1").arg(url.toString()), true);
}

// ── 动作：评论 ───────────────────────────────────────────────────────────

void CommunitySkinDetailPage::submitComment()
{
    if (m_commentBusy || !m_commentInput || !m_commentSendButton)
        return;
    if (!ensureLoggedIn(tr("评论这件皮肤")))
        return;

    const QString content = m_commentInput->toPlainText().trimmed();
    if (content.isEmpty())
    {
        setStatus(tr("先写点内容再发吧。"), true);
        return;
    }
    if (content.length() > 300)
    {
        setStatus(tr("评论最多 300 个字。"), true);
        return;
    }

    m_commentBusy = true;
    m_commentSendButton->setEnabled(false);
    QJsonObject body;
    body.insert(QStringLiteral("content"), content);

    postJson(QStringLiteral("/api/textures/%1/comments").arg(m_item.id), body,
             [this](bool ok, int httpStatus, const QJsonObject &root) {
                 m_commentBusy = false;
                 if (m_commentSendButton)
                     m_commentSendButton->setEnabled(true);
                 if (!ok)
                 {
                     setStatus(httpStatus == 400 ? tr("评论没发出去：内容不合法或太频繁。")
                                                 : tr("评论没发出去，稍后再试。"), true);
                     return;
                 }
                 if (m_commentInput)
                     m_commentInput->clear();
                 const int count = root.value(QStringLiteral("count")).toInt(m_commentCount + 1);
                 m_commentCount = count;
                 setStatus(tr("评论已发布。"));
                 loadComments();
             });
}

void CommunitySkinDetailPage::deleteComment(int commentId)
{
    if (commentId <= 0 || m_commentBusy)
        return;

    m_commentBusy = true;
    sendRequest(QStringLiteral("/api/comments/%1").arg(commentId), QStringLiteral("DELETE"),
                QByteArray(), QByteArray(), [this](bool ok, int httpStatus, const QJsonObject &) {
                    m_commentBusy = false;
                    if (!ok)
                    {
                        setStatus(httpStatus == 400 ? tr("只能删除自己的评论。")
                                                    : tr("评论没删成功，稍后再试。"), true);
                        return;
                    }
                    setStatus(tr("评论已删除。"));
                    loadComments();
                });
}

// ── 网络小工具（与皮肤库列表页同款逻辑） ──────────────────────────────────

QString CommunitySkinDetailPage::skinSiteBaseUrl() const
{
    const QString fromEnv = qEnvironmentVariable("BLOCKBOX_SKIN_SITE_URL").trimmed();
    if (!fromEnv.isEmpty())
    {
        // 只去掉结尾的斜杠：QString::remove('/') 会把 "http://" 里的斜杠也删掉，
        // 拼出来的地址变成 "http:127.0.0.1..."，请求会直接报 Host not found
        QString base = fromEnv;
        while (base.endsWith(QLatin1Char('/')))
            base.chop(1);
        return base;
    }
    return QStringLiteral("https://skin.mcblockbox.top");
}

void CommunitySkinDetailPage::sendRequest(const QString &path, const QString &method,
                                          const QByteArray &contentType, const QByteArray &body,
                                          JsonCb done)
{
    const QString base = skinSiteBaseUrl();
    QUrl url(path.startsWith(QStringLiteral("http")) ? path : base + path);
    QNetworkRequest request(url);
    request.setRawHeader("Accept", "application/json");
    if (!contentType.isEmpty())
        request.setHeader(QNetworkRequest::ContentTypeHeader, contentType);
    if (ForumAccountService::instance()->hasSession())
        request.setRawHeader("Authorization",
                             "Bearer " + ForumAccountService::instance()->token().toUtf8());

    QNetworkReply *reply = nullptr;
    if (method == QLatin1String("POST"))
        reply = m_net->post(request, body);
    else if (method == QLatin1String("DELETE"))
        reply = m_net->deleteResource(request);
    else
        reply = m_net->get(request);

    connect(reply, &QNetworkReply::finished, this, [this, reply, done]() {
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QByteArray raw = reply->readAll();
        reply->deleteLater();

        if (status <= 0)
        {
            if (done)
                done(false, status, QJsonObject());
            return;
        }
        QJsonParseError parseError{};
        const QJsonDocument doc = QJsonDocument::fromJson(raw, &parseError);
        if (status >= 400)
        {
            QJsonObject errorRoot;
            if (doc.isObject())
                errorRoot = doc.object();
            if (done)
                done(false, status, errorRoot);
            return;
        }
        // PNG 等非 JSON 回包：当成成功但内容为空
        QJsonObject root;
        if (parseError.error == QJsonParseError::NoError && doc.isObject())
            root = doc.object();
        if (done)
            done(true, status, root);
    });
}

void CommunitySkinDetailPage::getJson(const QString &path, JsonCb done)
{
    sendRequest(path, QStringLiteral("GET"), QByteArray(), QByteArray(), std::move(done));
}

void CommunitySkinDetailPage::postJson(const QString &path, const QJsonObject &body, JsonCb done)
{
    sendRequest(path, QStringLiteral("POST"), "application/json",
                QJsonDocument(body).toJson(QJsonDocument::Compact), std::move(done));
}

void CommunitySkinDetailPage::postPng(const QString &path, const QByteArray &png, JsonCb done)
{
    sendRequest(path, QStringLiteral("POST"), "image/png", png, std::move(done));
}

void CommunitySkinDetailPage::fetchPng(
    const QString &url, const std::function<void(bool, const QByteArray &)> &done)
{
    if (url.isEmpty())
    {
        if (done)
            done(false, QByteArray());
        return;
    }
    if (m_pngCache.contains(url))
    {
        if (done)
            done(true, m_pngCache.value(url));
        return;
    }

    // 站内相对地址（/textures/xxx.png）拼皮肤站域名，完整地址直接用
    const QString base = skinSiteBaseUrl();
    QNetworkRequest request(QUrl(url.startsWith(QStringLiteral("http")) ? url : base + url));
    QNetworkReply *reply = m_net->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, url, done]() {
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QByteArray raw = reply->readAll();
        reply->deleteLater();
        const bool ok = status >= 200 && status < 300 && !raw.isEmpty();
        if (ok)
            m_pngCache.insert(url, raw);
        if (done)
            done(ok, raw);
    });
}

int CommunitySkinDetailPage::extractTextureId(const QJsonObject &root)
{
    // 上传接口回包结构不确定：直接带 id，或包在 texture/item/data 里
    if (root.value(QStringLiteral("id")).isDouble())
        return root.value(QStringLiteral("id")).toInt();
    for (const QString &key :
         {QStringLiteral("texture"), QStringLiteral("item"), QStringLiteral("data")})
    {
        const QJsonObject inner = root.value(key).toObject();
        if (inner.value(QStringLiteral("id")).isDouble())
            return inner.value(QStringLiteral("id")).toInt();
    }
    return 0;
}

SkinLibraryItem CommunitySkinDetailPage::itemFromJson(const QJsonObject &object)
{
    SkinLibraryItem item;
    item.id = object.value(QStringLiteral("id")).toInt();
    item.kind = object.value(QStringLiteral("kind")).toString(QStringLiteral("skin"));
    item.name = object.value(QStringLiteral("name")).toString();
    item.model = object.value(QStringLiteral("model")).toString(QStringLiteral("classic"));
    item.url = object.value(QStringLiteral("url")).toString();
    item.likes = object.value(QStringLiteral("likes")).toInt();
    item.downloads = object.value(QStringLiteral("downloads")).toInt();
    item.isPublic = object.value(QStringLiteral("public")).toBool(true);
    const QJsonObject owner = object.value(QStringLiteral("owner")).toObject();
    item.ownerName = owner.value(QStringLiteral("player_name")).toString();
    if (item.ownerName.isEmpty())
        item.ownerName = owner.value(QStringLiteral("username")).toString();
    return item;
}
