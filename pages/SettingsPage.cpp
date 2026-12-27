/**
 * @file   SettingsPage.cpp
 * @brief  设置页面实现
 * @author BlockBox Team
 * @date   2026-05-10
 */
#include "SettingsPage.h"

#include <QDebug>
#include <QElapsedTimer>
#include <QPainter>
#include <QPointer>
#include <QScrollArea>
#include <QScrollBar>
#include <QShowEvent>
#include <QStyleOption>
#include <QTextDocumentFragment>
#include <QTimer>
#include <QToolTip>

#include "utils/BackgroundManager.h"
#include "utils/HomeCarouselStore.h"
#include "utils/SettingsManager.h"
#include "utils/ThemeManager.h"
#include "utils/MemoryAllocator.h"
#include "utils/Schematic/ProjectionEditorSettings.h"
#include "components/CollapsibleSectionCard.h"
#include "components/OutlinedLabel.h"
#include "settings/SettingsKeyBindPage.h"
#include "settings/SettingsBedrockGamePage.h"
#include "settings/SettingsRustPage.h"

#include "platform.h"
#include "utils/android/AndroidGraphicsLayer.h"

namespace {

/// 手机端把内容包进滚动区：内容装不下时上下滑动查看。
/// 桌面端布局保持原样（窗口足够高，不出现滚动条）。
QWidget *scrollableOnMobile(QWidget *content)
{
    if (!Platform::isMobile())
        return content;
    auto *scroll = new QScrollArea(content->parentWidget());
    scroll->setObjectName(QStringLiteral("settingsSubPageScroll"));
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setWidget(content);
    return scroll;
}

} // namespace

// ── 设置内容容器：只按当前子页报尺寸 ──────────────────────────────────────

/**
 * 容器本身不挂布局，直接把子页堆栈铺满自己的区域。
 *
 * 外层布局量高度时走两条路：控件有布局就直接问布局，没有布局才问控件自己的
 * heightForWidth()。QStackedLayout 报的是「所有子页里最高的那张」，所以这里
 * 干脆不挂布局，改成自己按当前子页报尺寸，子页堆栈铺满整块区域。
 */
SettingsContentHost::SettingsContentHost(QStackedWidget *stack, QWidget *parent)
    : QWidget(parent), m_stack(stack)
{
    if (m_stack)
        m_stack->setParent(this);
}

QSize SettingsContentHost::sizeHint() const
{
    if (const QWidget *page = currentPage())
        return page->sizeHint();
    return QSize(0, 0);
}

QSize SettingsContentHost::minimumSizeHint() const
{
    if (const QWidget *page = currentPage())
        return page->minimumSizeHint();
    return QSize(0, 0);
}

int SettingsContentHost::heightForWidth(int width) const
{
    const QWidget *page = currentPage();
    if (!page)
        return -1;
    return page->hasHeightForWidth() ? page->heightForWidth(width)
                                     : page->sizeHint().height();
}

bool SettingsContentHost::hasHeightForWidth() const
{
    const QWidget *page = currentPage();
    return page && page->hasHeightForWidth();
}

void SettingsContentHost::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    if (m_stack)
        m_stack->setGeometry(rect());
}

bool SettingsContentHost::event(QEvent *event)
{
    // 子页里的内容变了（折叠卡片、过滤、异步刷新）：让外层重新按当前子页量一次高度
    if (event->type() == QEvent::LayoutRequest)
        updateGeometry();
    return QWidget::event(event);
}

const QWidget *SettingsContentHost::currentPage() const
{
    return m_stack ? m_stack->currentWidget() : nullptr;
}

SettingsPage::SettingsPage(QWidget *parent)
    : QWidget(parent), m_currentIndex(0), m_forgeDownloadSourceCombo(nullptr), m_fabricDownloadSourceCombo(nullptr), m_optiFineDownloadSourceCombo(nullptr), m_neoForgeDownloadSourceCombo(nullptr), m_backgroundModeCombo(nullptr), m_solidColorSection(nullptr), m_imageSection(nullptr), m_solidColorBtn(nullptr), m_imagePathEdit(nullptr), m_browseImageBtn(nullptr), m_javaListWidget(nullptr), m_javaEmptyLabel(nullptr), m_globalJavaCombo(nullptr), m_autoSelectJavaCheck(nullptr), m_systemInfoSettings(nullptr), m_aboutSettings(nullptr)
{
    initUI();
}

SettingsPage::~SettingsPage()
{
}

void SettingsPage::initUI()
{
    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);
    m_mainLayout->setSpacing(0);
    m_rightFrame = new QFrame(this);
    m_rightFrame->setObjectName("settingsRightFrame");
    m_rightLayout = new QVBoxLayout(m_rightFrame);
    m_rightLayout->setContentsMargins(0, 0, 0, 0);
    m_rightLayout->setSpacing(0);
    initRightContent();
    m_mainLayout->addWidget(m_rightFrame);
}

