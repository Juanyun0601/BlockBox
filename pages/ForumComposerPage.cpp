/**
 * @file   ForumComposerPage.cpp
 * @brief  发布详情页实现：顶部「帖子 / 资源」切换
 * @author BlockBox Team
 * @date   2026-11-01
 */

#include "ForumComposerPage.h"

#include <QComboBox>
#include <QColor>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QHideEvent>
#include <QJsonArray>
#include <QJsonObject>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPair>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QPointer>
#include <QRegularExpression>
#include <QPushButton>
#include <QScrollArea>
#include <QShortcut>
#include <QShowEvent>
#include <QSpinBox>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QVector>
#include <QFileDialog>
#include "components/NotificationManager.h"
#include "components/ForumKit.h"
#include "components/ForumCarouselEditor.h"
#include "components/ForumTagEditor.h"
#include "components/MasonryContentCard.h"
#include "components/PublishKit.h"
#include "components/CommunityAgreementDialog.h"
#include "utils/CommandAssistant/LitematicReader.h"
#include "utils/ForumAccountService.h"
#include "utils/ForumDraftStore.h"
#include "utils/ForumImageStore.h"
#include "utils/ForumLobbyService.h"
#include "utils/plugin/PluginManager.h"
#include "utils/StyleKit.h"

namespace {
constexpr int kMaxTags = 4;
constexpr int kMaxTagLength = 12;
constexpr int kTitleLimit = 80;
constexpr int kContentLimit = 20000;
/** 与服务端 maxPluginBytes 一致；超出直接本地提示，免得白传 */
constexpr qint64 kMaxPluginBytes = 20 * 1024 * 1024;
/** 与服务端 maxSchematicBytes 一致；投影文件比插件包大得多，放宽到 50 MB */
constexpr qint64 kMaxSchematicBytes = 50 * 1024 * 1024;
/** 与服务端 MAX_SCHEMATIC_FILES 一致：一帖最多挂几份投影（主世界 / 下界…） */
constexpr int kMaxSchematicFiles = 8;
/** 与服务端 MAX_SCHEMATIC_LABEL 一致：版本名最长多少字 */
constexpr int kMaxSchematicLabel = 20;
/** 只用改后缀挡不住手滑：本地也认这几种投影扩展名 */
const QStringList kSchematicExtensions = {
    QStringLiteral("litematic"), QStringLiteral("schem"), QStringLiteral("schematic"),
    QStringLiteral("nbt"),
};
/** 插件分享板块：资源→插件 的帖子发到这里，「插件与开发」只留讨论 */
constexpr auto kPluginShareBoardSlug = "plugin-share";
/** 投影分享板块：资源→投影 的帖子发到这里，普通帖子里也不提供 */
constexpr auto kSchematicShareBoardSlug = "schematic-share";
/** 教程分享板块：教程帖固定发到这里，与网页版同一口径 */
constexpr auto kTutorialShareBoardSlug = "tutorial-share";
/** 有奖问答板块：问答帖固定发到这里，普通发帖的下拉里不提供 */
constexpr auto kQuestionBoardSlug = "qa";
/** 网站导航板块：导航→网站 的帖子固定发到这里，普通发帖的下拉里不提供 */
constexpr auto kWebsiteNavBoardSlug = "website-nav";
/** 服务器导航板块：导航→服务器 的帖子固定发到这里，普通发帖的下拉里不提供 */
constexpr auto kServerNavBoardSlug = "server-nav";
/** 与服务端一致：导航帖的网址最多 500 字 */
constexpr int kMaxNavigationUrlLength = 500;
/** 有奖问答固定的赏金范围（与服务端 BOUNTY_MIN / BOUNTY_MAX 一致） */
constexpr int kMinBounty = 1;
constexpr int kMaxBounty = 500;
/** 默认悬赏 10 方块，和「10 个方块」的常见玩法对齐 */
constexpr int kDefaultBounty = 10;
/** 与服务端 maxFileBytes 一致：教程资料附件单个上限 50 MB */
constexpr qint64 kMaxAttachmentBytes = 50 * 1024 * 1024;
/** 与服务端一致：一帖最多 10 个资料附件 */
constexpr int kMaxAttachments = 10;
/** 教程资料附件的扩展名白名单（与服务端 ATTACHMENT_EXTS 保持同步） */
const QStringList kAttachmentExtensions = {
    QStringLiteral("pdf"), QStringLiteral("zip"), QStringLiteral("rar"),
    QStringLiteral("7z"),  QStringLiteral("txt"), QStringLiteral("md"),
    QStringLiteral("json"), QStringLiteral("csv"), QStringLiteral("log"),
    QStringLiteral("mp3"), QStringLiteral("wav"), QStringLiteral("ogg"),
};

/** 资源分享板块：模组 / 资源包 / 光影包 / 数据包 固定发到这里 */
constexpr auto kResourceShareBoardSlug = "resource-share";
/** 服务端 maxResourceBytes：资源文件单个上限 300 MB */
constexpr qint64 kMaxResourceBytes = 300 * 1024 * 1024;

/** 四种方块盒子资源分类的展示名（资源文件卡片 / 发布按钮用） */
QString forumResourceKindName(const QString &slug)
{
    if (slug == QLatin1String("mod"))
        return QObject::tr("模组");
    if (slug == QLatin1String("resourcepack"))
        return QObject::tr("资源包");
    if (slug == QLatin1String("shader"))
        return QObject::tr("光影包");
    if (slug == QLatin1String("datapack"))
        return QObject::tr("数据包");
    return QString();
}

/** 论坛热门标签缓存：发布页反复打开时只拉一次，失败也不反复打扰论坛 */
QVector<QPair<QString, int>> s_popularTags;
bool s_popularTagsRequested = false;
} // namespace

ForumComposerPage::ForumComposerPage(QWidget *parent)
    : QWidget(parent)
{
    buildUi();
    loadTagSuggestions();

    connect(ForumAccountService::instance(), &ForumAccountService::userChanged, this,
            &ForumComposerPage::updateState);
}

