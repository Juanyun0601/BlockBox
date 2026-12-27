/**
 * @file   InstanceSelectPage.cpp
 * @brief  实例选择页面实现
 * @author BlockBox Team
 * @date   2026-05-10
 */
#include "InstanceSelectPage.h"
#include "components/CardHoverReveal.h"
#include "components/CardMetaLabel.h"
#include "components/InstanceGroupHeader.h"

#include <algorithm>

#include <QApplication>
#include <QCache>
#include <QClipboard>
#include <QCollator>
#include <QComboBox>
#include <QDesktopServices>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QFile>
#include <QFileDialog>
#include "components/MasonryContentCard.h"
#include "../layouts/MasonryLayout.h"
#include <QFrame>
#include <QIcon>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QMenu>
#include "components/AppMessageBox.h"
#include <QPainter>
#include <QPainterPath>
#include <QStackedWidget>
#include <QUrl>

#include "components/NotificationManager.h"
#include <QPixmap>
#include <QProgressBar>
#include <QScrollBar>
#include <QTimer>


#include "utils/GameLauncher.h"
#include "utils/IconHelper.h"
#include "utils/SettingsManager.h"
#include "utils/ThemeManager.h"

namespace {
const char kGroupModeKey[] = "instance_select/groupMode";

// 实例文件夹路径的比较键：统一为绝对路径，Windows 下忽略大小写
QString normalizedFolderKey(const QString &path)
{
    const QString key = QDir(path).absolutePath();
#ifdef Q_OS_WIN
    return key.toLower();
#else
    return key;
#endif
}

// 实例名 / 版本号里数字很多，按自然顺序排（1.9 在 1.10 前、1.21 在 1.21.11 前）
bool naturalLess(const QString &a, const QString &b)
{
    return InstanceGroupHeader::naturalLess(a, b);
}
} // namespace

InstanceSelectPage::InstanceSelectPage(QWidget *parent) : QWidget(parent)
{
    initUI();
    initLauncher();

    connect(&m_sizeWatcher, &QFutureWatcher<QMap<QString, qint64>>::finished,
            this, &InstanceSelectPage::onAsyncSizesCalculated);
}

InstanceSelectPage::~InstanceSelectPage()
{
}

void InstanceSelectPage::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (!m_instancesLoaded)
    {
        m_instancesLoaded = true;
        loadInstances();
        updateInstanceList();
    }
}

void InstanceSelectPage::reloadFolders()
{
    // 迁移向导 / 外部工具刚往设置里加了实例文件夹：重新拉取全部实例
    m_instancesLoaded = true;
    m_folderInstancesMap.clear();
    m_folderLastModifiedMap.clear();
    loadInstances();
    updateInstanceList();
}

void InstanceSelectPage::initUI()
{
    m_mainLayout = new QHBoxLayout(this);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);
    m_mainLayout->setSpacing(0);

    initRightMainBar();

    QWidget *rightWidget = new QWidget();
    rightWidget->setLayout(m_rightLayout);
    rightWidget->setMinimumWidth(600);

    m_mainLayout->addWidget(rightWidget, 1);
    m_mainLayout->setStretchFactor(rightWidget, 1);
}

void InstanceSelectPage::initRightMainBar()
{
    m_rightLayout = new QVBoxLayout();
    m_rightLayout->setContentsMargins(10, 10, 10, 10);
    m_rightLayout->setSpacing(10);

    // Top section
    m_topLayout = new QHBoxLayout();
    m_topLayout->setContentsMargins(0, 0, 0, 10);
    m_topLayout->setSpacing(10);

    m_viewSwitch = new ContentViewSwitch(this);
    m_viewSwitch->setViewMode(ContentViewSwitch::loadPersisted("instance_select", ContentViewSwitch::List));
    m_viewMode = static_cast<int>(m_viewSwitch->viewMode());
    connect(m_viewSwitch, &ContentViewSwitch::viewModeChanged,
            this, &InstanceSelectPage::onViewModeChanged);
    m_topLayout->addWidget(m_viewSwitch);

    // 分组方式：不分组 / 按加载器 / 按游戏版本 / 按实例目录
    m_groupCombo = new QComboBox(this);
    m_groupCombo->setObjectName("instanceGroupCombo");
    m_groupCombo->setFixedHeight(34);
    m_groupCombo->setMinimumWidth(112);
    m_groupCombo->setToolTip(tr("按加载器、游戏版本或实例目录给实例分组"));
    m_groupCombo->addItem(tr("不分组"), GroupNone);
    m_groupCombo->addItem(tr("按加载器"), GroupLoader);
    m_groupCombo->addItem(tr("按游戏版本"), GroupVersion);
    m_groupCombo->addItem(tr("按实例目录"), GroupFolder);
    const int savedGroupMode = SettingsManager::instance()
        ->getProperty(kGroupModeKey, static_cast<int>(GroupLoader)).toInt();
    m_groupMode = (savedGroupMode >= GroupNone && savedGroupMode <= GroupFolder)
        ? static_cast<GroupMode>(savedGroupMode) : GroupLoader;
    for (int i = 0; i < m_groupCombo->count(); ++i) {
        if (m_groupCombo->itemData(i).toInt() == static_cast<int>(m_groupMode)) {
            m_groupCombo->setCurrentIndex(i);
            break;
        }
    }
    connect(m_groupCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &InstanceSelectPage::onGroupModeChanged);
    // 分组头只用于列表视图，瀑布流仍保持原有的卡片排布
    m_groupCombo->setVisible(m_viewMode == ContentViewSwitch::List);
    m_topLayout->addWidget(m_groupCombo);

    m_topLayout->addStretch();
    
    // Action buttons
    QPushButton *bindFolderBtn = new QPushButton(tr("绑定实例文件夹"));
    bindFolderBtn->setObjectName("instanceBindFolderBtn");
    bindFolderBtn->setCursor(Qt::PointingHandCursor);
    bindFolderBtn->setToolTip(tr("把已有的 Minecraft 文件夹加入实例列表"));
    m_topLayout->addWidget(bindFolderBtn);

    m_installNewInstanceBtn = new QPushButton(tr("安装新实例"));
    m_installNewInstanceBtn->setObjectName("instanceActionBtn");
    m_downloadModpackBtn = new QPushButton(tr("下载整合包"));
    m_downloadModpackBtn->setObjectName("instanceActionBtn");
    m_importModpackBtn = new QPushButton(tr("导入整合包"));
    m_importModpackBtn->setObjectName("instanceActionBtn");
    
    m_topLayout->addWidget(m_installNewInstanceBtn);
    m_topLayout->addWidget(m_downloadModpackBtn);
    m_topLayout->addWidget(m_importModpackBtn);
    
    m_rightLayout->addLayout(m_topLayout);
    
    // Separator between top section and instance list
    QFrame *separator = new QFrame();
    separator->setObjectName("instanceListSeparator");
    separator->setFrameShape(QFrame::HLine);
    separator->setFrameShadow(QFrame::Sunken);
    m_rightLayout->addWidget(separator);
    
    // Instance list area
    m_instanceScrollArea = new QScrollArea();
    m_instanceScrollArea->setObjectName("instanceScrollArea");
    m_instanceScrollArea->setWidgetResizable(true);
    
    m_instanceContainer = new QWidget();
    m_instanceContainer->setObjectName("instanceContainer");
    
    // Create list widget for instance cards
    m_instanceListWidget = new QListWidget();
    m_instanceListWidget->setObjectName("instanceListWidget");
    m_instanceListWidget->setProperty("flatContainer", true);
    m_instanceListWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    m_instanceListWidget->setAlternatingRowColors(false);
    // 分组标题与实例卡片高度不同，不能开启等高校验
    m_instanceListWidget->setUniformItemSizes(false);
    m_instanceListWidget->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_instanceListWidget->setMovement(QListView::Static);
    m_instanceListWidget->setViewMode(QListView::ListMode);
    m_instanceListWidget->setIconSize(QSize(64, 64));
    m_instanceListWidget->setSpacing(4);
    
    // 瀑布流容器（页 1）
    m_masonryContainer = new QWidget();
    m_masonryContainer->setObjectName("instanceMasonryContainer");
    m_masonryLayout = new MasonryLayout(m_masonryContainer, 0, 12, 12);
    m_masonryLayout->setContentsMargins(0, 0, 0, 0);

    // 双视图：页0=列表式 QListWidget，页1=瀑布流
    m_viewStack = new QStackedWidget();
    m_viewStack->addWidget(m_instanceListWidget);
    m_viewStack->addWidget(m_masonryContainer);
    m_viewStack->setCurrentIndex(m_viewMode == ContentViewSwitch::Masonry ? 1 : 0);

    QVBoxLayout *scrollLayout = new QVBoxLayout(m_instanceContainer);
    scrollLayout->setContentsMargins(0, 0, 0, 0);
    scrollLayout->addWidget(m_viewStack);
    
    m_instanceScrollArea->setWidget(m_instanceContainer);
    m_rightLayout->addWidget(m_instanceScrollArea);
    
    // Connect signals and slots
    connect(m_instanceListWidget, &QListWidget::itemClicked, this, &InstanceSelectPage::onInstanceItemClicked);
    m_instanceListWidget->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_instanceListWidget, &QListWidget::customContextMenuRequested, this, &InstanceSelectPage::onInstanceContextMenu);
    connect(bindFolderBtn, &QPushButton::clicked, this, &InstanceSelectPage::onBindInstanceFolderClicked);
    connect(m_installNewInstanceBtn, &QPushButton::clicked, this, &InstanceSelectPage::onInstallNewInstanceClicked);
    connect(m_downloadModpackBtn, &QPushButton::clicked, this, &InstanceSelectPage::onDownloadModpackClicked);
    connect(m_importModpackBtn, &QPushButton::clicked, this, &InstanceSelectPage::onImportModpackClicked);
}

