#include "ContentListPage.h"
#include "components/CardHoverReveal.h"
#include "components/CardMetaLabel.h"
#include "components/BlurLoadingOverlay.h"
#include "components/MasonryContentCard.h"
#include "layouts/MasonryLayout.h"
#include "utils/IconHelper.h"
#include "utils/SettingsManager.h"
#include "utils/ThemeManager.h"

#include <QApplication>
#include <QClipboard>
#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QMenu>
#include "components/AppMessageBox.h"
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QScrollBar>
#include <QSpacerItem>
#include <QTimer>
#include <QUrl>
#include <QtConcurrent>

namespace {
const char kGroupModeKey[] = "content_list/groupMode";

// 递归统计目录总大小（世界等目录型资源用，供大小筛选/排序）
qint64 dirTotalSize(const QString &path)
{
    qint64 total = 0;
    QDirIterator it(path, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext())
    {
        it.next();
        total += it.fileInfo().size();
    }
    return total;
}

// 分组标题的折叠箭头随主题文字色实时取色
class GroupChevron : public QWidget
{
public:
    explicit GroupChevron(bool expanded, QWidget *parent = nullptr)
        : QWidget(parent), m_expanded(expanded)
    {
        setFixedSize(16, 16);
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QColor color(ThemeManager::instance()->currentTextColor());
        color.setAlpha(170);
        p.setPen(QPen(color, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        const QPointF center = QRectF(rect()).center();
        QPainterPath path;
        if (m_expanded) {
            path.moveTo(center.x() - 4, center.y() + 2);
            path.lineTo(center.x(), center.y() - 2);
            path.lineTo(center.x() + 4, center.y() + 2);
        } else {
            path.moveTo(center.x() - 4, center.y() - 2);
            path.lineTo(center.x(), center.y() + 2);
            path.lineTo(center.x() + 4, center.y() - 2);
        }
        p.drawPath(path);
    }

private:
    bool m_expanded;
};
} // namespace

ContentListPage::ContentListPage(ContentType contentType, QWidget *parent)
    : QWidget(parent)
    , m_contentType(contentType)
    , m_config(ContentTypeConfig::getConfig(contentType))
    , m_instanceCombo(nullptr)
    , m_filterCombo(nullptr)
    , m_timeCombo(nullptr)
    , m_sizeCombo(nullptr)
    , m_sortCombo(nullptr)
    , m_refreshBtn(nullptr)
    , m_statsLabel(nullptr)
    , m_scrollArea(nullptr)
    , m_cardContainer(nullptr)
    , m_cardGridLayout(nullptr)
    , m_cardFlowLayout(nullptr)
    , m_viewSwitch(nullptr)
    , m_viewMode(ContentViewSwitch::List)
    , m_loadingOverlay(nullptr)
    , m_emptyLabel(nullptr)
    , m_currentFilter(FilterAll)
    , m_timeFilter(0)
    , m_sizeFilter(0)
    , m_sortMode(0)
    , m_isLoading(false)
{
    initUI();
    setupConnections();
    loadInstances();
}

ContentListPage::~ContentListPage()
{
}

void ContentListPage::initUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 10, 20, 10);
    mainLayout->setSpacing(10);

    // ---- 行1：实例选择 + 刷新 + 搜索 + 视图切换 + 分组 ----
    QHBoxLayout *topBar = new QHBoxLayout();
    topBar->setSpacing(8);
    QLabel *instLabel = new QLabel(tr("实例:"));
    instLabel->setObjectName("filterLabel");
    m_instanceCombo = new QComboBox();
    m_instanceCombo->setObjectName("instanceCombo");
    m_instanceCombo->setFixedHeight(32);
    m_instanceCombo->setMinimumWidth(200);
    topBar->addWidget(instLabel);
    topBar->addWidget(m_instanceCombo);

    m_refreshBtn = new QPushButton(tr("刷新"));
    m_refreshBtn->setObjectName("bottomActionBtn");
    m_refreshBtn->setFixedHeight(32);
    topBar->addWidget(m_refreshBtn);

    // 搜索（按名称过滤）
    m_searchEdit = new QLineEdit();
    m_searchEdit->setObjectName("modSearchEdit");
    m_searchEdit->setPlaceholderText(tr("搜索名称..."));
    m_searchEdit->setFixedHeight(32);
    m_searchEdit->setClearButtonEnabled(true);
    topBar->addWidget(m_searchEdit, 1);

    // 视图切换（列表式 / 瀑布流），偏好按内容类型持久化
    m_viewSwitch = new ContentViewSwitch(this);
    m_viewSwitch->setViewMode(ContentViewSwitch::loadPersisted(viewPrefKey(), ContentViewSwitch::List));
    m_viewMode = static_cast<int>(m_viewSwitch->viewMode());
    topBar->addWidget(m_viewSwitch);

    // 分组方式：不分组 / 按启用状态（列表视图）
    m_groupCombo = new QComboBox();
    m_groupCombo->setObjectName("instanceGroupCombo");
    m_groupCombo->setFixedHeight(32);
    m_groupCombo->setMinimumWidth(118);
    m_groupCombo->setToolTip(tr("按启用状态给本地资源分组"));
    m_groupCombo->addItem(tr("不分组"), GroupNone);
    m_groupCombo->addItem(tr("按启用状态"), GroupEnabled);
    const int savedGroupMode = SettingsManager::instance()
        ->getProperty(kGroupModeKey, static_cast<int>(GroupEnabled)).toInt();
    m_groupMode = (savedGroupMode == GroupNone || savedGroupMode == GroupEnabled)
        ? savedGroupMode : static_cast<int>(GroupEnabled);
    for (int i = 0; i < m_groupCombo->count(); ++i)
    {
        if (m_groupCombo->itemData(i).toInt() == m_groupMode)
        {
            m_groupCombo->setCurrentIndex(i);
            break;
        }
    }
    m_groupCombo->setVisible(m_viewMode == ContentViewSwitch::List);
    topBar->addWidget(m_groupCombo);
    mainLayout->addLayout(topBar);

