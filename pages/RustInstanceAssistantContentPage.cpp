/**
 * @file   RustInstanceAssistantContentPage.cpp
 * @brief  Rust 版实例助手 - 内容页实现
 * @author BlockBox Team
 * @date   2026-12-26
 */
#include "RustInstanceAssistantContentPage.h"

#include <QAction>
#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

#include <algorithm>

#include "components/AppMessageBox.h"
#include "components/NotificationManager.h"
#include "utils/ThemeManager.h"
#include "utils/horizon/HorizonHealth.h"
#include "utils/horizon/HorizonPaths.h"
#include "utils/horizon/HorizonSession.h"

namespace {

/** 自动省略中间部分的名字标签（长模组名在 450px 里也能看全，悬停有完整提示） */
class ElidedLabel : public QLabel
{
public:
    explicit ElidedLabel(const QString &text, QWidget *parent = nullptr)
        : QLabel(parent)
        , m_fullText(text)
    {
        setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        setMinimumWidth(0);
        setToolTip(text);
        updateElided();
    }

    void setFullText(const QString &text)
    {
        m_fullText = text;
        setToolTip(text);
        updateElided();
    }

protected:
    void resizeEvent(QResizeEvent *event) override
    {
        QLabel::resizeEvent(event);
        updateElided();
    }

private:
    void updateElided()
    {
        QLabel::setText(fontMetrics().elidedText(m_fullText, Qt::ElideMiddle, qMax(24, width())));
    }

    QString m_fullText;
};

QString formatSize(qint64 bytes)
{
    if (bytes < 0)
        return QObject::tr("文件夹");
    if (bytes < 1024)
        return QStringLiteral("%1 B").arg(bytes);
    static const char *units[] = {"KB", "MB", "GB", "TB"};
    double value = static_cast<double>(bytes);
    int unit = -1;
    do {
        value /= 1024.0;
        ++unit;
    } while (value >= 1024.0 && unit < 3);
    return QStringLiteral("%1 %2").arg(QString::number(value, 'f', value >= 100.0 ? 0 : 1),
                                       units[unit]);
}

bool isImageFile(const QFileInfo &info)
{
    const QString suffix = info.suffix().toLower();
    return suffix == QStringLiteral("png") || suffix == QStringLiteral("jpg")
           || suffix == QStringLiteral("jpeg") || suffix == QStringLiteral("webp")
           || suffix == QStringLiteral("bmp");
}

} // namespace

RustInstanceAssistantContentPage::RustInstanceAssistantContentPage(QWidget *parent)
    : QWidget(parent)
{
    initUI();
    applyThemeStyles();

    connect(ThemeManager::instance(), &ThemeManager::themeColorChanged,
            this, &RustInstanceAssistantContentPage::applyThemeStyles);
    connect(ThemeManager::instance(), &ThemeManager::themeChanged,
            this, &RustInstanceAssistantContentPage::applyThemeStyles);
    connect(&m_backupWatcher, &QFutureWatcher<QString>::finished, this,
            &RustInstanceAssistantContentPage::onBackupFinished);
}