void ForumComposerPage::buildUi()
{
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setStyleSheet(QStringLiteral("QScrollArea{background:transparent;}"));

    auto *content = new QWidget(scroll);
    content->setAttribute(Qt::WA_StyledBackground, false);
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 18, 28, 28);
    layout->setSpacing(12);

    // ── 未登录态 ──
    m_loginHost = new QWidget(content);
    m_loginHost->setAttribute(Qt::WA_StyledBackground, false);
    auto *loginLayout = new QVBoxLayout(m_loginHost);
    loginLayout->setContentsMargins(0, 60, 0, 60);
    loginLayout->setSpacing(12);
    auto *loginHint = new QLabel(tr("登录论坛账号后就可以发帖了"), m_loginHost);
    loginHint->setObjectName(QStringLiteral("forumStatus"));
    loginHint->setAlignment(Qt::AlignCenter);
    loginLayout->addWidget(loginHint);
    auto *loginButton = new QPushButton(tr("去登录"), m_loginHost);
    loginButton->setObjectName(QStringLiteral("forumPrimaryButton"));
    loginButton->setCursor(Qt::PointingHandCursor);
    loginButton->setFixedHeight(34);
    connect(loginButton, &QPushButton::clicked, this, &ForumComposerPage::loginRequested);
    loginLayout->addWidget(loginButton, 0, Qt::AlignHCenter);
    layout->addWidget(m_loginHost);

    // ── 表单态 ──
    m_formHost = new QWidget(content);
    m_formHost->setAttribute(Qt::WA_StyledBackground, false);
    auto *formLayout = new QVBoxLayout(m_formHost);
    formLayout->setContentsMargins(0, 0, 0, 0);
    formLayout->setSpacing(10);

    // ── 草稿提示条：上次写了一半没发出去时出现，点一下就能接着写 ──
    m_draftBanner = ForumKit::makeCard(m_formHost);
    auto *draftLayout = new QHBoxLayout(m_draftBanner);
    draftLayout->setContentsMargins(16, 10, 12, 10);
    draftLayout->setSpacing(10);
    m_draftBannerLabel = new QLabel(m_draftBanner);
    m_draftBannerLabel->setObjectName(QStringLiteral("forumStatus"));
    m_draftBannerLabel->setWordWrap(true);
    draftLayout->addWidget(m_draftBannerLabel, 1);
    m_draftRestoreButton = new QPushButton(tr("继续编辑"), m_draftBanner);
    m_draftRestoreButton->setObjectName(QStringLiteral("forumPrimaryButton"));
    m_draftRestoreButton->setCursor(Qt::PointingHandCursor);
    m_draftRestoreButton->setFixedHeight(28);
    m_draftRestoreButton->setToolTip(tr("把上次存下的内容填回表单，接着往下写"));
    connect(m_draftRestoreButton, &QPushButton::clicked, this,
            &ForumComposerPage::restoreDraft);
    draftLayout->addWidget(m_draftRestoreButton);
    m_draftDiscardButton = new QPushButton(tr("不要了"), m_draftBanner);
    m_draftDiscardButton->setObjectName(QStringLiteral("forumGhostButton"));
    m_draftDiscardButton->setCursor(Qt::PointingHandCursor);
    m_draftDiscardButton->setFixedHeight(28);
    m_draftDiscardButton->setToolTip(tr("删掉这份草稿，重新写一份"));
    connect(m_draftDiscardButton, &QPushButton::clicked, this,
            &ForumComposerPage::discardDraft);
    draftLayout->addWidget(m_draftDiscardButton);
    m_draftBanner->setVisible(false);
    formLayout->addWidget(m_draftBanner);

    // ── 顶部「帖子 / 资源 / 教程」切换（分段控件，与登录方式切换同款样式） ──
    m_modeBar = new QWidget(m_formHost);
    m_modeBar->setObjectName(QStringLiteral("composerSegBar"));
    auto *modeLayout = new QHBoxLayout(m_modeBar);
    modeLayout->setContentsMargins(4, 4, 4, 4);
    modeLayout->setSpacing(4);

    m_postModeButton = new QPushButton(tr("帖子"), m_modeBar);
    m_postModeButton->setObjectName(QStringLiteral("composerSegBtn"));
    m_postModeButton->setCheckable(true);
    m_postModeButton->setAutoExclusive(true);
    m_postModeButton->setCursor(Qt::PointingHandCursor);
    m_postModeButton->setToolTip(tr("发帖讨论：选一个社区板块，交流、求助与作品分享"));
    modeLayout->addWidget(m_postModeButton, 1);

    m_resourceModeButton = new QPushButton(tr("资源"), m_modeBar);
    m_resourceModeButton->setObjectName(QStringLiteral("composerSegBtn"));
    m_resourceModeButton->setCheckable(true);
    m_resourceModeButton->setAutoExclusive(true);
    m_resourceModeButton->setCursor(Qt::PointingHandCursor);
    m_resourceModeButton->setToolTip(tr("发资源：先选分类，再上传文件（目前有插件、投影）"));
    modeLayout->addWidget(m_resourceModeButton, 1);

    m_tutorialModeButton = new QPushButton(tr("教程"), m_modeBar);
    m_tutorialModeButton->setObjectName(QStringLiteral("composerSegBtn"));
    m_tutorialModeButton->setCheckable(true);
    m_tutorialModeButton->setAutoExclusive(true);
    m_tutorialModeButton->setCursor(Qt::PointingHandCursor);
    m_tutorialModeButton->setToolTip(tr("写教程：固定发到「教程分享」，正文自动生成目录，可挂资料附件"));
    modeLayout->addWidget(m_tutorialModeButton, 1);

    m_questionModeButton = new QPushButton(tr("问答"), m_modeBar);
    m_questionModeButton->setObjectName(QStringLiteral("composerSegBtn"));
    m_questionModeButton->setCheckable(true);
    m_questionModeButton->setAutoExclusive(true);
    m_questionModeButton->setCursor(Qt::PointingHandCursor);
    m_questionModeButton->setToolTip(tr("有奖问答：先支付方块赏金，回答盖楼后你采纳哪一层，赏金就发给谁"));
    modeLayout->addWidget(m_questionModeButton, 1);

    m_navigationModeButton = new QPushButton(tr("导航"), m_modeBar);
    m_navigationModeButton->setObjectName(QStringLiteral("composerSegBtn"));
    m_navigationModeButton->setCheckable(true);
    m_navigationModeButton->setAutoExclusive(true);
    m_navigationModeButton->setCursor(Qt::PointingHandCursor);
    m_navigationModeButton->setToolTip(tr("发导航：分享一个好网站或服务器地址，点开就能一键直达"));
    modeLayout->addWidget(m_navigationModeButton, 1);

    connect(m_postModeButton, &QPushButton::clicked, this,
            [this]() { setMode(Mode::Post); });
    connect(m_resourceModeButton, &QPushButton::clicked, this,
            [this]() { setMode(Mode::Resource); });
    connect(m_tutorialModeButton, &QPushButton::clicked, this,
            [this]() { setMode(Mode::Tutorial); });
    connect(m_questionModeButton, &QPushButton::clicked, this,
            [this]() { setMode(Mode::Question); });
    connect(m_navigationModeButton, &QPushButton::clicked, this,
            [this]() { setMode(Mode::Navigation); });
    formLayout->addWidget(m_modeBar);

    auto *formCard = ForumKit::makeCard(m_formHost);
    auto *cardLayout = new QVBoxLayout(formCard);
    cardLayout->setContentsMargins(20, 16, 20, 16);
    cardLayout->setSpacing(8);

    m_formTitleLabel = ForumKit::makeSectionTitle(formCard, tr("发表新主题"));
    cardLayout->addWidget(m_formTitleLabel);

    // ── 板块行（帖子模式）：发帖只做交流讨论，「插件与开发」也一样 ──
    m_boardRow = new QWidget(formCard);
    m_boardRow->setAttribute(Qt::WA_StyledBackground, false);
    auto *boardRowLayout = new QVBoxLayout(m_boardRow);
    boardRowLayout->setContentsMargins(0, 0, 0, 0);
    boardRowLayout->setSpacing(6);
    boardRowLayout->addWidget(
        ForumKit::makeMuted(m_boardRow, tr("板块（发帖只做交流讨论，分享插件请切到「资源」）")));
    m_boardCombo = new QComboBox(m_boardRow);
    m_boardCombo->setObjectName(QStringLiteral("forumField"));
    boardRowLayout->addWidget(m_boardCombo);
    cardLayout->addWidget(m_boardRow);

    // ── 资源分类行（资源模式）：目前只有「插件」一个分类 ──
    m_kindRow = new QWidget(formCard);
    m_kindRow->setAttribute(Qt::WA_StyledBackground, false);
    auto *kindRowLayout = new QVBoxLayout(m_kindRow);
    kindRowLayout->setContentsMargins(0, 0, 0, 0);
    kindRowLayout->setSpacing(6);
    kindRowLayout->addWidget(ForumKit::makeMuted(m_kindRow, tr("资源分类")));

    auto *kindChipsHost = new QWidget(m_kindRow);
    kindChipsHost->setAttribute(Qt::WA_StyledBackground, false);
    auto *kindChipsLayout = new QHBoxLayout(kindChipsHost);
    kindChipsLayout->setContentsMargins(0, 0, 0, 0);
    kindChipsLayout->setSpacing(8);

    // 分类清单：以后加新资源分类，往这里补一条即可（slug 与 PublishKit::ResourceKind 对齐）
    const QVector<QPair<QString, QString>> resourceKinds = {
        { QStringLiteral("mod"), tr("模组") },
        { QStringLiteral("resourcepack"), tr("资源包") },
        { QStringLiteral("shader"), tr("光影包") },
        { QStringLiteral("datapack"), tr("数据包") },
        { QStringLiteral("plugin"), tr("插件") },
        { QStringLiteral("schematic"), tr("投影") },
    };
    for (const auto &kind : resourceKinds)
    {
        auto *chip = new QPushButton(kind.second, kindChipsHost);
        chip->setObjectName(QStringLiteral("forumSortButton"));
        chip->setCheckable(true);
        chip->setAutoExclusive(true);
        chip->setCursor(Qt::PointingHandCursor);
        chip->setFixedHeight(26);
        chip->setProperty("kindSlug", kind.first);
        connect(chip, &QPushButton::clicked, this, [this, slug = kind.first]() {
            m_kindSlug = slug;
            applyMode();
        });
        kindChipsLayout->addWidget(chip);
        m_kindButtons.append(chip);
    }
    kindChipsLayout->addStretch(1);
    kindRowLayout->addWidget(kindChipsHost);

    auto *kindHint = new QLabel(
        tr("模组 / 资源包 / 光影包 / 数据包发到「资源分享」板块，和 Modrinth 一样填简介、分类、许可证与版本信息；"
           "插件帖发到「插件分享」板块、投影帖发到「投影分享」板块"),
        m_kindRow);
    kindHint->setObjectName(QStringLiteral("forumMuted"));
    kindHint->setWordWrap(true);
    kindRowLayout->addWidget(kindHint);
    cardLayout->addWidget(m_kindRow);

    // ── 导航行（导航模式）：选类型（网站 / 服务器），再填要分享的网址 ──
    m_navRow = new QWidget(formCard);
    m_navRow->setAttribute(Qt::WA_StyledBackground, false);
    auto *navRowLayout = new QVBoxLayout(m_navRow);
    navRowLayout->setContentsMargins(0, 0, 0, 0);
    navRowLayout->setSpacing(6);
    navRowLayout->addWidget(ForumKit::makeMuted(m_navRow, tr("导航类型")));

    auto *navTypeChipsHost = new QWidget(m_navRow);
    navTypeChipsHost->setAttribute(Qt::WA_StyledBackground, false);
    auto *navTypeChipsLayout = new QHBoxLayout(navTypeChipsHost);
    navTypeChipsLayout->setContentsMargins(0, 0, 0, 0);
    navTypeChipsLayout->setSpacing(8);

    // 类型清单：以后加新导航类型，往这里补一条即可（slug 与服务端 thread_navigations.kind 对齐）
    const QVector<QPair<QString, QString>> navigationKinds = {
        { QStringLiteral("website"), tr("网站") },
        { QStringLiteral("server"), tr("服务器") },
    };
    for (const auto &kind : navigationKinds)
    {
        auto *chip = new QPushButton(kind.second, navTypeChipsHost);
        chip->setObjectName(QStringLiteral("forumSortButton"));
        chip->setCheckable(true);
        chip->setAutoExclusive(true);
        chip->setCursor(Qt::PointingHandCursor);
        chip->setFixedHeight(26);
        chip->setProperty("kindSlug", kind.first);
        connect(chip, &QPushButton::clicked, this, [this, slug = kind.first]() {
            m_navKind = slug;
            applyMode();
        });
        navTypeChipsLayout->addWidget(chip);
        m_navTypeButtons.append(chip);
    }
    navTypeChipsLayout->addStretch(1);
    navRowLayout->addWidget(navTypeChipsHost);

    m_navUrlEdit = new QLineEdit(m_navRow);
    m_navUrlEdit->setObjectName(QStringLiteral("forumField"));
    m_navUrlEdit->setClearButtonEnabled(true);
    navRowLayout->addWidget(m_navUrlEdit);

    auto *navHint = new QLabel(
        tr("网站帖发到「网站导航」板块、服务器帖发到「服务器导航」板块：填好网址、标题和介绍就能发布，详情页支持一键打开与复制地址"),
        m_navRow);
    navHint->setObjectName(QStringLiteral("forumMuted"));
    navHint->setWordWrap(true);
    navRowLayout->addWidget(navHint);
    cardLayout->addWidget(m_navRow);

    // ── 赏金卡（问答模式）：发布时先从余额里托管，采纳后发给回答者 ──
    auto *bountyPanel = new QFrame(formCard);
    bountyPanel->setObjectName(QStringLiteral("forumBountyPanel"));
    m_bountyRow = bountyPanel;
    auto *bountyRowLayout = new QVBoxLayout(bountyPanel);
    bountyRowLayout->setContentsMargins(16, 14, 16, 14);
    bountyRowLayout->setSpacing(9);

    // 标题行：左边「🎁 悬赏方块」，右边当前余额小胶囊
    auto *bountyTitleRow = new QHBoxLayout();
    bountyTitleRow->setContentsMargins(0, 0, 0, 0);
    bountyTitleRow->setSpacing(8);
    auto *bountyTitle = new QLabel(tr("🎁 悬赏方块"), bountyPanel);
    bountyTitle->setObjectName(QStringLiteral("forumBountyTitle"));
    bountyTitleRow->addWidget(bountyTitle);
    bountyTitleRow->addStretch(1);
    m_bountyBalanceLabel = new QLabel(bountyPanel);
    m_bountyBalanceLabel->setObjectName(QStringLiteral("forumBountyBalance"));
    m_bountyBalanceLabel->setFixedHeight(22);
    m_bountyBalanceLabel->setAlignment(Qt::AlignCenter);
    bountyTitleRow->addWidget(m_bountyBalanceLabel);
    bountyRowLayout->addLayout(bountyTitleRow);

    auto *bountyInputRow = new QHBoxLayout();
    bountyInputRow->setContentsMargins(0, 0, 0, 0);
    bountyInputRow->setSpacing(10);
    m_bountySpin = new QSpinBox(bountyPanel);
    m_bountySpin->setObjectName(QStringLiteral("forumBountySpin"));
    m_bountySpin->setRange(kMinBounty, kMaxBounty);
    m_bountySpin->setValue(kDefaultBounty);
    m_bountySpin->setSingleStep(5);
    m_bountySpin->setSuffix(tr(" 方块"));
    // 数字输入不做上下箭头：右边那排快捷金额更好点，也不用挤两个小方块
    m_bountySpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_bountySpin->setFixedHeight(40);
    m_bountySpin->setFixedWidth(160);
    m_bountySpin->setToolTip(tr("悬赏 %1~%2 个方块").arg(kMinBounty).arg(kMaxBounty));
    bountyInputRow->addWidget(m_bountySpin);

    auto *bountyInlineHint = new QLabel(tr("发布时从余额托管，采纳后当场发给回答者"), bountyPanel);
    bountyInlineHint->setObjectName(QStringLiteral("forumMuted"));
    bountyInlineHint->setWordWrap(true);
    bountyInputRow->addWidget(bountyInlineHint, 1);
    bountyRowLayout->addLayout(bountyInputRow);

    // 快捷金额：和网页版发帖页同一排 5 / 10 / 20 / 50
    auto *bountyChipsRow = new QHBoxLayout();
    bountyChipsRow->setContentsMargins(0, 0, 0, 0);
    bountyChipsRow->setSpacing(8);
    auto *chipsLabel = new QLabel(tr("快捷"), bountyPanel);
    chipsLabel->setObjectName(QStringLiteral("forumMuted"));
    bountyChipsRow->addWidget(chipsLabel);
    for (int amount : { 5, 10, 20, 50 })
    {
        auto *chip = new QPushButton(QString::number(amount), bountyPanel);
        chip->setObjectName(QStringLiteral("forumBountyChip"));
        chip->setCheckable(true);
        chip->setAutoExclusive(true);
        chip->setCursor(Qt::PointingHandCursor);
        chip->setFixedHeight(26);
        chip->setProperty("amount", amount);
        connect(chip, &QPushButton::clicked, this, [this, amount]() {
            if (m_bountySpin)
                m_bountySpin->setValue(amount);
        });
        bountyChipsRow->addWidget(chip);
        m_bountyChips.append(chip);
    }
    bountyChipsRow->addStretch(1);
    bountyRowLayout->addLayout(bountyChipsRow);

    // 默认 10 方块对应的快捷按钮先高亮
    for (QPushButton *chip : m_bountyChips)
        chip->setChecked(chip->property("amount").toInt() == kDefaultBounty);

    m_bountyHintLabel = new QLabel(
        tr("30 天内没采纳，赏金自动发给点赞最多的回答；一层回答都没有则原路退回你的账户"),
        bountyPanel);
    m_bountyHintLabel->setObjectName(QStringLiteral("forumMuted"));
    m_bountyHintLabel->setWordWrap(true);
    bountyRowLayout->addWidget(m_bountyHintLabel);
    cardLayout->addWidget(m_bountyRow);

    connect(m_bountySpin, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int value) {
        for (QPushButton *chip : m_bountyChips)
        {
            if (chip)
                chip->setChecked(chip->property("amount").toInt() == value);
        }
        if (m_mode == Mode::Question && m_submitButton)
            m_submitButton->setText(tr("发布问答（托管 %1 方块）").arg(value));
    });

    // ── 插件附件卡片（资源模式的「插件」分类才显示） ──
    m_pluginCard = ForumKit::makeCard(formCard);
    auto *pluginLayout = new QHBoxLayout(m_pluginCard);
    pluginLayout->setContentsMargins(12, 10, 12, 10);
    pluginLayout->setSpacing(10);
    m_pluginIconLabel = new QLabel(m_pluginCard);
    m_pluginIconLabel->setFixedSize(40, 40);
    m_pluginIconLabel->setAlignment(Qt::AlignCenter);
    m_pluginIconLabel->setStyleSheet(QStringLiteral(
        "background:@BG_MUTED@;border:1px solid @BORDER@;border-radius:8px;"));
    pluginLayout->addWidget(m_pluginIconLabel);
    auto *pluginTextLayout = new QVBoxLayout();
    pluginTextLayout->setSpacing(2);
    m_pluginNameLabel = new QLabel(m_pluginCard);
    m_pluginNameLabel->setObjectName(QStringLiteral("forumStatus"));
    m_pluginNameLabel->setWordWrap(true);
    pluginTextLayout->addWidget(m_pluginNameLabel);
    m_pluginMetaLabel = new QLabel(m_pluginCard);
    m_pluginMetaLabel->setObjectName(QStringLiteral("forumStatus"));
    m_pluginMetaLabel->setWordWrap(true);
    pluginTextLayout->addWidget(m_pluginMetaLabel);
    m_pluginHintLabel = new QLabel(m_pluginCard);
    m_pluginHintLabel->setObjectName(QStringLiteral("forumStatus"));
    m_pluginHintLabel->setWordWrap(true);
    pluginTextLayout->addWidget(m_pluginHintLabel);
    pluginLayout->addLayout(pluginTextLayout, 1);
    m_pluginRemoveButton = new QPushButton(tr("移除"), m_pluginCard);
    m_pluginRemoveButton->setObjectName(QStringLiteral("forumGhostButton"));
    m_pluginRemoveButton->setCursor(Qt::PointingHandCursor);
    m_pluginRemoveButton->setFixedHeight(26);
    connect(m_pluginRemoveButton, &QPushButton::clicked, this,
            &ForumComposerPage::clearPluginAttachment);
    pluginLayout->addWidget(m_pluginRemoveButton);
    m_pluginAddButton = new QPushButton(tr("添加插件包…"), m_pluginCard);
    m_pluginAddButton->setObjectName(QStringLiteral("forumGhostButton"));
    m_pluginAddButton->setCursor(Qt::PointingHandCursor);
    m_pluginAddButton->setFixedHeight(26);
    connect(m_pluginAddButton, &QPushButton::clicked, this, &ForumComposerPage::pickPluginFile);
    pluginLayout->addWidget(m_pluginAddButton);
    m_pluginCard->setVisible(false);
    cardLayout->addWidget(m_pluginCard);

    // ── 投影附件卡片（资源模式的「投影」分类才显示） ──
    // 同一个建筑常要分维度发：主世界一份、下界一份，还能各自起名。
    m_schematicCard = ForumKit::makeCard(formCard);
    auto *schematicLayout = new QVBoxLayout(m_schematicCard);
    schematicLayout->setContentsMargins(12, 10, 12, 10);
    schematicLayout->setSpacing(8);
    m_schematicRowsLayout = new QVBoxLayout();
    m_schematicRowsLayout->setContentsMargins(0, 0, 0, 0);
    m_schematicRowsLayout->setSpacing(8);
    schematicLayout->addLayout(m_schematicRowsLayout);
    auto *schematicButtonRow = new QHBoxLayout();
    schematicButtonRow->setContentsMargins(0, 0, 0, 0);
    m_schematicHintLabel = new QLabel(m_schematicCard);
    m_schematicHintLabel->setObjectName(QStringLiteral("forumStatus"));
    m_schematicHintLabel->setWordWrap(true);
    schematicButtonRow->addWidget(m_schematicHintLabel, 1);
    m_schematicAddButton = new QPushButton(tr("添加投影文件…"), m_schematicCard);
    m_schematicAddButton->setObjectName(QStringLiteral("forumGhostButton"));
    m_schematicAddButton->setCursor(Qt::PointingHandCursor);
    m_schematicAddButton->setFixedHeight(26);
    m_schematicAddButton->setToolTip(
        tr("可一次选多份：主世界、下界等各选一个，每份都能自己起名，最多 %1 份").arg(kMaxSchematicFiles));
    connect(m_schematicAddButton, &QPushButton::clicked, this,
            &ForumComposerPage::pickSchematicFiles);
    schematicButtonRow->addWidget(m_schematicAddButton);
    schematicLayout->addLayout(schematicButtonRow);
    m_schematicCard->setVisible(false);
    cardLayout->addWidget(m_schematicCard);

    // ── 资源文件卡片（资源模式的模组 / 资源包 / 光影包 / 数据包才显示） ──
    m_resourceFileCard = ForumKit::makeCard(formCard);
    auto *resourceFileLayout = new QHBoxLayout(m_resourceFileCard);
    resourceFileLayout->setContentsMargins(12, 10, 12, 10);
    resourceFileLayout->setSpacing(10);
    auto *resourceFileIcon = new QLabel(QStringLiteral("📦"), m_resourceFileCard);
    resourceFileIcon->setFixedSize(40, 40);
    resourceFileIcon->setAlignment(Qt::AlignCenter);
    resourceFileIcon->setStyleSheet(QStringLiteral(
        "background:@BG_MUTED@;border:1px solid @BORDER@;border-radius:8px;font-size:20px;"));
    resourceFileLayout->addWidget(resourceFileIcon);
    auto *resourceFileTextLayout = new QVBoxLayout();
    resourceFileTextLayout->setSpacing(2);
    m_resourceFileNameLabel = new QLabel(m_resourceFileCard);
    m_resourceFileNameLabel->setObjectName(QStringLiteral("forumStatus"));
    m_resourceFileNameLabel->setWordWrap(true);
    resourceFileTextLayout->addWidget(m_resourceFileNameLabel);
    m_resourceFileMetaLabel = new QLabel(m_resourceFileCard);
    m_resourceFileMetaLabel->setObjectName(QStringLiteral("forumStatus"));
    m_resourceFileMetaLabel->setWordWrap(true);
    resourceFileTextLayout->addWidget(m_resourceFileMetaLabel);
    m_resourceFileHintLabel = new QLabel(m_resourceFileCard);
    m_resourceFileHintLabel->setObjectName(QStringLiteral("forumStatus"));
    m_resourceFileHintLabel->setWordWrap(true);
    resourceFileTextLayout->addWidget(m_resourceFileHintLabel);
    resourceFileLayout->addLayout(resourceFileTextLayout, 1);
    m_resourceFileRemoveButton = new QPushButton(tr("移除"), m_resourceFileCard);
    m_resourceFileRemoveButton->setObjectName(QStringLiteral("forumGhostButton"));
    m_resourceFileRemoveButton->setCursor(Qt::PointingHandCursor);
    m_resourceFileRemoveButton->setFixedHeight(26);
    connect(m_resourceFileRemoveButton, &QPushButton::clicked,
            this, &ForumComposerPage::clearResourceFile);
    resourceFileLayout->addWidget(m_resourceFileRemoveButton);
    m_resourceFileAddButton = new QPushButton(tr("选择文件…"), m_resourceFileCard);
    m_resourceFileAddButton->setObjectName(QStringLiteral("forumGhostButton"));
    m_resourceFileAddButton->setCursor(Qt::PointingHandCursor);
    m_resourceFileAddButton->setFixedHeight(26);
    connect(m_resourceFileAddButton, &QPushButton::clicked,
            this, &ForumComposerPage::pickResourceFile);
    resourceFileLayout->addWidget(m_resourceFileAddButton);
    m_resourceFileCard->setVisible(false);
    cardLayout->addWidget(m_resourceFileCard);

    // ── 资源信息卡片：字段与 Modrinth 的项目 + 版本对齐 ──
    m_resourceMetaCard = ForumKit::makeCard(formCard);
    auto *metaLayout = new QVBoxLayout(m_resourceMetaCard);
    metaLayout->setContentsMargins(12, 10, 12, 10);
    metaLayout->setSpacing(8);
    auto *metaTitle = new QLabel(tr("资源信息"), m_resourceMetaCard);
    metaTitle->setObjectName(QStringLiteral("forumSectionTitle"));
    metaLayout->addWidget(metaTitle);

    m_resourceSummaryEdit = new QLineEdit(m_resourceMetaCard);
    m_resourceSummaryEdit->setObjectName(QStringLiteral("forumField"));
    m_resourceSummaryEdit->setPlaceholderText(tr("一句话简介，资源列表卡片上会显示（可空）"));
    m_resourceSummaryEdit->setMaxLength(200);
    metaLayout->addWidget(m_resourceSummaryEdit);

    auto *metaRow1 = new QHBoxLayout();
    metaRow1->setContentsMargins(0, 0, 0, 0);
    metaRow1->setSpacing(8);
    m_resourceCategoriesEdit = new QLineEdit(m_resourceMetaCard);
    m_resourceCategoriesEdit->setObjectName(QStringLiteral("forumField"));
    m_resourceCategoriesEdit->setPlaceholderText(tr("分类，用逗号分隔，如：冒险, 装饰（最多 8 个）"));
    metaRow1->addWidget(m_resourceCategoriesEdit, 1);
    m_resourceLicenseEdit = new QLineEdit(m_resourceMetaCard);
    m_resourceLicenseEdit->setObjectName(QStringLiteral("forumField"));
    m_resourceLicenseEdit->setPlaceholderText(tr("许可证，如 MIT（可空）"));
    m_resourceLicenseEdit->setMaxLength(40);
    metaRow1->addWidget(m_resourceLicenseEdit, 1);
    metaLayout->addLayout(metaRow1);

    auto *versionRow = new QHBoxLayout();
    versionRow->setContentsMargins(0, 0, 0, 0);
    versionRow->setSpacing(8);
    m_resourceVersionEdit = new QLineEdit(m_resourceMetaCard);
    m_resourceVersionEdit->setObjectName(QStringLiteral("forumField"));
    m_resourceVersionEdit->setPlaceholderText(tr("版本号，如 1.2.0（必填）"));
    m_resourceVersionEdit->setMaxLength(40);
    versionRow->addWidget(m_resourceVersionEdit, 1);
    m_resourceReleaseTypeCombo = new QComboBox(m_resourceMetaCard);
    m_resourceReleaseTypeCombo->setObjectName(QStringLiteral("forumField"));
    m_resourceReleaseTypeCombo->addItem(tr("正式版"), QStringLiteral("release"));
    m_resourceReleaseTypeCombo->addItem(tr("测试版"), QStringLiteral("beta"));
    m_resourceReleaseTypeCombo->addItem(tr("快照 / Alpha"), QStringLiteral("alpha"));
    m_resourceReleaseTypeCombo->setFixedHeight(36);
    versionRow->addWidget(m_resourceReleaseTypeCombo);
    metaLayout->addLayout(versionRow);

    m_resourceGameVersionsEdit = new QLineEdit(m_resourceMetaCard);
    m_resourceGameVersionsEdit->setObjectName(QStringLiteral("forumField"));
    m_resourceGameVersionsEdit->setPlaceholderText(
        tr("支持的游戏版本，用逗号分隔，如：1.20.1, 1.21（可空 = 不限）"));
    metaLayout->addWidget(m_resourceGameVersionsEdit);

    m_resourceLoaderRow = new QWidget(m_resourceMetaCard);
    m_resourceLoaderRow->setAttribute(Qt::WA_StyledBackground, false);
    auto *loaderRow = new QHBoxLayout(m_resourceLoaderRow);
    loaderRow->setContentsMargins(0, 0, 0, 0);
    m_resourceLoadersEdit = new QLineEdit(m_resourceLoaderRow);
    m_resourceLoadersEdit->setObjectName(QStringLiteral("forumField"));
    m_resourceLoadersEdit->setPlaceholderText(
        tr("支持的加载器，用逗号分隔，如：fabric, forge（可空 = 不限）"));
    loaderRow->addWidget(m_resourceLoadersEdit, 1);
    metaLayout->addWidget(m_resourceLoaderRow);

    m_resourceChangelogEdit = new QPlainTextEdit(m_resourceMetaCard);
    m_resourceChangelogEdit->setObjectName(QStringLiteral("forumField"));
    m_resourceChangelogEdit->setPlaceholderText(tr("这个版本的更新日志（可空，支持 Markdown）"));
    m_resourceChangelogEdit->setFixedHeight(72);
    metaLayout->addWidget(m_resourceChangelogEdit);

    // 图标：列表卡片与详情页都用它，不传就用版块渐变占位
    m_resourceIconRow = new QWidget(m_resourceMetaCard);
    m_resourceIconRow->setAttribute(Qt::WA_StyledBackground, false);
    auto *iconLayout = new QHBoxLayout(m_resourceIconRow);
    iconLayout->setContentsMargins(0, 0, 0, 0);
    iconLayout->setSpacing(10);
    m_resourceIconPreview = new QLabel(m_resourceIconRow);
    m_resourceIconPreview->setFixedSize(48, 48);
    m_resourceIconPreview->setAlignment(Qt::AlignCenter);
    m_resourceIconPreview->setStyleSheet(QStringLiteral(
        "background:@BG_MUTED@;border:1px solid @BORDER@;border-radius:8px;color:@TEXT_MUTED@;"));
    m_resourceIconPreview->setText(tr("图标"));
    iconLayout->addWidget(m_resourceIconPreview);
    m_resourceIconHint = new QLabel(tr("资源图标（可空，建议正方形 PNG / JPG）"), m_resourceIconRow);
    m_resourceIconHint->setObjectName(QStringLiteral("forumMuted"));
    m_resourceIconHint->setWordWrap(true);
    iconLayout->addWidget(m_resourceIconHint, 1);
    m_resourceIconPickButton = new QPushButton(tr("选择图标…"), m_resourceIconRow);
    m_resourceIconPickButton->setObjectName(QStringLiteral("forumGhostButton"));
    m_resourceIconPickButton->setCursor(Qt::PointingHandCursor);
    m_resourceIconPickButton->setFixedHeight(26);
    connect(m_resourceIconPickButton, &QPushButton::clicked,
            this, &ForumComposerPage::pickResourceIcon);
    iconLayout->addWidget(m_resourceIconPickButton);
    m_resourceIconClearButton = new QPushButton(tr("清除"), m_resourceIconRow);
    m_resourceIconClearButton->setObjectName(QStringLiteral("forumGhostButton"));
    m_resourceIconClearButton->setCursor(Qt::PointingHandCursor);
    m_resourceIconClearButton->setFixedHeight(26);
    connect(m_resourceIconClearButton, &QPushButton::clicked,
            this, &ForumComposerPage::clearResourceIcon);
    iconLayout->addWidget(m_resourceIconClearButton);
    metaLayout->addWidget(m_resourceIconRow);

    auto *metaHint = new QLabel(
        tr("发布后会出现在「资源分享」板块，游戏里的「资源」页切到「方块盒子」源就能搜到、一键下载"),
        m_resourceMetaCard);
    metaHint->setObjectName(QStringLiteral("forumMuted"));
    metaHint->setWordWrap(true);
    metaLayout->addWidget(metaHint);
    m_resourceMetaCard->setVisible(false);
    cardLayout->addWidget(m_resourceMetaCard);

    // ── 资料附件卡片（教程模式才显示）：pdf / 压缩包等，一帖最多 10 个 ──
    m_attachmentCard = ForumKit::makeCard(formCard);
    auto *attachmentLayout = new QVBoxLayout(m_attachmentCard);
    attachmentLayout->setContentsMargins(12, 10, 12, 10);
    attachmentLayout->setSpacing(6);
    m_attachmentRowsLayout = new QVBoxLayout();
    m_attachmentRowsLayout->setContentsMargins(0, 0, 0, 0);
    m_attachmentRowsLayout->setSpacing(4);
    attachmentLayout->addLayout(m_attachmentRowsLayout);
    auto *attachmentButtonRow = new QHBoxLayout();
    attachmentButtonRow->setContentsMargins(0, 0, 0, 0);
    m_attachmentHintLabel = new QLabel(m_attachmentCard);
    m_attachmentHintLabel->setObjectName(QStringLiteral("forumStatus"));
    m_attachmentHintLabel->setWordWrap(true);
    attachmentButtonRow->addWidget(m_attachmentHintLabel, 1);
    m_attachmentAddButton = new QPushButton(tr("添加附件…"), m_attachmentCard);
    m_attachmentAddButton->setObjectName(QStringLiteral("forumGhostButton"));
    m_attachmentAddButton->setCursor(Qt::PointingHandCursor);
    m_attachmentAddButton->setFixedHeight(26);
    m_attachmentAddButton->setToolTip(
        tr("支持 PDF、压缩包、TXT / MD / JSON / CSV / 日志等文件，单个最大 50 MB，最多 10 个"));
    connect(m_attachmentAddButton, &QPushButton::clicked, this,
            &ForumComposerPage::pickTutorialAttachments);
    attachmentButtonRow->addWidget(m_attachmentAddButton);
    attachmentLayout->addLayout(attachmentButtonRow);
    m_attachmentCard->setVisible(false);
    cardLayout->addWidget(m_attachmentCard);

    // ── 相关链接行（资源模式才显示）：绑官网 / GitHub 仓库 / 反馈等入口 ──
    m_linksRow = new QWidget(formCard);
    m_linksRow->setAttribute(Qt::WA_StyledBackground, false);
    auto *linksLayout = new QVBoxLayout(m_linksRow);
    linksLayout->setContentsMargins(0, 0, 0, 0);
    linksLayout->setSpacing(6);
    linksLayout->addWidget(ForumKit::makeMuted(m_linksRow, tr("相关链接")));
    m_linksEditor = new ForumLinkRowsEditor(m_linksRow);
    linksLayout->addWidget(m_linksEditor);
    cardLayout->addWidget(m_linksRow);

    // ── 作品来源行（资源模式才显示）：原创 / 转载二选一，转载要交代出处 ──
    m_sourceRow = new QWidget(formCard);
    m_sourceRow->setAttribute(Qt::WA_StyledBackground, false);
    auto *sourceLayout = new QVBoxLayout(m_sourceRow);
    sourceLayout->setContentsMargins(0, 0, 0, 0);
    sourceLayout->setSpacing(6);
    sourceLayout->addWidget(ForumKit::makeMuted(m_sourceRow, tr("作品来源")));

    auto *sourceChipsRow = new QWidget(m_sourceRow);
    sourceChipsRow->setAttribute(Qt::WA_StyledBackground, false);
    auto *sourceChipsLayout = new QHBoxLayout(sourceChipsRow);
    sourceChipsLayout->setContentsMargins(0, 0, 0, 0);
    sourceChipsLayout->setSpacing(8);
    m_originalSourceButton = new QPushButton(tr("原创"), sourceChipsRow);
    m_originalSourceButton->setObjectName(QStringLiteral("forumSortButton"));
    m_originalSourceButton->setCheckable(true);
    m_originalSourceButton->setAutoExclusive(true);
    m_originalSourceButton->setChecked(true);
    m_originalSourceButton->setCursor(Qt::PointingHandCursor);
    m_originalSourceButton->setFixedHeight(26);
    m_originalSourceButton->setToolTip(tr("自己制作的作品"));
    connect(m_originalSourceButton, &QPushButton::clicked, this,
            &ForumComposerPage::updateRepostFields);
    sourceChipsLayout->addWidget(m_originalSourceButton);
    m_repostSourceButton = new QPushButton(tr("转载"), sourceChipsRow);
    m_repostSourceButton->setObjectName(QStringLiteral("forumSortButton"));
    m_repostSourceButton->setCheckable(true);
    m_repostSourceButton->setAutoExclusive(true);
    m_repostSourceButton->setCursor(Qt::PointingHandCursor);
    m_repostSourceButton->setFixedHeight(26);
    m_repostSourceButton->setToolTip(tr("分享别人做的作品：要填原作品链接和转载说明"));
    connect(m_repostSourceButton, &QPushButton::clicked, this,
            &ForumComposerPage::updateRepostFields);
    sourceChipsLayout->addWidget(m_repostSourceButton);
    sourceChipsLayout->addStretch(1);
    sourceLayout->addWidget(sourceChipsRow);

    // 转载的两栏：默认收起，点「转载」才展开
    m_repostFields = new QWidget(m_sourceRow);
    m_repostFields->setAttribute(Qt::WA_StyledBackground, false);
    auto *repostLayout = new QVBoxLayout(m_repostFields);
    repostLayout->setContentsMargins(0, 0, 0, 0);
    repostLayout->setSpacing(6);
    m_repostUrlEdit = new QLineEdit(m_repostFields);
    m_repostUrlEdit->setObjectName(QStringLiteral("forumField"));
    m_repostUrlEdit->setMaxLength(500);
    m_repostUrlEdit->setPlaceholderText(tr("原作品链接（http:// 或 https:// 开头，必填）"));
    repostLayout->addWidget(m_repostUrlEdit);
    m_repostNoteEdit = new QLineEdit(m_repostFields);
    m_repostNoteEdit->setObjectName(QStringLiteral("forumField"));
    m_repostNoteEdit->setMaxLength(300);
    m_repostNoteEdit->setPlaceholderText(tr("转载说明：原作者、来源或授权情况（必填）"));
    repostLayout->addWidget(m_repostNoteEdit);
    m_repostFields->setVisible(false);
    sourceLayout->addWidget(m_repostFields);
    cardLayout->addWidget(m_sourceRow);

    // ── 轮播图卡片（资源 / 导航模式才显示）：图片或 B 站视频，展示在帖子顶部 ──
    m_carouselCard = ForumKit::makeCard(formCard);
    auto *carouselLayout = new QVBoxLayout(m_carouselCard);
    carouselLayout->setContentsMargins(12, 10, 12, 10);
    carouselLayout->setSpacing(6);
    carouselLayout->addWidget(ForumKit::makeMuted(m_carouselCard, tr("轮播图")));
    m_carouselEditor = new ForumCarouselEditor(m_carouselCard);
    carouselLayout->addWidget(m_carouselEditor);
    cardLayout->addWidget(m_carouselCard);

    // ── 封面卡片（教程 / 资源 / 导航模式才显示）：板块瀑布流里的展示图 ──
    // 只上传一张小图，板块列表按封面排瀑布流；配了 CDN 时列表直接向 CDN 取图
    m_coverCard = ForumKit::makeCard(formCard);
    auto *coverLayout = new QVBoxLayout(m_coverCard);
    coverLayout->setContentsMargins(12, 10, 12, 10);
    coverLayout->setSpacing(8);
    coverLayout->addWidget(ForumKit::makeMuted(m_coverCard, tr("封面（板块瀑布流里展示的图）")));

    auto *coverBody = new QHBoxLayout();
    coverBody->setContentsMargins(0, 0, 0, 0);
    coverBody->setSpacing(12);

    m_coverPreviewLabel = new QLabel(m_coverCard);
    m_coverPreviewLabel->setObjectName(QStringLiteral("forumCoverPreview"));
    m_coverPreviewLabel->setFixedSize(192, 108);
    m_coverPreviewLabel->setAlignment(Qt::AlignCenter);
    m_coverPreviewLabel->setText(tr("还没选封面"));
    m_coverPreviewLabel->setStyleSheet(StyleKit::resolve(QStringLiteral(
        "QLabel#forumCoverPreview{background:@BG_MUTED@;border:1px solid @BORDER@;"
        "border-radius:10px;color:@TEXT_MUTED@;font-size:12px;}")));
    coverBody->addWidget(m_coverPreviewLabel, 0, Qt::AlignTop);

    auto *coverSide = new QVBoxLayout();
    coverSide->setContentsMargins(0, 0, 0, 0);
    coverSide->setSpacing(6);
    m_coverPickButton = new QPushButton(tr("选择图片…"), m_coverCard);
    m_coverPickButton->setObjectName(QStringLiteral("forumGhostButton"));
    m_coverPickButton->setCursor(Qt::PointingHandCursor);
    m_coverPickButton->setFixedHeight(28);
    connect(m_coverPickButton, &QPushButton::clicked, this, &ForumComposerPage::pickCoverImage);
    coverSide->addWidget(m_coverPickButton, 0, Qt::AlignLeft);
    m_coverClearButton = new QPushButton(tr("移除封面"), m_coverCard);
    m_coverClearButton->setObjectName(QStringLiteral("forumGhostButton"));
    m_coverClearButton->setCursor(Qt::PointingHandCursor);
    m_coverClearButton->setFixedHeight(28);
    m_coverClearButton->setVisible(false);
    connect(m_coverClearButton, &QPushButton::clicked, this, &ForumComposerPage::clearCover);
    coverSide->addWidget(m_coverClearButton, 0, Qt::AlignLeft);
    m_coverHintLabel = ForumKit::makeMuted(
        m_coverCard, tr("建议 16:9 横图。会自动压成小图走 CDN，不占服务器流量；不选就显示类型渐变封面。"));
    coverSide->addWidget(m_coverHintLabel, 1);
    coverBody->addLayout(coverSide, 1);
    coverLayout->addLayout(coverBody);
    cardLayout->addWidget(m_coverCard);

    // 标题
    cardLayout->addWidget(ForumKit::makeMuted(formCard, tr("标题（2–80 字，写清现象更容易被解答）")));
    m_titleEdit = new QLineEdit(formCard);
    m_titleEdit->setObjectName(QStringLiteral("forumField"));
    m_titleEdit->setMaxLength(kTitleLimit);
    m_titleEdit->setPlaceholderText(tr("例如：1.20.4 启动报 Java 找不到"));
    cardLayout->addWidget(m_titleEdit);

    // 标签：胶囊式输入，支持推荐标签和常用标签一键添加
    m_tagsEditor = new ForumTagEditor(formCard);
    m_tagsEditor->setMaxTags(kMaxTags);
    m_tagsEditor->setMaxTagLength(kMaxTagLength);
    cardLayout->addWidget(m_tagsEditor);

    // ── 作品合集（可选）：同一系列的作品（插件 / 投影 / 教程 / 帖子…）归到一起 ──
    // 下拉里三个来源：不加入、我已有的合集、新建合集；新建时再露出命名框。
    // 合集是可选信息，拉列表失败也不耽误发布，下拉里只剩「不加入 / 新建」两项。
    m_collectionRow = new QWidget(formCard);
    m_collectionRow->setAttribute(Qt::WA_StyledBackground, false);
    auto *collectionLayout = new QVBoxLayout(m_collectionRow);
    collectionLayout->setContentsMargins(0, 0, 0, 0);
    collectionLayout->setSpacing(6);
    collectionLayout->addWidget(
        ForumKit::makeMuted(m_collectionRow, tr("作品合集（可选，把同一系列的作品归到一起）")));

    auto *collectionInputRow = new QHBoxLayout();
    collectionInputRow->setContentsMargins(0, 0, 0, 0);
    collectionInputRow->setSpacing(8);
    m_collectionCombo = new QComboBox(m_collectionRow);
    m_collectionCombo->setObjectName(QStringLiteral("forumField"));
    m_collectionCombo->setFixedHeight(36);
    m_collectionCombo->addItem(tr("不加入合集"), 0);
    m_collectionCombo->addItem(tr("＋ 新建合集…"), -1);
    collectionInputRow->addWidget(m_collectionCombo, 1);

    m_collectionTitleEdit = new QLineEdit(m_collectionRow);
    m_collectionTitleEdit->setObjectName(QStringLiteral("forumField"));
    m_collectionTitleEdit->setMaxLength(30);
    m_collectionTitleEdit->setPlaceholderText(tr("合集名字，如「红石教程系列」"));
    m_collectionTitleEdit->setFixedHeight(36);
    m_collectionTitleEdit->setVisible(false);
    collectionInputRow->addWidget(m_collectionTitleEdit, 1);
    collectionLayout->addLayout(collectionInputRow);

    auto *collectionHint = new QLabel(
        tr("合集按系列归类作品，读者看完这一件能顺着合集找到同系列的其他作品；"
           "选「新建合集…」发布时会自动建好"),
        m_collectionRow);
    collectionHint->setObjectName(QStringLiteral("forumMuted"));
    collectionHint->setWordWrap(true);
    collectionLayout->addWidget(collectionHint);
    cardLayout->addWidget(m_collectionRow);

    connect(m_collectionCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int) { updateCollectionFields(); });

    // 正文（编辑框先建出来，工具栏的格式按钮都作用在它上面）
    cardLayout->addWidget(ForumKit::makeMuted(formCard, tr("正文（支持 Markdown，可粘贴图片链接）")));

    m_contentStack = new QStackedWidget(formCard);
    m_contentEdit = new QPlainTextEdit(formCard);
    m_contentEdit->setObjectName(QStringLiteral("forumReplyEdit"));
    m_contentEdit->setPlaceholderText(tr("正文支持 Markdown：**加粗**、`代码`、> 引用、![](图片链接)"));
    m_contentEdit->setMinimumHeight(230);
    m_contentStack->addWidget(m_contentEdit);
    m_previewBrowser = new ForumPostBrowser(formCard);
    m_previewBrowser->setStyleSheet(StyleKit::resolve(QStringLiteral(
        "QTextBrowser{background:@BG_MUTED@;border:1px solid @BORDER@;"
        "border-radius:10px;padding:10px 12px;}")));
    m_contentStack->addWidget(m_previewBrowser);

    // ── Markdown 工具栏：与官网发帖框同款，格式按钮 + 预设 + 编辑/预览切换 ──
    auto *toolbar = new QWidget(formCard);
    toolbar->setAttribute(Qt::WA_StyledBackground, false);
    auto *toolLayout = new QHBoxLayout(toolbar);
    toolLayout->setContentsMargins(0, 0, 0, 0);
    toolLayout->setSpacing(2);
    auto addMdButton = [this, toolbar, toolLayout](const QString &text, const QString &tip,
                                                   const QString &command) {
        auto *button = new QPushButton(text, toolbar);
        button->setObjectName(QStringLiteral("forumMdButton"));
        button->setToolTip(tip);
        button->setFixedHeight(26);
        button->setCursor(Qt::PointingHandCursor);
        connect(button, &QPushButton::clicked, toolbar,
                [this, command]() { runMdCommand(command); });
        toolLayout->addWidget(button);
        return button;
    };

    auto *boldButton = addMdButton(QStringLiteral("B"), tr("加粗（Ctrl+B）"), QStringLiteral("bold"));
    QFont boldFont = boldButton->font();
    boldFont.setBold(true);
    boldButton->setFont(boldFont);
    auto *italicButton = addMdButton(QStringLiteral("I"), tr("斜体（Ctrl+I）"), QStringLiteral("italic"));
    QFont italicFont = italicButton->font();
    italicFont.setItalic(true);
    italicButton->setFont(italicFont);
    auto *strikeButton = addMdButton(QStringLiteral("S"), tr("删除线"), QStringLiteral("strike"));
    QFont strikeFont = strikeButton->font();
    strikeFont.setStrikeOut(true);
    strikeButton->setFont(strikeFont);
    addMdButton(QStringLiteral("H"), tr("标题"), QStringLiteral("heading"));
    addMdButton(QStringLiteral("❝"), tr("引用"), QStringLiteral("quote"));

    QFont monoFont;
    monoFont.setFamily(QStringLiteral("Consolas"));
    monoFont.setStyleHint(QFont::Monospace);
    auto *inlineCodeButton =
        addMdButton(QStringLiteral("</>"), tr("行内代码"), QStringLiteral("code"));
    inlineCodeButton->setFont(monoFont);
    auto *codeBlockButton =
        addMdButton(QStringLiteral("{}"), tr("代码块"), QStringLiteral("codeblock"));
    codeBlockButton->setFont(monoFont);

    addMdButton(QStringLiteral("• 列表"), tr("无序列表"), QStringLiteral("ul"));
    addMdButton(QStringLiteral("1. 编号"), tr("有序列表"), QStringLiteral("ol"));
    addMdButton(tr("链接"), tr("插入链接（Ctrl+K）"), QStringLiteral("link"));
    m_imageButton = addMdButton(tr("图片"), tr("上传图片到论坛图床，插进正文"), QStringLiteral("image"));
    addMdButton(tr("▶ 折叠"), tr("插入折叠块：点标题展开查看的内容"), QStringLiteral("fold"));
    addMdButton(tr("表格"), tr("插入表格"), QStringLiteral("table"));
    addMdButton(tr("导图"), tr("插入思维导图（缩进列表排成树）"), QStringLiteral("mindmap"));

    toolLayout->addSpacing(6);
    m_presetButton = new QPushButton(tr("预设…"), toolbar);
    m_presetButton->setObjectName(QStringLiteral("forumGhostButton"));
    m_presetButton->setCursor(Qt::PointingHandCursor);
    m_presetButton->setFixedHeight(26);
    m_presetButton->setToolTip(tr("插入常用的 Markdown 正文模板"));
    connect(m_presetButton, &QPushButton::clicked, this, &ForumComposerPage::showPresetMenu);
    toolLayout->addWidget(m_presetButton);
    toolLayout->addStretch(1);

    // 编辑 / 预览分段切换：预览态把正文渲染成发出去之后的真实排版
    m_editModeButton = new QPushButton(tr("编辑"), toolbar);
    m_editModeButton->setObjectName(QStringLiteral("forumSortButton"));
    m_editModeButton->setCheckable(true);
    m_editModeButton->setAutoExclusive(true);
    m_editModeButton->setChecked(true);
    m_editModeButton->setCursor(Qt::PointingHandCursor);
    m_editModeButton->setFixedHeight(26);
    connect(m_editModeButton, &QPushButton::clicked, this, [this]() { setPreviewMode(false); });
    toolLayout->addWidget(m_editModeButton);
    m_previewModeButton = new QPushButton(tr("预览"), toolbar);
    m_previewModeButton->setObjectName(QStringLiteral("forumSortButton"));
    m_previewModeButton->setCheckable(true);
    m_previewModeButton->setAutoExclusive(true);
    m_previewModeButton->setCursor(Qt::PointingHandCursor);
    m_previewModeButton->setFixedHeight(26);
    connect(m_previewModeButton, &QPushButton::clicked, this, [this]() { setPreviewMode(true); });
    toolLayout->addWidget(m_previewModeButton);
    cardLayout->addWidget(toolbar);

    m_contentStack->setCurrentIndex(0);
    cardLayout->addWidget(m_contentStack);

    // 常用格式快捷键，与网页版一致；只在正文框内生效，别抢标题 / 标签框的输入
    auto *boldShortcut = new QShortcut(QKeySequence::Bold, m_contentEdit);
    boldShortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(boldShortcut, &QShortcut::activated, this,
            [this]() { runMdCommand(QStringLiteral("bold")); });
    auto *italicShortcut = new QShortcut(QKeySequence::Italic, m_contentEdit);
    italicShortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(italicShortcut, &QShortcut::activated, this,
            [this]() { runMdCommand(QStringLiteral("italic")); });
    auto *linkShortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_K), m_contentEdit);
    linkShortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(linkShortcut, &QShortcut::activated, this,
            [this]() { runMdCommand(QStringLiteral("link")); });

    formLayout->addWidget(formCard);

    // 提交行
    auto *submitCard = ForumKit::makeCard(m_formHost);
    auto *submitLayout = new QHBoxLayout(submitCard);
    submitLayout->setContentsMargins(20, 12, 20, 12);
    submitLayout->setSpacing(10);
    m_statusLabel = new QLabel(submitCard);
    m_statusLabel->setObjectName(QStringLiteral("forumStatus"));
    submitLayout->addWidget(m_statusLabel, 1);

    // 写不完可以先存草稿：下次进发布页会看到「继续编辑」的提示条
    m_draftButton = new QPushButton(tr("存草稿"), submitCard);
    m_draftButton->setObjectName(QStringLiteral("forumGhostButton"));
    m_draftButton->setCursor(Qt::PointingHandCursor);
    m_draftButton->setFixedHeight(34);
    m_draftButton->setMinimumWidth(96);
    m_draftButton->setToolTip(tr("先把现在写的内容存在本机，下次进来接着写（不会发出去）"));
    connect(m_draftButton, &QPushButton::clicked, this, [this]() { saveDraftToStore(false); });
    submitLayout->addWidget(m_draftButton);

    m_submitButton = new QPushButton(tr("发布主题"), submitCard);
    m_submitButton->setObjectName(QStringLiteral("forumPrimaryButton"));
    m_submitButton->setCursor(Qt::PointingHandCursor);
    m_submitButton->setFixedHeight(34);
    m_submitButton->setMinimumWidth(120);
    connect(m_submitButton, &QPushButton::clicked, this, &ForumComposerPage::submit);
    submitLayout->addWidget(m_submitButton);

    formLayout->addWidget(submitCard);

    formLayout->addStretch(1);
    layout->addWidget(m_formHost);

    scroll->setWidget(content);
    outer->addWidget(scroll);

    // 初始按「帖子」模式摆好：板块行可见、分类行与插件卡隐藏
    applyMode();
}