QString InstanceSelectPage::folderDisplayName(const QString &path)
{
    QString name = QDir(path).dirName();
    // 如果是 .minecraft 文件夹，使用父目录名称作为显示名
    if (name == QStringLiteral(".minecraft")) {
        QDir parentDir(path);
        if (parentDir.cdUp())
            name = parentDir.dirName();
    }
    return name;
}

InstanceInfo InstanceSelectPage::getInstanceInfo(const QFileInfo &instanceInfo)
{
    QString instancePath = instanceInfo.absoluteFilePath();
    
    // 检查缓存
    InstanceInfo *cachedInfo = m_instanceInfoCache[instancePath];
    QFile versionJsonFile(instancePath + "/" + instanceInfo.fileName() + ".json");
    
    // 如果缓存存在且文件未修改，返回缓存的信息
    if (cachedInfo && versionJsonFile.exists()) {
        QFileInfo fileInfo(versionJsonFile.fileName());
        QDateTime fileModified = fileInfo.lastModified();
        if (fileModified <= cachedInfo->lastModified) {
            return *cachedInfo;
        }
    }
    
    // 缓存不存在或文件已修改，重新读取
    InstanceInfo info;
    info.loaderType = tr("未知");
    info.versionType = tr("未知");
    info.versionNumber = instanceInfo.fileName();
    info.lastModified = QDateTime::currentDateTime();
    
    if (versionJsonFile.open(QIODevice::ReadOnly)) {
        QByteArray jsonData = versionJsonFile.readAll();
        QJsonParseError parseError;
        QJsonDocument jsonDoc = QJsonDocument::fromJson(jsonData, &parseError);
        
        if (parseError.error == QJsonParseError::NoError) {
            QJsonObject rootObj = jsonDoc.object();
            
            // Get version type
            if (rootObj.contains("type")) {
                QString type = rootObj["type"].toString();
                if (type == "release") {
                    info.versionType = tr("正式版");
                } else if (type == "snapshot") {
                    info.versionType = tr("快照版");
                } else {
                    info.versionType = type;
                }
            }
            
            // Check for loader type (Fabric, Forge, etc.)
            // 先看 JSON 标记字段（兼容旧版安装器），再按 mainClass 与库坐标推断：
            // 官方合并式版本（无 inheritsFrom，mainClass 为 Knot 等）与
            // inheritsFrom 继承式版本都靠这条路径识别
            const QString mainClass = rootObj.value("mainClass").toString();
            bool hasFabric = rootObj.contains("fabricLoader")
                             || mainClass.contains("fabricmc", Qt::CaseInsensitive);
            bool hasQuilt = rootObj.contains("quiltLoader")
                            || mainClass.contains("quiltmc", Qt::CaseInsensitive);
            bool hasNeoForge = false;
            bool hasForge = rootObj.contains("forge");
            for (const QJsonValue &libVal : rootObj.value("libraries").toArray()) {
                const QString libName = libVal.toObject().value("name").toString();
                if (libName.startsWith("net.fabricmc:")) hasFabric = true;
                else if (libName.startsWith("org.quiltmc:")) hasQuilt = true;
                else if (libName.startsWith("net.neoforged:")) hasNeoForge = true;
                else if (libName.startsWith("net.minecraftforge:")) hasForge = true;
            }

            if (hasFabric) {
                info.loaderType = tr("Fabric");
            } else if (hasQuilt) {
                info.loaderType = tr("Quilt");
            } else if (hasNeoForge) {
                info.loaderType = tr("NeoForge");
            } else if (hasForge) {
                info.loaderType = tr("Forge");
            } else {
                info.loaderType = tr("原版");
            }
            
            // Get actual version number if available
            // Prefer inheritsFrom/clientVersion for clean MC version display
            // (id field for modded instances includes loader info, e.g. "1.20.1-forge-47.2.0")
            if (rootObj.contains("inheritsFrom")) {
                info.versionNumber = rootObj["inheritsFrom"].toString();
            } else if (rootObj.contains("clientVersion")) {
                info.versionNumber = rootObj["clientVersion"].toString();
            } else if (rootObj.contains("id")) {
                info.versionNumber = rootObj["id"].toString();
            }
        }
        
        versionJsonFile.close();
    }
    
    // 延迟计算文件夹大小（异步），避免主线程阻塞
    info.sizeBytes = -1; // -1 表示正在计算中
    
    // 读取自定义实例名称与图标（实例设置中可修改）
    SettingsManager *settings = SettingsManager::instance();
    info.displayName = settings->getProperty("instance/" + instancePath + "/displayName").toString();
    info.iconPath = settings->getProperty("instance/" + instancePath + "/iconPath").toString();
    if (!info.iconPath.isEmpty() && !QFile::exists(info.iconPath))
        info.iconPath.clear();
    
    // 读取 lastPlayed：使用版本JSON文件的最后修改时间作为代理
    QFileInfo jsonFileInfo(instancePath + "/" + instanceInfo.fileName() + ".json");
    info.lastPlayed = jsonFileInfo.lastModified();
    
    // 更新缓存，增大缓存预算避免过早淘汰
    m_instanceInfoCache.insert(instancePath, new InstanceInfo(info), 10000);
    
    return info;
}