    // ---- 行2：状态 / 时间 / 大小 / 排序 + 统计 ----
    QHBoxLayout *filterRow = new QHBoxLayout();
    filterRow->setSpacing(6);

    QLabel *filterLabel = new QLabel(tr("筛选:"));
    filterLabel->setObjectName("filterLabel");
    filterRow->addWidget(filterLabel);
    m_filterCombo = new QComboBox();
    m_filterCombo->setObjectName("filterCombo");
    m_filterCombo->setFixedHeight(32);
    m_filterCombo->addItem(tr("全部"), FilterAll);
    m_filterCombo->addItem(tr("已启用"), FilterEnabled);
    m_filterCombo->addItem(tr("已禁用"), FilterDisabled);
    filterRow->addWidget(m_filterCombo);

    auto makeFilterLabel = [this](const QString &text) -> QLabel* {
        QLabel *label = new QLabel(text, this);
        label->setObjectName("filterLabel");
        return label;
    };
    auto makeFilterCombo = [this]() -> QComboBox* {
        QComboBox *combo = new QComboBox(this);
        combo->setObjectName("filterCombo");
        combo->setFixedHeight(32);
        combo->setMinimumWidth(104);
        return combo;
    };

    filterRow->addWidget(makeFilterLabel(tr("时间:")));
    m_timeCombo = makeFilterCombo();
    m_timeCombo->addItem(tr("全部时间"), 0);
    m_timeCombo->addItem(tr("最近 7 天"), 1);
    m_timeCombo->addItem(tr("最近 30 天"), 2);
    m_timeCombo->addItem(tr("最近一年"), 3);
    filterRow->addWidget(m_timeCombo);

    filterRow->addWidget(makeFilterLabel(tr("大小:")));
    m_sizeCombo = makeFilterCombo();
    m_sizeCombo->addItem(tr("全部大小"), 0);
    m_sizeCombo->addItem(tr("小于 10 MB"), 1);
    m_sizeCombo->addItem(tr("10 ~ 100 MB"), 2);
    m_sizeCombo->addItem(tr("大于 100 MB"), 3);
    filterRow->addWidget(m_sizeCombo);

    filterRow->addWidget(makeFilterLabel(tr("排序:")));
    m_sortCombo = makeFilterCombo();
    m_sortCombo->setObjectName("searchSortCombo");
    m_sortCombo->addItem(tr("名称 A→Z"), 0);
    m_sortCombo->addItem(tr("名称 Z→A"), 1);
    m_sortCombo->addItem(tr("大小 大→小"), 2);
    m_sortCombo->addItem(tr("大小 小→大"), 3);
    m_sortCombo->addItem(tr("时间 新→旧"), 4);
    m_sortCombo->addItem(tr("时间 旧→新"), 5);
    filterRow->addWidget(m_sortCombo);

    filterRow->addStretch();

    m_statsLabel = new QLabel();
    m_statsLabel->setObjectName("statusLabel");
    filterRow->addWidget(m_statsLabel);
    mainLayout->addLayout(filterRow);

    // Scroll area
    m_scrollArea = new QScrollArea();
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    m_cardContainer = new QWidget();
    if (m_viewMode == ContentViewSwitch::List)
    {
        m_cardGridLayout = new QGridLayout(m_cardContainer);
        m_cardGridLayout->setContentsMargins(14, 0, 14, 0);
        m_cardGridLayout->setSpacing(8);
    }
    else
    {
        m_cardFlowLayout = new MasonryLayout(m_cardContainer, 0, 10, 10);
        m_cardFlowLayout->setContentsMargins(14, 0, 14, 0);
    }
    m_scrollArea->setWidget(m_cardContainer);
    mainLayout->addWidget(m_scrollArea, 1);

    // Blur loading overlay
    m_loadingOverlay = new BlurLoadingOverlay(this);
    m_loadingOverlay->hide();

    // Empty hint label
    m_emptyLabel = new QLabel(m_config.emptyHint);
    m_emptyLabel->setObjectName("exampleContentLabel");
    m_emptyLabel->setAlignment(Qt::AlignCenter);
    m_emptyLabel->hide();
    mainLayout->addWidget(m_emptyLabel);
}

void ContentListPage::setupConnections()
{
    connect(m_instanceCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ContentListPage::onInstanceChanged);
    connect(m_filterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ContentListPage::onFilterChanged);
    connect(m_timeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ContentListPage::onTimeFilterChanged);
    connect(m_sizeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ContentListPage::onSizeFilterChanged);
    connect(m_sortCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ContentListPage::onSortChanged);
    connect(m_groupCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ContentListPage::onGroupModeChanged);
    connect(m_refreshBtn, &QPushButton::clicked, this, &ContentListPage::onRefreshClicked);
    connect(m_searchEdit, &QLineEdit::textChanged,
            this, &ContentListPage::onSearchTextChanged);
    connect(m_viewSwitch, &ContentViewSwitch::viewModeChanged,
            this, &ContentListPage::onViewModeChanged);
}

void ContentListPage::loadInstances()
{
    m_instanceCombo->clear();
    m_instanceCombo->addItem(tr("请选择实例"), "");
    QList<InstanceFolderInfo> folders = SettingsManager::instance()->getInstanceFolders();
    for (const InstanceFolderInfo &folder : folders)
    {
        m_instanceCombo->addItem(folder.name, folder.path);
    }
}