void SettingsPage::initRightContent()
{
    m_contentStack = new QStackedWidget(m_rightFrame);
    m_contentStack->setObjectName("settingsContentStack");
    // 内容堆栈外面再包一层：外层滚动区只按当前子页量设置页高度（见 SettingsContentHost）
    m_contentHost = new SettingsContentHost(m_contentStack, m_rightFrame);
    m_generalSettings = new QWidget(m_contentStack);
    m_generalSettings->setObjectName("settingsGeneralContent");
    m_interfaceSettings = new QWidget(m_contentStack);
    m_interfaceSettings->setObjectName("settingsInterfaceContent");
    m_globalGameSettings = new QWidget(m_contentStack);
    m_globalGameSettings->setObjectName("settingsGameContent");
    m_bedrockGameSettings = new QWidget(m_contentStack);
    m_bedrockGameSettings->setObjectName("settingsBedrockGameContent");
    m_rustSettings = new QWidget(m_contentStack);
    m_rustSettings->setObjectName("settingsRustContent");
    m_instanceSettings = new QWidget(m_contentStack);
    m_instanceSettings->setObjectName("settingsInstanceContent");
    m_javaManagerSettings = new QWidget(m_contentStack);
    m_javaManagerSettings->setObjectName("settingsJavaContent");
    m_advancedSettings = new QWidget(m_contentStack);
    m_advancedSettings->setObjectName("settingsAdvancedContent");
    m_keyBindSettings = new QWidget(m_contentStack);
    m_keyBindSettings->setObjectName("settingsKeyBindContent");
    m_systemInfoSettings = new QWidget(m_contentStack);
    m_systemInfoSettings->setObjectName("settingsSystemInfoContent");
    m_aiAssistantSettings = new QWidget(m_contentStack);
    m_aiAssistantSettings->setObjectName("settingsAiAssistantContent");
    m_aiProviderSettings = new QWidget(m_contentStack);
    m_aiProviderSettings->setObjectName("settingsAiProviderContent");
    m_aiMcpSettings = new QWidget(m_contentStack);
    m_aiMcpSettings->setObjectName("settingsAiMcpContent");
    m_aboutSettings = new QWidget(m_contentStack);
    m_aboutSettings->setObjectName("settingsAboutContent");
    m_projectionEditorSettings = new QWidget(m_contentStack);
    m_projectionEditorSettings->setObjectName("settingsProjectionEditorContent");
    // 操作设置：手机 / 平板一直有；电脑端在支持屏幕触屏控件的平台
    // （Windows、鸿蒙电脑）也保留，给触屏电脑开屏幕按键用。
    if (Platform::isMobile() || Platform::supportsDesktopTouchControls()) {
        m_controlSettings = new QWidget(m_contentStack);
        m_controlSettings->setObjectName("settingsControlContent");
    }
    // 图形层只有安卓的 Java 版用得到（鸿蒙走自己的运行依赖、桌面是原生 OpenGL）
    if (AndroidGraphicsLayer::isSupported()) {
        m_graphicsSettings = new QWidget(m_contentStack);
        m_graphicsSettings->setObjectName("settingsGraphicsContent");
    }
    // 按当前版本模式重建顺序，保证页签索引与侧边栏一致
    rebuildEditionStack();
    // 设置子页按需创建：只建当前要显示的这一页。以前这里把十几张设置页的
    // 控件一次性全建出来（配合整份主题样式表，首次打开要卡一到两秒），
    // 现在其余页面等切过去再建，首屏画完后还会在后台预热。
    ensureSubPageBuilt(m_contentStack->currentWidget());
    // 手机端：内容堆叠整体套一层滚动区，子设置页装不下时上下滑动查看
    m_rightLayout->addWidget(scrollableOnMobile(m_contentHost));
    // 换页后整张设置页的高度要跟着当前子页走（否则滚动区还按上一页的高度摆放）
    connect(m_contentStack, &QStackedWidget::currentChanged,
            this, &SettingsPage::refreshContentHeight);
}

void SettingsPage::refreshContentHeight()
{
    // 逐层失效「按当前子页量高度」的缓存，再通知外层滚动区重新摆放设置页
    if (m_contentStack)
        m_contentStack->updateGeometry();
    if (m_contentHost)
        m_contentHost->updateGeometry();
    if (m_rightLayout)
        m_rightLayout->invalidate();
    if (m_mainLayout)
        m_mainLayout->invalidate();
    updateGeometry();
}

void SettingsPage::onNavItemClicked(int index)
{
    // 切到还没建过的子页：先把它的控件建出来，再切过去
    ensureSubPageBuilt(m_contentStack->widget(index));
    m_contentStack->setCurrentIndex(index);
    m_currentIndex = index;
    // 子页刚建好时控件尺寸还没稳定，等布局跑完再按新页面重排一次高度
    QTimer::singleShot(0, this, &SettingsPage::refreshContentHeight);
    resetSettingsScroll();
    // 手机端：整页滚动区回到顶部，切换子页时从页首开始看
    if (auto *scroll = findChild<QScrollArea *>(QStringLiteral("settingsSubPageScroll")))
        if (auto *bar = scroll->verticalScrollBar())
            bar->setValue(0);
}

// ── 设置子页按需创建 ──────────────────────────────────────────────────────

bool SettingsPage::isSubPageBuilt(const QWidget *page) const
{
    return page && m_builtSubPages.contains(const_cast<QWidget *>(page));
}

QList<QWidget *> SettingsPage::allSubPages() const
{
    QList<QWidget *> pages;
    if (!m_contentStack)
        return pages;
    pages.reserve(m_contentStack->count());
    for (int i = 0; i < m_contentStack->count(); ++i)
        pages.append(m_contentStack->widget(i));
    return pages;
}

