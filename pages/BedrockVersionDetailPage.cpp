/**
 * @file   BedrockVersionDetailPage.cpp
 * @brief  基岩版版本详情页实现
 * @author BlockBox Team
 */

#include "BedrockVersionDetailPage.h"
#include "components/CardHoverReveal.h"

#include <QClipboard>
#include <QDesktopServices>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QRegularExpression>
#include <QSharedPointer>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QFileDialog>

#include <algorithm>

#include "components/AppMessageBox.h"
#include "components/CustomCheckBox.h"
#include "components/NotificationManager.h"
#include "components/OutlinedLabel.h"
#include "platform.h"
#include "utils/BedrockLauncher.h"
#include "utils/DownloadTaskManager.h"
#include "utils/IconHelper.h"
#include "utils/MultiThreadDownloader.h"
#include "utils/SettingsManager.h"
#include "utils/ThemeManager.h"
#include "utils/bedrock/BedrockInstanceManager.h"

namespace {
// certutil 会把哈希按空格分组输出，逐行去掉空白后能识别出 32 位十六进制就是 MD5
QString extractMd5FromCertUtil(const QString &output)
{
    static const QRegularExpression hexRe(QStringLiteral("^[0-9a-fA-F]{32}$"));
    const QStringList lines = output.split(QRegularExpression(QStringLiteral("[\\r\\n]+")),
                                          Qt::SkipEmptyParts);
    for (QString line : lines) {
        line.remove(QLatin1Char(' '));
        line.remove(QLatin1Char('\t'));
        if (hexRe.match(line).hasMatch())
            return line.toLower();
    }
    return QString();
}

// Add-AppxPackage 的失败原因基本都是 HRESULT，这里翻译成用户能照做的一句话
QString describeAppxFailure(const QString &output)
{
    if (output.contains(QLatin1String("0x80073CF3"), Qt::CaseInsensitive)
        || output.contains(QLatin1String("0x80073D02"), Qt::CaseInsensitive)
        || output.contains(QStringLiteral("依赖"))) {
        return BedrockVersionDetailPage::tr("系统缺少运行库或游戏正在运行。请先在微软商店安装「应用安装程序 / "
                           "Microsoft.VCLibs」等依赖，完全退出基岩版后重试。");
    }
    if (output.contains(QLatin1String("0x80073CFF"), Qt::CaseInsensitive)
        || output.contains(QLatin1String("0x80073CF0"), Qt::CaseInsensitive)
        || output.contains(QStringLiteral("无法打开包"))) {
        return BedrockVersionDetailPage::tr("安装包文件不完整或已损坏。请删除该文件后重新下载。");
    }
    if (output.contains(QLatin1String("0x803F6107"), Qt::CaseInsensitive)
        || output.contains(QStringLiteral("许可"))
        || output.contains(QLatin1String("license"), Qt::CaseInsensitive)) {
        return BedrockVersionDetailPage::tr("系统没有找到这个游戏的许可。请用已购买 Minecraft 的微软账号登录"
                           "微软商店，在商店里点一次「获取 / 安装」后再回来重试。");
    }
    if (output.contains(QLatin1String("0x80073D0A"), Qt::CaseInsensitive)
        || output.contains(QStringLiteral("开发人员"))) {
        return BedrockVersionDetailPage::tr("需要在「设置 → 更新和安全 → 开发者选项」里打开开发人员模式后重试。");
    }
    return QString();
}
} // namespace

BedrockVersionDetailPage::BedrockVersionDetailPage(QWidget *parent)
    : QWidget(parent)
    , m_downloader(nullptr)
    , m_pendingOpenAfterFetch(false)
{
    initUI();

    m_probeNam = new QNetworkAccessManager(this);

    BedrockVersionService *service = BedrockVersionService::instance();
    connect(service, &BedrockVersionService::downloadLinksFetched,
            this, &BedrockVersionDetailPage::onDownloadLinksFetched);
    connect(service, &BedrockVersionService::downloadLinksFailed,
            this, &BedrockVersionDetailPage::onDownloadLinksFailed);

    loadInstanceFolders();
}

BedrockVersionDetailPage::~BedrockVersionDetailPage()
{
}

