/**
 * @file   HorizonCatalog.h
 * @brief  Horizon 镜像目录（可选游戏版本清单）
 * @author BlockBox Team
 * @date   2026-12-05
 *
 * 2026-11-24 起 GitHub 对未登录用户隐藏 Horizon 仓库，官方改用
 * https://dl.playhorizon.dev 镜像，并给启动器一份带签名的目录
 * catalog.json：每个可安装版本、每个文件的路径、大小与 SHA-256。
 *
 * 官方启动器把这份目录只接在自己的界面里，命令行 `versions` 在镜像
 * 期间是空的。方块盒子直接读这份目录来列版本、下载安装，装好后的
 * versions/<tag>/.installed 与官方启动器完全一致，`prepare`/`play`
 * 仍然交给官方 CLI，行为与官方一致。
 */

#ifndef HORIZONCATALOG_H
#define HORIZONCATALOG_H

#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVector>

/// 目录里的一个文件
struct HorizonCatalogFile
{
    QString name;
    QString path;    ///< 相对镜像根目录的路径，例如 objects/<sha256>
    QString sha256;  ///< 期望哈希（小写）
    qint64 size = 0;
};

/// 目录里的一个版本
struct HorizonCatalogRelease
{
    QString tag;          ///< 安装目录名，例如 nightly-2026-12-03-8c40222-mirror.1
    QString title;        ///< 展示名，例如 Nightly 2026-12-03 · 8c40222 (mirror build 1)
    QString notes;
    QString publishedAt;
    QString commit;
    QVector<HorizonCatalogFile> files;

    bool isEmpty() const { return tag.isEmpty(); }
    HorizonCatalogFile file(const QString &name) const;
};

/**
 * @brief catalog.json 的拉取与解析
 */
class HorizonCatalog : public QObject
{
    Q_OBJECT

public:
    static HorizonCatalog *instance();

    /** 镜像根地址（catalog.json 的 bases[0]） */
    static QString mirrorBase();
    static QString catalogUrl();

    /** 拉取（force=false 且已有缓存时直接发 fetched 信号） */
    void fetch(bool force = false);

    bool isFetched() const { return m_fetched; }
    QString errorString() const { return m_error; }

    QVector<HorizonCatalogRelease> releases() const { return m_releases; }

    /** 最新可安装版本（目录按发布时间倒序给出）；没有时返回空 */
    HorizonCatalogRelease newest() const;

    /** 按 tag 找版本；找不到返回空 */
    HorizonCatalogRelease releaseByTag(const QString &tag) const;

    /** 当前系统能装的版本（跳过没有本平台包的） */
    QVector<HorizonCatalogRelease> installableReleases() const;

    /** 文件直链 */
    static QString fileUrl(const HorizonCatalogFile &file);

signals:
    void fetchedChanged();
    void fetchFailed(const QString &message);

private slots:
    void onReplyFinished();

private:
    explicit HorizonCatalog(QObject *parent = nullptr);
    void parse(const QByteArray &data);
    /** 依次尝试方块盒子镜像 / 官方目录 */
    void startNextRequest();

    static HorizonCatalog *s_instance;

    QNetworkAccessManager *m_manager = nullptr;
    QNetworkReply *m_reply = nullptr;
    QVector<HorizonCatalogRelease> m_releases;
    QString m_error;
    QStringList m_pendingUrls;
    int m_urlIndex = 0;
    bool m_fetched = false;
    bool m_fetching = false;
};

#endif // HORIZONCATALOG_H
