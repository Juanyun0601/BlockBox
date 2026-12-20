#include "SearchPage.h"
#include "components/CardHoverReveal.h"
#include "components/CardMetaLabel.h"

#include <algorithm>

#include <QHash>
#include <QKeyEvent>
#include <QLinearGradient>
#include <QPainter>
#include <QPointer>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollBar>
#include <QSizePolicy>
#include <QStyle>

#include "components/ForumKit.h"
#include "components/SearchSuggestPopup.h"
#include "layouts/FlowLayout.h"
#include "utils/AiSearchSummary.h"
#include "utils/ForumAccountService.h"
#include "utils/IconHelper.h"
#include "utils/CartManager.h"
#include "components/NotificationManager.h"
#include "utils/McimHelper.h"
#include "utils/SettingsManager.h"
#include "utils/ThemeManager.h"
#include "utils/UiMetrics.h"
#include "utils/mod/SearchQueryResolver.h"
#include "utils/search/SearchMatch.h"
#include "utils/SearchSuggestSource.h"

namespace {

constexpr int kRequestPageSize = 24;   // 每个下载源请求的条数
constexpr int kMaxOnlineCards = 24;    // 在线资源最多展示的卡片数
constexpr int kMaxForumCards = 12;     // 论坛帖子最多展示的卡片数
constexpr int kIconSize = 40;          // 与 #modCardIcon 的 40x40 一致，避免像素被裁
constexpr int kSearchDebounceMs = 450;
/** 本地结果防抖：比联网短得多，既保「随手出」，又不至于每敲一个字就重排整个结果区 */
constexpr int kLocalDebounceMs = 120;
/** 联网部分超时兜底：超过这个时间就不再等，先把现有结果收尾 */
constexpr int kSearchWatchdogMs = 15000;
constexpr int kMaxRecentKeywords = 6;  // 最近搜索记几条
/** 联想词一次给几条：再多就盖住结果区，反而不好挑 */
constexpr int kMaxSuggestEntries = 8;
constexpr int kMaxHighlightRanges = 32;
/** AI 总结：结果稳定一会儿再请求，且结果太少（补全提示就能解决）时不值得花一次模型调用 */
constexpr int kSummaryDelayMs = 700;
/** 联网迟迟不回来时，到这个时间点就先用已有结果总结 */
constexpr int kSummaryFallbackMs = 8000;
constexpr int kSummaryMinResults = 3;
constexpr int kSummaryMaxDigestItems = 10;

/** AI 总结的开关键（设置 → AI 助手 → 搜索 AI 总结） */
const char *kAiSummaryEnabledKey = "ai/searchSummary";

/** 最近搜索的存储键（QSettings） */
const char *kRecentKeywordsKey = "search/recentKeywords";

/** 内容类型键 → ContentType；返回 false 表示不是启动器认识的类型（如 Bukkit 插件） */
bool contentTypeOfKind(const QString &kind, ContentType *type)
{
    static const QHash<QString, ContentType> kKindMap = {
        {QStringLiteral("mod"), ContentType::Mod},
        {QStringLiteral("modpack"), ContentType::Modpack},
        {QStringLiteral("resourcepack"), ContentType::ResourcePack},
        {QStringLiteral("shader"), ContentType::ShaderPack},
        {QStringLiteral("datapack"), ContentType::DataPack},
        {QStringLiteral("world"), ContentType::World},
    };
    const auto it = kKindMap.constFind(kind);
    if (it == kKindMap.constEnd())
        return false;
    if (type)
        *type = it.value();
    return true;
}

QString formatCount(qint64 n)
{
    if (n < 10000)
        return QString::number(n);
    if (n < 100000000)
        return QString::number(n / 10000.0, 'f', 1) + QStringLiteral(" 万");
    return QString::number(n / 100000000.0, 'f', 1) + QStringLiteral(" 亿");
}

QString sourceLabelOf(const ModInfo &info)
{
    if (info.isCrossSourceMerged())
        return QObject::tr("双源");
    if (info.source == QStringLiteral("curseforge"))
        return QStringLiteral("CurseForge");
    if (info.source == QStringLiteral("modrinth"))
        return QStringLiteral("Modrinth");
    return info.source;
}

/** 单行简介：去掉换行与连续空白，过长时截断 */
QString singleLine(const QString &text, int maxChars = 120)
{
    QString out = text.simplified();
    if (out.length() > maxChars)
        out = out.left(maxChars) + QStringLiteral("…");
    return out;
}

/** 本地结果的图标渐变配色：按跳转目标分类着色，扫一眼就能分清类型 */
void localIconColors(const LocalSearchHit &hit, const QColor &themeColor,
                     QColor &c1, QColor &c2)
{
    switch (hit.action) {
    case LocalSearchHit::LaunchGame:
        c1 = QColor(0x34, 0xA8, 0x53);
        c2 = QColor(0x1E, 0x7A, 0x38);
        break;
    case LocalSearchHit::JavaInstance:
    case LocalSearchHit::BedrockInstance:
    case LocalSearchHit::RustInstance:
        c1 = QColor(0x3B, 0xA5, 0x3F);
        c2 = QColor(0x2B, 0x7A, 0x2E);
        break;
    case LocalSearchHit::LocalMod:
        c1 = QColor(0xE8, 0x8C, 0x30);
        c2 = QColor(0xB5, 0x66, 0x1B);
        break;
    case LocalSearchHit::InstanceContent:
        c1 = QColor(0x38, 0xB0, 0xA8);
        c2 = QColor(0x26, 0x7E, 0x78);
        break;
    case LocalSearchHit::Server:
        c1 = QColor(0x2E, 0x9E, 0xD9);
        c2 = QColor(0x1B, 0x6E, 0xA3);
        break;
    case LocalSearchHit::FavoriteFolder:
    case LocalSearchHit::OnlineFavorite:
        c1 = QColor(0xE3, 0xA5, 0x1C);
        c2 = QColor(0xAF, 0x7A, 0x0F);
        break;
    case LocalSearchHit::Plugin:
        c1 = QColor(0x8B, 0x5C, 0xF6);
        c2 = QColor(0x6A, 0x3E, 0xCC);
        break;
    case LocalSearchHit::Task:
        c1 = QColor(0x64, 0x74, 0x8B);
        c2 = QColor(0x44, 0x52, 0x66);
        break;
    case LocalSearchHit::Friend:
        c1 = QColor(0x63, 0x66, 0xF1);
        c2 = QColor(0x43, 0x38, 0xCA);
        break;
    case LocalSearchHit::LibraryDoc:
        c1 = QColor(0x0E, 0xA5, 0x8C);
        c2 = QColor(0x0B, 0x77, 0x66);
        break;
    case LocalSearchHit::ForumUser:
        c1 = QColor(0xEC, 0x48, 0x99);
        c2 = QColor(0xBE, 0x18, 0x5D);
        break;
    case LocalSearchHit::SettingsItem:
        c1 = QColor(0x64, 0x74, 0x8B);
        c2 = QColor(0x3E, 0x4A, 0x5C);
        break;
    case LocalSearchHit::Feature:
    default:
        c1 = themeColor;
        c2 = themeColor.darker(135);
        break;
    }
}

} // namespace

SearchPage::SearchPage(QWidget *parent)
    : QWidget(parent)
{
    initAPIs();
    initUI();
}

SearchPage::~SearchPage() = default;

