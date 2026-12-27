/**
 * @file   ForumSchematicListPage.cpp
 * @brief  资源>投影 实现：方块盒子论坛、拾木空间、Reden、BuildSchematics 四个来源
 * @author BlockBox Team
 * @date   2026-11-28
 */

#include "ForumSchematicListPage.h"
#include "components/CardHoverReveal.h"
#include "components/CardMetaLabel.h"

#include <QAction>
#include <QComboBox>
#include <QCursor>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPainter>
#include <QPainterPath>
#include <QPointer>
#include <QPushButton>
#include <QScrollArea>
#include <QStringList>
#include <QStyle>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <algorithm>

#include "components/NotificationManager.h"
#include "components/ForumKit.h"
#include "components/ResourceFilterDialog.h"
#include "components/SearchSuggestPopup.h"
#include "../layouts/FlowLayout.h"
#include "utils/DownloadTaskManager.h"
#include "utils/ForumImageStore.h"
#include "utils/IconHelper.h"
#include "utils/Schematic/SchematicDownloadTarget.h"
#include "utils/Shimu/ShimuAuth.h"
#include "utils/ThemeManager.h"
#include "utils/SearchSuggestSource.h"

namespace {

/** 投影分享板块的 slug（与论坛 schema 里的板块标识一致） */
const QString kSchematicBoardSlug = QStringLiteral("schematic-share");

/** 拾木空间每页条数（与方块盒子那半一样的密度） */
constexpr int kShimuPageSize = 20;

/** Reden 每页条数（站点接口上限 24，18 与方块盒子那半的密度相当） */
constexpr int kRedenPageSize = 18;

/** Reden 的更新时间戳（毫秒）转成年月日 */
QString dateOfMillis(qint64 millis)
{
    if (millis <= 0)
        return QString();
    const QDateTime dt = QDateTime::fromMSecsSinceEpoch(millis);
    return dt.isValid() ? dt.toString(QStringLiteral("yyyy-MM-dd")) : QString();
}

/** 投影卡标题：用帖子标题（发布时玩家自己填的那个），没填标题才退回投影名 / 文件名 */
QString schematicCardTitle(const ForumThreadInfo &thread)
{
    QString name = thread.title.trimmed();
    if (name.isEmpty())
        name = thread.schematic.name.trimmed();
    if (name.isEmpty())
        name = QFileInfo(thread.schematic.fileName).completeBaseName().trimmed();
    if (name.isEmpty())
        name = QObject::tr("未命名投影");
    return name;
}

/** 卡片悬浮提示：补上完整标题与投影名 / 文件名，标题被截断或认不出是哪份投影时有个交代 */
QString schematicCardTip(const ForumThreadInfo &thread)
{
    QStringList bits;
    const QString title = thread.title.trimmed();
    if (!title.isEmpty())
        bits << QObject::tr("标题：%1").arg(title);
    const QString projectionName = thread.schematic.name.trimmed();
    if (!projectionName.isEmpty())
        bits << QObject::tr("投影名：%1").arg(projectionName);
    const QString fileName = QFileInfo(thread.schematic.fileName).fileName().trimmed();
    if (!fileName.isEmpty())
        bits << QObject::tr("文件名：%1").arg(fileName);
    return bits.join(QStringLiteral("\n"));
}

/** 拾木卡片左侧占位图标：投影没有封面，用标题首字，和方块盒子那半一致 */
QString initialOf(const QString &text)
{
    const QString trimmed = text.trimmed();
    return trimmed.isEmpty() ? QStringLiteral("投") : trimmed.left(1).toUpper();
}

/** 拾木帖子的价格文案：免费不显示，付费分「已购买 / 未购买」 */
QString shimuPriceText(const ShimuPostInfo &post)
{
    if (!post.isPaid)
        return QString();
    if (post.purchased)
        return QObject::tr("已购买");
    return QObject::tr("¥%1").arg(QString::number(post.payAmount, 'f', 2));
}

/** 圆角方形预览图：等比铺满后居中裁方，按圆角路径裁剪（与插件图标同一套裁法） */
QPixmap roundedPreviewPixmap(const QImage &image, int size, qreal radius)
{
    if (image.isNull())
        return QPixmap();

    const QPixmap scaled = QPixmap::fromImage(
        image.scaled(size, size, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation));
    const int cropX = qMax(0, (scaled.width() - size) / 2);
    const int cropY = qMax(0, (scaled.height() - size) / 2);

    QPixmap canvas(size, size);
    canvas.fill(Qt::transparent);
    QPainter painter(&canvas);
    painter.setRenderHint(QPainter::Antialiasing);
    QPainterPath clip;
    clip.addRoundedRect(QRectF(0, 0, size, size), radius, radius);
    painter.setClipPath(clip);
    painter.drawPixmap(0, 0, scaled, cropX, cropY, size, size);
    painter.end();
    return canvas;
}

/** 圆形头像：等比铺满后居中裁出正圆（拾木账号卡用） */
QPixmap circularAvatarPixmap(const QImage &image, int size)
{
    if (image.isNull())
        return QPixmap();

    const QPixmap scaled = QPixmap::fromImage(
        image.scaled(size, size, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation));
    const int cropX = qMax(0, (scaled.width() - size) / 2);
    const int cropY = qMax(0, (scaled.height() - size) / 2);

    QPixmap canvas(size, size);
    canvas.fill(Qt::transparent);
    QPainter painter(&canvas);
    painter.setRenderHint(QPainter::Antialiasing);
    QPainterPath clip;
    clip.addEllipse(QRectF(0, 0, size, size));
    painter.setClipPath(clip);
    painter.drawPixmap(0, 0, scaled, cropX, cropY, size, size);
    painter.end();
    return canvas;
}

/* ── 在线投影列表：四个来源共用的卡片外观 ──────────────────────────
 * 卡片比普通资源列表卡高一点：左侧放 56px 预览图（没有封面就用标题首字），
 * 右侧是「来源 + 标题」（可带少量状态徽标）和一行信息（格式、大小、下载数…）。
 * 信息行和标题都会随窗口变窄自动省略，不会再被长芯片挤出卡片。 */
constexpr int kProjectionCardHeight = 86;
constexpr int kProjectionIconSize = 56;
constexpr qreal kProjectionIconRadius = 14;

struct ProjectionCardParts
{
    ForumKit::ClickableCard *card = nullptr;
    QHBoxLayout *row = nullptr;
};

/** 一行信息：空段跳过，各段之间用「·」隔开 */
QString joinMetaParts(QStringList parts)
{
    parts.removeAll(QString());
    return parts.join(QStringLiteral(" · "));
}

/** 卡片小胶囊：来源用不同色调区分，其余同一套胶囊样式 */
QLabel *makeProjectionChip(QWidget *parent, const QString &text, const QString &tone)
{
    auto *chip = new QLabel(text, parent);
    chip->setObjectName(QStringLiteral("modChip"));
    chip->setProperty("cardRole", "chip");
    if (!tone.isEmpty())
        chip->setProperty("chipTone", tone);
    chip->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    return chip;
}

/** 卡片右侧操作按钮：首位主操作带一层浅主题色底，其余保持安静的图标按钮 */
QPushButton *makeProjectionActionButton(QWidget *parent, const QString &iconPath,
                                        const QString &tip, bool primary)
{
    auto *btn = new QPushButton(parent);
    btn->setObjectName(QStringLiteral("modCardActionBtn"));
    btn->setProperty("cardRole", "actionBtn");
    if (primary)
        btn->setProperty("primaryAction", true);
    btn->setFixedSize(32, 32);
    btn->setToolTip(tip);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setIcon(IconHelper::loadColoredIcon(
        iconPath, QColor(ThemeManager::instance()->currentThemeColor()), 18));
    btn->setIconSize(QSize(18, 18));
    return btn;
}

/** 建一张投影卡片的公共骨架；操作按钮由调用方接着放进 parts.row */
ProjectionCardParts createProjectionCard(QWidget *host,
                                         const QString &title,
                                         const QString &sourceName,
                                         const QString &sourceTone,
                                         const QList<QPair<QString, QString>> &badges,
                                         const QStringList &metaParts,
                                         const QString &glyph,
                                         const QString &previewUrl,
                                         const QString &previewReferer,
                                         const QString &tooltip)
{
    Q_UNUSED(sourceTone);
    auto *card = new ForumKit::ClickableCard(host);
    card->setObjectName(QStringLiteral("modCardListItem"));
    card->setProperty("cardRole", "container");
    card->setFixedHeight(kProjectionCardHeight);
    CardHoverReveal::attach(card);
    if (!tooltip.isEmpty())
        card->setToolTip(tooltip);

    auto *row = new QHBoxLayout(card);
    row->setContentsMargins(14, 12, 14, 12);
    row->setSpacing(14);

    // 预览图：有封面就异步换成圆角图，没封面保留标题首字的主题色占位
    auto *icon = new QLabel(card);
    icon->setObjectName(QStringLiteral("modCardIcon"));
    icon->setProperty("cardRole", "icon");
    icon->setProperty("projectionIcon", true);
    icon->setFixedSize(kProjectionIconSize, kProjectionIconSize);
    icon->setAlignment(Qt::AlignCenter);
    icon->setText(glyph);
    row->addWidget(icon, 0, Qt::AlignVCenter);

    if (!previewUrl.isEmpty())
    {
        QPointer<QLabel> iconGuard(icon);
        ForumImageStore::instance()->requestImage(
            previewUrl,
            [iconGuard](const QImage &image) {
                if (iconGuard.isNull())
                    return;
                const QPixmap rounded =
                    roundedPreviewPixmap(image, kProjectionIconSize, kProjectionIconRadius);
                if (!rounded.isNull())
                    iconGuard->setPixmap(rounded);
            },
            previewReferer);
    }

    auto *info = new QVBoxLayout();
    info->setSpacing(5);
    info->setContentsMargins(0, 0, 0, 0);

    auto *titleRow = new QHBoxLayout();
    titleRow->setSpacing(8);
    titleRow->setContentsMargins(0, 0, 0, 0);
    if (!sourceName.trimmed().isEmpty()) {
        titleRow->addWidget(new CardMetaLabel(CardMetaIcons::source(), sourceName, card), 0,
                            Qt::AlignVCenter);
    }

    auto *name = new ForumKit::ElidedLabel(card);
    name->setObjectName(QStringLiteral("modCardName"));
    name->setProperty("cardRole", "name");
    name->setProperty("projectionTitle", true);
    name->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    name->setFullText(title);
    titleRow->addWidget(name, 1, Qt::AlignVCenter);

    for (const auto &badge : badges)
    {
        if (badge.first.trimmed().isEmpty())
            continue;
        titleRow->addWidget(makeProjectionChip(card, badge.first, badge.second), 0,
                            Qt::AlignVCenter);
    }
    info->addLayout(titleRow);

    auto *meta = new ForumKit::ElidedLabel(card);
    meta->setObjectName(QStringLiteral("projectionCardMeta"));
    meta->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    meta->setFullText(joinMetaParts(metaParts));
    info->addWidget(meta);

    // 标题 / 信息行也会自己带整行省略——统一挂上整张卡的说明，悬停任何位置都能看全
    if (!tooltip.isEmpty())
    {
        name->setToolTip(tooltip);
        meta->setToolTip(tooltip);
    }

    row->addLayout(info, 1);
    return {card, row};
}

} // namespace