void SettingsPage::ensureSubPageBuilt(QWidget *page)
{
    if (!page || m_builtSubPages.contains(page))
        return;
    m_builtSubPages.insert(page);

    QElapsedTimer timer;
    timer.start();
    if (page == m_generalSettings) {
        initGeneralSettings();
    } else if (page == m_interfaceSettings) {
        initInterfaceSettings();
    } else if (page == m_globalGameSettings) {
        initGlobalGameSettings();
        // 基岩版模式下这几张 Java 专属卡片要隐藏：页面建好后按当前模式补一次
        updateGameSettingsForEdition();
    } else if (page == m_bedrockGameSettings) {
        initBedrockGameSettings();
    } else if (page == m_rustSettings) {
        initRustSettings();
    } else if (page == m_instanceSettings) {
        initInstanceSettings();
    } else if (page == m_javaManagerSettings) {
        initJavaManagerSettings();
    } else if (page == m_advancedSettings) {
        initAdvancedSettings();
    } else if (page == m_keyBindSettings) {
        initKeyBindSettings();
    } else if (page == m_systemInfoSettings) {
        initSystemInfoSettings();
    } else if (page == m_aiAssistantSettings) {
        initAiAssistantSettings();
        // MCP / 浏览器桥接状态在页面建好前就到了，这里回填
        applyPendingServerStatuses();
    } else if (page == m_aiProviderSettings) {
        initAiProviderSettings();
    } else if (page == m_aiMcpSettings) {
        initAiMcpSettings();
        // MCP / 浏览器桥接状态在页面建好前就到了，这里回填
        applyPendingServerStatuses();
    } else if (page == m_aboutSettings) {
        initAboutSettings();
    } else if (page == m_projectionEditorSettings) {
        initProjectionEditorSettings();
    } else if (page == m_controlSettings) {
        initControlSettings();
    } else if (page == m_graphicsSettings) {
        initGraphicsSettings();
    } else {
        m_builtSubPages.remove(page);
        return;
    }
    qDebug() << "[SettingsPage]" << "设置子页已创建：" << page->objectName()
             << timer.elapsed() << "ms";
}

void SettingsPage::ensureAllSubPagesBuilt()
{
    for (QWidget *page : allSubPages())
        ensureSubPageBuilt(page);
}

void SettingsPage::startSubPageWarmUp()
{
    if (m_subPageWarmUpStarted)
        return;
    m_subPageWarmUpStarted = true;
    // 先把当前这一页画出来，过一会儿再把其余子页一个个建好：
    // 之后切页和顶栏搜索都不用现场等控件创建
    QTimer::singleShot(600, this, &SettingsPage::buildNextSubPageInBackground);
}

QList<QWidget *> SettingsPage::subPageWarmUpOrder() const
{
    // 顺序按实测的单页创建开销从小到大排：便宜的先建，重的（界面设置 / AI 助手）
    // 放到后台预热的最后，免得刚进设置页就撞上一段长卡顿
    QWidget *const cheapFirst[] = {
        m_systemInfoSettings, m_instanceSettings, m_javaManagerSettings,
        m_projectionEditorSettings, m_controlSettings, m_graphicsSettings, m_keyBindSettings,
        m_advancedSettings, m_globalGameSettings, m_generalSettings,
        m_aboutSettings, m_bedrockGameSettings, m_rustSettings,
        m_aiProviderSettings, m_aiMcpSettings, m_aiAssistantSettings, m_interfaceSettings,
    };
    const QList<QWidget *> inStack = allSubPages();
    QList<QWidget *> ordered;
    ordered.reserve(inStack.size());
    for (QWidget *page : cheapFirst) {
        if (page && inStack.contains(page))
            ordered.append(page);
    }
    return ordered;
}

void SettingsPage::buildNextSubPageInBackground()
{
    for (QWidget *page : subPageWarmUpOrder()) {
        if (m_builtSubPages.contains(page))
            continue;
        ensureSubPageBuilt(page);
        QTimer::singleShot(40, this, &SettingsPage::buildNextSubPageInBackground);
        return;
    }
}

void SettingsPage::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    startSubPageWarmUp();
}

void SettingsPage::resetSettingsScroll()
{
    QWidget *w = parentWidget();
    while (w) {
        if (auto *scrollArea = qobject_cast<QScrollArea*>(w)) {
            if (QScrollBar *bar = scrollArea->verticalScrollBar())
                bar->setValue(0);
            return;
        }
        w = w->parentWidget();
    }
}

void SettingsPage::onRestoreDefaults()
{
    // 按当前页面判断，而不是按页签序号：Java / 基岩版模式的页签顺序不同，
    // 新增子页后序号会整体后移，顺序判断很容易恢复错页面。
    QWidget *page = m_contentStack ? m_contentStack->currentWidget() : nullptr;
    if (!page)
        return;

    if (page == m_interfaceSettings) {
        qDebug() << "[SettingsPage]" << "恢复界面设置默认值";
        ThemeManager::instance()->setSidebarBgColor("");
        ThemeManager::instance()->resetColorOverrides();
        HomeCarouselStore::clearCustom();
        refreshHomeCarouselRows();
        emit carouselImagesChanged();
    } else if (page == m_rustSettings) {
        qDebug() << "[SettingsPage]" << "恢复 Rust 版设置默认值";
        SettingsManager::instance()->setProperty("horizon/autoCheckUpdates", true);
        SettingsManager::instance()->setProperty("horizon/mirrorBase", QString());
        SettingsManager::instance()->setProperty("horizon/minecraftDir", QString());
    } else if (page == m_advancedSettings) {
        qDebug() << "[SettingsPage]" << "恢复高级设置默认值";
        SettingsManager::instance()->setForumBaseUrl(QString());
    } else if (page == m_aiAssistantSettings) {
        qDebug() << "[SettingsPage]" << "恢复AI助手设置默认值";
        SettingsManager::instance()->setProperty("ai/customSystemPrompt/chat", QString());
        SettingsManager::instance()->setProperty("ai/customSystemPrompt/work", QString());
        SettingsManager::instance()->setProperty("ai/systemPromptLibrary", QString());
        SettingsManager::instance()->setProperty("ai/defaultModelId", QString());
        refreshAiDefaultModelCombo();
    } else if (page == m_projectionEditorSettings) {
        qDebug() << "[SettingsPage]" << "恢复投影编辑器设置默认值";
        ProjectionEditorSettings::resetToDefaults();
        refreshProjectionEditorSettingsControls();
    }
}

