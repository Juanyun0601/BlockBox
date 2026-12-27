/**
 * @file   RustResourcesPage.cpp
 * @brief  Rust 版资源页：调用官方启动器搜索 / 安装资源
 * @author BlockBox Team
 * @date   2026-12-06
 */
#include "RustResourcesPage.h"

#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QUrl>
#include <QStandardItemModel>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

#include "components/AppInputDialog.h"
#include "components/NotificationManager.h"
#include "components/OutlinedLabel.h"
#include "components/SearchSuggestPopup.h"
#include "utils/horizon/HorizonAndroidApp.h"
#include "utils/horizon/HorizonHealth.h"
#include "utils/horizon/HorizonInstanceManager.h"
#include "utils/horizon/HorizonPaths.h"
#include "utils/horizon/HorizonSession.h"
#include "utils/links/LinkRouter.h"
#include "utils/SearchSuggestSource.h"

namespace {

QPushButton *makeActionButton(QWidget *parent, const QString &text, bool primary)
{
    auto *button = new QPushButton(text, parent);
    button->setObjectName(primary ? QStringLiteral("appDialogBtnPrimary")
                                  : QStringLiteral("appDialogBtn"));
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

QString downloadCountText(qint64 count)
{
    if (count >= 1000000)
        return QStringLiteral("%1M").arg(count / 1000000.0, 0, 'f', 1);
    if (count >= 1000)
        return QStringLiteral("%1K").arg(count / 1000.0, 0, 'f', 1);
    return QString::number(count);
}

} // namespace

RustResourcesPage::RustResourcesPage(QWidget *parent)
    : QWidget(parent)
{
    buildUi();

    HorizonModsService *mods = HorizonModsService::instance();
    connect(mods, &HorizonModsService::searchFinished, this,
            &RustResourcesPage::showResults);
    connect(mods, &HorizonModsService::installLog, this, [this](const QString &line) {
        if (m_log)
            m_log->appendPlainText(line);
    });
    connect(mods, &HorizonModsService::installFinished, this,
            [this](bool ok, const QString &message) {
        if (m_log)
            m_log->appendPlainText(message);
        if (m_status) {
            m_status->setText(ok ? tr("安装完成。")
                                 : tr("安装失败：%1").arg(message));
        }
        updateButtons();
    });

    connect(HorizonInstanceManager::instance(), &HorizonInstanceManager::changed, this,
            &RustResourcesPage::updateButtons);

    setCategory(Category::Modpacks);
}

void RustResourcesPage::buildUi()
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(32, 24, 32, 24);
    layout->setSpacing(12);

    m_title = new OutlinedLabel(tr("资源"), this);
    m_title->setObjectName(QStringLiteral("sectionTitle"));
    layout->addWidget(m_title);

    m_subtitle = new QLabel(this);
    m_subtitle->setObjectName(QStringLiteral("sectionSubtitle"));
    m_subtitle->setWordWrap(true);
    layout->addWidget(m_subtitle);

    QHBoxLayout *searchRow = new QHBoxLayout();
    searchRow->setContentsMargins(0, 6, 0, 0);
    searchRow->setSpacing(10);

    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText(tr("搜索 Horizon 注册表（由 Horizon 官方启动器下载）"));
    m_searchEdit->setClearButtonEnabled(true);
    connect(m_searchEdit, &QLineEdit::returnPressed, this,
            &RustResourcesPage::startSearch);
    searchRow->addWidget(m_searchEdit, 1);

    auto *sourceLabel = new QLabel(tr("来源:"), this);
    sourceLabel->setObjectName(QStringLiteral("filterLabel"));
    searchRow->addWidget(sourceLabel);

    m_sourceCombo = new QComboBox(this);
    m_sourceCombo->setMinimumWidth(170);
    m_sourceCombo->addItem(QStringLiteral("Horizon"), QStringLiteral("horizon"));
    // 手机端没有官方启动器，Modrinth 源先不提供
    if (!HorizonAndroidApp::isAndroidRuntime())
        m_sourceCombo->addItem(QStringLiteral("Modrinth"), QStringLiteral("modrinth"));
    searchRow->addWidget(m_sourceCombo);