ForumSchematicListPage::ForumSchematicListPage(QWidget *parent)
    : QWidget(parent)
{
    buildUi();

    // 拾木空间账号状态一变，来源卡与列表都跟着重来（绑定 / 解绑 / 令牌过期）
    ShimuAuth *auth = ShimuAuth::instance();
    connect(auth, &ShimuAuth::profileChanged, this, [this]() {
        // 绑定状态变了：来源卡与列表都按新状态重来（解绑后就只剩方块盒子那半）
        if (sourceIncludesShimu())
            loadPage(1);
        else
            refreshSourceUi();
    });
    connect(auth, &ShimuAuth::loginFailed, this, [this](const QString &message) {
        m_statusLabel->setText(message);
        m_statusLabel->show();
        NotificationManager::showError(this, message);
    });

    refreshSourceUi();
}

void ForumSchematicListPage::buildUi()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 10, 20, 10);
    mainLayout->setSpacing(0);

    // ── 顶部：搜索条（与其他在线资源列表页同款玻璃态卡片） ──
    auto *filterCard = new QWidget(this);
    filterCard->setObjectName(QStringLiteral("filterCard"));
    auto *cardLayout = new QVBoxLayout(filterCard);
    cardLayout->setContentsMargins(14, 10, 14, 10);
    cardLayout->setSpacing(10);

    auto *searchLayout = new QHBoxLayout();
    searchLayout->setContentsMargins(0, 0, 0, 0);
    m_searchEdit = new QLineEdit(filterCard);
    m_searchEdit->setObjectName(QStringLiteral("modSearchEdit"));
    m_searchEdit->setPlaceholderText(tr("搜索投影标题（各来源一起搜）"));
    m_searchEdit->setClearButtonEnabled(true);
    m_searchEdit->setFixedHeight(36);
    m_searchEdit->addAction(IconHelper::loadColoredIcon(
                                QStringLiteral(":/Images/Icons/search.svg"),
                                QColor(ThemeManager::instance()->currentThemeColor()), 18),
                            QLineEdit::LeadingPosition);
    connect(m_searchEdit, &QLineEdit::textChanged, this, [this](const QString &text) {
        m_keyword = text.trimmed();
        // 各来源都已在手：就地重渲染；服务端搜索由「搜索」按钮触发
        if (!m_threads.isEmpty() || !m_shimuPosts.isEmpty() || !m_redenItems.isEmpty()
            || !m_bsItems.isEmpty())
            renderLoaded();
    });
    connect(m_searchEdit, &QLineEdit::returnPressed, this,
            &ForumSchematicListPage::onSearchCommitted);
    searchLayout->addWidget(m_searchEdit);
    auto *searchButton = new QPushButton(tr("搜索"), filterCard);
    searchButton->setObjectName(QStringLiteral("modSearchBtn"));
    searchButton->setFixedHeight(36);
    searchButton->setFixedWidth(80);
    connect(searchButton, &QPushButton::clicked, this,
            &ForumSchematicListPage::onSearchCommitted);
    searchLayout->addWidget(searchButton);
    cardLayout->addLayout(searchLayout);

    // 联想词：点到搜索框显示历史搜索 / 猜你想搜，输入后显示候选
    setupSearchSuggestions();

    // ── 来源 / 排序 / 筛选行（控件与「模组」「资源包」等在线资源列表页同款） ──
    auto *filterLayout = new FlowLayout(nullptr, 0, 10, 8);

    auto *sourceLabel = new QLabel(tr("来源:"), filterCard);
    sourceLabel->setObjectName(QStringLiteral("filterLabel"));
    m_sourceCombo = new QComboBox(filterCard);
    m_sourceCombo->setObjectName(QStringLiteral("sortCombo"));
    m_sourceCombo->setFixedHeight(32);
    m_sourceCombo->setMinimumWidth(130);
    m_sourceCombo->addItem(tr("全部来源"), QStringLiteral("all"));
    m_sourceCombo->addItem(tr("方块盒子"), QStringLiteral("blockbox"));
    m_sourceCombo->addItem(tr("拾木空间"), QStringLiteral("shimu"));
    m_sourceCombo->addItem(tr("Reden"), QStringLiteral("reden"));
    m_sourceCombo->addItem(tr("BuildSchematics"), QStringLiteral("buildschematics"));
    filterLayout->addWidget(sourceLabel);
    filterLayout->addWidget(m_sourceCombo);
    connect(m_sourceCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            &ForumSchematicListPage::onSourceChanged);

    auto *sortLabel = new QLabel(tr("排序方式:"), filterCard);
    sortLabel->setObjectName(QStringLiteral("filterLabel"));
    m_sortCombo = new QComboBox(filterCard);
    m_sortCombo->setObjectName(QStringLiteral("sortCombo"));
    m_sortCombo->setFixedHeight(32);
    m_sortCombo->setMinimumWidth(120);
    m_sortCombo->addItem(tr("最新发布"), QStringLiteral("new"));
    m_sortCombo->addItem(tr("最新回复"), QStringLiteral("latest"));
    m_sortCombo->addItem(tr("最热"), QStringLiteral("hot"));
    filterLayout->addWidget(sortLabel);
    filterLayout->addWidget(m_sortCombo);
    connect(m_sortCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int) {
                const QString sort = m_sortCombo->currentData().toString();
                if (sort == m_sort)
                    return;
                m_sort = sort;
                loadPage(1);
            });

    // ── 分类（拾木空间的板块分类，来源含拾木时才出现） ──
    m_categoryLabel = new QLabel(tr("分类:"), filterCard);
    m_categoryLabel->setObjectName(QStringLiteral("filterLabel"));
    m_categoryCombo = new QComboBox(filterCard);
    m_categoryCombo->setObjectName(QStringLiteral("sortCombo"));
    m_categoryCombo->setFixedHeight(32);
    m_categoryCombo->setMinimumWidth(120);
    m_categoryCombo->addItem(tr("全部分类"), 0);
    filterLayout->addWidget(m_categoryLabel);
    filterLayout->addWidget(m_categoryCombo);
    m_categoryCombo->hide();
    m_categoryLabel->hide();
    connect(m_categoryCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            &ForumSchematicListPage::onCategoryChanged);

    m_filterBtn = new QPushButton(tr("筛选"), filterCard);
    m_filterBtn->setObjectName(QStringLiteral("contentFilterBtn"));
    m_filterBtn->setFixedHeight(32);
    m_filterBtn->setCursor(Qt::PointingHandCursor);
    m_filterBtn->setToolTip(tr("按投影文件格式筛选"));
    updateFilterButton();
    filterLayout->addWidget(m_filterBtn);
    connect(m_filterBtn, &QPushButton::clicked, this,
            &ForumSchematicListPage::onFilterClicked);

    cardLayout->addLayout(filterLayout);
    mainLayout->addWidget(filterCard);

    // ── 拾木空间账号卡：来源含拾木时才出现 ──
    m_shimuCard = new QWidget(this);
    m_shimuCard->setObjectName(QStringLiteral("filterCard"));
    auto *shimuLayout = new QHBoxLayout(m_shimuCard);
    shimuLayout->setContentsMargins(14, 10, 14, 10);
    shimuLayout->setSpacing(12);

    // 绑定后显示拾木空间的头像（圆形），没绑定就不占位
    m_shimuAvatar = new QLabel(m_shimuCard);
    m_shimuAvatar->setFixedSize(32, 32);
    m_shimuAvatar->setAlignment(Qt::AlignCenter);
    m_shimuAvatar->hide();
    shimuLayout->addWidget(m_shimuAvatar, 0, Qt::AlignVCenter);

    auto *shimuText = new QVBoxLayout();
    shimuText->setContentsMargins(0, 0, 0, 0);
    shimuText->setSpacing(2);
    m_shimuLabel = new QLabel(m_shimuCard);
    m_shimuLabel->setObjectName(QStringLiteral("filterLabel"));
    shimuText->addWidget(m_shimuLabel);
    m_shimuHint = ForumKit::makeMuted(m_shimuCard);
    m_shimuHint->setWordWrap(true);
    shimuText->addWidget(m_shimuHint);
    shimuLayout->addLayout(shimuText, 1);

    m_shimuButton = new QPushButton(m_shimuCard);
    m_shimuButton->setObjectName(QStringLiteral("modSearchBtn"));
    m_shimuButton->setFixedHeight(32);
    m_shimuButton->setCursor(Qt::PointingHandCursor);
    connect(m_shimuButton, &QPushButton::clicked, this,
            &ForumSchematicListPage::onShimuBindClicked);
    shimuLayout->addWidget(m_shimuButton, 0, Qt::AlignVCenter);

    m_shimuCard->hide();
    mainLayout->addWidget(m_shimuCard);

    // ── 中部：投影列表 ──
    m_scroll = new QScrollArea(this);
    m_scroll->setWidgetResizable(true);
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scroll->setStyleSheet(QStringLiteral("QScrollArea{background:transparent;}"));

    auto *content = new QWidget(m_scroll);
    content->setAttribute(Qt::WA_StyledBackground, false);
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(14, 6, 14, 0);
    layout->setSpacing(8);

    // ── 状态行 ──
    m_statusLabel = ForumKit::makeMuted(content);
    m_statusLabel->setAlignment(Qt::AlignCenter);
    m_statusLabel->setWordWrap(true);
    layout->addWidget(m_statusLabel);

    // ── 列表 ──
    m_listHost = content;
    m_listLayout = new QVBoxLayout();
    m_listLayout->setContentsMargins(0, 0, 0, 0);
    m_listLayout->setSpacing(8);
    layout->addLayout(m_listLayout);

    layout->addStretch(1);

    m_scroll->setWidget(content);
    mainLayout->addWidget(m_scroll, 1);

    // ── 底部：分页栏（与其他在线资源列表页同款） ──
    m_paginationBar = new QWidget(this);
    m_paginationBar->setObjectName(QStringLiteral("modPaginationBar"));
    auto *paginationLayout = new QHBoxLayout(m_paginationBar);
    paginationLayout->setContentsMargins(14, 8, 14, 8);
    paginationLayout->setSpacing(8);
    paginationLayout->addStretch(1);

    m_firstButton = new QPushButton(tr("首页"), m_paginationBar);
    m_firstButton->setObjectName(QStringLiteral("modPageBtn"));
    m_firstButton->setFixedHeight(32);
    m_firstButton->setEnabled(false);
    connect(m_firstButton, &QPushButton::clicked, this, [this]() { loadPage(1); });
    paginationLayout->addWidget(m_firstButton);

    m_prevButton = new QPushButton(tr("上一页"), m_paginationBar);
    m_prevButton->setObjectName(QStringLiteral("modPageBtn"));
    m_prevButton->setFixedHeight(32);
    m_prevButton->setEnabled(false);
    connect(m_prevButton, &QPushButton::clicked, this, [this]() { loadPage(m_page - 1); });
    paginationLayout->addWidget(m_prevButton);

    m_pageLabel = new QLabel(tr("第 1 页"), m_paginationBar);
    m_pageLabel->setObjectName(QStringLiteral("modPageLabel"));
    m_pageLabel->setFixedHeight(32);
    m_pageLabel->setAlignment(Qt::AlignCenter);
    paginationLayout->addWidget(m_pageLabel);

    m_nextButton = new QPushButton(tr("下一页"), m_paginationBar);
    m_nextButton->setObjectName(QStringLiteral("modPageBtn"));
    m_nextButton->setFixedHeight(32);
    m_nextButton->setEnabled(false);
    connect(m_nextButton, &QPushButton::clicked, this, [this]() { loadPage(m_page + 1); });
    paginationLayout->addWidget(m_nextButton);

    m_lastButton = new QPushButton(tr("末页"), m_paginationBar);
    m_lastButton->setObjectName(QStringLiteral("modPageBtn"));
    m_lastButton->setFixedHeight(32);
    m_lastButton->setEnabled(false);
    connect(m_lastButton, &QPushButton::clicked, this, [this]() { loadPage(m_totalPages); });
    paginationLayout->addWidget(m_lastButton);

    paginationLayout->addStretch(1);
    m_paginationBar->hide();
    mainLayout->addWidget(m_paginationBar);
}