void InstanceSelectPage::loadInstances()
{
    m_instances.clear();
    m_instanceFolderPaths.clear();
    m_folderDisplayNames.clear();
    m_folderOrder.clear();

    auto scanFolder = [this](const QString &folderPath) {
        QList<QFileInfo> result;
        QDir instancesDir(folderPath + "/versions");
        if (!instancesDir.exists())
            return result;

        // 只遍历一级目录，不遍历嵌套子目录
        QDirIterator it(instancesDir.path(), QDir::Dirs | QDir::NoDotAndDotDot,
                        QDirIterator::NoIteratorFlags);
        while (it.hasNext()) {
            const QString instancePath = it.next();
            QFileInfo instanceInfo(instancePath);
            const QString instanceName = instanceInfo.fileName();

            // 排除常见的非实例目录
            if (instanceName.startsWith(".") || // 隐藏目录
                instanceName == "assets" || // 资源目录
                instanceName == "libraries" || // 库目录
                instanceName == "logs" || // 日志目录
                instanceName == "crash-reports" || // 崩溃报告目录
                instanceName == "saves" || // 存档目录
                instanceName == "mods" || // 模组目录
                instanceName == "config" || // 配置目录
                instanceName == "resourcepacks") { // 资源包目录
                continue;
            }

            // Check if this is a valid Minecraft instance
            // 参考 HMCL 做法：只需 JSON 文件存在即可识别为实例
            // Forge 等加载器通过 inheritsFrom 继承原版 jar，不需要单独 jar 文件
            bool isValidInstance = false;
            QFile versionJsonFile(instancePath + "/" + instanceName + ".json");

            if (versionJsonFile.exists())
            {
                isValidInstance = true;
            }
            else
            {
                // 回退：版本隔离时，JSON 文件名可能与目录名不同
                // 扫描目录中的 .json 文件，检查是否包含有效的 "id" 字段
                QDirIterator jsonIt(instancePath, {"*.json"}, QDir::Files, QDirIterator::NoIteratorFlags);
                while (jsonIt.hasNext())
                {
                    jsonIt.next();
                    QFile fallbackFile(jsonIt.filePath());
                    if (fallbackFile.open(QIODevice::ReadOnly))
                    {
                        QByteArray data = fallbackFile.readAll();
                        fallbackFile.close();

                        QJsonParseError parseError;
                        QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);
                        if (parseError.error == QJsonParseError::NoError && doc.isObject())
                        {
                            QJsonObject obj = doc.object();
                            if (obj.contains("id") && obj["id"].isString() && !obj["id"].toString().isEmpty())
                            {
                                isValidInstance = true;
                                break;
                            }
                        }
                    }
                }
            }

            if (isValidInstance)
                result.append(instanceInfo);
        }
        return result;
    };

    QList<InstanceFolderInfo> folders = SettingsManager::instance()->getInstanceFolders();
    if (folders.isEmpty()) {
        // 未配置实例文件夹时的兜底：移动端用应用数据目录，桌面端跟随启动器目录
        const QString defaultPath = SettingsManager::defaultInstanceFolderPath();
        QDir(defaultPath).mkpath(".");
        SettingsManager::instance()->addInstanceFolder(tr("默认 .minecraft"), defaultPath, true);
        InstanceFolderInfo info;
        info.name = tr("默认 .minecraft");
        info.path = defaultPath;
        info.isDefault = true;
        folders.append(info);
    }

    QSet<QString> seenFolders;
    QSet<QString> seenInstances;
    for (const InstanceFolderInfo &folder : folders) {
        const QString folderPath = QDir(folder.path).absolutePath();
        const QString key = normalizedFolderKey(folderPath);
        if (seenFolders.contains(key))
            continue;
        seenFolders.insert(key);

        // 按设置里的顺序分组；没填名字时退回目录名（.minecraft 用父目录名）
        m_folderOrder.append(folderPath);
        m_folderDisplayNames.insert(folderPath, folder.name.trimmed().isEmpty()
            ? folderDisplayName(folderPath) : folder.name.trimmed());

        QDir instancesDir(folderPath + "/versions");
        if (!instancesDir.exists()) {
            m_folderInstancesMap[folderPath] = QList<QFileInfo>();
            m_folderLastModifiedMap[folderPath] = QDateTime();
            continue;
        }

        const QDateTime folderModified = QFileInfo(instancesDir.path()).lastModified();
        QList<QFileInfo> instances;
        if (m_folderInstancesMap.contains(folderPath)
            && m_folderLastModifiedMap.value(folderPath) == folderModified) {
            instances = m_folderInstancesMap.value(folderPath);
        } else {
            instances = scanFolder(folderPath);
            m_folderInstancesMap[folderPath] = instances;
            m_folderLastModifiedMap[folderPath] = folderModified;
        }

        // 同一个实例被多个目录包含时只显示一次（先绑定的目录优先）
        for (const QFileInfo &instanceInfo : instances) {
            const QString instancePath = instanceInfo.absoluteFilePath();
            if (seenInstances.contains(instancePath))
                continue;
            seenInstances.insert(instancePath);
            m_instances.append(instanceInfo);
            m_instanceFolderPaths.insert(instancePath, folderPath);
        }
    }
}

