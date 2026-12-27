/**
 * @file   CommunitySkinPage.cpp
 * @brief  资源页「皮肤」子页实现：方块皮肤站皮肤库
 * @author BlockBox Team
 * @date   2026-11-22
 */

#include "CommunitySkinPage.h"

#include <QColor>
#include <QComboBox>
#include <QEvent>
#include <QFont>
#include <QGridLayout>
#include <QLinearGradient>
#include <QRadialGradient>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPainter>
#include <QPainterPath>
#include <QPixmapCache>
#include <QPointer>
#include <QPushButton>
#include <QScrollArea>
#include <QSurfaceFormat>
#include <QTimer>
#include <QUrlQuery>
#include <QVBoxLayout>

#include "components/ContentViewSwitch.h"
#include "components/ForumKit.h"
#include "components/MasonryContentCard.h"
#include "components/SearchSuggestPopup.h"
#include "components/Skin3DWidget.h"
#include "../layouts/FlowLayout.h"
#include "../layouts/MasonryLayout.h"
#include "utils/ForumAccountService.h"
#include "utils/IconHelper.h"
#include "utils/SkinDownloader.h"
#include "utils/ThemeManager.h"
#include "utils/SearchSuggestSource.h"

namespace {

/** 每页作品数（与皮肤站网页版一致） */
constexpr int kPageSize = 24;

/** 列表式卡片：左边一颗皮肤头部图标 + 名字 / 作者和点赞 */
constexpr int kListCardHeight = 76;
constexpr int kListIconSize = 48;

/** 瀑布流卡片：卡片宽度与模组等在线资源列表一致，封面区展示 3D 皮肤模型 */
constexpr int kMasonryCardWidth = 260;
constexpr int kMasonryCardBorder = 1;
constexpr int kMasonryBannerHeight = 200;
constexpr int kModelPreviewSize = 256;

/** 3D 预览视角（正面偏侧一点、略微俯视，能看清整只模型） */
constexpr float kPreviewTheta = 0.55f;
constexpr float kPreviewPhi = 1.22f;
constexpr float kPreviewRadius = 3.2f;

/** 名字太长时截断，避免卡片被撑开 */
QString displayName(const QString &name)
{
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty())
        return QObject::tr("未命名皮肤");
    if (trimmed.length() > 16)
        return trimmed.left(15) + QStringLiteral("…");
    return trimmed;
}

/** 卡片底部的作者与点赞行（列表式 / 瀑布流共用） */
QString cardMetaText(const SkinLibraryItem &item)
{
    if (item.ownerName.isEmpty())
        return QObject::tr("♥ %1").arg(item.likes);
    return QObject::tr("%1 · ♥ %2").arg(item.ownerName).arg(item.likes);
}

/** 从皮肤纹理裁出头部头像；按设备像素比取图，高分屏保持像素清晰 */
QPixmap headPixmapFor(const QImage &skin, int logicalSize, qreal dpr)
{
    if (skin.isNull())
        return {};
    const qreal ratio = qMax<qreal>(1.0, dpr);
    const int px = qMax(1, qRound(logicalSize * ratio));
    const QImage head = SkinDownloader::cropHeadPortrait(skin, px);
    if (head.isNull())
        return {};
    QPixmap pixmap = QPixmap::fromImage(head);
    pixmap.setDevicePixelRatio(ratio);
    return pixmap;
}

} // namespace

CommunitySkinPage::CommunitySkinPage(QWidget *parent)
    : QWidget(parent)
{
    buildUi();
}