    m_searchBtn = makeActionButton(this, tr("搜索"), true);
    connect(m_searchBtn, &QPushButton::clicked, this, &RustResourcesPage::startSearch);
    searchRow->addWidget(m_searchBtn);
    layout->addLayout(searchRow);

    // 联想词：点到搜索框显示历史搜索 / 猜你想搜，输入后显示候选
    setupSearchSuggestions();

    m_status = new QLabel(this);
    m_status->setObjectName(QStringLiteral("editionInfoText"));
    m_status->setWordWrap(true);
    layout->addWidget(m_status);

    m_resultList = new QListWidget(this);
    m_resultList->setMinimumHeight(240);
    m_resultList->setSelectionMode(QAbstractItemView::SingleSelection);
    connect(m_resultList, &QListWidget::itemDoubleClicked, this,
            [this](QListWidgetItem *) { openSelectedPage(); });
    connect(m_resultList, &QListWidget::itemSelectionChanged, this,
            &RustResourcesPage::updateButtons);
    layout->addWidget(m_resultList, 1);

    QHBoxLayout *actions = new QHBoxLayout();
    actions->setContentsMargins(0, 4, 0, 0);
    actions->setSpacing(10);

    m_installBtn = makeActionButton(
        this, HorizonAndroidApp::isAndroidRuntime() ? tr("在网页里下载") : tr("下载并安装"), true);
    connect(m_installBtn, &QPushButton::clicked, this,
            &RustResourcesPage::installSelected);
    actions->addWidget(m_installBtn);

    m_openPageBtn = makeActionButton(this, tr("打开项目页"), false);
    connect(m_openPageBtn, &QPushButton::clicked, this,
            &RustResourcesPage::openSelectedPage);
    actions->addWidget(m_openPageBtn);

    m_localInstallBtn = makeActionButton(this, tr("安装本地文件"), false);
    connect(m_localInstallBtn, &QPushButton::clicked, this,
            &RustResourcesPage::installLocalFile);
    actions->addWidget(m_localInstallBtn);

    m_importModpackBtn = makeActionButton(this, tr("导入本地整合包"), false);
    connect(m_importModpackBtn, &QPushButton::clicked, this,
            &RustResourcesPage::openModpackImport);
    m_importModpackBtn->hide();
    actions->addWidget(m_importModpackBtn);
    actions->addStretch();
    layout->addLayout(actions);

    QWidget *logCard = new QWidget(this);
    logCard->setObjectName(QStringLiteral("contentCard"));
    auto *logLayout = new QVBoxLayout(logCard);
    logLayout->setContentsMargins(16, 12, 16, 12);
    logLayout->setSpacing(6);

    auto *logTitle = new QLabel(tr("下载输出"), logCard);
    logTitle->setObjectName(QStringLiteral("editionInfoTitle"));
    logLayout->addWidget(logTitle);

    m_log = new QPlainTextEdit(logCard);
    m_log->setReadOnly(true);
    m_log->setMaximumBlockCount(600);
    m_log->setMinimumHeight(100);
    m_log->setMaximumHeight(150);
    QFont mono(QStringLiteral("Consolas"));
    mono.setStyleHint(QFont::Monospace);
    mono.setPointSize(9);
    m_log->setFont(mono);
    m_log->setPlaceholderText(tr("安装时的输出会显示在这里。"));
    logLayout->addWidget(m_log);
    layout->addWidget(logCard);
}

void RustResourcesPage::setCategory(Category category)
{
    m_category = category;
    m_title->setText(categoryTitle(category));
    m_subtitle->setText(categoryHint(category));
    m_searchEdit->setPlaceholderText(
        HorizonAndroidApp::isAndroidRuntime()
            ? tr("搜索%1（Horizon 注册表）").arg(categoryTitle(category))
            : tr("搜索%1（通过 Horizon 官方启动器下载）").arg(categoryTitle(category)));

    m_importModpackBtn->setVisible(category == Category::Modpacks);
    m_localInstallBtn->setVisible(category != Category::Modpacks);
    m_resultList->clear();
    m_items.clear();
    updateButtons();

    startSearch();
}