void RustInstanceAssistantContentPage::initUI()
{
    QVBoxLayout *outer = new QVBoxLayout(this);
    outer->setContentsMargins(8, 8, 8, 8);
    outer->setSpacing(6);

    // ── 分类标签 ──
    QWidget *tabs = new QWidget(this);
    tabs->setObjectName(QStringLiteral("rustAssistantContentTabs"));
    QHBoxLayout *tabsLayout = new QHBoxLayout(tabs);
    tabsLayout->setContentsMargins(0, 0, 0, 0);
    tabsLayout->setSpacing(2);
    const QStringList tabNames = {tr("存档"), tr("模组"), tr("资源包"),
                                  tr("光影包"), tr("数据包"), tr("截图")};
    for (int i = 0; i < tabNames.size(); ++i) {
        QPushButton *btn = new QPushButton(tabNames.at(i), tabs);
        btn->setObjectName(QStringLiteral("rustAssistantContentTab"));
        btn->setCheckable(true);
        btn->setChecked(i == static_cast<int>(m_kind));
        btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        btn->setFixedHeight(30);
        btn->setCursor(Qt::PointingHandCursor);
        connect(btn, &QPushButton::clicked, this, [this, i]() {
            setKind(static_cast<Kind>(i));
        });
        tabsLayout->addWidget(btn);
        m_tabButtons.append(btn);
    }
    outer->addWidget(tabs);

    // ── 搜索与排序 ──
    QHBoxLayout *searchRow = new QHBoxLayout();
    searchRow->setContentsMargins(0, 0, 0, 0);
    searchRow->setSpacing(6);

    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setObjectName(QStringLiteral("modSearchEdit"));
    m_searchEdit->setPlaceholderText(searchPlaceholder());
    m_searchEdit->setClearButtonEnabled(true);
    m_searchEdit->setFixedHeight(34);
    m_searchEdit->setMinimumWidth(60);
    searchRow->addWidget(m_searchEdit, 1);

    m_sortCombo = new QComboBox(this);
    m_sortCombo->setObjectName(QStringLiteral("searchSortCombo"));
    m_sortCombo->setFixedHeight(32);
    m_sortCombo->addItem(tr("名称"), 0);
    m_sortCombo->addItem(tr("最近修改"), 1);
    m_sortCombo->addItem(tr("大小从大到小"), 2);
    m_sortCombo->setMinimumWidth(98);
    searchRow->addWidget(m_sortCombo);

    QPushButton *refreshBtn = new QPushButton(tr("刷新"), this);
    refreshBtn->setObjectName(QStringLiteral("categoryManageBtn"));
    refreshBtn->setCursor(Qt::PointingHandCursor);
    refreshBtn->setFixedHeight(32);
    connect(refreshBtn, &QPushButton::clicked, this,
            &RustInstanceAssistantContentPage::refresh);
    searchRow->addWidget(refreshBtn);
    outer->addLayout(searchRow);

    // ── 数量提示 ──
    m_statsLabel = new QLabel(this);
    m_statsLabel->setObjectName(QStringLiteral("rustAssistantContentStats"));
    outer->addWidget(m_statsLabel);

    // ── 卡片列表 ──
    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setObjectName(QStringLiteral("rustAssistantContentScroll"));
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scrollArea->setStyleSheet(QStringLiteral(
        "QScrollArea { background: transparent; border: none; }"
        "QScrollArea > QWidget > QWidget { background: transparent; }"));
    m_cardContainer = new QWidget(m_scrollArea);
    m_cardContainer->setObjectName(QStringLiteral("rustAssistantCardContainer"));
    m_cardLayout = new QVBoxLayout(m_cardContainer);
    m_cardLayout->setContentsMargins(0, 0, 0, 0);
    m_cardLayout->setSpacing(6);
    m_cardLayout->addStretch(1);
    m_scrollArea->setWidget(m_cardContainer);
    outer->addWidget(m_scrollArea, 1);

    m_emptyLabel = new QLabel(this);
    m_emptyLabel->setObjectName(QStringLiteral("rustAssistantEmptyLabel"));
    m_emptyLabel->setAlignment(Qt::AlignCenter);
    m_emptyLabel->setWordWrap(true);
    m_emptyLabel->hide();
    outer->addWidget(m_emptyLabel, 1);

    // ── 底部操作 ──
    QHBoxLayout *bottomRow = new QHBoxLayout();
    bottomRow->setContentsMargins(0, 0, 0, 0);
    bottomRow->setSpacing(6);

    auto makeBottomBtn = [this](const QString &text) {
        QPushButton *btn = new QPushButton(text, this);
        btn->setObjectName(QStringLiteral("bottomActionBtn"));
        btn->setFixedHeight(34);
        btn->setCursor(Qt::PointingHandCursor);
        return btn;
    };

    m_backupAllBtn = makeBottomBtn(tr("备份全部存档"));
    connect(m_backupAllBtn, &QPushButton::clicked, this, [this]() {
        if (m_instanceId.isEmpty())
            return;
        backupWorlds(HorizonMaintenance::worldNames(m_instanceId));
    });
    bottomRow->addWidget(m_backupAllBtn);

    m_importBtn = makeBottomBtn(tr("导入文件"));
    connect(m_importBtn, &QPushButton::clicked, this,
            &RustInstanceAssistantContentPage::importFiles);
    bottomRow->addWidget(m_importBtn);

    m_installBtn = makeBottomBtn(tr("安装更多"));
    connect(m_installBtn, &QPushButton::clicked, this, [this]() {
        if (browseCategory() >= 0)
            emit browseRequested(browseCategory());
    });
    bottomRow->addWidget(m_installBtn);

    m_openDirBtn = makeBottomBtn(tr("打开目录"));
    connect(m_openDirBtn, &QPushButton::clicked, this, [this]() {
        const QString dir = targetDir();
        if (dir.isEmpty())
            return;
        QDir().mkpath(dir);
        QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
    });
    bottomRow->addWidget(m_openDirBtn);
    bottomRow->addStretch(1);
    outer->addLayout(bottomRow);

    // ── 信号 ──
    connect(m_searchEdit, &QLineEdit::textChanged, this, [this](const QString &text) {
        m_search = text.trimmed();
        applyFilterAndSort();
        rebuildCards();
    });
    connect(m_sortCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int index) {
                m_sortMode = m_sortCombo->itemData(index).toInt();
                applyFilterAndSort();
                rebuildCards();
            });

    updateBottomBar();
}

