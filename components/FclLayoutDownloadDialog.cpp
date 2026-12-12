/**
 * @file   FclLayoutDownloadDialog.cpp
 * @brief  在线下载 FCL 键位布局的弹窗实现
 * @author BlockBox Team
 * @date   2026-12-06
 */
#include "FclLayoutDownloadDialog.h"

#include <QComboBox>
#include <QDir>
#include <QFileDialog>
#include <QHash>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QShowEvent>
#include <QStandardPaths>
#include <QStyle>
#include <QUrl>
#include <QVBoxLayout>

#include "AppMessageBox.h"
#include "platform.h"
#include "utils/ThemeManager.h"
#include "utils/TouchScroll.h"
#include "utils/UiMetrics.h"

namespace {

constexpr int kCardWidth = 780;
constexpr int kCardHeight = 660;
constexpr int kMinCardWidth = 520;
constexpr int kMinCardHeight = 340;

/** 手机形态判定：真机按平台走；测试 / 排障可用 BLOCKBOX_MOBILE_UI=1 强制打开
 *  （与 platform.h 里 BLOCKBOX_FORM_FACTOR 同一套路），桌面默认关闭 */
bool useMobileCardLayout()
{
    if (Platform::isMobile())
        return true;
    return qEnvironmentVariableIntValue("BLOCKBOX_MOBILE_UI") == 1;
}

} // namespace

FclLayoutDownloadDialog::FclLayoutDownloadDialog(QWidget *parent)
    : AppDialogBase(parent)
{
    setObjectName(QStringLiteral("fclLayoutDownloadDialog"));
    setWindowTitle(tr("下载 FCL 布局"));
    m_mobileMode = useMobileCardLayout();
    m_network = new QNetworkAccessManager(this);
    buildUi();
    initStyle();
    reload();
}

bool FclLayoutDownloadDialog::isChinese() const
{
    return QLocale::system().name().startsWith(QLatin1String("zh"));
}