void ForumSchematicListPage::setInstancePath(const QString &path)
{
    m_instancePath = path;
}

void ForumSchematicListPage::applyPageFilter(const QString &query)
{
    const QString keyword = query.trimmed();
    if (m_searchEdit)
    {
        m_searchEdit->blockSignals(true);
        m_searchEdit->setText(keyword);
        m_searchEdit->blockSignals(false);
    }
    m_keyword = keyword;
    if (!m_threads.isEmpty() || !m_shimuPosts.isEmpty() || !m_redenItems.isEmpty()
        || !m_bsItems.isEmpty())
        renderLoaded();
}

void ForumSchematicListPage::onSearchCommitted()
{
    m_keyword = m_searchEdit->text().trimmed();
    if (!m_keyword.isEmpty())
        rememberSearchKeyword(m_keyword);
    loadPage(1);
}

void ForumSchematicListPage::rememberSearchKeyword(const QString &keyword)
{
    m_recentSearches =
        SearchSuggest::rememberKeyword(QStringLiteral("content/searchRecent/schematic"), keyword, 8);
}

void ForumSchematicListPage::setupSearchSuggestions()
{
    if (!m_searchEdit || m_suggest)
        return;

    m_suggest = new SearchSuggestPopup(this);
    m_suggest->attachTo(m_searchEdit);
    connect(m_suggest, &SearchSuggestPopup::entryActivated, this, [this](const QString &text) {
        if (!m_searchEdit)
            return;
        m_searchEdit->setText(text);
        m_searchEdit->setFocus();
        onSearchCommitted();
    });
    connect(m_suggest, &SearchSuggestPopup::suggestionRequested, this,
            &ForumSchematicListPage::refreshSearchSuggestions);

    m_suggestTimer = new QTimer(this);
    m_suggestTimer->setSingleShot(true);
    m_suggestTimer->setInterval(90);
    connect(m_suggestTimer, &QTimer::timeout, this,
            &ForumSchematicListPage::refreshSearchSuggestions);
    connect(m_searchEdit, &QLineEdit::textEdited, this, [this](const QString &) {
        if (m_suggestTimer)
            m_suggestTimer->start();
    });
}

void ForumSchematicListPage::refreshSearchSuggestions()
{
    if (!m_suggest || !m_searchEdit)
        return;

    const QString text = m_searchEdit->text().trimmed();
    if (!m_searchEdit->hasFocus()) {
        m_suggest->dismiss();
        return;
    }

    m_recentSearches =
        SearchSuggest::recentKeywords(QStringLiteral("content/searchRecent/schematic"), 8);

    if (text.isEmpty()) {
        const QVector<SearchSuggestEntry> idle =
            SearchSuggest::buildIdleContentEntries(m_recentSearches,
                                                   QStringLiteral("schematic"), 10);
        m_suggest->showEntries(idle, QString());
        return;
    }

    QStringList loadedTitles;
    loadedTitles.reserve(m_threads.size() + m_shimuPosts.size() + m_redenItems.size()
                         + m_bsItems.size());
    for (const ForumThreadInfo &thread : m_threads) {
        if (!thread.title.trimmed().isEmpty())
            loadedTitles.append(thread.title.trimmed());
    }
    for (const ShimuPostInfo &post : m_shimuPosts) {
        if (!post.title.trimmed().isEmpty())
            loadedTitles.append(post.title.trimmed());
    }
    for (const RedenSchematicInfo &item : m_redenItems) {
        if (!item.name.trimmed().isEmpty())
            loadedTitles.append(item.name.trimmed());
    }
    for (const BuildSchematicInfo &item : m_bsItems) {
        if (!item.title.trimmed().isEmpty())
            loadedTitles.append(item.title.trimmed());
    }

    const QVector<SearchSuggestEntry> entries = SearchSuggest::buildContentEntries(
        text, m_recentSearches, loadedTitles, nullptr, 8);
    m_suggest->showEntries(entries, text);
}