void RustInstanceAssistantContentPage::applyThemeStyles()
{
    const QString style = ThemeManager::instance()->resolveTokens(QStringLiteral(
        "QWidget#rustAssistantContentTabs { background: transparent; }"
        "QWidget#rustAssistantCardContainer { background: transparent; }"
        "QPushButton#rustAssistantContentTab {"
        "  background: transparent;"
        "  border: none;"
        "  border-bottom: 2px solid transparent;"
        "  border-radius: 0;"
        "  color: @TEXT_SECONDARY@;"
        "  font-size: 12px;"
        "  padding: 4px 2px;"
        "}"
        "QPushButton#rustAssistantContentTab:hover {"
        "  color: @TEXT_PRIMARY@;"
        "}"
        "QPushButton#rustAssistantContentTab:checked {"
        "  color: @PRIMARY@;"
        "  border-bottom: 2px solid @PRIMARY@;"
        "  font-weight: 600;"
        "}"
        "QWidget#rustAssistantItemCard {"
        "  background: @BG_CARD@;"
        "  border: 1px solid @BORDER@;"
        "  border-radius: 8px;"
        "}"
        "QLabel#rustAssistantItemName {"
        "  color: @TEXT_PRIMARY@;"
        "  font-size: 12px;"
        "  font-weight: 600;"
        "}"
        "QLabel#rustAssistantItemMeta {"
        "  color: @TEXT_SECONDARY@;"
        "  font-size: 11px;"
        "}"
        "QLabel#rustAssistantContentStats {"
        "  color: @TEXT_SECONDARY@;"
        "  font-size: 11px;"
        "}"
        "QLabel#rustAssistantEmptyLabel {"
        "  color: @TEXT_SECONDARY@;"
        "  font-size: 12px;"
        "  padding: 24px 12px;"
        "}"));
    setStyleSheet(style);
}

QString RustInstanceAssistantContentPage::title() const
{
    switch (m_kind) {
    case Saves:        return tr("存档");
    case Mods:         return tr("模组");
    case ResourcePacks: return tr("资源包");
    case ShaderPacks:  return tr("光影包");
    case DataPacks:    return tr("数据包");
    case Screenshots:  return tr("截图");
    }
    return tr("内容");
}

QString RustInstanceAssistantContentPage::targetDir() const
{
    if (m_instanceId.isEmpty())
        return QString();
    switch (m_kind) {
    case Saves:        return HorizonPaths::savesDir(m_instanceId);
    case Mods:         return HorizonPaths::modsDir(m_instanceId);
    case ResourcePacks: return HorizonPaths::resourcePacksDir(m_instanceId);
    case ShaderPacks:  return HorizonPaths::shaderPacksDir(m_instanceId);
    case DataPacks:    return HorizonPaths::datapacksDir(m_instanceId);
    case Screenshots:  return HorizonPaths::screenshotsDir(m_instanceId);
    }
    return QString();
}

QString RustInstanceAssistantContentPage::searchPlaceholder() const
{
    return tr("搜索%1名称…").arg(title());
}

bool RustInstanceAssistantContentPage::isDisableable() const
{
    return m_kind == Mods || m_kind == ResourcePacks || m_kind == ShaderPacks
           || m_kind == DataPacks;
}

int RustInstanceAssistantContentPage::browseCategory() const
{
    // 与 RustResourcesPage::Category 的整数值保持一致
    switch (m_kind) {
    case Mods:         return 1;
    case ResourcePacks: return 2;
    case ShaderPacks:  return 3;
    case DataPacks:    return 4;
    default:           return -1;
    }
}