void CommunitySkinPage::buildUi()
{
    m_net = new QNetworkAccessManager(this);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 10, 20, 10);
    mainLayout->setSpacing(0);

    // ── 顶部：搜索 / 排序 / 模型筛选（与其他在线资源列表页同款玻璃态卡片） ──
    auto *filterCard = new QWidget(this);
    filterCard->setObjectName(QStringLiteral("filterCard"));
    auto *cardLayout = new QVBoxLayout(filterCard);
    cardLayout->setContentsMargins(14, 10, 14, 10);
    cardLayout->setSpacing(10);

    auto *searchLayout = new QHBoxLayout();
    searchLayout->setContentsMargins(0, 0, 0, 0);
    m_searchEdit = new QLineEdit(filterCard);
    m_searchEdit->setObjectName(QStringLiteral("modSearchEdit"));
    m_searchEdit->setPlaceholderText(tr("搜索皮肤站作品"));
    m_searchEdit->setClearButtonEnabled(true);
    m_searchEdit->setFixedHeight(36);
    m_searchEdit->addAction(IconHelper::loadColoredIcon(
                                QStringLiteral(":/Images/Icons/search.svg"),
                                QColor(ThemeManager::instance()->currentThemeColor()), 18),
                            QLineEdit::LeadingPosition);
    searchLayout->addWidget(m_searchEdit);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, [this]() {
        m_query = m_searchEdit->text().trimmed();
        loadPage(1);
    });

    auto *searchButton = new QPushButton(tr("搜索"), filterCard);
    searchButton->setObjectName(QStringLiteral("modSearchBtn"));
    searchButton->setFixedHeight(36);
    searchButton->setFixedWidth(80);
    connect(searchButton, &QPushButton::clicked, this, [this]() {
        m_query = m_searchEdit->text().trimmed();
        loadPage(1);
    });
    searchLayout->addWidget(searchButton);
    cardLayout->addLayout(searchLayout);

    // 排序 / 模型筛选行：与「模组」「投影」等在线资源列表页同一个流式布局，
    // 窗口变窄时整行自动换行，不会把右边的筛选框挤到界外
    auto *filterLayout = new FlowLayout(nullptr, 0, 10, 8);

    auto *sortLabel = new QLabel(tr("排序方式:"), filterCard);
    sortLabel->setObjectName(QStringLiteral("filterLabel"));
    m_sortCombo = new QComboBox(filterCard);
    m_sortCombo->setObjectName(QStringLiteral("sortCombo"));
    m_sortCombo->setFixedHeight(32);
    m_sortCombo->setMinimumWidth(120);
    m_sortCombo->addItem(tr("最热"), QStringLiteral("hot"));
    m_sortCombo->addItem(tr("最新"), QStringLiteral("new"));
    filterLayout->addWidget(sortLabel);
    filterLayout->addWidget(m_sortCombo);
    connect(m_sortCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        m_sort = m_sortCombo->currentData().toString();
        loadPage(1);
    });

    auto *modelLabel = new QLabel(tr("模型:"), filterCard);
    modelLabel->setObjectName(QStringLiteral("filterLabel"));
    m_modelCombo = new QComboBox(filterCard);
    m_modelCombo->setObjectName(QStringLiteral("sortCombo"));
    m_modelCombo->setFixedHeight(32);
    m_modelCombo->setMinimumWidth(110);
    m_modelCombo->addItem(tr("全部模型"), QString());
    m_modelCombo->addItem(tr("Classic（经典）"), QStringLiteral("classic"));
    m_modelCombo->addItem(tr("Slim（纤细）"), QStringLiteral("slim"));
    filterLayout->addWidget(modelLabel);
    filterLayout->addWidget(m_modelCombo);
    connect(m_modelCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        m_model = m_modelCombo->currentData().toString();
        loadPage(1);
    });

    // 视图切换（列表式 / 瀑布流），偏好按页面记住
    m_viewMode = ContentViewSwitch::loadPersisted(QStringLiteral("community_skins"),
                                                 ContentViewSwitch::Masonry);
    m_viewSwitch = new ContentViewSwitch(filterCard);
    m_viewSwitch->setViewMode(m_viewMode);
    filterLayout->addWidget(m_viewSwitch);
    connect(m_viewSwitch, &ContentViewSwitch::viewModeChanged,
            this, &CommunitySkinPage::onViewModeChanged);

    cardLayout->addLayout(filterLayout);
    mainLayout->addWidget(filterCard);

    // ── 中部：皮肤卡片网格 ──
    m_scroll = new QScrollArea(this);
    m_scroll->setWidgetResizable(true);
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scroll->setStyleSheet(QStringLiteral("QScrollArea{background:transparent;}"));

    auto *content = new QWidget(m_scroll);
    content->setAttribute(Qt::WA_StyledBackground, false);
    auto *contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(14, 6, 14, 0);
    contentLayout->setSpacing(8);

    m_statusLabel = ForumKit::makeMuted(content);
    m_statusLabel->setAlignment(Qt::AlignCenter);
    m_statusLabel->setWordWrap(true);
    contentLayout->addWidget(m_statusLabel);

    // 卡片容器：列表式 / 瀑布流共用；切换视图时只换布局并重建当前页卡片
    m_cardHost = new QWidget(content);
    m_cardHost->setAttribute(Qt::WA_StyledBackground, false);
    contentLayout->addWidget(m_cardHost);

    contentLayout->addStretch(1);

    m_scroll->setWidget(content);
    mainLayout->addWidget(m_scroll, 1);

    // ── 底部：分页栏（与其他在线资源列表页同款：首页 / 上一页 / 页码 / 下一页 / 末页） ──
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

