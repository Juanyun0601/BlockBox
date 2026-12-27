/**
 * @file   RustInstanceContentPage.cpp
 * @brief  Rust 版实例资源管理页实现（布局与 Java 版实例资源页一致）
 * @author BlockBox Team
 * @date   2026-12-18
 */
#include "RustInstanceContentPage.h"
#include "components/CardHoverReveal.h"
#include "components/CardMetaLabel.h"
#include "components/CardSelectionOverlay.h"

#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QUrl>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

#include <algorithm>
#include <functional>

#include "components/AppInputDialog.h"
#include "components/AppMessageBox.h"
#include "components/CardActionBar.h"
#include "components/MasonryContentCard.h"
#include "components/NotificationManager.h"
#include "layouts/FlowLayout.h"
#include "layouts/MasonryLayout.h"
#include "utils/IconHelper.h"
#include "utils/LocalFavoritesManager.h"
#include "utils/MobileResourceListHint.h"
#include "utils/QuickLaunchManager.h"
#include "utils/ThemeManager.h"
#include "utils/TouchScroll.h"
#include "utils/content/ContentData.h"
#include "utils/horizon/HorizonAndroidApp.h"
#include "utils/horizon/HorizonHealth.h"
#include "utils/horizon/HorizonInstanceManager.h"
#include "utils/horizon/HorizonPaths.h"
#include "utils/horizon/HorizonSession.h"

namespace {

/** 支持把文件拖进来的滚动区（拖进来直接回调给页面导入） */
class RustDropScrollArea : public QScrollArea
{
public:
    explicit RustDropScrollArea(QWidget *parent = nullptr)
        : QScrollArea(parent)
    {
        setAcceptDrops(true);
        viewport()->setAcceptDrops(true);
    }

    std::function<void(const QStringList &)> filesDropped;

protected:
    void dragEnterEvent(QDragEnterEvent *event) override
    {
        if (event->mimeData() && event->mimeData()->hasUrls())
            event->acceptProposedAction();
        else
            QScrollArea::dragEnterEvent(event);
    }

    void dragMoveEvent(QDragMoveEvent *event) override
    {
        if (event->mimeData() && event->mimeData()->hasUrls())
            event->acceptProposedAction();
        else
            QScrollArea::dragMoveEvent(event);
    }