QString RustInstanceAssistantContentPage::importFilter() const
{
    switch (m_kind) {
    case Mods:
        return tr("模组文件 (*.jar *.zip);;所有文件 (*)");
    case ResourcePacks:
        return tr("资源包 (*.zip *.mcpack);;所有文件 (*)");
    case ShaderPacks:
        return tr("光影包 (*.zip);;所有文件 (*)");
    case DataPacks:
        return tr("数据包 (*.zip);;所有文件 (*)");
    case Screenshots:
        return tr("图片文件 (*.png *.jpg *.jpeg *.webp *.bmp);;所有文件 (*)");
    default:
        return tr("所有文件 (*)");
    }
}

bool RustInstanceAssistantContentPage::acceptEntry(const QFileInfo &info) const
{
    if (info.isDir())
        return m_kind != Screenshots;
    if (m_kind == Mods)
        return true;
    if (m_kind == Screenshots)
        return isImageFile(info);
    // 资源包 / 光影包 / 数据包：允许停用态（.zip.disabled），先去掉后缀再看扩展名
    QString probeName = info.fileName();
    if (isDisableable() && probeName.endsWith(QStringLiteral(".disabled"), Qt::CaseInsensitive))
        probeName.chop(9);
    const QString suffix = QFileInfo(probeName).suffix().toLower();
    return suffix == QStringLiteral("zip") || suffix == QStringLiteral("mcpack");
}

QString RustInstanceAssistantContentPage::displayNameOf(const QString &fileName) const
{
    QString name = fileName;
    if (isDisableable() && name.endsWith(QStringLiteral(".disabled"), Qt::CaseInsensitive))
        name.chop(9);
    return name;
}

QString RustInstanceAssistantContentPage::entryPath(const Entry &entry) const
{
    const QString dir = targetDir();
    return dir.isEmpty() ? QString() : dir + QLatin1Char('/') + entry.name;
}

QString RustInstanceAssistantContentPage::entryMetaText(const Entry &entry) const
{
    if (m_kind == Saves) {
        const int backups = m_instanceId.isEmpty()
                                ? 0
                                : HorizonMaintenance::worldBackups(m_instanceId, entry.displayName).size();
        QString text = tr("存档 · 备份 %1 份").arg(backups);
        if (entry.modified.isValid())
            text += QStringLiteral(" · ") + entry.modified.toString(QStringLiteral("yyyy-MM-dd HH:mm"));
        return text;
    }
    QStringList parts;
    parts << (entry.isDir ? tr("文件夹") : formatSize(entry.size));
    if (entry.modified.isValid())
        parts << entry.modified.toString(QStringLiteral("yyyy-MM-dd HH:mm"));
    if (isDisableable() && !entry.isDir && !entry.enabled)
        parts << tr("已停用");
    return parts.join(QStringLiteral(" · "));
}

void RustInstanceAssistantContentPage::setInstanceId(const QString &instanceId)
{
    if (m_instanceId == instanceId)
        return;
    m_instanceId = instanceId;
    refresh();
}

void RustInstanceAssistantContentPage::setKind(Kind kind)
{
    const bool changed = (m_kind != kind);
    m_kind = kind;
    for (int i = 0; i < m_tabButtons.size(); ++i)
        m_tabButtons.at(i)->setChecked(i == static_cast<int>(m_kind));

    if (changed) {
        if (m_searchEdit) {
            const QSignalBlocker blocker(m_searchEdit);
            m_searchEdit->clear();
            m_searchEdit->setPlaceholderText(searchPlaceholder());
        }
        m_search.clear();
    }
    refresh();
}

void RustInstanceAssistantContentPage::scanEntries()
{
    m_entries.clear();
    const QString dirPath = targetDir();
    if (dirPath.isEmpty())
        return;

    const QDir dir(dirPath);
    if (!dir.exists())
        return;
    const QFileInfoList infos = dir.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot,
                                                  QDir::NoSort);
    for (const QFileInfo &info : infos) {
        if (!acceptEntry(info))
            continue;
        Entry entry;
        entry.name = info.fileName();
        entry.displayName = displayNameOf(entry.name);
        entry.isDir = info.isDir();
        entry.enabled = !(isDisableable()
                          && entry.name.endsWith(QStringLiteral(".disabled"), Qt::CaseInsensitive));
        entry.size = entry.isDir ? -1 : info.size();
        entry.modified = info.lastModified();
        m_entries.append(entry);
    }
}