void CommunitySkinPage::openPage()
{
    loadPage(1);
}

void CommunitySkinPage::applyPageFilter(const QString &query)
{
    m_searchEdit->setText(query);
    m_query = query.trimmed();
    loadPage(1);
}

void CommunitySkinPage::onSearchCommitted()
{
    m_query = m_searchEdit->text().trimmed();
    if (!m_query.isEmpty())
        rememberSearchKeyword(m_query);
    loadPage(1);
}

void CommunitySkinPage::rememberSearchKeyword(const QString &keyword)
{
    m_recentSearches =
        SearchSuggest::rememberKeyword(QStringLiteral("content/searchRecent/skin"), keyword, 8);
}

void CommunitySkinPage::setupSearchSuggestions()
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
            &CommunitySkinPage::refreshSearchSuggestions);

    m_suggestTimer = new QTimer(this);
    m_suggestTimer->setSingleShot(true);
    m_suggestTimer->setInterval(90);
    connect(m_suggestTimer, &QTimer::timeout, this,
            &CommunitySkinPage::refreshSearchSuggestions);
    connect(m_searchEdit, &QLineEdit::textEdited, this, [this](const QString &) {
        if (m_suggestTimer)
            m_suggestTimer->start();
    });
}

void CommunitySkinPage::refreshSearchSuggestions()
{
    if (!m_suggest || !m_searchEdit)
        return;

    const QString text = m_searchEdit->text().trimmed();
    if (!m_searchEdit->hasFocus()) {
        m_suggest->dismiss();
        return;
    }

    m_recentSearches =
        SearchSuggest::recentKeywords(QStringLiteral("content/searchRecent/skin"), 8);

    if (text.isEmpty()) {
        const QVector<SearchSuggestEntry> idle =
            SearchSuggest::buildIdleContentEntries(m_recentSearches,
                                                   QStringLiteral("skin"), 10);
        m_suggest->showEntries(idle, QString());
        return;
    }

    QStringList loadedTitles;
    loadedTitles.reserve(m_skins.size());
    for (const SkinLibraryItem &item : m_skins) {
        if (!item.name.trimmed().isEmpty())
            loadedTitles.append(item.name.trimmed());
    }

    const QVector<SearchSuggestEntry> entries = SearchSuggest::buildContentEntries(
        text, m_recentSearches, loadedTitles, nullptr, 8);
    m_suggest->showEntries(entries, text);
}