void BedrockVersionDetailPage::initUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    // 手机端把左右留白收窄，网盘卡片能留出更宽的名字 / 提取码区域
    const int margin = Platform::isMobile() ? 16 : 32;
    mainLayout->setContentsMargins(margin, Platform::isMobile() ? 16 : 24,
                                   margin, Platform::isMobile() ? 16 : 24);
    mainLayout->setSpacing(14);

    // ── 标题区 ──
    OutlinedLabel *titleLabel = new OutlinedLabel(tr("基岩版版本详情"), this);
    titleLabel->setObjectName("sectionTitle");
    titleLabel->setVisible(!Platform::isMobile());

    // ── 置顶：版本详情信息 ──
    QFrame *detailPanel = new QFrame(this);
    detailPanel->setObjectName("bedrockDetailPanel");
    QVBoxLayout *detailLayout = new QVBoxLayout(detailPanel);
    detailLayout->setContentsMargins(18, 14, 18, 14);
    detailLayout->setSpacing(10);

    OutlinedLabel *detailTitle = new OutlinedLabel(tr("版本详情"), detailPanel);
    detailTitle->setObjectName("bedrockDetailTitle");

    m_versionInfoLabel = new QLabel(detailPanel);
    m_versionInfoLabel->setObjectName("hintLabel");
    m_versionInfoLabel->setWordWrap(true);
    // 长文本允许换行并压低最小宽度，手机窄屏下页面不会被撑出屏幕
    m_versionInfoLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_versionInfoLabel->setText(tr("暂无版本信息"));

    // ── 安装包架构（64 位 / 32 位，仅 mcapks 源）──
    m_abiWidget = new QWidget(detailPanel);
    QHBoxLayout *abiLayout = new QHBoxLayout(m_abiWidget);
    abiLayout->setContentsMargins(0, 0, 0, 0);
    abiLayout->setSpacing(12);
    QLabel *abiTitle = new QLabel(tr("安装包架构:"), m_abiWidget);
    abiTitle->setObjectName("loaderSectionLabel");
    m_abiCombo = new QComboBox(m_abiWidget);
    m_abiCombo->setObjectName("loaderPathCombo");
    m_abiCombo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_abiCombo->addItem(tr("64 位（arm64-v8a）"), QStringLiteral("v8a"));
    m_abiCombo->addItem(tr("32 位（armeabi-v7a）"), QStringLiteral("v7a"));
    abiLayout->addWidget(abiTitle);
    abiLayout->addWidget(m_abiCombo, 1);
    m_abiWidget->setVisible(false);
    connect(m_abiCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &BedrockVersionDetailPage::onArchitectureChanged);

    detailLayout->addWidget(detailTitle);
    detailLayout->addWidget(m_versionInfoLabel);
    detailLayout->addWidget(m_abiWidget);

    // ── 网盘线路（Android 版，在页面里直接挑选；打开链接交给系统浏览器）──
    m_linksPanel = new QFrame(this);
    m_linksPanel->setObjectName("bedrockDetailPanel");
    QVBoxLayout *linksLayout = new QVBoxLayout(m_linksPanel);
    linksLayout->setContentsMargins(18, 14, 18, 14);
    linksLayout->setSpacing(10);

    OutlinedLabel *linksTitle = new OutlinedLabel(tr("选择网盘线路"), m_linksPanel);
    linksTitle->setObjectName("bedrockDetailTitle");
    m_linksHintLabel = new QLabel(m_linksPanel);
    m_linksHintLabel->setObjectName("hintLabel");
    m_linksHintLabel->setWordWrap(true);
    m_linksHintLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);

    m_linksList = new QListWidget(m_linksPanel);
    m_linksList->setObjectName("versionListWidget");
    m_linksList->setProperty("flatContainer", true);
    m_linksList->setFrameShape(QFrame::NoFrame);
    m_linksList->setSelectionMode(QAbstractItemView::NoSelection);
    m_linksList->setAlternatingRowColors(false);
    m_linksList->setUniformItemSizes(true);
    m_linksList->setMovement(QListView::Static);
    m_linksList->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_linksList->setSpacing(8);
    m_linksList->setMinimumHeight(220);
    m_linksList->setVisible(false);
    connect(m_linksList, &QListWidget::itemClicked, this, &BedrockVersionDetailPage::onLinkClicked);

    linksLayout->addWidget(linksTitle);
    linksLayout->addWidget(m_linksHintLabel);
    linksLayout->addWidget(m_linksList, 1);
    m_linksPanel->setVisible(false);

    // ── 电脑端填写区（与 Java 版一致，无加载器）──
    m_desktopControls = new QWidget(this);
    QVBoxLayout *desktopLayout = new QVBoxLayout(m_desktopControls);
    desktopLayout->setContentsMargins(0, 0, 0, 0);
    desktopLayout->setSpacing(14);
    QWidget *topBar = new QWidget(m_desktopControls);
    QHBoxLayout *topLayout = new QHBoxLayout(topBar);
    topLayout->setContentsMargins(0, 0, 0, 0);
    topLayout->setSpacing(12);

    QLabel *nameLabel = new QLabel(tr("文件名:"), topBar);
    nameLabel->setObjectName("loaderSectionLabel");
    m_fileNameEdit = new QLineEdit(topBar);
    m_fileNameEdit->setObjectName("loaderInstanceNameEdit");
    m_fileNameEdit->setPlaceholderText(tr("请输入文件名"));
    m_downloadBtn = new QPushButton(tr("下载"), topBar);
    m_downloadBtn->setObjectName("installButton");
    m_downloadBtn->setCursor(Qt::PointingHandCursor);
    connect(m_downloadBtn, &QPushButton::clicked, this, &BedrockVersionDetailPage::onDownloadClicked);

    topLayout->addWidget(nameLabel);
    topLayout->addWidget(m_fileNameEdit, 1);
    topLayout->addWidget(m_downloadBtn);

    // ── 保存位置行 ──
    QWidget *pathWidget = new QWidget(m_desktopControls);
    QHBoxLayout *pathLayout = new QHBoxLayout(pathWidget);
    pathLayout->setContentsMargins(0, 0, 0, 0);
    pathLayout->setSpacing(12);

    QLabel *pathTitle = new QLabel(tr("保存位置:"), pathWidget);
    pathTitle->setObjectName("loaderSectionLabel");
    m_savePathCombo = new QComboBox(pathWidget);
    m_savePathCombo->setObjectName("loaderPathCombo");
    m_savePathCombo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_addFolderBtn = new QPushButton(tr("浏览..."), pathWidget);
    m_addFolderBtn->setObjectName("loaderAddFolderBtn");
    m_addFolderBtn->setCursor(Qt::PointingHandCursor);
    connect(m_addFolderBtn, &QPushButton::clicked, this, &BedrockVersionDetailPage::onBrowseSavePathClicked);

    pathLayout->addWidget(pathTitle);
    pathLayout->addWidget(m_savePathCombo, 1);
    pathLayout->addWidget(m_addFolderBtn);

    // ── 下载节点行：同一份安装包在多个 CDN 上都有，速度差很多 ──
    QWidget *nodeWidget = new QWidget(m_desktopControls);
    QHBoxLayout *nodeLayout = new QHBoxLayout(nodeWidget);
    nodeLayout->setContentsMargins(0, 0, 0, 0);
    nodeLayout->setSpacing(12);

    QLabel *nodeTitle = new QLabel(tr("下载节点:"), nodeWidget);
    nodeTitle->setObjectName("loaderSectionLabel");
    m_nodeCombo = new QComboBox(nodeWidget);
    m_nodeCombo->setObjectName("loaderPathCombo");
    m_nodeCombo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_nodeCombo->setToolTip(tr("同一份安装包在多个下载节点上都有。选「自动」会先测一下各自速度，"
                               "用最快的那条下载；也可以自己指定节点。"));

    nodeLayout->addWidget(nodeTitle);
    nodeLayout->addWidget(m_nodeCombo, 1);

    // ── 自动安装开关：下完直接装，不用再点一次「是否安装」 ──
    QWidget *autoWidget = new QWidget(m_desktopControls);
    QHBoxLayout *autoLayout = new QHBoxLayout(autoWidget);
    autoLayout->setContentsMargins(0, 0, 0, 0);
    autoLayout->setSpacing(10);

    m_autoInstallCheck = new CustomCheckBox(QString(), autoWidget);
    QLabel *autoLabel = new QLabel(tr("下载完成后自动安装"), autoWidget);
    QLabel *autoHint = new QLabel(tr("下载和完整性校验通过后直接开始安装，不再弹窗确认。"), autoWidget);
    autoHint->setObjectName("hintLabel");

    autoLayout->addWidget(m_autoInstallCheck);
    autoLayout->addWidget(autoLabel);
    autoLayout->addWidget(autoHint);
    autoLayout->addStretch();

    // 记住上次选择：默认开启（这个入口本来就是「一键装好」）
    const bool autoInstall = SettingsManager::instance()
                                 ->getProperty(QStringLiteral("bedrock/autoInstallAfterDownload"), true)
                                 .toBool();
    m_autoInstallCheck->setChecked(autoInstall);
    connect(m_autoInstallCheck, &CustomCheckBox::toggled, this, [](bool checked) {
        SettingsManager::instance()->setProperty(QStringLiteral("bedrock/autoInstallAfterDownload"), checked);
    });

    // ── 进度 ──
    m_progressBar = new QProgressBar(this);
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setTextVisible(true);
    m_progressBar->setVisible(false);

    m_progressLabel = new QLabel(this);
    m_progressLabel->setObjectName("hintLabel");
    m_progressLabel->setWordWrap(true);
    m_progressLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);

    // ── 打开下载目录 ──
    m_openFolderBtn = new QPushButton(tr("打开下载目录"), this);
    m_openFolderBtn->setCursor(Qt::PointingHandCursor);
    m_openFolderBtn->setVisible(false);
    connect(m_openFolderBtn, &QPushButton::clicked, this, &BedrockVersionDetailPage::onOpenFolderClicked);

    QHBoxLayout *folderRow = new QHBoxLayout();
    folderRow->addStretch();
    folderRow->addWidget(m_openFolderBtn);

    desktopLayout->addWidget(topBar);
    desktopLayout->addWidget(pathWidget);
    desktopLayout->addWidget(nodeWidget);
    desktopLayout->addWidget(autoWidget);
    desktopLayout->addLayout(folderRow);

    mainLayout->addWidget(titleLabel);
    mainLayout->addWidget(detailPanel);
    mainLayout->addWidget(m_linksPanel, 1);
    mainLayout->addWidget(m_desktopControls);
    mainLayout->addWidget(m_progressBar);
    mainLayout->addWidget(m_progressLabel);
    mainLayout->addStretch();
}

