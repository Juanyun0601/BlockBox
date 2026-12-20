/**
 * @file   PublishPlatformPage.cpp
 * @brief  发布平台页实现
 * @author BlockBox Team
 * @date   2026-11-07
 */

#include "PublishPlatformPage.h"

#include <QGraphicsOpacityEffect>
#include <QLabel>
#include <QScrollArea>
#include <QVBoxLayout>

#include "components/ForumKit.h"
#include "components/OutlinedLabel.h"
#include "layouts/FlowLayout.h"

namespace {

/** 拾木空间网页端的发帖入口（投影帖走同一个发布页，分类在页面里选） */
const QString kShimuPublishUrl = QStringLiteral("https://www.mcimg.com/publish");

} // namespace

PublishPlatformPage::PublishPlatformPage(QWidget *parent)
    : QWidget(parent)
{
    buildUi();
    setKind(PublishKit::ResourceKind::Mod);
}

void PublishPlatformPage::buildUi()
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
    layout->setSpacing(10);

    m_pageTitle = new OutlinedLabel(QString(), content);
    m_pageTitle->setObjectName(QStringLiteral("resourcesPageTitle"));
    layout->addWidget(m_pageTitle);

    m_subtitle = new QLabel(content);
    m_subtitle->setObjectName(QStringLiteral("resourcesPageSubtitle"));
    m_subtitle->setWordWrap(true);
    layout->addWidget(m_subtitle);

    layout->addSpacing(10);

    // 投影是「选个平台发」，其余资源是「跳到别处发」，区段标题跟着变
    m_sectionTitle = new OutlinedLabel(QString(), content);
    m_sectionTitle->setObjectName(QStringLiteral("resourcesSectionTitle"));
    layout->addWidget(m_sectionTitle);

    m_cardsHost = new QWidget(content);
    m_cardsHost->setAttribute(Qt::WA_StyledBackground, false);
    m_cardsLayout = new FlowLayout(m_cardsHost, 0, 12, 12);
    layout->addWidget(m_cardsHost);

    layout->addSpacing(10);
    layout->addWidget(buildTipsCard(content));
    layout->addStretch(1);

    m_hint = new QLabel(content);
    m_hint->setObjectName(QStringLiteral("forumMuted"));
    m_hint->setWordWrap(true);
    layout->addWidget(m_hint);

    scroll->setWidget(content);
    outer->addWidget(scroll);
}

void PublishPlatformPage::setRustEdition(bool rust)
{
    if (m_rustEdition == rust)
        return;
    m_rustEdition = rust;
    setKind(m_kind);
}

void PublishPlatformPage::setKind(PublishKit::ResourceKind kind)
{
    m_kind = kind;
    const QString name = PublishKit::kindName(kind);
    m_pageTitle->setText(tr("发布%1").arg(name));

    // 投影两边都能发：方块盒子里直接发帖上传，拾木空间在浏览器里发
    const bool bothSides = (kind == PublishKit::ResourceKind::Schematic);
    // 模组 / 资源包 / 光影包 / 数据包：方块盒子论坛现在也能直接发（与 Modrinth 同款字段）
    const bool forumKind = (kind == PublishKit::ResourceKind::Mod
                            || kind == PublishKit::ResourceKind::ResourcePack
                            || kind == PublishKit::ResourceKind::ShaderPack
                            || kind == PublishKit::ResourceKind::DataPack);
    if (bothSides)
    {
        m_subtitle->setText(
            tr("投影可以发到方块盒子社区，也可以发到拾木空间，选一个平台继续"));
    }
    else if (forumKind)
    {
        m_subtitle->setText(
            m_rustEdition
                ? tr("可以直接发布到方块盒子论坛的「资源分享」板块（Rust 版会按 Horizon 的方式读取与安装），"
                     "也可以跳转 Modrinth 发布")
                : tr("可以直接发布到方块盒子论坛的「资源分享」板块（简介、分类、许可证与图标和 Modrinth 一致，"
                     "版本文件发布后再上传），也可以跳转 CurseForge / Modrinth 发布"));
    }
    else
    {
        m_subtitle->setText(
            tr("方块盒子论坛暂不支持发布%1，请选择下面的平台，在网页端完成发布").arg(name));
    }

    if (m_sectionTitle)
        m_sectionTitle->setText((bothSides || forumKind) ? tr("发布到哪个平台") : tr("跳转平台"));

    if (m_hint)
    {
        m_hint->setText(bothSides
                            ? tr("发到方块盒子会在启动器里直接进「投影分享」板块上传；发到拾木空间会在浏览器里打开发布页，"
                                 "发完把「资源 > 投影」的来源切到拾木空间就能看到。")
                        : forumKind
                              ? tr("发到方块盒子会进「资源分享」板块，填好作品信息发布后，再到创作中心或资源详情页上传版本文件；"
                                   "发完在「资源」页把下载源切到「方块盒子」就能搜索、一键下载。")
                              : tr("平台页面会在浏览器里打开；发布成功后回到方块盒子，资源页就能搜到你的作品。"));
    }

    rebuildPlatformCards();
    rebuildTips();
}