    void dropEvent(QDropEvent *event) override
    {
        QStringList paths;
        if (event->mimeData() && event->mimeData()->hasUrls()) {
            for (const QUrl &url : event->mimeData()->urls()) {
                if (url.isLocalFile())
                    paths << url.toLocalFile();
            }
        }
        if (!paths.isEmpty() && filesDropped) {
            event->acceptProposedAction();
            filesDropped(paths);
            return;
        }
        QScrollArea::dropEvent(event);
    }
};

/** 后台把一个实例的若干个存档各备份一份，返回失败明细（空 = 全部成功） */
QString backupWorldsStatic(const QString &instanceId, const QStringList &worlds, int *done)
{
    int count = 0;
    QStringList errors;
    for (const QString &world : worlds) {
        QString error;
        if (HorizonMaintenance::backupWorld(instanceId, world, QObject::tr("实例资源管理备份"),
                                            nullptr, &error)) {
            ++count;
        } else {
            errors << QStringLiteral("%1：%2").arg(world, error);
        }
    }
    if (done)
        *done = count;
    return errors.join(QLatin1Char('\n'));
}

/** 递归复制文件 / 目录（目标已存在时先删掉） */
bool copyRecursively(const QString &source, const QString &target, QString *error)
{
    const QFileInfo info(source);
    if (info.isDir()) {
        if (QDir(target).exists() && !QDir(target).removeRecursively()) {
            if (error)
                *error = QObject::tr("删不掉旧的文件夹：%1").arg(QDir::toNativeSeparators(target));
            return false;
        }
        if (!QDir().mkpath(target)) {
            if (error)
                *error = QObject::tr("建不了文件夹：%1").arg(QDir::toNativeSeparators(target));
            return false;
        }
        QDirIterator it(source, QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot | QDir::Hidden,
                        QDirIterator::Subdirectories);
        while (it.hasNext()) {
            it.next();
            const QFileInfo child = it.fileInfo();
            const QString relative = QDir(source).relativeFilePath(child.absoluteFilePath());
            const QString dest = target + QLatin1Char('/') + relative;
            if (child.isDir()) {
                if (!QDir().mkpath(dest)) {
                    if (error)
                        *error = QObject::tr("建不了文件夹：%1").arg(QDir::toNativeSeparators(dest));
                    return false;
                }
            } else {
                QDir().mkpath(QFileInfo(dest).absolutePath());
                if (QFile::exists(dest) && !QFile::remove(dest)) {
                    if (error)
                        *error = QObject::tr("覆盖不了文件：%1").arg(QDir::toNativeSeparators(dest));
                    return false;
                }
                if (!QFile::copy(child.absoluteFilePath(), dest)) {
                    if (error)
                        *error = QObject::tr("复制不了文件：%1")
                                     .arg(QDir::toNativeSeparators(child.absoluteFilePath()));
                    return false;
                }
            }
        }
        return true;
    }

    QDir().mkpath(QFileInfo(target).absolutePath());
    if (QFile::exists(target) && !QFile::remove(target)) {
        if (error)
            *error = QObject::tr("覆盖不了文件：%1").arg(QDir::toNativeSeparators(target));
        return false;
    }
    if (!QFile::copy(source, target)) {
        if (error)
            *error = QObject::tr("复制不了文件：%1").arg(QDir::toNativeSeparators(source));
        return false;
    }
    return true;
}

/** 把图片裁成中心区域的小缩略图（截图页用） */
QPixmap makeThumbnail(const QString &path, int width, int height)
{
    QPixmap source(path);
    if (source.isNull())
        return QPixmap();
    const QPixmap scaled =
        source.scaled(width, height, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    const int x = qMax(0, (scaled.width() - width) / 2);
    const int y = qMax(0, (scaled.height() - height) / 2);
    return scaled.copy(x, y, width, height);
}

} // namespace

RustInstanceContentPage::RustInstanceContentPage(Kind kind, QWidget *parent)
    : QWidget(parent)
    , m_kind(kind)
{
    QVBoxLayout *outer = new QVBoxLayout(this);
    outer->setContentsMargins(20, 10, 20, 10);
    outer->setSpacing(10);

    // ── 顶部筛选卡（和 Java 版实例资源页同一套控件）──
    QWidget *filterCard = new QWidget(this);
    filterCard->setObjectName(QStringLiteral("filterCard"));
    QVBoxLayout *cardLayout = new QVBoxLayout(filterCard);
    cardLayout->setContentsMargins(14, 10, 14, 10);
    cardLayout->setSpacing(8);

    QHBoxLayout *topBarLayout = new QHBoxLayout();
    topBarLayout->setSpacing(8);

    m_searchEdit = new QLineEdit(filterCard);
    m_searchEdit->setObjectName(QStringLiteral("modSearchEdit"));
    m_searchEdit->setPlaceholderText(tr("搜索%1名称...").arg(title()));
    m_searchEdit->setFixedHeight(36);
    m_searchEdit->setClearButtonEnabled(true);
    topBarLayout->addWidget(m_searchEdit, 1);

    m_viewSwitch = new ContentViewSwitch(filterCard);
    m_viewMode = static_cast<int>(ContentViewSwitch::loadPersisted(
        QStringLiteral("rust_instance_content_%1").arg(int(m_kind)), ContentViewSwitch::List));
    m_viewSwitch->setViewMode(static_cast<ContentViewSwitch::ViewMode>(m_viewMode));
    connect(m_viewSwitch, &ContentViewSwitch::viewModeChanged, this,
            [this](ContentViewSwitch::ViewMode mode) { onViewModeChanged(mode); });
    topBarLayout->addWidget(m_viewSwitch);

    QLabel *sortLabel = new QLabel(tr("排序:"), filterCard);
    sortLabel->setObjectName(QStringLiteral("filterLabel"));
    topBarLayout->addWidget(sortLabel);

    m_sortCombo = new QComboBox(filterCard);
    m_sortCombo->setObjectName(QStringLiteral("searchSortCombo"));
    m_sortCombo->setFixedHeight(28);
    m_sortCombo->setMinimumWidth(130);
    m_sortCombo->addItem(tr("名称 A→Z"), 0);
    m_sortCombo->addItem(tr("名称 Z→A"), 1);
    m_sortCombo->addItem(tr("大小 大→小"), 2);
    m_sortCombo->addItem(tr("大小 小→大"), 3);
    m_sortCombo->addItem(tr("时间 新→旧"), 4);
    m_sortCombo->addItem(tr("时间 旧→新"), 5);
    m_sortCombo->setCurrentIndex(4);
    topBarLayout->addWidget(m_sortCombo);
    cardLayout->addLayout(topBarLayout);

    QHBoxLayout *filterRow = new QHBoxLayout();
    filterRow->setSpacing(6);

    auto makeFilterLabel = [&](const QString &text) {
        QLabel *label = new QLabel(text, filterCard);
        label->setObjectName(QStringLiteral("filterLabel"));
        return label;
    };
    auto makeFilterCombo = [&]() {
        QComboBox *combo = new QComboBox(filterCard);
        combo->setObjectName(QStringLiteral("filterCombo"));
        combo->setFixedHeight(28);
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

    if (m_kind != Saves) {
        filterRow->addWidget(makeFilterLabel(tr("大小:")));
        m_sizeCombo = makeFilterCombo();
        m_sizeCombo->addItem(tr("全部大小"), 0);
        m_sizeCombo->addItem(tr("小于 10 MB"), 1);
        m_sizeCombo->addItem(tr("10 ~ 100 MB"), 2);
        m_sizeCombo->addItem(tr("大于 100 MB"), 3);
        filterRow->addWidget(m_sizeCombo);
    }

    filterRow->addStretch();
    m_statsLabel = new QLabel(filterCard);
    m_statsLabel->setObjectName(QStringLiteral("statusLabel"));
    filterRow->addWidget(m_statsLabel);
    cardLayout->addLayout(filterRow);

    if (m_kind == DataPacks && HorizonAndroidApp::isAndroidRuntime()) {
        QHBoxLayout *worldRow = new QHBoxLayout();
        worldRow->setSpacing(6);
        QLabel *worldLabel = new QLabel(tr("存档世界:"), filterCard);
        worldLabel->setObjectName(QStringLiteral("filterLabel"));
        worldRow->addWidget(worldLabel);
        m_worldCombo = makeFilterCombo();
        m_worldCombo->setMinimumWidth(220);
        worldRow->addWidget(m_worldCombo);
        worldRow->addStretch();
        cardLayout->addLayout(worldRow);
        connect(m_worldCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
                [this](int) {
            m_worldName = m_worldCombo->currentData().toString();
            refresh();
        });
    }

    outer->addWidget(filterCard);

    // ── 卡片区：列表 / 瀑布流 ──
    auto *dropArea = new RustDropScrollArea(this);
    m_scrollArea = dropArea;
    m_scrollArea->setObjectName(QStringLiteral("fileListScroll"));
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    dropArea->filesDropped = [this](const QStringList &paths) {
        if (m_kind != Saves)
            importPaths(paths);
    };
    outer->addWidget(m_scrollArea, 1);

    m_emptyLabel = new QLabel(this);
    m_emptyLabel->setObjectName(QStringLiteral("modPlaceholderLabel"));
    m_emptyLabel->setAlignment(Qt::AlignCenter);
    m_emptyLabel->setWordWrap(true);
    m_emptyLabel->hide();
    outer->addWidget(m_emptyLabel, 1);

    // ── 底部操作栏（和 Java 版一样：左侧操作，右侧下载入口）──
    QWidget *bottomBar = new QWidget(this);
    bottomBar->setObjectName(QStringLiteral("modBottomBar"));
    bottomBar->setFixedHeight(48);
    QHBoxLayout *bottomLayout = new QHBoxLayout(bottomBar);
    bottomLayout->setContentsMargins(14, 6, 14, 6);
    bottomLayout->setSpacing(10);

    const QColor themeColor(ThemeManager::instance()->currentThemeColor());
    auto makeBottomBtn = [&](const QString &text, const QString &iconPath) {
        QPushButton *btn = new QPushButton(text, bottomBar);
        btn->setObjectName(QStringLiteral("bottomActionBtn"));
        btn->setIcon(IconHelper::loadColoredIcon(iconPath, themeColor, 18));
        btn->setIconSize(QSize(18, 18));
        btn->setCursor(Qt::PointingHandCursor);
        return btn;
    };

    m_selectAllBtn = makeBottomBtn(tr("全选"), QStringLiteral(":/Images/Icons/check.svg"));
    connect(m_selectAllBtn, &QPushButton::clicked, this, &RustInstanceContentPage::selectAllCards);
    bottomLayout->addWidget(m_selectAllBtn);

    if (m_kind == Saves) {
        m_backupAllBtn = makeBottomBtn(tr("备份全部存档"),
                                       QStringLiteral(":/Images/Icons/restore_prev.svg"));
        connect(m_backupAllBtn, &QPushButton::clicked, this, [this]() {
            backupWorlds(HorizonMaintenance::worldNames(m_instanceId));
        });
        bottomLayout->addWidget(m_backupAllBtn);
    } else {
        m_importBtn = makeBottomBtn(tr("导入文件"), QStringLiteral(":/Images/Icons/nav_import.svg"));
        connect(m_importBtn, &QPushButton::clicked, this,
                &RustInstanceContentPage::importFiles);
        bottomLayout->addWidget(m_importBtn);
    }

    QPushButton *openDirBtn =
        makeBottomBtn(tr("打开文件夹"), QStringLiteral(":/Images/Icons/folder.svg"));
    connect(openDirBtn, &QPushButton::clicked, this, [this]() {
        const QString dir = targetDir();
        if (dir.isEmpty())
            return;
        QDir().mkpath(dir);
        QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
    });
    bottomLayout->addWidget(openDirBtn);

    m_refreshBtn = makeBottomBtn(tr("刷新"), QStringLiteral(":/Images/Icons/refresh.svg"));
    connect(m_refreshBtn, &QPushButton::clicked, this, &RustInstanceContentPage::refresh);
    bottomLayout->addWidget(m_refreshBtn);

    // 选中若干卡片后才出现的批量操作
    if (m_kind == Saves) {
        m_backupSelectedBtn = makeBottomBtn(tr("备份选中"),
                                            QStringLiteral(":/Images/Icons/restore_prev.svg"));
        connect(m_backupSelectedBtn, &QPushButton::clicked, this,
                &RustInstanceContentPage::backupSelected);
        m_backupSelectedBtn->hide();
        bottomLayout->addWidget(m_backupSelectedBtn);
    }
    m_deleteSelectedBtn = makeBottomBtn(tr("删除选中"), QStringLiteral(":/Images/Icons/delete.svg"));
    m_deleteSelectedBtn->setIcon(
        IconHelper::loadColoredIcon(QStringLiteral(":/Images/Icons/delete.svg"),
                                    QColor("#F44336"), 18));
    connect(m_deleteSelectedBtn, &QPushButton::clicked, this,
            &RustInstanceContentPage::deleteSelected);
    m_deleteSelectedBtn->hide();
    bottomLayout->addWidget(m_deleteSelectedBtn);

    bottomLayout->addStretch();

    if (m_kind != Saves && m_kind != Screenshots) {
        m_installNewBtn = makeBottomBtn(tr("安装新%1").arg(title()),
                                        QStringLiteral(":/Images/Icons/install.svg"));
        m_installNewBtn->setToolTip(tr("前往 Rust 版%1下载页，安装到当前实例").arg(title()));
        connect(m_installNewBtn, &QPushButton::clicked, this,
                [this]() { emit browseRequested(browseCategory()); });
        bottomLayout->addWidget(m_installNewBtn);
    }
    outer->addWidget(bottomBar);

    // ── 信号 ──
    connect(m_searchEdit, &QLineEdit::textChanged, this, [this](const QString &text) {
        m_search = text.trimmed();
        rebuildCards();
    });
    connect(m_sortCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        m_sortMode = m_sortCombo->currentData().toInt();
        rebuildCards();
    });
    connect(m_timeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        m_timeFilter = m_timeCombo->currentData().toInt();
        rebuildCards();
    });
    if (m_sizeCombo) {
        connect(m_sizeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
                [this](int) {
            m_sizeFilter = m_sizeCombo->currentData().toInt();
            rebuildCards();
        });
    }

    connect(&m_backupWatcher, &QFutureWatcher<QString>::finished, this,
            &RustInstanceContentPage::onBackupFinished);
    connect(LocalFavoritesManager::instance(), &LocalFavoritesManager::favoritesChanged, this,
            &RustInstanceContentPage::refreshFavoriteButtons);

    // 手机端：左侧拖动滚动、右侧拖动连续多选；首次打开给一次提示
    TouchScroll::enableRightSideSelection(m_scrollArea);
    MobileResourceListHint::attach(this);

    refresh();
}

QString RustInstanceContentPage::title() const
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

QString RustInstanceContentPage::iconPath() const
{
    switch (m_kind) {
    case Saves:        return QStringLiteral(":/Images/Icons/nav_worlds.svg");
    case Mods:         return QStringLiteral(":/Images/Icons/nav_mods.svg");
    case ResourcePacks: return QStringLiteral(":/Images/Icons/nav_resourcepacks.svg");
    case ShaderPacks:  return QStringLiteral(":/Images/Icons/nav_shaders.svg");
    case DataPacks:    return QStringLiteral(":/Images/Icons/nav_datapacks.svg");
    case Screenshots:  return QStringLiteral(":/Images/Icons/screenshot.svg");
    }
    return QStringLiteral(":/Images/Icons/list.svg");
}