void FclLayoutDownloadDialog::buildUi()
{
    QWidget *card = new QWidget(this);
    card->setObjectName(QStringLiteral("fclDownloadCard"));
    if (m_mobileMode) {
        // 手机上整屏铺满：手机横屏逻辑高度只有 ~600（整屏按 0.6 缩放），原来 340 高的
        // 居中卡片里塞进标题、说明、搜索、筛选之后列表只剩一两行，看着就是个「小窗」。
        // 这里让卡片吃满宿主窗口（安卓弹窗就是铺满宿主的覆盖层），列表整块留给内容滚动。
        QWidget *host = hostWindow();
        const QSize hostArea = (host && host != this && !host->size().isEmpty())
                                   ? host->size() * 0.92
                                   : QSize();
        const QSize screenArea =
            UiMetrics::fitToScreen(this, QSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX));
        card->setMinimumSize(hostArea.isEmpty() ? screenArea : hostArea.boundedTo(screenArea));
    } else {
        // 给一个实在的最小尺寸：列表行、筛选栏都要横向空间，太小会把文字挤成一条
        card->setMinimumSize(kMinCardWidth, kMinCardHeight);
        card->setMaximumSize(kCardWidth, kCardHeight);
    }
    // 小屏（手机横屏）里让卡片铺满可用高度，列表自己滚动，不会被截掉底部按钮
    card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    QVBoxLayout *cardLayout = new QVBoxLayout(card);
    // 手机上屏幕本来就小，内边距收窄，多留一行列表的位置
    cardLayout->setContentsMargins(m_mobileMode ? 12 : 20,
                                   m_mobileMode ? 10 : 16,
                                   m_mobileMode ? 12 : 20,
                                   m_mobileMode ? 10 : 16);
    cardLayout->setSpacing(10);

    QHBoxLayout *titleRow = new QHBoxLayout();
    QLabel *title = new QLabel(tr("下载 FCL 布局"), card);
    title->setObjectName(QStringLiteral("fclDownloadTitle"));
    titleRow->addWidget(title);
    titleRow->addStretch();
    m_refreshBtn = new QPushButton(tr("刷新"), card);
    m_refreshBtn->setObjectName(QStringLiteral("fclSmallBtn"));
    titleRow->addWidget(m_refreshBtn);
    cardLayout->addLayout(titleRow);

    QLabel *hint = new QLabel(tr("这些是 FCL 官方仓库里玩家分享的触控布局，点「使用」下载后直接放进编辑器，"
                                 "还需要点「保存」才会生效。位置和大小按手机横屏换算，可再拖动微调。"), card);
    hint->setObjectName(QStringLiteral("fclDownloadHint"));
    hint->setWordWrap(true);
    cardLayout->addWidget(hint);

    QHBoxLayout *searchRow = new QHBoxLayout();
    searchRow->setSpacing(8);
    m_searchEdit = new QLineEdit(card);
    m_searchEdit->setPlaceholderText(tr("搜索布局名称，如 PVP、生存、键鼠"));
    m_searchEdit->setClearButtonEnabled(true);
    searchRow->addWidget(m_searchEdit, 1);
    cardLayout->addLayout(searchRow);

    QLabel *categoryLabel = new QLabel(tr("分类"), card);
    m_categoryCombo = new QComboBox(card);
    QLabel *sourceLabel = new QLabel(tr("下载源"), card);
    m_sourceCombo = new QComboBox(card);
    m_sourceCombo->addItem(tr("GitHub"), 0);
    m_sourceCombo->addItem(tr("国内镜像"), 1);
    m_sourceCombo->setCurrentIndex(isChinese() ? 1 : 0);

    if (m_mobileMode) {
        // 手机竖屏窄：「分类」和「下载源」各占一行，两个下拉都拿到整行宽度，
        // 下拉里的分类名不会被挤成半截
        QHBoxLayout *categoryRow = new QHBoxLayout();
        categoryRow->setSpacing(8);
        categoryRow->addWidget(categoryLabel);
        categoryRow->addWidget(m_categoryCombo, 1);
        cardLayout->addLayout(categoryRow);

        QHBoxLayout *sourceRow = new QHBoxLayout();
        sourceRow->setSpacing(8);
        sourceRow->addWidget(sourceLabel);
        sourceRow->addWidget(m_sourceCombo, 1);
        cardLayout->addLayout(sourceRow);
    } else {
        QHBoxLayout *filterRow = new QHBoxLayout();
        filterRow->setSpacing(8);
        filterRow->addWidget(categoryLabel);
        filterRow->addWidget(m_categoryCombo, 1);
        filterRow->addWidget(sourceLabel);
        filterRow->addWidget(m_sourceCombo, 1);
        cardLayout->addLayout(filterRow);
    }

    m_scroll = new QScrollArea(card);
    m_scroll->setObjectName(QStringLiteral("fclDownloadScroll"));
    m_scroll->setWidgetResizable(true);
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_listBody = new QWidget(m_scroll);
    m_listBody->setObjectName(QStringLiteral("fclDownloadBody"));
    m_listLayout = new QVBoxLayout(m_listBody);
    m_listLayout->setContentsMargins(0, 0, 0, 0);
    m_listLayout->setSpacing(8);
    m_scroll->setWidget(m_listBody);
    m_scroll->viewport()->setAutoFillBackground(false);
    // 手机上没有滚轮，QScrollArea 默认不认手指拖动，列表只能靠拽那根细滚动条。
    // 接上全局的拖动滚动（桌面端不注册，行为不变）
    if (m_mobileMode)
        TouchScroll::enableDragScroll(m_scroll);
    cardLayout->addWidget(m_scroll, 1);

    m_emptyLabel = new QLabel(tr("正在获取布局列表…"), card);
    m_emptyLabel->setObjectName(QStringLiteral("fclDownloadStatus"));
    m_emptyLabel->setWordWrap(true);
    cardLayout->addWidget(m_emptyLabel);

    QHBoxLayout *bottomRow = new QHBoxLayout();
    bottomRow->setSpacing(8);
    m_retryBtn = new QPushButton(tr("重试"), card);
    m_retryBtn->setObjectName(QStringLiteral("fclSmallBtn"));
    m_retryBtn->setVisible(false);
    bottomRow->addWidget(m_retryBtn);
    QPushButton *fileBtn = new QPushButton(tr("从本地文件导入"), card);
    fileBtn->setObjectName(QStringLiteral("fclSmallBtn"));
    m_fileBtn = fileBtn;
    bottomRow->addWidget(fileBtn);
    bottomRow->addStretch();
    QPushButton *closeBtn = new QPushButton(tr("关闭"), card);
    closeBtn->setObjectName(QStringLiteral("fclPrimaryBtn"));
    bottomRow->addWidget(closeBtn);
    cardLayout->addLayout(bottomRow);

    QVBoxLayout *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->addWidget(card, 0, Qt::AlignCenter);

    m_statusLabel = m_emptyLabel;

    connect(m_searchEdit, &QLineEdit::textChanged, this, [this](const QString &) { rebuildList(); });
    connect(m_categoryCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) { rebuildList(); });
    connect(m_sourceCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) {
        if (m_busy)
            return;
        reload();
    });
    connect(m_refreshBtn, &QPushButton::clicked, this, [this]() {
        if (!m_busy)
            reload();
    });
    connect(m_retryBtn, &QPushButton::clicked, this, [this]() {
        if (!m_busy)
            reload();
    });
    connect(fileBtn, &QPushButton::clicked, this, &FclLayoutDownloadDialog::importFromFile);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::reject);
}

