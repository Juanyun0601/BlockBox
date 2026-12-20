/**
 * @file   HorizonModsService.h
 * @brief  Rust 版资源下载：调用 Horizon 官方启动器的 mods search / mods install
 * @author BlockBox Team
 * @date   2026-12-06
 *
 * 方块盒子不自己维护模组/资源索引，直接让官方启动器去 Modrinth / Horizon 注册表
 * 搜索与安装：搜索结果由 `mods search --json` 给出，安装由 `mods install` 完成。
 * 安装时的 HORIZON_HOME 指向当前 Rust 实例，所以资源会落进该实例对应目录。
 */

#ifndef HORIZONMODSSERVICE_H
#define HORIZONMODSSERVICE_H

#include <QByteArray>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVector>

class QProcess;
class QTimer;
class HorizonDownload;
class QNetworkAccessManager;
class QNetworkReply;

struct HorizonModItem
{
    QString id;
    QString slug;
    QString title;
    QString summary;
    QString author;
    QString support;  ///< Works / Partly / No
    QString reason;   ///< 不兼容时的原因
    QString page;
    QString fileUrl;  ///< 网页里点下载拿到的文件地址（有的话直接用这个文件装，不再去 GitHub 重下）
    QString source;   ///< 来自哪个源：modrinth / horizon（安装要用同一个源）
    qint64 downloads = 0;
};

class HorizonModsService : public QObject
{
    Q_OBJECT

public:
    enum class Kind {
        Mod = 0,
        ResourcePack,
        ShaderPack,
        DataPack,
        Modpack
    };

    static HorizonModsService *instance();

    /** 搜索（query 为空时列出热门）；source 为 modrinth 或 horizon */
    void search(Kind kind, const QString &query = QString(),
                const QString &source = QStringLiteral("modrinth"));
    /** 安装到指定 Rust 实例；source 留空时用搜索结果自带的来源 */
    void install(const HorizonModItem &item, Kind kind, const QString &instanceId,
                 const QString &world = QString(),
                 const QString &source = QString());

    bool isSearching() const { return m_searchProcess != nullptr || m_indexReply != nullptr; }
    bool isInstalling() const { return m_installProcess != nullptr || m_installDownload != nullptr; }

    /** 官方支持状态的中文文案 */
    static QString supportText(const HorizonModItem &item);

signals:
    void searchFinished(bool ok, const QVector<HorizonModItem> &items,
                        const QString &message);
    void installLog(const QString &line);
    void installFinished(bool ok, const QString &message);

private:
    explicit HorizonModsService(QObject *parent = nullptr);

    QString launcherPath() const;
    static QString kindArgument(Kind kind);
    /** 手机端没有 Horizon 启动器：直接读官方注册表的索引（horizon-mods）来搜索 */
    void searchViaIndex(Kind kind, const QString &query);
    void applyIndexPayload(const QByteArray &payload);
    /** 启动官方启动器执行 mods install；localIndexPath 非空时读本地索引（文件已在本地，不再联网） */
    void startInstallProcess(const QString &exe, const QStringList &args,
                             const QString &instanceDirectory, const QString &itemId,
                             const QString &fallbackFileName, const QString &localIndexPath,
                             bool trackStagingProgress);
    /// 删掉这次安装临时落盘的下载文件和本地索引
    void cleanupInstallFiles();

    QProcess *m_searchProcess = nullptr;
    QProcess *m_installProcess = nullptr;
    QByteArray m_installBuffer;
    /** 网页下载安装时先下的资源文件 */
    HorizonDownload *m_installDownload = nullptr;
    QString m_installDownloadPath;
    QString m_installLocalIndexPath;
    /** 安装任务栏里对应的那条资源任务 */
    QString m_installTaskId;
    QTimer *m_installProgressTimer = nullptr;
    bool m_installCancelled = false;

    QNetworkAccessManager *m_indexNetwork = nullptr;
    QNetworkReply *m_indexReply = nullptr;
    QByteArray m_indexCache;
    qint64 m_indexFetchedMs = 0;
    Kind m_pendingKind = Kind::Mod;
    QString m_pendingQuery;
};

#endif // HORIZONMODSSERVICE_H