void ForumSchematicListPage::openPage()
{
    // 已绑定时顺手问一次最新已批能力：拾木空间新批了「下载内容文件」也能及时看到，
    // 不用重新绑定（能力有变化时 ShimuAuth 会发 profileChanged，列表自动重来）
    if (ShimuAuth::instance()->isLoggedIn())
        ShimuAuth::instance()->refreshGrantedScope([this](bool) { refreshSourceUi(); });
    loadPage(1);
}

bool ForumSchematicListPage::sourceIncludesBlockBox() const
{
    return m_source == QLatin1String("all") || m_source == QLatin1String("blockbox");
}

bool ForumSchematicListPage::sourceIncludesShimu() const
{
    return m_source == QLatin1String("all") || m_source == QLatin1String("shimu");
}

bool ForumSchematicListPage::sourceIncludesReden() const
{
    return m_source == QLatin1String("all") || m_source == QLatin1String("reden");
}

bool ForumSchematicListPage::sourceIncludesBuildSchematics() const
{
    return m_source == QLatin1String("all") || m_source == QLatin1String("buildschematics");
}

void ForumSchematicListPage::onSourceChanged(int index)
{
    if (!m_sourceCombo || index < 0)
        return;
    const QString source = m_sourceCombo->itemData(index).toString();
    if (source == m_source)
        return;
    m_source = source;
    loadPage(1);
}

bool ForumSchematicListPage::handleOAuthCallback(const QString &url)
{
    QString error;
    if (!ShimuAuth::instance()->handleCallback(url, &error))
    {
        if (!error.isEmpty())
        {
            m_statusLabel->setText(error);
            m_statusLabel->show();
        }
        return false;
    }

    // 授权回来先把来源切到拾木空间，绑定完直接就能看到拾木的投影
    if (m_sourceCombo)
    {
        const int index = m_sourceCombo->findData(QStringLiteral("shimu"));
        if (index >= 0 && m_sourceCombo->currentIndex() != index)
            m_sourceCombo->setCurrentIndex(index);
    }
    m_statusLabel->setText(tr("正在完成拾木空间账号绑定…"));
    m_statusLabel->show();
    return true;
}

void ForumSchematicListPage::refreshSourceUi()
{
    if (!m_shimuCard)
        return;

    const bool includeShimu = sourceIncludesShimu();
    m_shimuCard->setVisible(includeShimu);
    // 分类筛选只在拾木那半有意义（方块盒子那半按板块取数，用不上它）
    if (m_categoryCombo)
    {
        m_categoryCombo->setVisible(includeShimu);
        if (m_categoryLabel)
            m_categoryLabel->setVisible(includeShimu);
    }
    if (!includeShimu)
        return;

    ensureCategoriesLoaded();

    ShimuAuth *auth = ShimuAuth::instance();
    if (auth->isLoggedIn())
    {
        const QString name = auth->nickname();
        m_shimuLabel->setText(name.isEmpty() ? tr("已绑定拾木空间账号")
                                             : tr("已绑定拾木空间账号：%1").arg(name));
        if (auth->canDownloadLockedFiles())
            m_shimuHint->setText(tr("付费投影要先在拾木空间网站上买过，这里下载时才会放行。"));
        else
            m_shimuHint->setText(tr("拾木空间还没批「下载内容文件」权限：免费投影照常能下，"
                                    "需要登录才能取的内容暂时下不了；权限批下来后重新绑定一次即可获取。"));
        m_shimuButton->setText(tr("解除绑定"));
    }
    else if (auth->hasClientId())
    {
        m_shimuLabel->setText(tr("拾木空间的投影需要先绑定拾木空间账号"));
        m_shimuHint->setText(tr("绑定后才能列出并下载拾木空间的投影；只用来读公开资料和下载，不碰别的东西。"));
        m_shimuButton->setText(tr("绑定拾木空间账号"));
    }
    else
    {
        m_shimuLabel->setText(tr("拾木空间登录接入审核中"));
        m_shimuHint->setText(tr("等拾木空间把应用编号（client_id）发下来，填一次就能绑定账号。"));
        m_shimuButton->setText(tr("填入 client_id"));
    }
    refreshShimuAvatar();
}

void ForumSchematicListPage::refreshShimuAvatar()
{
    if (!m_shimuAvatar)
        return;

    ShimuAuth *auth = ShimuAuth::instance();
    const QString avatarUrl = auth->isLoggedIn() ? auth->avatarUrl() : QString();
    if (avatarUrl.isEmpty())
    {
        m_shimuAvatar->hide();
        return;
    }

    QPointer<QLabel> guard(m_shimuAvatar);
    ForumImageStore::instance()->requestImage(avatarUrl, [guard](const QImage &image) {
        if (guard.isNull())
            return;
        const QPixmap rounded = circularAvatarPixmap(image, 32);
        if (rounded.isNull())
        {
            guard->hide();
            return;
        }
        guard->setPixmap(rounded);
        guard->show();
    });
    m_shimuAvatar->show();
}

void ForumSchematicListPage::ensureCategoriesLoaded()
{
    if (!m_categoryCombo || !m_categories.isEmpty())
        return;

    ShimuProjectionApi::instance()->fetchCategories(
        [this](const QList<ShimuCategoryInfo> &categories) {
            m_categories = categories;
            if (!m_categoryCombo || categories.isEmpty())
                return;

            // 重灌会触发 currentIndexChanged：先屏蔽，灌完再恢复选中
            QSignalBlocker blocker(m_categoryCombo);
            m_categoryCombo->clear();
            m_categoryCombo->addItem(tr("全部分类"), 0);
            // 有人气空壳的分类也摆上去没意义：只留真的挂了帖子的
            for (const ShimuCategoryInfo &category : categories)
            {
                if (category.postCount > 0)
                    m_categoryCombo->addItem(
                        tr("%1（%2）").arg(category.name).arg(category.postCount),
                        category.categoryId);
            }
            const int index = m_categoryCombo->findData(m_shimuCategory);
            m_categoryCombo->setCurrentIndex(index >= 0 ? index : 0);
        });
}

void ForumSchematicListPage::onCategoryChanged(int index)
{
    if (!m_categoryCombo || index < 0)
        return;
    const int categoryId = m_categoryCombo->itemData(index).toInt();
    if (categoryId == m_shimuCategory)
        return;
    m_shimuCategory = categoryId;
    loadPage(1);
}

void ForumSchematicListPage::onShimuBindClicked()
{
    ShimuAuth *auth = ShimuAuth::instance();
    if (auth->isLoggedIn())
    {
        onShimuUnbindClicked();
        return;
    }
    if (!auth->hasClientId())
    {
        promptForClientId();
        return;
    }

    QString error;
    if (!auth->startLogin(&error))
    {
        NotificationManager::showError(this, error);
        return;
    }
    m_statusLabel->setText(tr("已在浏览器里打开拾木空间授权页，同意后会自动回到方块盒子。"));
    m_statusLabel->show();
}

void ForumSchematicListPage::onShimuUnbindClicked()
{
    // 解绑后拾木那半不能再显示：先按新状态把列表重来，再把提示压上去
    // （loadPage 自己会写「先绑定…」的状态文案，要排在它后面才不会盖掉这句）
    ShimuAuth::instance()->logout();
    loadPage(1);
    m_statusLabel->setText(tr("已解除拾木空间账号绑定"));
    m_statusLabel->show();
}

void ForumSchematicListPage::promptForClientId()
{
    bool ok = false;
    const QString value = QInputDialog::getText(
        this, tr("填入拾木空间应用编号"),
        tr("把拾木空间审核通过后下发的 client_id 粘在这里。\n"
           "它是公共客户端的公开编号，不含密钥，换机器也能重填。"),
        QLineEdit::Normal, ShimuAuth::instance()->clientId(), &ok);
    if (!ok)
        return;

    const QString clientId = value.trimmed();
    if (clientId.isEmpty())
        return;

    ShimuAuth::instance()->setClientId(clientId);
    refreshSourceUi();
    m_statusLabel->setText(tr("应用编号已保存，现在可以点「绑定拾木空间账号」了。"));
    m_statusLabel->show();
}

void ForumSchematicListPage::clearList()
{
    ForumKit::clearLayout(m_listLayout);
}

void ForumSchematicListPage::loadPage(int page)
{
    if (page < 1)
        page = 1;

    m_page = page;
    m_threads.clear();
    m_shimuPosts.clear();
    m_redenItems.clear();
    m_bsItems.clear();
    m_blockBoxError.clear();
    m_shimuError.clear();
    m_redenError.clear();
    m_bsError.clear();
    clearList();
    m_paginationBar->hide();
    // 换页 / 换来源 / 换排序都会重新进来：旧请求回来时按代号丢掉，避免半截数据混进来
    const int generation = ++m_loadGeneration;

    refreshSourceUi();

    const bool wantBlockBox = sourceIncludesBlockBox();
    const bool wantShimu = sourceIncludesShimu() && ShimuAuth::instance()->isLoggedIn();
    const bool wantReden = sourceIncludesReden();
    const bool wantBs = sourceIncludesBuildSchematics();
    m_pendingRequests = (wantBlockBox ? 1 : 0) + (wantShimu ? 1 : 0) + (wantReden ? 1 : 0)
                        + (wantBs ? 1 : 0);

    if (m_pendingRequests == 0)
    {
        m_statusLabel->setText(sourceIncludesShimu()
                                   ? tr("先绑定拾木空间账号，绑定后这里就会列出拾木空间的投影")
                                   : tr("还没有可显示的投影"));
        m_statusLabel->show();
        return;
    }

    m_statusLabel->setText(tr("正在加载投影列表…"));
    m_statusLabel->show();

    if (wantBlockBox)
        loadBlockBoxPage(page, generation);
    if (wantShimu)
        loadShimuPage(page, generation);
    if (wantReden)
        loadRedenPage(page, generation);
    if (wantBs)
        loadBuildSchematicsPage(page, generation);
}