int RustInstanceContentPage::browseCategory() const
{
    // 与 RustResourcesPage::Category 的整数值一致
    switch (m_kind) {
    case Mods:         return 1;
    case ResourcePacks: return 2;
    case ShaderPacks:  return 3;
    case DataPacks:    return 4;
    default:           return -1;
    }
}

QString RustInstanceContentPage::targetDir() const
{
    if (m_instanceId.isEmpty())
        return QString();
    switch (m_kind) {
    case Saves:        return HorizonPaths::savesDir(m_instanceId);
    case Mods:         return HorizonPaths::modsDir(m_instanceId);
    case ResourcePacks: return HorizonPaths::resourcePacksDir(m_instanceId);
    case ShaderPacks:  return HorizonPaths::shaderPacksDir(m_instanceId);
    case DataPacks:
        if (HorizonAndroidApp::isAndroidRuntime()) {
            if (m_worldName.isEmpty())
                return {};
            return HorizonPaths::savesDir(m_instanceId) + QLatin1Char('/') + m_worldName
                   + QStringLiteral("/datapacks");
        }
        return HorizonPaths::datapacksDir(m_instanceId);
    case Screenshots:  return HorizonPaths::screenshotsDir(m_instanceId);
    }
    return QString();
}

bool RustInstanceContentPage::isDisableable() const
{
    if (m_kind == DataPacks && HorizonAndroidApp::isAndroidRuntime()) {
        // Starling 按世界读取 datapacks，不认 Java 启动器那套 .disabled 改名。
        return false;
    }
    return m_kind == Mods || m_kind == ResourcePacks || m_kind == ShaderPacks
           || m_kind == DataPacks;
}

QString RustInstanceContentPage::resourceTypeName() const
{
    switch (m_kind) {
    case Saves:        return QStringLiteral("saves");
    case Mods:         return HorizonAndroidApp::isAndroidRuntime()
                                  ? QStringLiteral("sunrise-mods") : QStringLiteral("mods");
    case ResourcePacks: return QStringLiteral("resourcepacks");
    case ShaderPacks:  return QStringLiteral("shaderpacks");
    case DataPacks:    return QStringLiteral("datapacks");
    case Screenshots:  return QStringLiteral("screenshots");
    }
    return QString();
}

QString RustInstanceContentPage::instanceRoot() const
{
    return m_instanceId.isEmpty() ? QString() : HorizonPaths::instanceDir(m_instanceId);
}

QString RustInstanceContentPage::entryPath(const Entry &entry) const
{
    const QString dir = targetDir();
    return dir.isEmpty() ? QString() : dir + QLatin1Char('/') + entry.name;
}

QString RustInstanceContentPage::entryDisplayName(const QString &fileName) const
{
    if (isDisableable() && fileName.endsWith(QStringLiteral(".disabled"), Qt::CaseInsensitive))
        return fileName.left(fileName.size() - 9);
    return fileName;
}

bool RustInstanceContentPage::acceptEntry(const QFileInfo &info) const
{
    if (info.isDir())
        return m_kind != Screenshots;
    QString probeName = info.fileName();
    if (isDisableable()
        && probeName.endsWith(QStringLiteral(".disabled"), Qt::CaseInsensitive)) {
        probeName.chop(9);
    }
    const QString suffix = QFileInfo(probeName).suffix().toLower();
    if (m_kind == Mods)
        return true;
    if (m_kind == Screenshots) {
        return suffix == QStringLiteral("png") || suffix == QStringLiteral("jpg")
               || suffix == QStringLiteral("jpeg") || suffix == QStringLiteral("webp")
               || suffix == QStringLiteral("bmp");
    }
    return suffix == QStringLiteral("zip") || suffix == QStringLiteral("mcpack");
}

void RustInstanceContentPage::setInstanceId(const QString &instanceId)
{
    if (m_instanceId == instanceId)
        return;
    m_instanceId = instanceId;
    m_selectedNames.clear();
    refresh();
}

void RustInstanceContentPage::applyPageFilter(const QString &query)
{
    m_search = query.trimmed();
    if (m_searchEdit) {
        QSignalBlocker blocker(m_searchEdit);
        m_searchEdit->setText(query);
    }
    rebuildCards();
}

void RustInstanceContentPage::onViewModeChanged(ContentViewSwitch::ViewMode mode)
{
    m_viewMode = static_cast<int>(mode);
    ContentViewSwitch::savePersisted(QStringLiteral("rust_instance_content_%1").arg(int(m_kind)),
                                     mode);
    rebuildCards();
}

void RustInstanceContentPage::refresh()
{
    if (m_kind == DataPacks && HorizonAndroidApp::isAndroidRuntime() && m_worldCombo) {
        const QStringList worlds = m_instanceId.isEmpty()
                                       ? QStringList()
                                       : HorizonMaintenance::worldNames(m_instanceId);
        const QString previous = m_worldName;
        QSignalBlocker blocker(m_worldCombo);
        m_worldCombo->clear();
        for (const QString &world : worlds)
            m_worldCombo->addItem(world, world);
        int selected = m_worldCombo->findData(previous);
        if (selected < 0 && !worlds.isEmpty())
            selected = 0;
        if (selected >= 0) {
            m_worldCombo->setCurrentIndex(selected);
            m_worldName = m_worldCombo->itemData(selected).toString();
        } else {
            m_worldName.clear();
        }
        m_worldCombo->setEnabled(!worlds.isEmpty());
    }

    m_entries.clear();
    if (!m_instanceId.isEmpty()) {
        const QString dirPath = targetDir();
        if (m_kind == Saves) {
            for (const QString &world : HorizonMaintenance::worldNames(m_instanceId)) {
                const QFileInfo info(QDir(dirPath).filePath(world));
                Entry entry;
                entry.name = world;
                entry.displayName = world;
                entry.isDir = true;
                entry.size = -1;
                entry.modified = info.lastModified();
                m_entries.append(entry);
            }
        } else if (!dirPath.isEmpty()) {
            const QDir dir(dirPath);
            if (dir.exists()) {
                const QFileInfoList infos = dir.entryInfoList(
                    QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot, QDir::Time);
                for (const QFileInfo &info : infos) {
                    if (info.fileName().startsWith(QLatin1Char('.')) || !acceptEntry(info))
                        continue;
                    Entry entry;
                    entry.name = info.fileName();
                    entry.isDir = info.isDir();
                    entry.displayName = entry.isDir ? entry.name : entryDisplayName(entry.name);
                    entry.enabled = entry.isDir || entry.displayName == entry.name;
                    entry.size = info.isDir() ? -1 : info.size();
                    entry.modified = info.lastModified();
                    m_entries.append(entry);
                }
            }
        }
    }

    rebuildCards();
    setBusy(m_busy);
}

QVector<RustInstanceContentPage::Entry> RustInstanceContentPage::visibleEntries() const
{
    const QDateTime now = QDateTime::currentDateTime();
    QVector<Entry> result;
    for (const Entry &entry : m_entries) {
        if (!m_search.isEmpty()
            && !entry.displayName.contains(m_search, Qt::CaseInsensitive)
            && !entry.name.contains(m_search, Qt::CaseInsensitive)) {
            continue;
        }
        if (m_timeFilter > 0) {
            const int days = m_timeFilter == 1 ? 7 : (m_timeFilter == 2 ? 30 : 365);
            if (!entry.modified.isValid() || entry.modified < now.addDays(-days))
                continue;
        }
        if (m_sizeFilter > 0 && !entry.isDir) {
            const qint64 mb = 1024 * 1024;
            const qint64 size = entry.size;
            if (m_sizeFilter == 1 && size >= 10 * mb)
                continue;
            if (m_sizeFilter == 2 && (size < 10 * mb || size > 100 * mb))
                continue;
            if (m_sizeFilter == 3 && size <= 100 * mb)
                continue;
        }

        result.append(entry);
    }

    std::sort(result.begin(), result.end(), [this](const Entry &a, const Entry &b) {
        switch (m_sortMode) {
        case 0: return QString::localeAwareCompare(a.displayName, b.displayName) < 0;
        case 1: return QString::localeAwareCompare(a.displayName, b.displayName) > 0;
        case 2:
        case 3: {
            const qint64 sa = a.isDir ? -1 : a.size;
            const qint64 sb = b.isDir ? -1 : b.size;
            if (sa == sb)
                return QString::localeAwareCompare(a.displayName, b.displayName) < 0;
            if (sa < 0)
                return false;
            if (sb < 0)
                return true;
            return m_sortMode == 2 ? sa > sb : sa < sb;
        }
        case 4:
        case 5: {
            if (a.modified == b.modified)
                return QString::localeAwareCompare(a.displayName, b.displayName) < 0;
            return m_sortMode == 4 ? a.modified > b.modified : a.modified < b.modified;
        }
        default:
            return QString::localeAwareCompare(a.displayName, b.displayName) < 0;
        }
    });
    return result;
}