void BedrockVersionDetailPage::setVersionEntry(const BedrockVersionEntry &entry)
{
    m_entry = entry;
    m_pendingOpenAfterFetch = false;
    m_links.clear();
    m_linksList->clear();
    m_linksList->setVisible(false);
    m_linksHintLabel->clear();
    m_progressBar->setVisible(false);
    m_progressLabel->clear();
    m_openFolderBtn->setVisible(false);
    m_requestedAbi.clear();
    m_resolvedAbi.clear();

    const bool android = isAndroidSource();
    // 电脑端 Windows 版：保留填写区；Android 版：显示架构 / 网盘线路，整块隐藏填写区
    m_desktopControls->setVisible(isMcappx());
    m_linksPanel->setVisible(android);
    m_abiWidget->setVisible(entry.source == QLatin1String("mcapks"));

    // 安装包多节点：同一份包在各 CDN 节点上都有，默认让用户选「自动测速」
    m_attemptQueue.clear();
    m_nodeCombo->blockSignals(true);
    m_nodeCombo->clear();
    m_nodeCombo->addItem(tr("自动（测速选最快的节点）"), QString());
    for (const QString &mirror : entry.packageMirrors)
        m_nodeCombo->addItem(BedrockVersionService::mirrorLabel(mirror), mirror);
    m_nodeCombo->setCurrentIndex(0);
    m_nodeCombo->blockSignals(false);
    const bool hasMirrors = isMcappx() && !entry.packageMirrors.isEmpty();
    m_nodeCombo->setEnabled(hasMirrors);

    // 默认文件名
    const QString arch = entry.packageArch.isEmpty() ? QStringLiteral("x64") : entry.packageArch;
    m_fileNameEdit->setText(QStringLiteral("Minecraft_Bedrock_%1_%2.msixvc")
                                .arg(entry.version, arch));
    m_downloadBtn->setText(isMcappx() ? tr("下载并安装") : tr("打开网盘链接"));
    m_downloadBtn->setEnabled(hasMirrors || !isMcappx());

    updateDetailInfo();

    // Android 版链接：bbk 内嵌；mcapks 按架构异步拉取
    if (entry.source == QLatin1String("bbk")) {
        m_links = entry.cloudLinks;
        populateLinks();
    } else if (entry.source == QLatin1String("mcapks")) {
        // 默认推荐 64 位；用户可在架构下拉里切到 32 位
        const int defaultIndex = m_abiCombo->findData(QStringLiteral("v8a"));
        m_abiCombo->blockSignals(true);
        m_abiCombo->setCurrentIndex(defaultIndex >= 0 ? defaultIndex : 0);
        m_abiCombo->blockSignals(false);
        m_requestedAbi = QStringLiteral("v8a");
        fetchLinksForCurrentAbi();
    }
}

// ────────────────────────────────────────────────────────────
// 信号处理
// ────────────────────────────────────────────────────────────