void RustInstanceAssistantContentPage::applyFilterAndSort()
{
    m_visibleEntries.clear();
    for (const Entry &entry : m_entries) {
        if (m_search.isEmpty()
            || entry.displayName.contains(m_search, Qt::CaseInsensitive)) {
            m_visibleEntries.append(entry);
        }
    }
    std::sort(m_visibleEntries.begin(), m_visibleEntries.end(),
              [this](const Entry &a, const Entry &b) {
                  if (m_sortMode == 1 && a.modified != b.modified)
                      return a.modified > b.modified;
                  if (m_sortMode == 2 && a.size != b.size)
                      return a.size > b.size;
                  return a.displayName.localeAwareCompare(b.displayName) < 0;
              });
}

void RustInstanceAssistantContentPage::refresh()
{
    scanEntries();
    applyFilterAndSort();
    updateBottomBar();
    rebuildCards();
}

void RustInstanceAssistantContentPage::updateStatsLabel()
{
    if (!m_statsLabel)
        return;
    const int total = m_entries.size();
    const int visible = m_visibleEntries.size();
    QString text = m_search.isEmpty() ? tr("共 %1 项").arg(total)
                                      : tr("找到 %1 项（共 %2 项）").arg(visible).arg(total);
    if (m_busy)
        text += tr(" · 正在备份…");
    m_statsLabel->setText(text);
}

void RustInstanceAssistantContentPage::updateBottomBar()
{
    const bool isSaves = (m_kind == Saves);
    if (m_backupAllBtn)
        m_backupAllBtn->setVisible(isSaves);
    if (m_importBtn)
        m_importBtn->setVisible(!isSaves);
    if (m_installBtn)
        m_installBtn->setVisible(!isSaves && browseCategory() >= 0);
    setBusy(m_busy);
}

void RustInstanceAssistantContentPage::setBusy(bool busy)
{
    if (m_importBtn)
        m_importBtn->setEnabled(!busy);
    if (m_installBtn)
        m_installBtn->setEnabled(!busy);
    if (m_backupAllBtn)
        m_backupAllBtn->setEnabled(!busy);
}

QWidget *RustInstanceAssistantContentPage::buildCard(const Entry &entry)
{
    QWidget *card = new QWidget(m_cardContainer);
    card->setObjectName(QStringLiteral("rustAssistantItemCard"));
    QHBoxLayout *row = new QHBoxLayout(card);
    row->setContentsMargins(10, 8, 10, 8);
    row->setSpacing(6);

    QVBoxLayout *infoLayout = new QVBoxLayout();
    infoLayout->setContentsMargins(0, 0, 0, 0);
    infoLayout->setSpacing(2);

    ElidedLabel *nameLabel = new ElidedLabel(entry.displayName, card);
    nameLabel->setObjectName(QStringLiteral("rustAssistantItemName"));
    infoLayout->addWidget(nameLabel);

    QLabel *metaLabel = new QLabel(entryMetaText(entry), card);
    metaLabel->setObjectName(QStringLiteral("rustAssistantItemMeta"));
    metaLabel->setWordWrap(true);
    infoLayout->addWidget(metaLabel);

    row->addLayout(infoLayout, 1);

    auto addCardBtn = [this, card, row](const QString &text) {
        QPushButton *btn = new QPushButton(text, card);
        btn->setObjectName(QStringLiteral("categoryManageBtn"));
        btn->setCursor(Qt::PointingHandCursor);
        btn->setFixedHeight(28);
        btn->setEnabled(!m_busy);
        row->addWidget(btn);
        return btn;
    };

    if (m_kind == Saves) {
        QPushButton *backupBtn = addCardBtn(tr("备份"));
        connect(backupBtn, &QPushButton::clicked, this, [this, entry]() {
            backupWorlds(QStringList{entry.displayName});
        });
    } else if (m_kind == Screenshots) {
        QPushButton *openBtn = addCardBtn(tr("打开"));
        connect(openBtn, &QPushButton::clicked, this, [this, entry]() {
            openEntry(entry);
        });
    } else if (isDisableable() && !entry.isDir) {
        QPushButton *toggleBtn = addCardBtn(entry.enabled ? tr("停用") : tr("启用"));
        connect(toggleBtn, &QPushButton::clicked, this, [this, entry]() {
            QTimer::singleShot(0, this, [this, entry]() { toggleEntry(entry); });
        });
    }

    QPushButton *moreBtn = addCardBtn(tr("更多"));
    connect(moreBtn, &QPushButton::clicked, this, [this, entry, moreBtn]() {
        showEntryMenu(entry, moreBtn);
    });
    return card;
}