void SettingsPage::onThemeChanged(int index)
{
    switch (index) {
    case 0: ThemeManager::instance()->loadTheme(ThemeManager::LightTheme); break;
    case 1: ThemeManager::instance()->loadTheme(ThemeManager::DarkTheme); break;
    case 2: ThemeManager::instance()->loadTheme(ThemeManager::CustomTheme); break;
    default: break;
    }
}

void SettingsPage::onBackgroundModeChanged(int index)
{
    auto mode = static_cast<BackgroundManager::BackgroundMode>(index);
    BackgroundManager::instance()->setMode(mode);
}

void SettingsPage::setCurrentSettingsTab(int index)
{
    if (index >= 0 && index < m_contentStack->count()) {
        // 懒创建：第一次切到某一页时才建它的控件
        ensureSubPageBuilt(m_contentStack->widget(index));
        m_contentStack->setCurrentIndex(index);
        m_currentIndex = index;
        // 切到 AI 助手子页时刷新默认模型下拉（模型可能在别处增删）
        if (m_contentStack->currentWidget() == m_aiAssistantSettings) {
            refreshAiDefaultModelCombo();
        }
        // 子导航搜索词保持生效：应用到新切换到的设置面板
        if (!m_pageFilterQuery.isEmpty())
            m_panelFilter.apply(m_contentStack->currentWidget(), m_pageFilterQuery);
        // 过滤会改变当前子页的高度：等布局跑完再按新页面重排一次
        QTimer::singleShot(0, this, &SettingsPage::refreshContentHeight);
    }
    // 切换设置子页时重置外层滚动位置，避免新页面停留在上一子页的滚动位置
    resetSettingsScroll();
}

int SettingsPage::tabIndex(SettingsTabId id) const
{
    if (!m_contentStack)
        return -1;

    QWidget *page = nullptr;
    switch (id) {
    case GeneralTab: page = m_generalSettings; break;
    case InterfaceTab: page = m_interfaceSettings; break;
    case ControlTab: page = m_controlSettings; break;
    case KeyBindTab: page = m_keyBindSettings; break;
    case AdvancedTab: page = m_advancedSettings; break;
    case GameTab: page = m_bedrockMode ? m_bedrockGameSettings : m_globalGameSettings; break;
    case RustTab: page = m_rustSettings; break;
    case InstanceTab: page = m_instanceSettings; break;
    case JavaTab: page = m_javaManagerSettings; break;
    case GraphicsTab: page = m_graphicsSettings; break;
    case AiAssistantTab: page = m_aiAssistantSettings; break;
    case AiProviderTab: page = m_aiProviderSettings; break;
    case AiMcpTab: page = m_aiMcpSettings; break;
    case ProjectionEditorTab: page = m_projectionEditorSettings; break;
    case SystemInfoTab: page = m_systemInfoSettings; break;
    case AboutTab: page = m_aboutSettings; break;
    }

    return page ? m_contentStack->indexOf(page) : -1;
}

QString SettingsPage::tabTitle(int index) const
{
    if (!m_contentStack)
        return QString();

    QWidget *page = m_contentStack->widget(index);
    if (!page)
        return QString();

    if (page == m_generalSettings) return tr("设置>常规");
    if (page == m_interfaceSettings) return tr("设置>样式");
    if (page == m_globalGameSettings || page == m_bedrockGameSettings)
        return tr("设置>全局游戏");
    if (page == m_rustSettings) return tr("设置>Rust 版");
    if (page == m_controlSettings) return tr("设置>操作设置");
    if (page == m_graphicsSettings) return tr("设置>图形层");
    if (page == m_instanceSettings) return tr("设置>实例");
    if (page == m_javaManagerSettings) return tr("设置>Java");
    if (page == m_advancedSettings) return tr("设置>高级");
    if (page == m_keyBindSettings) return tr("设置>按键绑定");
    if (page == m_systemInfoSettings) return tr("设置>系统信息");
    if (page == m_aiAssistantSettings) return tr("设置>AI>常规");
    if (page == m_aiProviderSettings) return tr("设置>AI>服务商");
    if (page == m_aiMcpSettings) return tr("设置>AI>MCP");
    if (page == m_aboutSettings) return tr("设置>关于");
    if (page == m_projectionEditorSettings) return tr("设置>投影编辑器");
    return QString();
}

int SettingsPage::pluginManageTabIndex() const
{
    // 插件页不在内容堆栈里：它的子导航序号按约定取设置内容页数量
    return m_contentStack ? m_contentStack->count() : -1;
}

bool SettingsPage::isPluginManageTab(int index) const
{
    return index >= 0 && index == pluginManageTabIndex();
}

void SettingsPage::applyPageFilter(const QString &query)
{
    m_pageFilterQuery = query;
    QWidget *panel = m_contentStack ? m_contentStack->currentWidget() : nullptr;
    if (query.isEmpty())
        m_panelFilter.clear();
    else
        m_panelFilter.apply(panel, query);
    // 过滤会隐藏部分设置行，当前子页高度变了：等布局跑完再重排一次
    QTimer::singleShot(0, this, &SettingsPage::refreshContentHeight);
}

// ── 顶栏全局搜索：设置项索引与定位 ────────────────────────────────────────