void ContentListPage::onInstanceChanged(int index)
{
    Q_UNUSED(index);
    QString instancePath = m_instanceCombo->currentData().toString();
    if (!instancePath.isEmpty())
    {
        refreshContentList();
    }
}

void ContentListPage::onRefreshClicked()
{
    refreshContentList();
}

void ContentListPage::onSearchTextChanged(const QString &text)
{
    m_searchText = text.trimmed();
    applyFilter();
}

void ContentListPage::applyPageFilter(const QString &query)
{
    // 同步到页内搜索框：setText 触发 textChanged → 既有过滤管线
    if (m_searchEdit)
        m_searchEdit->setText(query);
}

void ContentListPage::onFilterChanged(int index)
{
    Q_UNUSED(index);
    m_currentFilter = m_filterCombo->currentData().toInt();
    applyFilter();
}

void ContentListPage::onTimeFilterChanged(int index)
{
    if (!m_timeCombo)
        return;
    m_timeFilter = m_timeCombo->itemData(index).toInt();
    applyFilter();
}

void ContentListPage::onSizeFilterChanged(int index)
{
    if (!m_sizeCombo)
        return;
    m_sizeFilter = m_sizeCombo->itemData(index).toInt();
    applyFilter();
}

void ContentListPage::onSortChanged(int index)
{
    if (!m_sortCombo)
        return;
    const int newMode = m_sortCombo->itemData(index).toInt();
    if (newMode == m_sortMode)
        return;
    m_sortMode = newMode;
    sortFileList();
    // 卡片与列表按索引一一对应，重排后须整体重建
    if (!m_modList.mods.isEmpty())
        rebuildCards();
}

/* 按当前排序模式重排 m_modList.mods（计数字段为标量，不受排序影响） */
void ContentListPage::sortFileList()
{
    const int mode = m_sortMode;
    // 名称比较忽略 .disabled 后缀，禁用项与本体排在一起
    auto displayName = [](const ModInfo &m) {
        QString n = m.fileName;
        if (n.endsWith(".disabled", Qt::CaseInsensitive))
            n.chop(9);
        return n;
    };
    std::sort(m_modList.mods.begin(), m_modList.mods.end(),
              [mode, &displayName](const ModInfo &a, const ModInfo &b) {
        switch (mode)
        {
        case 1:  // 名称 Z→A
            return QString::compare(displayName(a), displayName(b), Qt::CaseInsensitive) > 0;
        case 2:  // 大小 大→小
            return a.fileSize > b.fileSize;
        case 3:  // 大小 小→大
            return a.fileSize < b.fileSize;
        case 4:  // 时间 新→旧
            return a.dateModified > b.dateModified;
        case 5:  // 时间 旧→新
            return a.dateModified < b.dateModified;
        default: // 名称 A→Z
            return QString::compare(displayName(a), displayName(b), Qt::CaseInsensitive) < 0;
        }
    });
}

void ContentListPage::refreshContentList()
{
    QString instancePath = m_instanceCombo->currentData().toString();
    if (instancePath.isEmpty())
    {
        return;
    }
    m_isLoading = true;
    showLoading(true);
    showEmptyHint(false);
    clearCards();

    QString folderPath = instancePath + "/" + m_config.folderName;
    doScan(folderPath);
}

void ContentListPage::doScan(const QString &folderPath)
{
    QtConcurrent::run([this, folderPath]()
    {
        LocalModList result;
        result.mods.clear();
        result.enabledCount = 0;
        result.disabledCount = 0;
        result.totalCount = 0;

        QDir dir(folderPath);
        if (!dir.exists())
        {
            QMetaObject::invokeMethod(this, [this, result]()
            {
                onScanFinished(result);
            }, Qt::QueuedConnection);
            return;
        }

        if (m_contentType == ContentType::World)
        {
            // Scan subdirectories that contain a level.dat file
            QFileInfoList entries = dir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
            for (const QFileInfo &entry : entries)
            {
                QString dirName = entry.fileName();
                bool isDisabled = dirName.endsWith(".disabled");
                QString worldPath = entry.absoluteFilePath();

                // Check for level.dat
                QFileInfo levelDat(worldPath + "/level.dat");
                if (!levelDat.exists())
                {
                    continue;
                }

                ModInfo info;
                info.fileName = dirName;
                info.filePath = worldPath;
                // 世界是目录：递归统计总大小（工作线程内计算，供大小筛选/排序）
                info.fileSize = dirTotalSize(worldPath);
                info.dateModified = entry.lastModified();
                if (isDisabled)
                {
                    info.name = dirName.left(dirName.length() - 9);
                }
                else
                {
                    info.name = dirName;
                }
                info.enabled = !isDisabled;
                result.mods.append(info);
            }
        }
        else
        {
            // Scan files matching configured extensions
            QStringList nameFilters;
            for (const QString &ext : m_config.extensions)
            {
                nameFilters << ext << (ext + ".disabled");
            }

            QFileInfoList entries = dir.entryInfoList(nameFilters, QDir::Files);
            for (const QFileInfo &entry : entries)
            {
                QString fileName = entry.fileName();
                bool isDisabled = fileName.endsWith(".disabled");

                ModInfo info;
                info.fileName = fileName;
                info.filePath = entry.absoluteFilePath();
                info.fileSize = entry.size();
                info.dateModified = entry.lastModified();
                if (isDisabled)
                {
                    info.name = fileName.left(fileName.length() - 9);
                }
                else
                {
                    info.name = fileName;
                }
                info.enabled = !isDisabled;
                result.mods.append(info);
            }
        }

        // Sort by name (case insensitive)
        std::sort(result.mods.begin(), result.mods.end(),
                  [](const ModInfo &a, const ModInfo &b)
                  {
                      return a.name.compare(b.name, Qt::CaseInsensitive) < 0;
                  });

        // Count enabled/disabled/total
        for (const auto &mod : qAsConst(result.mods))
        {
            if (mod.enabled)
            {
                ++result.enabledCount;
            }
            else
            {
                ++result.disabledCount;
            }
        }
        result.totalCount = result.mods.size();

        QMetaObject::invokeMethod(this, [this, result]()
        {
            onScanFinished(result);
        }, Qt::QueuedConnection);
    });
}