void SearchPage::initAPIs()
{
    m_networkManager = new QNetworkAccessManager(this);

    m_curseforgeAPI = new CurseForgeAPI(this);
    const QString apiKey = SettingsManager::instance()->property("curseforge_api_key").toString();
    if (!apiKey.isEmpty())
        m_curseforgeAPI->setApiKey(apiKey);
    // 全局搜索不限定 classId：一次拿到模组 / 整合包 / 资源包 / 光影等全部类型的在线资源，
    // 每条的 classId 会在解析阶段写进 ModInfo::contentKind
    m_curseforgeAPI->setClassId(QString());

    m_modrinthAPI = new ModrinthAPI(this);

    applyMCIMSetting();

    connect(m_curseforgeAPI, &CurseForgeAPI::searchCompleted, this,
            &SearchPage::onCurseforgeSearchCompleted);
    connect(m_curseforgeAPI, &CurseForgeAPI::searchFailed, this,
            [this](const QString &) { onCurseforgeSearchFailed(); });
    connect(m_modrinthAPI, &ModrinthAPI::searchCompleted, this,
            &SearchPage::onModrinthSearchCompleted);
    connect(m_modrinthAPI, &ModrinthAPI::searchFailed, this,
            [this](const QString &) { onModrinthSearchFailed(); });

    m_queryResolver = new SearchQueryResolver(this);
    connect(m_queryResolver, &SearchQueryResolver::resolved, this,
            [this](quint64 requestId, const QString &, const QString &keyword, const QString &) {
                onQueryResolved(requestId, keyword);
            });

    // 本地数据源：功能 / 实例 / 实例内容 / 服务器 / 收藏 / 插件 / 任务 / 聊天收藏 /
    // 教程即时出，模组（后台扫描）、好友与社区用户（网络）异步补上
    m_localProvider = new LocalSearchProvider(this);
    connect(m_localProvider, &LocalSearchProvider::modsFound, this,
            [this](const QVector<LocalSearchHit> &hits) { appendLocalResults(hits); });
    connect(m_localProvider, &LocalSearchProvider::friendsFound, this,
            [this](const QVector<LocalSearchHit> &hits) { appendLocalResults(hits); });
    connect(m_localProvider, &LocalSearchProvider::usersFound, this,
            [this](const QString &keyword, const QVector<LocalSearchHit> &hits) {
                // 回包可能对应上一个关键词：只认当前这一轮
                if (keyword.compare(m_rawKeyword, Qt::CaseInsensitive) != 0)
                    return;
                appendLocalResults(hits);
            });

    m_debounceTimer = new QTimer(this);
    m_debounceTimer->setSingleShot(true);
    m_debounceTimer->setInterval(kSearchDebounceMs);
    connect(m_debounceTimer, &QTimer::timeout, this, [this]() {
        performSearch(m_searchInput->text().trimmed());
    });

    m_localTimer = new QTimer(this);
    m_localTimer->setSingleShot(true);
    m_localTimer->setInterval(kLocalDebounceMs);
    connect(m_localTimer, &QTimer::timeout, this, [this]() {
        if (!m_searchInput)
            return;
        const QString keyword = m_searchInput->text().trimmed();
        if (!keyword.isEmpty())
            searchLocalOnly(keyword);
    });

    // 联网部分全挂住时（断网、接口无响应）不能让界面一直停在「正在搜索…」：
    // 超时后先把已经拿到的结果收尾，晚到的回包按旧关键词丢弃
    m_watchdogTimer = new QTimer(this);    m_watchdogTimer->setSingleShot(true);
    m_watchdogTimer->setInterval(kSearchWatchdogMs);
    connect(m_watchdogTimer, &QTimer::timeout, this, [this]() {
        if (!m_searchActive)
            return;
        m_searchTimedOut = true;
        finishSearch();
    });

    // 搜索结果 AI 总结（一次性非流式请求，与 AI 助手页互不干扰）
    m_summarizer = new AiSearchSummary(this);
    connect(m_summarizer, &AiSearchSummary::finished, this,
            [this](const QString &keyword, const QString &summary) {
                // 回包可能对应上一个关键词：只认当前这一轮
                if (keyword.compare(m_rawKeyword, Qt::CaseInsensitive) != 0)
                    return;
                if (!m_summaryCard || !m_summaryBody)
                    return;
                m_summaryBody->setText(summary);
                m_summaryBody->setVisible(true);
                setSummaryTip(tr("由 AI 生成，仅供参考"), true, true);
                m_summaryCard->setVisible(true);
            });
    connect(m_summarizer, &AiSearchSummary::failed, this,
            [this](const QString &keyword, const QString &error) {
                if (keyword.compare(m_rawKeyword, Qt::CaseInsensitive) != 0)
                    return;
                if (!m_summaryCard || !m_summaryBody)
                    return;
                m_summaryBody->setText(tr("AI 总结暂时不可用：%1").arg(error));
                m_summaryBody->setVisible(true);
                setSummaryTip(tr("配置好 AI 模型后可以再试一次"), true, false);
                m_summaryCard->setVisible(true);
            });

    // 结果落定后再总结：在线资源比本地慢，太早请求会只看到半截结果
    m_summaryTimer = new QTimer(this);
    m_summaryTimer->setSingleShot(true);
    m_summaryTimer->setInterval(kSummaryDelayMs);
    connect(m_summaryTimer, &QTimer::timeout, this, [this]() { requestAiSummary(false); });

    // 联网部分慢到离谱（接口卡住 / 镜像不通）时，别让用户干等：先用已拿到的结果总结
    m_summaryFallbackTimer = new QTimer(this);
    m_summaryFallbackTimer->setSingleShot(true);
    m_summaryFallbackTimer->setInterval(kSummaryFallbackMs);
    connect(m_summaryFallbackTimer, &QTimer::timeout, this, [this]() {
        if (!m_searchActive || !shouldSummarize())
            return;
        if (m_summaryKeyword.compare(m_rawKeyword, Qt::CaseInsensitive) == 0)
            return;
        requestAiSummary(true);
    });
}

void SearchPage::applyMCIMSetting()
{
    const QVariant mcimVal = SettingsManager::instance()->property("use_mcim");
    const bool useMcim = mcimVal.isValid() ? mcimVal.toBool() : true;
    m_curseforgeAPI->setBaseUrl(useMcim ? QStringLiteral("https://mod.mcimirror.top/curseforge")
                                        : QStringLiteral("https://api.curseforge.com"));
    m_modrinthAPI->setBaseUrl(useMcim ? QStringLiteral("https://mod.mcimirror.top/modrinth")
                                      : QStringLiteral("https://api.modrinth.com"));
}

void SearchPage::setSearchFocus()
{
    if (!m_searchInput)
        return;
    m_searchInput->setFocus();
    m_searchInput->selectAll();
}

void SearchPage::setLocalContext(const QString &instancePath, bool bedrockEdition)
{
    if (m_localProvider)
        m_localProvider->setInstanceContext(instancePath, bedrockEdition);
}

void SearchPage::setLibraryCachePath(const QString &path)
{
    if (m_localProvider)
        m_localProvider->setLibraryCachePath(path);
}

void SearchPage::setSettingsRows(const QVector<SettingsRowHit> &rows)
{
    if (m_localProvider)
        m_localProvider->setSettingsRows(rows);
}

void SearchPage::clearSearch()
{
    if (m_searchInput) {
        m_searchInput->blockSignals(true);
        m_searchInput->clear();
        m_searchInput->blockSignals(false);
    }
    m_debounceTimer->stop();
    if (m_localTimer)
        m_localTimer->stop();
    if (m_watchdogTimer)
        m_watchdogTimer->stop();
    if (m_suggestTimer)
        m_suggestTimer->stop();
    if (m_suggest)
        m_suggest->dismiss();
    ++m_queryToken;
    m_searchActive = false;
    m_pendingRequests = 0;
    m_rawKeyword.clear();
    m_onlineKeyword.clear();
    resetResults();
    updateEmptyState();
}

QWidget *SearchPage::createSearchBar()
{
    auto *container = new QWidget();
    auto *layout = new QHBoxLayout(container);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->setAlignment(Qt::AlignCenter);

    m_searchInput = new QLineEdit(container);
    m_searchInput->setObjectName("searchHeroInput");
    m_searchInput->setPlaceholderText(
        tr("搜索实例、模组、存档、服务器、设置、教程、在线资源与社区帖子..."));
    m_searchInput->setClearButtonEnabled(true);
    m_searchInput->setFixedHeight(52);
    m_searchInput->setMinimumWidth(320);
    m_searchInput->setMaximumWidth(820);
    m_searchInput->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    const QColor themeColor(ThemeManager::instance()->currentThemeColor());
    m_searchInput->addAction(IconHelper::loadColoredIcon(QStringLiteral(":/Images/Icons/search.svg"),
                                                        themeColor, 20),
                             QLineEdit::LeadingPosition);
    // 两侧留伸缩：窗口再宽搜索框也不会被拉到通栏，窄窗口下按比例收缩
    layout->addStretch(1);
    layout->addWidget(m_searchInput, 3);
    layout->addStretch(1);

    // 键盘选择结果（↑↓ 移动、回车打开、Esc 清空）走输入框的事件过滤器
    m_searchInput->installEventFilter(this);

    // 联想词：停顿一下就在输入框下面挂候选，↑↓ 选、回车或点一下就搜
    m_suggest = new SearchSuggestPopup(this);
    m_suggest->attachTo(m_searchInput);
    connect(m_suggest, &SearchSuggestPopup::entryActivated, this, [this](const QString &text) {
        applyQuickKeyword(text);
    });

    m_suggestTimer = new QTimer(this);
    m_suggestTimer->setSingleShot(true);
    m_suggestTimer->setInterval(kLocalDebounceMs);
    connect(m_suggestTimer, &QTimer::timeout, this, &SearchPage::refreshSuggestions);

    connect(m_searchInput, &QLineEdit::textEdited, this, [this](const QString &) {
        m_suggestTimer->start();
    });

    connect(m_searchInput, &QLineEdit::textChanged, this, [this](const QString &text) {
        const QString trimmed = text.trimmed();
        if (trimmed.isEmpty()) {
            m_debounceTimer->stop();
            m_localTimer->stop();
            m_suggestTimer->stop();
            if (m_suggest)
                m_suggest->dismiss();
            performSearch(QString());
            return;
        }
        // 本地结果不等联网防抖，但也不逐键重建：停 120ms 再出，
        // 联网部分（在线资源 / 论坛 / 好友 / 用户）照旧 450ms 后开始
        m_localTimer->start();
        m_debounceTimer->start();
    });
    connect(m_searchInput, &QLineEdit::returnPressed, this, [this]() {
        if (m_suggestTimer)
            m_suggestTimer->stop();
        if (m_suggest)
            m_suggest->dismiss();
        m_debounceTimer->stop();
        performSearch(m_searchInput->text().trimmed());
    });

    return container;
}

QWidget *SearchPage::createIdlePanel()
{
    m_idlePanel = new QWidget(this);
    auto *layout = new QVBoxLayout(m_idlePanel);
    layout->setContentsMargins(0, 4, 0, 0);
    layout->setSpacing(8);
    layout->setAlignment(Qt::AlignHCenter);

    // ── 最近搜索：点一下就重搜 ──
    m_recentTitle = new QLabel(tr("最近搜索"), m_idlePanel);
    m_recentTitle->setObjectName("searchChipGroupTitle");
    m_recentTitle->setAlignment(Qt::AlignCenter);
    m_recentTitle->hide();
    layout->addWidget(m_recentTitle);

    m_recentChipsHost = new QWidget(m_idlePanel);
    m_recentChipsLayout = new FlowLayout(m_recentChipsHost, 0, 8, 8);
    m_recentChipsHost->hide();
    layout->addWidget(m_recentChipsHost, 0, Qt::AlignHCenter);

    // ── 常用入口：不知道搜什么时给几个现成的 ──
    auto *quickTitle = new QLabel(tr("试试搜这些"), m_idlePanel);
    quickTitle->setObjectName("searchChipGroupTitle");
    quickTitle->setAlignment(Qt::AlignCenter);
    layout->addWidget(quickTitle);

    m_quickChipsHost = new QWidget(m_idlePanel);
    m_quickChipsLayout = new FlowLayout(m_quickChipsHost, 0, 8, 8);
    const QStringList quickKeywords = {
        tr("下载模组"), tr("光影包"), tr("存档"), tr("服务器"),
        tr("截图"), tr("设置"), tr("教程"), tr("任务")
    };
    for (const QString &keyword : quickKeywords)
        m_quickChipsLayout->addWidget(createQuickChip(keyword, m_quickChipsHost));
    layout->addWidget(m_quickChipsHost, 0, Qt::AlignHCenter);

    m_idleHint = new QLabel(tr("输入关键词，本地内容秒出，在线资源与社区随后补上；↑↓ 选择，回车打开"),
                            m_idlePanel);
    m_idleHint->setObjectName("searchIdleHint");
    m_idleHint->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_idleHint);

    m_recentKeywords = recentKeywords();
    rebuildQuickChips();
    updateIdleChipsLayout();
    return m_idlePanel;
}