void ForumSchematicListPage::loadBlockBoxPage(int page, int generation)
{
    ForumContentService::instance()->fetchBoardThreads(
        kSchematicBoardSlug, m_sort, page,
        [this, generation](const ForumBoard &, const QVector<ForumThreadInfo> &threads,
                           const ForumPagination &pagination) {
            if (generation != m_loadGeneration)
                return;
            // 只留挂了投影文件的帖子，投影分享板块里的普通讨论帖不进列表
            m_threads.clear();
            for (const ForumThreadInfo &thread : threads)
            {
                if (!thread.isValid() || !thread.schematic.isValid())
                    continue;
                m_threads.append(thread);
            }
            m_bbPages = qMax(1, pagination.pages);
            m_page = qMax(m_page, pagination.page);
            finishRequest();
        },
        [this, generation](const QString &message, int httpStatus) {
            if (generation != m_loadGeneration)
                return;
            m_threads.clear();
            m_blockBoxError = message;
            if (httpStatus == 401)
                emit loginRequested();
            finishRequest();
        });
}

void ForumSchematicListPage::loadShimuPage(int page, int generation)
{
    // 拾木空间只认 new / hot 两种排序，其余按最新处理
    const QString sort = m_sort == QLatin1String("hot") ? QStringLiteral("hot")
                                                        : QStringLiteral("new");

    ShimuProjectionApi::instance()->fetchPosts(
        page, kShimuPageSize, m_shimuCategory, m_keyword, sort,
        [this, generation](const QList<ShimuPostInfo> &posts, int total, int, int pageSize) {
            if (generation != m_loadGeneration)
                return;
            m_shimuPosts = posts;
            const int size = qMax(1, pageSize);
            m_shimuPages = qMax(1, (qMax(0, total) + size - 1) / size);
            finishRequest();
        },
        [this, generation](const QString &message, int) {
            if (generation != m_loadGeneration)
                return;
            m_shimuPosts.clear();
            m_shimuError = message;
            finishRequest();
        });
}

void ForumSchematicListPage::loadRedenPage(int page, int generation)
{
    // Reden 只认「最热（下载量）」和「最新（创建时间）」两种排序
    const QString order = m_sort == QLatin1String("hot") ? QStringLiteral("downloads")
                                                          : QStringLiteral("createdAt");

    RedenSchematicApi::instance()->fetchItems(
        page, kRedenPageSize, m_keyword, order,
        [this, generation](const QList<RedenSchematicInfo> &items, int total, int, int pageSize) {
            if (generation != m_loadGeneration)
                return;
            m_redenItems = items;
            const int size = qMax(1, pageSize);
            m_redenPages = qMax(1, (qMax(0, total) + size - 1) / size);
            finishRequest();
        },
        [this, generation](const QString &message, int) {
            if (generation != m_loadGeneration)
                return;
            m_redenItems.clear();
            m_redenError = message;
            finishRequest();
        });
}

void ForumSchematicListPage::loadBuildSchematicsPage(int page, int generation)
{
    BuildSchematicsApi::instance()->fetchItems(
        page, m_keyword,
        [this, generation](const QList<BuildSchematicInfo> &items, int totalPages, int, int) {
            if (generation != m_loadGeneration)
                return;
            m_bsItems = items;
            m_bsPages = qMax(1, totalPages);
            finishRequest();
        },
        [this, generation](const QString &message, int) {
            if (generation != m_loadGeneration)
                return;
            m_bsItems.clear();
            m_bsError = message;
            finishRequest();
        });
}

void ForumSchematicListPage::finishRequest()
{    if (m_pendingRequests > 0)
        --m_pendingRequests;
    if (m_pendingRequests > 0)
        return;
    renderLoaded();
}

void ForumSchematicListPage::renderLoaded()
{
    clearList();

    const QString keyword = m_keyword;

    // 方块盒子那半：关键字与格式都在本地过滤（一次只拉到一页）
    QVector<ForumThreadInfo> visibleThreads;
    for (const ForumThreadInfo &thread : m_threads)
    {
        if (!m_format.isEmpty()
            && QFileInfo(thread.schematic.fileName).suffix().compare(m_format,
                                                                    Qt::CaseInsensitive) != 0)
            continue;
        if (keyword.isEmpty()
            || thread.title.contains(keyword, Qt::CaseInsensitive)
            || thread.schematic.name.contains(keyword, Qt::CaseInsensitive)
            || thread.schematic.fileName.contains(keyword, Qt::CaseInsensitive)
            || thread.authorName.contains(keyword, Qt::CaseInsensitive))
        {
            visibleThreads.append(thread);
        }
    }

    // 拾木那半：关键字服务端已经筛过一遍，这里再本地筛一次，
    // 保证「输入框边打字边过滤」和方块盒子那半的手感一致
    QList<ShimuPostInfo> visibleShimu;
    for (const ShimuPostInfo &post : m_shimuPosts)
    {
        if (!keyword.isEmpty()
            && !post.title.contains(keyword, Qt::CaseInsensitive)
            && !post.summary.contains(keyword, Qt::CaseInsensitive)
            && !post.authorName.contains(keyword, Qt::CaseInsensitive))
            continue;
        if (!m_format.isEmpty())
        {
            bool anyMatch = false;
            for (const ShimuFileInfo &file : post.files)
            {
                if (QFileInfo(file.name).suffix().compare(m_format, Qt::CaseInsensitive) == 0)
                {
                    anyMatch = true;
                    break;
                }
            }
            if (!anyMatch)
                continue;
        }
        visibleShimu.append(post);
    }

    // Reden 那半：接口已经按关键字筛过，这里再本地筛一次（打字即时过滤）
    // Reden 只发 .litematic，筛别的格式时直接不显示
    QList<RedenSchematicInfo> visibleReden;
    if (m_format.isEmpty() || m_format == QLatin1String("litematic"))
    {
        for (const RedenSchematicInfo &item : m_redenItems)
        {
            if (!keyword.isEmpty()
                && !item.name.contains(keyword, Qt::CaseInsensitive)
                && !item.authorName.contains(keyword, Qt::CaseInsensitive)
                && !item.summary.contains(keyword, Qt::CaseInsensitive))
                continue;
            visibleReden.append(item);
        }
    }

    // BuildSchematics 那半：卡片上看不出文件格式，选了格式筛选就先不显示它
    QList<BuildSchematicInfo> visibleBs;
    if (m_format.isEmpty())
    {
        for (const BuildSchematicInfo &item : m_bsItems)
        {
            if (!keyword.isEmpty()
                && !item.title.contains(keyword, Qt::CaseInsensitive)
                && !item.category.contains(keyword, Qt::CaseInsensitive))
                continue;
            visibleBs.append(item);
        }
    }

    if (visibleThreads.isEmpty() && visibleShimu.isEmpty() && visibleReden.isEmpty()
        && visibleBs.isEmpty())
    {
        QStringList errors;
        if (!m_blockBoxError.isEmpty())
            errors << m_blockBoxError;
        if (!m_shimuError.isEmpty())
            errors << m_shimuError;
        if (!m_redenError.isEmpty())
            errors << m_redenError;
        if (!m_bsError.isEmpty())
            errors << m_bsError;

        if (!errors.isEmpty())
        {
            m_statusLabel->setText(tr("投影列表加载失败：%1").arg(errors.join(QStringLiteral("；"))));
            m_statusLabel->show();
            updatePager();
            return;
        }

        if (!m_threads.isEmpty() || !m_shimuPosts.isEmpty() || !m_redenItems.isEmpty()
            || !m_bsItems.isEmpty())
        {
            // 本页被筛空：分页留着，方便直接翻下一页继续找
            m_statusLabel->setText(keyword.isEmpty()
                                       ? tr("本页没有这种格式的投影，翻页或换个筛选看看")
                                       : tr("本页没有匹配「%1」的投影，翻页或换个筛选看看")
                                             .arg(keyword));
            m_statusLabel->show();
            updatePager();
            return;
        }

        if (sourceIncludesShimu() && !ShimuAuth::instance()->isLoggedIn())
            m_statusLabel->setText(tr("绑定拾木空间账号之后，这里就会列出拾木空间的投影"));
        else if (!keyword.isEmpty())
            m_statusLabel->setText(tr("没有搜到匹配「%1」的投影").arg(keyword));
        else if (m_source == QLatin1String("all"))
            m_statusLabel->setText(tr("各个来源里都还没有投影，去「发布」页发一个试试"));
        else if (sourceIncludesShimu())
            m_statusLabel->setText(tr("拾木空间里还没有可下载的投影"));
        else if (sourceIncludesReden())
            m_statusLabel->setText(tr("Reden 里没有找到投影"));
        else if (sourceIncludesBuildSchematics())
            m_statusLabel->setText(tr("BuildSchematics 里没有找到投影"));
        else
            m_statusLabel->setText(tr("投影分享里还没有投影帖，去「发布」页发一个试试"));
        m_statusLabel->show();
        m_paginationBar->hide();
        return;
    }

    m_statusLabel->hide();

    for (const ForumThreadInfo &thread : visibleThreads)
        renderBlockBoxCard(thread);
    for (const ShimuPostInfo &post : visibleShimu)
        renderShimuCard(post);
    for (const RedenSchematicInfo &item : visibleReden)
        renderRedenCard(item);
    for (const BuildSchematicInfo &item : visibleBs)
        renderBuildSchematicCard(item);

    updatePager();
}