void ForumComposerPage::updateState()
{
    auto *account = ForumAccountService::instance();
    const bool loggedIn = account->isLoggedIn();
    m_formHost->setVisible(loggedIn);
    m_loginHost->setVisible(!loggedIn);

    // 登录状态变化后才可能出现表单；此时补拉板块，
    // 避免从发布中心直接进来（未登录 → 登录返回）时板块下拉框为空
    if (loggedIn && !m_boardsLoaded && m_mode == Mode::Post)
        loadBoards();

    // 合集下拉同理：登录后补拉一次，进发布页就能选到自己的合集
    if (loggedIn && m_collections.isEmpty())
        loadCollections();

    // refreshProfile 回来时顺手把赏金卡上的余额刷成最新值
    if (m_mode == Mode::Question && m_bountyBalanceLabel && loggedIn)
        m_bountyBalanceLabel->setText(tr("余额 %1 方块").arg(account->user().points));

    // 草稿按账号分开存：登录后换成这个账号的那份，换账号不会看到别人的
    ForumDraftStore::instance()->setAccount(loggedIn ? account->user().id : 0);
    refreshDraftBanner();
}

void ForumComposerPage::startNewThread(const QString &preselectSlug)
{
    m_preselectSlug = preselectSlug;
    m_mode = Mode::Post;
    resetForm();
    applyMode();
    updateState();

    if (m_formHost->isVisible())
    {
        // 已登录进来时 updateState 会补拉板块；这里只负责再次套用预选板块
        if (m_boardsLoaded)
            loadBoards();
        m_titleEdit->setFocus();
    }
}