void FclLayoutDownloadDialog::setStatus(const QString &text, bool busy)
{
    if (!m_statusLabel)
        return;
    m_statusLabel->setText(text);
    m_statusLabel->setProperty("busy", busy);
    m_statusLabel->style()->unpolish(m_statusLabel);
    m_statusLabel->style()->polish(m_statusLabel);
}

void FclLayoutDownloadDialog::setLoading(bool loading)
{
    m_busy = loading;
    if (m_searchEdit)
        m_searchEdit->setEnabled(!loading);
    if (m_categoryCombo)
        m_categoryCombo->setEnabled(!loading);
    if (m_sourceCombo)
        m_sourceCombo->setEnabled(!loading);
    if (m_refreshBtn)
        m_refreshBtn->setEnabled(!loading);
    if (m_fileBtn)
        m_fileBtn->setEnabled(!loading);
    if (m_listBody)
        m_listBody->setEnabled(!loading);
    if (m_retryBtn)
        m_retryBtn->setVisible(!loading && m_loadFailed);
}

void FclLayoutDownloadDialog::reload()
{
    ++m_generation;
    const int generation = m_generation;
    m_loadFailed = false;
    m_entries.clear();
    m_categories.clear();
    setLoading(true);
    setStatus(tr("正在获取布局列表…"), true);
    if (m_retryBtn)
        m_retryBtn->setVisible(false);
    if (m_listLayout) {
        while (QLayoutItem *item = m_listLayout->takeAt(0)) {
            if (QWidget *widget = item->widget())
                widget->deleteLater();
            delete item;
        }
    }

    fetchJson(QStringLiteral("index.json"), generation,
              [this, generation](bool ok, const QByteArray &data) {
        if (generation != m_generation)
            return;
        if (!ok) {
            setLoading(false);
            m_loadFailed = true;
            if (m_retryBtn)
                m_retryBtn->setVisible(true);
            setStatus(tr("布局列表获取失败，检查网络后点「重试」，或换一个下载源。"));
            return;
        }
        m_entries = FclLayout::parseRepoIndex(data);
        fetchJson(QStringLiteral("category.json"), generation,
                  [this, generation](bool okCategories, const QByteArray &categoryData) {
            if (generation != m_generation)
                return;
            m_categories = okCategories ? FclLayout::parseRepoCategories(categoryData)
                                        : QVector<FclLayout::RepoCategory>();
            // 分类下拉框重建（保持「全部分类」在最前）
            if (m_categoryCombo) {
                const int previous = m_categoryCombo->currentData().toInt();
                m_categoryCombo->blockSignals(true);
                m_categoryCombo->clear();
                m_categoryCombo->addItem(tr("全部分类"), 0);
                for (const FclLayout::RepoCategory &category : m_categories)
                    m_categoryCombo->addItem(category.displayName(), category.id);
                const int index = m_categoryCombo->findData(previous);
                m_categoryCombo->setCurrentIndex(index >= 0 ? index : 0);
                m_categoryCombo->blockSignals(false);
            }
            setLoading(false);
            rebuildList();
        });
    });
}