void InstanceSelectPage::rebuildInstanceCards()
{
    m_instanceSizeLabels.clear();
    m_instanceListWidget->clear();
    // 清空瀑布流容器
    while (QLayoutItem *item = m_masonryLayout->takeAt(0))
        delete item;

    // 按加载器 / 游戏版本分组
    if (m_groupMode == GroupNone) {
        for (const QFileInfo &instanceInfo : m_instances) {
            addInstanceCard(instanceInfo, m_instanceListWidget);
            if (m_viewMode == ContentViewSwitch::Masonry)
                addMasonryInstanceCard(instanceInfo);
        }
        startAsyncSizeCalculation();
        return;
    }

    struct GroupEntry {
        QFileInfo fileInfo;
        InstanceInfo info;
    };
    QMap<QString, QList<GroupEntry>> groups;
    QMap<QString, QString> groupTitles;
    for (const QFileInfo &instanceInfo : m_instances) {
        const InstanceInfo info = getInstanceInfo(instanceInfo);
        QString label;
        QString groupKey;
        if (m_groupMode == GroupLoader) {
            label = info.loaderType.isEmpty() ? tr("未知") : info.loaderType;
            groupKey = QStringLiteral("loader:") + label;
        } else if (m_groupMode == GroupVersion) {
            label = info.versionNumber.isEmpty() ? tr("未知版本") : info.versionNumber;
            groupKey = QStringLiteral("version:") + label;
        } else {
            const QString folderPath = m_instanceFolderPaths.value(instanceInfo.absoluteFilePath());
            label = m_folderDisplayNames.value(folderPath);
            if (label.isEmpty())
                label = folderPath.isEmpty() ? tr("未知") : folderDisplayName(folderPath);
            groupKey = QStringLiteral("folder:") + folderPath;
        }
        groupTitles.insert(groupKey, label);
        groups[groupKey].append({instanceInfo, info});
    }

    QStringList groupKeys = groups.keys();
    const bool byVersion = (m_groupMode == GroupVersion);
    const bool byFolder = (m_groupMode == GroupFolder);
    const QString vanillaLabel = tr("原版");
    const QString unknownLoader = tr("未知");
    const QString unknownVersion = tr("未知版本");
    std::sort(groupKeys.begin(), groupKeys.end(), [&](const QString &a, const QString &b) {
        if (byFolder) {
            // 实例目录按设置里的绑定顺序排列，没记录到的放最后
            const int leftOrder = m_folderOrder.indexOf(a.mid(7));
            const int rightOrder = m_folderOrder.indexOf(b.mid(7));
            if (leftOrder != rightOrder) {
                if (leftOrder < 0)
                    return false;
                if (rightOrder < 0)
                    return true;
                return leftOrder < rightOrder;
            }
            return naturalLess(groupTitles.value(a), groupTitles.value(b));
        }

        const QString left = a.section(':', 1);
        const QString right = b.section(':', 1);
        if (byVersion) {
            // 认不出版本的放最后，其余按 1.12.2 → 1.16.1 的自然顺序排
            const bool leftUnknown = (left == unknownVersion);
            const bool rightUnknown = (right == unknownVersion);
            if (leftUnknown != rightUnknown)
                return !leftUnknown;
        } else {
            // 原版在前，未知在后；Fabric / Forge / NeoForge 等按名称自然排
            const bool leftVanilla = (left == vanillaLabel);
            const bool rightVanilla = (right == vanillaLabel);
            if (leftVanilla != rightVanilla)
                return leftVanilla;
            const bool leftUnknown = (left == unknownLoader);
            const bool rightUnknown = (right == unknownLoader);
            if (leftUnknown != rightUnknown)
                return !leftUnknown;
        }
        return naturalLess(left, right);
    });

    for (const QString &groupKey : groupKeys) {
        QList<GroupEntry> &entries = groups[groupKey];
        std::sort(entries.begin(), entries.end(), [](const GroupEntry &a, const GroupEntry &b) {
            const QString nameA = a.info.displayName.isEmpty()
                ? a.fileInfo.fileName() : a.info.displayName;
            const QString nameB = b.info.displayName.isEmpty()
                ? b.fileInfo.fileName() : b.info.displayName;
            if (nameA.compare(nameB, Qt::CaseInsensitive) == 0)
                return naturalLess(a.fileInfo.fileName(), b.fileInfo.fileName());
            return naturalLess(nameA, nameB);
        });

        const QString title = groupTitles.value(groupKey);
        addInstanceGroupHeader(groupKey, title, entries.size());
        if (m_collapsedGroups.contains(groupKey))
            continue;

        for (const GroupEntry &entry : entries) {
            addInstanceCard(entry.fileInfo, m_instanceListWidget);
            if (m_viewMode == ContentViewSwitch::Masonry)
                addMasonryInstanceCard(entry.fileInfo);
        }
    }
    startAsyncSizeCalculation();
}

/* 分组标题：折叠箭头 + 分组名 + 数量胶囊，点击整行收起 / 展开 */
void InstanceSelectPage::addInstanceGroupHeader(const QString &groupKey,
                                                const QString &title, int count)
{
    const bool collapsed = m_collapsedGroups.contains(groupKey);
    InstanceGroupHeader::add(m_instanceListWidget, groupKey, title, count, collapsed,
                             [this, groupKey]() {
        // 列表重建会删掉当前按钮，延后到本次点击事件结束后再重建，避免在信号栈里销毁发送者
        QTimer::singleShot(0, this, [this, groupKey]() {
            const int scrollPos = m_instanceListWidget->verticalScrollBar()->value();
            if (m_collapsedGroups.contains(groupKey))
                m_collapsedGroups.remove(groupKey);
            else
                m_collapsedGroups.insert(groupKey);
            updateInstanceList();
            m_instanceListWidget->verticalScrollBar()->setValue(scrollPos);
        });
    }, tr("展开分组"), tr("收起分组"));
}

void InstanceSelectPage::onGroupModeChanged(int index)
{
    if (!m_groupCombo || index < 0)
        return;
    const int mode = m_groupCombo->itemData(index).toInt();
    if (mode < GroupNone || mode > GroupFolder)
        return;
    m_groupMode = static_cast<GroupMode>(mode);
    SettingsManager::instance()->setProperty(kGroupModeKey, mode);
    updateInstanceList();
}