void ForumSchematicListPage::renderBlockBoxCard(const ForumThreadInfo &thread)
{
    const QString displayName = schematicCardTitle(thread);
    const QString fileTip = schematicCardTip(thread);

    QStringList cardTipBits;
    if (!fileTip.isEmpty())
        cardTipBits << fileTip;
    cardTipBits << tr("单击卡片进入帖子详情");

    QStringList metaParts;
    const QString suffix = QFileInfo(thread.schematic.fileName).suffix().toUpper();
    metaParts << suffix;
    // 一帖挂了好几份（主世界 / 下界…）：先说清有几个版本，免得以为只有这一份
    if (thread.schematic.versionCount() > 1)
        metaParts << tr("%1 个版本").arg(thread.schematic.versionCount());
    if (thread.schematic.fileSize > 0)
        metaParts << ForumKit::humanFileSize(thread.schematic.fileSize);
    metaParts << tr("%1 次下载").arg(thread.schematic.downloads);
    metaParts << (thread.authorName.isEmpty() ? tr("作者未知") : thread.authorName);
    metaParts << tr("%1 评论").arg(thread.comments);

    const ProjectionCardParts parts = createProjectionCard(
        m_listHost, displayName, tr("方块盒子"), QString(),
        QList<QPair<QString, QString>>(), metaParts,
        displayName.left(1).toUpper(),
        /*previewUrl*/ QString(), /*previewReferer*/ QString(),
        cardTipBits.join(QStringLiteral("\n")));
    auto *card = parts.card;
    auto *rowLayout = parts.row;

    auto *btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(4);
    btnLayout->setContentsMargins(0, 0, 0, 0);

    const int threadId = thread.id;
    const QString fileName = thread.schematic.fileName;
    // 整张卡可点：单击（不拖拽）直接进帖子详情
    card->onClick = [this, threadId]() { emit threadOpenRequested(threadId); };
    QPushButton *downloadButton = makeProjectionActionButton(
        card, QStringLiteral(":/Images/Icons/download.svg"), tr("下载到实例"), true);
    connect(downloadButton, &QPushButton::clicked, this,
            [this, threadId, displayName, fileName]() {
                downloadSchematic(threadId, displayName, fileName);
            });
    btnLayout->addWidget(downloadButton);

    QPushButton *openThreadButton = makeProjectionActionButton(
        card, QStringLiteral(":/Images/Icons/external_link.svg"), tr("看原帖"), false);
    connect(openThreadButton, &QPushButton::clicked, this,
            [this, threadId]() { emit threadOpenRequested(threadId); });
    btnLayout->addWidget(openThreadButton);
    rowLayout->addLayout(btnLayout);

    m_listLayout->addWidget(card);
}

void ForumSchematicListPage::renderShimuCard(const ShimuPostInfo &post)
{
    const QString displayName =
        post.title.trimmed().isEmpty() ? tr("未命名投影") : post.title.trimmed();

    QStringList tipBits;
    tipBits << (post.summary.trimmed().isEmpty() ? displayName : post.summary.trimmed());
    tipBits << tr("单击卡片查看详情");

    QStringList metaParts;
    metaParts << post.categoryName;
    if (post.files.size() > 1)
        metaParts << tr("%1 个文件").arg(post.files.size());
    if (post.totalSize() > 0)
        metaParts << ForumKit::humanFileSize(post.totalSize());
    metaParts << (post.authorName.isEmpty() ? tr("作者未知") : post.authorName);
    // 发布日期（只取年月日，时间太长放不下）
    if (post.createTime.size() >= 10)
        metaParts << post.createTime.left(10);
    if (post.commentCount > 0)
        metaParts << tr("%1 评论").arg(post.commentCount);

    QList<QPair<QString, QString>> badges;
    if (post.isFeatured)
        badges << qMakePair(tr("精华"), QString());
    const QString price = shimuPriceText(post);
    if (!price.isEmpty())
        badges << qMakePair(price, post.purchased ? QStringLiteral("neutral")
                                                  : QStringLiteral("warning"));

    const ProjectionCardParts parts = createProjectionCard(
        m_listHost, displayName, tr("拾木空间"), QStringLiteral("warning"), badges,
        metaParts, initialOf(displayName), post.previewImageUrl(), QString(),
        tipBits.join(QStringLiteral("\n")));
    auto *card = parts.card;
    auto *rowLayout = parts.row;

    auto *btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(4);
    btnLayout->setContentsMargins(0, 0, 0, 0);

    const ShimuPostInfo postCopy = post;
    // 整张卡可点：单击（不拖拽）直接进应用内的投影帖详情
    card->onClick = [this, postCopy]() { emit shimuPostOpenRequested(postCopy); };
    QPushButton *downloadButton = makeProjectionActionButton(
        card, QStringLiteral(":/Images/Icons/download.svg"),
        post.isPaid && !post.purchased ? tr("付费投影，先去拾木空间购买") : tr("下载到实例"),
        true);
    connect(downloadButton, &QPushButton::clicked, this, [this, postCopy]() {
        if (postCopy.isPaid && !postCopy.purchased)
        {
            const QString message = tr("这份投影是付费内容（¥%1），要先去拾木空间买过才能下载。")
                                        .arg(QString::number(postCopy.payAmount, 'f', 2));
            m_statusLabel->setText(message);
            m_statusLabel->show();
            NotificationManager::showInfo(this, message);
            QDesktopServices::openUrl(QUrl(ShimuProjectionApi::webUrlFor(postCopy)));
            return;
        }
        if (postCopy.files.isEmpty())
        {
            m_statusLabel->setText(tr("这条帖子里没有可下载的投影文件"));
            m_statusLabel->show();
            return;
        }
        if (postCopy.files.size() == 1)
        {
            downloadShimuFile(postCopy, postCopy.files.first());
            return;
        }
        // 一帖挂了多份（主世界 / 下界 / 不同版本）：让用户自己挑
        QMenu menu(this);
        for (const ShimuFileInfo &file : postCopy.files)
        {
            const QString label =
                file.size > 0
                    ? tr("%1（%2）").arg(file.name, ForumKit::humanFileSize(file.size))
                    : file.name;
            QAction *action = menu.addAction(label);
            connect(action, &QAction::triggered, this,
                    [this, postCopy, file]() { downloadShimuFile(postCopy, file); });
        }
        menu.exec(QCursor::pos());
    });
    btnLayout->addWidget(downloadButton);

    QPushButton *openButton = makeProjectionActionButton(
        card, QStringLiteral(":/Images/Icons/overview.svg"), tr("查看详情"), false);
    connect(openButton, &QPushButton::clicked, this,
            [this, postCopy]() { emit shimuPostOpenRequested(postCopy); });
    btnLayout->addWidget(openButton);
    rowLayout->addLayout(btnLayout);

    m_listLayout->addWidget(card);
}