void RustInstanceContentPage::rebuildCards()
{
    if (m_cardContainer) {
        m_cardContainer->deleteLater();
        m_cardContainer = nullptr;
    }

    const QVector<Entry> visible = visibleEntries();
    m_visibleCount = visible.size();

    // 卡片是按当前筛选 / 排序重建的：选中记录按磁盘文件名保留，
    // 已经不在列表里的项自然从选中集合中剔除。
    QSet<QString> stillSelected;
    for (const Entry &entry : visible) {
        if (m_selectedNames.contains(entry.name))
            stillSelected.insert(entry.name);
    }
    m_selectedNames = stillSelected;

    m_visibleEntries = visible;
    m_cardWidgets.clear();
    m_selectionOverlays.clear();
    m_dragSelectActive = false;
    m_dragMoved = false;
    m_dragAnchorIdx = -1;
    m_dragLastHoverIdx = -1;

    m_cardContainer = new QWidget();
    if (m_viewMode == ContentViewSwitch::List) {
        QGridLayout *grid = new QGridLayout(m_cardContainer);
        grid->setContentsMargins(14, 0, 14, 0);
        grid->setSpacing(8);
        int row = 0;
        for (const Entry &entry : visible) {
            QWidget *card = buildListCard(entry);
            m_cardWidgets.append(card);
            grid->addWidget(card, row++, 0);
        }
        grid->setColumnStretch(0, 1);
        grid->setRowStretch(row, 1);
    } else {
        MasonryLayout *flow = new MasonryLayout(m_cardContainer, 0, 10, 10);
        flow->setContentsMargins(14, 0, 14, 0);
        for (const Entry &entry : visible) {
            QWidget *card = buildMasonryCard(entry);
            m_cardWidgets.append(card);
            flow->addWidget(card);
        }
    }
    m_scrollArea->setWidget(m_cardContainer);

    updateSelectionUi();
    updateEmptyState(m_visibleCount);
}

void RustInstanceContentPage::updateEmptyState(int visibleCount)
{
    const bool empty = visibleCount == 0;
    m_scrollArea->setVisible(!empty);
    m_emptyLabel->setVisible(empty);
    if (!empty)
        return;

    if (m_instanceId.isEmpty())
        m_emptyLabel->setText(tr("先在「实例管理」里选择一个 Rust 版实例。"));
    else if (m_kind == DataPacks && HorizonAndroidApp::isAndroidRuntime()
             && m_worldName.isEmpty())
        m_emptyLabel->setText(
            tr("这个配置里还没有存档世界；先在游戏里创建一个世界，再回来管理它的数据包。"));
    else if (m_entries.isEmpty()) {
        if (m_kind == Saves)
            m_emptyLabel->setText(tr("这个实例里还没有存档。"));
        else
            m_emptyLabel->setText(tr("这里还是空的，点「导入文件」或把文件拖进来。"));
    } else {
        m_emptyLabel->setText(tr("没有找到匹配的内容，换个关键词或筛选条件试试。"));
    }
}

QWidget *RustInstanceContentPage::buildListCard(const Entry &entry)
{
    auto *card = new QWidget();
    card->setObjectName(QStringLiteral("modCardListItem"));
    card->setAttribute(Qt::WA_StyledBackground, true);
    card->setFixedHeight(74);
    card->setProperty("entryName", entry.name);
    card->setCursor(Qt::PointingHandCursor);
    card->installEventFilter(this);
    if (m_kind == Saves) {
        card->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(card, &QWidget::customContextMenuRequested, this,
                [this, card, entry](const QPoint &pos) {
                    QMenu menu(this);
                    QAction *openAction = menu.addAction(tr("打开"));
                    QAction *shortcutAction = menu.addAction(tr("发送快捷启动到桌面"));
                    QAction *backupAction = menu.addAction(tr("备份这个存档"));
                    QAction *chosen = menu.exec(card->mapToGlobal(pos));
                    if (chosen == openAction)
                        openEntry(entry);
                    else if (chosen == shortcutAction)
                        createSaveShortcut(entry.name);
                    else if (chosen == backupAction)
                        backupWorlds({entry.name});
                });
    }
    QHBoxLayout *layout = new QHBoxLayout(card);
    layout->setContentsMargins(14, 10, 14, 10);
    layout->setSpacing(12);

    QLabel *iconLabel = new QLabel(card);
    iconLabel->setObjectName(QStringLiteral("modCardIcon"));
    iconLabel->setFixedSize(40, 40);
    iconLabel->setAlignment(Qt::AlignCenter);
    bool hasThumbnail = false;
    if (m_kind == Screenshots) {
        const QPixmap thumb =
            makeThumbnail(targetDir() + QLatin1Char('/') + entry.name, 40, 40);
        if (!thumb.isNull()) {
            iconLabel->setPixmap(thumb);
            hasThumbnail = true;
        }
    }
    if (!hasThumbnail) {
        iconLabel->setPixmap(IconHelper::loadColoredIcon(iconPath(), QColor(Qt::white), 20)
                                 .pixmap(20, 20));
    }
    layout->addWidget(iconLabel);

    QVBoxLayout *infoLayout = new QVBoxLayout();
    infoLayout->setContentsMargins(0, 0, 0, 0);
    infoLayout->setSpacing(4);

    QLabel *nameLabel = new QLabel(entry.displayName, card);
    nameLabel->setObjectName(QStringLiteral("modCardName"));
    nameLabel->setProperty("cardRole", "name");
    infoLayout->addWidget(nameLabel);

    QHBoxLayout *chips = new QHBoxLayout();
    chips->setContentsMargins(0, 0, 0, 0);
    chips->setSpacing(14);
    auto addChip = [&](const QString &iconPath, const QString &text) {
        if (text.trimmed().isEmpty())
            return;
        chips->addWidget(new CardMetaLabel(iconPath, text, card));
    };
    if (!entry.isDir)
        addChip(CardMetaIcons::size(), HorizonPaths::humanSize(entry.size));
    else if (m_kind != Saves)
        addChip(CardMetaIcons::category(), tr("文件夹"));
    if (entry.modified.isValid())
        addChip(CardMetaIcons::time(), entry.modified.toString(QStringLiteral("yyyy-MM-dd HH:mm")));
    if (!entry.enabled) {
        QLabel *disabledChip = new QLabel(tr("已禁用"), card);
        disabledChip->setObjectName(QStringLiteral("modChip"));
        disabledChip->setProperty("cardRole", "chip");
        disabledChip->setStyleSheet(QStringLiteral(
            "color: #9E9E9E; background-color: rgba(158, 158, 158, 40);"
            "border-radius: 9px; padding: 2px 8px; font-size: 11px;"));
        chips->addWidget(disabledChip);
    }
    chips->addStretch();
    infoLayout->addLayout(chips);

    layout->addLayout(infoLayout, 1);
    layout->addWidget(buildActionBar(card, entry, 32, 18, QStringLiteral("modCardActionBtn"),
                                     QStringLiteral("cardRole"), QStringLiteral("actionBtn")));
    CardHoverReveal::attach(card);
    attachSelectionOverlay(card, entry);
    return card;
}