/* 瀑布流实例卡片（contentCard 样式） */
QWidget *InstanceSelectPage::buildMasonryInstanceCard(const QFileInfo &instanceInfo, QWidget *parent)
{
    InstanceInfo data = getInstanceInfo(instanceInfo);

    // loaderType 色板（与列表卡一致）
    QColor loaderColor = (data.loaderType == "Forge") ? QColor("#4CAF50") :
                         (data.loaderType == "Fabric") ? QColor("#FF9800") :
                         (data.loaderType == "Quilt") ? QColor("#9C27B0") :
                         (data.loaderType == "NeoForge") ? QColor("#E91E63") : QColor("#9E9E9E");
    QColor c1 = loaderColor;
    QColor c2 = loaderColor.darker(130);
    // 浅色模式偏亮 / 深色模式偏暗（banner 兜底色与字母徽标同取这对色）
    MasonryContentCard::shapePairForTheme(c1, c2);

    const int bannerH = 96;
    const int kCardW = 260;

    // 自定义图标：居中徽标与 banner 底色共用（banner 优先取图标同色系渐变）
    QPixmap iconPm;
    if (!data.iconPath.isEmpty() && QFile::exists(data.iconPath))
        iconPm = QPixmap(data.iconPath);
    QColor banner1 = c1, banner2 = c2;   // 拿不到图标 → 加载器色
    MasonryContentCard::paletteForIcon(iconPm, banner1, banner2);

    auto *card = new QWidget(parent);
    card->setObjectName("contentCard");
    card->setProperty("flatCard", true);
    card->setFixedWidth(kCardW);
    card->setCursor(Qt::PointingHandCursor);
    MasonryContentCard::applyShadow(card);

    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(1, 1, 1, 1);   // banner 内缩，露出卡片边框
    cardLayout->setSpacing(0);

    auto *banner = new QLabel(card);
    banner->setObjectName("contentCardBanner");
    banner->setFixedHeight(bannerH);
    banner->setPixmap(MasonryContentCard::makeBannerPixmap(banner1, banner2, kCardW - 2, bannerH));
    cardLayout->addWidget(banner);

    // 徽标：实例卡没有封面 → 图标/首字母在封面区正中放大（四周留空）
    auto *logo = new QLabel(banner);
    logo->setObjectName("contentCardLogo");
    logo->setAlignment(Qt::AlignCenter);
    const int badgeSize = MasonryContentCard::logoSizeFor(true, bannerH);
    if (!iconPm.isNull())
    {
        // 垫成正方形后交给 placeLogo 的 scaledContents，避免非方图被拉伸
        QPixmap badge(badgeSize, badgeSize);
        badge.fill(Qt::transparent);
        const QPixmap glyph = iconPm.scaled(badgeSize, badgeSize, Qt::KeepAspectRatio,
                                            Qt::SmoothTransformation);
        QPainter painter(&badge);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        painter.drawPixmap((badgeSize - glyph.width()) / 2,
                           (badgeSize - glyph.height()) / 2, glyph);
        painter.end();
        logo->setPixmap(badge);
    }
    else
    {
        const QString letter = data.loaderType.isEmpty() ? QStringLiteral("?")
                               : data.loaderType.left(1).toUpper();
        logo->setPixmap(MasonryContentCard::makeLogoPixmap(c1, c2, letter, badgeSize));
    }
    MasonryContentCard::placeLogo(logo, true, kCardW - 2, bannerH);
    logo->raise();

    auto *body = new QWidget(card);
    auto *bv = new QVBoxLayout(body);
    bv->setContentsMargins(12, 12, 12, 10);
    bv->setSpacing(6);

    const QString displayName = data.displayName.isEmpty()
        ? instanceInfo.fileName() : data.displayName;
    auto *nameLabel = new QLabel(displayName, body);
    nameLabel->setObjectName("contentCardName");
    bv->addWidget(nameLabel);

    // chips：版本 / 加载器 / 大小
    auto *chipsWidget = new QWidget(body);
    auto *chipsLayout = new QHBoxLayout(chipsWidget);
    chipsLayout->setContentsMargins(0, 0, 0, 0);
    chipsLayout->setSpacing(12);
    auto addChip = [&](const QString &iconPath, const QString &text) {
        if (text.trimmed().isEmpty())
            return;
        chipsLayout->addWidget(
            CardMetaLabel::makeMasonryChip(iconPath, text, chipsWidget));
    };
    addChip(CardMetaIcons::version(), data.versionNumber);
    addChip(CardMetaIcons::loader(), data.loaderType);
    auto *sizeChip = CardMetaLabel::makeMasonryChip(CardMetaIcons::size(),
                                                    tr("计算中..."), chipsWidget);
    if (data.sizeBytes < 0)
    {
        sizeChip->setText(tr("计算中..."));
        m_instanceSizeLabels[instanceInfo.absoluteFilePath()] = sizeChip;
    }
    else if (data.sizeBytes >= 1024 * 1024)
        sizeChip->setText(QString("%1 MB").arg(data.sizeBytes / (1024 * 1024)));
    else if (data.sizeBytes >= 1024)
        sizeChip->setText(QString("%1 KB").arg(data.sizeBytes / 1024));
    else
        sizeChip->setText(QString("%1 B").arg(data.sizeBytes));
    chipsLayout->addWidget(sizeChip);
    chipsLayout->addStretch();
    bv->addWidget(chipsWidget);

    // 上次游玩
    auto *metaLabel = new QLabel(body);
    metaLabel->setObjectName("contentCardDesc");
    QString lastPlayedStr = data.lastPlayed.isValid()
        ? data.lastPlayed.toString("yyyy-MM-dd HH:mm") : tr("从未游玩");
    metaLabel->setText(lastPlayedStr);
    bv->addWidget(metaLabel);
    bv->addStretch();

    // 操作按钮：启动 / 设置
    auto *btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(4);
    btnLayout->setContentsMargins(0, 4, 0, 0);
    QColor themeColor(ThemeManager::instance()->currentThemeColor());
    auto createBtn = [&](const QString &iconPath, const QString &tip) -> QPushButton* {
        auto *btn = new QPushButton();
        btn->setObjectName("contentCardActionBtn");
        btn->setFixedSize(30, 30);
        btn->setToolTip(tip);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setIcon(IconHelper::loadColoredIcon(iconPath, themeColor, 17));
        btn->setIconSize(QSize(17, 17));
        return btn;
    };

    QString instancePath = instanceInfo.absoluteFilePath();
    auto *playBtn = createBtn(":/Images/Icons/play.svg", tr("启动游戏"));
    connect(playBtn, &QPushButton::clicked, [this, instancePath]() {
        onLaunchGameClicked(instancePath);
    });
    btnLayout->addWidget(playBtn);

    auto *settingsBtn = createBtn(":/Images/Icons/instance_settings.svg", tr("实例设置"));
    connect(settingsBtn, &QPushButton::clicked, [this, instancePath]() {
        emit instanceSelected(instancePath);
    });
    btnLayout->addWidget(settingsBtn);
    btnLayout->addStretch();
    bv->addLayout(btnLayout);

    cardLayout->addWidget(body);

    // 点击卡片 → 启动
    card->setProperty("instancePath", instancePath);
    card->installEventFilter(this);

    // 整张卡片可右键（标签、留白处都行），菜单与列表视图一致
    card->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(card, &QWidget::customContextMenuRequested, this, [this, instancePath, card](const QPoint &pos) {
        showInstanceContextMenu(instancePath, card->mapToGlobal(pos));
    });

    return card;
}

void InstanceSelectPage::addMasonryInstanceCard(const QFileInfo &instanceInfo)
{
    m_masonryLayout->addWidget(buildMasonryInstanceCard(instanceInfo, m_masonryContainer));
}

void InstanceSelectPage::rebuildMasonryCards()
{
    while (QLayoutItem *item = m_masonryLayout->takeAt(0))
        delete item;
    for (const QFileInfo &instanceInfo : m_instances) {
        addMasonryInstanceCard(instanceInfo);
    }
    startAsyncSizeCalculation();
}