namespace {

/** 设置行/卡片标题里可能带 HTML（加粗、高亮），取出纯文字用于匹配 */
QString plainTextOf(const QString &text)
{
    if (!Qt::mightBeRichText(text))
        return text.trimmed();
    return QTextDocumentFragment::fromHtml(text).toPlainText().trimmed();
}

/** 设置行的第一行文字就是设置项名 */
QString rowTitleOf(const QWidget *row)
{
    if (!row)
        return QString();
    // 有的设置行开头是一整段说明文字，取「第一个不太长的标签」当标题更接近设置项名
    QString fallback;
    for (const QLabel *label : row->findChildren<QLabel *>()) {
        const QString text = plainTextOf(label->text());
        if (text.isEmpty())
            continue;
        if (fallback.isEmpty())
            fallback = text;
        if (text.length() <= 40)
            return text;
    }
    return fallback.left(60);
}

} // namespace

QVector<SettingsPage::SearchableRow> SettingsPage::searchableRows() const
{
    // 设置子页是懒创建的：顶栏搜索要扫全部设置项，这里先把剩下的子页建出来
    // （只在用户真的打开搜索时才付这份开销，打开设置页本身不再等）
    const_cast<SettingsPage *>(this)->ensureAllSubPagesBuilt();

    QVector<SearchableRow> rows;
    if (!m_contentStack)
        return rows;

    for (int i = 0; i < m_contentStack->count(); ++i) {
        QWidget *page = m_contentStack->widget(i);
        if (!page)
            continue;
        const QString pageTitle = tabTitle(i);

        // 卡片标题本身也是可搜的（搜「壁纸」能直接到那张卡）
        const auto cards = page->findChildren<CollapsibleSectionCard *>();
        for (CollapsibleSectionCard *card : cards) {
            const QString cardTitle = plainTextOf(card->title());

            QVector<SearchableRow> cardRows;
            QVBoxLayout *content = card->contentLayout();
            if (content) {
                for (int r = 0; r < content->count(); ++r) {
                    QLayoutItem *item = content->itemAt(r);
                    QWidget *row = item ? item->widget() : nullptr;
                    if (!row)
                        continue;
                    const QString title = rowTitleOf(row);
                    if (title.isEmpty())
                        continue;
                    SearchableRow info;
                    info.title = title;
                    info.cardTitle = cardTitle;
                    info.pageTitle = pageTitle;
                    info.stackIndex = i;
                    cardRows.append(info);
                }
            }

            // 卡片标题若不是某一行自己的名字，就单独占一条（同一张卡只有一个设置项时别重复）
            bool titleCovered = false;
            for (const SearchableRow &info : cardRows) {
                if (info.title.compare(cardTitle, Qt::CaseInsensitive) == 0) {
                    titleCovered = true;
                    break;
                }
            }
            if (!cardTitle.isEmpty() && !titleCovered) {
                SearchableRow info;
                info.title = cardTitle;
                info.pageTitle = pageTitle;
                info.stackIndex = i;
                rows.append(info);
            }
            rows += cardRows;
        }
    }
    return rows;
}

int SettingsPage::openSettingRow(int stackIndex, const QString &rowText)
{
    if (!m_contentStack)
        return -1;
    // 目标设置项可能在还没建过的子页里：先保证所有子页都建好再扫描
    ensureAllSubPagesBuilt();
    const QString needle = rowText.trimmed();
    if (needle.isEmpty())
        return -1;

    int foundPage = -1;
    QWidget *target = nullptr;
    CollapsibleSectionCard *targetCard = nullptr;

    // 只给一页就在这一页里找；否则从当前页开始、再全量扫一遍
    QVector<int> order;
    if (stackIndex >= 0 && stackIndex < m_contentStack->count())
        order.append(stackIndex);
    for (int i = 0; i < m_contentStack->count(); ++i) {
        if (!order.contains(i))
            order.append(i);
    }

    const auto scan = [&](bool exact) {
        for (const int index : order) {
            QWidget *page = m_contentStack->widget(index);
            if (!page)
                continue;
            const auto cards = page->findChildren<CollapsibleSectionCard *>();
            for (CollapsibleSectionCard *card : cards) {
                const QString cardTitle = plainTextOf(card->title());
                const bool cardHit = exact ? cardTitle.compare(needle, Qt::CaseInsensitive) == 0
                                           : cardTitle.contains(needle, Qt::CaseInsensitive);
                if (cardHit) {
                    foundPage = index;
                    target = card;
                    targetCard = card;
                    return;
                }
                QVBoxLayout *content = card->contentLayout();
                if (!content)
                    continue;
                for (int r = 0; r < content->count(); ++r) {
                    QLayoutItem *item = content->itemAt(r);
                    QWidget *row = item ? item->widget() : nullptr;
                    if (!row)
                        continue;
                    const QString title = rowTitleOf(row);
                    const bool rowHit = exact ? title.compare(needle, Qt::CaseInsensitive) == 0
                                              : PageFilter::collectText(row).contains(
                                                    needle, Qt::CaseInsensitive);
                    if (!rowHit)
                        continue;
                    foundPage = index;
                    target = row;
                    targetCard = card;
                    return;
                }
            }
        }
    };

    scan(true);   // 先精确匹配设置项名，避免「启用」这种词落到别的行
    if (!target)
        scan(false);
    if (!target || foundPage < 0)
        return -1;

    // 折叠的卡片先展开，否则滚过去也是空的
    if (targetCard && targetCard->isCollapsed())
        targetCard->setCollapsed(false);

    // 切到该项所在的设置子页（与点子导航同一条路径）
    onNavItemClicked(foundPage);

    // 过滤到这一项：子导航搜索框里会显示关键词，用户清空即恢复全部设置
    applyPageFilter(needle);

    // 等布局稳定后再滚：过滤会重排卡片高度
    QPointer<QWidget> guard(target);
    QTimer::singleShot(80, this, [this, guard]() {
        if (!guard)
            return;
        QWidget *w = guard->parentWidget();
        while (w && w != this) {
            if (auto *area = qobject_cast<QScrollArea *>(w)) {
                area->ensureWidgetVisible(guard, 0, 120);
                return;
            }
            w = w->parentWidget();
        }
    });
    return foundPage;
}