void ForumComposerPage::startNewResource(const QString &kindSlug)
{
    m_preselectSlug.clear();
    m_kindSlug = kindSlug.isEmpty() ? QStringLiteral("plugin") : kindSlug;
    m_mode = Mode::Resource;
    resetForm();
    applyMode();
    updateState();

    if (m_formHost->isVisible())
        m_titleEdit->setFocus();
}

void ForumComposerPage::startNewTutorial()
{
    m_preselectSlug.clear();
    m_mode = Mode::Tutorial;
    resetForm();
    applyMode();
    updateState();

    if (m_formHost->isVisible())
        m_titleEdit->setFocus();
}

void ForumComposerPage::startNewQuestion()
{
    m_preselectSlug.clear();
    m_mode = Mode::Question;
    resetForm();
    applyMode();
    updateState();

    // 余额以服务端为准：发过赏金之后本地缓存的余额会偏大，先拉一次最新的
    ForumAccountService::instance()->refreshProfile();

    if (m_formHost->isVisible())
        m_titleEdit->setFocus();
}

void ForumComposerPage::startNewNavigation()
{
    m_preselectSlug.clear();
    m_mode = Mode::Navigation;
    resetForm();
    applyMode();
    updateState();

    if (m_formHost->isVisible())
    {
        // 网址是导航帖的主角，进来先落到网址输入框上
        if (m_navUrlEdit)
            m_navUrlEdit->setFocus();
        else if (m_titleEdit)
            m_titleEdit->setFocus();
    }
}

void ForumComposerPage::startNewNavigation(const QString &kindSlug, const QString &url,
                                           const QString &title, const QString &content,
                                           const QStringList &tags)
{
    // 先切到导航模式（resetForm 会把类型复位成网站），再按调用方给的预填
    startNewNavigation();

    m_navKind = (kindSlug == QLatin1String("website")) ? QStringLiteral("website")
                                                       : QStringLiteral("server");
    // 类型胶囊的选中态与网址提示跟着类型走
    for (QPushButton *chip : m_navTypeButtons)
    {
        if (chip)
            chip->setChecked(chip->property("kindSlug").toString() == m_navKind);
    }
    if (m_navUrlEdit)
    {
        m_navUrlEdit->setText(url);
        m_navUrlEdit->setPlaceholderText(
            m_navKind == QLatin1String("server")
                ? tr("填别人能连上的地址，如 play.example.com:25565 或 1.2.3.4:25565")
                : tr("https://example.com"));
    }
    if (m_titleEdit && !title.isEmpty())
        m_titleEdit->setText(title);
    if (m_contentEdit && !content.isEmpty())
        m_contentEdit->setPlainText(content);
    if (m_tagsEditor && !tags.isEmpty())
        m_tagsEditor->setTags(tags);

    // 预填好之后把焦点落到提交按钮上，用户看一眼就能发
    if (m_formHost->isVisible() && m_submitButton)
        m_submitButton->setFocus();
}

void ForumComposerPage::setMode(Mode mode)
{
    m_mode = mode;
    // 从资源切回帖子时才需要板块列表；资源 / 教程 / 问答 / 导航模式不看板块
    if (m_mode == Mode::Post && !m_boardsLoaded)
        loadBoards();
    // 进问答模式顺手刷新一次账户资料，赏金卡上显示的余额才不会是上次登录时的旧数
    if (m_mode == Mode::Question)
        ForumAccountService::instance()->refreshProfile();
    applyMode();
}

void ForumComposerPage::setRustEdition(bool rust)
{
    if (m_rustEdition == rust)
        return;
    m_rustEdition = rust;
    applyMode();
}

void ForumComposerPage::applyMode()
{
    const bool resourceMode = (m_mode == Mode::Resource);
    const bool tutorialMode = (m_mode == Mode::Tutorial);
    const bool questionMode = (m_mode == Mode::Question);
    const bool navigationMode = (m_mode == Mode::Navigation);

    applyTagRecommendations();

    if (m_postModeButton)
        m_postModeButton->setChecked(m_mode == Mode::Post);
    if (m_resourceModeButton)
        m_resourceModeButton->setChecked(resourceMode);
    if (m_tutorialModeButton)
        m_tutorialModeButton->setChecked(tutorialMode);
    if (m_questionModeButton)
        m_questionModeButton->setChecked(questionMode);
    if (m_navigationModeButton)
        m_navigationModeButton->setChecked(navigationMode);

    if (m_boardRow)
        m_boardRow->setVisible(!resourceMode && !tutorialMode && !questionMode && !navigationMode);
    if (m_kindRow)
        m_kindRow->setVisible(resourceMode);
    if (m_sourceRow)
        m_sourceRow->setVisible(resourceMode);
    if (m_navRow)
        m_navRow->setVisible(navigationMode);
    for (QPushButton *chip : m_kindButtons)
    {
        if (chip)
        {
            const QString slug = chip->property("kindSlug").toString();
            const bool javaOnly = (slug == QLatin1String("plugin")
                                   || slug == QLatin1String("schematic"));
            chip->setVisible(!m_rustEdition || !javaOnly);
            chip->setChecked(slug == m_kindSlug);
        }
    }
    for (QPushButton *chip : m_navTypeButtons)
    {
        if (chip)
            chip->setChecked(chip->property("kindSlug").toString() == m_navKind);
    }

    // 网址输入框的占位提示按类型换：网站补协议，服务器填地址就行
    if (m_navUrlEdit)
    {
        m_navUrlEdit->setPlaceholderText(
            m_navKind == QLatin1String("server")
                ? tr("服务器地址，例如 mc.example.com 或 123.45.67.89:25565")
                : tr("网址，例如 https://www.example.com"));
    }

    const bool pluginKind = m_kindSlug == QLatin1String("plugin");
    const bool schematicKind = m_kindSlug == QLatin1String("schematic");
    const bool forumResourceKind = isForumResourceKind();
    if (m_pluginCard)
        m_pluginCard->setVisible(resourceMode && pluginKind);
    if (m_schematicCard)
        m_schematicCard->setVisible(resourceMode && schematicKind);
    if (m_resourceFileCard)
        m_resourceFileCard->setVisible(resourceMode && forumResourceKind);
    if (m_resourceMetaCard)
        m_resourceMetaCard->setVisible(resourceMode && forumResourceKind);
    if (m_resourceLoaderRow)
        m_resourceLoaderRow->setVisible(forumResourceKind && m_kindSlug == QLatin1String("mod")
                                        && !m_rustEdition);
    if (m_resourceGameVersionsEdit)
    {
        m_resourceGameVersionsEdit->setPlaceholderText(
            m_rustEdition
                ? tr("支持的游戏版本，用逗号分隔，如：26.3（Horizon 版本，可空 = 不限）")
                : tr("支持的游戏版本，用逗号分隔，如：1.20.1, 1.21（可空 = 不限）"));
    }
    if (m_attachmentCard)
        m_attachmentCard->setVisible(tutorialMode);
    if (m_linksRow)
        m_linksRow->setVisible(resourceMode);
    if (m_carouselCard)
        m_carouselCard->setVisible(resourceMode || navigationMode);
    // 封面：教程 / 资源 / 导航这三类内容才有瀑布流封面
    if (m_coverCard)
        m_coverCard->setVisible(tutorialMode || resourceMode || navigationMode);
    if (m_bountyRow)
        m_bountyRow->setVisible(questionMode);

    // 赏金卡里的余额：问答模式才刷新，省得每次切 Tab 都查一次
    if (questionMode && m_bountyBalanceLabel)
    {
        const int balance = ForumAccountService::instance()->user().points;
        m_bountyBalanceLabel->setText(tr("余额 %1 方块").arg(balance));
    }

    if (m_formTitleLabel)
    {
        m_formTitleLabel->setText(questionMode ? tr("发布有奖问答")
                                   : tutorialMode ? tr("发布教程")
                                   : navigationMode ? tr("发布导航")
                                   : (resourceMode ? tr("发布资源") : tr("发表新主题")));
    }
    if (m_submitButton)
    {
        m_submitButton->setText(questionMode
                                    ? tr("发布问答（托管 %1 方块）").arg(m_bountySpin ? m_bountySpin->value() : kDefaultBounty)
                                : tutorialMode ? tr("发布教程")
                                : navigationMode ? tr("发布导航")
                                : (resourceMode ? (pluginKind ? tr("发布插件")
                                                     : schematicKind ? tr("发布投影")
                                                                     : tr("发布%1").arg(forumResourceKindName(m_kindSlug)))
                                                : tr("发布主题")));
    }
    if (m_titleEdit)
    {
        m_titleEdit->setPlaceholderText(
            questionMode ? tr("例如：1.20.4 启动报 Java 找不到，怎么解决？")
            : tutorialMode ? tr("例如：低配电脑流畅跑 1.20 的完整设置教程")
            : navigationMode ? (m_navKind == QLatin1String("server")
                                    ? tr("例如：XYZ 生存服，肝了一天值得推荐")
                                    : tr("例如：一个查合成表的好用网站"))
            : resourceMode ? (pluginKind ? tr("例如：自动整理模组的辅助插件")
                                         : schematicKind ? tr("例如：中世纪风格的小镇投影")
                                                         : tr("例如：%1 的标题与一句话卖点").arg(forumResourceKindName(m_kindSlug)))
                           : tr("例如：1.20.4 启动报 Java 找不到"));
    }

    // 资源模式下插件包是必填的，没选包时先把要求写在卡片上
    if (m_pluginHintLabel && resourceMode && !m_pluginUploading && !m_pluginUpload.isValid()
        && m_pluginHintLabel->text().isEmpty())
    {
        m_pluginHintLabel->setText(tr("发布插件必须带一个插件包（.BlockBox，最大 20 MB）"));
    }
    // 投影同理：还没添加文件时先把要求写在卡片上
    if (m_schematicHintLabel && resourceMode && m_schematics.isEmpty()
        && m_schematicHintLabel->text().isEmpty())
    {
        m_schematicHintLabel->setText(
            tr("发布投影必须至少带一份投影文件（.litematic / .schem 等，单份最大 50 MB）；"
               "主世界、下界等可以一次挂多份，各自命名"));
    }
    // 方块盒子资源：换分类时旧文件类型可能对不上，清掉重新选
    if (resourceMode && forumResourceKind)
    {
        if (m_resourceUpload.isValid() && m_resourceUpload.kind != m_kindSlug)
            clearResourceFile();
        refreshResourceFileCard();
        refreshResourceIconPreview();
    }
    // 教程模式下提示附件容量口径（附件可选，不强制）
    if (m_attachmentHintLabel && tutorialMode && m_attachmentHintLabel->text().isEmpty())
    {
        m_attachmentHintLabel->setText(
            tr("可选：教程里用到的资料包、示例文件都能挂上（单个最大 50 MB，最多 10 个）"));
    }

    // 换了发布类型（或资源分类）就换成这一类的草稿提示
    refreshDraftBanner();
}

// ── 作品合集：发布页的合集下拉 ───────────────────────────────────────────

/** 拉一次「我的合集」。合集只是可选的归类，拉失败就不显示已有合集，发布照常 */
void ForumComposerPage::loadCollections()
{
    if (m_collectionsLoading || !m_collectionCombo)
        return;
    if (!ForumAccountService::instance()->isLoggedIn())
    {
        m_collections.clear();
        rebuildCollectionCombo();
        return;
    }
    m_collectionsLoading = true;
    ForumContentService::instance()->fetchMyCollections(
        [this](const QVector<ForumCollectionInfo> &collections) {
            m_collectionsLoading = false;
            m_collections = collections;
            rebuildCollectionCombo();
        },
        [this](const QString &, int) {
            m_collectionsLoading = false;
            rebuildCollectionCombo();
        });
}

/** 按 m_collections 重铺下拉：尽量保住用户当前选中的那一项（id 或「新建」） */
void ForumComposerPage::rebuildCollectionCombo()
{
    if (!m_collectionCombo)
        return;
    const int keepData = m_collectionCombo->currentData().toInt();
    m_collectionCombo->blockSignals(true);
    m_collectionCombo->clear();
    m_collectionCombo->addItem(tr("不加入合集"), 0);
    for (const ForumCollectionInfo &collection : m_collections)
        m_collectionCombo->addItem(
            tr("%1（%2 个作品）").arg(collection.title).arg(collection.threadCount), collection.id);
    m_collectionCombo->addItem(tr("＋ 新建合集…"), -1);
    int index = 0;
    if (keepData != 0)
    {
        const int found = m_collectionCombo->findData(keepData);
        if (found >= 0)
            index = found;
    }
    m_collectionCombo->setCurrentIndex(index);
    m_collectionCombo->blockSignals(false);
    updateCollectionFields();
}

/** 下拉切到「新建合集…」时露出命名框；切回已有合集就把命名框收起来 */
void ForumComposerPage::updateCollectionFields()
{
    if (!m_collectionCombo || !m_collectionTitleEdit)
        return;
    const bool creating = m_collectionCombo->currentData().toInt() == -1;
    m_collectionTitleEdit->setVisible(creating);
    if (creating)
        m_collectionTitleEdit->setFocus();
}

/** 下拉当前选择 → 合集信息：空 = 不加入，id = 已有合集，title = 新建 */
ForumCollectionPick ForumComposerPage::currentCollection() const
{
    ForumCollectionPick pick;
    if (!m_collectionCombo)
        return pick;
    const int data = m_collectionCombo->currentData().toInt();
    if (data > 0)
    {
        pick.id = data;
    }
    else if (data == -1 && m_collectionTitleEdit)
    {
        pick.title = m_collectionTitleEdit->text().trimmed();
    }
    return pick;
}

/** 按当前来源胶囊展开或收起转载两栏：选「转载」才需要填原链接和说明 */
void ForumComposerPage::updateRepostFields()
{
    if (!m_repostFields)
        return;
    const bool repost = m_repostSourceButton && m_repostSourceButton->isChecked();
    m_repostFields->setVisible(repost);
    if (repost)
    {
        if (m_repostUrlEdit->text().trimmed().isEmpty())
            m_repostUrlEdit->setFocus();
        else
            m_repostNoteEdit->setFocus();
    }
}