void RustResourcesPage::startSearch()
{
    if (HorizonModsService::instance()->isSearching())
        return;

    m_status->setText(tr("正在搜索…"));
    m_searchBtn->setEnabled(false);
    const QString keyword = m_searchEdit->text().trimmed();
    if (!keyword.isEmpty())
        rememberSearchKeyword(keyword);
    const QString source = m_sourceCombo
                               ? m_sourceCombo->currentData().toString()
                               : QStringLiteral("horizon");
    HorizonModsService::instance()->search(serviceKind(), keyword,
                                           source.isEmpty()
                                               ? QStringLiteral("horizon")
                                               : source);
}

void RustResourcesPage::rememberSearchKeyword(const QString &keyword)
{
    m_recentSearches =
        SearchSuggest::rememberKeyword(QStringLiteral("rust/searchRecent/") + kindKey(), keyword, 8);
}

void RustResourcesPage::setupSearchSuggestions()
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
        startSearch();
    });
    connect(m_suggest, &SearchSuggestPopup::suggestionRequested, this,
            &RustResourcesPage::refreshSearchSuggestions);

    m_suggestTimer = new QTimer(this);
    m_suggestTimer->setSingleShot(true);
    m_suggestTimer->setInterval(90);
    connect(m_suggestTimer, &QTimer::timeout, this,
            &RustResourcesPage::refreshSearchSuggestions);
    connect(m_searchEdit, &QLineEdit::textEdited, this, [this](const QString &) {
        if (m_suggestTimer)
            m_suggestTimer->start();
    });
}

void RustResourcesPage::refreshSearchSuggestions()
{
    if (!m_suggest || !m_searchEdit)
        return;

    const QString text = m_searchEdit->text().trimmed();
    if (!m_searchEdit->hasFocus()) {
        m_suggest->dismiss();
        return;
    }

    const QString historyKey = QStringLiteral("rust/searchRecent/") + kindKey();
    m_recentSearches = SearchSuggest::recentKeywords(historyKey, 8);

    if (text.isEmpty()) {
        const QVector<SearchSuggestEntry> idle =
            SearchSuggest::buildIdleContentEntries(m_recentSearches, kindKey(), 10);
        m_suggest->showEntries(idle, QString());
        return;
    }

    QStringList loadedTitles;
    loadedTitles.reserve(m_items.size());
    for (const HorizonModItem &item : m_items) {
        if (!item.title.trimmed().isEmpty())
            loadedTitles.append(item.title.trimmed());
    }

    const QVector<SearchSuggestEntry> entries = SearchSuggest::buildContentEntries(
        text, m_recentSearches, loadedTitles, nullptr, 8);
    m_suggest->showEntries(entries, text);
}

void RustResourcesPage::showResults(bool ok, const QVector<HorizonModItem> &items,
                                    const QString &message)
{
    m_searchBtn->setEnabled(true);
    m_resultList->clear();
    m_items = items;

    if (!ok) {
        m_status->setText(tr("搜索失败：%1").arg(message));
        updateButtons();
        return;
    }

    if (items.isEmpty()) {
        m_status->setText(tr("没有搜到内容；换个关键词再试。"));
        updateButtons();
        return;
    }

    for (const HorizonModItem &item : items) {
        const QString support = HorizonModsService::supportText(item);
        QString text = tr("%1　·　%2　·　%3 次下载　·　%4")
                           .arg(item.title,
                                item.author.isEmpty() ? tr("未知作者") : item.author,
                                downloadCountText(item.downloads), support);
        if (!item.summary.isEmpty())
            text += QLatin1Char('\n') + item.summary;
        if (!item.reason.isEmpty() && item.support.compare(QStringLiteral("Works"),
                                                           Qt::CaseInsensitive) != 0) {
            text += QLatin1Char('\n') + item.reason;
        }

        auto *row = new QListWidgetItem(text, m_resultList);
        row->setToolTip(item.page);
    }

    m_status->setText(
        HorizonAndroidApp::isAndroidRuntime()
            ? tr("共 %1 个结果；选中后点「在网页里下载」。").arg(items.size())
            : tr("共 %1 个结果；选中后点「下载并安装」。").arg(items.size()));
    updateButtons();
}

