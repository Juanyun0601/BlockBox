/**
 * @file   BedrockVersionDetailPage.h
 * @brief  基岩版版本详情页 — 顶部与 Java 版一致的信息填写区（不含加载器），下方为详情信息
 * @author BlockBox Team
 *
 * 入口：基岩版下载页点击版本卡片进入。
 *
 * 电脑端 Windows 版（mcappx）：
 *   文件名 / 保存位置 / 下载节点 / 下载按钮，与 Java 版填写区一致。
 * Android 版（mcapks / bbk）：
 *   页面内直接选择 64 位 / 32 位架构和网盘线路，点开后在系统浏览器下载，
 *   不使用内置网页窗口；数据来自 mcapks.net 接口。
 */

#pragma once

#include <QComboBox>
#include <QElapsedTimer>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QProgressBar>
#include <QPushButton>
#include <QStringList>
#include <QVector>
#include <QWidget>

#include "utils/bedrock/BedrockVersionService.h"

class MultiThreadDownloader;
class QNetworkAccessManager;
class CustomCheckBox;

class BedrockVersionDetailPage : public QWidget
{
    Q_OBJECT

public:
    explicit BedrockVersionDetailPage(QWidget *parent = nullptr);
    ~BedrockVersionDetailPage() override;

    /// 设置当前版本条目并刷新页面内容
    void setVersionEntry(const BedrockVersionEntry &entry);

signals:
    /// 安装完成并建好实例后发出：由主窗口切到基岩版实例管理页
    void instanceCreateRequested();

private slots:
    void onDownloadClicked();
    void onBrowseSavePathClicked();
    void onOpenFolderClicked();
    void onLinkClicked(QListWidgetItem *item);
    void onArchitectureChanged();
    void onDownloadLinksFetched(const QString &version, const QString &abi,
                                const QString &resolvedType,
                                const QVector<BedrockCloudLink> &links);
    void onDownloadLinksFailed(const QString &version, const QString &abi,
                               const QString &error);

private:
    void initUI();
    void loadInstanceFolders();
    void updateDetailInfo();
    void populateLinks();
    void fetchLinksForCurrentAbi();
    void startDownload();
    void probeNodeSpeeds();
    void beginDownloadAttempt();
    void verifyDownloadedPackage(const QString &packagePath);
    void installPackage(const QString &packagePath, bool askConfirm);
    /// 是否开启了「下载完自动安装」
    bool autoInstallEnabled() const;
    QString saveDir() const;
    QString versionTypeName(BedrockVersionType type) const;
    QString formatFileSize(qint64 bytes) const;
    QString abiDisplayName(const QString &abi) const;
    bool isMcappx() const;
    bool isAndroidSource() const;
    /// 在系统浏览器里打开指定网盘链接（不使用内置网页窗口）
    void openCloudLink(int index);

    // 顶部（与 Java 版一致，不含加载器）
    QLineEdit *m_fileNameEdit;
    QComboBox *m_savePathCombo;
    QPushButton *m_addFolderBtn;
    QPushButton *m_downloadBtn;
    /// 下载节点选择：自动测速 / 指定某个 CDN 节点
    QComboBox *m_nodeCombo;
    /// 下载完自动安装开关
    CustomCheckBox *m_autoInstallCheck = nullptr;
    /// 电脑端（mcappx Windows 版）的下载填写区，Android 版时整块隐藏
    QWidget *m_desktopControls = nullptr;

    // 下方详情信息
    QLabel *m_versionInfoLabel;
    /// 安装包架构选择（仅 mcapks 源：64 位 / 32 位）
    QWidget *m_abiWidget = nullptr;
    QComboBox *m_abiCombo = nullptr;
    /// 网盘线路面板（Android 版）
    QWidget *m_linksPanel = nullptr;
    QLabel *m_linksHintLabel = nullptr;
    QListWidget *m_linksList;
    QProgressBar *m_progressBar;
    QLabel *m_progressLabel;
    QPushButton *m_openFolderBtn;

    // 数据
    BedrockVersionEntry m_entry;
    QVector<BedrockCloudLink> m_links;
    MultiThreadDownloader *m_downloader = nullptr;
    QString m_activeTaskId;
    bool m_pendingOpenAfterFetch;
    /// 当前 / 建议的安装包架构（v8a / v7a）以及接口实际返回的架构
    QString m_requestedAbi;
    QString m_resolvedAbi;

    /// 待尝试的下载节点队列（第一个正在下载，失败后换下一个）
    QStringList m_attemptQueue;
    /// 节点测速用的独立网络管理器
    QNetworkAccessManager *m_probeNam = nullptr;
    /// 下载计时（用于显示实时速度）
    QElapsedTimer m_downloadTimer;
    /// 本次要下载到的完整路径（重试备用节点时复用）
    QString m_pendingPackagePath;
};