void SearchPage::updateIdleChipsLayout()
{
    // FlowLayout 的 sizeHint 是「最宽一项」那么宽，交给外层布局会被压成一条竖排；
    // 这里按页面可用宽度定死芯片区宽度，再用 heightForWidth 定高度，芯片才会横向折行。
    if (!m_recentChipsHost && !m_quickChipsHost)
        return;

    const int available = qBound(240, width() - 2 * UiMetrics::kPagePadH - 32, 760);
    const auto applyHost = [available](QWidget *host, FlowLayout *layout) {
        if (!host || !layout)
            return;
        host->setFixedWidth(available);
        const int height = layout->heightForWidth(available);
        host->setFixedHeight(qMax(height, layout->sizeHint().height()));
    };
    applyHost(m_recentChipsHost, m_recentChipsLayout);
    applyHost(m_quickChipsHost, m_quickChipsLayout);
}

void SearchPage::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    updateIdleChipsLayout();
}

QWidget *SearchPage::createSummaryCard(QWidget *parent)
{
    auto *card = new QWidget(parent);
    card->setObjectName("searchAiSummaryCard");
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 12, 16, 12);
    layout->setSpacing(8);

    // 头部：AI 总结标签 + 模型名 + 右侧「重新生成 / 收起」
    auto *header = new QHBoxLayout();
    header->setContentsMargins(0, 0, 0, 0);
    header->setSpacing(8);

    auto *title = new QLabel(tr("AI 总结"), card);
    title->setObjectName("searchAiSummaryTitle");
    header->addWidget(title);

    m_summaryBadge = new QLabel(AiSearchSummary::modelLabel(), card);
    m_summaryBadge->setObjectName("searchAiSummaryBadge");
    m_summaryBadge->setVisible(!m_summaryBadge->text().isEmpty());
    header->addWidget(m_summaryBadge);
    header->addStretch(1);

    m_summaryRetryBtn = new QPushButton(tr("重新生成"), card);
    m_summaryRetryBtn->setObjectName("searchAiSummaryBtn");
    m_summaryRetryBtn->setCursor(Qt::PointingHandCursor);
    m_summaryRetryBtn->setFlat(true);
    m_summaryRetryBtn->hide();
    connect(m_summaryRetryBtn, &QPushButton::clicked, this, [this]() {
        m_summaryKeyword.clear();   // 允许同关键词再生成一次
        requestAiSummary(true);
    });
    header->addWidget(m_summaryRetryBtn);

    m_summaryToggleBtn = new QPushButton(tr("收起"), card);
    m_summaryToggleBtn->setObjectName("searchAiSummaryBtn");
    m_summaryToggleBtn->setCursor(Qt::PointingHandCursor);
    m_summaryToggleBtn->setFlat(true);
    connect(m_summaryToggleBtn, &QPushButton::clicked, this, [this]() {
        m_summaryCollapsed = !m_summaryCollapsed;
        if (m_summaryBody)
            m_summaryBody->setVisible(!m_summaryCollapsed);
        if (m_summaryHint)
            m_summaryHint->setVisible(!m_summaryCollapsed);
        if (m_summaryToggleBtn)
            m_summaryToggleBtn->setText(m_summaryCollapsed ? tr("展开") : tr("收起"));
    });
    header->addWidget(m_summaryToggleBtn);

    layout->addLayout(header);

    m_summaryBody = new QLabel(card);
    m_summaryBody->setObjectName("searchAiSummaryBody");
    m_summaryBody->setWordWrap(true);
    m_summaryBody->setTextFormat(Qt::PlainText);
    m_summaryBody->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_summaryBody->setText(tr("正在总结…"));
    layout->addWidget(m_summaryBody);

    m_summaryHint = new QLabel(card);
    m_summaryHint->setObjectName("searchAiSummaryHint");
    m_summaryHint->setWordWrap(true);
    layout->addWidget(m_summaryHint);

    card->hide();
    return card;
}

void SearchPage::setSummaryTip(const QString &text, bool showRetry, bool showToggle)
{
    if (m_summaryHint) {
        m_summaryHint->setText(text);
        m_summaryHint->setVisible(!text.isEmpty());
    }
    if (m_summaryRetryBtn)
        m_summaryRetryBtn->setVisible(showRetry);
    if (m_summaryToggleBtn)
        m_summaryToggleBtn->setVisible(showToggle);
}

bool SearchPage::shouldSummarize() const
{
    // 开关没开 / 没配模型 / 结果太少 / 关键词太短：都不值得花一次模型调用
    if (!SettingsManager::instance()->property(kAiSummaryEnabledKey, false).toBool())
        return false;
    if (!AiSearchSummary::available())
        return false;
    if (m_items.size() < kSummaryMinResults)
        return false;
    if (m_rawKeyword.trimmed().length() < 2)
        return false;
    return true;
}

QString SearchPage::buildSummaryDigest() const
{
    QStringList lines;
    int count = 0;
    for (const int index : m_visibleOrder) {
        if (count >= kSummaryMaxDigestItems)
            break;
        if (index < 0 || index >= m_items.size())
            continue;
        const SearchResultItem &item = m_items.at(index);
        QString type = item.kindLabel;
        if (type.isEmpty())
            type = item.kind == SearchResultItem::OnlineResource ? tr("在线资源")
                                                               : tr("本地内容");
        if (item.kind == SearchResultItem::OnlineResource && !item.sourceLabel.isEmpty())
            type += QLatin1Char('/') + item.sourceLabel;
        QString line = QStringLiteral("%1. [%2] %3").arg(count + 1).arg(type, item.title);
        if (!item.summary.isEmpty())
            line += QStringLiteral(" — ") + singleLine(item.summary, 60);
        lines << line;
        ++count;
    }
    if (m_items.size() > count)
        lines << tr("……另有 %1 条结果未列出").arg(m_items.size() - count);
    return lines.join(QLatin1Char('\n'));
}

void SearchPage::hideAiSummary()
{
    if (m_summaryTimer)
        m_summaryTimer->stop();
    if (m_summaryFallbackTimer)
        m_summaryFallbackTimer->stop();
    if (m_summarizer)
        m_summarizer->cancel();
    m_summaryKeyword.clear();
    m_summaryCollapsed = false;
    if (m_summaryCard)
        m_summaryCard->setVisible(false);
}

void SearchPage::requestAiSummary(bool force)
{
    if (!m_summaryCard || !m_summarizer)
        return;
    // 还在等联网结果时先不总结（兜底计时器会带 force=true 打破这条）
    if (m_searchActive && !force)
        return;
    if (!shouldSummarize()) {
        hideAiSummary();
        return;
    }

    const bool alreadyDone = !force
                             && m_summaryKeyword.compare(m_rawKeyword, Qt::CaseInsensitive) == 0
                             && m_summaryBody && !m_summaryBody->text().isEmpty()
                             && m_summaryBody->text() != tr("正在总结…");
    if (alreadyDone)
        return;
    // 同一关键词的总结还在路上：别因为 finishSearch 又触发一次而重复消耗模型调用
    if (!force && m_summarizer->busy()
        && m_summaryKeyword.compare(m_rawKeyword, Qt::CaseInsensitive) == 0)
        return;

    m_summaryKeyword = m_rawKeyword;
    m_summaryCollapsed = false;

    if (m_summaryBadge) {
        m_summaryBadge->setText(AiSearchSummary::modelLabel());
        m_summaryBadge->setVisible(!m_summaryBadge->text().isEmpty());
    }
    if (m_summaryBody) {
        m_summaryBody->setText(tr("正在总结…"));
        m_summaryBody->setVisible(true);
    }
    if (m_summaryToggleBtn)
        m_summaryToggleBtn->setText(tr("收起"));
    setSummaryTip(tr("正在看这 %1 条结果…").arg(m_items.size()), false, false);
    m_summaryCard->setVisible(true);

    if (m_summaryFallbackTimer)
        m_summaryFallbackTimer->stop();
    m_summarizer->request(m_rawKeyword, buildSummaryDigest());
}

SearchPage::ResultSection SearchPage::makeSection(QWidget *parent){
    ResultSection section;
    section.header = new QLabel(parent);
    section.header->setObjectName("searchSectionTitle");
    section.header->hide();

    section.container = new QWidget(parent);
    section.container->hide();
    section.layout = new QVBoxLayout(section.container);
    section.layout->setContentsMargins(0, 0, 0, 0);
    section.layout->setSpacing(8);
    return section;
}