QWidget *RustInstanceContentPage::buildMasonryCard(const Entry &entry)
{
    QColor c1(ThemeManager::instance()->currentThemeColor());
    QColor c2 = c1.darker(130);
    MasonryContentCard::shapePairForTheme(c1, c2);

    const int cardW = 260;
    const int bannerH = 96;
    auto *card = new QWidget();
    card->setObjectName(QStringLiteral("contentCard"));
    card->setFixedWidth(cardW);
    card->setProperty("entryName", entry.name);
    card->setCursor(Qt::PointingHandCursor);
    card->installEventFilter(this);
    MasonryContentCard::applyShadow(card);
    if (m_kind == Saves) {
        card->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(card, &QWidget::customContextMenuRequested, this,
                [this, card, entry](const QPoint &pos) {
                    QMenu menu(this);
                    QAction *openAction = menu.addAction(tr("打开"));
                    QAction *shortcutAction = menu.addAction(tr("发送快捷启动到桌面"));
                    QAction *backupAction = menu.addAction(tr("备份这个存档"));
                    QAction *chosen = menu.exec(card->mapToGlobal(pos));
                    if (chosen == openAction)
                        openEntry(entry);
                    else if (chosen == shortcutAction)
                        createSaveShortcut(entry.name);
                    else if (chosen == backupAction)
                        backupWorlds({entry.name});
                });
    }

    QVBoxLayout *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(1, 1, 1, 1);
    cardLayout->setSpacing(0);

    QLabel *banner = new QLabel(card);
    banner->setObjectName(QStringLiteral("contentCardBanner"));
    banner->setFixedHeight(bannerH);
    banner->setPixmap(MasonryContentCard::makeBannerPixmap(c1, c2, cardW - 2, bannerH));
    bool shotThumbnail = false;
    if (m_kind == Screenshots) {
        const QPixmap thumb =
            makeThumbnail(targetDir() + QLatin1Char('/') + entry.name, cardW - 2, bannerH);
        if (!thumb.isNull()) {
            banner->setPixmap(thumb);
            shotThumbnail = true;
        }
    }
    cardLayout->addWidget(banner);

    QLabel *logo = new QLabel(banner);
    logo->setObjectName(QStringLiteral("contentCardLogo"));
    logo->setAlignment(Qt::AlignCenter);
    const int badgeSize = MasonryContentCard::logoSizeFor(true, bannerH);
    const QString letter = entry.displayName.isEmpty() ? QStringLiteral("?")
                                                       : entry.displayName.left(1).toUpper();
    logo->setPixmap(MasonryContentCard::makeLogoPixmap(c1, c2, letter, badgeSize));
    MasonryContentCard::placeLogo(logo, true, cardW - 2, bannerH);
    logo->raise();
    if (shotThumbnail)
        logo->hide();

    QWidget *body = new QWidget(card);
    QVBoxLayout *bodyLayout = new QVBoxLayout(body);
    bodyLayout->setContentsMargins(12, 12, 12, 10);
    bodyLayout->setSpacing(6);

    QLabel *nameLabel = new QLabel(entry.displayName, body);
    nameLabel->setObjectName(QStringLiteral("contentCardName"));
    bodyLayout->addWidget(nameLabel);

    QWidget *chipsWidget = new QWidget(body);
    FlowLayout *chipsLayout = new FlowLayout(nullptr, 0, 12, 6);
    chipsWidget->setLayout(chipsLayout);
    auto addChip = [&](const QString &iconPath, const QString &text) {
        if (text.trimmed().isEmpty())
            return;
        chipsLayout->addWidget(
            CardMetaLabel::makeMasonryChip(iconPath, text, chipsWidget));
    };
    if (!entry.isDir)
        addChip(CardMetaIcons::size(), HorizonPaths::humanSize(entry.size));
    else if (m_kind != Saves)
        addChip(CardMetaIcons::category(), tr("文件夹"));
    if (entry.modified.isValid())
        addChip(CardMetaIcons::time(), entry.modified.toString(QStringLiteral("yyyy-MM-dd HH:mm")));
    if (!entry.enabled) {
        QLabel *disabledChip = new QLabel(tr("已禁用"), chipsWidget);
        disabledChip->setObjectName(QStringLiteral("contentChip"));
        disabledChip->setStyleSheet(QStringLiteral(
            "color: #9E9E9E; background-color: rgba(158, 158, 158, 40);"
            "border-radius: 9px; padding: 2px 8px; font-size: 11px;"));
        chipsLayout->addWidget(disabledChip);
    }
    bodyLayout->addWidget(chipsWidget);

    bodyLayout->addWidget(buildActionBar(body, entry, 30, 17,
                                         QStringLiteral("contentCardActionBtn"), QString(),
                                         QVariant()));

    cardLayout->addWidget(body);
    attachSelectionOverlay(card, entry);
    return card;
}

void RustInstanceContentPage::attachSelectionOverlay(QWidget *card, const Entry &entry)
{
    auto *overlay = new CardSelectionOverlay(card);
    overlay->raise();
    m_selectionOverlays.insert(entry.name, overlay);
    if (m_selectedNames.contains(entry.name)) {
        // 重建卡片时直接显示选中高亮，不再重播淡入动画
        overlay->setHighlightOpacity(1.0);
        overlay->show();
    }
}

void RustInstanceContentPage::setCardSelected(const QString &entryName, bool selected, bool animate)
{
    if (entryName.isEmpty())
        return;
    if (selected)
        m_selectedNames.insert(entryName);
    else
        m_selectedNames.remove(entryName);

    CardSelectionOverlay *overlay = m_selectionOverlays.value(entryName, nullptr);
    if (!overlay)
        return;
    if (animate) {
        overlay->setSelected(selected);
    } else if (selected) {
        overlay->setHighlightOpacity(1.0);
        overlay->show();
    } else {
        overlay->setHighlightOpacity(0.0);
        overlay->hide();
    }
}

void RustInstanceContentPage::toggleCardSelection(const QString &entryName)
{
    if (entryName.isEmpty())
        return;
    setCardSelected(entryName, !m_selectedNames.contains(entryName), true);
    updateSelectionUi();
}

bool RustInstanceContentPage::allVisibleSelected() const
{
    if (m_visibleEntries.isEmpty())
        return false;
    for (const Entry &entry : m_visibleEntries) {
        if (!m_selectedNames.contains(entry.name))
            return false;
    }
    return true;
}

void RustInstanceContentPage::selectAllCards()
{
    if (m_visibleEntries.isEmpty())
        return;
    const bool select = !allVisibleSelected();
    for (const Entry &entry : m_visibleEntries)
        setCardSelected(entry.name, select, true);
    updateSelectionUi();
}

void RustInstanceContentPage::clearSelection()
{
    const QSet<QString> names = m_selectedNames;
    for (const QString &name : names)
        setCardSelected(name, false, false);
    updateSelectionUi();
}

QStringList RustInstanceContentPage::selectedEntryNames() const
{
    QStringList names;
    for (const Entry &entry : m_visibleEntries) {
        if (m_selectedNames.contains(entry.name))
            names << entry.name;
    }
    return names;
}

void RustInstanceContentPage::updateSelectionUi()
{
    const bool hasSelection = !m_selectedNames.isEmpty();
    const bool allSelected = allVisibleSelected();
    const bool canSelect = !m_visibleEntries.isEmpty() && !m_busy;

    if (m_selectAllBtn) {
        m_selectAllBtn->setText(allSelected ? tr("取消全选") : tr("全选"));
        m_selectAllBtn->setEnabled(canSelect);
    }
    if (m_deleteSelectedBtn) {
        m_deleteSelectedBtn->setVisible(hasSelection);
        m_deleteSelectedBtn->setEnabled(!m_busy);
    }
    if (m_backupSelectedBtn) {
        m_backupSelectedBtn->setVisible(hasSelection);
        m_backupSelectedBtn->setEnabled(!m_busy);
    }
    if (m_statsLabel) {
        m_statsLabel->setText(hasSelection
                                  ? tr("共 %1 项 · 已选 %2 项")
                                        .arg(m_visibleCount)
                                        .arg(m_selectedNames.size())
                                  : tr("共 %1 项").arg(m_visibleCount));
    }
}

int RustInstanceContentPage::cardIndexAtGlobal(const QPoint &globalPos) const
{
    QWidget *w = QApplication::widgetAt(globalPos);
    while (w) {
        const int idx = m_cardWidgets.indexOf(w);
        if (idx >= 0)
            return idx;
        w = w->parentWidget();
    }
    return -1;
}

void RustInstanceContentPage::selectCardDuringDrag(int idx)
{
    if (idx < 0 || idx >= m_visibleEntries.size())
        return;
    const QString name = m_visibleEntries.at(idx).name;
    if (m_selectedNames.contains(name))
        return;
    setCardSelected(name, true, true);
    updateSelectionUi();
}

void RustInstanceContentPage::deselectCardDuringDrag(int idx)
{
    if (idx < 0 || idx >= m_visibleEntries.size())
        return;
    const QString name = m_visibleEntries.at(idx).name;
    if (!m_selectedNames.contains(name))
        return;
    setCardSelected(name, false, true);
    updateSelectionUi();
}