SettingsPage::SettingsTabId SettingsPage::tabIdForIndex(int index) const
{
    // 枚举顺序与内容堆栈无固定关系（Java / 基岩版模式不同），反查最稳
    static const SettingsTabId kIds[] = {
        GeneralTab, InterfaceTab, ControlTab, KeyBindTab, AdvancedTab, GameTab, RustTab,
        InstanceTab, JavaTab, GraphicsTab, AiAssistantTab, AiProviderTab, AiMcpTab,
        ProjectionEditorTab, SystemInfoTab, AboutTab
    };
    for (const SettingsTabId id : kIds) {
        if (tabIndex(id) == index)
            return id;
    }
    return GeneralTab;
}

void SettingsPage::setBedrockMode(bool bedrock)
{
    if (m_bedrockMode == bedrock)
        return;
    m_bedrockMode = bedrock;
    if (bedrock)
        m_rustMode = false;
    rebuildEditionStack();
    updateGameSettingsForEdition();
    // 基岩版模式切回后保证停留在有效页签
    if (m_currentIndex >= m_contentStack->count())
        m_contentStack->setCurrentIndex(m_contentStack->count() - 1);
}

void SettingsPage::setRustMode(bool rust)
{
    if (m_rustMode == rust)
        return;
    m_rustMode = rust;
    if (rust)
        m_bedrockMode = false;
    rebuildEditionStack();
    updateGameSettingsForEdition();
    if (m_currentIndex >= m_contentStack->count())
        m_contentStack->setCurrentIndex(qMax(0, m_contentStack->count() - 1));
}

void SettingsPage::rebuildEditionStack()
{
    m_contentStack->removeWidget(m_generalSettings);
    m_contentStack->removeWidget(m_interfaceSettings);
    m_contentStack->removeWidget(m_globalGameSettings);
    m_contentStack->removeWidget(m_bedrockGameSettings);
    if (m_rustSettings)
        m_contentStack->removeWidget(m_rustSettings);
    m_contentStack->removeWidget(m_instanceSettings);
    m_contentStack->removeWidget(m_javaManagerSettings);
    m_contentStack->removeWidget(m_advancedSettings);
    m_contentStack->removeWidget(m_keyBindSettings);
    m_contentStack->removeWidget(m_systemInfoSettings);
    m_contentStack->removeWidget(m_aiAssistantSettings);
    if (m_aiProviderSettings)
        m_contentStack->removeWidget(m_aiProviderSettings);
    if (m_aiMcpSettings)
        m_contentStack->removeWidget(m_aiMcpSettings);
    m_contentStack->removeWidget(m_aboutSettings);
    m_contentStack->removeWidget(m_projectionEditorSettings);
    if (m_controlSettings)
        m_contentStack->removeWidget(m_controlSettings);
    if (m_graphicsSettings)
        m_contentStack->removeWidget(m_graphicsSettings);

    // 顺序必须与侧边栏设置子导航（SideBar::buildNavStructure）完全一致：
    // 启动器 → 游戏 → AI → 更多。

    // ── 启动器：常规 / 样式 / 操作设置 / 按键绑定 / 高级 ──
    m_contentStack->addWidget(m_generalSettings);
    m_contentStack->addWidget(m_interfaceSettings);
    if (m_controlSettings)
        m_contentStack->addWidget(m_controlSettings);
    m_contentStack->addWidget(m_keyBindSettings);
    // 高级设置里是 JVM 参数等 Java 版专属项，基岩版 / Rust 版不显示
    if (!m_bedrockMode && !m_rustMode)
        m_contentStack->addWidget(m_advancedSettings);

    // ── 游戏：全局游戏 / 实例 / Java（按版本模式换成对应页面）──
    if (m_rustMode) {
        m_contentStack->addWidget(m_rustSettings);
    } else if (m_bedrockMode) {
        m_contentStack->addWidget(m_bedrockGameSettings);
    } else {
        m_contentStack->addWidget(m_globalGameSettings);
        m_contentStack->addWidget(m_instanceSettings);
        m_contentStack->addWidget(m_javaManagerSettings);
        // 图形层只有安卓的 Java 版才有：渲染层 / 画面优化 / 图形层包
        if (m_graphicsSettings)
            m_contentStack->addWidget(m_graphicsSettings);
    }

    // ── AI：常规 / 服务商 / MCP ──
    m_contentStack->addWidget(m_aiAssistantSettings);
    m_contentStack->addWidget(m_aiProviderSettings);
    m_contentStack->addWidget(m_aiMcpSettings);

    // ── 更多：投影编辑器 / 系统信息 / 关于 ──
    // 投影编辑器为 Java 版内置功能，仅 Java 版设置页保留该项
    if (!m_bedrockMode && !m_rustMode)
        m_contentStack->addWidget(m_projectionEditorSettings);
    m_contentStack->addWidget(m_systemInfoSettings);
    m_contentStack->addWidget(m_aboutSettings);

    // 重建后 Java/基岩版子项顺序不同，旧 m_currentIndex 不再对应正确页签。
    // 复位到"常规"（0），并交由外层（onChildNavClicked）重新导航到目标子项。
    m_currentIndex = 0;
    if (m_contentStack->count() > 0)
        m_contentStack->setCurrentIndex(0);
}