QWidget *SearchPage::createResultsArea()
{
    auto *container = new QWidget(this);
    auto *layout = new QVBoxLayout(container);
    layout->setContentsMargins(UiMetrics::kPagePadH, 0, UiMetrics::kPagePadH, 16);
    layout->setSpacing(0);

    // 结果整体装进一块玻璃面板：分区标题和卡片都在同一块底色上，背景再花也能看清
    m_resultsPanel = new QWidget(container);
    m_resultsPanel->setObjectName("searchResultsPanel");
    auto *panelLayout = new QVBoxLayout(m_resultsPanel);
    panelLayout->setContentsMargins(12, 4, 12, 12);
    panelLayout->setSpacing(0);
    m_resultsPanel->setVisible(false);

    m_resultsScroll = new QScrollArea(m_resultsPanel);
    m_resultsScroll->setObjectName("searchPageResultsScroll");
    m_resultsScroll->setWidgetResizable(true);
    m_resultsScroll->setFrameShape(QFrame::NoFrame);
    m_resultsScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_resultsScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    // 范围芯片栏（全部 / 本地 / 在线 / 社区）：结果多时先收一收
    initScopeBar();
    panelLayout->addWidget(m_scopeBar);
    m_resultsContainer = new QWidget();
    m_resultsContainer->setObjectName("searchResultsInnerContainer");
    m_resultsLayout = new QVBoxLayout(m_resultsContainer);
    m_resultsLayout->setContentsMargins(0, 0, 0, 0);
    m_resultsLayout->setSpacing(0);

    // 分区按展示顺序创建：本地内容在前（即时出），联网结果在后
    for (int id = 0; id < SectionCount; ++id) {
        m_sections[id] = makeSection(m_resultsContainer);
        m_resultsLayout->addWidget(m_sections[id].header);
        m_resultsLayout->addWidget(m_sections[id].container);
    }

    m_statusLabel = new QLabel(m_resultsContainer);
    m_statusLabel->setObjectName("searchStatusLabel");
    m_statusLabel->setTextFormat(Qt::PlainText);
    m_statusLabel->setAlignment(Qt::AlignCenter);
    m_statusLabel->hide();

    m_emptyLabel = new QLabel(m_resultsPanel);
    m_emptyLabel->setObjectName("searchNoResults");
    m_emptyLabel->setTextFormat(Qt::PlainText);
    m_emptyLabel->setAlignment(Qt::AlignCenter);
    m_emptyLabel->setWordWrap(true);
    m_emptyLabel->hide();

    m_resultsLayout->addWidget(m_statusLabel);
    m_resultsLayout->addStretch(1);

    // AI 总结：放在所有分区之后、「共 N 条结果」之前（默认隐藏）
    m_summaryCard = createSummaryCard(m_resultsContainer);
    m_resultsLayout->insertWidget(m_resultsLayout->indexOf(m_statusLabel), m_summaryCard);
    m_resultsScroll->setWidget(m_resultsContainer);
    panelLayout->addWidget(m_resultsScroll, 1);
    // 空结果提示放在面板里（滚动区之外），文字才能在整块面板正中
    panelLayout->addWidget(m_emptyLabel, 1);
    layout->addWidget(m_resultsPanel, 1);
    return container;
}

void SearchPage::initUI()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    auto *topWidget = new QWidget(this);
    auto *topLayout = new QVBoxLayout(topWidget);
    topLayout->setContentsMargins(UiMetrics::kPagePadH, 56, UiMetrics::kPagePadH, 0);
    topLayout->setSpacing(14);

    topLayout->addWidget(createSearchBar());
    topLayout->addWidget(createIdlePanel());

    mainLayout->addWidget(topWidget);
    mainLayout->addSpacing(12);
    mainLayout->addWidget(createResultsArea(), 1);

    updateEmptyState();
}

void SearchPage::performSearch(const QString &keyword)
{
    const QString trimmed = keyword.trimmed();
    // 同一关键词正在搜索时不要把已有结果清空重来（回车紧跟着防抖触发会走到这里）
    if (m_searchActive && trimmed == m_rawKeyword)
        return;

    ++m_queryToken;
    m_debounceTimer->stop();
    if (m_localTimer)
        m_localTimer->stop();

    resetResults();
    m_rawKeyword = trimmed;
    m_onlineKeyword.clear();
    m_pendingRequests = 0;
    m_searchActive = false;

    if (trimmed.isEmpty()) {
        updateEmptyState();
        return;
    }

    rememberKeyword(trimmed);

    m_searchActive = true;
    m_watchdogTimer->start();
    // 联网慢的话到点先用已有结果总结，不让用户一直等
    m_summaryFallbackTimer->start();
    if (m_resultsScroll)
        m_resultsScroll->verticalScrollBar()->setValue(0);

    // 本地结果即时补齐；联网结果（在线资源 / 论坛 / 用户）随后续回包追加
    runLocalSearch(trimmed);

    // 论坛与社区用户直接用用户原文检索（中文站），下载源需要先把中文词解析成英文名
    startForumSearch(trimmed);
    // 未登录时论坛接口只会白跑一趟，不浪费一次请求
    if (ForumAccountService::instance()->isLoggedIn())
        m_localProvider->searchCommunityUsers(trimmed);

    ++m_pendingRequests;   // 关键词解析
    m_queryResolver->resolve(m_queryToken, trimmed, QString());

    updateEmptyState();
}

void SearchPage::searchLocalOnly(const QString &keyword)
{
    // 快速路径：只重建本地分区，让功能 / 实例 / 模组等内容随输入即时刷新；
    // 在途的联网回包作废，联网结果等防抖后的 performSearch 重建
    ++m_queryToken;
    m_searchActive = false;
    m_pendingRequests = 0;
    m_onlineKeyword.clear();
    if (m_watchdogTimer)
        m_watchdogTimer->stop();

    QScrollBar *bar = m_resultsScroll ? m_resultsScroll->verticalScrollBar() : nullptr;
    const int scrollPos = bar ? bar->value() : 0;

    m_rawKeyword = keyword;
    resetResults();
    runLocalSearch(keyword);

    if (bar)
        bar->setValue(scrollPos);
    m_statusLabel->hide();
    updateEmptyState();

    // 本地结果已经在手上了：顺手刷新一次联想词（此时候选最贴近真实结果）
    if (m_suggestTimer)
        m_suggestTimer->stop();
    refreshSuggestions();
}

void SearchPage::runLocalSearch(const QString &keyword)
{
    if (!m_localProvider || keyword.isEmpty())
        return;

    appendLocalResults(m_localProvider->search(keyword));
    m_localProvider->searchMods(keyword);
    m_localProvider->searchFriends(keyword);
}

void SearchPage::onQueryResolved(quint64 requestId, const QString &keyword)
{
    if (requestId != m_queryToken)
        return;
    if (m_pendingRequests > 0)
        --m_pendingRequests;
    m_onlineKeyword = keyword;
    startOnlineSearch(keyword);
}

void SearchPage::startOnlineSearch(const QString &query)
{
    m_curseforgeFailed = false;
    m_modrinthFailed = false;
    m_curseforgeMods.clear();
    m_modrinthMods.clear();
    m_onlinePending = 2;
    m_pendingRequests += 2;

    m_curseforgeAPI->searchMods(query, QString(), QString(), 0, kRequestPageSize,
                                QStringLiteral("popularity"));
    m_modrinthAPI->searchAllProjectTypes(query, 0, kRequestPageSize, QStringLiteral("relevance"));
}

void SearchPage::startForumSearch(const QString &query)
{
    ++m_pendingRequests;
    m_forumFailed = false;

    const quint64 token = m_queryToken;
    QPointer<SearchPage> self(this);
    ForumContentService::instance()->searchThreads(
        query, 1,
        [self, token](const QString &, const QVector<ForumThreadInfo> &threads,
                      const ForumPagination &) {
            if (!self || self->m_queryToken != token)
                return;
            self->appendForumResults(threads);
            if (self->m_pendingRequests > 0)
                --self->m_pendingRequests;
            if (self->m_pendingRequests <= 0)
                self->finishSearch();
        },
        [self, token](const QString &, int) {
            if (!self || self->m_queryToken != token)
                return;
            self->m_forumFailed = true;
            if (self->m_pendingRequests > 0)
                --self->m_pendingRequests;
            if (self->m_pendingRequests <= 0)
                self->finishSearch();
        });
}

void SearchPage::onCurseforgeSearchCompleted(const ModSearchResult &result)
{
    if (!m_searchActive || m_onlinePending <= 0)
        return;
    m_curseforgeMods = result.mods;
    --m_onlinePending;
    if (m_pendingRequests > 0)
        --m_pendingRequests;
    if (m_onlinePending <= 0)
        appendMergedOnlineResults();
    if (m_pendingRequests <= 0)
        finishSearch();
}

void SearchPage::onModrinthSearchCompleted(const ModSearchResult &result)
{
    if (!m_searchActive || m_onlinePending <= 0)
        return;
    m_modrinthMods = result.mods;
    --m_onlinePending;
    if (m_pendingRequests > 0)
        --m_pendingRequests;
    if (m_onlinePending <= 0)
        appendMergedOnlineResults();
    if (m_pendingRequests <= 0)
        finishSearch();
}

void SearchPage::onCurseforgeSearchFailed()
{
    if (!m_searchActive || m_onlinePending <= 0)
        return;
    // 一个源失败不影响另一个源：只记标记，等两源都收尾后再合并
    m_curseforgeFailed = true;
    --m_onlinePending;
    if (m_pendingRequests > 0)
        --m_pendingRequests;
    if (m_onlinePending <= 0)
        appendMergedOnlineResults();
    if (m_pendingRequests <= 0)
        finishSearch();
}

void SearchPage::onModrinthSearchFailed()
{
    if (!m_searchActive || m_onlinePending <= 0)
        return;
    m_modrinthFailed = true;
    --m_onlinePending;
    if (m_pendingRequests > 0)
        --m_pendingRequests;
    if (m_onlinePending <= 0)
        appendMergedOnlineResults();
    if (m_pendingRequests <= 0)
        finishSearch();
}

void SearchPage::appendMergedOnlineResults()
{
    const QList<ModInfo> modrinth = m_modrinthFailed ? QList<ModInfo>() : m_modrinthMods;
    const QList<ModInfo> curseforge = m_curseforgeFailed ? QList<ModInfo>() : m_curseforgeMods;
    appendOnlineResults(mergeCrossSourceResults(modrinth, curseforge));
    m_curseforgeMods.clear();
    m_modrinthMods.clear();
}

void SearchPage::finishSearch()
{
    m_searchActive = false;
    if (m_watchdogTimer)
        m_watchdogTimer->stop();
    afterResultsChanged();

    // 结果落定后再考虑总结：本地 / 在线结果都齐了，总结才不会跑偏
    if (m_summaryTimer && shouldSummarize())
        m_summaryTimer->start();
}