void RustResourcesPage::installSelected()
{
    const int index = m_resultList->currentRow();
    if (index < 0 || index >= m_items.size()) {
        NotificationManager::showInfo(this, tr("先选中一个结果。"));
        return;
    }

    const HorizonModItem item = m_items.at(index);
    if (HorizonAndroidApp::isAndroidRuntime()) {
        // 手机端改为在项目页里点下载，下载完会自动交给 Starling 安装
        if (item.source == QStringLiteral("horizon") && !item.page.isEmpty()
            && LinkRouter::instance()->openInAppWindow(QUrl(item.page), item.title, this,
                                                        kindKey())) {
            return;
        }
        NotificationManager::showInfo(
            this, tr("手机版的资源要在 Starling 里安装；先点开项目页，在页面里点下载。"));
        return;
    }
    if (item.support.compare(QStringLiteral("No"), Qt::CaseInsensitive) == 0) {
        NotificationManager::showInfo(
            this, tr("Horizon 官方标记这个项目不兼容：%1").arg(item.reason));
        return;
    }

    const QString id = instanceId();
    if (id.isEmpty()) {
        NotificationManager::showInfo(this, tr("先在实例管理里选择一个 Rust 实例。"));
        return;
    }

    QString world;
    if (m_category == Category::DataPacks) {
        const QStringList worlds = HorizonMaintenance::worldNames(id);
        if (worlds.isEmpty()) {
            NotificationManager::showInfo(
                this, tr("这个实例还没有存档；先创建一个世界再装数据包。"));
            return;
        }
        bool ok = false;
        world = AppInputDialog::getItem(this, tr("安装数据包"), tr("装进哪个存档"),
                                        worlds, 0, false, &ok);
        if (!ok || world.isEmpty())
            return;
    }

    m_log->clear();
    m_status->setText(tr("正在下载并安装：%1 …").arg(item.title));
    HorizonModsService::instance()->install(item, serviceKind(), id, world);
    updateButtons();
}

void RustResourcesPage::openSelectedPage()
{
    const int index = m_resultList->currentRow();
    if (index < 0 || index >= m_items.size())
        return;
    const HorizonModItem &item = m_items.at(index);
    const QString page = item.page;
    if (page.isEmpty())
        return;
    // Horizon 项目页在方块盒子内置窗口里打开，页面里点下载会装进当前选中的实例
    if (item.source == QStringLiteral("horizon")
        && LinkRouter::instance()->openInAppWindow(QUrl(page), item.title, this, kindKey())) {
        return;
    }
    QDesktopServices::openUrl(QUrl(page));
}

void RustResourcesPage::installLocalFile()
{
    if (HorizonAndroidApp::isAndroidRuntime()) {
        NotificationManager::showInfo(
            this, tr("手机版的资源要在 Starling 里安装；方块盒子手机端不代装。"));
        return;
    }
    const QString id = instanceId();
    if (id.isEmpty()) {
        NotificationManager::showInfo(this, tr("先在实例管理里选择一个 Rust 实例。"));
        return;
    }

    HorizonMaintenance::ContentKind kind = HorizonMaintenance::ContentKind::Mod;
    QString title = tr("选择模组文件");
    QString filter = tr("模组 (*.jar *.zip);;所有文件 (*)");
    switch (m_category) {
    case Category::Mods:
        break;
    case Category::ResourcePacks:
        kind = HorizonMaintenance::ContentKind::ResourcePack;
        title = tr("选择资源包");
        filter = tr("资源包 (*.zip);;所有文件 (*)");
        break;
    case Category::ShaderPacks:
        kind = HorizonMaintenance::ContentKind::ShaderPack;
        title = tr("选择光影包");
        filter = tr("光影包 (*.zip);;所有文件 (*)");
        break;
    case Category::DataPacks:
        kind = HorizonMaintenance::ContentKind::DataPack;
        title = tr("选择数据包");
        filter = tr("数据包 (*.zip);;所有文件 (*)");
        break;
    case Category::Modpacks:
        return;
    }

    const QString source = QFileDialog::getOpenFileName(this, title, QString(), filter);
    if (source.isEmpty())
        return;

    QString destPath;
    QString error;
    if (HorizonMaintenance::installContent(id, kind, source, &destPath, &error)) {
        NotificationManager::showSuccess(
            this, tr("已放入：%1").arg(QFileInfo(destPath).fileName()));
        m_status->setText(tr("本地文件已安装。"));
    } else {
        NotificationManager::showError(this, error);
    }
}