void ForumComposerPage::resetForm()
{
    // 每次进发布页都重新看一遍草稿提示条，刚发布的内容也不再自动存成草稿
    m_draftHandledKey.clear();
    m_suppressAutoDraft = false;
    m_titleEdit->clear();
    m_tagsEditor->clear();
    // 合集每次重开表单都回到「不加入合集」，命名框里的旧名字也一起清掉
    if (m_collectionCombo)
    {
        m_collectionCombo->blockSignals(true);
        m_collectionCombo->setCurrentIndex(0);
        m_collectionCombo->blockSignals(false);
    }
    if (m_collectionTitleEdit)
    {
        m_collectionTitleEdit->clear();
        m_collectionTitleEdit->setVisible(false);
    }
    m_contentEdit->clear();
    m_previewBrowser->setPostMarkdown(QString());
    if (m_previewModeButton->isChecked())
        m_previewModeButton->setChecked(false);
    m_statusLabel->clear();
    m_statusLabel->setStyleSheet(QString());
    clearPluginAttachment();
    clearSchematicAttachment();
    clearResourceFile();
    clearResourceIcon();
    if (m_resourceSummaryEdit) m_resourceSummaryEdit->clear();
    if (m_resourceCategoriesEdit) m_resourceCategoriesEdit->clear();
    if (m_resourceLicenseEdit) m_resourceLicenseEdit->clear();
    if (m_resourceVersionEdit) m_resourceVersionEdit->clear();
    if (m_resourceGameVersionsEdit) m_resourceGameVersionsEdit->clear();
    if (m_resourceLoadersEdit) m_resourceLoadersEdit->clear();
    if (m_resourceReleaseTypeCombo) m_resourceReleaseTypeCombo->setCurrentIndex(0);
    if (m_resourceChangelogEdit) m_resourceChangelogEdit->clear();
    m_attachments.clear();
    m_attachmentPaths.clear();
    refreshTutorialAttachmentRows();
    if (m_attachmentHintLabel)
        m_attachmentHintLabel->clear();
    if (m_linksEditor)
        m_linksEditor->setLinks({});
    if (m_carouselEditor)
        m_carouselEditor->clear();
    clearCover();
    // 来源回到默认「原创」，转载两栏清空收起
    if (m_originalSourceButton)
        m_originalSourceButton->setChecked(true);
    if (m_repostUrlEdit)
        m_repostUrlEdit->clear();
    if (m_repostNoteEdit)
        m_repostNoteEdit->clear();
    if (m_repostFields)
        m_repostFields->setVisible(false);
    // 导航回到默认「网站」类型，网址清空
    m_navKind = QStringLiteral("website");
    if (m_navUrlEdit)
        m_navUrlEdit->clear();
    if (m_bountySpin)
        m_bountySpin->setValue(kDefaultBounty);
    if (m_bountyBalanceLabel)
        m_bountyBalanceLabel->clear();
}

void ForumComposerPage::loadBoards()
{
    m_boardCombo->clear();
    m_boardCombo->addItem(tr("正在加载板块…"));

    ForumContentService::instance()->fetchBoards(
        [this](const QVector<ForumBoard> &boards) {
            m_boards = boards;
            m_boardCombo->clear();
            int selectIndex = -1;
            for (const ForumBoard &board : boards)
            {
                // 「插件分享」「投影分享」是资源→插件/投影专用板块，「教程分享」是教程模式、
                // 「有奖问答」是问答模式、「网站导航 / 服务器导航」是导航模式的专用板块：
                // 帖子里都不提供（发帖只做讨论）
                if (board.slug == QLatin1String(kPluginShareBoardSlug)
                    || board.slug == QLatin1String(kSchematicShareBoardSlug)
                    || board.slug == QLatin1String(kResourceShareBoardSlug)
                    || board.slug == QLatin1String(kTutorialShareBoardSlug)
                    || board.slug == QLatin1String(kQuestionBoardSlug)
                    || board.slug == QLatin1String(kWebsiteNavBoardSlug)
                    || board.slug == QLatin1String(kServerNavBoardSlug))
                    continue;
                m_boardCombo->addItem(
                    QStringLiteral("%1 %2").arg(board.icon.isEmpty() ? QStringLiteral("💬")
                                                                     : board.icon,
                                               board.name),
                    board.slug);
                if (board.slug == m_preselectSlug)
                    selectIndex = m_boardCombo->count() - 1;
            }
            if (m_boardCombo->count() == 0)
                m_boardCombo->addItem(tr("综合讨论"), QStringLiteral("general"));
            if (selectIndex >= 0)
                m_boardCombo->setCurrentIndex(selectIndex);
            m_boardsLoaded = true;
        },
        [this](const QString &message, int) {
            m_boardCombo->clear();
            m_boardCombo->addItem(tr("板块加载失败，默认发到「综合讨论」"), QStringLiteral("general"));
            m_statusLabel->setText(message);
            m_statusLabel->setStyleSheet(StyleKit::resolve(QStringLiteral("color: @WARNING_TEXT@;")));
        });
}

void ForumComposerPage::loadTagSuggestions()
{
    // 已经拉过就直接用缓存；正在拉 / 拉失败也不重复请求
    if (s_popularTagsRequested)
    {
        if (m_tagsEditor)
            m_tagsEditor->setPopularTags(s_popularTags);
        return;
    }
    s_popularTagsRequested = true;

    const QPointer<ForumComposerPage> self(this);
    ForumContentService::instance()->fetchTags(
        [self](const QVector<ForumTagInfo> &tags) {
            s_popularTags.clear();
            for (const ForumTagInfo &info : tags)
                s_popularTags.append(qMakePair(info.tag, info.count));
            if (self && self->m_tagsEditor)
                self->m_tagsEditor->setPopularTags(s_popularTags);
        },
        [](const QString &, int) {
            // 热门标签只是锦上添花：失败时不缓存「已拉过」，下次打开发布页再试
            s_popularTagsRequested = false;
        });
}

void ForumComposerPage::applyTagRecommendations()
{
    if (!m_tagsEditor)
        return;

    // 标签是论坛里的数据，不跟界面语言翻译，避免同一种标签被拆成多份
    QStringList recommended;
    if (m_mode == Mode::Tutorial)
    {
        recommended = { QStringLiteral("教程"), QStringLiteral("新手"), QStringLiteral("图文"),
                        QStringLiteral("整合包") };
    }
    else if (m_mode == Mode::Resource)
    {
        if (m_kindSlug == QLatin1String("schematic"))
            recommended = { QStringLiteral("投影"), QStringLiteral("建筑"),
                            QStringLiteral("生存"), QStringLiteral("地图") };
        else if (m_kindSlug == QLatin1String("mod"))
            recommended = { QStringLiteral("模组"), QStringLiteral("冒险"),
                            QStringLiteral("科技"), QStringLiteral("装饰") };
        else if (m_kindSlug == QLatin1String("resourcepack"))
            recommended = { QStringLiteral("资源包"), QStringLiteral("材质"),
                            QStringLiteral("美化"), QStringLiteral("像素") };
        else if (m_kindSlug == QLatin1String("shader"))
            recommended = { QStringLiteral("光影"), QStringLiteral("画面"),
                            QStringLiteral("优化"), QStringLiteral("光影包") };
        else if (m_kindSlug == QLatin1String("datapack"))
            recommended = { QStringLiteral("数据包"), QStringLiteral("原版"),
                            QStringLiteral("玩法"), QStringLiteral("整合") };
        else
            recommended = { QStringLiteral("插件"), QStringLiteral("辅助"),
                            QStringLiteral("工具"), QStringLiteral("优化") };
    }
    else if (m_mode == Mode::Question)
    {
        recommended = { QStringLiteral("求助"), QStringLiteral("悬赏"),
                        QStringLiteral("报错"), QStringLiteral("整合包") };
    }
    else if (m_mode == Mode::Navigation)
    {
        if (m_navKind == QLatin1String("server"))
            recommended = { QStringLiteral("服务器"), QStringLiteral("联机"),
                            QStringLiteral("生存"), QStringLiteral("推荐") };
        else
            recommended = { QStringLiteral("网站"), QStringLiteral("工具"),
                            QStringLiteral("资源"), QStringLiteral("推荐") };
    }
    else
    {
        recommended = { QStringLiteral("求助"), QStringLiteral("联机"),
                        QStringLiteral("整合包"), QStringLiteral("客户端") };
    }
    m_tagsEditor->setRecommendedTags(recommended);
}

void ForumComposerPage::showPresetMenu()
{
    if (!m_presetButton)
        return;

    // 教程模式用教程模板（图文 / 视频 / 攻略合集），帖子模式用通用模板
    const QVector<ForumKit::MarkdownPreset> presets =
        m_mode == Mode::Tutorial ? ForumKit::tutorialPresets() : ForumKit::postPresets();
    auto *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    for (const ForumKit::MarkdownPreset &preset : presets)
    {
        menu->addAction(preset.label, this, [this, text = preset.text]() {
            // 插模板时先切回编辑态，不然用户看不到刚插进去的内容
            if (m_previewModeButton->isChecked())
                m_previewModeButton->setChecked(false);
            ForumKit::applyMarkdownPreset(m_contentEdit, text);
        });
    }
    menu->popup(m_presetButton->mapToGlobal(
        QPoint(0, m_presetButton->height() + 2)));
}

void ForumComposerPage::setPreviewMode(bool preview)
{
    if (preview)
        m_previewBrowser->setPostMarkdown(m_contentEdit->toPlainText());

    // 分段按钮跟状态走：预设 / 插图这些程序内切换也要同步高亮
    {
        QSignalBlocker editBlocker(m_editModeButton);
        QSignalBlocker previewBlocker(m_previewModeButton);
        m_editModeButton->setChecked(!preview);
        m_previewModeButton->setChecked(preview);
    }
    m_contentStack->setCurrentIndex(preview ? 1 : 0);
    if (!preview)
        m_contentEdit->setFocus();
}

void ForumComposerPage::runMdCommand(const QString &command)
{
    if (command == QLatin1String("bold"))
        ForumKit::mdWrapSelection(m_contentEdit, QStringLiteral("**"), tr("加粗文字"));
    else if (command == QLatin1String("italic"))
        ForumKit::mdWrapSelection(m_contentEdit, QStringLiteral("*"), tr("斜体文字"));
    else if (command == QLatin1String("strike"))
        ForumKit::mdWrapSelection(m_contentEdit, QStringLiteral("~~"), tr("删除文字"));
    else if (command == QLatin1String("heading"))
        ForumKit::mdToggleLines(m_contentEdit, QStringLiteral("heading"));
    else if (command == QLatin1String("quote"))
        ForumKit::mdToggleLines(m_contentEdit, QStringLiteral("quote"));
    else if (command == QLatin1String("code"))
        ForumKit::mdWrapSelection(m_contentEdit, QStringLiteral("`"), tr("代码"));
    else if (command == QLatin1String("codeblock"))
        ForumKit::mdWrapCodeBlock(m_contentEdit);
    else if (command == QLatin1String("ul"))
        ForumKit::mdToggleLines(m_contentEdit, QStringLiteral("ul"));
    else if (command == QLatin1String("ol"))
        ForumKit::mdToggleLines(m_contentEdit, QStringLiteral("ol"));
    else if (command == QLatin1String("link"))
        ForumKit::mdInsertLink(m_contentEdit);
    else if (command == QLatin1String("image"))
        pickImageToUpload();
    else if (command == QLatin1String("fold"))
        ForumKit::mdInsertText(m_contentEdit, QStringLiteral(
            "\n::: fold 标题\n点标题展开查看的内容\n:::\n"));
    else if (command == QLatin1String("table"))
        ForumKit::mdInsertText(m_contentEdit, QStringLiteral(
            "\n| 表头 1 | 表头 2 |\n| --- | --- |\n| 内容 | 内容 |\n"));
    else if (command == QLatin1String("mindmap"))
        ForumKit::mdInsertText(m_contentEdit, QStringLiteral(
            "\n```mindmap\n- 中心主题\n  - 分支 1\n  - 分支 2\n```\n"));
}

void ForumComposerPage::pickImageToUpload()
{
    const QString path = QFileDialog::getOpenFileName(
        this, tr("选择图片"), QString(),
        tr("图片 (*.png *.jpg *.jpeg *.webp *.gif)"));
    if (path.isEmpty())
        return;

    // 论坛图床限 4 MB，超了直接提醒，免得白等一次上传
    if (QFileInfo(path).size() > 4 * 1024 * 1024)
    {
        NotificationManager::showInfo(this, tr("图片超过 4 MB，先压缩一下再传"));
        return;
    }

    m_imageButton->setEnabled(false);
    m_statusLabel->setText(tr("正在上传图片…"));
    m_statusLabel->setStyleSheet(QString());
    ForumLobbyService::instance()->uploadImage(
        path,
        [this, path](const QString &url, const QString &message) {
            m_imageButton->setEnabled(true);
            m_statusLabel->clear();
            if (url.isEmpty())
            {
                NotificationManager::showInfo(
                    this, message.isEmpty() ? tr("图片没传上去，稍后再试一次") : message);
                return;
            }
            // 插图前先切回编辑态，不然看不到刚插进来的链接
            if (m_previewModeButton->isChecked())
                m_previewModeButton->setChecked(false);
            ForumKit::mdInsertText(
                m_contentEdit,
                QStringLiteral("\n![%1](%2)\n").arg(QFileInfo(path).fileName(), url));
            NotificationManager::showSuccess(this, tr("图片已插入正文"));
        });
}

void ForumComposerPage::pickCoverImage()
{
    if (m_coverUploading)
        return;
    const QString path = QFileDialog::getOpenFileName(
        this, tr("选择封面"), QString(), tr("图片 (*.png *.jpg *.jpeg *.webp *.gif)"));
    if (path.isEmpty())
        return;
    if (QFileInfo(path).size() > 4 * 1024 * 1024)
    {
        NotificationManager::showInfo(this, tr("封面超过 4 MB，先压缩一下再传"));
        return;
    }

    m_coverUploading = true;
    if (m_coverPickButton)
        m_coverPickButton->setEnabled(false);
    // 先拿本机图片顶上做预览，传好之后再换成图床地址
    const QPixmap local(path);
    if (!local.isNull() && m_coverPreviewLabel)
    {
        m_coverPreviewLabel->setText(QString());
        m_coverPreviewLabel->setPixmap(MasonryContentCard::makeCoverPixmap(local, 190, 106));
    }
    if (m_coverHintLabel)
        m_coverHintLabel->setText(tr("封面上传中…"));

    ForumLobbyService::instance()->uploadImageFull(
        path, [this](const ForumImageUpload &upload, const QString &message) {
            m_coverUploading = false;
            if (m_coverPickButton)
                m_coverPickButton->setEnabled(true);
            if (!upload.isValid())
            {
                NotificationManager::showInfo(
                    this, message.isEmpty() ? tr("封面没传上去，稍后再试一次") : message);
                if (m_coverHintLabel)
                    m_coverHintLabel->setText(
                        tr("建议 16:9 横图。会自动压成小图走 CDN，不占服务器流量；不选就显示类型渐变封面。"));
                refreshCoverPreview();
                return;
            }
            m_coverUpload = upload;
            if (m_coverHintLabel)
                m_coverHintLabel->setText(tr("封面已就绪：瀑布流只加载这张小图"));
            refreshCoverPreview();
        });
}

void ForumComposerPage::clearCover()
{
    m_coverUpload = ForumImageUpload();
    m_coverUploading = false;
    if (m_coverPickButton)
        m_coverPickButton->setEnabled(true);
    if (m_coverHintLabel)
        m_coverHintLabel->setText(
            tr("建议 16:9 横图。会自动压成小图走 CDN，不占服务器流量；不选就显示类型渐变封面。"));
    refreshCoverPreview();
}

void ForumComposerPage::refreshCoverPreview()
{
    if (!m_coverPreviewLabel)
        return;
    if (!m_coverUpload.isValid())
    {
        m_coverPreviewLabel->setPixmap(QPixmap());
        m_coverPreviewLabel->setText(tr("还没选封面"));
        if (m_coverClearButton)
            m_coverClearButton->setVisible(false);
        return;
    }
    if (m_coverClearButton)
        m_coverClearButton->setVisible(true);
    const QString path = m_coverUpload.thumb.isEmpty() ? m_coverUpload.url : m_coverUpload.thumb;
    const QString url = ForumAccountService::instance()->absoluteUrl(path);
    QPointer<QLabel> guard(m_coverPreviewLabel);
    ForumImageStore::instance()->requestImage(url, [guard](const QImage &image) {
        if (guard.isNull() || image.isNull())
            return;
        guard->setText(QString());
        guard->setPixmap(MasonryContentCard::makeCoverPixmap(QPixmap::fromImage(image), 190, 106));
    });
}

void ForumComposerPage::clearPluginAttachment()
{
    m_pluginFilePath.clear();
    m_pluginUpload = ForumPluginUpload();
    m_pluginUploading = false;
    m_pluginIconLabel->setPixmap(QPixmap());
    m_pluginIconLabel->setText(QString());
    m_pluginNameLabel->clear();
    m_pluginMetaLabel->clear();
    m_pluginHintLabel->clear();
    m_pluginAddButton->setEnabled(true);
    applyMode();
}

void ForumComposerPage::pickPluginFile()
{
    if (m_pluginUploading)
        return;
    const QString path = QFileDialog::getOpenFileName(
        this, tr("选择插件包"), QString(), QStringLiteral("BlockBox 插件 (*.BlockBox *.blockbox)"));
    if (path.isEmpty())
        return;
    startPluginUpload(path);
}