void RustInstanceAssistantContentPage::rebuildCards()
{
    if (!m_cardLayout)
        return;
    while (QLayoutItem *item = m_cardLayout->takeAt(0)) {
        if (QWidget *widget = item->widget()) {
            widget->hide();
            widget->deleteLater();
        }
        delete item;
    }

    if (m_visibleEntries.isEmpty()) {
        if (m_scrollArea)
            m_scrollArea->hide();
        if (m_emptyLabel) {
            QString emptyText;
            if (m_instanceId.isEmpty())
                emptyText = tr("还没有选择实例。");
            else if (m_kind == Saves)
                emptyText = tr("这个实例还没有存档。进入游戏创建世界后，存档会出现在这里。");
            else
                emptyText = tr("还没有%1。点下面的「导入文件」或「安装更多」试试。").arg(title());
            m_emptyLabel->setText(emptyText);
            m_emptyLabel->show();
        }
    } else {
        if (m_emptyLabel)
            m_emptyLabel->hide();
        if (m_scrollArea)
            m_scrollArea->show();
        for (const Entry &entry : m_visibleEntries) {
            if (!m_cardContainer || !m_scrollArea)
                break;
            m_cardLayout->addWidget(buildCard(entry));
        }
        m_cardLayout->addStretch(1);
    }
    updateStatsLabel();
}

void RustInstanceAssistantContentPage::toggleEntry(const Entry &entry)
{
    if (m_instanceId.isEmpty() || m_busy || !isDisableable() || entry.isDir)
        return;
    const QString path = entryPath(entry);
    if (path.isEmpty())
        return;
    const QString newPath = entry.enabled ? path + QStringLiteral(".disabled")
                                          : path.left(path.size() - 9);
    if (!QFile::rename(path, newPath)) {
        NotificationManager::showError(
            this, tr("没能%1「%2」，文件可能正被游戏或其它程序占用。")
                      .arg(entry.enabled ? tr("停用") : tr("启用"), entry.displayName));
        return;
    }
    refresh();
    NotificationManager::showSuccess(this, entry.enabled ? tr("已停用「%1」。").arg(entry.displayName)
                                                         : tr("已启用「%1」。").arg(entry.displayName));
    emit changed();
}

void RustInstanceAssistantContentPage::renameEntry(const Entry &entry)
{
    if (m_instanceId.isEmpty() || m_busy || entry.name.isEmpty())
        return;
    HorizonSession *session = HorizonSession::instance();
    if (m_kind == Saves && session->isGameRunning()
        && session->runningInstanceId() == m_instanceId) {
        NotificationManager::showInfo(this, tr("游戏正在运行，先退出游戏再重命名存档。"));
        return;
    }

    bool ok = false;
    QString newDisplay = QInputDialog::getText(this, tr("重命名%1").arg(title()),
                                               tr("新名称"), QLineEdit::Normal,
                                               entry.displayName, &ok)
                             .trimmed();
    if (!ok)
        return;
    if (newDisplay.isEmpty() || newDisplay == entry.displayName)
        return;
    if (newDisplay.contains(QLatin1Char('/')) || newDisplay.contains(QLatin1Char('\\'))
        || newDisplay == QStringLiteral(".") || newDisplay == QStringLiteral("..")) {
        NotificationManager::showError(this, tr("名字里不能带 / 或 \\，也不能只写 . 或 .."));
        return;
    }
    if (m_kind == Screenshots && QFileInfo(newDisplay).suffix().isEmpty()
        && !QFileInfo(entry.displayName).suffix().isEmpty()) {
        // 截图保留原扩展名，否则改完就认不出来了
        newDisplay += QLatin1Char('.') + QFileInfo(entry.displayName).suffix();
    }

    QString diskNewName = newDisplay;
    if (isDisableable() && !entry.isDir && !entry.enabled)
        diskNewName += QStringLiteral(".disabled");

    const QString dir = targetDir();
    const QString newPath = dir + QLatin1Char('/') + diskNewName;
    if (QFileInfo::exists(newPath)) {
        NotificationManager::showError(this, tr("已经有叫「%1」的了，换个名字试试。").arg(newDisplay));
        return;
    }
    if (!QFile::rename(entryPath(entry), newPath)) {
        NotificationManager::showError(this, tr("没能改名，文件可能正被游戏或其它程序占用。"));
        return;
    }
    refresh();
    NotificationManager::showSuccess(this, tr("已改名为「%1」。").arg(newDisplay));
    emit changed();
}