void BedrockVersionDetailPage::onDownloadLinksFetched(const QString &version, const QString &abi,
                                                      const QString &resolvedType,
                                                      const QVector<BedrockCloudLink> &links)
{
    if (m_entry.version != version || abi != m_requestedAbi)
        return;
    m_resolvedAbi = resolvedType;
    m_links = links;

    // 接口没有请求的架构时会自动回退（如 v8a → v7a），把下拉同步到实际架构
    if (!resolvedType.isEmpty() && m_abiCombo) {
        const int resolvedIndex = m_abiCombo->findData(resolvedType);
        if (resolvedIndex >= 0 && resolvedIndex != m_abiCombo->currentIndex()) {
            m_abiCombo->blockSignals(true);
            m_abiCombo->setCurrentIndex(resolvedIndex);
            m_abiCombo->blockSignals(false);
        }
    }
    populateLinks();
}

void BedrockVersionDetailPage::onDownloadLinksFailed(const QString &version, const QString &abi,
                                                     const QString &error)
{
    if (m_entry.version != version || (!abi.isEmpty() && abi != m_requestedAbi))
        return;
    m_links.clear();
    m_linksList->clear();
    m_linksList->setVisible(false);
    m_linksHintLabel->setText(tr("获取网盘链接失败：%1").arg(error));
}

void BedrockVersionDetailPage::onArchitectureChanged()
{
    if (m_entry.source != QLatin1String("mcapks"))
        return;
    const QString abi = m_abiCombo->currentData().toString();
    if (abi.isEmpty() || abi == m_requestedAbi)
        return;
    m_requestedAbi = abi;
    fetchLinksForCurrentAbi();
}

void BedrockVersionDetailPage::onDownloadClicked()
{
    if (m_downloader)
        return;
    if (m_entry.version.isEmpty())
        return;

    if (isMcappx()) {
        if (m_entry.packageMirrors.isEmpty()) {
            NotificationManager::showInfo(this, tr("该版本暂未提供可直接下载的安装包。"));
            return;
        }
        startDownload();
        return;
    }

    // Android 版：打开第一个网盘链接
    if (m_links.isEmpty()) {
        NotificationManager::showInfo(this, tr("暂无网盘下载链接，请稍候重试。"));
        return;
    }
    openCloudLink(0);
}

void BedrockVersionDetailPage::startDownload()
{
    if (m_entry.packageMirrors.isEmpty())
        return;

    const QString dir = saveDir();
    QDir d(dir);
    if (!d.exists())
        d.mkpath(QStringLiteral("."));

    QString fileName = m_fileNameEdit->text().trimmed();
    if (fileName.isEmpty())
        fileName = QStringLiteral("Minecraft_Bedrock_%1.msixvc").arg(m_entry.version);
    fileName.replace(QChar(' '), QChar('_'));
    const QString savePath = dir + QLatin1Char('/') + fileName;

    m_pendingPackagePath = savePath;

    if (QFile::exists(savePath)) {
        // 开了自动安装就直接校验安装，不再问一次
        if (autoInstallEnabled()) {
            m_progressLabel->setText(tr("安装包已存在，正在校验并自动安装..."));
            verifyDownloadedPackage(savePath);
            return;
        }
        const auto ret = AppMessageBox::question(this, tr("文件已存在"),
            tr("下载文件已存在:\n%1\n\n是否直接安装该文件？").arg(savePath),
            AppMessageBox::Yes | AppMessageBox::No, AppMessageBox::Yes);
        if (ret == AppMessageBox::Yes)
            verifyDownloadedPackage(savePath);
        return;
    }

    // 用户手动指定了节点：直接用它，其余节点留作失败后的后备
    const QString chosenNode = m_nodeCombo->currentData().toString();
    if (!chosenNode.isEmpty()) {
        m_attemptQueue.clear();
        m_attemptQueue << chosenNode;
        for (const QString &mirror : m_entry.packageMirrors) {
            if (mirror != chosenNode)
                m_attemptQueue << mirror;
        }
        beginDownloadAttempt();
        return;
    }

    // 自动：先给各节点测个速，挑最快的那条
    probeNodeSpeeds();
}