/** 选好文件后真正开始上传；恢复草稿时也从本机路径走这里，校验逻辑只写一份 */
void ForumComposerPage::startPluginUpload(const QString &path)
{
    if (m_pluginUploading || path.isEmpty())
        return;

    const QFileInfo info(path);
    if (!info.exists())
    {
        NotificationManager::showInfo(
            this, tr("插件包找不到了（%1），请重新选择").arg(info.fileName()));
        return;
    }
    if (info.size() > kMaxPluginBytes)
    {
        NotificationManager::showInfo(
            this, tr("插件包超过 20 MB，服务器不收这么大，先删减一下"));
        return;
    }

    // 本地先解析一遍：清单不合法的发帖也发不成，早些拦下来
    const PluginInfo localInfo = PluginManager::instance()->inspectPluginFile(path);
    if (!localInfo.loaded || localInfo.id.isEmpty() || localInfo.name.isEmpty())
    {
        NotificationManager::showInfo(this, tr("这不是有效的插件包：%1").arg(
            localInfo.loadError.isEmpty() ? tr("清单缺少 id 或 name") : localInfo.loadError));
        return;
    }

    clearPluginAttachment();
    m_pluginFilePath = path;
    m_pluginUploading = true;
    m_pluginNameLabel->setText(tr("%1（正在上传…）").arg(localInfo.name));
    m_pluginMetaLabel->setText(ForumKit::humanFileSize(info.size()));
    m_pluginHintLabel->setText(tr("上传完成后才能发布"));
    m_pluginAddButton->setEnabled(false);

    if (!localInfo.icon.isEmpty())
    {
        // 本地预览用包内图标（缓存到插件目录 .icons/，拿不到也不阻塞）
        const QString iconPath = PluginManager::instance()->pluginIconPath(localInfo);
        QPixmap icon(iconPath);
        if (!icon.isNull())
            m_pluginIconLabel->setPixmap(icon.scaled(40, 40, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }

    ForumContentService::instance()->uploadPluginPackage(
        path,
        [this](int percent) {
            m_pluginMetaLabel->setText(tr("正在上传 %1%").arg(percent));
        },
        [this](const ForumPluginUpload &upload) {
            m_pluginUploading = false;
            m_pluginUpload = upload;
            m_pluginAddButton->setEnabled(true);
            m_pluginNameLabel->setText(upload.name);
            m_pluginMetaLabel->setText(tr("v%1 · %2 · %3")
                                           .arg(upload.version.isEmpty() ? QStringLiteral("1.0") : upload.version,
                                                upload.author.isEmpty() ? tr("未知作者") : upload.author,
                                                ForumKit::humanFileSize(upload.fileSize)));
            m_pluginHintLabel->setText(tr("我将随主题一起发布这个插件"));
        },
        [this](const QString &message, int httpStatus) {
            m_pluginUploading = false;
            m_pluginAddButton->setEnabled(true);
            const bool wasSessionProblem =
                ForumAccountService::instance()->needsHumanCheck() ||
                (httpStatus == 401);
            if (wasSessionProblem)
            {
                // 登录态 / 人机验证问题：让上层先把账号状态弄好，附件保留等再传
                m_pluginHintLabel->setText(tr("上传被拦下，处理好账号状态后点「添加插件包…」重试"));
                NotificationManager::showInfo(this, message);
                return;
            }
            m_pluginFilePath.clear();
            m_pluginHintLabel->clear();
            NotificationManager::showInfo(this, message);
        });
}

bool ForumComposerPage::isForumResourceKind() const
{
    return m_kindSlug == QLatin1String("mod")
           || m_kindSlug == QLatin1String("resourcepack")
           || m_kindSlug == QLatin1String("shader")
           || m_kindSlug == QLatin1String("datapack");
}

void ForumComposerPage::refreshResourceFileCard()
{
    if (!m_resourceFileCard)
        return;

    // 卡片只在四种方块盒子资源分类下显示；文案跟着类型换
    const QString kindNameText = forumResourceKindName(m_kindSlug);
    if (m_resourceFileRemoveButton)
        m_resourceFileRemoveButton->setVisible(!m_resourceUploading && m_resourceUpload.isValid());
    if (m_resourceFileAddButton)
    {
        m_resourceFileAddButton->setEnabled(!m_resourceUploading);
        m_resourceFileAddButton->setText(m_resourceUploading ? tr("上传中…") : tr("选择文件…"));
    }

    if (m_resourceUploading)
    {
        m_resourceFileNameLabel->setText(
            QFileInfo(m_resourceFilePath).fileName().isEmpty() ? kindNameText
                                                               : QFileInfo(m_resourceFilePath).fileName());
        m_resourceFileMetaLabel->setText(tr("正在上传，等一下再发布"));
        m_resourceFileHintLabel->setText(m_resourceFilePath);
        return;
    }
    if (m_resourceUpload.isValid())
    {
        m_resourceFileNameLabel->setText(m_resourceUpload.fileName);
        m_resourceFileMetaLabel->setText(ForumKit::humanFileSize(m_resourceUpload.fileSize));
        m_resourceFileHintLabel->setText(tr("文件已就绪，发布时随主题一起上传"));
        return;
    }

    m_resourceFileNameLabel->setText(tr("还没有选择%1文件").arg(kindNameText));
    m_resourceFileMetaLabel->clear();
    if (m_kindSlug == QLatin1String("mod"))
        m_resourceFileHintLabel->setText(tr("发布模组必须带一个 .jar 文件（最大 300 MB）"));
    else if (m_kindSlug == QLatin1String("datapack"))
        m_resourceFileHintLabel->setText(tr("发布数据包必须带一个 .zip 文件（最大 300 MB）"));
    else
        m_resourceFileHintLabel->setText(
            tr("发布%1必须带一个 .zip 文件（最大 300 MB）").arg(kindNameText));
}

void ForumComposerPage::clearResourceFile()
{
    m_resourceFilePath.clear();
    m_resourceUpload = ForumResourceUpload();
    m_resourceUploading = false;
    refreshResourceFileCard();
}

void ForumComposerPage::pickResourceFile()
{
    if (m_resourceUploading || !isForumResourceKind())
        return;

    const QString kindNameText = forumResourceKindName(m_kindSlug);
    QString filter;
    const QString kind = m_kindSlug;
    if (kind == QLatin1String("mod"))
        filter = tr("模组文件 (*.jar)");
    else if (kind == QLatin1String("datapack"))
        filter = tr("数据包 (*.zip *.jar)");
    else
        filter = tr("压缩包 (*.zip)");

    const QString path = QFileDialog::getOpenFileName(
        this, tr("选择%1文件").arg(kindNameText), QString(), filter);
    if (path.isEmpty())
        return;
    startResourceUpload(path);
}

/** 选好文件后真正开始上传；恢复草稿时也从本机路径走这里，校验逻辑只写一份 */
void ForumComposerPage::startResourceUpload(const QString &path)
{
    if (m_resourceUploading || !isForumResourceKind() || path.isEmpty())
        return;

    const QString kind = m_kindSlug;
    const QString kindNameText = forumResourceKindName(kind);
    QStringList allowedExts;
    if (kind == QLatin1String("mod"))
        allowedExts = { QStringLiteral("jar") };
    else if (kind == QLatin1String("datapack"))
        allowedExts = { QStringLiteral("zip"), QStringLiteral("jar") };
    else
        allowedExts = { QStringLiteral("zip") };

    const QFileInfo info(path);
    if (!info.exists())
    {
        NotificationManager::showInfo(
            this, tr("%1文件找不到了（%2），请重新选择")
                      .arg(kindNameText, info.fileName()));
        return;
    }
    const QString ext = info.suffix().toLower();
    if (!allowedExts.contains(ext))
    {
        NotificationManager::showInfo(
            this, tr("%1只接受这些格式：%2")
                      .arg(kindNameText, allowedExts.join(QStringLiteral(" / "))));
        return;
    }
    if (info.size() > kMaxResourceBytes)
    {
        NotificationManager::showInfo(
            this, tr("%1文件超过 300 MB，服务器不收这么大，先删减一下").arg(kindNameText));
        return;
    }

    clearResourceFile();
    m_resourceFilePath = path;
    m_resourceUploading = true;
    refreshResourceFileCard();

    ForumContentService::instance()->uploadResourceFile(
        kind, path,
        [this](int percent) {
            if (m_resourceFileMetaLabel)
                m_resourceFileMetaLabel->setText(tr("正在上传 %1%").arg(percent));
        },
        [this, kind](const ForumResourceUpload &upload) {
            m_resourceUploading = false;
            if (m_kindSlug != kind)
            {
                // 上传期间换了分类：文件类型对不上，直接作废让用户重选
                m_resourceFilePath.clear();
                m_resourceUpload = ForumResourceUpload();
                refreshResourceFileCard();
                NotificationManager::showInfo(this, tr("资源分类换了，请重新选择对应类型的文件"));
                return;
            }
            m_resourceUpload = upload;
            refreshResourceFileCard();
        },
        [this](const QString &message, int httpStatus) {
            m_resourceUploading = false;
            m_resourceFilePath.clear();
            m_resourceUpload = ForumResourceUpload();
            refreshResourceFileCard();
            const bool wasSessionProblem =
                ForumAccountService::instance()->needsHumanCheck() || httpStatus == 401;
            if (wasSessionProblem)
                NotificationManager::showInfo(
                    this, tr("上传被拦下，处理好账号状态后重新选择文件：%1").arg(message));
            else
                NotificationManager::showInfo(this, message);
        });
}

void ForumComposerPage::pickResourceIcon()
{
    if (m_resourceIconUploading)
        return;
    const QString path = QFileDialog::getOpenFileName(
        this, tr("选择资源图标"), QString(), tr("图片 (*.png *.jpg *.jpeg *.webp *.gif)"));
    if (path.isEmpty())
        return;
    if (QFileInfo(path).size() > 4 * 1024 * 1024)
    {
        NotificationManager::showInfo(this, tr("图标超过 4 MB，先压缩一下再传"));
        return;
    }

    m_resourceIconUploading = true;
    if (m_resourceIconPickButton)
        m_resourceIconPickButton->setEnabled(false);
    if (m_resourceIconHint)
        m_resourceIconHint->setText(tr("图标上传中…"));
    const QPixmap local(path);
    if (!local.isNull() && m_resourceIconPreview)
    {
        m_resourceIconPreview->setText(QString());
        m_resourceIconPreview->setPixmap(
            local.scaled(48, 48, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation));
    }

    ForumLobbyService::instance()->uploadImageFull(
        path, [this](const ForumImageUpload &upload, const QString &message) {
            m_resourceIconUploading = false;
            if (m_resourceIconPickButton)
                m_resourceIconPickButton->setEnabled(true);
            if (!upload.isValid())
            {
                NotificationManager::showInfo(
                    this, message.isEmpty() ? tr("图标没传上去，稍后再试一次") : message);
                if (m_resourceIconHint)
                    m_resourceIconHint->setText(tr("资源图标（可空，建议正方形 PNG / JPG）"));
                refreshResourceIconPreview();
                return;
            }
            m_resourceIconUpload = upload;
            if (m_resourceIconHint)
                m_resourceIconHint->setText(tr("图标已就绪，会显示在资源列表与详情页"));
            refreshResourceIconPreview();
        });
}

void ForumComposerPage::clearResourceIcon()
{
    m_resourceIconUpload = ForumImageUpload();
    m_resourceIconUploading = false;
    if (m_resourceIconPickButton)
        m_resourceIconPickButton->setEnabled(true);
    if (m_resourceIconHint)
        m_resourceIconHint->setText(tr("资源图标（可空，建议正方形 PNG / JPG）"));
    refreshResourceIconPreview();
}

void ForumComposerPage::refreshResourceIconPreview()
{
    if (!m_resourceIconPreview)
        return;
    if (!m_resourceIconUpload.isValid())
    {
        m_resourceIconPreview->setPixmap(QPixmap());
        m_resourceIconPreview->setText(tr("图标"));
        if (m_resourceIconClearButton)
            m_resourceIconClearButton->setVisible(false);
        return;
    }
    if (m_resourceIconClearButton)
        m_resourceIconClearButton->setVisible(true);
    const QString path = m_resourceIconUpload.thumb.isEmpty() ? m_resourceIconUpload.url
                                                              : m_resourceIconUpload.thumb;
    const QString url = ForumAccountService::instance()->absoluteUrl(path);
    QPointer<QLabel> guard(m_resourceIconPreview);
    ForumImageStore::instance()->requestImage(url, [guard](const QImage &image) {
        if (guard.isNull() || image.isNull())
            return;
        guard->setText(QString());
        guard->setPixmap(QPixmap::fromImage(
            image.scaled(48, 48, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation)));
    });
}

void ForumComposerPage::clearSchematicAttachment()
{
    m_schematics.clear();
    m_schematicMetaLabels.clear();
    refreshSchematicRows();
}

bool ForumComposerPage::anySchematicUploading() const
{
    for (const SchematicEntry &entry : m_schematics)
    {
        if (entry.uploading)
            return true;
    }
    return false;
}

void ForumComposerPage::refreshSchematicRows()
{
    if (!m_schematicRowsLayout)
        return;

    // 行是按顺序铺的，重建一次的成本很小（最多 8 份）
    while (QLayoutItem *item = m_schematicRowsLayout->takeAt(0))
    {
        if (QWidget *widget = item->widget())
            widget->deleteLater();
        delete item;
    }
    m_schematicMetaLabels.clear();

    for (int index = 0; index < m_schematics.size(); ++index)
    {
        SchematicEntry &entry = m_schematics[index];

        auto *row = new QWidget(m_schematicCard);
        row->setAttribute(Qt::WA_StyledBackground, false);
        auto *rowLayout = new QVBoxLayout(row);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        rowLayout->setSpacing(3);

        auto *topRow = new QHBoxLayout();
        topRow->setContentsMargins(0, 0, 0, 0);
        topRow->setSpacing(8);
        auto *labelEdit = new QLineEdit(row);
        labelEdit->setObjectName(QStringLiteral("forumField"));
        labelEdit->setPlaceholderText(tr("给这份投影起个名字，如 主世界 / 下界"));
        labelEdit->setMaxLength(kMaxSchematicLabel);
        labelEdit->setText(entry.label);
        const int key = entry.key;
        connect(labelEdit, &QLineEdit::textEdited, this, [this, key](const QString &text) {
            for (SchematicEntry &item : m_schematics)
            {
                if (item.key == key)
                {
                    item.label = text.trimmed();
                    break;
                }
            }
        });
        topRow->addWidget(labelEdit, 1);

        auto *removeButton = new QPushButton(tr("移除"), row);
        removeButton->setObjectName(QStringLiteral("forumGhostButton"));
        removeButton->setCursor(Qt::PointingHandCursor);
        removeButton->setFixedHeight(24);
        connect(removeButton, &QPushButton::clicked, this, [this, key]() {
            removeSchematicEntry(key);
        });
        topRow->addWidget(removeButton);
        rowLayout->addLayout(topRow);

        auto *meta = new QLabel(row);
        meta->setObjectName(QStringLiteral("forumStatus"));
        meta->setWordWrap(true);
        const QFileInfo info(entry.filePath);
        QString metaText = QStringLiteral("%1 · %2")
                               .arg(info.fileName(), ForumKit::humanFileSize(info.size()));
        if (entry.uploading)
            metaText = tr("%1 · 正在上传…").arg(info.fileName());
        else if (!entry.upload.isValid())
            metaText = tr("%1 · 还没传上去").arg(info.fileName());
        meta->setText(metaText);
        rowLayout->addWidget(meta);
        m_schematicMetaLabels.insert(entry.key, meta);

        m_schematicRowsLayout->addWidget(row);
    }

    if (m_schematicHintLabel)
    {
        if (m_schematics.isEmpty())
        {
            m_schematicHintLabel->setText(
                tr("发布投影必须至少带一份投影文件（.litematic / .schem 等，单份最大 50 MB）；"
                   "主世界、下界等可以一次挂多份，各自命名"));
        }
        else
        {
            m_schematicHintLabel->setText(tr("已添加 %1/%2 份 · 下载时读者可以自己挑要哪一份")
                                              .arg(m_schematics.size())
                                              .arg(kMaxSchematicFiles));
        }
    }
    if (m_schematicAddButton)
        m_schematicAddButton->setEnabled(m_schematics.size() < kMaxSchematicFiles);
}

void ForumComposerPage::pickSchematicFiles()
{
    const int remaining = kMaxSchematicFiles - m_schematics.size();
    if (remaining <= 0)
    {
        NotificationManager::showInfo(
            this, tr("一条帖子最多挂 %1 份投影").arg(kMaxSchematicFiles));
        return;
    }

    const QStringList paths = QFileDialog::getOpenFileNames(
        this, tr("选择投影文件"), QString(),
        QStringLiteral("投影文件 (*.litematic *.nbt *.schematic *.schem)"));
    if (paths.isEmpty())
        return;

    int added = 0;
    for (const QString &path : paths)
    {
        if (added >= remaining)
            break;
        if (path.trimmed().isEmpty())
            continue;

        // 同一个文件重复选进来没有意义（服务端也会当成一份）
        bool duplicated = false;
        for (const SchematicEntry &entry : m_schematics)
        {
            if (entry.filePath == path)
            {
                duplicated = true;
                break;
            }
        }
        if (duplicated)
            continue;

        const QFileInfo info(path);
        if (!kSchematicExtensions.contains(info.suffix().toLower()))
        {
            NotificationManager::showInfo(
                this, tr("%1 不是投影文件，支持的格式：.litematic / .schem / .schematic / .nbt")
                          .arg(info.fileName()));
            continue;
        }
        if (info.size() > kMaxSchematicBytes)
        {
            NotificationManager::showInfo(
                this, tr("%1 超过 50 MB，服务器不收这么大").arg(info.fileName()));
            continue;
        }

        // 版本名默认取投影自带的名字（.litematic 能解出来），没有就用文件名
        QString label = info.completeBaseName();
        if (path.endsWith(QLatin1String(".litematic"), Qt::CaseInsensitive))
        {
            const auto parsed = LitematicReader::readFile(path);
            if (parsed && !parsed->name.trimmed().isEmpty())
                label = parsed->name.trimmed();
        }
        label = label.left(kMaxSchematicLabel);

        SchematicEntry entry;
        entry.key = ++m_schematicKeySeed;
        entry.filePath = path;
        entry.label = label;
        m_schematics.append(entry);
        ++added;
    }

    if (added == 0)
        return;
    if (paths.size() > remaining)
    {
        NotificationManager::showInfo(
            this, tr("一条帖子最多挂 %1 份投影，多选的文件没有加进来").arg(kMaxSchematicFiles));
    }

    refreshSchematicRows();
    // 结构变了之后按 key 逐个开传（同时上传多份，进度各自显示）
    for (const QString &path : paths)
    {
        for (const SchematicEntry &entry : m_schematics)
        {
            if (entry.filePath == path && !entry.uploading && !entry.upload.isValid())
            {
                uploadSchematicEntry(entry.key);
                break;
            }
        }
    }
}

void ForumComposerPage::uploadSchematicEntry(int key)
{
    int index = -1;
    for (int i = 0; i < m_schematics.size(); ++i)
    {
        if (m_schematics[i].key == key)
        {
            index = i;
            break;
        }
    }
    if (index < 0)
        return;

    SchematicEntry &entry = m_schematics[index];
    entry.uploading = true;
    const QString path = entry.filePath;
    if (QLabel *meta = m_schematicMetaLabels.value(key, nullptr))
    {
        meta->setText(tr("%1 · 正在上传…").arg(QFileInfo(path).fileName()));
    }

    ForumContentService::instance()->uploadSchematicFile(
        path,
        [this, key, path](int percent) {
            if (QLabel *meta = m_schematicMetaLabels.value(key, nullptr))
            {
                meta->setText(tr("%1 · 正在上传 %2%")
                                  .arg(QFileInfo(path).fileName())
                                  .arg(percent));
            }
        },
        [this, key](const ForumSchematicUpload &upload) {
            for (SchematicEntry &item : m_schematics)
            {
                if (item.key != key)
                    continue;
                item.uploading = false;
                item.upload = upload;
                // 用户起的名字优先；还没改过就用投影自带的名字，再不行用文件名
                if (item.label.trimmed().isEmpty())
                {
                    const QString fallback = upload.name.isEmpty() ? upload.fileName : upload.name;
                    item.label = QFileInfo(fallback).completeBaseName().left(kMaxSchematicLabel);
                }
                break;
            }
            refreshSchematicRows();
        },
        [this, key](const QString &message, int httpStatus) {
            const bool wasSessionProblem =
                ForumAccountService::instance()->needsHumanCheck() || (httpStatus == 401);
            // 传不上去的这一行撤掉，用户重新点「添加投影文件…」就能重试（同一个文件不会重复占位）
            for (int i = 0; i < m_schematics.size(); ++i)
            {
                if (m_schematics[i].key != key)
                    continue;
                m_schematics.removeAt(i);
                break;
            }
            refreshSchematicRows();
            if (wasSessionProblem && m_schematicHintLabel)
            {
                m_schematicHintLabel->setText(
                    tr("上传被拦下，处理好账号状态后点「添加投影文件…」重试"));
            }
            NotificationManager::showInfo(this, message);
        });
}

void ForumComposerPage::removeSchematicEntry(int key)
{
    for (int i = 0; i < m_schematics.size(); ++i)
    {
        if (m_schematics[i].key == key)
        {
            m_schematics.removeAt(i);
            break;
        }
    }
    refreshSchematicRows();
}

void ForumComposerPage::pickTutorialAttachments()
{
    if (m_attachments.size() >= kMaxAttachments)
    {
        NotificationManager::showInfo(this, tr("资料附件最多 10 个"));
        return;
    }

    QStringList extFilter;
    for (const QString &ext : kAttachmentExtensions)
        extFilter << QStringLiteral("*.%1").arg(ext);
    const QStringList paths = QFileDialog::getOpenFileNames(
        this, tr("选择资料附件"), QString(),
        tr("常用资料文件 (%1)").arg(extFilter.join(QLatin1Char(' '))));
    if (paths.isEmpty())
        return;

    const int remaining = kMaxAttachments - m_attachments.size();
    for (int i = 0; i < paths.size() && i < remaining; ++i)
        uploadTutorialAttachment(paths.at(i));
    if (paths.size() > remaining)
        NotificationManager::showInfo(this, tr("资料附件最多 10 个，多选的文件没有上传"));
}

void ForumComposerPage::uploadTutorialAttachment(const QString &path)
{
    const QFileInfo info(path);
    const QString ext = info.suffix().toLower();
    if (!kAttachmentExtensions.contains(ext))
    {
        NotificationManager::showInfo(
            this, tr("不支持 .%1 文件，试试 PDF、压缩包或文本类").arg(ext));
        return;
    }
    if (info.size() > kMaxAttachmentBytes)
    {
        NotificationManager::showInfo(this, tr("%1 超过 50 MB").arg(info.fileName()));
        return;
    }

    m_attachmentAddButton->setEnabled(false);
    m_attachmentHintLabel->setText(tr("正在上传 %1…").arg(info.fileName()));
    ForumContentService::instance()->uploadAttachmentFile(
        path,
        [this](int percent) {
            m_attachmentHintLabel->setText(tr("正在上传附件… %1%").arg(percent));
        },
        [this, path](const ForumAttachmentUpload &upload) {
            m_attachmentAddButton->setEnabled(true);
            m_attachmentHintLabel->clear();
            if (upload.isValid())
            {
                m_attachments.append(upload);
                m_attachmentPaths.append(path);
                refreshTutorialAttachmentRows();
            }
        },
        [this](const QString &message, int) {
            m_attachmentAddButton->setEnabled(true);
            m_attachmentHintLabel->setText(message);
        });
}

void ForumComposerPage::refreshTutorialAttachmentRows()
{
    // 清空旧行重新铺（附件最多 10 个，重建的成本可以忽略）
    if (m_attachmentRowsLayout)
    {
        while (m_attachmentRowsLayout->count() > 0)
        {
            QLayoutItem *item = m_attachmentRowsLayout->takeAt(0);
            if (QWidget *widget = item->widget())
                widget->deleteLater();
            delete item;
        }
        for (int i = 0; i < m_attachments.size(); ++i)
        {
            const ForumAttachmentUpload &upload = m_attachments.at(i);
            auto *row = new QWidget(m_attachmentCard);
            row->setAttribute(Qt::WA_StyledBackground, false);
            auto *rowLayout = new QHBoxLayout(row);
            rowLayout->setContentsMargins(0, 0, 0, 0);
            rowLayout->setSpacing(8);
            auto *nameLabel = new QLabel(
                QStringLiteral("📎 %1 · %2")
                    .arg(upload.fileName,
                         ForumKit::humanFileSize(upload.fileSize)),
                row);
            nameLabel->setObjectName(QStringLiteral("forumStatus"));
            rowLayout->addWidget(nameLabel, 1);
            auto *removeButton = new QPushButton(tr("移除"), row);
            removeButton->setObjectName(QStringLiteral("forumGhostButton"));
            removeButton->setCursor(Qt::PointingHandCursor);
            removeButton->setFixedHeight(24);
            connect(removeButton, &QPushButton::clicked, row, [this, i]() {
                if (i >= 0 && i < m_attachments.size())
                {
                    m_attachments.removeAt(i);
                    if (i < m_attachmentPaths.size())
                        m_attachmentPaths.removeAt(i);
                    refreshTutorialAttachmentRows();
                }
            });
            rowLayout->addWidget(removeButton);
            m_attachmentRowsLayout->addWidget(row);
        }
        m_attachmentRowsLayout->addStretch(1);
    }
    if (m_attachmentCard)
        m_attachmentCard->setVisible(m_mode == Mode::Tutorial);
}

// ── 草稿：发布作品 / 帖子写一半先存本机，下次进来接着写 ─────────────────────
QString ForumComposerPage::draftKey() const
{
    switch (m_mode)
    {
    case Mode::Post:
        return QStringLiteral("post");
    case Mode::Tutorial:
        return QStringLiteral("tutorial");
    case Mode::Question:
        return QStringLiteral("question");
    case Mode::Navigation:
        return QStringLiteral("navigation");
    case Mode::Resource:
        break;
    }
    // 资源按分类分开存：插件、投影和四种方块盒子资源的表单差别很大
    return QStringLiteral("resource:") + m_kindSlug;
}

QJsonObject ForumComposerPage::collectDraft() const
{
    QJsonObject draft;
    draft.insert(QStringLiteral("v"), 1);
    draft.insert(QStringLiteral("mode"), static_cast<int>(m_mode));
    draft.insert(QStringLiteral("kind"), m_kindSlug);
    draft.insert(QStringLiteral("title"), m_titleEdit->text());
    draft.insert(QStringLiteral("content"), m_contentEdit->toPlainText());

    QJsonArray tags;
    for (const QString &tag : m_tagsEditor->tags())
        tags.append(tag);
    draft.insert(QStringLiteral("tags"), tags);

    if (m_mode == Mode::Post && m_boardCombo)
        draft.insert(QStringLiteral("board"), m_boardCombo->currentData().toString());

    if (m_mode == Mode::Resource)
    {
        // 作品信息（模组 / 资源包 / 光影包 / 数据包）
        QJsonObject meta;
        if (m_resourceSummaryEdit)
            meta.insert(QStringLiteral("summary"), m_resourceSummaryEdit->text());
        if (m_resourceCategoriesEdit)
            meta.insert(QStringLiteral("categories"), m_resourceCategoriesEdit->text());
        if (m_resourceLicenseEdit)
            meta.insert(QStringLiteral("license"), m_resourceLicenseEdit->text());
        if (m_resourceVersionEdit)
            meta.insert(QStringLiteral("version"), m_resourceVersionEdit->text());
        if (m_resourceGameVersionsEdit)
            meta.insert(QStringLiteral("gameVersions"), m_resourceGameVersionsEdit->text());
        if (m_resourceLoadersEdit)
            meta.insert(QStringLiteral("loaders"), m_resourceLoadersEdit->text());
        if (m_resourceReleaseTypeCombo)
            meta.insert(QStringLiteral("releaseType"),
                        m_resourceReleaseTypeCombo->currentData().toString());
        if (m_resourceChangelogEdit)
            meta.insert(QStringLiteral("changelog"), m_resourceChangelogEdit->toPlainText());
        draft.insert(QStringLiteral("resource"), meta);

        // 相关链接
        QJsonArray links;
        if (m_linksEditor)
        {
            for (const ForumResourceLink &link : m_linksEditor->links())
            {
                QJsonObject item;
                item.insert(QStringLiteral("label"), link.label);
                item.insert(QStringLiteral("url"), link.url);
                links.append(item);
            }
        }
        draft.insert(QStringLiteral("links"), links);

        // 作品来源：转载要连着原链接和说明一起存
        if (m_repostSourceButton && m_repostSourceButton->isChecked())
        {
            QJsonObject source;
            source.insert(QStringLiteral("type"), QStringLiteral("repost"));
            source.insert(QStringLiteral("url"),
                          m_repostUrlEdit ? m_repostUrlEdit->text() : QString());
            source.insert(QStringLiteral("note"),
                          m_repostNoteEdit ? m_repostNoteEdit->text() : QString());
            draft.insert(QStringLiteral("source"), source);
        }

        // 附件只记本机路径：上传回执过一段时间会失效，恢复时按路径重传
        if (!m_pluginFilePath.isEmpty())
            draft.insert(QStringLiteral("pluginPath"), m_pluginFilePath);
        if (!m_resourceFilePath.isEmpty())
            draft.insert(QStringLiteral("resourcePath"), m_resourceFilePath);

        QJsonArray schematics;
        for (const SchematicEntry &entry : m_schematics)
        {
            if (entry.filePath.isEmpty())
                continue;
            QJsonObject item;
            item.insert(QStringLiteral("path"), entry.filePath);
            item.insert(QStringLiteral("label"), entry.label);
            schematics.append(item);
        }
        draft.insert(QStringLiteral("schematics"), schematics);
    }

    if (m_mode == Mode::Tutorial)
    {
        QJsonArray attachments;
        for (const QString &path : m_attachmentPaths)
        {
            if (!path.isEmpty())
                attachments.append(path);
        }
        draft.insert(QStringLiteral("attachments"), attachments);
    }

    if (m_mode == Mode::Question && m_bountySpin)
        draft.insert(QStringLiteral("bounty"), m_bountySpin->value());

    if (m_mode == Mode::Navigation)
    {
        QJsonObject nav;
        nav.insert(QStringLiteral("kind"), m_navKind);
        nav.insert(QStringLiteral("url"), m_navUrlEdit ? m_navUrlEdit->text() : QString());
        draft.insert(QStringLiteral("nav"), nav);
    }

    // 轮播图（资源 / 导航）：图床图片已经传在服务器上，回执可以直接复用
    if ((m_mode == Mode::Resource || m_mode == Mode::Navigation) && m_carouselEditor)
    {
        QJsonArray carousel;
        for (const ForumCarouselItem &item : m_carouselEditor->items())
        {
            QJsonObject entry;
            entry.insert(QStringLiteral("type"), item.isBilibili() ? QStringLiteral("bilibili")
                                                                  : QStringLiteral("image"));
            entry.insert(QStringLiteral("uploadId"), item.uploadId);
            entry.insert(QStringLiteral("url"), item.url);
            entry.insert(QStringLiteral("thumb"), item.thumb);
            carousel.append(entry);
        }
        draft.insert(QStringLiteral("carousel"), carousel);
    }

    // 封面（教程 / 资源 / 导航）：同样是图床回执，恢复后预览还在
    if (m_coverUpload.isValid())
    {
        QJsonObject cover;
        cover.insert(QStringLiteral("id"), m_coverUpload.id);
        cover.insert(QStringLiteral("url"), m_coverUpload.url);
        cover.insert(QStringLiteral("thumb"), m_coverUpload.thumb);
        draft.insert(QStringLiteral("cover"), cover);
    }

    // 作品图标（四种方块盒子资源）
    if (m_mode == Mode::Resource && m_resourceIconUpload.isValid())
    {
        QJsonObject icon;
        icon.insert(QStringLiteral("id"), m_resourceIconUpload.id);
        icon.insert(QStringLiteral("url"), m_resourceIconUpload.url);
        icon.insert(QStringLiteral("thumb"), m_resourceIconUpload.thumb);
        draft.insert(QStringLiteral("icon"), icon);
    }

    return draft;
}

void ForumComposerPage::applyDraft(const QJsonObject &draft)
{
    if (draft.isEmpty())
        return;

    // 资源分类先回到草稿里的那一类，后面的字段才摆得对
    const QString savedKind = draft.value(QStringLiteral("kind")).toString();
    if (m_mode == Mode::Resource && !savedKind.isEmpty())
        m_kindSlug = savedKind;
    applyMode();

    // 帖子：板块列表可能还没拉回来，先记下要选的 slug，列表回来会自动选上
    const QString boardSlug = draft.value(QStringLiteral("board")).toString();
    if (!boardSlug.isEmpty() && m_boardCombo && m_mode == Mode::Post)
    {
        m_preselectSlug = boardSlug;
        const int index = m_boardCombo->findData(boardSlug);
        if (index >= 0)
            m_boardCombo->setCurrentIndex(index);
        else if (!m_boardsLoaded)
            loadBoards();
    }

    m_titleEdit->setText(draft.value(QStringLiteral("title")).toString());

    QStringList tags;
    for (const QJsonValue &value : draft.value(QStringLiteral("tags")).toArray())
    {
        const QString tag = value.toString().trimmed();
        if (!tag.isEmpty())
            tags.append(tag);
    }
    m_tagsEditor->setTags(tags);

    m_contentEdit->setPlainText(draft.value(QStringLiteral("content")).toString());
    setPreviewMode(false);

    // 有文件没找回来时只提示一次，别一句一条打扰
    QStringList missing;

    if (m_mode == Mode::Resource)
    {
        const QJsonObject meta = draft.value(QStringLiteral("resource")).toObject();
        if (m_resourceSummaryEdit)
            m_resourceSummaryEdit->setText(meta.value(QStringLiteral("summary")).toString());
        if (m_resourceCategoriesEdit)
            m_resourceCategoriesEdit->setText(meta.value(QStringLiteral("categories")).toString());
        if (m_resourceLicenseEdit)
            m_resourceLicenseEdit->setText(meta.value(QStringLiteral("license")).toString());
        if (m_resourceVersionEdit)
            m_resourceVersionEdit->setText(meta.value(QStringLiteral("version")).toString());
        if (m_resourceGameVersionsEdit)
            m_resourceGameVersionsEdit->setText(meta.value(QStringLiteral("gameVersions")).toString());
        if (m_resourceLoadersEdit)
            m_resourceLoadersEdit->setText(meta.value(QStringLiteral("loaders")).toString());
        if (m_resourceReleaseTypeCombo)
        {
            const int index =
                m_resourceReleaseTypeCombo->findData(meta.value(QStringLiteral("releaseType")).toString());
            if (index >= 0)
                m_resourceReleaseTypeCombo->setCurrentIndex(index);
        }
        if (m_resourceChangelogEdit)
            m_resourceChangelogEdit->setPlainText(meta.value(QStringLiteral("changelog")).toString());

        QVector<ForumResourceLink> links;
        for (const QJsonValue &value : draft.value(QStringLiteral("links")).toArray())
        {
            const QJsonObject item = value.toObject();
            ForumResourceLink link;
            link.label = item.value(QStringLiteral("label")).toString();
            link.url = item.value(QStringLiteral("url")).toString();
            if (link.isValid())
                links.append(link);
        }
        if (m_linksEditor)
            m_linksEditor->setLinks(links);

        // 作品来源：转载的两栏要跟着展开
        const QJsonObject source = draft.value(QStringLiteral("source")).toObject();
        const bool repost = source.value(QStringLiteral("type")).toString() == QLatin1String("repost");
        if (m_repostSourceButton)
            m_repostSourceButton->setChecked(repost);
        if (m_originalSourceButton)
            m_originalSourceButton->setChecked(!repost);
        if (m_repostUrlEdit)
            m_repostUrlEdit->setText(source.value(QStringLiteral("url")).toString());
        if (m_repostNoteEdit)
            m_repostNoteEdit->setText(source.value(QStringLiteral("note")).toString());
        updateRepostFields();

        // 主文件 / 插件包 / 投影：文件还在就重新上传，传好就能直接发布
        const QString pluginPath = draft.value(QStringLiteral("pluginPath")).toString();
        const QString resourcePath = draft.value(QStringLiteral("resourcePath")).toString();
        if (!pluginPath.isEmpty() && m_kindSlug == QLatin1String("plugin"))
        {
            if (QFileInfo::exists(pluginPath))
                startPluginUpload(pluginPath);
            else
                missing.append(QFileInfo(pluginPath).fileName());
        }
        if (!resourcePath.isEmpty() && isForumResourceKind())
        {
            if (QFileInfo::exists(resourcePath))
                startResourceUpload(resourcePath);
            else
                missing.append(QFileInfo(resourcePath).fileName());
        }

        clearSchematicAttachment();
        QVector<int> schematicKeys;
        for (const QJsonValue &value : draft.value(QStringLiteral("schematics")).toArray())
        {
            const QJsonObject item = value.toObject();
            const QString path = item.value(QStringLiteral("path")).toString();
            if (path.isEmpty())
                continue;
            if (!QFileInfo::exists(path))
            {
                missing.append(QFileInfo(path).fileName());
                continue;
            }
            SchematicEntry entry;
            entry.key = ++m_schematicKeySeed;
            entry.filePath = path;
            entry.label = item.value(QStringLiteral("label")).toString().left(kMaxSchematicLabel);
            m_schematics.append(entry);
            schematicKeys.append(entry.key);
        }
        refreshSchematicRows();
        for (int key : schematicKeys)
            uploadSchematicEntry(key);
    }

    if (m_mode == Mode::Tutorial)
    {
        m_attachments.clear();
        m_attachmentPaths.clear();
        refreshTutorialAttachmentRows();
        for (const QJsonValue &value : draft.value(QStringLiteral("attachments")).toArray())
        {
            const QString path = value.toString();
            if (path.isEmpty())
                continue;
            if (QFileInfo::exists(path))
                uploadTutorialAttachment(path);
            else
                missing.append(QFileInfo(path).fileName());
        }
    }

    if (m_mode == Mode::Question && m_bountySpin)
    {
        const int bounty = draft.value(QStringLiteral("bounty")).toInt();
        if (bounty >= kMinBounty && bounty <= kMaxBounty)
            m_bountySpin->setValue(bounty);
    }

    if (m_mode == Mode::Navigation)
    {
        const QJsonObject nav = draft.value(QStringLiteral("nav")).toObject();
        const QString kind = nav.value(QStringLiteral("kind")).toString();
        if (kind == QLatin1String("website") || kind == QLatin1String("server"))
            m_navKind = kind;
        if (m_navUrlEdit)
            m_navUrlEdit->setText(nav.value(QStringLiteral("url")).toString());
    }

    // 轮播 / 封面 / 图标：都是图床回执，直接恢复预览
    if ((m_mode == Mode::Resource || m_mode == Mode::Navigation) && m_carouselEditor)
    {
        QVector<ForumCarouselItem> carousel;
        for (const QJsonValue &value : draft.value(QStringLiteral("carousel")).toArray())
        {
            const QJsonObject item = value.toObject();
            ForumCarouselItem entry;
            entry.type = item.value(QStringLiteral("type")).toString() == QLatin1String("bilibili")
                             ? ForumCarouselItem::Bilibili
                             : ForumCarouselItem::Image;
            entry.uploadId = item.value(QStringLiteral("uploadId")).toInt();
            entry.url = item.value(QStringLiteral("url")).toString();
            entry.thumb = item.value(QStringLiteral("thumb")).toString();
            if (entry.isValid())
                carousel.append(entry);
        }
        m_carouselEditor->setItems(carousel);
    }

    const QJsonObject cover = draft.value(QStringLiteral("cover")).toObject();
    m_coverUpload.id = cover.value(QStringLiteral("id")).toInt();
    m_coverUpload.url = cover.value(QStringLiteral("url")).toString();
    m_coverUpload.thumb = cover.value(QStringLiteral("thumb")).toString();
    if (m_coverUpload.isValid())
        refreshCoverPreview();
    else
        clearCover();

    if (m_mode == Mode::Resource)
    {
        const QJsonObject icon = draft.value(QStringLiteral("icon")).toObject();
        m_resourceIconUpload.id = icon.value(QStringLiteral("id")).toInt();
        m_resourceIconUpload.url = icon.value(QStringLiteral("url")).toString();
        m_resourceIconUpload.thumb = icon.value(QStringLiteral("thumb")).toString();
        refreshResourceIconPreview();
    }

    // 导航类型胶囊、提交按钮文案等按恢复后的状态重新摆一遍
    applyMode();

    if (!missing.isEmpty())
    {
        NotificationManager::showInfo(
            this, tr("有 %1 个文件在草稿里找不到了，需要重新选择：%2")
                      .arg(missing.size())
                      .arg(missing.join(QStringLiteral("、"))));
    }
}

bool ForumComposerPage::hasDraftContent() const
{
    if (!m_titleEdit || !m_contentEdit || !m_tagsEditor)
        return false;
    if (!m_titleEdit->text().trimmed().isEmpty())
        return true;
    if (!m_contentEdit->toPlainText().trimmed().isEmpty())
        return true;
    if (!m_tagsEditor->tags().isEmpty())
        return true;
    if (m_pluginUpload.isValid() || m_resourceUpload.isValid()
        || m_resourceIconUpload.isValid())
        return true;
    if (!m_schematics.isEmpty() || !m_attachments.isEmpty())
        return true;
    if (m_coverUpload.isValid())
        return true;
    if (m_carouselEditor && !m_carouselEditor->isEmpty())
        return true;
    if (m_linksEditor && !m_linksEditor->links().isEmpty())
        return true;
    if (m_navUrlEdit && !m_navUrlEdit->text().trimmed().isEmpty())
        return true;
    if (m_resourceSummaryEdit && !m_resourceSummaryEdit->text().trimmed().isEmpty())
        return true;
    if (m_resourceChangelogEdit && !m_resourceChangelogEdit->toPlainText().trimmed().isEmpty())
        return true;
    if (m_resourceVersionEdit && !m_resourceVersionEdit->text().trimmed().isEmpty())
        return true;
    if (m_repostUrlEdit && !m_repostUrlEdit->text().trimmed().isEmpty())
        return true;
    return false;
}

void ForumComposerPage::saveDraftToStore(bool quiet)
{
    if (!ForumAccountService::instance()->isLoggedIn())
    {
        if (!quiet)
            NotificationManager::showInfo(this, tr("登录后才能保存草稿"));
        return;
    }

    // 输入框里还没按回车的标签也是内容，先收下来再判断有没有东西可存
    m_tagsEditor->commitPending();
    if (!hasDraftContent())
    {
        if (!quiet)
            NotificationManager::showInfo(this, tr("还没有写内容，先写点什么再存草稿"));
        return;
    }

    const QString key = draftKey();
    ForumDraftStore::instance()->saveDraft(key, collectDraft());
    // 现在表单和草稿一致，这次进来不用再提示「继续编辑」
    m_draftHandledKey = key;
    refreshDraftBanner();

    m_statusLabel->setText(tr("草稿已存到本机，下次进来可以接着写"));
    m_statusLabel->setStyleSheet(StyleKit::resolve(QStringLiteral("color: @TEXT_SECONDARY@;")));
    if (!quiet)
        NotificationManager::showSuccess(this, tr("草稿已保存，没有发出去"));
}

void ForumComposerPage::restoreDraft()
{
    auto *store = ForumDraftStore::instance();
    const QString key = draftKey();
    if (!store->hasDraft(key))
    {
        refreshDraftBanner();
        return;
    }
    // 表单里已经写了东西的话，先问一句，别把当前输入覆盖掉
    if (hasDraftContent())
    {
        const auto answer = QMessageBox::question(
            this, tr("继续编辑草稿"),
            tr("现在输入框里还有内容，恢复草稿会把它替换掉，确定继续吗？"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes)
            return;
    }

    m_draftHandledKey = key;
    applyDraft(store->draft(key));
    refreshDraftBanner();

    m_statusLabel->setText(tr("已恢复上次的草稿，接着写就行"));
    m_statusLabel->setStyleSheet(StyleKit::resolve(QStringLiteral("color: @TEXT_SECONDARY@;")));
    NotificationManager::showSuccess(this, tr("草稿已恢复"));
    m_titleEdit->setFocus();
}

void ForumComposerPage::discardDraft()
{
    const QString key = draftKey();
    ForumDraftStore::instance()->removeDraft(key);
    m_draftHandledKey = key;
    refreshDraftBanner();
    NotificationManager::showInfo(this, tr("草稿已删除"));
}

void ForumComposerPage::refreshDraftBanner()
{
    if (!m_draftBanner)
        return;

    const QString key = draftKey();
    auto *store = ForumDraftStore::instance();
    const bool show = ForumAccountService::instance()->isLoggedIn() && m_formHost
                      && !m_formHost->isHidden() && key != m_draftHandledKey
                      && store->hasDraft(key);
    m_draftBanner->setVisible(show);
    if (!show)
        return;

    const QJsonObject draft = store->draft(key);
    const QString title = draft.value(QStringLiteral("title")).toString().trimmed();
    const QString saved = ForumKit::relativeTime(store->savedAt(key));
    m_draftBannerLabel->setText(
        title.isEmpty()
            ? tr("上次写的内容还没发出去（%1），点「继续编辑」接着写。").arg(saved)
            : tr("上次的草稿《%1》还没发出去（%2），点「继续编辑」接着写。")
                  .arg(title.left(24), saved));
}

void ForumComposerPage::hideEvent(QHideEvent *event)
{
    // 离开页面（返回 / 切到别的页）时把还在写的内容自动留一份，防止白写
    if (!m_suppressAutoDraft && m_formHost && !m_formHost->isHidden()
        && ForumAccountService::instance()->isLoggedIn())
    {
        const QString text =
            (m_titleEdit ? m_titleEdit->text() : QString())
            + (m_contentEdit ? m_contentEdit->toPlainText() : QString());
        const bool hasFiles = m_pluginUpload.isValid() || m_resourceUpload.isValid()
                              || !m_schematics.isEmpty() || !m_attachments.isEmpty();
        // 随手点一下又退出（几乎没写东西）就别留草稿了
        if (hasFiles || text.trimmed().size() >= 4)
            saveDraftToStore(true);
    }
    QWidget::hideEvent(event);
}

void ForumComposerPage::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    refreshDraftBanner();
}

void ForumComposerPage::submit()
{
    // 首次发帖 / 发资源前要先同意社区规范，同意一次长期生效
    if (!CommunityAgreementDialog::ensureAccepted(this))
        return;

    const QString title = m_titleEdit->text().trimmed();
    const QString content = m_contentEdit->toPlainText().trimmed();

    if (title.size() < 2)
    {
        NotificationManager::showInfo(this, tr("标题至少要 2 个字"));
        m_titleEdit->setFocus();
        return;
    }
    if (content.size() < 2)
    {
        NotificationManager::showInfo(this, tr("正文至少要 2 个字"));
        m_contentEdit->setFocus();
        return;
    }
    if (content.size() > kContentLimit)
    {
        NotificationManager::showInfo(this, tr("正文太长了，最多 2 万字"));
        return;
    }

    // 输入框里还没按回车的文字也算标签，别让用户以为已经加上了
    m_tagsEditor->commitPending();
    const QStringList tags = m_tagsEditor->tags();

    // 作品合集：「新建合集…」必须先起名（服务端同口径 2–30 字），名字太短就别浪费一次请求
    const ForumCollectionPick collection = currentCollection();
    if (m_collectionCombo && m_collectionCombo->currentData().toInt() == -1
        && collection.title.isEmpty())
    {
        NotificationManager::showInfo(this, tr("给新合集起个名字，或者选「不加入合集」"));
        if (m_collectionTitleEdit)
            m_collectionTitleEdit->setFocus();
        return;
    }
    if (!collection.title.isEmpty() && collection.title.size() < 2)
    {
        NotificationManager::showInfo(this, tr("合集名字至少要 2 个字"));
        if (m_collectionTitleEdit)
            m_collectionTitleEdit->setFocus();
        return;
    }

    // 资源模式：插件固定发到插件分享板块、投影固定发到投影分享板块；
    // 教程模式：固定发到教程分享板块；问答模式：固定发到有奖问答板块；
    // 导航模式：按类型固定发到网站导航 / 服务器导航板块；
    // 帖子模式：发到板选里的板块，只是一篇普通讨论帖
    const bool resourceMode = (m_mode == Mode::Resource);
    const bool tutorialMode = (m_mode == Mode::Tutorial);
    const bool questionMode = (m_mode == Mode::Question);
    const bool navigationMode = (m_mode == Mode::Navigation);
    const bool pluginKind = m_kindSlug == QLatin1String("plugin");
    const bool schematicKind = m_kindSlug == QLatin1String("schematic");
    const bool forumResourceKind = isForumResourceKind();

    // 导航模式：网址是必填项；网站类型没有协议前缀时自动补 https://，服务器地址原样填
    QString navigationUrl;
    if (navigationMode)
    {
        navigationUrl = m_navUrlEdit ? m_navUrlEdit->text().trimmed() : QString();
        if (navigationUrl.isEmpty())
        {
            NotificationManager::showInfo(this, tr("请先填写要分享的网址"));
            if (m_navUrlEdit)
                m_navUrlEdit->setFocus();
            return;
        }
        if (m_navKind == QLatin1String("website")
            && !navigationUrl.startsWith(QStringLiteral("http://"), Qt::CaseInsensitive)
            && !navigationUrl.startsWith(QStringLiteral("https://"), Qt::CaseInsensitive))
        {
            navigationUrl.prepend(QStringLiteral("https://"));
        }
        if (navigationUrl.size() > kMaxNavigationUrlLength)
        {
            NotificationManager::showInfo(
                this, tr("网址太长了，最多 %1 字").arg(kMaxNavigationUrlLength));
            if (m_navUrlEdit)
                m_navUrlEdit->setFocus();
            return;
        }
    }

    // 问答模式：赏金必须是有余额支撑的整数，发出去之后就托管在服务端
    int bounty = 0;
    if (questionMode)
    {
        bounty = m_bountySpin ? m_bountySpin->value() : kDefaultBounty;
        if (bounty < kMinBounty || bounty > kMaxBounty)
        {
            NotificationManager::showInfo(
                this, tr("悬赏要填 %1~%2 个方块").arg(kMinBounty).arg(kMaxBounty));
            return;
        }
        const int balance = ForumAccountService::instance()->user().points;
        if (bounty > balance)
        {
            NotificationManager::showInfo(
                this, tr("方块不够：你现在有 %1 个，悬赏要 %2 个").arg(balance).arg(bounty));
            return;
        }
    }

    QVector<ForumSchematicBinding> schematicBindings;
    // 作品来源：默认原创；选了「转载」就必须交代出处
    ForumWorkSource workSource;
    if (resourceMode)
    {
        if (!pluginKind && !schematicKind && !forumResourceKind)
        {
            NotificationManager::showInfo(this, tr("请先选择资源分类"));
            return;
        }
        if (m_repostSourceButton && m_repostSourceButton->isChecked())
        {
            const QString sourceUrl = m_repostUrlEdit->text().trimmed();
            const QString sourceNote = m_repostNoteEdit->text().trimmed();
            if (sourceUrl.isEmpty()
                || !(sourceUrl.startsWith(QStringLiteral("http://"), Qt::CaseInsensitive)
                     || sourceUrl.startsWith(QStringLiteral("https://"), Qt::CaseInsensitive)))
            {
                NotificationManager::showInfo(
                    this, tr("转载要填原作品链接（以 http:// 或 https:// 开头）"));
                m_repostUrlEdit->setFocus();
                return;
            }
            if (sourceNote.isEmpty())
            {
                NotificationManager::showInfo(this, tr("转载要填转载说明，交代原作者或来源"));
                m_repostNoteEdit->setFocus();
                return;
            }
            workSource.type = QStringLiteral("repost");
            workSource.url = sourceUrl;
            workSource.note = sourceNote;
        }
        if (pluginKind)
        {
            if (m_pluginUploading)
            {
                NotificationManager::showInfo(this, tr("插件包还没传完，等一下再发布"));
                return;
            }
            if (!m_pluginUpload.isValid())
            {
                NotificationManager::showInfo(this, tr("发布插件需要先添加一个插件包"));
                return;
            }
        }
        else if (forumResourceKind)
        {
            if (m_resourceUploading)
            {
                NotificationManager::showInfo(this, tr("资源文件还没传完，等一下再发布"));
                return;
            }
            if (!m_resourceUpload.isValid())
            {
                NotificationManager::showInfo(
                    this, tr("发布%1需要先选择一个资源文件").arg(forumResourceKindName(m_kindSlug)));
                return;
            }
            if (m_resourceIconUploading)
            {
                NotificationManager::showInfo(this, tr("图标还没传完，等一下再发布"));
                return;
            }
            const QString versionText = m_resourceVersionEdit ? m_resourceVersionEdit->text().trimmed()
                                                               : QString();
            if (versionText.isEmpty())
            {
                NotificationManager::showInfo(this, tr("请填写版本号（如 1.2.0）"));
                if (m_resourceVersionEdit)
                    m_resourceVersionEdit->setFocus();
                return;
            }
            if (versionText.size() > 40)
            {
                NotificationManager::showInfo(this, tr("版本号太长了，最多 40 个字"));
                return;
            }
        }
        else
        {
            if (anySchematicUploading())
            {
                NotificationManager::showInfo(this, tr("投影文件还没传完，等一下再发布"));
                return;
            }
            QStringList usedLabels;
            for (const SchematicEntry &entry : m_schematics)
            {
                if (!entry.upload.isValid())
                    continue;
                const QString label = entry.label.trimmed();
                if (!label.isEmpty())
                {
                    if (usedLabels.contains(label))
                    {
                        NotificationManager::showInfo(
                            this, tr("两份投影都叫「%1」，换个名字更容易分清").arg(label));
                        return;
                    }
                    usedLabels.append(label);
                }
                ForumSchematicBinding binding;
                binding.uploadId = entry.upload.uploadId;
                binding.label = label;
                schematicBindings.append(binding);
            }
            if (schematicBindings.isEmpty())
            {
                NotificationManager::showInfo(
                    this, tr("发布投影需要先添加至少一份投影文件"));
                return;
            }
        }
    }

    // 轮播图（资源 / 导航模式选填）：有图片还在上传就先拦一下，
    // 就绪的条目按当前顺序随帖提交
    QVector<ForumCarouselItem> carouselItems;
    if ((resourceMode || navigationMode) && m_carouselEditor)
    {
        if (m_carouselEditor->hasPendingUploads())
        {
            NotificationManager::showInfo(this, tr("轮播图片还没传完，等一下再发布"));
            return;
        }
        carouselItems = m_carouselEditor->items();
    }

    // 封面（教程 / 资源 / 导航选填）：正在上传就先拦一下，传好的一起随帖提交
    if ((tutorialMode || resourceMode || navigationMode) && m_coverUploading)
    {
        NotificationManager::showInfo(this, tr("封面还在上传，等一下再发布"));
        return;
    }
    const int coverUploadId = m_coverUpload.isValid() ? m_coverUpload.id : 0;

    const QString boardSlug = tutorialMode
                                  ? QString::fromLatin1(kTutorialShareBoardSlug)
                                  : resourceMode
                                        ? QString::fromLatin1(pluginKind
                                                                  ? kPluginShareBoardSlug
                                                                  : schematicKind
                                                                        ? kSchematicShareBoardSlug
                                                                        : kResourceShareBoardSlug)
                                        : m_boardCombo->currentData().toString();
    m_submitButton->setEnabled(false);
    m_draftButton->setEnabled(false);
    m_statusLabel->setText(tr("正在发布…"));
    m_statusLabel->setStyleSheet(QString());

    const auto finish = [this]() {
        m_submitButton->setEnabled(true);
        m_draftButton->setEnabled(true);
        m_statusLabel->clear();
    };
    const auto fail = [this](const QString &message) {
        m_submitButton->setEnabled(true);
        m_draftButton->setEnabled(true);
        m_statusLabel->setText(message);
        m_statusLabel->setStyleSheet(StyleKit::resolve(QStringLiteral("color: @WARNING_TEXT@;")));
    };
    // 三种发布类型共用：成功后先记住这次用的标签，下次发同类内容可以直接点选
    const auto onCreated = [this, finish](int threadId) {
        finish();
        if (threadId <= 0)
            return;
        // 已经发出去了，这份草稿就没用了；离开页面时也别把表单再存成草稿
        ForumDraftStore::instance()->removeDraft(draftKey());
        m_draftHandledKey = draftKey();
        m_suppressAutoDraft = true;
        refreshDraftBanner();
        m_tagsEditor->rememberTags();
        // 这次可能是「新建合集」发出去的：重新拉一遍，下次进来下拉里就有它
        loadCollections();
        emit threadCreated(threadId);
    };

    if (questionMode)
    {
        // 有奖问答：赏金随帖子上传，服务端在同一个事务里托管，余额不够整帖都不会发出
        ForumContentService::instance()->createQuestionThread(
            title, content, tags, bounty, onCreated,
            [this, fail](const QString &message, int) {
                fail(message);
            },
            collection);
        return;
    }

    if (navigationMode)
    {
        // 导航帖：网址随帖子一起提交，板块由服务端按类型固定指定
        ForumContentService::instance()->createNavigationThread(
            m_navKind, navigationUrl, title, content, tags, carouselItems, coverUploadId, onCreated,
            [this, fail](const QString &message, int) {
                fail(message);
            },
            collection);
        return;
    }

    if (tutorialMode)
    {
        // 教程帖：资料附件是可选的，已上传的随帖一起绑定
        QVector<int> attachmentIds;
        for (const ForumAttachmentUpload &upload : m_attachments)
            attachmentIds.append(upload.uploadId);
        ForumContentService::instance()->createTutorialThread(
            title, content, tags, attachmentIds, coverUploadId, onCreated,
            [this, fail](const QString &message, int) {
                fail(message);
            },
            collection);
        return;
    }

    if (resourceMode)
    {
        // 相关链接：发布页填的官网 / 仓库 / 反馈等，随资源一起绑到帖子上
        const QVector<ForumResourceLink> links = m_linksEditor ? m_linksEditor->links()
                                                               : QVector<ForumResourceLink>();
        if (pluginKind)
        {
            ForumContentService::instance()->createPluginThread(
                boardSlug, title, content, tags, m_pluginUpload.uploadId, links, workSource,
                carouselItems, coverUploadId, onCreated,
                [this, fail](const QString &message, int) {
                    fail(message);
                },
                collection);
        }
        else if (forumResourceKind)
        {
            // 方块盒子资源：作品信息按 Modrinth 的项目 + 版本提交（服务端固定发到资源分享板块）
            const auto splitList = [](const QString &text, int maxItems) {
                QStringList list;
                const QStringList parts = text.split(QRegularExpression(QStringLiteral("[,，、]")),
                                                     Qt::SkipEmptyParts);
                for (const QString &part : parts)
                {
                    const QString value = part.trimmed();
                    if (!value.isEmpty() && !list.contains(value))
                        list.append(value);
                    if (list.size() >= maxItems)
                        break;
                }
                return list;
            };
            ForumResourcePublishRequest request;
            request.kind = m_kindSlug;
            request.title = title;
            request.content = content;
            request.summary = m_resourceSummaryEdit ? m_resourceSummaryEdit->text().trimmed() : QString();
            request.license = m_resourceLicenseEdit ? m_resourceLicenseEdit->text().trimmed() : QString();
            request.tags = tags;
            request.categories = m_resourceCategoriesEdit
                                     ? splitList(m_resourceCategoriesEdit->text(), 8)
                                     : QStringList();
            request.uploadId = m_resourceUpload.uploadId;
            request.iconUploadId = m_resourceIconUpload.isValid() ? m_resourceIconUpload.id : 0;
            request.coverUploadId = coverUploadId;
            request.links = links;
            request.carousel = carouselItems;
            request.source = workSource;
            request.version.version = m_resourceVersionEdit->text().trimmed();
            request.version.gameVersions = m_resourceGameVersionsEdit
                                               ? splitList(m_resourceGameVersionsEdit->text(), 64)
                                               : QStringList();
            request.version.loaders = (m_kindSlug == QLatin1String("mod") && !m_rustEdition
                                       && m_resourceLoadersEdit)
                                          ? splitList(m_resourceLoadersEdit->text(), 8)
                                          : QStringList();
            request.version.releaseType = m_resourceReleaseTypeCombo
                                              ? m_resourceReleaseTypeCombo->currentData().toString()
                                              : QStringLiteral("release");
            request.version.changelog = m_resourceChangelogEdit
                                            ? m_resourceChangelogEdit->toPlainText().trimmed()
                                            : QString();
            request.collection = collection;
            ForumContentService::instance()->createResourceThread(
                request, onCreated,
                [this, fail](const QString &message, int) {
                    fail(message);
                });
        }
        else
        {
            ForumContentService::instance()->createSchematicThread(
                boardSlug, title, content, tags, schematicBindings, links, workSource,
                carouselItems, coverUploadId, onCreated,
                [this, fail](const QString &message, int) {
                    fail(message);
                },
                collection);
        }
        return;
    }

    ForumContentService::instance()->createThread(
        boardSlug, title, content, tags, onCreated,
        [this, fail](const QString &message, int) {
            fail(message);
        },
        collection);
}