void SearchPage::resetResults()
{
    m_items.clear();
    m_seenKeys.clear();
    m_onlinePending = 0;
    m_forumFailed = false;
    m_searchTimedOut = false;
    m_scope = ScopeAll;   // 新一轮搜索从「全部」开始
    hideAiSummary();      // AI 总结跟着上一轮结果一起作废
    resetKbdSelection();
    m_cardWidgets.clear();
    m_visibleOrder.clear();
    clearResultWidgets();

    if (m_statusLabel)
        m_statusLabel->hide();
    if (m_emptyLabel)
        m_emptyLabel->hide();
    // 这里不碰空态：调用方（performSearch / searchLocalOnly）随后会自己刷新
    syncScopeChips();
    rebuildVisibleOrder();
    refreshSectionTitles();
}

void SearchPage::clearResultWidgets()
{
    const auto clearLayout = [this](QVBoxLayout *layout) {
        if (!layout)
            return;
        while (QLayoutItem *item = layout->takeAt(0)) {
            if (QWidget *widget = item->widget()) {
                widget->removeEventFilter(this);
                widget->deleteLater();
            }
            delete item;
        }
    };
    for (int id = 0; id < SectionCount; ++id)
        clearLayout(m_sections[id].layout);
}

// ── 本地结果 ──────────────────────────────────────────────────────────────

void SearchPage::appendLocalResults(const QVector<LocalSearchHit> &hits)
{
    if (hits.isEmpty() || m_rawKeyword.isEmpty())
        return;

    for (const LocalSearchHit &hit : hits) {
        SearchResultItem item;
        item.kind = hit.action == LocalSearchHit::ForumUser ? SearchResultItem::ForumUser
                                                            : SearchResultItem::Local;
        item.local = hit;
        item.title = hit.title;
        item.summary = hit.summary;
        item.kindLabel = hit.kindLabel;
        item.stat = hit.stat;
        item.chips = hit.chips;
        item.userId = hit.userId;

        // 同一入口可能从不同数据源命中同一件事：按「动作 + 标题 + 载荷」去重
        // （实例内容把子页序号也带上，教程把章节带上，避免同名条目互相顶掉）
        QString dedupeKey = QStringLiteral("local:%1:%2:%3:%4:%5:%6:%7:%8")
                                .arg(static_cast<int>(hit.action))
                                .arg(hit.title)
                                .arg(hit.payload)
                                .arg(hit.userId)
                                .arg(hit.childNavIndex)
                                .arg(hit.libraryChapter)
                                .arg(hit.settingsTabIndex)
                                .arg(hit.settingsRowText);
        if (m_seenKeys.contains(dedupeKey))
            continue;
        m_seenKeys.insert(dedupeKey);

        if (hit.action == LocalSearchHit::OnlineFavorite) {
            // 收藏里的资源若与在线结果同源同 ID，只留一张卡片
            item.iconUrl = hit.favorite.iconUrl;
            if (!hit.favorite.remoteId.isEmpty()) {
                const QString remoteKey = hit.favorite.source + QLatin1Char(':')
                                          + hit.favorite.remoteId;
                if (m_seenKeys.contains(remoteKey))
                    continue;
                m_seenKeys.insert(remoteKey);
            }
        }

        m_items.append(item);
        QWidget *card = buildResultCard(item, m_items.size() - 1);
        ResultSection &section = m_sections[sectionForHit(hit)];
        section.layout->addWidget(card);
        m_cardWidgets.append(card);
    }

    afterResultsChanged();
}

SearchPage::SectionId SearchPage::sectionForHit(const LocalSearchHit &hit) const
{
    switch (hit.action) {
    case LocalSearchHit::Feature:
    case LocalSearchHit::LaunchGame:
        return SectionFeatures;
    case LocalSearchHit::JavaInstance:
    case LocalSearchHit::BedrockInstance:
    case LocalSearchHit::RustInstance:
        return SectionInstances;
    case LocalSearchHit::LocalMod:
    case LocalSearchHit::InstanceContent:
        return SectionInstanceContent;
    case LocalSearchHit::Server:
        return SectionServers;
    case LocalSearchHit::FavoriteFolder:
    case LocalSearchHit::OnlineFavorite:
        return SectionFavorites;
    case LocalSearchHit::Plugin:
        return SectionPlugins;
    case LocalSearchHit::Task:
        return SectionTasks;
    case LocalSearchHit::Friend:
        return SectionMessages;
    case LocalSearchHit::LibraryDoc:
        return SectionLibrary;
    case LocalSearchHit::SettingsItem:
        return SectionFeatures;
    case LocalSearchHit::ForumUser:
        return SectionCommunity;
    }
    return SectionFeatures;
}

void SearchPage::appendOnlineResults(const QList<ModInfo> &mods)
{
    int added = 0;
    for (const ModInfo &info : mods) {
        if (added >= kMaxOnlineCards)
            break;

        ContentType type = ContentType::Mod;
        if (!contentTypeOfKind(info.contentKind, &type))
            continue;   // 不是启动器能安装的内容类型（插件等）

        QString key = info.source + QLatin1Char(':') + info.id;
        if (key.endsWith(QLatin1Char(':')) || m_seenKeys.contains(key))
            continue;

        SearchResultItem item;
        item.kind = SearchResultItem::OnlineResource;
        item.title = info.chineseName.isEmpty() ? info.name : info.chineseName;
        item.summary = singleLine(info.description);
        item.sourceLabel = sourceLabelOf(info);
        item.kindLabel = ContentTypeConfig::getConfig(type).displayName;
        item.contentType = type;
        item.modInfo = info;
        item.iconUrl = info.iconUrl.isEmpty() ? info.altIconUrl : info.iconUrl;
        item.downloadCount = info.downloadCount;

        if (!info.gameVersions.isEmpty())
            item.chips << info.gameVersions.first();
        if (!info.loaders.isEmpty())
            item.chips << info.loaders.first();
        if (item.chips.isEmpty() && !info.categories.isEmpty())
            item.chips << info.categories.first();
        if (info.dateModified.isValid())
            item.chips << info.dateModified.toString(QStringLiteral("yyyy-MM-dd"));

        m_seenKeys.insert(key);
        if (info.isCrossSourceMerged())
            m_seenKeys.insert(info.altSource + QLatin1Char(':') + info.altId);

        m_items.append(item);
        QWidget *card = buildResultCard(item, m_items.size() - 1);
        m_sections[SectionOnline].layout->addWidget(card);
        m_cardWidgets.append(card);
        ++added;
    }

    afterResultsChanged();
}

void SearchPage::appendForumResults(const QVector<ForumThreadInfo> &threads)
{
    int added = 0;
    for (const ForumThreadInfo &thread : threads) {
        if (added >= kMaxForumCards)
            break;
        if (thread.id <= 0)
            continue;

        const QString key = QStringLiteral("forum:%1").arg(thread.id);
        if (m_seenKeys.contains(key))
            continue;

        SearchResultItem item;
        item.kind = SearchResultItem::ForumThread;
        item.title = thread.title;
        item.summary = singleLine(thread.snippet);
        item.sourceLabel = tr("社区");
        item.threadId = thread.id;
        item.replies = thread.replies;
        item.views = thread.views;

        if (!thread.boardName.isEmpty())
            item.chips << thread.boardName;
        if (!thread.tags.isEmpty())
            item.chips << thread.tags.first();
        const qint64 activeAt = thread.lastPostAt > 0 ? thread.lastPostAt : thread.createdAt;
        if (activeAt > 0)
            item.chips << ForumKit::relativeTime(activeAt);

        m_seenKeys.insert(key);

        m_items.append(item);
        QWidget *card = buildResultCard(item, m_items.size() - 1);
        m_sections[SectionCommunity].layout->addWidget(card);
        m_cardWidgets.append(card);
        ++added;
    }

    afterResultsChanged();
}