void ContentListPage::onScanFinished(const LocalModList &result)
{
    m_isLoading = false;
    showLoading(false);
    m_modList = result;
    clearCards();

    // 按当前排序模式重排（默认名称 A→Z，与扫描顺序一致）
    sortFileList();

    for (const ModInfo &info : m_modList.mods)
    {
        addCard(info);
    }

    placeCards();
    // 统计文案与空态提示统一由 applyFilter 按筛选状态维护
    applyFilter();
}

QString ContentListPage::viewPrefKey() const
{
    return QStringLiteral("content_list_%1").arg(m_config.folderName);
}

/* 列表式卡片（自 onScanFinished 内联构建抽取，行为不变） */
QWidget *ContentListPage::createListCard(const ModInfo &info)
{
    QWidget *card = new QWidget(m_cardContainer);
    card->setObjectName("modCardListItem");
    card->setProperty("cardRole", "container");
    card->setFixedHeight(76);
    card->setCursor(Qt::PointingHandCursor);
    card->setProperty("modFilePath", info.filePath);
    card->setProperty("modFileName", info.fileName);
    card->setProperty("modEnabled", info.enabled);
    card->setContextMenuPolicy(Qt::CustomContextMenu);
    card->installEventFilter(this);
    connect(card, &QWidget::customContextMenuRequested, this, &ContentListPage::onContentContextMenu);

    QHBoxLayout *mainLayout = new QHBoxLayout(card);
    mainLayout->setContentsMargins(14, 12, 14, 12);
    mainLayout->setSpacing(14);

    QLabel *iconLabel = new QLabel();
    iconLabel->setObjectName("modCardIcon");
    iconLabel->setProperty("cardRole", "icon");
    iconLabel->setFixedSize(48, 48);
    iconLabel->setAlignment(Qt::AlignCenter);
    {
        QPixmap iconPix(48, 48);
        QColor iconColor = info.enabled ? QColor("#4CAF50") : QColor("#9E9E9E");
        iconPix.fill(iconColor.lighter(180));
        QPainter painter(&iconPix);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::white);
        QFont font;
        font.setBold(true);
        font.setPixelSize(24);
        painter.setFont(font);
        QString letter = info.name.isEmpty() ? "?" : info.name.left(1).toUpper();
        painter.drawText(iconPix.rect(), Qt::AlignCenter, letter);
        painter.end();
        iconLabel->setPixmap(iconPix);
    }
    mainLayout->addWidget(iconLabel);

    QVBoxLayout *infoLayout = new QVBoxLayout();
    infoLayout->setSpacing(6);
    infoLayout->setContentsMargins(0, 0, 0, 0);

    QString displayName = info.name.isEmpty() ? info.fileName : info.name;
    QLabel *nameLabel = new QLabel(displayName);
    nameLabel->setObjectName("modCardName");
    nameLabel->setProperty("cardRole", "name");
    infoLayout->addWidget(nameLabel);

    QWidget *chipsWidget = new QWidget();
    QHBoxLayout *chipsLayout = new QHBoxLayout(chipsWidget);
    chipsLayout->setContentsMargins(0, 0, 0, 0);
    chipsLayout->setSpacing(14);

    if (!info.latestVersion.isEmpty()) {
        auto *verChip = new CardMetaLabel(CardMetaIcons::version(),
                                          info.latestVersion, chipsWidget);
        chipsLayout->addWidget(verChip);
    }
    if (!info.loaderType.isEmpty()) {
        auto *loaderChip = new CardMetaLabel(CardMetaIcons::loader(),
                                             info.loaderType, chipsWidget);
        chipsLayout->addWidget(loaderChip);
    }

    chipsLayout->addStretch();
    infoLayout->addWidget(chipsWidget);
    mainLayout->addLayout(infoLayout, 1);

    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(4);
    btnLayout->setContentsMargins(0, 0, 0, 0);

    QColor themeColor(ThemeManager::instance()->currentThemeColor());

    auto createBtn = [&](const QString &iconPath, const QString &tip) -> QPushButton* {
        QPushButton *btn = new QPushButton();
        btn->setObjectName("modCardActionBtn");
        btn->setProperty("cardRole", "actionBtn");
        btn->setFixedSize(32, 32);
        btn->setToolTip(tip);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setIcon(IconHelper::loadColoredIcon(iconPath, themeColor, 18));
        btn->setIconSize(QSize(18, 18));
        return btn;
    };

    ModInfo capturedInfo = info;

    QPushButton *toggleBtn = createBtn(
        ":/Images/Icons/install.svg",
        info.enabled ? tr("禁用") : tr("启用"));
    connect(toggleBtn, &QPushButton::clicked, this, [this, capturedInfo]() {
        onToggleMod(capturedInfo);
    });
    btnLayout->addWidget(toggleBtn);

    // 问问AI 按钮：跳转 AI 助手并引用该本地资源
    {
        QPushButton *askAiBtn = createBtn(":/Images/Icons/nav_ai.svg", tr("问问AI"));
        ContentType type = m_contentType;
        connect(askAiBtn, &QPushButton::clicked, this, [this, capturedInfo, type]() {
            QString category;
            switch (type) {
            case ContentType::Mod: category = tr("本地模组"); break;
            case ContentType::ResourcePack: category = tr("本地资源包"); break;
            case ContentType::ShaderPack: category = tr("本地光影包"); break;
            case ContentType::World: category = tr("本地存档"); break;
            case ContentType::DataPack: category = tr("本地数据包"); break;
            default: category = tr("本地文件"); break;
            }
            QString displayName = capturedInfo.chineseName.isEmpty()
                ? (capturedInfo.englishName.isEmpty() ? capturedInfo.name : capturedInfo.englishName)
                : capturedInfo.chineseName;
            if (displayName.isEmpty())
                displayName = capturedInfo.fileName;
            ResourceReference ref;
            ref.category = category;
            ref.name = displayName;
            ref.path = capturedInfo.filePath;
            ref.size = capturedInfo.fileSize;
            emit askAiRequested(ref);
        });
        btnLayout->addWidget(askAiBtn);
    }

    QPushButton *deleteBtn = createBtn(":/Images/Icons/delete.svg", tr("删除"));
    deleteBtn->setIcon(IconHelper::loadColoredIcon(":/Images/Icons/delete.svg", QColor("#F44336"), 18));
    connect(deleteBtn, &QPushButton::clicked, this, [this, capturedInfo]() {
        onDeleteMod(capturedInfo);
    });
    btnLayout->addWidget(deleteBtn);

    mainLayout->addLayout(btnLayout);

    CardHoverReveal::attach(card);

    return card;
}