void SettingsPage::initBedrockGameSettings()
{
    QVBoxLayout *layout = new QVBoxLayout(m_bedrockGameSettings);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    SettingsBedrockGamePage *bedrockGamePage = new SettingsBedrockGamePage(m_bedrockGameSettings);
    layout->addWidget(bedrockGamePage);

    // 管理实例：请求跳转到基岩版实例选择页
    QWidget *w = window();
    if (w) {
        connect(bedrockGamePage, &SettingsBedrockGamePage::manageInstancesRequested,
                w, [w]() {
            QMetaObject::invokeMethod(w, "showBedrockInstanceSelectPage", Qt::QueuedConnection);
        });
    }
}

void SettingsPage::initRustSettings()
{
    QVBoxLayout *layout = new QVBoxLayout(m_rustSettings);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    SettingsRustPage *page = new SettingsRustPage(m_rustSettings);
    layout->addWidget(page);

    QWidget *w = window();
    if (w) {
        connect(page, &SettingsRustPage::manageInstancesRequested, w, [w]() {
            QMetaObject::invokeMethod(w, "showRustInstanceSelectPage", Qt::QueuedConnection);
        });
        connect(page, &SettingsRustPage::openBuildsRequested, w, [w]() {
            QMetaObject::invokeMethod(w, "showRustBuildsPage", Qt::QueuedConnection);
        });
        connect(page, &SettingsRustPage::openAccountRequested, w, [w]() {
            QMetaObject::invokeMethod(w, "showRustAccountPage", Qt::QueuedConnection);
        });
    }
}

void SettingsPage::updateGameSettingsForEdition()
{
    if (m_gameInstallPathCard)
        m_gameInstallPathCard->setVisible(!m_bedrockMode);
    if (m_gameJavaPathCard)
        m_gameJavaPathCard->setVisible(!m_bedrockMode);
    if (m_gameMemoryCard)
        m_gameMemoryCard->setVisible(!m_bedrockMode);
}

void SettingsPage::addHelpTooltip(QBoxLayout *layout, QLabel *label, const QString &text)
{
    label->setToolTip(text);
    
    QToolButton *helpBtn = new QToolButton();
    helpBtn->setText("i");
    helpBtn->setObjectName("helpButton");
    helpBtn->setToolTip(text);
    helpBtn->setCursor(Qt::PointingHandCursor);
    helpBtn->setFixedSize(18, 18);
    
    connect(helpBtn, &QToolButton::clicked, [text, helpBtn]() {
        QToolTip::showText(helpBtn->mapToGlobal(QPoint(helpBtn->width() + 4, -4)), text, helpBtn, QRect(), 5000);
    });
    
    for (int i = 0; i < layout->count(); ++i) {
        if (layout->itemAt(i)->widget() == label) {
            layout->insertWidget(i + 1, helpBtn, 0, Qt::AlignVCenter);
            return;
        }
    }
    layout->addWidget(helpBtn);
}

void SettingsPage::disableWheelEffect(QWidget *widget)
{
    widget->installEventFilter(this);
}

QVBoxLayout *SettingsPage::createSettingsCard(QBoxLayout *parentLayout,
                                              const QString &title,
                                              bool startCollapsed)
{
    auto *card = new CollapsibleSectionCard(title, startCollapsed);
    parentLayout->addWidget(card);
    return card->contentLayout();
}

QFrame *SettingsPage::createSettingsHeader(QBoxLayout *parentLayout, const QString &title)
{
    auto *card = new QFrame();
    card->setObjectName(QStringLiteral("settingsHeaderCard"));
    card->setAttribute(Qt::WA_StyledBackground, true);

    QHBoxLayout *hLayout = new QHBoxLayout(card);
    hLayout->setContentsMargins(24, 12, 24, 12);
    hLayout->setSpacing(12);

    auto *titleLabel = new OutlinedLabel(title, card);
    titleLabel->setObjectName(QStringLiteral("sectionTitle"));
    hLayout->addWidget(titleLabel);
    hLayout->addStretch();

    auto *restoreBtn = new QPushButton(tr("恢复默认值"), card);
    restoreBtn->setObjectName(QStringLiteral("restoreDefaultsBtn"));
    connect(restoreBtn, &QPushButton::clicked, this, &SettingsPage::onRestoreDefaults);
    hLayout->addWidget(restoreBtn);

    parentLayout->addWidget(card);
    return card;
}