void InstanceSelectPage::onViewModeChanged(ContentViewSwitch::ViewMode mode)
{
    m_viewMode = static_cast<int>(mode);
    ContentViewSwitch::savePersisted("instance_select", mode);
    if (m_viewStack)
        m_viewStack->setCurrentIndex(mode == ContentViewSwitch::List ? 0 : 1);
    // 分组头是列表视图的样式；瀑布流里不显示分组下拉，避免误以为分组没生效
    if (m_groupCombo)
        m_groupCombo->setVisible(mode == ContentViewSwitch::List);
    if (mode == ContentViewSwitch::Masonry)
        rebuildMasonryCards();
}

QString InstanceSelectPage::instancePathAtGlobalPos(const QPoint &globalPos) const
{
    if (!isVisible() || !rect().contains(mapFromGlobal(globalPos)))
        return QString();

    // 瀑布流：卡片是容器里的普通控件，靠 instancePath 属性和可见区域命中
    if (m_viewStack && m_viewStack->currentIndex() == 1) {
        if (!m_masonryContainer || !m_masonryContainer->isVisible())
            return QString();
        const QList<QWidget *> cards = m_masonryContainer->findChildren<QWidget *>();
        for (QWidget *card : cards) {
            const QVariant pathVar = card->property("instancePath");
            if (!pathVar.isValid() || !card->isVisible())
                continue;
            if (card->visibleRegion().contains(card->mapFromGlobal(globalPos)))
                return pathVar.toString();
        }
        return QString();
    }

    // 列表式：直接问列表控件这一行是哪台实例
    if (m_instanceListWidget && m_instanceListWidget->isVisible()) {
        const QPoint listPos = m_instanceListWidget->viewport()->mapFromGlobal(globalPos);
        if (QListWidgetItem *item = m_instanceListWidget->itemAt(listPos))
            return item->data(Qt::UserRole).toString();
    }
    return QString();
}