void PublishPlatformPage::rebuildPlatformCards()
{
    if (!m_cardsLayout)
        return;

    ForumKit::clearLayout(m_cardsLayout);

    // ── 投影：方块盒子 / 拾木空间二选一 ──
    if (m_kind == PublishKit::ResourceKind::Schematic)
    {
        auto *localCard = PublishKit::makeChoiceCard(
            m_cardsHost, tr("发布到方块盒子"),
            tr("进社区「投影分享」板块，填标题、简介后直接上传 .litematic / .schem"),
            QColor(QStringLiteral("#3B82F6")), QColor(QStringLiteral("#1D4ED8")),
            QStringLiteral(":/Images/Icons/list.svg"), 400, 108);
        localCard->setToolTip(tr("在方块盒子社区的「投影分享」板块发布"));
        localCard->onClick = [this]() { emit composeRequested(); };
        m_cardsLayout->addWidget(localCard);

        auto *shimuCard = PublishKit::makeChoiceCard(
            m_cardsHost, tr("发布到拾木空间"),
            tr("在拾木空间（mcimg.com）发投影帖 · 浏览器里上传文件"),
            QColor(QStringLiteral("#14B8A6")), QColor(QStringLiteral("#0F766E")),
            QStringLiteral(":/Images/Icons/external_link.svg"), 400, 108);
        shimuCard->setToolTip(kShimuPublishUrl);
        const QString shimuUrl = kShimuPublishUrl;
        shimuCard->onClick = [this, shimuUrl]() { emit jumpRequested(shimuUrl); };
        m_cardsLayout->addWidget(shimuCard);
        return;
    }

    // ── 模组 / 资源包 / 光影包 / 数据包：方块盒子论坛站内发布 + 两个外站 ──
    const bool forumKind = (m_kind == PublishKit::ResourceKind::Mod
                            || m_kind == PublishKit::ResourceKind::ResourcePack
                            || m_kind == PublishKit::ResourceKind::ShaderPack
                            || m_kind == PublishKit::ResourceKind::DataPack);
    if (forumKind)
    {
        auto *localCard = PublishKit::makeChoiceCard(
            m_cardsHost, tr("发布到方块盒子"),
            tr("进社区「资源分享」板块：填简介、分类、许可证与图标即可发布，版本文件发布后再上传"),
            QColor(QStringLiteral("#3B82F6")), QColor(QStringLiteral("#1D4ED8")),
            QStringLiteral(":/Images/Icons/list.svg"), 400, 108);
        localCard->setToolTip(tr("在方块盒子论坛的「资源分享」板块发布"));
        localCard->onClick = [this]() { emit composeRequested(); };
        m_cardsLayout->addWidget(localCard);
    }

    // ── CurseForge（Rust 版不列：Horizon 只从 Modrinth 取资源） ──
    if (!(m_rustEdition && forumKind))
    {
        const QString cfUrl = PublishKit::curseForgeUrl(m_kind);
        auto *cfCard = PublishKit::makeChoiceCard(
            m_cardsHost, tr("跳转 CurseForge"),
            tr("在 CurseForge 官网发布%1 · curseforge.com").arg(PublishKit::kindName(m_kind)),
            QColor(QStringLiteral("#F97316")), QColor(QStringLiteral("#C2410C")),
            QStringLiteral(":/Images/Icons/external_link.svg"), 400, 108);
        cfCard->setToolTip(cfUrl);
        cfCard->onClick = [this, cfUrl]() { emit jumpRequested(cfUrl); };
        m_cardsLayout->addWidget(cfCard);
    }

    // ── Modrinth ──
    const QString mrUrl = PublishKit::modrinthUrl(m_kind);
    if (!mrUrl.isEmpty())
    {
        auto *mrCard = PublishKit::makeChoiceCard(
            m_cardsHost, tr("跳转 Modrinth"),
            tr("在 Modrinth 官网发布%1 · modrinth.com").arg(PublishKit::kindName(m_kind)),
            QColor(QStringLiteral("#10B981")), QColor(QStringLiteral("#047857")),
            QStringLiteral(":/Images/Icons/external_link.svg"), 400, 108);
        mrCard->setToolTip(mrUrl);
        mrCard->onClick = [this, mrUrl]() { emit jumpRequested(mrUrl); };
        m_cardsLayout->addWidget(mrCard);
    }
    else
    {
        // Modrinth 没有「世界」分类：保留入口但置灰，说明原因
        auto *mrCard = PublishKit::makeChoiceCard(
            m_cardsHost, tr("Modrinth 暂不支持世界"),
            tr("Modrinth 没有「世界」分类，世界资源请通过 CurseForge 发布"),
            QColor(QStringLiteral("#9CA3AF")), QColor(QStringLiteral("#6B7280")),
            QStringLiteral(":/Images/Icons/external_link.svg"), 400, 108);
        mrCard->setEnabled(false);
        mrCard->setToolTip(tr("Modrinth 暂不支持发布世界资源"));
        auto *fade = new QGraphicsOpacityEffect(mrCard);
        fade->setOpacity(0.55);
        mrCard->setGraphicsEffect(fade);
        m_cardsLayout->addWidget(mrCard);
    }
}