void BedrockVersionDetailPage::probeNodeSpeeds()
{
    const QStringList mirrors = m_entry.packageMirrors;
    if (mirrors.isEmpty())
        return;

    m_progressBar->setVisible(true);
    m_progressBar->setRange(0, 0); // 忙碌指示
    m_progressLabel->setText(tr("正在测试各下载节点的速度..."));
    m_downloadBtn->setEnabled(false);

    struct NodeProbe {
        QString url;
        double mbps = 0.0;
        bool usable = false;
    };

    QSharedPointer<QList<NodeProbe>> results = QSharedPointer<QList<NodeProbe>>::create();
    for (const QString &mirror : mirrors) {
        NodeProbe probe;
        probe.url = mirror;
        results->append(probe);
    }
    QSharedPointer<int> pending = QSharedPointer<int>::create(mirrors.size());

    // 每个节点从文件中部（8 MB 偏移）拉 1 MB 看实际速度：
    // 测的是和下载时一样的按偏移分段请求，只放行开头的节点会直接失败，
    // 不会被误当成"最快节点"选中。慢节点会超时被中断，但收到的字节仍然算数。
    const qint64 probeOffset = 8LL * 1024 * 1024;
    for (const QString &mirror : mirrors) {
        QNetworkRequest request{QUrl(mirror)};
        request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("BlockBox/1.0"));
        request.setRawHeader("Range", QByteArray("bytes=")
                                 + QByteArray::number(probeOffset) + '-'
                                 + QByteArray::number(probeOffset + 1024 * 1024 - 1));
        request.setAttribute(QNetworkRequest::Http2AllowedAttribute, false);
        request.setTransferTimeout(6000);
        QNetworkReply *reply = m_probeNam->get(request);
        auto *timer = new QElapsedTimer;
        timer->start();

        connect(reply, &QNetworkReply::finished, this,
            [this, reply, results, pending, mirror, timer, mirrors]() {
                const qint64 elapsedMs = qMax<qint64>(1, timer->elapsed());
                delete timer;

                const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
                const qint64 bytes = reply->readAll().size();
                reply->deleteLater();

                const double mbps = (bytes / (1024.0 * 1024.0)) / (elapsedMs / 1000.0);
                for (NodeProbe &probe : *results) {
                    if (probe.url == mirror) {
                        probe.mbps = mbps;
                        // 必须真正按偏移返回 206 才算可用：200 表示服务器无视了 Range，
                        // 不能用于多线程分段下载
                        probe.usable = (status == 206) && bytes > 0;
                        break;
                    }
                }

                if (--(*pending) > 0)
                    return;

                QList<NodeProbe> ordered;
                for (const NodeProbe &probe : *results) {
                    if (probe.usable)
                        ordered.append(probe);
                }
                std::sort(ordered.begin(), ordered.end(),
                          [](const NodeProbe &a, const NodeProbe &b) { return a.mbps > b.mbps; });

                m_attemptQueue.clear();
                for (const NodeProbe &probe : ordered)
                    m_attemptQueue << probe.url;
                for (const QString &mirror : mirrors) {
                    if (!m_attemptQueue.contains(mirror))
                        m_attemptQueue << mirror; // 测速失败的节点放最后，仍给一次机会
                }

                // 把测到的速度写进节点下拉，用户能直接看出哪条快
                for (int i = 1; i < m_nodeCombo->count(); ++i) {
                    const QString url = m_nodeCombo->itemData(i).toString();
                    QString text = BedrockVersionService::mirrorLabel(url);
                    for (const NodeProbe &probe : *results) {
                        if (probe.url != url)
                            continue;
                        text += probe.usable
                            ? tr(" · %1 MB/s").arg(probe.mbps, 0, 'f', 1)
                            : tr(" · 不可用");
                        break;
                    }
                    m_nodeCombo->setItemText(i, text);
                }

                m_progressBar->setRange(0, 100);
                m_progressBar->setValue(0);
                if (ordered.isEmpty()) {
                    // 测速全部失败（可能只是测速这一下被限流）：仍然按默认顺序直接试
                    m_attemptQueue.clear();
                    for (const QString &mirror : mirrors)
                        m_attemptQueue << mirror;
                    m_progressLabel->setText(tr("节点测速没成功，直接按默认节点尝试下载..."));
                    beginDownloadAttempt();
                    return;
                }

                m_progressLabel->setText(tr("已选中最快节点 %1（%2 MB/s），开始下载...")
                                             .arg(BedrockVersionService::mirrorLabel(ordered.first().url))
                                             .arg(ordered.first().mbps, 0, 'f', 1));
                beginDownloadAttempt();
            });
    }
}

void BedrockVersionDetailPage::beginDownloadAttempt()
{
    if (m_attemptQueue.isEmpty())
        return;
    const QString packageUrl = m_attemptQueue.first();
    const QString savePath = m_pendingPackagePath;

    DownloadTaskManager *mgr = DownloadTaskManager::instance();
    if (m_activeTaskId.isEmpty()) {
        m_activeTaskId = mgr->addTask(QFileInfo(savePath).fileName(),
                                      QFileInfo(savePath).absolutePath(),
                                      m_entry.version, QStringList() << QStringLiteral("bedrock"));
    }
    if (!m_activeTaskId.isEmpty())
        mgr->updateTaskStatus(m_activeTaskId, DownloadTaskStatus::Downloading, tr("连接中..."));

    m_downloader = new MultiThreadDownloader(this);
    m_downloadTimer.start();
    connect(m_downloader, &MultiThreadDownloader::downloadProgress, this,
        [this, nodeLabel = BedrockVersionService::mirrorLabel(packageUrl)](const QString &,
                                                                          qint64 received,
                                                                          qint64 total) {
            if (total > 0) {
                const int pct = static_cast<int>((received * 100) / total);
                const double secs = m_downloadTimer.elapsed() / 1000.0;
                const double mbps = secs > 0.5 ? (received / (1024.0 * 1024.0)) / secs : 0.0;
                m_progressBar->setRange(0, 100);
                m_progressBar->setVisible(true);
                m_progressBar->setValue(pct);
                m_progressLabel->setText(tr("正在从 %1 下载... %2 / %3 · %4 MB/s")
                                             .arg(nodeLabel,
                                                  formatFileSize(received),
                                                  formatFileSize(total))
                                             .arg(mbps, 0, 'f', 2));
                DownloadTaskManager::instance()->updateTaskProgressPercent(m_activeTaskId, pct);
                DownloadTaskManager::instance()->updateTaskFileProgress(m_activeTaskId,
                                                                        QString(), received, total);
            }
        });
    connect(m_downloader, &MultiThreadDownloader::downloadCompleted, this,
        [this](const QString &, const QString &path) {
            DownloadTaskManager *mgr = DownloadTaskManager::instance();
            mgr->updateTaskProgressPercent(m_activeTaskId, 100);
            mgr->updateTaskStatus(m_activeTaskId, DownloadTaskStatus::Completed, tr("下载完成"));
            m_activeTaskId.clear();
            m_attemptQueue.clear();

            m_progressBar->setRange(0, 100);
            m_progressBar->setVisible(true);
            m_progressBar->setValue(100);
            m_progressLabel->setText(tr("下载完成: %1").arg(path));
            NotificationManager::showSuccess(this, tr("基岩版安装包下载完成。"), 6000);

            m_downloader->deleteLater();
            m_downloader = nullptr;
            m_openFolderBtn->setVisible(true);
            m_downloadBtn->setEnabled(true);

            verifyDownloadedPackage(path);
        });
    connect(m_downloader, &MultiThreadDownloader::downloadFailed, this,
        [this](const QString &, const QString &error) {
            m_downloader->deleteLater();
            m_downloader = nullptr;

            // 这个节点不可用（403 / 连不上）：换下一个节点接着下
            if (m_attemptQueue.size() > 1) {
                const QString failedNode = BedrockVersionService::mirrorLabel(m_attemptQueue.takeFirst());
                m_progressBar->setVisible(true);
                m_progressBar->setValue(0);
                m_progressLabel->setText(tr("节点 %1 不可用，正在换下一个节点重试...").arg(failedNode));
                QTimer::singleShot(800, this, [this]() {
                    if (!m_downloader)
                        beginDownloadAttempt();
                });
                return;
            }

            if (!m_activeTaskId.isEmpty()) {
                DownloadTaskManager::instance()->updateTaskStatus(m_activeTaskId,
                                                                  DownloadTaskStatus::Failed, error);
                m_activeTaskId.clear();
            }

            m_progressBar->setVisible(true);
            m_progressBar->setValue(0);
            m_progressLabel->setText(tr("下载失败: %1").arg(error));
            NotificationManager::showErrorWithNetworkCheck(this, tr("基岩版安装包下载失败: %1").arg(error));
            m_downloadBtn->setEnabled(true);
        });

    m_progressBar->setRange(0, 100);
    m_progressBar->setVisible(true);
    m_progressBar->setValue(0);
    m_progressLabel->setText(tr("正在从 %1 下载...")
                                 .arg(BedrockVersionService::mirrorLabel(packageUrl)));
    m_downloadBtn->setEnabled(false);

    // 商店 CDN 对并发连接不友好：连接太多反而频繁被掐断，4 路就够跑满带宽了
    const int threads = qMin(SettingsManager::instance()->getDownloadThreadCount(), 4);
    m_downloader->startDownload(packageUrl, savePath, threads,
                                m_activeTaskId, QStringLiteral("BlockBox/1.0"));
}