void RustInstanceAssistantContentPage::deleteEntry(const Entry &entry)
{
    if (m_instanceId.isEmpty() || m_busy)
        return;
    HorizonSession *session = HorizonSession::instance();
    const bool isSave = (m_kind == Saves);
    if (isSave && session->isGameRunning() && session->runningInstanceId() == m_instanceId) {
        NotificationManager::showInfo(this, tr("游戏正在运行，先退出游戏再删除存档。"));
        return;
    }
    const AppMessageBox::StandardButton reply = AppMessageBox::question(
        this, isSave ? tr("删除存档") : tr("删除内容"),
        isSave ? tr("确定删除存档「%1」吗？\n存档里的数据会一起删掉，不能恢复。").arg(entry.displayName)
               : tr("确定删除「%1」吗？\n删掉后不能恢复。").arg(entry.displayName),
        AppMessageBox::Yes | AppMessageBox::No, AppMessageBox::No);
    if (reply != AppMessageBox::Yes)
        return;

    const QString path = entryPath(entry);
    const bool ok = entry.isDir ? QDir(path).removeRecursively() : QFile::remove(path);
    refresh();
    if (ok) {
        NotificationManager::showSuccess(this, tr("已删除「%1」。").arg(entry.displayName));
        emit changed();
    } else {
        NotificationManager::showError(this, tr("没删掉「%1」，可能正被占用。").arg(entry.displayName));
    }
}

void RustInstanceAssistantContentPage::backupWorlds(const QStringList &worlds)
{
    if (m_instanceId.isEmpty() || worlds.isEmpty() || m_busy)
        return;
    HorizonSession *session = HorizonSession::instance();
    if (session->isGameRunning() && session->runningInstanceId() == m_instanceId) {
        NotificationManager::showInfo(this, tr("游戏正在运行，先退出游戏再备份存档。"));
        return;
    }

    m_busy = true;
    m_backupPendingCount = worlds.size();
    setBusy(true);
    updateStatsLabel();
    NotificationManager::showInfo(
        this, worlds.size() == 1 ? tr("正在备份存档「%1」…").arg(worlds.first())
                                 : tr("正在备份 %1 个存档…").arg(worlds.size()));
    const QString id = m_instanceId;
    m_backupWatcher.setFuture(QtConcurrent::run([id, worlds]() {
        QStringList errors;
        for (const QString &world : worlds) {
            QString error;
            if (!HorizonMaintenance::backupWorld(id, world, QStringLiteral("实例助手备份"),
                                                 nullptr, &error)) {
                errors << QStringLiteral("%1：%2").arg(world, error);
            }
        }
        return errors.join(QLatin1Char('\n'));
    }));
}

void RustInstanceAssistantContentPage::onBackupFinished()
{
    const QString error = m_backupWatcher.result();
    m_busy = false;
    setBusy(false);
    if (error.isEmpty()) {
        NotificationManager::showSuccess(this, tr("已备份 %1 个存档。").arg(m_backupPendingCount));
    } else {
        NotificationManager::showError(this, tr("有存档没备份成功：\n%1").arg(error));
    }
    refresh();
    emit changed();
}

void RustInstanceAssistantContentPage::restoreWorld(const QString &worldName,
                                                    const QString &backupPath)
{
    if (m_instanceId.isEmpty() || m_busy)
        return;
    HorizonSession *session = HorizonSession::instance();
    if (session->isGameRunning() && session->runningInstanceId() == m_instanceId) {
        NotificationManager::showInfo(this, tr("游戏正在运行，先退出游戏再恢复存档。"));
        return;
    }
    QString error;
    if (HorizonMaintenance::restoreWorld(m_instanceId, worldName, backupPath, &error)) {
        refresh();
        emit changed();
        NotificationManager::showSuccess(this, tr("已把「%1」恢复到选中的备份。").arg(worldName));
    } else {
        NotificationManager::showError(this, tr("恢复失败：%1").arg(error));
    }
}