QWidget *SearchPage::buildResultCard(const SearchResultItem &item, int index)
{
    const QColor themeColor(ThemeManager::instance()->currentThemeColor());
    const bool isForum = item.kind == SearchResultItem::ForumThread;
    const bool isUser = item.kind == SearchResultItem::ForumUser;
    const bool isLocal = item.kind == SearchResultItem::Local;

    auto *card = new QWidget();
    card->setObjectName("modCardListItem");   // 与「下载模组」等页的模组卡片同一套外观
    card->setProperty("cardRole", "container");
    card->setProperty("resultIndex", index);
    card->setCursor(Qt::PointingHandCursor);
    card->setMinimumHeight(88);

    auto *row = new QHBoxLayout(card);
    row->setContentsMargins(14, 12, 14, 12);
    row->setSpacing(14);

    // 图标：先画渐变字母占位，在线资源拿到封面图标后替换；
    // 本地结果按跳转目标分类着色
    auto *iconLabel = new QLabel(card);
    iconLabel->setObjectName("modCardIcon");
    iconLabel->setProperty("cardRole", "icon");
    iconLabel->setFixedSize(kIconSize, kIconSize);
    iconLabel->setAlignment(Qt::AlignCenter);
    if (isLocal || isUser) {
        QColor c1, c2;
        if (isUser) {
            c1 = QColor(0xEC, 0x48, 0x99);
            c2 = QColor(0xBE, 0x18, 0x5D);
        } else {
            localIconColors(item.local, themeColor, c1, c2);
        }
        iconLabel->setPixmap(makeLetterIcon(item.title, c1, c2, kIconSize));
    } else if (isForum) {
        iconLabel->setPixmap(makeLetterIcon(item.title, QColor(0x63, 0x66, 0xF1),
                                            QColor(0x43, 0x38, 0xCA), kIconSize));
    } else {
        iconLabel->setPixmap(makeLetterIcon(item.title, themeColor, themeColor.darker(135),
                                            kIconSize));
    }
    row->addWidget(iconLabel, 0, Qt::AlignVCenter);

    // 中间：标题 / 简介 / 信息芯片
    auto *infoColumn = new QVBoxLayout();
    infoColumn->setContentsMargins(0, 0, 0, 0);
    infoColumn->setSpacing(4);

    auto *titleLabel = new QLabel(card);
    titleLabel->setObjectName("modCardName");
    titleLabel->setTextFormat(Qt::RichText);
    titleLabel->setText(highlightKeyword(item.title));
    titleLabel->setWordWrap(false);
    titleLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    infoColumn->addWidget(titleLabel);

    if (!item.summary.isEmpty()) {
        auto *summaryLabel = new ForumKit::ElidedLabel(card);
        summaryLabel->setObjectName("contentCardDesc");
        summaryLabel->setFullText(item.summary);
        infoColumn->addWidget(summaryLabel);
    }

    auto *chipsRow = new QHBoxLayout();
    chipsRow->setContentsMargins(0, 0, 0, 0);
    chipsRow->setSpacing(14);

    QString kindIcon = CardMetaIcons::type();
    if (item.kind == SearchResultItem::OnlineResource) {
        switch (item.contentType) {
        case ContentType::Mod:
            kindIcon = QStringLiteral(":/Images/Icons/nav_mods.svg");
            break;
        case ContentType::DataPack:
            kindIcon = QStringLiteral(":/Images/Icons/nav_datapacks.svg");
            break;
        case ContentType::ResourcePack:
            kindIcon = QStringLiteral(":/Images/Icons/nav_resourcepacks.svg");
            break;
        case ContentType::ShaderPack:
            kindIcon = QStringLiteral(":/Images/Icons/nav_shaders.svg");
            break;
        case ContentType::World:
            kindIcon = QStringLiteral(":/Images/Icons/nav_worlds.svg");
            break;
        case ContentType::Modpack:
            kindIcon = QStringLiteral(":/Images/Icons/nav_resources.svg");
            break;
        }
    } else if (item.kind == SearchResultItem::ForumThread) {
        kindIcon = QStringLiteral(":/Images/Icons/nav_forum.svg");
    } else if (item.kind == SearchResultItem::ForumUser) {
        kindIcon = QStringLiteral(":/Images/Icons/nav_account.svg");
    }

    auto iconForChip = [](const QString &chip) {
        const QString lower = chip.toLower();
        if (lower.contains(QStringLiteral("fabric")) || lower.contains(QStringLiteral("forge"))
            || lower.contains(QStringLiteral("quilt")) || lower.contains(QStringLiteral("liteloader")))
            return CardMetaIcons::loader();
        if (chip.length() == 10 && chip.count(QLatin1Char('-')) == 2)
            return CardMetaIcons::time();
        if (chip.contains(QStringLiteral("前")) || chip == QStringLiteral("刚刚"))
            return CardMetaIcons::time();
        if (!chip.isEmpty() && chip.at(0).isDigit())
            return CardMetaIcons::version();
        return CardMetaIcons::type();
    };

    QStringList chips;
    QStringList chipIcons;
    auto appendChip = [&](const QString &iconPath, const QString &text) {
        if (text.trimmed().isEmpty())
            return;
        chips << text;
        chipIcons << iconPath;
    };
    appendChip(kindIcon, item.kindLabel);
    appendChip(CardMetaIcons::source(), item.sourceLabel);
    for (const QString &chip : item.chips)
        appendChip(iconForChip(chip), chip);
    for (int i = 0; i < chips.size(); ++i)
        chipsRow->addWidget(new CardMetaLabel(chipIcons.at(i), chips.at(i), card));
    chipsRow->addStretch(1);
    infoColumn->addLayout(chipsRow);

    row->addLayout(infoColumn, 1);

    // 右侧：统计数字 + 打开按钮
    auto *rightColumn = new QVBoxLayout();
    rightColumn->setContentsMargins(0, 0, 0, 0);
    rightColumn->setSpacing(6);
    rightColumn->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    QString statText;
    if (isLocal || isUser) {
        statText = item.stat;
    } else if (isForum) {
        if (item.replies >= 0 && item.views >= 0)
            statText = tr("%1 回复 · %2 浏览").arg(item.replies).arg(item.views);
        else if (item.replies >= 0)
            statText = tr("%1 回复").arg(item.replies);
    } else if (item.downloadCount > 0) {
        statText = tr("%1 下载").arg(formatCount(item.downloadCount));
    }
    if (!statText.isEmpty()) {
        auto *statLabel = new QLabel(statText, card);
        statLabel->setObjectName("searchResultStatChip");
        rightColumn->addWidget(statLabel, 0, Qt::AlignRight);
    }

    // 在线资源：右上角多一颗「加入购物车」，可以攒一批后到购物车批量下载
    if (!isForum && !isUser && !isLocal) {
        auto *cartButton = new QPushButton(card);
        cartButton->setObjectName("modCardActionBtn");
        cartButton->setProperty("cardRole", "actionBtn");
        cartButton->setFixedSize(32, 32);
        cartButton->setCursor(Qt::PointingHandCursor);
        cartButton->setToolTip(tr("加入购物车（可批量下载）"));
        cartButton->setIcon(IconHelper::loadColoredIcon(
            QStringLiteral(":/Images/Icons/shopping_cart.svg"), themeColor, 18));
        cartButton->setIconSize(QSize(18, 18));
        connect(cartButton, &QPushButton::clicked, card, [this, item]() {
            toggleCartItem(item.modInfo, item.contentType);
        });
        rightColumn->addWidget(cartButton, 0, Qt::AlignRight);
    }

    auto *openButton = new QPushButton(card);
    openButton->setObjectName("modCardActionBtn");
    openButton->setProperty("cardRole", "actionBtn");
    openButton->setFixedSize(32, 32);
    openButton->setCursor(Qt::PointingHandCursor);
    QString openTip;
    if (isForum)
        openTip = tr("打开帖子");
    else if (isUser)
        openTip = tr("查看主页");
    else if (isLocal)
        openTip = tr("打开");
    else
        openTip = tr("查看详情");
    openButton->setToolTip(openTip);
    openButton->setIcon(IconHelper::loadColoredIcon(QStringLiteral(":/Images/Icons/chevron_right.svg"),
                                                    themeColor, 18));
    openButton->setIconSize(QSize(18, 18));
    connect(openButton, &QPushButton::clicked, card, [this, index]() { onCardActivated(index); });
    rightColumn->addWidget(openButton, 0, Qt::AlignRight);

    row->addLayout(rightColumn);

    CardHoverReveal::attach(card);

    card->installEventFilter(this);

    if (!item.iconUrl.isEmpty())
        loadCardIcon(iconLabel, item.iconUrl);

    return card;
}

void SearchPage::toggleCartItem(const ModInfo &info, ContentType contentType)
{
    switch (CartManager::instance()->toggleItem(info, contentType))
    {
    case CartManager::ToggleResult::Added:
        NotificationManager::showSuccess(
            this, tr("已加入购物车（共 %1 件）：到账户页打开购物车就能批量下载")
                      .arg(CartManager::instance()->count()));
        break;
    case CartManager::ToggleResult::Removed:
        NotificationManager::showInfo(this, tr("已从购物车移除"));
        break;
    case CartManager::ToggleResult::Invalid:
        NotificationManager::showInfo(this, tr("当前资源信息不完整，无法加入购物车"));
        break;
    }
}

QPixmap SearchPage::makeLetterIcon(const QString &text, const QColor &c1, const QColor &c2,
                                   int size) const
{
    QPixmap pix(size, size);
    pix.fill(Qt::transparent);

    QPainter painter(&pix);
    painter.setRenderHint(QPainter::Antialiasing);
    const qreal radius = size * 0.23;
    painter.setPen(Qt::NoPen);
    QLinearGradient gradient(0, 0, size, size);
    gradient.setColorAt(0.0, c1);
    gradient.setColorAt(1.0, c2);
    painter.setBrush(gradient);
    painter.drawRoundedRect(QRectF(0, 0, size, size), radius, radius);

    const QString letter = text.trimmed().isEmpty() ? QStringLiteral("?")
                                                    : text.trimmed().left(1).toUpper();
    painter.setPen(Qt::white);
    QFont font;
    font.setBold(true);
    font.setPixelSize(qRound(size * 0.42));
    painter.setFont(font);
    painter.drawText(pix.rect(), Qt::AlignCenter, letter);
    painter.end();
    return pix;
}

void SearchPage::loadCardIcon(QLabel *label, const QString &iconUrl)
{
    if (!label || iconUrl.isEmpty())
        return;
    // 拉取失败时保留渐变字母占位，不用空图遮住
    McimHelper::loadImage(m_networkManager, label, iconUrl, QSize(kIconSize, kIconSize),
                          QStringLiteral("search_card_icon:%1").arg(iconUrl));
}

void SearchPage::refreshSectionTitles()
{
    static const char *kTitlePatterns[SectionCount] = {
        QT_TR_NOOP("功能与设置 · %1"), QT_TR_NOOP("本地实例 · %1"),
        QT_TR_NOOP("实例内容 · %1"),   QT_TR_NOOP("服务器 · %1"),
        QT_TR_NOOP("收藏夹 · %1"),     QT_TR_NOOP("插件 · %1"),
        QT_TR_NOOP("下载任务 · %1"),   QT_TR_NOOP("好友与消息 · %1"),
        QT_TR_NOOP("教程文档 · %1"),   QT_TR_NOOP("在线资源 · %1"),
        QT_TR_NOOP("社区内容 · %1")
    };

    for (int id = 0; id < SectionCount; ++id) {
        ResultSection &section = m_sections[id];
        if (!section.header)
            continue;
        int count = 0;
        if (section.layout) {
            for (int i = 0; i < section.layout->count(); ++i) {
                QLayoutItem *item = section.layout->itemAt(i);
                QWidget *card = item ? item->widget() : nullptr;
                if (card && !card->isHidden())
                    ++count;
            }
        }
        const bool inScope = (m_scope == ScopeAll) || (scopeOfSection(id) == m_scope);
        section.header->setText(tr(kTitlePatterns[id]).arg(count));
        const bool visible = inScope && count > 0;
        section.header->setVisible(visible);
        section.container->setVisible(visible);
    }

    updateScopeBar();
}