void BedrockVersionDetailPage::verifyDownloadedPackage(const QString &packagePath)
{
    if (!QFile::exists(packagePath)) {
        NotificationManager::showInfo(this, tr("安装包文件不存在，请重新下载。"));
        return;
    }

    const QString expected = m_entry.packageMd5.trimmed().toLower();
    if (expected.isEmpty()) {
        // 没有校验值（非 mcappx 源）时直接安装
        installPackage(packagePath, !autoInstallEnabled());
        return;
    }

    m_progressLabel->setText(tr("正在校验安装包完整性（文件较大时需要十几秒）..."));
    m_progressBar->setVisible(true);
    m_progressBar->setRange(0, 0); // 忙碌指示
    m_downloadBtn->setEnabled(false);

    QProcess *process = new QProcess(this);
    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
        [this, process, packagePath, expected](int exitCode, QProcess::ExitStatus) {
            // certutil 的输出走系统本地编码，只从中提取 32 位十六进制即可
            const QString output = QString::fromLocal8Bit(process->readAllStandardOutput())
                                   + QString::fromLocal8Bit(process->readAllStandardError());
            process->deleteLater();
            m_progressBar->setRange(0, 100);
            m_progressBar->setValue(100);
            m_downloadBtn->setEnabled(true);

            const QString actual = extractMd5FromCertUtil(output);
            if (exitCode == 0 && !actual.isEmpty() && actual == expected) {
                m_progressLabel->setText(tr("安装包校验通过。"));
                installPackage(packagePath, !autoInstallEnabled());
                return;
            }

            m_progressLabel->setText(tr("安装包校验失败: %1").arg(packagePath));
            const auto ret = AppMessageBox::question(this, tr("安装包校验失败"),
                tr("下载的安装包和官方校验值对不上，多半是下载过程中断了。\n\n"
                   "是否删除这个文件并重新下载？"),
                AppMessageBox::Yes | AppMessageBox::No, AppMessageBox::Yes);
            if (ret == AppMessageBox::Yes) {
                QFile::remove(packagePath);
                startDownload();
            }
        });

    process->start(QStringLiteral("certutil.exe"),
                   QStringList() << QStringLiteral("-hashfile") << packagePath
                                 << QStringLiteral("MD5"));
}

bool BedrockVersionDetailPage::autoInstallEnabled() const
{
    return m_autoInstallCheck && m_autoInstallCheck->isChecked();
}

void BedrockVersionDetailPage::installPackage(const QString &packagePath, bool askConfirm)
{
    if (askConfirm) {
        const auto ret = AppMessageBox::question(this, tr("安装基岩版"),
            tr("是否立即将下载的基岩版安装到本机？\n\n%1\n\n（将通过 Add-AppxPackage 安装，"
               "安装完成后即可在「基岩版」模式下启动游戏。）").arg(packagePath),
            AppMessageBox::Yes | AppMessageBox::No, AppMessageBox::Yes);
        if (ret != AppMessageBox::Yes)
            return;
    } else {
        NotificationManager::showSuccess(this, tr("安装包已就绪，开始自动安装。"), 5000);
    }

    m_progressLabel->setText(tr("正在安装，请稍候（大包可能需要几分钟）..."));
    m_progressBar->setVisible(true);
    m_progressBar->setRange(0, 0);
    m_downloadBtn->setEnabled(false);

    QProcess *process = new QProcess(this);
    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
        [this, process, packagePath](int exitCode, QProcess::ExitStatus) {
            const QString output = QString::fromLocal8Bit(process->readAllStandardOutput()) +
                                   QString::fromLocal8Bit(process->readAllStandardError());
            process->deleteLater();
            m_downloadBtn->setEnabled(true);
            m_progressBar->setRange(0, 100);

            if (exitCode == 0) {
                m_progressBar->setValue(100);
                m_progressLabel->setText(tr("安装完成，可以启动基岩版了。"));
                NotificationManager::showSuccess(this, tr("基岩版安装成功！"), 7000);

                // 装完立刻重新检测一次，基岩版模式不用重启启动器就能识别
                BedrockLauncher::instance()->isInstalled();

                // 安装只是第一步，顺手把「新游戏」建好，别让用户卡在实例管理里自己找
                const QString instanceName = tr("基岩版 %1").arg(m_entry.version);
                const auto createRet = AppMessageBox::question(this, tr("创建实例"),
                    tr("基岩版已安装完成。\n\n是否立即创建一个「%1」实例，并进入实例管理启动游戏？")
                        .arg(instanceName),
                    AppMessageBox::Yes | AppMessageBox::No, AppMessageBox::Yes);
                if (createRet == AppMessageBox::Yes) {
                    BedrockInstanceManager *mgr = BedrockInstanceManager::instance();
                    mgr->ensureInitialized();
                    const QVector<BedrockInstance> existing = mgr->instances();
                    QString targetId;
                    if (existing.size() == 1 && existing.first().name == tr("默认实例")) {
                        // 首次安装：自动建的占位实例直接改名，避免堆两个空实例
                        targetId = existing.first().id;
                        mgr->renameInstance(targetId, instanceName);
                    } else {
                        targetId = mgr->createInstance(instanceName).id;
                    }
                    if (!targetId.isEmpty()) {
                        QString activateErr;
                        mgr->activateInstance(targetId, &activateErr);
                    }
                    emit instanceCreateRequested();
                }
            } else {
                m_progressBar->setValue(0);
                const QString detail = output.trimmed().right(400);
                const QString hint = describeAppxFailure(output);
                m_progressLabel->setText(tr("安装失败（错误码 %1）。").arg(exitCode));
                NotificationManager::showError(this,
                    hint.isEmpty()
                        ? tr("基岩版安装失败:\n%1\n\n提示：若为预览版（Beta/Preview），"
                             "需要已登录微软商店账号并开启开发人员模式。").arg(detail)
                        : tr("基岩版安装失败:\n%1\n\n%2").arg(hint, detail),
                    10000);
            }
        });

    const QString script = QStringLiteral("Add-AppxPackage -Path '%1'").arg(
        QString(packagePath).replace(QLatin1Char('\''), QStringLiteral("''")));
    process->start(QStringLiteral("powershell.exe"),
                   QStringList() << QStringLiteral("-NoProfile")
                                 << QStringLiteral("-ExecutionPolicy")
                                 << QStringLiteral("Bypass")
                                 << QStringLiteral("-Command") << script);
}