/* 瀑布流卡片（复用 MasonryContentCard 组件，补启用状态/大小芯片） */
QWidget *ContentListPage::createMasonryCard(const ModInfo &info)
{
    // 副本仅用于卡片构建：注入稳定 id/来源，使各卡片渐变色随路径散列变化
    ModInfo cardInfo = info;
    if (cardInfo.source.isEmpty())
        cardInfo.source = m_config.folderName;
    if (cardInfo.id.isEmpty())
        cardInfo.id = cardInfo.filePath;

    QList<MasonryContentCard::ActionSpec> actions;
    ModInfo capturedInfo = info;

    actions.append({ QStringLiteral(":/Images/Icons/install.svg"),
                     info.enabled ? tr("禁用") : tr("启用"), QColor(),
                     [this, capturedInfo]() { onToggleMod(capturedInfo); } });

    {
        ContentType type = m_contentType;
        actions.append({ QStringLiteral(":/Images/Icons/nav_ai.svg"), tr("问问AI"), QColor(),
                         [this, capturedInfo, type]() {
                             QString category;
                             switch (type) {
                             case ContentType::Mod: category = tr("本地模组"); break;
                             case ContentType::ResourcePack: category = tr("本地资源包"); break;
                             case ContentType::ShaderPack: category = tr("本地光影包"); break;
                             case ContentType::World: category = tr("本地存档"); break;
                             case ContentType::DataPack: category = tr("本地数据包"); break;
                             default: category = tr("本地文件"); break;
                             }
                             QString displayName = capturedInfo.chineseName.isEmpty()
                                 ? (capturedInfo.englishName.isEmpty() ? capturedInfo.name : capturedInfo.englishName)
                                 : capturedInfo.chineseName;
                             if (displayName.isEmpty())
                                 displayName = capturedInfo.fileName;
                             ResourceReference ref;
                             ref.category = category;
                             ref.name = displayName;
                             ref.path = capturedInfo.filePath;
                             ref.size = capturedInfo.fileSize;
                             emit askAiRequested(ref);
                         } });
    }

    actions.append({ QStringLiteral(":/Images/Icons/folder.svg"), tr("打开文件位置"), QColor(),
                     [capturedInfo]() {
                         QFileInfo fi(capturedInfo.filePath);
                         QDesktopServices::openUrl(QUrl::fromLocalFile(fi.absolutePath()));
                     } });

    actions.append({ QStringLiteral(":/Images/Icons/delete.svg"), tr("删除"), QColor("#F44336"),
                     [this, capturedInfo]() { onDeleteMod(capturedInfo); } });

    QWidget *card = MasonryContentCard::build(cardInfo, m_cardContainer, actions);

    // 兼容既有逻辑的属性与事件（右键菜单 / 点击打开详情）
    card->setProperty("modFilePath", info.filePath);
    card->setProperty("modFileName", info.fileName);
    card->setProperty("modEnabled", info.enabled);
    card->setContextMenuPolicy(Qt::CustomContextMenu);
    card->installEventFilter(this);
    connect(card, &QWidget::customContextMenuRequested, this, &ContentListPage::onContentContextMenu);

    // chips：启用状态 / 文件大小 / 分类（追加到 chips 行末尾的 stretch 之前）
    if (QWidget *chipsWidget = card->findChild<QWidget *>("contentCardChips"))
    {
        if (QHBoxLayout *chipsLayout = qobject_cast<QHBoxLayout *>(chipsWidget->layout()))
        {
            if (!info.enabled)
            {
                QLabel *disabledChip = new QLabel(tr("已禁用"));
                disabledChip->setObjectName("contentChip");
                chipsLayout->insertWidget(chipsLayout->count() - 1, disabledChip);
            }
            if (info.fileSize > 0)
            {
                double mb = info.fileSize / 1024.0 / 1024.0;
                auto *sizeChip = CardMetaLabel::makeMasonryChip(
                    CardMetaIcons::size(),
                    mb >= 1.0 ? QString("%1 MB").arg(mb, 0, 'f', 1)
                              : QString("%1 KB").arg(info.fileSize / 1024.0, 0, 'f', 0),
                    chipsWidget);
                chipsLayout->insertWidget(chipsLayout->count() - 1, sizeChip);
            }

        }
    }

    return card;
}

void ContentListPage::addCard(const ModInfo &info)
{
    if (m_viewMode == ContentViewSwitch::List)
        m_cardWidgets.append(createListCard(info));
    else
        m_cardWidgets.append(createMasonryCard(info));
}