QHBoxLayout *SettingsPage::appendSettingRow(QVBoxLayout *cardLayout,
                                            const QString &title,
                                            const QString &desc,
                                            const QString &help,
                                            bool isLast)
{
    QFrame *row = new QFrame();
    row->setObjectName("settingRow");
    row->setAttribute(Qt::WA_StyledBackground, true);
    if (isLast) {
        row->setProperty("lastRow", true);
    }

    QHBoxLayout *rowLayout = new QHBoxLayout(row);
    rowLayout->setContentsMargins(24, 16, 24, 16);
    rowLayout->setSpacing(20);

    QWidget *info = new QWidget(row);
    info->setObjectName("settingInfo");
    QVBoxLayout *infoLayout = new QVBoxLayout(info);
    infoLayout->setContentsMargins(0, 0, 0, 0);
    infoLayout->setSpacing(4);

    if (!title.isEmpty()) {
        QHBoxLayout *titleRow = new QHBoxLayout();
        titleRow->setContentsMargins(0, 0, 0, 0);
        titleRow->setSpacing(6);

        QLabel *titleLabel = new QLabel(title, info);
        titleLabel->setObjectName("settingTitle");
        titleRow->addWidget(titleLabel);

        if (!help.isEmpty()) {
            addHelpTooltip(titleRow, titleLabel, help);
        }
        titleRow->addStretch();
        infoLayout->addLayout(titleRow);
    }

    if (!desc.isEmpty()) {
        QLabel *descLabel = new QLabel(desc, info);
        descLabel->setObjectName("settingDesc");
        descLabel->setWordWrap(true);
        infoLayout->addWidget(descLabel);
    }

    rowLayout->addWidget(info, 1);

    cardLayout->addWidget(row);
    return rowLayout;
}

QVBoxLayout *SettingsPage::appendSettingBlock(QVBoxLayout *cardLayout,
                                              const QString &title,
                                              const QString &desc,
                                              const QString &help,
                                              bool isLast)
{
    QFrame *row = new QFrame();
    row->setObjectName("settingRow");
    row->setAttribute(Qt::WA_StyledBackground, true);
    if (isLast) {
        row->setProperty("lastRow", true);
    }

    QVBoxLayout *rowLayout = new QVBoxLayout(row);
    rowLayout->setContentsMargins(24, 16, 24, 16);
    rowLayout->setSpacing(10);

    if (!title.isEmpty()) {
        QHBoxLayout *titleRow = new QHBoxLayout();
        titleRow->setContentsMargins(0, 0, 0, 0);
        titleRow->setSpacing(6);

        QLabel *titleLabel = new QLabel(title, row);
        titleLabel->setObjectName("settingTitle");
        titleRow->addWidget(titleLabel);

        if (!help.isEmpty()) {
            addHelpTooltip(titleRow, titleLabel, help);
        }
        titleRow->addStretch();
        rowLayout->addLayout(titleRow);
    }

    if (!desc.isEmpty()) {
        QLabel *descLabel = new QLabel(desc, row);
        descLabel->setObjectName("settingDesc");
        descLabel->setWordWrap(true);
        rowLayout->addWidget(descLabel);
    }

    cardLayout->addWidget(row);
    return rowLayout;
}

bool SettingsPage::eventFilter(QObject *obj, QEvent *event)
{
    if (event->type() == QEvent::Wheel) {
        if (qobject_cast<QComboBox*>(obj) || qobject_cast<QSlider*>(obj)) {
            return true;
        }
    }
    return QWidget::eventFilter(obj, event);
}

void SettingsPage::changeEvent(QEvent *event)
{
    if (event->type() == QEvent::LanguageChange) {
        retranslateUi();
    }
    QWidget::changeEvent(event);
}

void SettingsPage::retranslateUi()
{
    const auto labels = findChildren<QLabel *>();
    for (QLabel *label : labels) {
        QString text = label->text();
        if (!text.isEmpty() && label->objectName() != "sectionTitle") {
            QString translated = tr(text.toUtf8().constData());
            if (translated != text) {
                label->setText(translated);
            }
        }
    }

    const auto groups = findChildren<QGroupBox *>();
    for (QGroupBox *group : groups) {
        QString title = group->title();
        if (!title.isEmpty()) {
            QString translated = tr(title.toUtf8().constData());
            if (translated != title) {
                group->setTitle(translated);
            }
        }
    }

    const auto buttons = findChildren<QPushButton *>();
    for (QPushButton *btn : buttons) {
        QString text = btn->text();
        if (!text.isEmpty()) {
            QString translated = tr(text.toUtf8().constData());
            if (translated != text) {
                btn->setText(translated);
            }
        }
    }

    const auto checks = findChildren<QCheckBox *>();
    for (QCheckBox *cb : checks) {
        QString text = cb->text();
        if (!text.isEmpty()) {
            QString translated = tr(text.toUtf8().constData());
            if (translated != text) {
                cb->setText(translated);
            }
        }
    }
}

void SettingsPage::initKeyBindSettings()
{
  QVBoxLayout *layout = new QVBoxLayout(m_keyBindSettings);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->setSpacing(0);

  SettingsKeyBindPage *keyBindPage = new SettingsKeyBindPage(m_keyBindSettings);
  layout->addWidget(keyBindPage);

  // 按键绑定变更时通知 MainWindow 重新加载快捷键
  QWidget *w = window();
  if (w)
  {
    connect(keyBindPage, &SettingsKeyBindPage::bindingsChanged,
            w, [w]() {
      QMetaObject::invokeMethod(w, "reloadShortcuts", Qt::QueuedConnection);
    });

    // 绑定捕获期间禁用快捷键，避免快捷键触发导致绑定失败
    connect(keyBindPage, &SettingsKeyBindPage::captureStarted, w, [w]() {
      QMetaObject::invokeMethod(w, "setShortcutsEnabled", Qt::DirectConnection, Q_ARG(bool, false));
    });
    connect(keyBindPage, &SettingsKeyBindPage::captureFinished, w, [w]() {
      QMetaObject::invokeMethod(w, "setShortcutsEnabled", Qt::DirectConnection, Q_ARG(bool, true));
    });
  }
}

void SettingsPage::paintEvent(QPaintEvent *event)
{
    QStyleOption opt;
    opt.initFrom(this);
    QPainter p(this);
    style()->drawPrimitive(QStyle::PE_Widget, &opt, &p, this);
    QWidget::paintEvent(event);
}