void SearchPage::updateEmptyState()
{
    if (!m_resultsPanel)
        return;

    const bool hasKeyword = !m_rawKeyword.isEmpty();
    m_resultsPanel->setVisible(hasKeyword);
    if (m_idlePanel)
        m_idlePanel->setVisible(!hasKeyword);

    if (!hasKeyword) {
        m_statusLabel->hide();
        m_emptyLabel->hide();
        return;
    }

    if (m_searchActive) {
        m_emptyLabel->hide();
        m_resultsScroll->show();
        const int shown = (m_scope == ScopeAll) ? m_items.size() : m_visibleOrder.size();
        m_statusLabel->setText(shown == 0 ? tr("正在搜索…")
                                          : tr("已找到 %1 条，正在继续搜索…").arg(shown));
        m_statusLabel->show();
        return;
    }

    if (m_items.isEmpty()) {
        m_statusLabel->hide();
        m_resultsScroll->hide();
        m_emptyLabel->setText(tr("没有找到与「%1」相关的内容\n\n换个更短的关键词试试，"
                                 "也可以搜「光影」「服务器」「内存」这类词")
                                  .arg(m_rawKeyword));
        m_emptyLabel->show();
        return;
    }

    m_resultsScroll->show();
    m_emptyLabel->hide();

    const bool onlineDown = m_curseforgeFailed && m_modrinthFailed;
    if (onlineDown) {
        m_statusLabel->setText(tr("在线资源暂时无法访问，只显示了本地与社区结果"));
        m_statusLabel->show();
        return;
    }

    int localCount = 0;
    int onlineCount = 0;
    int communityCount = 0;
    for (const int index : m_visibleOrder) {
        if (index < 0 || index >= m_items.size())
            continue;
        switch (m_items.at(index).kind) {
        case SearchResultItem::Local:
            ++localCount;
            break;
        case SearchResultItem::OnlineResource:
            ++onlineCount;
            break;
        default:
            ++communityCount;
            break;
        }
    }
    QStringList parts;
    parts << tr("共 %1 条结果").arg(m_visibleOrder.size());
    if (localCount > 0)
        parts << tr("本地 %1").arg(localCount);
    if (onlineCount > 0)
        parts << tr("在线 %1").arg(onlineCount);
    if (communityCount > 0)
        parts << tr("社区 %1").arg(communityCount);
    if (m_forumFailed && communityCount == 0)
        parts << tr("社区内容暂时无法访问");
    if (m_searchTimedOut)
        parts << tr("网络较慢，已显示已经拿到的结果");
    m_statusLabel->setText(parts.join(QStringLiteral(" · ")));
    m_statusLabel->show();
}

void SearchPage::onCardActivated(int index)
{
    if (index < 0 || index >= m_items.size())
        return;

    const SearchResultItem &item = m_items.at(index);
    if (item.kind == SearchResultItem::Local) {
        const LocalSearchHit &hit = item.local;
        if (hit.action == LocalSearchHit::LibraryDoc) {
            emit navigateToLibrary(hit.libraryVolume, hit.libraryChapter, hit.libraryAnchor);
            return;
        }
        if (hit.action == LocalSearchHit::SettingsItem) {
            emit navigateToSettingRow(hit.settingsTabIndex, hit.settingsRowText);
            return;
        }
        emit navigateToLocal(hit);
        return;
    }
    if (item.kind == SearchResultItem::ForumThread) {
        emit navigateToForumThread(item.threadId);
        return;
    }
    if (item.kind == SearchResultItem::ForumUser) {
        emit navigateToForumUser(item.userId);
        return;
    }
    emit navigateToResourceDetail(item.modInfo, item.contentType);
}

QString SearchPage::highlightKeyword(const QString &text) const
{
    QStringList terms = SearchMatch::splitTerms(m_rawKeyword);
    if (!m_onlineKeyword.isEmpty()
        && m_onlineKeyword.compare(m_rawKeyword, Qt::CaseInsensitive) != 0)
        terms.append(m_onlineKeyword);

    // 收集所有命中区间（多关键词都要高亮，重叠的合并成一段）
    QVector<QPair<int, int>> ranges;
    for (const QString &term : terms) {
        if (term.isEmpty())
            continue;
        int from = 0;
        while (ranges.size() < kMaxHighlightRanges) {
            const int found = text.indexOf(term, from, Qt::CaseInsensitive);
            if (found < 0)
                break;
            ranges.append(qMakePair(found, term.length()));
            from = found + term.length();
        }
    }
    if (ranges.isEmpty())
        return text.toHtmlEscaped();

    std::sort(ranges.begin(), ranges.end(),
              [](const QPair<int, int> &a, const QPair<int, int> &b) {
                  if (a.first != b.first)
                      return a.first < b.first;
                  return a.second > b.second;
              });

    QString html;
    int cursor = 0;
    for (const QPair<int, int> &range : ranges) {
        if (range.first < cursor)
            continue;   // 已被上一段覆盖
        if (range.first > cursor)
            html += text.mid(cursor, range.first - cursor).toHtmlEscaped();
        html += QStringLiteral("<span style=\"background-color:rgba(245,158,11,0.35);\">");
        html += text.mid(range.first, range.second).toHtmlEscaped();
        html += QStringLiteral("</span>");
        cursor = range.first + range.second;
    }
    html += text.mid(cursor).toHtmlEscaped();
    return html;
}

// ── 最近搜索 / 常用入口 ───────────────────────────────────────────────────

QStringList SearchPage::recentKeywords() const
{
    QStringList stored =
        SettingsManager::instance()->getProperty(QLatin1String(kRecentKeywordsKey)).toStringList();
    stored.removeAll(QString());
    while (stored.size() > kMaxRecentKeywords)
        stored.removeLast();
    return stored;
}

void SearchPage::saveRecentKeywords(const QStringList &keywords)
{
    SettingsManager::instance()->setProperty(QLatin1String(kRecentKeywordsKey), keywords);
}

void SearchPage::rememberKeyword(const QString &keyword)
{
    const QString trimmed = keyword.trimmed();
    if (trimmed.isEmpty() || trimmed.length() > 60)
        return;

    QStringList keywords = m_recentKeywords.isEmpty() ? recentKeywords() : m_recentKeywords;
    for (int i = keywords.size() - 1; i >= 0; --i) {
        if (keywords.at(i).compare(trimmed, Qt::CaseInsensitive) == 0)
            keywords.removeAt(i);
    }
    keywords.prepend(trimmed);
    while (keywords.size() > kMaxRecentKeywords)
        keywords.removeLast();

    if (keywords == m_recentKeywords)
        return;
    m_recentKeywords = keywords;
    saveRecentKeywords(keywords);
    rebuildQuickChips();
}

void SearchPage::rebuildQuickChips()
{
    if (!m_recentChipsLayout || !m_recentChipsHost || !m_recentTitle)
        return;

    // 清掉旧芯片（先摘掉布局项再删控件，避免残留空位）
    while (QLayoutItem *item = m_recentChipsLayout->takeAt(0)) {
        if (QWidget *widget = item->widget()) {
            widget->removeEventFilter(this);
            widget->deleteLater();
        }
        delete item;
    }

    for (const QString &keyword : m_recentKeywords)
        m_recentChipsLayout->addWidget(createQuickChip(keyword, m_recentChipsHost));

    const bool hasRecent = !m_recentKeywords.isEmpty();
    m_recentTitle->setVisible(hasRecent);
    m_recentChipsHost->setVisible(hasRecent);
    m_recentChipsLayout->invalidate();
    updateIdleChipsLayout();
}

/**
 * 空态里的一枚关键词芯片。
 *
 * 用 QLabel 而不是 QPushButton：卡片上的芯片（#modChip）就是 QLabel 那一套样式，
 * 两者外观一致；点击通过事件过滤器里的 quickKeyword 属性分发。
 */
QLabel *SearchPage::createQuickChip(const QString &keyword, QWidget *parent)
{
    auto *chip = new QLabel(keyword, parent);
    chip->setObjectName("searchQuickChip");
    chip->setProperty("quickKeyword", keyword);
    chip->setCursor(Qt::PointingHandCursor);
    chip->setAlignment(Qt::AlignCenter);
    chip->installEventFilter(this);
    return chip;
}

void SearchPage::applyQuickKeyword(const QString &keyword)
{
    if (keyword.isEmpty() || !m_searchInput)
        return;
    m_debounceTimer->stop();
    if (m_suggestTimer)
        m_suggestTimer->stop();
    if (m_suggest)
        m_suggest->dismiss();
    m_searchInput->setText(keyword);   // 触发 textChanged：本地结果立刻重建
    m_searchInput->setFocus();
    performSearch(keyword);
}

void SearchPage::refreshSuggestions()
{
    if (!m_suggest || !m_searchInput)
        return;

    const QString text = m_searchInput->text().trimmed();
    if (text.isEmpty() || !m_searchInput->hasFocus()) {
        m_suggest->dismiss();
        return;
    }

    QVector<SearchSuggestEntry> entries;
    QSet<QString> seen;
    auto push = [&](const QString &value, const QString &hint) {
        const QString key = value.trimmed().toLower();
        if (key.isEmpty() || seen.contains(key))
            return;
        seen.insert(key);
        SearchSuggestEntry entry;
        entry.text = value;
        entry.display = value;
        entry.hint = hint;
        entries.append(entry);
    };
    auto full = [&entries]() { return entries.size() >= kMaxSuggestEntries; };

    // 1) 最近搜索过的词
    for (const QString &keyword : recentKeywords()) {
        if (full())
            break;
        if (keyword.contains(text, Qt::CaseInsensitive))
            push(keyword, tr("最近搜索"));
    }

    // 2) 本轮已经搜出来的本地结果（功能 / 实例 / 模组 / 存档 / 设置项 / 教程…）
    for (const SearchResultItem &item : m_items) {
        if (full())
            break;
        if (item.kind == SearchResultItem::ForumUser)
            continue;
        if (!item.title.contains(text, Qt::CaseInsensitive))
            continue;
        push(item.title, item.kindLabel.isEmpty() ? item.sourceLabel : item.kindLabel);
    }

    // 3) 内置名称表：常见资源的中英文名（中文敲进来也能找到对应英文项目）
    if (!full()) {
        const QVector<SearchSuggestEntry> names =
            SearchSuggest::nameTableEntries(m_queryResolver, text,
                                            kMaxSuggestEntries - entries.size());
        for (const SearchSuggestEntry &entry : names) {
            if (full())
                break;
            const QString key = entry.text.trimmed().toLower();
            if (key.isEmpty() || seen.contains(key))
                continue;
            seen.insert(key);
            entries.append(entry);
        }
    }

    m_suggest->showEntries(entries, text);
}