/* 视图切换：按内容类型持久化偏好并重建卡片 */
void ContentListPage::onViewModeChanged(ContentViewSwitch::ViewMode mode)
{
    m_viewMode = static_cast<int>(mode);
    ContentViewSwitch::savePersisted(viewPrefKey(), mode);
    // 分组标题只用于列表视图；瀑布流保持原有卡片排布
    if (m_groupCombo)
        m_groupCombo->setVisible(mode == ContentViewSwitch::List);
    rebuildCards();
}

void ContentListPage::rebuildCards()
{
    const QList<ModInfo> infos = m_modList.mods;
    clearCards();

    if (m_cardGridLayout) { delete m_cardGridLayout; m_cardGridLayout = nullptr; }
    if (m_cardFlowLayout) { delete m_cardFlowLayout; m_cardFlowLayout = nullptr; }
    if (m_viewMode == ContentViewSwitch::List)
    {
        m_cardGridLayout = new QGridLayout(m_cardContainer);
        m_cardGridLayout->setContentsMargins(14, 0, 14, 0);
        m_cardGridLayout->setSpacing(8);
    }
    else
    {
        m_cardFlowLayout = new MasonryLayout(m_cardContainer, 0, 10, 10);
        m_cardFlowLayout->setContentsMargins(14, 0, 14, 0);
    }

    for (const ModInfo &info : infos)
        addCard(info);
    placeCards();
    applyFilter();
}

void ContentListPage::onToggleMod(const ModInfo &info)
{
    QString oldPath = info.filePath;
    QString newPath;
    if (info.enabled)
    {
        // Disable: rename to add .disabled extension
        newPath = oldPath + ".disabled";
    }
    else
    {
        // Enable: rename to remove .disabled extension
        if (oldPath.endsWith(".disabled"))
        {
            newPath = oldPath.left(oldPath.length() - 9);
        }
        else
        {
            return;
        }
    }

    if (QFile::rename(oldPath, newPath))
    {
        refreshContentList();
    }
}

void ContentListPage::onDeleteMod(const ModInfo &info)
{
    QString displayName = info.name.isEmpty() ? info.fileName : info.name;
    QString contentTypeName = m_config.displayName;
    AppMessageBox::StandardButton reply = AppMessageBox::question(
        this,
        tr("删除%1").arg(contentTypeName),
        tr("确定要删除%1 \"%2\" 吗？此操作不可撤销。").arg(contentTypeName).arg(displayName),
        AppMessageBox::Yes | AppMessageBox::No,
        AppMessageBox::No);

    if (reply == AppMessageBox::Yes)
    {
        if (m_contentType == ContentType::World)
        {
            // Remove world directory recursively
            QDir worldDir(info.filePath);
            worldDir.removeRecursively();
            // Also remove the .disabled version if it exists
            QString disabledPath = info.filePath + ".disabled";
            QDir disabledDir(disabledPath);
            if (disabledDir.exists())
            {
                disabledDir.removeRecursively();
            }
        }
        else
        {
            QFile::remove(info.filePath);
            // Also remove the .disabled version if it exists
            QString disabledPath = info.filePath + ".disabled";
            if (QFile::exists(disabledPath))
            {
                QFile::remove(disabledPath);
            }
        }
        refreshContentList();
    }
}

void ContentListPage::onContentContextMenu(const QPoint &pos)
{
    QWidget *card = qobject_cast<QWidget *>(sender());
    if (!card)
    {
        return;
    }

    QString filePath = card->property("modFilePath").toString();
    QString fileName = card->property("modFileName").toString();
    bool enabled = card->property("modEnabled").toBool();

    if (filePath.isEmpty())
    {
        return;
    }

    QString contentTypeName = m_config.displayName;

    QMenu menu(this);

    QAction *toggleAction = menu.addAction(enabled ? tr("禁用%1").arg(contentTypeName) : tr("启用%1").arg(contentTypeName));
    menu.addSeparator();
    QAction *openFolderAction = menu.addAction(tr("打开文件位置"));
    QAction *copyPathAction = menu.addAction(tr("复制文件路径"));
    menu.addSeparator();
    QAction *deleteAction = menu.addAction(tr("删除%1").arg(contentTypeName));

    QAction *chosen = menu.exec(card->mapToGlobal(pos));

    if (chosen == toggleAction)
    {
        ModInfo info;
        info.filePath = filePath;
        info.enabled = enabled;
        onToggleMod(info);
    }
    else if (chosen == openFolderAction)
    {
        QFileInfo fi(filePath);
        QDesktopServices::openUrl(QUrl::fromLocalFile(fi.absolutePath()));
    }
    else if (chosen == copyPathAction)
    {
        QApplication::clipboard()->setText(filePath);
    }
    else if (chosen == deleteAction)
    {
        QString displayName = fileName.isEmpty() ? QFileInfo(filePath).fileName() : fileName;
        AppMessageBox::StandardButton reply = AppMessageBox::question(
            this,
            tr("删除%1").arg(contentTypeName),
            tr("确定要删除%1 \"%2\" 吗？此操作不可撤销。").arg(contentTypeName).arg(displayName),
            AppMessageBox::Yes | AppMessageBox::No,
            AppMessageBox::No);

        if (reply == AppMessageBox::Yes)
        {
            if (m_contentType == ContentType::World)
            {
                QDir worldDir(filePath);
                worldDir.removeRecursively();
                QString disabledPath = filePath + ".disabled";
                QDir disabledDir(disabledPath);
                if (disabledDir.exists())
                {
                    disabledDir.removeRecursively();
                }
            }
            else
            {
                QFile::remove(filePath);
                QString disabledPath = filePath + ".disabled";
                if (QFile::exists(disabledPath))
                {
                    QFile::remove(disabledPath);
                }
            }
            refreshContentList();
        }
    }
}