bool RustInstanceContentPage::eventFilter(QObject *watched, QEvent *event)
{
    QWidget *card = qobject_cast<QWidget *>(watched);
    if (!card)
        return QWidget::eventFilter(watched, event);

    const int idx = m_cardWidgets.indexOf(card);
    if (idx < 0 || idx >= m_visibleEntries.size())
        return QWidget::eventFilter(watched, event);

    if (event->type() == QEvent::MouseButtonPress) {
        auto *mouseEvent = static_cast<QMouseEvent *>(event);
        if (mouseEvent->button() == Qt::LeftButton) {
            m_dragPressPos = mouseEvent->globalPos();
            m_dragAnchorIdx = idx;
            m_dragLastHoverIdx = idx;
            m_dragMoved = false;
            if (!TouchScroll::isRightSelectionStart(card, mouseEvent->globalPos())) {
                // 手机端左侧只做轻点选中，拖动交给列表滚动
                m_dragSelectActive = false;
                return false;
            }
            m_dragSelectActive = true;
            card->grabMouse();
            return true;
        }
    }

    if (event->type() == QEvent::MouseMove) {
        auto *mouseEvent = static_cast<QMouseEvent *>(event);
        if (!m_dragSelectActive && m_dragAnchorIdx >= 0
            && (mouseEvent->buttons() & Qt::LeftButton)
            && (mouseEvent->globalPos() - m_dragPressPos).manhattanLength()
                   >= QApplication::startDragDistance()) {
            // 手机端左侧起手：拖动交给列表滚动，不算选中
            m_dragMoved = true;
            m_dragAnchorIdx = -1;
            m_dragLastHoverIdx = -1;
            return false;
        }
        if (m_dragSelectActive && (mouseEvent->buttons() & Qt::LeftButton)) {
            if (!m_dragMoved
                && (mouseEvent->globalPos() - m_dragPressPos).manhattanLength()
                       >= QApplication::startDragDistance()) {
                if (!TouchScroll::isRightSelectionStart(card, m_dragPressPos)) {
                    m_dragSelectActive = false;
                    m_dragMoved = true;
                    card->releaseMouse();
                    return true;
                }
                m_dragMoved = true;
                selectCardDuringDrag(m_dragAnchorIdx);
            }

            if (m_dragMoved) {
                const int hoverIdx = cardIndexAtGlobal(mouseEvent->globalPos());
                if (hoverIdx >= 0 && hoverIdx != m_dragLastHoverIdx) {
                    if (hoverIdx > m_dragLastHoverIdx) {
                        // 正向滑动：勾选滑过的可见卡片
                        for (int i = m_dragLastHoverIdx + 1; i <= hoverIdx; ++i) {
                            if (m_cardWidgets.at(i)->isVisible())
                                selectCardDuringDrag(i);
                        }
                    } else {
                        // 反向滑动：取消勾选滑过的可见卡片
                        for (int i = m_dragLastHoverIdx - 1; i >= hoverIdx; --i) {
                            if (m_cardWidgets.at(i)->isVisible())
                                deselectCardDuringDrag(i);
                        }
                    }
                    m_dragLastHoverIdx = hoverIdx;
                }
            }
            return true;
        }
    }

    if (event->type() == QEvent::MouseButtonRelease) {
        auto *mouseEvent = static_cast<QMouseEvent *>(event);
        if (!m_dragSelectActive && mouseEvent->button() == Qt::LeftButton
            && m_dragAnchorIdx >= 0 && m_dragAnchorIdx < m_visibleEntries.size()
            && !m_dragMoved) {
            // 手机端左侧轻点、或桌面端未拖动：切换这一张卡片的选中状态
            toggleCardSelection(m_visibleEntries.at(m_dragAnchorIdx).name);
            m_dragAnchorIdx = -1;
            m_dragLastHoverIdx = -1;
            return true;
        }
        if (m_dragSelectActive && mouseEvent->button() == Qt::LeftButton) {
            m_dragSelectActive = false;
            card->releaseMouse();
            if (!m_dragMoved && m_dragAnchorIdx >= 0
                && m_dragAnchorIdx < m_visibleEntries.size()) {
                toggleCardSelection(m_visibleEntries.at(m_dragAnchorIdx).name);
            }
            m_dragMoved = false;
            m_dragAnchorIdx = -1;
            m_dragLastHoverIdx = -1;
            return true;
        }
    }

    return QWidget::eventFilter(watched, event);
}

CardActionBar *RustInstanceContentPage::buildActionBar(QWidget *parent, const Entry &entry,
                                                       int buttonSize, int iconSize,
                                                       const QString &buttonObjectName,
                                                       const QString &roleProperty,
                                                       const QVariant &roleValue)
{
    auto *bar = new CardActionBar(parent);
    bar->setActionButtonStyle(buttonObjectName, roleProperty, roleValue);

    const QColor themeColor(ThemeManager::instance()->currentThemeColor());
    auto addBtn = [&](const QString &iconPath, const QString &tip,
                      const QColor &color) -> QPushButton * {
        QPushButton *btn = new QPushButton(parent);
        btn->setObjectName(buttonObjectName);
        if (!roleProperty.isEmpty())
            btn->setProperty(roleProperty.toLatin1().constData(), roleValue);
        btn->setFixedSize(buttonSize, buttonSize);
        btn->setToolTip(tip);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setIcon(IconHelper::loadColoredIcon(iconPath, color, iconSize));
        btn->setIconSize(QSize(iconSize, iconSize));
        bar->addAction(btn);
        return btn;
    };

    auto addSaveActions = [&]() {
        QPushButton *shortcutBtn = addBtn(QStringLiteral(":/Images/Icons/share.svg"),
                                          tr("发送快捷启动到桌面"), themeColor);
        connect(shortcutBtn, &QPushButton::clicked, this,
                [this, name = entry.name]() { createSaveShortcut(name); });
        QPushButton *backupBtn = addBtn(QStringLiteral(":/Images/Icons/restore_prev.svg"),
                                        tr("备份这个存档"), themeColor);
        connect(backupBtn, &QPushButton::clicked, this,
                [this, name = entry.name]() { backupWorlds({name}); });
    };

    auto addToggle = [&]() {
        if (!isDisableable() || entry.isDir)
            return;
        const bool enabled = entry.enabled;
        QPushButton *toggleBtn = addBtn(
            enabled ? QStringLiteral(":/Images/Icons/toggle_on.svg")
                    : QStringLiteral(":/Images/Icons/toggle_off.svg"),
            enabled ? tr("禁用") : tr("启用"),
            enabled ? QColor("#4CAF50") : QColor("#9E9E9E"));
        connect(toggleBtn, &QPushButton::clicked, this,
                [this, entry]() { toggleEntryEnabled(entry); });
    };

    auto addDetail = [&]() {
        QPushButton *detailBtn = addBtn(QStringLiteral(":/Images/Icons/list.svg"),
                                        tr("查看详情"), themeColor);
        connect(detailBtn, &QPushButton::clicked, this,
                [this, entry]() { showEntryDetails(entry); });
    };

    auto addFavorite = [&]() {
        QPushButton *favBtn = addBtn(QStringLiteral(":/Images/Icons/star.svg"), tr("收藏"),
                                     themeColor);
        favBtn->setProperty("localFavTag", entry.name);
        setFavoriteButtonVisual(
            favBtn, LocalFavoritesManager::instance()->isFavorite(instanceRoot(),
                                                                  resourceTypeName(), entry.name));
        connect(favBtn, &QPushButton::clicked, this, [this, entry]() { toggleFavorite(entry); });
    };

    auto addAskAi = [&]() {
        QPushButton *aiBtn = addBtn(QStringLiteral(":/Images/Icons/nav_ai.svg"), tr("问问AI"),
                                    themeColor);
        connect(aiBtn, &QPushButton::clicked, this,
                [this, entry]() { askAiAboutEntry(entry); });
    };

    auto addRename = [&]() {
        QPushButton *renameBtn = addBtn(QStringLiteral(":/Images/Icons/modify.svg"), tr("重命名"),
                                        themeColor);
        connect(renameBtn, &QPushButton::clicked, this, [this, entry]() { renameEntry(entry); });
    };

    auto addCopyPath = [&]() {
        QPushButton *copyBtn = addBtn(QStringLiteral(":/Images/Icons/copy.svg"), tr("复制路径"),
                                      themeColor);
        connect(copyBtn, &QPushButton::clicked, this,
                [this, entry]() { copyEntryPath(entry); });
    };

    auto addDelete = [&]() {
        QPushButton *deleteBtn = addBtn(QStringLiteral(":/Images/Icons/delete.svg"),
                                        m_kind == Saves ? tr("删除存档") : tr("删除"),
                                        QColor("#F44336"));
        connect(deleteBtn, &QPushButton::clicked, this,
                [this, entry]() { deleteEntry(entry); });
    };

    if (m_kind == Screenshots) {
        QPushButton *viewBtn = addBtn(QStringLiteral(":/Images/Icons/screenshot.svg"),
                                      tr("查看原图"), themeColor);
        connect(viewBtn, &QPushButton::clicked, this, [this, entry]() {
            const QString path = entryPath(entry);
            if (!path.isEmpty())
                QDesktopServices::openUrl(QUrl::fromLocalFile(path));
        });
    }

    QPushButton *openBtn = addBtn(QStringLiteral(":/Images/Icons/folder.svg"), tr("打开"),
                                  themeColor);
    connect(openBtn, &QPushButton::clicked, this, [this, entry]() { openEntry(entry); });

    if (m_kind == Saves) {
        addSaveActions();
        addDetail();
        addFavorite();
        addAskAi();
        addRename();
        addCopyPath();
        addDelete();
    } else {
        addToggle();
        addDetail();
        addDelete();
        addFavorite();
        addAskAi();
        addRename();
        addCopyPath();
    }

    bar->finish();
    return bar;
}

void RustInstanceContentPage::setFavoriteButtonVisual(QPushButton *btn, bool fav)
{
    if (!btn)
        return;
    const int iconSize = qMax(12, btn->iconSize().width());
    if (fav) {
        btn->setIcon(IconHelper::loadColoredIcon(QStringLiteral(":/Images/Icons/star.svg"),
                                                 QColor("#FFB300"), iconSize));
        btn->setToolTip(tr("取消收藏"));
    } else {
        btn->setIcon(IconHelper::loadColoredIcon(
            QStringLiteral(":/Images/Icons/star.svg"),
            ThemeManager::instance()->currentThemeColor(), iconSize));
        btn->setToolTip(tr("收藏"));
    }
}