// ── 键盘选择 ──────────────────────────────────────────────────────────────

void SearchPage::setKbdSelection(int pos)
{
    const int clamped = qBound(-1, pos, m_visibleOrder.size() - 1);
    if (clamped == m_kbdPos)
        return;

    if (m_kbdPos >= 0 && m_kbdPos < m_visibleOrder.size()) {
        QWidget *old = m_cardWidgets.at(m_visibleOrder.at(m_kbdPos));
        if (old) {
            old->setProperty("kbSelected", false);
            old->style()->unpolish(old);
            old->style()->polish(old);
            old->update();
        }
    }
    m_kbdPos = clamped;
    if (m_kbdPos >= 0) {
        QWidget *card = m_cardWidgets.at(m_visibleOrder.at(m_kbdPos));
        if (!card)
            return;
        card->setProperty("kbSelected", true);
        card->style()->unpolish(card);
        card->style()->polish(card);
        card->update();
        if (m_resultsScroll)
            m_resultsScroll->ensureWidgetVisible(card, 0, 40);
    }
}

void SearchPage::moveKbdSelection(int delta)
{
    if (m_visibleOrder.isEmpty())
        return;
    const int target = m_kbdPos < 0
                           ? (delta > 0 ? 0 : m_visibleOrder.size() - 1)
                           : qBound(0, m_kbdPos + delta, m_visibleOrder.size() - 1);
    setKbdSelection(target);
}

void SearchPage::resetKbdSelection()
{
    // 只清选中态：m_cardWidgets / m_visibleOrder 是「结果 → 卡片」的映射，
    // 切换范围后还要靠它们重建可用列表，不能在这里清掉
    if (m_kbdPos >= 0 && m_kbdPos < m_visibleOrder.size()) {
        QWidget *old = m_cardWidgets.at(m_visibleOrder.at(m_kbdPos));
        if (old)
            old->setProperty("kbSelected", false);
    }
    m_kbdPos = -1;
}

// ── 结果范围：全部 / 本地 / 在线 / 社区 ───────────────────────────────────

void SearchPage::initScopeBar()
{
    m_scopeBar = new QWidget(m_resultsPanel);
    m_scopeBar->setObjectName("searchScopeBar");
    auto *layout = new QHBoxLayout(m_scopeBar);
    layout->setContentsMargins(2, 6, 2, 6);
    layout->setSpacing(8);
    layout->setAlignment(Qt::AlignLeft);

    struct ScopeDef
    {
        int scope;
        const char *label;
    };
    const ScopeDef defs[] = {
        {ScopeAll, QT_TR_NOOP("全部")},
        {ScopeLocal, QT_TR_NOOP("本地")},
        {ScopeOnline, QT_TR_NOOP("在线")},
        {ScopeCommunity, QT_TR_NOOP("社区")},
    };
    for (const ScopeDef &def : defs) {
        auto *chip = new QPushButton(tr(def.label), m_scopeBar);
        chip->setObjectName("searchScopeChip");
        chip->setCursor(Qt::PointingHandCursor);
        chip->setCheckable(true);
        chip->setProperty("scopeLabel", tr(def.label));
        chip->setChecked(def.scope == ScopeAll);
        connect(chip, &QPushButton::clicked, this,
                [this, scope = def.scope]() { setResultScope(scope); });
        layout->addWidget(chip);
        // 顺序与 ResultScope 枚举一致，后面用下标对号入座
        m_scopeChips.append(chip);
    }
    layout->addStretch(1);
    m_scopeBar->hide();
}

int SearchPage::scopeOfSection(int sectionId) const
{
    switch (sectionId) {
    case SectionOnline:
        return ScopeOnline;
    case SectionCommunity:
        return ScopeCommunity;
    default:
        // 功能、实例、实例内容、服务器、收藏、插件、任务、好友与消息、教程
        // 都是「本机上的东西」（收藏 / 教程离线也能看），统一算本地
        return ScopeLocal;
    }
}

int SearchPage::scopeCount(int scope) const
{
    if (scope == ScopeAll)
        return m_items.size();
    int count = 0;
    for (const SearchResultItem &item : m_items) {
        const int itemScope = item.kind == SearchResultItem::OnlineResource
                                  ? ScopeOnline
                                  : (item.kind == SearchResultItem::Local ? ScopeLocal
                                                                          : ScopeCommunity);
        if (itemScope == scope)
            ++count;
    }
    return count;
}

void SearchPage::syncScopeChips()
{
    for (int i = 0; i < m_scopeChips.size(); ++i) {
        if (QPushButton *chip = m_scopeChips.at(i))
            chip->setChecked(i == m_scope);
    }
}

void SearchPage::setResultScope(int scope)
{
    if (m_scope == scope)
        return;
    m_scope = scope;
    syncScopeChips();
    resetKbdSelection();
    afterResultsChanged();
    if (m_resultsScroll)
        m_resultsScroll->verticalScrollBar()->setValue(0);
}

void SearchPage::afterResultsChanged()
{
    // 换关键词后原来的范围可能一条都不剩：回到「全部」，别让用户对着空面板
    if (m_scope != ScopeAll && scopeCount(m_scope) == 0)
        m_scope = ScopeAll;
    syncScopeChips();
    rebuildVisibleOrder();
    refreshSectionTitles();
    updateEmptyState();
}

void SearchPage::rebuildVisibleOrder()
{
    m_visibleOrder.clear();
    for (int id = 0; id < SectionCount; ++id) {
        if (m_scope != ScopeAll && scopeOfSection(id) != m_scope)
            continue;
        QVBoxLayout *layout = m_sections[id].layout;
        if (!layout)
            continue;
        for (int i = 0; i < layout->count(); ++i) {
            QLayoutItem *item = layout->itemAt(i);
            QWidget *card = item ? item->widget() : nullptr;
            if (!card || card->isHidden())
                continue;
            const int index = card->property("resultIndex").toInt();
            if (index >= 0 && index < m_cardWidgets.size())
                m_visibleOrder.append(index);
        }
    }

    // 选中项在新列表里的位置：找不到就取消选中
    if (m_kbdPos >= 0 && !m_visibleOrder.isEmpty())
        m_kbdPos = qMin(m_kbdPos, m_visibleOrder.size() - 1);
    else if (m_visibleOrder.isEmpty())
        m_kbdPos = -1;
}

bool SearchPage::updateScopeBar()
{
    if (m_scopeChips.isEmpty() || !m_scopeBar)
        return false;

    int visibleScopes = 0;
    for (int scope = 0; scope < m_scopeChips.size(); ++scope) {
        QPushButton *chip = m_scopeChips.at(scope);
        if (!chip)
            continue;
        const int count = scopeCount(scope);
        const bool shown = (scope == ScopeAll) || count > 0;
        chip->setVisible(shown);
        chip->setText(chip->property("scopeLabel").toString()
                      + (scope == ScopeAll || count <= 0
                             ? QString()
                             : QStringLiteral(" · %1").arg(count)));
        if (shown)
            ++visibleScopes;
    }
    const bool barVisible = !m_items.isEmpty() && visibleScopes > 1;
    m_scopeBar->setVisible(barVisible);
    return barVisible;
}

bool SearchPage::eventFilter(QObject *obj, QEvent *event)
{
    // 输入框按键：↑↓ 移动选择，回车打开选中项，Esc 清空
    if (obj == m_searchInput && event->type() == QEvent::KeyPress) {
        auto *keyEvent = static_cast<QKeyEvent *>(event);
        // 联想词弹窗开着时，方向键 / 回车 / Esc 先归它处理
        if (m_suggest && m_suggest->handleKeyPress(keyEvent))
            return true;
        switch (keyEvent->key()) {
        case Qt::Key_Down:
            moveKbdSelection(1);
            return true;
        case Qt::Key_Up:
            moveKbdSelection(-1);
            return true;
        case Qt::Key_PageDown:
            moveKbdSelection(5);
            return true;
        case Qt::Key_PageUp:
            moveKbdSelection(-5);
            return true;
        case Qt::Key_Home:
            if (!m_visibleOrder.isEmpty()) {
                setKbdSelection(0);
                return true;
            }
            break;
        case Qt::Key_End:
            if (!m_visibleOrder.isEmpty()) {
                setKbdSelection(m_visibleOrder.size() - 1);
                return true;
            }
            break;
        case Qt::Key_Return:
        case Qt::Key_Enter:
            if (m_kbdPos >= 0 && m_kbdPos < m_visibleOrder.size()) {
                onCardActivated(m_visibleOrder.at(m_kbdPos));
                return true;
            }
            break;
        case Qt::Key_Escape:
            // 先取消选中；没有选中项时清空关键词（与提示文案一致）
            if (m_kbdPos >= 0) {
                setKbdSelection(-1);
                return true;
            }
            if (!m_searchInput->text().isEmpty()) {
                clearSearch();
                return true;
            }
            break;
        default:
            break;
        }
        return QWidget::eventFilter(obj, event);
    }

    if (event->type() == QEvent::MouseButtonRelease) {
        auto *widget = qobject_cast<QWidget *>(obj);
        if (widget) {
            // 空态芯片：按携带的关键词直接开搜
            const QVariant quickValue = widget->property("quickKeyword");
            if (quickValue.isValid()) {
                applyQuickKeyword(quickValue.toString());
                return true;
            }
            const QVariant indexValue = widget->property("resultIndex");
            if (indexValue.isValid()) {
                onCardActivated(indexValue.toInt());
                return true;
            }
        }
    }
    return QWidget::eventFilter(obj, event);
}