void RustInstanceAssistantContentPage::importFiles()
{
    if (m_instanceId.isEmpty() || m_busy)
        return;
    const QString dir = targetDir();
    if (dir.isEmpty())
        return;
    const QStringList files = QFileDialog::getOpenFileNames(this, tr("选择要导入的文件"),
                                                            QString(), importFilter());
    if (files.isEmpty())
        return;
    if (!QDir().mkpath(dir)) {
        NotificationManager::showError(this, tr("建不了%1文件夹：%2").arg(title(), dir));
        return;
    }

    int imported = 0;
    QStringList errors;
    for (const QString &source : files) {
        const QFileInfo info(source);
        if (!info.exists() || !info.isFile())
            continue;
        const QString target = dir + QLatin1Char('/') + info.fileName();
        if (QFileInfo::exists(target)) {
            const AppMessageBox::StandardButton reply = AppMessageBox::question(
                this, tr("文件已存在"),
                tr("「%1」已经存在，要覆盖它吗？").arg(info.fileName()),
                AppMessageBox::Yes | AppMessageBox::No, AppMessageBox::No);
            if (reply != AppMessageBox::Yes)
                continue;
            if (!QFile::remove(target)) {
                errors << tr("%1 覆盖失败（可能被占用）").arg(info.fileName());
                continue;
            }
        }
        if (QFile::copy(info.absoluteFilePath(), target)) {
            ++imported;
        } else {
            errors << tr("%1 复制失败").arg(info.fileName());
        }
    }

    refresh();
    if (imported > 0) {
        NotificationManager::showSuccess(this, tr("已导入 %1 项。").arg(imported));
        emit changed();
    }
    if (!errors.isEmpty()) {
        NotificationManager::showError(this, tr("有文件没导入成功：\n%1").arg(errors.join(QLatin1Char('\n'))));
    }
}

void RustInstanceAssistantContentPage::openEntryFolder(const Entry &entry)
{
    QString dir;
    if (m_kind == Saves)
        dir = entryPath(entry);
    else
        dir = targetDir();
    if (dir.isEmpty())
        return;
    QDir().mkpath(dir);
    QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
}

void RustInstanceAssistantContentPage::openEntry(const Entry &entry)
{
    const QString path = entryPath(entry);
    if (path.isEmpty() || !QFileInfo::exists(path))
        return;
    QDesktopServices::openUrl(QUrl::fromLocalFile(path));
}

void RustInstanceAssistantContentPage::showEntryMenu(const Entry &entry, QWidget *anchor)
{
    QMenu menu(this);
    if (m_kind == Saves) {
        QAction *openAct = menu.addAction(tr("打开存档文件夹"));
        connect(openAct, &QAction::triggered, this, [this, entry]() { openEntryFolder(entry); });

        QMenu *restoreMenu = menu.addMenu(tr("恢复备份"));
        const QStringList backups =
            m_instanceId.isEmpty() ? QStringList()
                                   : HorizonMaintenance::worldBackups(m_instanceId, entry.displayName);
        if (backups.isEmpty()) {
            QAction *none = restoreMenu->addAction(tr("暂无备份"));
            none->setEnabled(false);
        } else {
            const int count = qMin(backups.size(), 12);
            for (int i = 0; i < count; ++i) {
                const QString backupPath = backups.at(i);
                QAction *act = restoreMenu->addAction(QFileInfo(backupPath).fileName());
                connect(act, &QAction::triggered, this, [this, entry, backupPath]() {
                    QTimer::singleShot(0, this, [this, entry, backupPath]() {
                        restoreWorld(entry.displayName, backupPath);
                    });
                });
            }
        }
    } else {
        QAction *openFolderAct = menu.addAction(tr("打开所在文件夹"));
        connect(openFolderAct, &QAction::triggered, this, [this, entry]() {
            openEntryFolder(entry);
        });
    }
    menu.addSeparator();

    QAction *renameAct = menu.addAction(tr("重命名"));
    connect(renameAct, &QAction::triggered, this, [this, entry]() {
        QTimer::singleShot(0, this, [this, entry]() { renameEntry(entry); });
    });

    QAction *deleteAct = menu.addAction(tr("删除"));
    connect(deleteAct, &QAction::triggered, this, [this, entry]() {
        QTimer::singleShot(0, this, [this, entry]() { deleteEntry(entry); });
    });

    menu.exec(anchor->mapToGlobal(QPoint(0, anchor->height())));
}