// ────────────────────────────────────────────────────────────
// 其它槽
// ────────────────────────────────────────────────────────────

void BedrockVersionDetailPage::onBrowseSavePathClicked()
{
    const QString dir = QFileDialog::getExistingDirectory(this, tr("选择下载保存目录"), saveDir());
    if (dir.isEmpty())
        return;
    m_savePathCombo->setCurrentText(dir);
    const QString path = m_savePathCombo->currentData().toString();
    if (path != dir) {
        // 用浏览目录直接作为保存位置（优先已有项，否则追加）
        const int idx = m_savePathCombo->findData(dir);
        if (idx >= 0)
            m_savePathCombo->setCurrentIndex(idx);
        else
            m_savePathCombo->addItem(QFileInfo(dir).fileName(), dir);
    }
}

void BedrockVersionDetailPage::onOpenFolderClicked()
{
    const QString dir = saveDir();
    QDir d(dir);
    if (!d.exists())
        d.mkpath(QStringLiteral("."));
    QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
}

void BedrockVersionDetailPage::onLinkClicked(QListWidgetItem *item)
{
    if (item)
        openCloudLink(m_linksList->row(item));
}

void BedrockVersionDetailPage::openCloudLink(int index)
{
    if (index < 0 || index >= m_links.size())
        return;
    const QUrl url(m_links[index].url);
    if (!url.isValid())
        return;
    // 不在方块盒子里打开网页：直接交给系统浏览器 / 对应网盘 App
    if (!QDesktopServices::openUrl(url))
        NotificationManager::showError(this, tr("打不开这个网盘链接，请检查网络或浏览器设置"));
}

// ────────────────────────────────────────────────────────────
// 辅助
// ────────────────────────────────────────────────────────────

void BedrockVersionDetailPage::loadInstanceFolders()
{
    m_savePathCombo->blockSignals(true);
    m_savePathCombo->clear();

    const QList<InstanceFolderInfo> folders = SettingsManager::instance()->getInstanceFolders();
    int defaultIndex = 0;
    for (int i = 0; i < folders.size(); ++i) {
        const InstanceFolderInfo &folder = folders[i];
        m_savePathCombo->addItem(folder.name, folder.path);
        if (folder.isDefault)
            defaultIndex = i;
    }
    if (folders.isEmpty()) {
        const QString appDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        m_savePathCombo->addItem(tr("默认目录"), appDir);
    }
    m_savePathCombo->setCurrentIndex(defaultIndex);
    m_savePathCombo->blockSignals(false);
}

void BedrockVersionDetailPage::updateDetailInfo()
{
    if (m_entry.version.isEmpty()) {
        m_versionInfoLabel->setText(tr("暂无版本信息"));
        return;
    }

    QString info = tr("版本: %1\n类型: %2 · 来源: %3")
                       .arg(m_entry.version, versionTypeName(m_entry.type),
                            BedrockVersionService::sourceDisplayName(m_entry.source));
    if (!m_entry.date.isEmpty())
        info += QStringLiteral("\n日期: %1").arg(m_entry.date);
    if (!m_entry.size.isEmpty())
        info += QStringLiteral("\n大小: %1").arg(m_entry.size);
    if (isMcappx()) {
        if (m_entry.hasDirectPackage)
            info += QStringLiteral("\n架构: %1").arg(m_entry.packageArch);
        else
            info += QStringLiteral("\n该版本暂未提供可直接下载的安装包。");
    }
    m_versionInfoLabel->setText(info);
}