void ContentListPage::clearCards()
{
    clearGroupHeaders();
    for (QWidget *w : m_cardWidgets)
    {
        if (m_cardGridLayout)
            m_cardGridLayout->removeWidget(w);
        if (m_cardFlowLayout)
            m_cardFlowLayout->removeWidget(w);
        w->hide();
        w->deleteLater();
    }
    m_cardWidgets.clear();
}

void ContentListPage::placeCards()
{
    if (m_viewMode == ContentViewSwitch::List && m_cardGridLayout)
    {
        // Remove all layout items first
        while (QLayoutItem *item = m_cardGridLayout->takeAt(0))
        {
            delete item;
        }

        int row = 0;
        for (QWidget *card : m_cardWidgets)
        {
            m_cardGridLayout->addWidget(card, row, 0);
            row++;
        }

        if (m_cardWidgets.isEmpty())
        {
            QSpacerItem *spacer = new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding);
            m_cardGridLayout->addItem(spacer, 0, 0);
        }
        return;
    }

    if (m_cardFlowLayout)
    {
        while (QLayoutItem *item = m_cardFlowLayout->takeAt(0))
        {
            delete item;
        }
        for (QWidget *card : m_cardWidgets)
        {
            m_cardFlowLayout->addWidget(card);
        }
        if (m_cardWidgets.isEmpty())
        {
            QSpacerItem *spacer = new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding);
            m_cardFlowLayout->addItem(spacer);
        }
    }
}

void ContentListPage::showLoading(bool show)
{
    if (show) {
        QString displayName = m_config.displayName;
        m_loadingOverlay->showOverlay(tr("正在扫描%1...").arg(displayName));
    } else {
        m_loadingOverlay->hideOverlay();
    }
}

void ContentListPage::showEmptyHint(bool show)
{
    m_emptyLabel->setVisible(show);
    // 提示可见时列表为空，隐藏滚动区让提示占据列表区域
    if (m_scrollArea)
    {
        m_scrollArea->setVisible(!show);
    }
}

void ContentListPage::applyFilter()
{
    int visibleCount = 0;
    const QDateTime now = QDateTime::currentDateTime();
    // 时间筛选截止点（0 = 不启用）
    QDateTime timeCutoff;
    if (m_timeFilter == 1)
        timeCutoff = now.addDays(-7);
    else if (m_timeFilter == 2)
        timeCutoff = now.addDays(-30);
    else if (m_timeFilter == 3)
        timeCutoff = now.addDays(-365);

    const qint64 k10MB = 10LL * 1024 * 1024;
    const qint64 k100MB = 100LL * 1024 * 1024;
    QVector<bool> visibleFlags;

    for (int i = 0; i < m_cardWidgets.size() && i < m_modList.mods.size(); ++i)
    {
        const ModInfo &info = m_modList.mods.at(i);
        bool visible = false;

        switch (m_currentFilter)
        {
        case FilterAll:
            visible = true;
            break;
        case FilterEnabled:
            visible = info.enabled;
            break;
        case FilterDisabled:
            visible = !info.enabled;
            break;
        }

        // 搜索（名称/文件名模糊匹配）
        if (visible && !m_searchText.isEmpty()
            && !info.name.contains(m_searchText, Qt::CaseInsensitive)
            && !info.fileName.contains(m_searchText, Qt::CaseInsensitive))
        {
            visible = false;
        }

        // 时间筛选（按修改时间）
        if (visible && timeCutoff.isValid() && info.dateModified < timeCutoff)
            visible = false;

        // 大小筛选（世界为递归统计的目录大小）
        if (visible && m_sizeFilter > 0)
        {
            if (m_sizeFilter == 1 && info.fileSize >= k10MB)
                visible = false;
            else if (m_sizeFilter == 2
                     && (info.fileSize < k10MB || info.fileSize > k100MB))
                visible = false;
            else if (m_sizeFilter == 3 && info.fileSize <= k100MB)
                visible = false;
        }

        visibleFlags.append(visible);

        if (visible)
        {
            visibleCount++;
        }
    }

    QString displayName = m_config.displayName;

    // 任一筛选（搜索/状态/时间/大小）激活时显示筛选后的数量
    const bool anyFilterActive = !m_searchText.isEmpty()
        || m_currentFilter != FilterAll
        || m_timeFilter != 0
        || m_sizeFilter != 0;
    if (anyFilterActive)
    {
        m_statsLabel->setText(tr("显示 %1 个%2 (共 %3 个)")
            .arg(visibleCount)
            .arg(displayName)
            .arg(m_modList.totalCount));
    }
    else
    {
        m_statsLabel->setText(tr("共 %1 个%2 (%3 启用, %4 禁用)")
            .arg(m_modList.totalCount)
            .arg(displayName)
            .arg(m_modList.enabledCount)
            .arg(m_modList.disabledCount));
    }

    // 空态：总数为 0 → 空列表提示；筛选后无可见项 → 筛选提示
    if (m_modList.totalCount == 0)
    {
        m_emptyLabel->setText(m_config.emptyHint);
        showEmptyHint(true);
    }
    else if (visibleCount == 0)
    {
        m_emptyLabel->setText(tr("没有符合筛选条件的%1").arg(displayName));
        showEmptyHint(true);
    }
    else
    {
        showEmptyHint(false);
    }

    layoutGroupedCards(visibleFlags);
}