void RustResourcesPage::openModpackImport()
{
    if (HorizonAndroidApp::isAndroidRuntime()) {
        NotificationManager::showInfo(
            this, tr("手机版的整合包要在 Starling 里导入；方块盒子手机端不代装。"));
        return;
    }
    const QString path = QFileDialog::getOpenFileName(
        this, tr("选择整合包"), QString(),
        tr("整合包 (*.mrpack *.zip);;所有文件 (*)"));
    if (path.isEmpty())
        return;

    m_log->clear();
    HorizonSession::instance()->importModpack(path);
    m_status->setText(tr("正在导入整合包…"));
}

void RustResourcesPage::refresh()
{
    updateButtons();
}

void RustResourcesPage::updateButtons()
{
    const bool hasSelection = m_resultList && m_resultList->currentRow() >= 0
                              && m_resultList->currentRow() < m_items.size();
    const bool hasInstance = !instanceId().isEmpty();
    const bool busy = HorizonModsService::instance()->isInstalling()
                      || HorizonModsService::instance()->isSearching();

    m_installBtn->setEnabled(hasSelection && hasInstance && !busy);
    m_openPageBtn->setEnabled(hasSelection);
    m_localInstallBtn->setEnabled(hasInstance);
    m_importModpackBtn->setEnabled(!HorizonSession::instance()->isImportingModpack());
    m_searchBtn->setEnabled(!busy);
}

HorizonModsService::Kind RustResourcesPage::serviceKind() const
{
    switch (m_category) {
    case Category::Modpacks:     return HorizonModsService::Kind::Modpack;
    case Category::Mods:         return HorizonModsService::Kind::Mod;
    case Category::ResourcePacks:return HorizonModsService::Kind::ResourcePack;
    case Category::ShaderPacks:  return HorizonModsService::Kind::ShaderPack;
    case Category::DataPacks:    return HorizonModsService::Kind::DataPack;
    }
    return HorizonModsService::Kind::Mod;
}

QString RustResourcesPage::kindKey() const
{
    switch (m_category) {
    case Category::Modpacks:     return QStringLiteral("modpack");
    case Category::Mods:         return QStringLiteral("mod");
    case Category::ResourcePacks:return QStringLiteral("resourcepack");
    case Category::ShaderPacks:  return QStringLiteral("shader");
    case Category::DataPacks:    return QStringLiteral("datapack");
    }
    return QStringLiteral("mod");
}

QString RustResourcesPage::categoryTitle(Category category) const
{
    switch (category) {
    case Category::Modpacks:     return tr("整合包");
    case Category::Mods:         return tr("模组");
    case Category::ResourcePacks:return tr("资源包");
    case Category::ShaderPacks:  return tr("光影包");
    case Category::DataPacks:    return tr("数据包");
    }
    return tr("资源");
}

QString RustResourcesPage::categoryHint(Category category) const
{
    if (HorizonAndroidApp::isAndroidRuntime()) {
        return tr("搜索 Horizon 注册表；点开项目页会在方块盒子里打开，"
                  "页面里点下载会自动交给 Starling 安装。");
    }
    switch (category) {
    case Category::Modpacks:
        return tr("通过 Horizon 官方启动器的模组浏览器搜索 Horizon 注册表或 Modrinth；安装后会导入成 Horizon 的整合包。"
                  "也可以导入本地 .mrpack / zip。");
    case Category::Mods:
        return tr("通过 Horizon 官方启动器搜索并安装；官方会把能移植的 Java 模组转换后放进当前实例。");
    case Category::ResourcePacks:
        return tr("通过 Horizon 官方启动器搜索并安装资源包，直接落进当前实例的 resourcepacks。");
    case Category::ShaderPacks:
        return tr("通过 Horizon 官方启动器搜索光影包；Horizon 光影加载器对 Iris / OptiFine 包只是部分支持。");
    case Category::DataPacks:
        return tr("通过 Horizon 官方启动器搜索数据包，安装时选择要装进哪个存档。");
    }
    return QString();
}

QString RustResourcesPage::instanceId() const
{
    return HorizonInstanceManager::instance()->activeInstanceId();
}