void RustInstanceContentPage::refreshFavoriteButtons()
{
    const QString root = instanceRoot();
    if (root.isEmpty())
        return;
    for (QPushButton *btn : findChildren<QPushButton *>()) {
        const QVariant tag = btn->property("localFavTag");
        if (!tag.isValid() || tag.toString().isEmpty())
            continue;
        setFavoriteButtonVisual(
            btn, LocalFavoritesManager::instance()->isFavorite(root, resourceTypeName(),
                                                               tag.toString()));
    }
}

void RustInstanceContentPage::toggleFavorite(const Entry &entry)
{
    auto *manager = LocalFavoritesManager::instance();
    const QString root = instanceRoot();
    if (root.isEmpty())
        return;
    const bool fav = manager->isFavorite(root, resourceTypeName(), entry.name);
    LocalFavoriteEntry favorite;
    favorite.instancePath = root;
    favorite.resourceType = resourceTypeName();
    favorite.fileName = entry.name;
    favorite.displayName = entry.displayName;
    favorite.filePath = QDir::fromNativeSeparators(entryPath(entry));
    favorite.fileSize = entry.isDir ? 0 : entry.size;
    favorite.addedAt = QDateTime::currentMSecsSinceEpoch();
    manager->setFavorite(favorite, !fav);
}

void RustInstanceContentPage::askAiAboutEntry(const Entry &entry)
{
    ResourceReference ref;
    switch (m_kind) {
    case Saves:        ref.category = tr("本地存档"); break;
    case Mods:         ref.category = tr("本地模组"); break;
    case ResourcePacks: ref.category = tr("本地资源包"); break;
    case ShaderPacks:  ref.category = tr("本地光影包"); break;
    case DataPacks:    ref.category = tr("本地数据包"); break;
    case Screenshots:  ref.category = tr("本地截图"); break;
    }
    ref.name = entry.displayName;
    ref.path = entryPath(entry);
    ref.size = entry.isDir ? 0 : entry.size;
    QString instanceName = m_instanceId;
    if (HorizonAndroidApp::isAndroidRuntime()) {
        bool ok = false;
        const uint profile = m_instanceId.toUInt(&ok);
        if (ok)
            instanceName = QStringLiteral("Profile %1").arg(profile + 1);
    } else {
        const HorizonInstance instance =
            HorizonInstanceManager::instance()->instanceById(m_instanceId);
        if (!instance.name.isEmpty())
            instanceName = instance.name;
    }
    ref.extra = tr("Rust 版实例：%1").arg(instanceName);
    emit askAiRequested(ref);
}

void RustInstanceContentPage::copyEntryPath(const Entry &entry)
{
    const QString path = entryPath(entry);
    if (path.isEmpty())
        return;
    QApplication::clipboard()->setText(QDir::toNativeSeparators(path));
    NotificationManager::showSuccess(this, tr("已复制路径。"));
}

void RustInstanceContentPage::showEntryDetails(const Entry &entry)
{
    const QString path = entryPath(entry);
    if (path.isEmpty())
        return;

    QStringList lines;
    lines << tr("类型：%1").arg(entry.isDir ? tr("文件夹") : tr("文件"));
    if (!entry.isDir)
        lines << tr("大小：%1").arg(HorizonPaths::humanSize(entry.size));
    if (entry.modified.isValid()) {
        lines << tr("修改时间：%1").arg(
            entry.modified.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));
    }
    if (isDisableable() && !entry.isDir)
        lines << tr("状态：%1").arg(entry.enabled ? tr("已启用") : tr("已禁用"));
    lines << tr("位置：%1").arg(QDir::toNativeSeparators(path));

    AppMessageBox box(this);
    box.setWindowTitle(tr("详情"));
    box.setIcon(AppMessageBox::Information);
    box.setText(entry.displayName);
    box.setInformativeText(lines.join(QLatin1Char('\n')));
    QPushButton *copyBtn = box.addButton(tr("复制路径"), AppMessageBox::ActionRole);
    QPushButton *openBtn = box.addButton(tr("打开文件夹"), AppMessageBox::ActionRole);
    box.addButton(tr("关闭"), AppMessageBox::RejectRole);
    box.exec();

    if (box.clickedButton() == copyBtn) {
        QApplication::clipboard()->setText(QDir::toNativeSeparators(path));
        NotificationManager::showSuccess(this, tr("已复制路径。"));
    } else if (box.clickedButton() == openBtn) {
        openEntry(entry);
    }
}

void RustInstanceContentPage::toggleEntryEnabled(const Entry &entry)
{
    if (!isDisableable() || entry.isDir || m_busy)
        return;
    const QString path = entryPath(entry);
    if (path.isEmpty())
        return;
    const QString newPath = entry.enabled ? path + QStringLiteral(".disabled")
                                          : path.left(path.size() - 9);
    if (!QFile::rename(path, newPath)) {
        NotificationManager::showError(this, tr("没改成「%1」，文件可能正被游戏或其它程序占用。")
                                                   .arg(entry.displayName));
        return;
    }
    LocalFavoritesManager::instance()->renameFavorite(instanceRoot(), resourceTypeName(),
                                                      entry.name,
                                                      QFileInfo(newPath).fileName(), newPath);
    refresh();
    NotificationManager::showSuccess(
        this, entry.enabled ? tr("已禁用「%1」。").arg(entry.displayName)
                            : tr("已启用「%1」。").arg(entry.displayName));
    emit changed();
}

void RustInstanceContentPage::renameEntry(const Entry &entry)
{
    if (m_busy)
        return;
    if (m_kind == Saves && HorizonSession::instance()->isGameRunning()
        && HorizonSession::instance()->runningInstanceId() == m_instanceId) {
        NotificationManager::showInfo(this, tr("游戏正在运行，先退出游戏再改名。"));
        return;
    }

    const QString path = entryPath(entry);
    if (path.isEmpty())
        return;
    const QString realName = entry.enabled ? entry.name : entry.displayName;
    const QFileInfo realInfo(QFileInfo(path).absolutePath() + QLatin1Char('/') + realName);
    const QString oldBase = entry.isDir ? realName : realInfo.completeBaseName();

    bool ok = false;
    const QString newBase = AppInputDialog::getText(
        this, tr("重命名%1").arg(title()),
        entry.isDir ? tr("新的文件夹名") : tr("新的文件名（不含扩展名）"),
        QLineEdit::Normal, oldBase, &ok).trimmed();
    if (!ok || newBase.isEmpty() || newBase == oldBase)
        return;

    static const QString invalidChars = QStringLiteral("\\/:*?\"<>|");
    for (const QChar ch : newBase) {
        if (invalidChars.contains(ch)) {
            AppMessageBox::warning(this, tr("重命名%1").arg(title()),
                                   tr("名称不能包含 \\ / : * ? \" < > | 这些字符。"));
            return;
        }
    }

    QString newName;
    if (entry.isDir) {
        newName = newBase;
    } else {
        const QString suffix = realInfo.suffix();
        newName = newBase + (suffix.isEmpty() ? QString()
                                              : QLatin1Char('.') + suffix);
        if (!entry.enabled)
            newName += QStringLiteral(".disabled");
    }
    const QString newPath = realInfo.absolutePath() + QLatin1Char('/') + newName;
    if (QFileInfo::exists(newPath)) {
        AppMessageBox::warning(this, tr("重命名%1").arg(title()),
                               tr("同一目录下已经有「%1」了。").arg(newName));
        return;
    }
    const bool renamed = entry.isDir ? QDir().rename(path, newPath)
                                     : QFile::rename(path, newPath);
    if (!renamed) {
        AppMessageBox::warning(this, tr("重命名%1").arg(title()),
                               tr("重命名失败，文件可能正被游戏或其它程序占用。"));
        return;
    }

    LocalFavoritesManager::instance()->renameFavorite(instanceRoot(), resourceTypeName(),
                                                      entry.name, newName, newPath);
    refresh();
    NotificationManager::showSuccess(this, tr("已改名为「%1」。").arg(entryDisplayName(newName)));
    emit changed();
}

void RustInstanceContentPage::openEntry(const Entry &entry)
{
    const QString dir = targetDir();
    if (dir.isEmpty())
        return;
    const QString path = dir + QLatin1Char('/') + entry.name;
    const QString target = entry.isDir ? path : QFileInfo(path).absolutePath();
    QDesktopServices::openUrl(QUrl::fromLocalFile(target));
}

void RustInstanceContentPage::setBusy(bool busy)
{
    m_busy = busy;
    const bool enabled = !busy && !m_instanceId.isEmpty();
    if (m_importBtn)
        m_importBtn->setEnabled(enabled);
    if (m_backupAllBtn)
        m_backupAllBtn->setEnabled(enabled);
    if (m_refreshBtn)
        m_refreshBtn->setEnabled(!m_instanceId.isEmpty());
    if (m_installNewBtn)
        m_installNewBtn->setEnabled(!m_instanceId.isEmpty());
    updateSelectionUi();
}