bool ContentListPage::eventFilter(QObject *obj, QEvent *event)
{
    if (event->type() == QEvent::MouseButtonRelease)
    {
        QMouseEvent *mouseEvent = static_cast<QMouseEvent *>(event);
        if (mouseEvent->button() == Qt::LeftButton)
        {
            for (int i = 0; i < m_cardWidgets.size(); ++i)
            {
                if (m_cardWidgets[i] == obj && i < m_modList.mods.size())
                {
                    emit contentClicked(m_modList.mods.at(i));
                    break;
                }
            }
        }
    }
    return QWidget::eventFilter(obj, event);
}

void ContentListPage::onGroupModeChanged(int index)
{
    if (!m_groupCombo || index < 0)
        return;
    const int mode = m_groupCombo->itemData(index).toInt();
    if (mode != GroupNone && mode != GroupEnabled)
        return;
    m_groupMode = mode;
    SettingsManager::instance()->setProperty(kGroupModeKey, mode);
    applyFilter();
}

void ContentListPage::clearGroupHeaders()
{
    for (QWidget *header : m_groupHeaderWidgets)
    {
        if (m_cardGridLayout)
            m_cardGridLayout->removeWidget(header);
        header->hide();
        header->deleteLater();
    }
    m_groupHeaderWidgets.clear();
}

QWidget *ContentListPage::createGroupHeader(const QString &groupKey,
                                            const QString &title, int count)
{
    const bool collapsed = m_collapsedGroups.contains(groupKey);

    QWidget *host = new QWidget();
    host->setObjectName("contentGroupHeader");
    host->setFixedHeight(38);
    host->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    QVBoxLayout *hostLayout = new QVBoxLayout(host);
    hostLayout->setContentsMargins(0, 0, 0, 0);
    hostLayout->setSpacing(0);

    QPushButton *btn = new QPushButton(host);
    btn->setObjectName("instanceGroupHeaderBtn");
    btn->setFixedHeight(36);
    btn->setFocusPolicy(Qt::NoFocus);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setToolTip(collapsed ? tr("展开分组") : tr("收起分组"));

    QHBoxLayout *row = new QHBoxLayout(btn);
    row->setContentsMargins(4, 0, 10, 0);
    row->setSpacing(8);

    GroupChevron *arrow = new GroupChevron(!collapsed, btn);
    row->addWidget(arrow);

    QLabel *titleLabel = new QLabel(title, btn);
    titleLabel->setObjectName("instanceGroupHeaderTitle");
    row->addWidget(titleLabel);

    QLabel *countLabel = new QLabel(QString::number(count), btn);
    countLabel->setObjectName("instanceGroupHeaderCount");
    countLabel->setAlignment(Qt::AlignCenter);
    countLabel->setFixedHeight(20);
    countLabel->setMinimumWidth(22);
    row->addWidget(countLabel);
    row->addStretch();

    for (QLabel *label : {titleLabel, countLabel})
        label->setAttribute(Qt::WA_TransparentForMouseEvents, true);

    connect(btn, &QPushButton::clicked, this, [this, groupKey]() {
        // 重建列表会删掉当前标题按钮，延后到点击事件结束后再处理
        QTimer::singleShot(0, this, [this, groupKey]() {
            const int scrollPos = m_scrollArea
                ? m_scrollArea->verticalScrollBar()->value() : 0;
            if (m_collapsedGroups.contains(groupKey))
                m_collapsedGroups.remove(groupKey);
            else
                m_collapsedGroups.insert(groupKey);
            applyFilter();
            if (m_scrollArea)
                m_scrollArea->verticalScrollBar()->setValue(scrollPos);
        });
    });

    hostLayout->addWidget(btn);
    QFrame *line = new QFrame(host);
    line->setObjectName("instanceGroupHeaderLine");
    line->setFixedHeight(1);
    hostLayout->addWidget(line);
    return host;
}

void ContentListPage::layoutGroupedCards(const QVector<bool> &visible)
{
    if (m_viewMode != ContentViewSwitch::List || !m_cardGridLayout)
    {
        clearGroupHeaders();
        for (int i = 0; i < m_cardWidgets.size(); ++i)
            m_cardWidgets[i]->setVisible(i < visible.size() && visible[i]);
        return;
    }

    clearGroupHeaders();
    while (QLayoutItem *item = m_cardGridLayout->takeAt(0))
        delete item;

    for (QWidget *card : m_cardWidgets)
        card->setVisible(false);

    int row = 0;
    auto addCard = [&](int index) {
        QWidget *card = m_cardWidgets.at(index);
        card->setVisible(true);
        m_cardGridLayout->addWidget(card, row++, 0);
    };

    if (m_groupMode == GroupEnabled)
    {
        auto addGroup = [&](bool enabled, const QString &groupKey, const QString &title) {
            QList<int> positions;
            const int count = qMin(m_cardWidgets.size(), m_modList.mods.size());
            for (int i = 0; i < count; ++i)
            {
                if (i < visible.size() && visible.at(i)
                    && m_modList.mods.at(i).enabled == enabled)
                {
                    positions.append(i);
                }
            }
            if (positions.isEmpty())
                return;
            QWidget *header = createGroupHeader(groupKey, title, positions.size());
            m_cardGridLayout->addWidget(header, row++, 0);
            m_groupHeaderWidgets.append(header);
            if (m_collapsedGroups.contains(groupKey))
                return;
            for (int index : positions)
                addCard(index);
        };

        addGroup(true, QStringLiteral("enabled"), tr("已启用"));
        addGroup(false, QStringLiteral("disabled"), tr("已禁用"));
    }
    else
    {
        for (int i = 0; i < m_cardWidgets.size() && i < visible.size(); ++i)
        {
            if (visible.at(i))
                addCard(i);
        }
    }

    // 底部的弹簧吸收多余高度；否则少量卡片时每一行都会被撑高，上下间距会变得很大
    m_cardGridLayout->addItem(
        new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding), row, 0);
}