void BedrockVersionDetailPage::populateLinks()
{
    m_linksList->clear();
    const QColor themeColor(ThemeManager::instance()->currentThemeColor());

    for (int i = 0; i < m_links.size(); ++i) {
        const BedrockCloudLink &link = m_links[i];
        QListWidgetItem *item = new QListWidgetItem(m_linksList);
        item->setData(Qt::UserRole, i);

        // 网盘线路卡片：与版本列表同一套 modCardListItem 外观
        QWidget *card = new QWidget(m_linksList);
        card->setObjectName("modCardListItem");
        card->setProperty("cardRole", "container");
        card->setProperty("flatCard", true);
        card->setFixedHeight(68);
        card->setCursor(Qt::PointingHandCursor);

        QHBoxLayout *row = new QHBoxLayout(card);
        row->setContentsMargins(12, 10, 12, 10);
        row->setSpacing(10);

        QLabel *iconLabel = new QLabel(card);
        iconLabel->setObjectName("modCardIcon");
        iconLabel->setFixedSize(40, 40);
        iconLabel->setAlignment(Qt::AlignCenter);
        const QString cloudName = link.name.trimmed();
        iconLabel->setText(cloudName.isEmpty() ? QStringLiteral("?")
                                               : cloudName.left(1).toUpper());

        QVBoxLayout *infoLayout = new QVBoxLayout();
        infoLayout->setContentsMargins(0, 0, 0, 0);
        infoLayout->setSpacing(4);

        QLabel *nameLabel = new QLabel(cloudName, card);
        nameLabel->setObjectName("modCardName");
        nameLabel->setProperty("cardRole", "name");
        infoLayout->addWidget(nameLabel);

        QHBoxLayout *chipsLayout = new QHBoxLayout();
        chipsLayout->setContentsMargins(0, 0, 0, 0);
        chipsLayout->setSpacing(6);
        if (!link.password.isEmpty()) {
            QLabel *codeChip = new QLabel(tr("提取码: %1").arg(link.password), card);
            codeChip->setObjectName("modChip");
            codeChip->setProperty("cardRole", "chip");
            chipsLayout->addWidget(codeChip);
        }
        chipsLayout->addStretch();
        infoLayout->addLayout(chipsLayout);

        row->addWidget(iconLabel);
        row->addLayout(infoLayout, 1);

        if (!link.password.isEmpty()) {
            QPushButton *copyBtn = new QPushButton(card);
            copyBtn->setObjectName("modCardActionBtn");
            copyBtn->setFixedSize(32, 32);
            copyBtn->setCursor(Qt::PointingHandCursor);
            copyBtn->setToolTip(tr("复制提取码"));
            copyBtn->setIcon(IconHelper::loadColoredIcon(QStringLiteral(":/Images/Icons/copy.svg"),
                                                         themeColor, 16));
            copyBtn->setIconSize(QSize(16, 16));
            connect(copyBtn, &QPushButton::clicked, this, [this, password = link.password]() {
                QGuiApplication::clipboard()->setText(password);
                NotificationManager::showSuccess(this, tr("提取码已复制: %1").arg(password));
            });
            row->addWidget(copyBtn);
        }

        QPushButton *openBtn = new QPushButton(tr("打开"), card);
        openBtn->setObjectName("instanceActionBtn");
        openBtn->setFixedHeight(32);
        openBtn->setCursor(Qt::PointingHandCursor);
        connect(openBtn, &QPushButton::clicked, this, [this, i]() { openCloudLink(i); });
        row->addWidget(openBtn);

        CardHoverReveal::attach(card);

        m_linksList->setItemWidget(item, card);
        item->setSizeHint(QSize(0, 68));
    }

    m_linksList->setVisible(!m_links.isEmpty());
    if (m_links.isEmpty()) {
        m_linksHintLabel->setText(tr("该版本暂无可用的网盘下载链接。"));
    } else {
        QString hint = tr("共 %1 条线路").arg(m_links.size());
        if (!m_resolvedAbi.isEmpty())
            hint += QStringLiteral(" · ") + abiDisplayName(m_resolvedAbi);
        hint += tr("，点选后交给系统浏览器下载，不在方块盒子内打开网页。");
        m_linksHintLabel->setText(hint);
    }

    if (m_pendingOpenAfterFetch && !m_links.isEmpty()) {
        m_pendingOpenAfterFetch = false;
        openCloudLink(0);
    }
}

void BedrockVersionDetailPage::fetchLinksForCurrentAbi()
{
    if (m_entry.version.isEmpty() || m_entry.source != QLatin1String("mcapks")
        || m_requestedAbi.isEmpty()) {
        return;
    }
    m_resolvedAbi.clear();
    m_links.clear();
    m_linksList->clear();
    m_linksList->setVisible(false);
    m_linksHintLabel->setText(tr("正在获取 %1网盘链接...").arg(abiDisplayName(m_requestedAbi)));
    BedrockVersionService::instance()->fetchDownloadLinks(m_entry.version, m_requestedAbi);
}

QString BedrockVersionDetailPage::saveDir() const
{
    const QString data = m_savePathCombo->currentData().toString();
    if (!data.isEmpty())
        return data;
    return m_savePathCombo->currentText();
}

QString BedrockVersionDetailPage::versionTypeName(BedrockVersionType type) const
{
    switch (type) {
    case BedrockVersionType::Release: return tr("正式版");
    case BedrockVersionType::Beta:    return tr("测试版");
    case BedrockVersionType::Preview: return tr("预览版");
    }
    return tr("未知");
}

QString BedrockVersionDetailPage::formatFileSize(qint64 bytes) const
{
    if (bytes < 1024)
        return QStringLiteral("%1 B").arg(bytes);
    if (bytes < 1024LL * 1024)
        return QStringLiteral("%1 KB").arg(bytes / 1024.0, 0, 'f', 1);
    if (bytes < 1024LL * 1024 * 1024)
        return QStringLiteral("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 1);
    return QStringLiteral("%1 GB").arg(bytes / (1024.0 * 1024.0 * 1024.0), 0, 'f', 2);
}

QString BedrockVersionDetailPage::abiDisplayName(const QString &abi) const
{
    if (abi == QLatin1String("v7a"))
        return tr("32 位（armeabi-v7a）");
    if (abi == QLatin1String("v8a"))
        return tr("64 位（arm64-v8a）");
    return abi;
}

bool BedrockVersionDetailPage::isMcappx() const
{
    return m_entry.source == QLatin1String("mcappx");
}

bool BedrockVersionDetailPage::isAndroidSource() const
{
    return !isMcappx();
}