QWidget *PublishPlatformPage::buildTipsCard(QWidget *parent)
{
    auto *card = ForumKit::makeCard(parent);
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(20, 16, 20, 16);
    layout->setSpacing(6);

    auto *title = new QLabel(tr("发布小提示"), card);
    title->setObjectName(QStringLiteral("forumSectionTitle"));
    layout->addWidget(title);

    // 条目每次 setKind 重来，标题留在外层不动
    m_tipsLayout = new QVBoxLayout();
    m_tipsLayout->setContentsMargins(0, 0, 0, 0);
    m_tipsLayout->setSpacing(6);
    layout->addLayout(m_tipsLayout);

    return card;
}

void PublishPlatformPage::rebuildTips()
{
    if (!m_tipsLayout)
        return;

    ForumKit::clearLayout(m_tipsLayout);

    QStringList tips;
    if (m_kind == PublishKit::ResourceKind::Schematic)
    {
        tips = {
            tr("1. 方块盒子：在发布详情页选「投影分享」板块，写简介并上传投影文件，发完立刻在社区可见"),
            tr("2. 拾木空间：浏览器登录后新建帖子，填标题、选分类并上传 .litematic / .schem"),
            tr("3. 两边的投影都能在「资源 > 投影」里搜索，一键下载进实例"),
        };
    }
    else if (m_kind == PublishKit::ResourceKind::Mod
             || m_kind == PublishKit::ResourceKind::ResourcePack
             || m_kind == PublishKit::ResourceKind::ShaderPack
             || m_kind == PublishKit::ResourceKind::DataPack)
    {
        tips = {
            tr("1. 方块盒子：填标题、简介、分类、许可证与图标，直接发布，之后到创作中心或资源详情页上传版本文件"),
            tr("2. 论坛账号要先登录并完成人机验证，发布后立刻在「资源分享」板块可见"),
            tr("3. 回到「资源」页把下载源切到「方块盒子」，就能搜到自己的作品并一键下载"),
        };
    }
    else
    {
        tips = {
            tr("1. 在平台登录创作者账号，填写资源信息并上传文件"),
            tr("2. 等待平台审核通过（通常几小时到几天）"),
            tr("3. 发布完成后回到方块盒子，在「资源」页就能搜到并下载"),
        };
    }

    for (const QString &tip : tips)
    {
        auto *label = new QLabel(tip);
        label->setObjectName(QStringLiteral("forumMuted"));
        label->setWordWrap(true);
        m_tipsLayout->addWidget(label);
    }
}