void FclLayoutDownloadDialog::fetchJson(const QString &relativePath, int generation,
                                        const std::function<void(bool, const QByteArray &)> &done)
{
    if (!m_network || !m_sourceCombo)
        return;
    const bool chinaFirst = m_sourceCombo->currentData().toInt() != 0;
    QStringList urls;
    urls.append(FclLayout::repoBaseUrl(chinaFirst) + relativePath);
    urls.append(FclLayout::repoBaseUrl(!chinaFirst) + relativePath);
    fetchJsonAt(urls, 0, generation, done);
}

void FclLayoutDownloadDialog::fetchJsonAt(const QStringList &urls, int index, int generation,
                                          const std::function<void(bool, const QByteArray &)> &done)
{
    if (index >= urls.size() || !m_network) {
        done(false, QByteArray());
        return;
    }

    QNetworkRequest request{QUrl(urls.at(index))};
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("BlockBox"));
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
    request.setTransferTimeout(20000);
#endif
    QNetworkReply *reply = m_network->get(request);
    connect(reply, &QNetworkReply::finished, this,
            [this, reply, urls, index, generation, done]() {
        reply->deleteLater();
        if (generation != m_generation)
            return; // 已重新拉取过列表，旧结果直接丢掉
        const QByteArray data = reply->readAll();
        const bool ok = reply->error() == QNetworkReply::NoError && !data.isEmpty();
        if (ok) {
            done(true, data);
            return;
        }
        // 当前源不通就自动换另一个源，用户不用自己去切
        fetchJsonAt(urls, index + 1, generation, done);
    });
}

void FclLayoutDownloadDialog::rebuildList()
{
    if (!m_listLayout)
        return;

    while (QLayoutItem *item = m_listLayout->takeAt(0)) {
        if (QWidget *widget = item->widget())
            widget->deleteLater();
        delete item;
    }

    const QString keyword = m_searchEdit ? m_searchEdit->text().trimmed() : QString();
    const int category = m_categoryCombo ? m_categoryCombo->currentData().toInt() : 0;

    QHash<int, QString> categoryNames;
    for (const FclLayout::RepoCategory &entry : m_categories)
        categoryNames.insert(entry.id, entry.displayName());

    int shown = 0;
    for (const FclLayout::RepoEntry &entry : m_entries) {
        if (category != 0 && !entry.categories.contains(category))
            continue;
        if (!keyword.isEmpty()
            && !entry.name.contains(keyword, Qt::CaseInsensitive)
            && !entry.introduction.contains(keyword, Qt::CaseInsensitive))
            continue;

        QWidget *row = new QWidget(m_listBody);
        row->setObjectName(QStringLiteral("fclDownloadEntry"));
        QHBoxLayout *rowLayout = new QHBoxLayout(row);
        // 触屏行留厚一点：手指点「使用」时不至于点到旁边那一行
        rowLayout->setContentsMargins(12, m_mobileMode ? 12 : 10, 12, m_mobileMode ? 12 : 10);
        rowLayout->setSpacing(10);

        QVBoxLayout *textLayout = new QVBoxLayout();
        textLayout->setSpacing(3);
        QLabel *nameLabel = new QLabel(entry.name, row);
        nameLabel->setObjectName(QStringLiteral("fclEntryTitle"));
        nameLabel->setWordWrap(true);
        textLayout->addWidget(nameLabel);

        QStringList meta;
        for (int device : entry.devices)
            meta.append(FclLayout::deviceLabel(device));
        for (int id : entry.categories) {
            const QString name = categoryNames.value(id);
            if (!name.isEmpty())
                meta.append(name);
        }
        if (!meta.isEmpty()) {
            QLabel *metaLabel = new QLabel(meta.join(QStringLiteral(" · ")), row);
            metaLabel->setObjectName(QStringLiteral("fclEntryMeta"));
            textLayout->addWidget(metaLabel);
        }
        if (!entry.introduction.isEmpty()) {
            QLabel *introLabel = new QLabel(entry.introduction, row);
            introLabel->setObjectName(QStringLiteral("fclEntryIntro"));
            introLabel->setWordWrap(true);
            textLayout->addWidget(introLabel);
        }
        rowLayout->addLayout(textLayout, 1);

        QPushButton *useBtn = new QPushButton(tr("使用"), row);
        useBtn->setObjectName(QStringLiteral("fclUseBtn"));
        // 触屏上按钮要有能按住的面积，桌面保持原样
        useBtn->setMinimumSize(m_mobileMode ? 84 : 64, m_mobileMode ? 38 : 0);
        const QString entryId = entry.id;
        const QString entryName = entry.name;
        connect(useBtn, &QPushButton::clicked, this, [this, entryId, entryName]() {
            downloadEntry(entryId, entryName);
        });
        rowLayout->addWidget(useBtn, 0, Qt::AlignVCenter);

        m_listLayout->addWidget(row);
        ++shown;
    }

    m_listLayout->addStretch();

    if (shown == 0) {
        setStatus(m_entries.isEmpty() ? tr("还没有取到布局列表，点「重试」重新获取。")
                                      : tr("没有符合条件布局，换个关键词或分类试试。"));
    } else {
        setStatus(tr("共 %1 个布局，点「使用」下载并放进编辑器。").arg(shown));
    }
    if (m_scroll && m_scroll->verticalScrollBar())
        m_scroll->verticalScrollBar()->setValue(0);
}