bool CommunitySkinPage::eventFilter(QObject *watched, QEvent *event)
{
    // 点卡片打开整页详情（与 ResourcesPage 卡片的点击处理同款）
    if (event->type() == QEvent::MouseButtonRelease)
    {
        if (auto *card = qobject_cast<QWidget *>(watched))
        {
            const QVariant id = card->property("skinId");
            if (id.isValid())
            {
                for (const SkinLibraryItem &item : m_skins)
                {
                    if (item.id == id.toInt())
                    {
                        emit skinDetailRequested(item);
                        break;
                    }
                }
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}

void CommunitySkinPage::showStatus(const QString &text, bool error)
{
    m_statusLabel->setText(text);
    const bool dark = ThemeManager::instance()->currentTheme() != ThemeManager::LightTheme;
    if (error)
        m_statusLabel->setStyleSheet(dark
            ? QStringLiteral("color:#ff6b6b;background:#5d2d2d;border:1px solid #8d4d4d;"
                             "border-radius:9px;padding:6px 10px;")
            : QStringLiteral("color:#c62828;background:#fdecea;border:1px solid #f3c5c2;"
                             "border-radius:9px;padding:6px 10px;"));
    else
        m_statusLabel->setStyleSheet(QString());
}

void CommunitySkinPage::loadPage(int page)
{
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("sort"), m_sort);
    query.addQueryItem(QStringLiteral("page"), QString::number(qMax(1, page)));
    query.addQueryItem(QStringLiteral("page_size"), QString::number(kPageSize));
    if (!m_query.isEmpty())
        query.addQueryItem(QStringLiteral("q"), m_query);
    if (!m_model.isEmpty())
        query.addQueryItem(QStringLiteral("model"), m_model);

    showStatus(tr("正在加载皮肤库…"));
    getJson(QStringLiteral("/api/library?") + query.toString(QUrl::FullyEncoded),
            [this](bool ok, int httpStatus, const QJsonObject &root) {
                if (!ok)
                {
                    if (httpStatus == 401 || httpStatus == 403)
                    {
                        showStatus(tr("皮肤站需要登录后才能浏览，请先登录论坛账号。"), true);
                        emit loginRequested();
                    }
                    else
                    {
                        showStatus(tr("连不上皮肤站，检查网络后再试。"), true);
                    }
                    return;
                }

                m_skins.clear();
                const int myId = ForumAccountService::instance()->user().id;
                for (const QJsonValue &value : root.value(QStringLiteral("items")).toArray())
                {
                    const QJsonObject object = value.toObject();
                    SkinLibraryItem item;
                    item.id = object.value(QStringLiteral("id")).toInt();
                    item.kind = object.value(QStringLiteral("kind")).toString(QStringLiteral("skin"));
                    item.name = object.value(QStringLiteral("name")).toString();
                    item.model = object.value(QStringLiteral("model")).toString(QStringLiteral("classic"));
                    item.url = object.value(QStringLiteral("url")).toString();
                    item.likes = object.value(QStringLiteral("likes")).toInt();
                    item.downloads = object.value(QStringLiteral("downloads")).toInt();
                    const QJsonObject owner = object.value(QStringLiteral("owner")).toObject();
                    item.ownerName = owner.value(QStringLiteral("player_name")).toString();
                    if (item.ownerName.isEmpty())
                        item.ownerName = owner.value(QStringLiteral("username")).toString();
                    item.mine = myId > 0 && owner.value(QStringLiteral("id")).toInt() == myId;
                    // 本页只做皮肤；皮肤库若混入披风就跳过
                    if (item.id <= 0 || item.kind != QLatin1String("skin"))
                        continue;
                    m_skins.append(item);
                }
                m_page = qMax(1, root.value(QStringLiteral("page")).toInt());
                m_totalPages = qMax(1, root.value(QStringLiteral("pages")).toInt());
                m_total = root.value(QStringLiteral("total")).toInt();
                renderLoaded();
            });
}

void CommunitySkinPage::renderLoaded()
{
    if (m_skins.isEmpty())
    {
        clearCards();
        showStatus(m_query.isEmpty() ? tr("皮肤库还是空的，换个条件再试试。")
                                     : tr("没有找到相关作品，换个关键词或筛选条件再试试。"), true);
        updatePager();
        return;
    }

    rebuildCards();
    showStatus(tr("皮肤库共 %1 件作品").arg(m_total));
    updatePager();
}

void CommunitySkinPage::onViewModeChanged(ContentViewSwitch::ViewMode mode)
{
    if (m_viewMode == mode)
        return;
    m_viewMode = mode;
    ContentViewSwitch::savePersisted(QStringLiteral("community_skins"), mode);
    if (!m_skins.isEmpty())
        rebuildCards();
}

void CommunitySkinPage::clearCards()
{
    for (QWidget *card : m_cardWidgets)
    {
        if (!card)
            continue;
        card->hide();
        card->deleteLater();
    }
    m_cardWidgets.clear();

    // 旧布局在重建时整个换掉；卡片已经隐藏并排队删除，不会再叠在新视图上
    if (m_gridLayout)
    {
        delete m_gridLayout;
        m_gridLayout = nullptr;
    }
    if (m_masonryLayout)
    {
        delete m_masonryLayout;
        m_masonryLayout = nullptr;
    }
}

void CommunitySkinPage::rebuildCards()
{
    clearCards();
    if (!m_cardHost)
        return;

    if (m_viewMode == ContentViewSwitch::List)
    {
        // 列表式：一条一行，左侧图标就是皮肤头部
        m_gridLayout = new QGridLayout(m_cardHost);
        m_gridLayout->setContentsMargins(0, 0, 0, 0);
        m_gridLayout->setSpacing(8);
        m_gridLayout->setAlignment(Qt::AlignTop);
        int row = 0;
        for (const SkinLibraryItem &item : m_skins)
            m_gridLayout->addWidget(createListCard(item), row++, 0);
    }
    else
    {
        // 瀑布流：卡片封面区显示整只 3D 皮肤模型
        m_masonryLayout = new MasonryLayout(m_cardHost, 0, 12, 12);
        m_masonryLayout->setContentsMargins(0, 0, 0, 0);
        for (const SkinLibraryItem &item : m_skins)
            m_masonryLayout->addWidget(createMasonryCard(item));
    }
}

QWidget *CommunitySkinPage::createListCard(const SkinLibraryItem &item)
{
    auto *card = new QWidget(m_cardHost);
    card->setObjectName(QStringLiteral("modCardListItem"));
    card->setFixedHeight(kListCardHeight);
    card->setCursor(Qt::PointingHandCursor);
    card->setProperty("skinId", item.id);
    card->installEventFilter(this);

    auto *mainLayout = new QHBoxLayout(card);
    mainLayout->setContentsMargins(14, 12, 14, 12);
    mainLayout->setSpacing(14);

    auto *icon = new QLabel(card);
    icon->setFixedSize(kListIconSize, kListIconSize);
    icon->setAlignment(Qt::AlignCenter);
    icon->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    {
        // 头部加载前的占位：同色系字母块，不会一开始就空一块
        const QString name = item.name.trimmed();
        const QString letter = name.isEmpty() ? QStringLiteral("?") : name.left(1).toUpper();
        QColor c1, c2;
        MasonryContentCard::paletteForSeed(QStringLiteral("skin:%1").arg(item.id), c1, c2);
        const qreal dpr = qMax<qreal>(1.0, icon->devicePixelRatioF());
        QPixmap placeholder = MasonryContentCard::makeLogoPixmap(
            c1, c2, letter, qRound(kListIconSize * dpr));
        placeholder.setDevicePixelRatio(dpr);
        icon->setPixmap(placeholder);
    }
    mainLayout->addWidget(icon);

    auto *info = new QWidget(card);
    info->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    auto *infoLayout = new QVBoxLayout(info);
    infoLayout->setContentsMargins(0, 0, 0, 0);
    infoLayout->setSpacing(6);

    auto *name = new QLabel(displayName(item.name), info);
    name->setObjectName(QStringLiteral("modCardName"));
    infoLayout->addWidget(name);

    auto *meta = new QLabel(cardMetaText(item), info);
    meta->setObjectName(QStringLiteral("forumMuted"));
    meta->setWordWrap(false);
    infoLayout->addWidget(meta);
    mainLayout->addWidget(info, 1);

    m_cardWidgets.append(card);

    // 列表式图标只取头部，异步回填（字节走页面缓存）
    const QPointer<QLabel> iconGuard(icon);
    const QString url = item.url;
    fetchPng(url, [this, iconGuard, url](bool ok, const QByteArray &data) {
        if (!iconGuard)
            return;
        QImage skin;
        if (ok)
            skin.loadFromData(data);
        const QPixmap head = headPixmapFor(skin, kListIconSize, iconGuard->devicePixelRatioF());
        if (head.isNull())
        {
            iconGuard->clear();
            iconGuard->setText(tr("失败"));
            return;
        }
        iconGuard->setPixmap(head);
    });

    return card;
}

QWidget *CommunitySkinPage::createMasonryCard(const SkinLibraryItem &item)
{
    auto *card = new QWidget(m_cardHost);
    card->setObjectName(QStringLiteral("contentCard"));
    card->setFixedWidth(kMasonryCardWidth);
    card->setCursor(Qt::PointingHandCursor);
    card->setProperty("skinId", item.id);
    card->installEventFilter(this);

    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(kMasonryCardBorder, kMasonryCardBorder,
                                   kMasonryCardBorder, kMasonryCardBorder);
    cardLayout->setSpacing(0);

    auto *banner = new QLabel(card);
    banner->setObjectName(QStringLiteral("contentCardBanner"));
    banner->setFixedSize(kMasonryCardWidth - 2 * kMasonryCardBorder, kMasonryBannerHeight);
    banner->setAlignment(Qt::AlignCenter);
    banner->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    banner->setPixmap(composeCardBanner(item, QImage(), QPixmap()));
    cardLayout->addWidget(banner);

    auto *body = new QWidget(card);
    body->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    auto *bodyLayout = new QVBoxLayout(body);
    bodyLayout->setContentsMargins(12, 14, 12, 12);
    bodyLayout->setSpacing(6);

    auto *name = new QLabel(displayName(item.name), body);
    name->setObjectName(QStringLiteral("modCardName"));
    bodyLayout->addWidget(name);

    auto *meta = new QLabel(cardMetaText(item), body);
    meta->setObjectName(QStringLiteral("forumMuted"));
    meta->setWordWrap(false);
    bodyLayout->addWidget(meta);
    bodyLayout->addStretch(1);
    cardLayout->addWidget(body);

    m_cardWidgets.append(card);

    // 封面区：整只皮肤先离屏渲染成 3D 模型再贴进横幅；拿不到 GL 时退回头部图标
    const QPointer<QLabel> bannerGuard(banner);
    fetchPng(item.url, [this, bannerGuard, item](bool ok, const QByteArray &data) {
        if (!bannerGuard)
            return;
        QImage skin;
        if (ok)
            skin.loadFromData(data);
        if (skin.isNull())
        {
            bannerGuard->clear();
            bannerGuard->setText(tr("加载失败"));
            return;
        }
        bannerGuard->setText(QString());
        const QPixmap model = renderModelPreview(skin, item.model, item.url);
        bannerGuard->setPixmap(composeCardBanner(item, skin, model));
    });

    return card;
}

QPixmap CommunitySkinPage::composeCardBanner(const SkinLibraryItem &item, const QImage &skin,
                                             const QPixmap &modelPreview) const
{
    const int w = kMasonryCardWidth - 2 * kMasonryCardBorder;
    const int h = kMasonryBannerHeight;
    QPixmap banner(w, h);
    banner.fill(Qt::transparent);

    // 皮肤头部的主色用来铺底色，3D 模型和卡片色调是一套的
    const QImage headImage = SkinDownloader::cropHeadPortrait(skin, 96);
    const QPixmap head = QPixmap::fromImage(headImage);
    QColor c1, c2;
    if (!MasonryContentCard::paletteForIcon(head, c1, c2))
        MasonryContentCard::paletteForSeed(QStringLiteral("skin:%1").arg(item.id), c1, c2);

    QPainter p(&banner);
    p.setRenderHint(QPainter::Antialiasing, true);
    QPainterPath clip;
    clip.addRoundedRect(QRectF(0, 0, w, h), 16, 16);
    p.setClipPath(clip);

    QLinearGradient gradient(0, 0, w, h);
    gradient.setColorAt(0.0, c1);
    gradient.setColorAt(1.0, c2);
    p.fillRect(QRect(0, 0, w, h), gradient);

    // 左上角一点柔光，和模组瀑布流封面同一套观感
    QRadialGradient glow(w * 0.22, h * 0.26, w * 0.75);
    glow.setColorAt(0.0, QColor(255, 255, 255, 70));
    glow.setColorAt(0.55, Qt::transparent);
    p.fillRect(QRect(0, 0, w, h), glow);

    const bool headFallback = modelPreview.isNull();
    const QPixmap visual = headFallback ? head : modelPreview;
    if (!visual.isNull())
    {
        const int maxW = w - 24;
        const int maxH = h - 16;
        const QPixmap scaled = visual.scaled(maxW, maxH, Qt::KeepAspectRatio,
                                             headFallback ? Qt::FastTransformation
                                                          : Qt::SmoothTransformation);
        p.drawPixmap((w - scaled.width()) / 2, (h - scaled.height()) / 2, scaled);
    }
    else
    {
        // 皮肤还没回来时先放名字首字
        const QString trimmed = item.name.trimmed();
        const QString letter = trimmed.isEmpty() ? QStringLiteral("?") : trimmed.left(1).toUpper();
        QFont font = p.font();
        font.setBold(true);
        font.setPixelSize(qRound(h * 0.42));
        p.setFont(font);
        p.setPen(QColor(255, 255, 255, 235));
        p.drawText(QRectF(0, 0, w, h), Qt::AlignCenter, letter);
    }
    p.end();
    return banner;
}

QPixmap CommunitySkinPage::renderModelPreview(const QImage &skin, const QString &model,
                                              const QString &url)
{
    if (skin.isNull() || url.isEmpty() || m_previewUnavailable)
        return {};

    const QString cacheKey = QStringLiteral("skin_model3d:%1:%2:%3")
                                 .arg(url, model).arg(kModelPreviewSize);
    QPixmap cached;
    if (QPixmapCache::find(cacheKey, &cached))
        return cached;

    if (!m_previewRenderer)
    {
        // 隐藏的 GL 控件只负责离屏出图，不参与布局；不用时一直不显示
        auto *renderer = new Skin3DWidget(this);
        renderer->setFixedSize(kModelPreviewSize, kModelPreviewSize);
        renderer->setAutoRotate(false);
        renderer->setBackgroundColor(QColor(0, 0, 0, 0));
        QSurfaceFormat format = renderer->format();
        format.setAlphaBufferSize(8);
        renderer->setFormat(format);
        renderer->setViewAngles(kPreviewTheta, kPreviewPhi, kPreviewRadius);
        m_previewRenderer = renderer;
    }

    const QString modelType = model == QLatin1String("slim") ? QStringLiteral("slim")
                                                              : QStringLiteral("classic");
    if (m_previewModel != modelType)
    {
        m_previewRenderer->setModelType(modelType == QLatin1String("slim")
                                            ? SkinModelType::Slim
                                            : SkinModelType::Default);
        m_previewModel = modelType;
    }
    m_previewRenderer->setSkin(skin);
    m_previewRenderer->setViewAngles(kPreviewTheta, kPreviewPhi, kPreviewRadius);

    const QImage frame = m_previewRenderer->grabFramebuffer();
    if (frame.isNull())
    {
        // 这台机器拿不到 GL 上下文：后续卡片直接走头部图标兜底，不反复重试
        m_previewUnavailable = true;
        return {};
    }

    // 预览图按像素大小参与后面的圆角横幅合成，不受屏幕缩放影响
    QImage normalized = frame;
    normalized.setDevicePixelRatio(1.0);
    QPixmap preview = QPixmap::fromImage(normalized);
    preview.setDevicePixelRatio(1.0);
    QPixmapCache::insert(cacheKey, preview);
    return preview;
}

void CommunitySkinPage::updatePager()
{
    // 页码文案与「模组」「投影」等在线资源列表页一致
    m_pageLabel->setText(tr("第 %1/%2 页").arg(m_page).arg(m_totalPages));
    m_firstButton->setEnabled(m_page > 1);
    m_prevButton->setEnabled(m_page > 1);
    m_nextButton->setEnabled(m_page < m_totalPages);
    m_lastButton->setEnabled(m_page < m_totalPages);
    // 只有一页时不占底部位置，和其他在线资源列表页一样
    m_paginationBar->setVisible(m_totalPages > 1);
}

// ── 网络小工具（与皮肤站整页 / 作品详情页同款逻辑） ────────────────────

QString CommunitySkinPage::skinSiteBaseUrl() const
{
    const QString fromEnv = qEnvironmentVariable("BLOCKBOX_SKIN_SITE_URL").trimmed();
    if (!fromEnv.isEmpty())
    {
        // 只去掉结尾的斜杠：QString::remove('/') 会把 "http://" 里的斜杠一起删掉
        QString base = fromEnv;
        while (base.endsWith(QLatin1Char('/')))
            base.chop(1);
        return base;
    }
    return QStringLiteral("https://skin.mcblockbox.top");
}

void CommunitySkinPage::sendRequest(const QString &path, const QString &method,
                                    const QByteArray &contentType, const QByteArray &body, JsonCb done)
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
    else
        reply = m_net->get(request);

    connect(reply, &QNetworkReply::finished, this, [this, reply, done]() {
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QByteArray raw = reply->readAll();
        reply->deleteLater();

        if (status <= 0)
        {
            if (done) done(false, status, QJsonObject());
            return;
        }
        QJsonParseError parseError{};
        const QJsonDocument doc = QJsonDocument::fromJson(raw, &parseError);
        if (status >= 400)
        {
            QJsonObject errorRoot;
            if (doc.isObject())
                errorRoot = doc.object();
            if (done) done(false, status, errorRoot);
            return;
        }
        // PNG 等非 JSON 回包：当成成功但内容为空
        QJsonObject root;
        if (parseError.error == QJsonParseError::NoError && doc.isObject())
            root = doc.object();
        if (done) done(true, status, root);
    });
}

void CommunitySkinPage::getJson(const QString &path, JsonCb done)
{
    sendRequest(path, QStringLiteral("GET"), QByteArray(), QByteArray(), std::move(done));
}

void CommunitySkinPage::fetchPng(const QString &url, const std::function<void(bool, const QByteArray &)> &done)
{
    if (url.isEmpty())
    {
        if (done) done(false, QByteArray());
        return;
    }
    if (m_pngCache.contains(url))
    {
        if (done) done(true, m_pngCache.value(url));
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
        if (done) done(ok, raw);
    });
}
