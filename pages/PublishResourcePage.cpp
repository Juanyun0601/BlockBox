/**
 * @file   PublishResourcePage.cpp
 * @brief  发布资源页实现：八种资源类型卡片
 * @author BlockBox Team
 * @date   2026-11-07
 */

#include "PublishResourcePage.h"

#include <QLabel>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QVector>

#include "components/ForumKit.h"
#include "components/OutlinedLabel.h"
#include "layouts/FlowLayout.h"

PublishResourcePage::PublishResourcePage(QWidget *parent)
    : QWidget(parent)
{
    buildUi();
}

void PublishResourcePage::buildUi()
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

    auto *pageTitle = new OutlinedLabel(tr("发布资源"), content);
    pageTitle->setObjectName(QStringLiteral("resourcesPageTitle"));
    layout->addWidget(pageTitle);

    auto *subtitle = new QLabel(
        tr("先选资源类型：模组、资源包、光影包、数据包可以直接发到方块盒子论坛，也能跳转 CurseForge / Modrinth 发布；插件直接在站内上传，投影可以自己选发到方块盒子还是拾木空间"),
        content);
    subtitle->setObjectName(QStringLiteral("resourcesPageSubtitle"));
    subtitle->setWordWrap(true);
    layout->addWidget(subtitle);

    layout->addSpacing(10);
    layout->addWidget(PublishKit::makeSectionTitle(content, tr("资源类型")));

    auto *cardsHost = new QWidget(content);
    cardsHost->setAttribute(Qt::WA_StyledBackground, false);
    auto *flow = new FlowLayout(cardsHost, 0, 12, 12);

    const QVector<PublishKit::ResourceKind> kinds = {
        PublishKit::ResourceKind::Mod,
        PublishKit::ResourceKind::Modpack,
        PublishKit::ResourceKind::ResourcePack,
        PublishKit::ResourceKind::ShaderPack,
        PublishKit::ResourceKind::DataPack,
        PublishKit::ResourceKind::World,
        PublishKit::ResourceKind::Plugin,
        PublishKit::ResourceKind::Schematic,
    };

    for (PublishKit::ResourceKind kind : kinds)
    {
        auto *card = PublishKit::makeChoiceCard(
            cardsHost, PublishKit::kindName(kind), PublishKit::kindDescription(kind),
            PublishKit::kindGradientStart(kind), PublishKit::kindGradientEnd(kind),
            PublishKit::kindIconPath(kind), 300, 108);
        card->setProperty("resourceKind", static_cast<int>(kind));
        card->onClick = [this, kind]() { emit kindSelected(kind); };
        flow->addWidget(card);
        m_kindCards.append(card);
    }

    layout->addWidget(cardsHost);
    layout->addStretch(1);

    auto *hint = new QLabel(
        tr("模组、资源包、光影包、数据包发到社区的「资源分享」板块，填好简介、分类、许可证与图标即可发布，版本文件在发布后到创作中心或资源详情页上传；插件会发布到「插件分享」板块，要上传 .BlockBox 插件包；投影选「方块盒子」就发到「投影分享」板块，选「拾木空间」则在浏览器里发布。只想交流讨论的话，发帖时选对应板块即可。"),
        content);
    hint->setObjectName(QStringLiteral("forumMuted"));
    hint->setWordWrap(true);
    layout->addWidget(hint);
    m_hintLabel = hint;

    scroll->setWidget(content);
    outer->addWidget(scroll);
}

void PublishResourcePage::setRustEdition(bool rust)
{
    if (m_rustEdition == rust)
        return;
    m_rustEdition = rust;

    // Rust 版只保留 Horizon 支持的四种内容
    for (QWidget *card : m_kindCards)
    {
        if (!card)
            continue;
        const auto kind = static_cast<PublishKit::ResourceKind>(
            card->property("resourceKind").toInt());
        const bool horizonKind = (kind == PublishKit::ResourceKind::Mod
                                  || kind == PublishKit::ResourceKind::ResourcePack
                                  || kind == PublishKit::ResourceKind::ShaderPack
                                  || kind == PublishKit::ResourceKind::DataPack);
        card->setVisible(!rust || horizonKind);
    }
    if (m_hintLabel)
    {
        m_hintLabel->setText(
            rust
                ? tr("Rust 版和 Horizon 一样支持模组、资源包、光影包、数据包：可以直接发到方块盒子论坛的「资源分享」板块，"
                     "也能跳转 Modrinth 发布。")
                : tr("模组、资源包、光影包、数据包发到社区的「资源分享」板块，填好简介、分类、许可证与图标即可发布，"
                     "版本文件在发布后到创作中心或资源详情页上传；"
                     "插件会发布到「插件分享」板块，要上传 .BlockBox 插件包；投影选「方块盒子」就发到「投影分享」板块，"
                     "选「拾木空间」则在浏览器里发布。只想交流讨论的话，发帖时选对应板块即可。"));
    }
}