/* 瀑布流卡片点击 → 启动；右键 → 分类/操作菜单 */
bool InstanceSelectPage::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::MouseButtonRelease)
    {
        auto *mouseEvent = static_cast<QMouseEvent *>(event);
        QVariant pathVar = watched->property("instancePath");
        if (!pathVar.isValid())
            return QWidget::eventFilter(watched, event);

        if (mouseEvent->button() == Qt::LeftButton)
        {
            onLaunchGameClicked(pathVar.toString());
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}



void InstanceSelectPage::updateInstanceList()
{
    rebuildInstanceCards();
}

void InstanceSelectPage::addInstanceCard(const QFileInfo &instanceInfo, QListWidget *listWidget)
{
    QListWidgetItem *item = new QListWidgetItem(listWidget);
    item->setData(Qt::UserRole, instanceInfo.absoluteFilePath());

    InstanceInfo instanceData = getInstanceInfo(instanceInfo);

    QWidget *cardWidget = new QWidget();
    cardWidget->setObjectName("modCardListItem");
    cardWidget->setProperty("cardRole", "container");
    cardWidget->setProperty("flatCard", true);
    cardWidget->setFixedHeight(76);
    cardWidget->setCursor(Qt::PointingHandCursor);
    QHBoxLayout *mainLayout = new QHBoxLayout(cardWidget);
    mainLayout->setContentsMargins(14, 12, 14, 12);
    mainLayout->setSpacing(14);

    QLabel *iconLabel = new QLabel();
    iconLabel->setObjectName("modCardIcon");
    iconLabel->setProperty("cardRole", "icon");
    iconLabel->setFixedSize(48, 48);
    iconLabel->setAlignment(Qt::AlignCenter);
    QPixmap placeholderIcon(48, 48);
    QColor iconColor = (instanceData.loaderType == "Forge") ? QColor("#4CAF50") :
                       (instanceData.loaderType == "Fabric") ? QColor("#FF9800") :
                       (instanceData.loaderType == "Quilt") ? QColor("#9C27B0") :
                       (instanceData.loaderType == "NeoForge") ? QColor("#E91E63") : QColor("#9E9E9E");
    placeholderIcon.fill(iconColor.lighter(180));
    {
        QPainter painter(&placeholderIcon);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::white);
        QFont font;
        font.setBold(true);
        font.setPixelSize(24);
        painter.setFont(font);
        QString letter = instanceData.loaderType.isEmpty() ? "?" : instanceData.loaderType.left(1).toUpper();
        painter.drawText(placeholderIcon.rect(), Qt::AlignCenter, letter);
        painter.end();
    }
    iconLabel->setPixmap(placeholderIcon);
    // 支持自定义图标
    if (!instanceData.iconPath.isEmpty() && QFile::exists(instanceData.iconPath))
    {
        QPixmap customIcon(instanceData.iconPath);
        if (!customIcon.isNull())
        {
            iconLabel->setPixmap(customIcon.scaled(48, 48, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        }
    }
    mainLayout->addWidget(iconLabel);

    QVBoxLayout *infoLayout = new QVBoxLayout();
    infoLayout->setSpacing(6);
    infoLayout->setContentsMargins(0, 0, 0, 0);

    const QString displayName = instanceData.displayName.isEmpty()
        ? instanceInfo.fileName() : instanceData.displayName;
    QLabel *nameLabel = new QLabel(displayName);
    nameLabel->setObjectName("modCardName");
    nameLabel->setProperty("cardRole", "name");
    infoLayout->addWidget(nameLabel);

    QWidget *chipsWidget = new QWidget();
    QHBoxLayout *chipsLayout = new QHBoxLayout(chipsWidget);
    chipsLayout->setContentsMargins(0, 0, 0, 0);
    chipsLayout->setSpacing(14);

    if (!instanceData.versionNumber.isEmpty()) {
        auto *versionChip = new CardMetaLabel(CardMetaIcons::version(),
                                              instanceData.versionNumber, chipsWidget);
        chipsLayout->addWidget(versionChip);
    }

    if (!instanceData.loaderType.isEmpty()) {
        auto *loaderChip = new CardMetaLabel(CardMetaIcons::loader(),
                                             instanceData.loaderType, chipsWidget);
        chipsLayout->addWidget(loaderChip);
    }

    QString lastPlayedStr = instanceData.lastPlayed.isValid()
        ? instanceData.lastPlayed.toString("yyyy-MM-dd HH:mm")
        : tr("从未游玩");
    auto *playedChip = new CardMetaLabel(CardMetaIcons::time(),
                                         lastPlayedStr, chipsWidget);
    chipsLayout->addWidget(playedChip);

    QString sizeStr;
    if (instanceData.sizeBytes < 0)
        sizeStr = tr("计算中...");
    else if (instanceData.sizeBytes >= 1024 * 1024)
        sizeStr = QString("%1 MB").arg(instanceData.sizeBytes / (1024 * 1024));
    else if (instanceData.sizeBytes >= 1024)
        sizeStr = QString("%1 KB").arg(instanceData.sizeBytes / 1024);
    else
        sizeStr = QString("%1 B").arg(instanceData.sizeBytes);
    auto *sizeChip = new CardMetaLabel(CardMetaIcons::size(), sizeStr, chipsWidget);
    chipsLayout->addWidget(sizeChip);

    if (instanceData.sizeBytes < 0)
        m_instanceSizeLabels[instanceInfo.absoluteFilePath()] = sizeChip;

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
        btn->setProperty("actionType", tip);
        return btn;
    };

    QPushButton *playBtn = createBtn(":/Images/Icons/play.svg", tr("启动游戏"));
    connect(playBtn, &QPushButton::clicked, [this, instancePath = instanceInfo.absoluteFilePath()]() {
        onLaunchGameClicked(instancePath);
    });
    btnLayout->addWidget(playBtn);

    QPushButton *settingsBtn = createBtn(":/Images/Icons/instance_settings.svg", tr("实例设置"));
    connect(settingsBtn, &QPushButton::clicked, [this, instancePath = instanceInfo.absoluteFilePath()]() {
        emit instanceSelected(instancePath);
    });
    btnLayout->addWidget(settingsBtn);



    QPushButton *exportBtn = createBtn(":/Images/Icons/export.svg", tr("导出整合包"));
    connect(exportBtn, &QPushButton::clicked, [this, instancePath = instanceInfo.absoluteFilePath()]() {
        emit exportModpackRequested(instancePath);
    });
    btnLayout->addWidget(exportBtn);

    QPushButton *deleteBtn = createBtn(":/Images/Icons/delete.svg", tr("删除实例"));
    deleteBtn->setIcon(IconHelper::loadColoredIcon(":/Images/Icons/delete.svg", QColor("#F44336"), 18));
    connect(deleteBtn, &QPushButton::clicked, [this, instancePath = instanceInfo.absoluteFilePath()]() {
        onDeleteInstanceClicked(instancePath);
    });
    btnLayout->addWidget(deleteBtn);

    mainLayout->addLayout(btnLayout);

    CardHoverReveal::attach(cardWidget);

    listWidget->setItemWidget(item, cardWidget);
    item->setSizeHint(QSize(0, 76));
}

void InstanceSelectPage::onDeleteInstanceClicked(const QString &instancePath)
{
    AppMessageBox::StandardButton reply = AppMessageBox::question(this, tr("删除实例"),
        tr("确定要删除此实例吗？\n%1").arg(instancePath),
        AppMessageBox::Yes | AppMessageBox::No);
    if (reply == AppMessageBox::Yes) {
        QDir dir(instancePath);
        if (dir.removeRecursively()) {
            loadInstances();
            updateInstanceList();
        } else {
            NotificationManager::showError(this, tr("删除实例失败！"));
        }
    }
}

void InstanceSelectPage::onInstanceItemClicked(QListWidgetItem *item)
{
    QString instancePath = item->data(Qt::UserRole).toString();
    if (instancePath.isEmpty())
        return;
    emit instanceSelected(instancePath);
    emit backToMainRequested();
}

void InstanceSelectPage::onInstanceContextMenu(const QPoint &pos)
{
    QListWidgetItem *item = m_instanceListWidget->itemAt(pos);
    if (!item)
    {
        return;
    }

    QString instancePath = item->data(Qt::UserRole).toString();
    if (instancePath.isEmpty())
    {
        return;
    }

    // 高亮当前右键项
    m_instanceListWidget->setCurrentItem(item);

    showInstanceContextMenu(instancePath, m_instanceListWidget->mapToGlobal(pos));
}

/* 统一的实例右键菜单：列表视图与瀑布流视图共用同一份菜单内容 */
void InstanceSelectPage::showInstanceContextMenu(const QString &instancePath, const QPoint &globalPos)
{
    if (instancePath.isEmpty())
    {
        return;
    }

    const QColor themeColor(ThemeManager::instance()->currentThemeColor());
    auto icon = [&](const QString &path, const QColor &color = QColor()) {
        return IconHelper::loadColoredIcon(path, color.isValid() ? color : themeColor, 16);
    };

    QMenu menu(this);
    menu.setStyleSheet(styleSheet());

    QAction *launchAction = menu.addAction(icon(":/Images/Icons/play.svg"), tr("启动游戏"));
    QAction *assistantAction = menu.addAction(icon(":/Images/Icons/instance_assistant.svg"),
                                             tr("打开实例助手"));
    QAction *settingsAction = menu.addAction(icon(":/Images/Icons/instance_settings.svg"),
                                            tr("实例设置"));
    menu.addSeparator();

    // ── 打开位置：只列出实例里真实存在的目录，免得点了没反应 ──
    QDir instanceDir(instancePath);
    QMenu *openMenu = menu.addMenu(icon(":/Images/Icons/folder.svg"), tr("打开位置"));
    QAction *openFolderAction = openMenu->addAction(tr("实例文件夹"));
    QAction *openModsAction = nullptr;
    if (instanceDir.exists("mods"))
    {
        openModsAction = openMenu->addAction(tr("模组文件夹"));
    }
    QAction *openLogsAction = nullptr;
    if (instanceDir.exists("logs"))
    {
        openLogsAction = openMenu->addAction(tr("日志文件夹"));
    }
    QAction *openCrashAction = nullptr;
    if (instanceDir.exists("crash-reports"))
    {
        openCrashAction = openMenu->addAction(tr("崩溃报告"));
    }

    // ── 复制：名称与路径分开，方便粘贴到聊天或资源管理器 ──
    QMenu *copyMenu = menu.addMenu(icon(":/Images/Icons/copy.svg"), tr("复制"));
    QAction *copyNameAction = copyMenu->addAction(tr("实例名称"));
    QAction *copyPathAction = copyMenu->addAction(tr("实例路径"));

    QAction *exportAction = menu.addAction(icon(":/Images/Icons/export.svg"), tr("导出整合包"));
    menu.addSeparator();
    QAction *deleteAction = menu.addAction(icon(":/Images/Icons/delete.svg", QColor("#F44336")),
                                           tr("删除实例"));
    deleteAction->setShortcut(QKeySequence(Qt::Key_Delete));

    QAction *chosen = menu.exec(globalPos);

    if (chosen == launchAction)
    {
        onLaunchGameClicked(instancePath);
    }
    else if (chosen == assistantAction)
    {
        // 多实例助手窗口多开：直接打开该实例的助手窗口，不影响当前实例
        emit openAssistantRequested(instancePath);
    }
    else if (chosen == settingsAction)
    {
        emit instanceSelected(instancePath);
        emit backToMainRequested();
    }
    else if (chosen == exportAction)
    {
        emit exportModpackRequested(instancePath);
    }
    else if (chosen == openFolderAction)
    {
        QDesktopServices::openUrl(QUrl::fromLocalFile(instancePath));
    }
    else if (chosen == openModsAction)
    {
        QDesktopServices::openUrl(QUrl::fromLocalFile(instanceDir.filePath("mods")));
    }
    else if (chosen == openLogsAction)
    {
        QDesktopServices::openUrl(QUrl::fromLocalFile(instanceDir.filePath("logs")));
    }
    else if (chosen == openCrashAction)
    {
        QDesktopServices::openUrl(QUrl::fromLocalFile(instanceDir.filePath("crash-reports")));
    }
    else if (chosen == copyNameAction)
    {
        QApplication::clipboard()->setText(QFileInfo(instancePath).fileName());
    }
    else if (chosen == copyPathAction)
    {
        QApplication::clipboard()->setText(QDir::toNativeSeparators(instancePath));
    }
    else if (chosen == deleteAction)
    {
        onDeleteInstanceClicked(instancePath);
    }
}

void InstanceSelectPage::onBindInstanceFolderClicked()
{
    SettingsManager *settings = SettingsManager::instance();
    QString folderPath = QFileDialog::getExistingDirectory(
        this, tr("选择 Minecraft 文件夹"), settings->getDefaultInstancePath());
    if (folderPath.isEmpty())
        return;

    QString folderKey = QDir(folderPath).absolutePath();

    // 兼容 PCL2/HMCL 用户习惯：选中 .minecraft 的上层目录时，
    // 自动下钻到其中的 .minecraft / minecraft 文件夹再绑定
    if (!QDir(folderKey).exists("versions")) {
        const QStringList innerCandidates = { QStringLiteral(".minecraft"), QStringLiteral("minecraft") };
        for (const QString &sub : innerCandidates) {
            const QString innerPath = QDir(folderKey).filePath(sub);
            if (QDir(innerPath).exists("versions")) {
                folderKey = QDir(innerPath).absolutePath();
                break;
            }
        }
    }

    if (!QDir(folderKey).exists("versions")) {
        NotificationManager::showError(this, tr("所选文件夹不是有效的 Minecraft 文件夹，缺少 versions 目录！"));
        return;
    }

    const QString newKey = normalizedFolderKey(folderKey);
    for (const InstanceFolderInfo &folder : settings->getInstanceFolders()) {
        if (normalizedFolderKey(folder.path) == newKey) {
            NotificationManager::showInfo(this, tr("该文件夹已绑定"));
            return;
        }
    }

    const QString folderName = folderDisplayName(folderKey);
    settings->addInstanceFolder(folderName, folderKey, false);
    reloadFolders();
    NotificationManager::showSuccess(this, tr("已绑定实例文件夹「%1」").arg(folderName));
}

void InstanceSelectPage::onInstallNewInstanceClicked()
{
    emit installNewInstanceRequested();
}

void InstanceSelectPage::onDownloadModpackClicked()
{
    emit downloadModpackRequested();
}

void InstanceSelectPage::onImportModpackClicked()
{
    emit importModpackRequested();
}

void InstanceSelectPage::initLauncher()
{
    // Initialize game launcher
    m_gameLauncher = GameLauncher::instance();
    
    // Connect launcher signals
    connect(m_gameLauncher, &GameLauncher::launchStatusChanged, this, [this](GameLauncher::LaunchStatus status) {
        onLaunchStatusChanged(static_cast<int>(status));
    });
    connect(m_gameLauncher, &GameLauncher::gameStarted, this, &InstanceSelectPage::onGameStarted);
    connect(m_gameLauncher, &GameLauncher::gameStopped, this, &InstanceSelectPage::onGameStopped);
    connect(m_gameLauncher, &GameLauncher::gameCrashed, this, &InstanceSelectPage::onGameCrashed);
    connect(m_gameLauncher, &GameLauncher::launchProgressChanged, this, &InstanceSelectPage::onLaunchProgressChanged);
}

void InstanceSelectPage::onLaunchStatusChanged(int status)
{
    // Update UI based on launch status
    switch (status) {
    case 0: // Idle
        break;
    case 1: // Launching
        break;
    case 2: // Running
        break;
    case 3: // Failed
        NotificationManager::showError(this, m_gameLauncher->errorMessage());
        break;
    case 4: // Stopped
        break;
    }
}

void InstanceSelectPage::onGameStarted()
{
    NotificationManager::showSuccess(this, tr("游戏已成功启动！"));
}

void InstanceSelectPage::onGameStopped(int exitCode)
{
    if (exitCode == 0) {
        NotificationManager::showInfo(this, tr("游戏已正常退出。"));
    } else {
        NotificationManager::showError(this, tr("游戏以退出代码 %1 结束。").arg(exitCode));
    }
}

void InstanceSelectPage::onGameCrashed(const QString& error)
{
    NotificationManager::showError(this, tr("游戏启动失败：%1").arg(error));
}

void InstanceSelectPage::onLaunchProgressChanged(int progress, const QString& message)
{
    // Show progress if needed
    qDebug() << "[InstanceSelectPage]" << "启动进度:" << progress << "% -" << message;
}

// 后台线程中计算所有实例的文件夹大小
QMap<QString, qint64> InstanceSelectPage::calculateSizesStatic(const QStringList &instancePaths)
{
    QMap<QString, qint64> result;
    for (const QString &path : instancePaths) {
        qint64 totalSize = 0;
        QDirIterator sizeIt(path, QDir::Files | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
        while (sizeIt.hasNext()) {
            sizeIt.next();
            totalSize += sizeIt.fileInfo().size();
        }
        result[path] = totalSize;
    }
    return result;
}

void InstanceSelectPage::startAsyncSizeCalculation()
{
    // 收集所有 sizeBytes == -1（尚未计算）的实例
    QStringList pathsToCalculate;
    for (const QFileInfo &fi : m_instances) {
        InstanceInfo *cached = m_instanceInfoCache[fi.absoluteFilePath()];
        if (cached && cached->sizeBytes >= 0)
            continue;
        pathsToCalculate.append(fi.absoluteFilePath());
    }
    if (pathsToCalculate.isEmpty())
        return;

    m_sizeWatcher.setFuture(QtConcurrent::run(calculateSizesStatic, pathsToCalculate));
}

void InstanceSelectPage::onAsyncSizesCalculated()
{
    QMap<QString, qint64> sizes = m_sizeWatcher.future().result();
    for (auto it = sizes.constBegin(); it != sizes.constEnd(); ++it) {
        // 更新缓存中的 sizeBytes
        InstanceInfo *cached = m_instanceInfoCache[it.key()];
        if (cached) {
            cached->sizeBytes = it.value();
        }
        // 更新 UI 中的大小标签
        QLabel *label = m_instanceSizeLabels.value(it.key());
        if (label) {
            qint64 bytes = it.value();
            QString sizeStr;
            if (bytes >= 1024 * 1024)
                sizeStr = QString("%1 MB").arg(bytes / (1024 * 1024));
            else if (bytes >= 1024)
                sizeStr = QString("%1 KB").arg(bytes / 1024);
            else
                sizeStr = QString("%1 B").arg(bytes);
            label->setText(sizeStr);
        }
    }
}

void InstanceSelectPage::onLaunchGameClicked(const QString& instancePath)
{
    // 交由 MainWindow 统一处理：显示任务卡片 + 启动游戏
    // 避免页面内直接调用 launchGame 导致与 MainWindow 的启动逻辑重复
    emit launchGameRequested(instancePath);
}