void ForumSchematicListPage::renderRedenCard(const RedenSchematicInfo &item)
{
    const QString displayName = item.name.trimmed().isEmpty() ? tr("未命名投影") : item.name.trimmed();

    QStringList tipBits;
    tipBits << displayName;
    if (!item.summary.isEmpty())
        tipBits << item.summary;
    if (!item.sourceLink.isEmpty())
        tipBits << tr("原作者链接：%1").arg(item.sourceLink);
    tipBits << tr("单击卡片看详情");

    QStringList metaParts;
    if (!item.tags.isEmpty())
        metaParts << item.tags.first();
    metaParts << item.newestVersion();
    if (item.downloads > 0)
        metaParts << tr("%1 次下载").arg(item.downloads);
    metaParts << (item.authorName.isEmpty() ? tr("作者未知") : item.authorName);
    metaParts << dateOfMillis(item.updatedAt);

    QList<QPair<QString, QString>> badges;
    if (item.isGenerator())
        badges << qMakePair(tr("参数生成"), QStringLiteral("warning"));

    const ProjectionCardParts parts = createProjectionCard(
        m_listHost, displayName, tr("Reden"), QStringLiteral("info"), badges,
        metaParts, initialOf(displayName), item.imageUrl,
        QStringLiteral("https://redenmc.com/"),
        tipBits.join(QStringLiteral("\n")));
    auto *card = parts.card;
    auto *rowLayout = parts.row;

    auto *btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(4);
    btnLayout->setContentsMargins(0, 0, 0, 0);

    const RedenSchematicInfo itemCopy = item;
    // 整张卡可点：单击进应用内的投影详情页（生成型在详情页里说明去网站生成）
    card->onClick = [this, itemCopy]() { emit redenItemOpenRequested(itemCopy); };
    if (item.isGenerator())
    {
        // 参数生成型要在网站上按尺寸现生成，启动器里下不到文件
        QPushButton *generateButton = makeProjectionActionButton(
            card, QStringLiteral(":/Images/Icons/globe.svg"),
            tr("参数生成型投影，点这里去 Reden 网站生成并下载"), true);
        connect(generateButton, &QPushButton::clicked, this, [this, itemCopy]() {
            m_statusLabel->setText(tr("参数生成型投影要在 Reden 网站上按尺寸生成，已用浏览器打开原帖"));
            m_statusLabel->show();
            QDesktopServices::openUrl(QUrl(RedenSchematicApi::webUrlFor(itemCopy)));
        });
        btnLayout->addWidget(generateButton);
    }
    else
    {
        QPushButton *downloadButton = makeProjectionActionButton(
            card, QStringLiteral(":/Images/Icons/download.svg"), tr("下载到实例"), true);
        connect(downloadButton, &QPushButton::clicked, this,
                [this, itemCopy]() { downloadRedenItem(itemCopy); });
        btnLayout->addWidget(downloadButton);
    }
    QPushButton *openButton = makeProjectionActionButton(
        card, QStringLiteral(":/Images/Icons/overview.svg"), tr("查看详情"), false);
    connect(openButton, &QPushButton::clicked, this,
            [this, itemCopy]() { emit redenItemOpenRequested(itemCopy); });
    btnLayout->addWidget(openButton);
    rowLayout->addLayout(btnLayout);

    m_listLayout->addWidget(card);
}

void ForumSchematicListPage::renderBuildSchematicCard(const BuildSchematicInfo &item)
{
    const QString displayName = item.title.trimmed();

    QStringList metaParts;
    metaParts << item.category;
    metaParts << item.version;
    metaParts << item.dimension;

    const ProjectionCardParts parts = createProjectionCard(
        m_listHost, displayName, tr("BuildSchematics"), QStringLiteral("neutral"),
        QList<QPair<QString, QString>>(), metaParts, initialOf(displayName),
        item.previewUrl, QString(),
        tr("%1\n单击卡片看详情：作者、适配版本、方块数、材料清单和下载都在启动器里")
            .arg(displayName));
    auto *card = parts.card;
    auto *rowLayout = parts.row;

    auto *btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(4);
    btnLayout->setContentsMargins(0, 0, 0, 0);

    const BuildSchematicInfo itemCopy = item;
    // 整张卡可点：单击进应用内的投影详情页
    card->onClick = [this, itemCopy]() { emit buildSchematicOpenRequested(itemCopy); };
    QPushButton *openButton = makeProjectionActionButton(
        card, QStringLiteral(":/Images/Icons/overview.svg"),
        tr("查看详情（作者 / 材料清单 / 下载）"), true);
    connect(openButton, &QPushButton::clicked, this,
            [this, itemCopy]() { emit buildSchematicOpenRequested(itemCopy); });
    btnLayout->addWidget(openButton);
    rowLayout->addLayout(btnLayout);

    m_listLayout->addWidget(card);
}

void ForumSchematicListPage::updatePager()
{
    // 各来源各有自己的总页数，取大的那个：少的那个翻到头就只显示其它来源
    m_totalPages = 1;
    if (sourceIncludesBlockBox())
        m_totalPages = qMax(m_totalPages, m_bbPages);
    if (sourceIncludesShimu() && ShimuAuth::instance()->isLoggedIn())
        m_totalPages = qMax(m_totalPages, m_shimuPages);
    if (sourceIncludesReden())
        m_totalPages = qMax(m_totalPages, m_redenPages);
    if (sourceIncludesBuildSchematics())
        m_totalPages = qMax(m_totalPages, m_bsPages);

    m_pageLabel->setText(tr("第 %1/%2 页").arg(m_page).arg(m_totalPages));
    // 与其他在线资源列表页一致：只有一页时不占底部位置
    m_paginationBar->setVisible(m_totalPages > 1);
    m_firstButton->setEnabled(m_page > 1);
    m_prevButton->setEnabled(m_page > 1);
    m_nextButton->setEnabled(m_page < m_totalPages);
    m_lastButton->setEnabled(m_page < m_totalPages);
}

void ForumSchematicListPage::updateFilterButton()
{
    if (!m_filterBtn)
        return;
    const bool active = !m_format.isEmpty();
    m_filterBtn->setText(active ? tr("筛选 · 1") : tr("筛选"));
    m_filterBtn->setProperty("active", active);
    m_filterBtn->style()->unpolish(m_filterBtn);
    m_filterBtn->style()->polish(m_filterBtn);
}

void ForumSchematicListPage::onFilterClicked()
{
    ResourceFilterDialog dialog(
        tr("投影筛选"),
        tr("按投影文件格式筛选：选出想看的格式后，列表只留下这一种；选「全部格式」恢复。\n"
           "Reden 只发 Litematica（.litematic）；BuildSchematics 那份要进详情页才看得到格式，"
           "筛格式时先不列出来。"),
        tr("文件格式"), this);

    QVector<QPair<QString, QString>> options;
    options.append({QString(), tr("全部格式")});
    options.append({QStringLiteral("litematic"), tr("Litematica（.litematic）")});
    options.append({QStringLiteral("schem"), tr("WorldEdit（.schem）")});
    options.append({QStringLiteral("schematic"), tr("旧版 WorldEdit（.schematic）")});
    options.append({QStringLiteral("nbt"), tr("结构方块（.nbt）")});
    dialog.setSelectedId(m_format);
    dialog.setOptions(options);

    connect(&dialog, &ResourceFilterDialog::filterApplied, this,
            [this](const QString &id) {
                if (id == m_format)
                    return;
                m_format = id;
                updateFilterButton();
                renderLoaded();
            });
    dialog.exec();
}

void ForumSchematicListPage::downloadSchematic(int threadId, const QString &displayName,
                                               const QString &fileName)
{
    // 目标实例还没有 schematics 目录：顺手装上投影模组并把目录建出来，
    // 下载完 Litematica 就能直接读到
    if (!m_instancePath.isEmpty())
    {
        const QString dirPath = SchematicDownloadTarget::schematicsDir(m_instancePath);
        if (!QDir(dirPath).exists())
        {
            if (!SchematicDownloadTarget::hasProjectionMod(m_instancePath))
                emit projectionModMissing();
            QDir().mkpath(dirPath);
        }
    }

    m_statusLabel->setText(tr("正在获取 %1 的下载地址…").arg(displayName));
    m_statusLabel->show();

    ForumContentService::instance()->fetchSchematicDownload(
        threadId, 0,
        [this, displayName, fileName](const ForumSchematicDownload &download) {
            if (!download.isValid())
            {
                m_statusLabel->setText(tr("拿不到投影下载地址，稍后再试"));
                m_statusLabel->show();
                return;
            }

            QString rawName = download.filename.trimmed();
            if (rawName.isEmpty())
                rawName = fileName.trimmed();
            QString targetName = QFileInfo(rawName).fileName();
            if (targetName.isEmpty())
                targetName = QStringLiteral("projection.litematic");

            // 有实例就一键存进实例的 schematics；还没选实例时让用户自己挑位置，不让下载走空
            QString targetPath;
            if (!m_instancePath.isEmpty())
            {
                const QString dirPath = SchematicDownloadTarget::schematicsDir(m_instancePath);
                if (!QDir().mkpath(dirPath))
                {
                    m_statusLabel->setText(tr("实例的 schematics 文件夹建不出来，检查一下实例目录"));
                    m_statusLabel->show();
                    return;
                }
                targetPath = SchematicDownloadTarget::uniquePath(dirPath, targetName);
            }
            else
            {
                targetPath = QFileDialog::getSaveFileName(window(), tr("保存投影文件"), targetName);
                if (targetPath.isEmpty())
                {
                    m_statusLabel->setText(tr("已取消保存"));
                    m_statusLabel->show();
                    return;
                }
            }

            m_statusLabel->setText(tr("正在下载 %1 …").arg(displayName));
            m_statusLabel->show();

            auto *manager = new QNetworkAccessManager(this);
            QNetworkRequest request{QUrl(download.url)};
            request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("BlockBoxLauncher"));
            request.setTransferTimeout(300000);

            QNetworkReply *reply = manager->get(request);
            connect(reply, &QNetworkReply::finished, this,
                    [this, reply, manager, targetPath, displayName]() {
                        reply->deleteLater();
                        manager->deleteLater();

                        const QByteArray data = reply->readAll();
                        if (reply->error() != QNetworkReply::NoError || data.isEmpty())
                        {
                            m_statusLabel->setText(tr("%1 下载失败，请检查网络后再试").arg(displayName));
                            m_statusLabel->show();
                            return;
                        }

                        QFile file(targetPath);
                        if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size())
                        {
                            m_statusLabel->setText(tr("投影文件写不进目标目录，检查一下磁盘空间"));
                            m_statusLabel->show();
                            return;
                        }
                        file.close();

                        m_statusLabel->hide();
                        NotificationManager::showSuccess(
                            this, tr("「%1」已保存").arg(QFileInfo(targetPath).fileName()));
                        emit projectionSaved();
                    });
        },
        [this](const QString &message, int httpStatus) {
            m_statusLabel->setText(tr("获取下载地址失败：%1").arg(message));
            m_statusLabel->show();
            if (httpStatus == 401)
                emit loginRequested();
        });
}