void RustInstanceContentPage::importFiles()
{
    if (m_instanceId.isEmpty() || m_kind == Saves)
        return;
    if (m_kind == DataPacks && HorizonAndroidApp::isAndroidRuntime() && m_worldName.isEmpty()) {
        NotificationManager::showInfo(
            this, tr("先在游戏里创建一个存档世界，再回来导入数据包。"));
        return;
    }
    QString filter;
    switch (m_kind) {
    case Mods:
        filter = HorizonAndroidApp::isAndroidRuntime()
                     ? tr("Starling 模组包 (*.smod *.hmod);;所有文件 (*)")
                     : tr("模组文件 (*.jar *.zip);;所有文件 (*)");
        break;
    case ResourcePacks:
        filter = tr("资源包 (*.zip *.mcpack);;所有文件 (*)");
        break;
    case ShaderPacks:
        filter = tr("光影包 (*.zip);;所有文件 (*)");
        break;
    case DataPacks:
        filter = tr("数据包 (*.zip);;所有文件 (*)");
        break;
    case Screenshots:
        filter = tr("图片文件 (*.png *.jpg *.jpeg *.webp *.bmp);;所有文件 (*)");
        break;
    default:
        return;
    }
    const QStringList files = QFileDialog::getOpenFileNames(this, tr("选择要导入的文件"),
                                                            QString(), filter);
    if (!files.isEmpty())
        importPaths(files);
}

void RustInstanceContentPage::importPaths(const QStringList &paths)
{
    if (paths.isEmpty() || m_instanceId.isEmpty() || m_kind == Saves)
        return;
    if (m_kind == DataPacks && HorizonAndroidApp::isAndroidRuntime() && m_worldName.isEmpty())
        return;
    const QString dir = targetDir();
    if (!QDir().mkpath(dir)) {
        NotificationManager::showError(this, tr("建不了资源文件夹：%1").arg(dir));
        return;
    }

    int imported = 0;
    QString firstError;
    for (const QString &source : paths) {
        const QFileInfo info(source);
        if (!info.exists())
            continue;
        const QString target = dir + QLatin1Char('/') + info.fileName();
        if (QFileInfo::exists(target)) {
            const AppMessageBox::StandardButton reply = AppMessageBox::question(
                this, tr("文件已存在"),
                tr("「%1」已经存在，要覆盖它吗？").arg(info.fileName()),
                AppMessageBox::Yes | AppMessageBox::No, AppMessageBox::No);
            if (reply != AppMessageBox::Yes)
                continue;
        }
        QString error;
        if (copyRecursively(info.absoluteFilePath(), target, &error)) {
            ++imported;
        } else if (firstError.isEmpty()) {
            firstError = error;
        }
    }

    refresh();
    if (imported > 0) {
        NotificationManager::showSuccess(this, tr("已导入 %1 项。").arg(imported));
        emit changed();
    }
    if (!firstError.isEmpty())
        NotificationManager::showError(this, tr("有文件没导入成功：%1").arg(firstError));
}

void RustInstanceContentPage::deleteEntry(const Entry &entry)
{
    if (m_instanceId.isEmpty() || m_busy)
        return;
    if (m_kind == Saves && HorizonSession::instance()->isGameRunning()
        && HorizonSession::instance()->runningInstanceId() == m_instanceId) {
        NotificationManager::showInfo(this, tr("游戏正在运行，先退出游戏再删除存档。"));
        return;
    }
    const bool isSave = m_kind == Saves;
    const AppMessageBox::StandardButton reply = AppMessageBox::question(
        this, isSave ? tr("删除存档") : tr("删除内容"),
        isSave ? tr("确定删除存档「%1」吗？\n存档里的数据会一起删掉，不能恢复。")
                     .arg(entry.displayName)
               : tr("确定删除「%1」吗？\n删掉后不能恢复。").arg(entry.displayName),
        AppMessageBox::Yes | AppMessageBox::No, AppMessageBox::No);
    if (reply != AppMessageBox::Yes)
        return;

    const QString path = targetDir() + QLatin1Char('/') + entry.name;
    const bool ok = entry.isDir ? QDir(path).removeRecursively() : QFile::remove(path);
    refresh();
    if (ok)
        NotificationManager::showSuccess(this, tr("已删除「%1」。").arg(entry.displayName));
    else
        NotificationManager::showError(this, tr("没删掉「%1」，可能正被占用。").arg(entry.displayName));
    emit changed();
}

void RustInstanceContentPage::deleteSelected()
{
    if (m_instanceId.isEmpty() || m_busy)
        return;
    const QStringList names = selectedEntryNames();
    if (names.isEmpty())
        return;
    if (m_kind == Saves && HorizonSession::instance()->isGameRunning()
        && HorizonSession::instance()->runningInstanceId() == m_instanceId) {
        NotificationManager::showInfo(this, tr("游戏正在运行，先退出游戏再删除存档。"));
        return;
    }

    const bool isSave = m_kind == Saves;
    const AppMessageBox::StandardButton reply = AppMessageBox::question(
        this, isSave ? tr("批量删除存档") : tr("批量删除"),
        isSave ? tr("确定删除选中的 %1 个存档吗？\n存档里的数据会一起删掉，不能恢复。")
                     .arg(names.size())
               : tr("确定删除选中的 %1 项吗？\n删掉后不能恢复。").arg(names.size()),
        AppMessageBox::Yes | AppMessageBox::No, AppMessageBox::No);
    if (reply != AppMessageBox::Yes)
        return;

    const QString dir = targetDir();
    int okCount = 0;
    int failCount = 0;
    for (const QString &name : names) {
        const QString path = dir + QLatin1Char('/') + name;
        const bool ok = QFileInfo(path).isDir() ? QDir(path).removeRecursively()
                                                : QFile::remove(path);
        if (ok)
            ++okCount;
        else
            ++failCount;
    }

    clearSelection();
    refresh();
    if (okCount > 0)
        NotificationManager::showSuccess(this, tr("已删除 %1 项。").arg(okCount));
    if (failCount > 0)
        NotificationManager::showError(this, tr("有 %1 项没删掉，可能正被占用。").arg(failCount));
    emit changed();
}

void RustInstanceContentPage::backupSelected()
{
    if (m_kind != Saves)
        return;
    const QStringList worlds = selectedEntryNames();
    if (worlds.isEmpty())
        return;
    clearSelection();
    backupWorlds(worlds);
}

void RustInstanceContentPage::backupWorlds(const QStringList &worlds)
{
    if (m_instanceId.isEmpty() || worlds.isEmpty() || m_busy)
        return;
    if (HorizonSession::instance()->isGameRunning()
        && HorizonSession::instance()->runningInstanceId() == m_instanceId) {
        NotificationManager::showInfo(this, tr("游戏正在运行，先退出游戏再备份存档。"));
        return;
    }

    m_busy = true;
    setBusy(true);
    m_backupDone = 0;
    NotificationManager::showInfo(this, tr("正在备份 %1 个存档…").arg(worlds.size()));
    m_backupWatcher.setFuture(QtConcurrent::run(backupWorldsStatic, m_instanceId, worlds,
                                                &m_backupDone));
}

void RustInstanceContentPage::createSaveShortcut(const QString &saveName)
{
    if (m_instanceId.isEmpty() || saveName.isEmpty())
        return;

    const HorizonInstance instance =
        HorizonInstanceManager::instance()->instanceById(m_instanceId);
    const QString instanceName = instance.name.isEmpty() ? m_instanceId : instance.name;
    QString message;
    if (QuickLaunchManager::createRustSaveShortcut(
            m_instanceId, instanceName, HorizonPaths::instanceDir(m_instanceId), saveName,
            QPixmap(), &message)) {
        if (QuickLaunchManager::usesHomeScreenShortcuts()) {
            AppMessageBox::information(
                this, tr("已发送到桌面"),
                tr("请在系统弹窗中点「添加」，手机桌面就会出现「%1」，点它直接启动 Rust 版并进入这个存档。")
                    .arg(saveName));
        } else {
            AppMessageBox::information(
                this, tr("已发送到桌面"),
                tr("桌面已生成「%1」快捷启动文件，双击它就会启动 Rust 版并直接进入这个存档。")
                    .arg(saveName));
        }
    } else {
        AppMessageBox::warning(this, tr("发送失败"), message);
    }
}

void RustInstanceContentPage::onBackupFinished()
{
    const QString error = m_backupWatcher.result();
    setBusy(false);
    if (error.isEmpty())
        NotificationManager::showSuccess(this, tr("已备份 %1 个存档。").arg(m_backupDone));
    else
        NotificationManager::showError(
            this, tr("备份了 %1 个存档，下面这些没成功：\n%2").arg(m_backupDone).arg(error));
    emit changed();
}