void FclLayoutDownloadDialog::downloadEntry(const QString &id, const QString &name)
{
    if (m_busy || id.isEmpty())
        return;
    ++m_generation;
    const int generation = m_generation;
    setLoading(true);
    setStatus(tr("正在下载「%1」…").arg(name), true);

    fetchJson(QStringLiteral("repo_json/%1/version.json").arg(id), generation,
              [this, generation, id, name](bool ok, const QByteArray &data) {
        if (generation != m_generation)
            return;
        if (!ok) {
            setLoading(false);
            setStatus(tr("「%1」的版本信息没取到，换一个下载源或稍后再试。").arg(name));
            return;
        }
        const QJsonObject version = QJsonDocument::fromJson(data).object();
        const int versionCode = version.value(QStringLiteral("latest")).toObject()
                                    .value(QStringLiteral("versionCode")).toInt(1);
        fetchJson(QStringLiteral("repo_json/%1/versions/%2.json").arg(id).arg(versionCode),
                  generation, [this, generation, name](bool okLayout, const QByteArray &layoutData) {
            if (generation != m_generation)
                return;
            if (!okLayout) {
                setLoading(false);
                setStatus(tr("「%1」下载失败，换一个下载源或稍后再试。").arg(name));
                return;
            }
            FclLayout::ImportResult result = FclLayout::importLayout(layoutData);
            if (!result.ok) {
                setLoading(false);
                setStatus(tr("「%1」没能导入：%2").arg(name, result.error));
                return;
            }
            if (result.name.isEmpty())
                result.name = name;
            applyResult(result);
        });
    });
}

void FclLayoutDownloadDialog::importFromFile()
{
    QString startDir = FclLayout::localLayoutDir();
    if (startDir.isEmpty())
        startDir = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    if (startDir.isEmpty())
        startDir = QDir::homePath();
    const QString path = QFileDialog::getOpenFileName(
        this, tr("选择 FCL 布局文件"), startDir,
        tr("FCL 布局 (*.json);;所有文件 (*.*)"));
    if (path.isEmpty())
        return;

    const FclLayout::ImportResult result = FclLayout::importFile(path);
    if (!result.ok) {
        AppMessageBox::warning(this, tr("导入失败"), result.error);
        return;
    }
    applyResult(result);
}

void FclLayoutDownloadDialog::applyResult(const FclLayout::ImportResult &result)
{
    m_layout = result.controls;
    m_layoutName = result.name;
    m_warnings = result.warnings;
    setLoading(false);
    accept();
}