QString ForumSchematicListPage::targetPathForShimuFile(const ShimuFileInfo &file)
{
    return resolveTargetPath(file.name);
}

QString ForumSchematicListPage::resolveTargetPath(const QString &fileName)
{
    QString targetName = QFileInfo(fileName).fileName().trimmed();
    if (targetName.isEmpty())
        targetName = QStringLiteral("projection.litematic");

    if (m_instancePath.isEmpty())
        return QFileDialog::getSaveFileName(window(), tr("保存投影文件"), targetName);

    const QString dirPath = SchematicDownloadTarget::schematicsDir(m_instancePath);
    if (!QDir(dirPath).exists())
    {
        if (!SchematicDownloadTarget::hasProjectionMod(m_instancePath))
            emit projectionModMissing();
    }
    if (!QDir().mkpath(dirPath))
        return QString();

    return SchematicDownloadTarget::uniquePath(dirPath, targetName);
}

void ForumSchematicListPage::downloadShimuFile(const ShimuPostInfo &post,
                                               const ShimuFileInfo &file)
{
    const QString targetPath = targetPathForShimuFile(file);
    if (targetPath.isEmpty())
    {
        m_statusLabel->setText(tr("已取消保存"));
        m_statusLabel->show();
        return;
    }

    // 走任务体系：底部任务栏有进度、速度，还能随时取消（与模组 / 资源包下载一致）
    const bool intoInstance = !m_instancePath.isEmpty();
    const QString taskId = DownloadTaskManager::instance()->addTaskWithType(
        intoInstance ? QFileInfo(m_instancePath).fileName() : QString(),
        intoInstance ? m_instancePath : QString(),
        QString(), QStringList(),
        intoInstance ? TaskType::ContentDownload : TaskType::DirectDownload);
    DownloadTaskManager::instance()->updateTaskStatus(
        taskId, DownloadTaskStatus::Downloading, tr("正在下载「%1」").arg(file.name));
    DownloadTaskManager::instance()->updateTaskCurrentFile(taskId, file.name);

    const QString displayName = file.name;
    const QString downloadId = ShimuProjectionApi::instance()->downloadFile(
        post, file, targetPath,
        [taskId, displayName](qint64 received, qint64 total) {
            if (total <= 0)
                return;
            DownloadTaskManager::instance()->updateTaskFileProgress(
                taskId, displayName, received, total);
            DownloadTaskManager::instance()->updateTaskProgressPercent(
                taskId, static_cast<int>(received * 100 / total));
        },
        [this, taskId, targetPath]() {
            DownloadTaskManager::instance()->updateTaskStatus(
                taskId, DownloadTaskStatus::Completed, tr("已保存"));
            NotificationManager::showSuccess(
                this, tr("「%1」已保存").arg(QFileInfo(targetPath).fileName()));
            emit projectionSaved();
        },
        [this, taskId](const QString &message, int httpStatus) {
            DownloadTaskManager::instance()->updateTaskStatus(
                taskId, DownloadTaskStatus::Failed, message);
            m_statusLabel->setText(message);
            m_statusLabel->show();
            // 要绑定 / 重新绑定才能下的：引导去账号页
            if (httpStatus == 401)
                emit loginRequested();
        },
        [this, taskId]() {
            DownloadTaskManager::instance()->updateTaskStatus(taskId, DownloadTaskStatus::Cancelled);
            m_statusLabel->hide();
        });
    if (downloadId.isEmpty())
        return; // 同步就失败了：fail 回调已经把任务标成失败并给出原因

    // 任务栏上的「取消」由这里接管：中止请求即可，后续收尾在 cancelled 回调里
    DownloadTaskManager::instance()->bindTaskController(
        taskId, this, [downloadId](TaskControlAction action) {
            if (action != TaskControlAction::Cancel)
                return false;
            ShimuProjectionApi::instance()->cancelDownload(downloadId);
            return true;
        });
}

void ForumSchematicListPage::downloadRedenItem(const RedenSchematicInfo &item)
{
    if (item.isGenerator())
    {
        m_statusLabel->setText(tr("参数生成型投影要在 Reden 网站上按尺寸生成，已用浏览器打开原帖"));
        m_statusLabel->show();
        QDesktopServices::openUrl(QUrl(RedenSchematicApi::webUrlFor(item)));
        return;
    }

    // 列表接口不带文件清单：点下载时再要一次详情
    m_statusLabel->setText(tr("正在获取「%1」的文件清单…").arg(item.name));
    m_statusLabel->show();

    const RedenSchematicInfo itemCopy = item;
    RedenSchematicApi::instance()->fetchAttachments(
        itemCopy,
        [this, itemCopy](const QList<RedenAttachmentInfo> &attachments) {
            if (attachments.isEmpty())
            {
                m_statusLabel->setText(tr("Reden 这边没有给出可下载的投影文件，去网页看看"));
                m_statusLabel->show();
                QDesktopServices::openUrl(QUrl(RedenSchematicApi::webUrlFor(itemCopy)));
                return;
            }
            if (attachments.size() == 1)
            {
                downloadRedenAttachment(itemCopy, attachments.first());
                return;
            }
            // 一份投影挂了好几份文件（主世界 / 下界…）：让用户自己挑
            QMenu menu(this);
            for (const RedenAttachmentInfo &attachment : attachments)
            {
                const QString label =
                    attachment.size > 0
                        ? tr("%1（%2）").arg(attachment.name,
                                            ForumKit::humanFileSize(attachment.size))
                        : attachment.name;
                QAction *action = menu.addAction(label);
                connect(action, &QAction::triggered, this,
                        [this, itemCopy, attachment]() {
                            downloadRedenAttachment(itemCopy, attachment);
                        });
            }
            menu.exec(QCursor::pos());
        },
        [this](const QString &message, int) {
            m_statusLabel->setText(message);
            m_statusLabel->show();
        });
}

void ForumSchematicListPage::downloadRedenAttachment(const RedenSchematicInfo &item,
                                                     const RedenAttachmentInfo &attachment)
{
    const QString targetPath = resolveTargetPath(attachment.name);
    if (targetPath.isEmpty())
    {
        m_statusLabel->setText(tr("已取消保存"));
        m_statusLabel->show();
        return;
    }

    const bool intoInstance = !m_instancePath.isEmpty();
    const QString taskId = DownloadTaskManager::instance()->addTaskWithType(
        intoInstance ? QFileInfo(m_instancePath).fileName() : QString(),
        intoInstance ? m_instancePath : QString(),
        QString(), QStringList(),
        intoInstance ? TaskType::ContentDownload : TaskType::DirectDownload);
    DownloadTaskManager::instance()->updateTaskStatus(
        taskId, DownloadTaskStatus::Downloading, tr("正在下载「%1」").arg(attachment.name));
    DownloadTaskManager::instance()->updateTaskCurrentFile(taskId, attachment.name);

    const QString displayName = attachment.name;
    const QString downloadId = RedenSchematicApi::instance()->downloadAttachment(
        item, attachment.index, targetPath,
        [taskId, displayName](qint64 received, qint64 total) {
            if (total <= 0)
                return;
            DownloadTaskManager::instance()->updateTaskFileProgress(
                taskId, displayName, received, total);
            DownloadTaskManager::instance()->updateTaskProgressPercent(
                taskId, static_cast<int>(received * 100 / total));
        },
        [this, taskId, targetPath]() {
            DownloadTaskManager::instance()->updateTaskStatus(
                taskId, DownloadTaskStatus::Completed, tr("已保存"));
            m_statusLabel->hide();
            NotificationManager::showSuccess(
                this, tr("「%1」已保存").arg(QFileInfo(targetPath).fileName()));
            emit projectionSaved();
        },
        [this, taskId, item](const QString &message, int httpStatus) {
            DownloadTaskManager::instance()->updateTaskStatus(
                taskId, DownloadTaskStatus::Failed, message);
            m_statusLabel->setText(message);
            m_statusLabel->show();
            // 文件在网盘 / 要网站上现生成：直接把人送到原帖
            if (httpStatus == RedenSchematicApi::kNeedsBrowserStatus)
                QDesktopServices::openUrl(QUrl(RedenSchematicApi::webUrlFor(item)));
        },
        [this, taskId]() {
            DownloadTaskManager::instance()->updateTaskStatus(taskId, DownloadTaskStatus::Cancelled);
            m_statusLabel->hide();
        });
    if (downloadId.isEmpty())
        return; // 同步就失败了：fail 回调已经把任务标成失败并给出原因

    DownloadTaskManager::instance()->bindTaskController(
        taskId, this, [downloadId](TaskControlAction action) {
            if (action != TaskControlAction::Cancel)
                return false;
            RedenSchematicApi::instance()->cancelDownload(downloadId);
            return true;
        });
}
