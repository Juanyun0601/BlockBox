/**
 * @file   BedrockVersionDetailPage.h
 * @brief  基岩版版本详情页 — 顶部与 Java 版一致的信息填写区（不含加载器），下方为详情信息
 * @author BlockBox Team
 *
 * 入口：基岩版下载页点击版本卡片进入。
 *
 * 顶部（参考 Java 版 LoaderDetailPage）：
 *   文件名 / 保存位置 / 下载按钮，无加载器选择。
 * 下方：
 *   版本详情信息、网盘链接（Android）、下载进度、返回/打开目录。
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
    void onLinkClicked();
    void onCopyPasswordClicked();
    void onDownloadLinksFetched(const QString &version, const QVector<BedrockCloudLink> &links);
    void onDownloadLinksFailed(const QString &version, const QString &error);

private:
    void initUI();
    void loadInstanceFolders();
    void updateDetailInfo();
    void populateLinks();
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
    bool isMcappx() const;

    // 顶部（与 Java 版一致，不含加载器）
    QLineEdit *m_fileNameEdit;
    QComboBox *m_savePathCombo;
    QPushButton *m_addFolderBtn;
    QPushButton *m_downloadBtn;
    /// 下载节点选择：自动测速 / 指定某个 CDN 节点
    QComboBox *m_nodeCombo;
    /// 下载完自动安装开关
    CustomCheckBox *m_autoInstallCheck = nullptr;

    // 下方详情信息
    QLabel *m_versionInfoLabel;
    QListWidget *m_linksList;
    QPushButton *m_copyPasswordBtn;
    QProgressBar *m_progressBar;
    QLabel *m_progressLabel;
    QPushButton *m_openFolderBtn;

    // 数据
    BedrockVersionEntry m_entry;
    QVector<BedrockCloudLink> m_links;
    MultiThreadDownloader *m_downloader;
    QString m_activeTaskId;
    bool m_pendingOpenAfterFetch;

    /// 待尝试的下载节点队列（第一个正在下载，失败后换下一个）
    QStringList m_attemptQueue;
    /// 节点测速用的独立网络管理器
    QNetworkAccessManager *m_probeNam = nullptr;
    /// 下载计时（用于显示实时速度）
    QElapsedTimer m_downloadTimer;
    /// 本次要下载到的完整路径（重试备用节点时复用）
    QString m_pendingPackagePath;
};