void FclLayoutDownloadDialog::initStyle()
{
    ThemeManager *tm = ThemeManager::instance();
    const QString themeColor = tm->currentThemeColor();
    const bool isLight = (tm->currentTheme() == ThemeManager::LightTheme);

    const QString cardBg      = isLight ? "rgba(255, 255, 255, 246)" : "rgba(46, 46, 50, 246)";
    const QString cardBorder  = isLight ? "rgba(210, 210, 210, 220)" : "rgba(92, 92, 98, 220)";
    const QString titleColor  = isLight ? "#1a1a1a" : "#f2f2f2";
    const QString textColor   = isLight ? "#333333" : "#e8e8e8";
    const QString hintColor   = isLight ? "#777777" : "#9a9aa2";
    const QString fieldBg     = isLight ? "#f5f5f5" : "#3b3b40";
    const QString fieldBorder = isLight ? "#d4d4d4" : "#55555a";
    const QString entryBg     = isLight ? "#f7f8fa" : "#3a3a40";
    const QString entryBorder = isLight ? "#e2e3e7" : "#4d4d54";
    const QString btnText     = isLight ? "#333333" : "#e8e8e8";

    const QString style = QString(
        "QWidget#fclDownloadCard {"
        "    background-color: %1;"
        "    border: 1px solid %2;"
        "    border-radius: 16px;"
        "}"
        "QLabel { color: %4; background-color: transparent; font-size: 12px; }"
        "QLabel#fclDownloadTitle { color: %3; font-size: 15px; font-weight: bold; }"
        "QLabel#fclDownloadHint { color: %5; font-size: 11px; }"
        "QLabel#fclDownloadStatus { color: %5; font-size: 11px; }"
        "QLabel#fclDownloadStatus[busy=\"true\"] { color: %9; }"
        "QScrollArea#fclDownloadScroll { background-color: transparent; border: none; }"
        "QWidget#fclDownloadBody { background-color: transparent; }"
        "QWidget#fclDownloadEntry {"
        "    background-color: %6;"
        "    border: 1px solid %7;"
        "    border-radius: 12px;"
        "}"
        "QLabel#fclEntryTitle { color: %3; font-size: 13px; font-weight: bold; }"
        "QLabel#fclEntryMeta { color: %5; font-size: 11px; }"
        "QLabel#fclEntryIntro { color: %4; font-size: 11px; }"
        "QLineEdit {"
        "    background-color: %6;"
        "    border: 1px solid %7;"
        "    border-radius: 8px;"
        "    color: %4;"
        "    padding: 5px 8px;"
        "    font-size: 12px;"
        "}"
        "QComboBox {"
        "    background-color: %6;"
        "    border: 1px solid %7;"
        "    border-radius: 8px;"
        "    color: %4;"
        "    padding: 4px 8px;"
        "    font-size: 12px;"
        "}"
        "QComboBox QAbstractItemView {"
        "    background-color: %6;"
        "    color: %4;"
        "    selection-background-color: %9;"
        "}"
        "QPushButton#fclSmallBtn {"
        "    background-color: %6;"
        "    border: 1px solid %7;"
        "    border-radius: 10px;"
        "    color: %8;"
        "    padding: 5px 14px;"
        "    font-size: 12px;"
        "}"
        "QPushButton#fclSmallBtn:hover { background-color: rgba(0,0,0,28); }"
        "QPushButton#fclUseBtn {"
        "    background-color: %9;"
        "    border: 1px solid %9;"
        "    border-radius: 10px;"
        "    color: #ffffff;"
        "    padding: 5px 14px;"
        "    font-size: 12px;"
        "}"
        "QPushButton#fclUseBtn:hover { background-color: %10; border-color: %10; }"
        "QPushButton#fclPrimaryBtn {"
        "    background-color: %9;"
        "    border: 1px solid %9;"
        "    border-radius: 12px;"
        "    color: #ffffff;"
        "    padding: 7px 22px;"
        "    font-size: 13px;"
        "}"
        "QPushButton#fclPrimaryBtn:hover { background-color: %10; border-color: %10; }"
    ).arg(cardBg, cardBorder, titleColor, textColor, hintColor,
          entryBg, entryBorder, btnText)
     .arg(themeColor, tm->getThemeColorHover());

    setStyleSheet(style);
}
