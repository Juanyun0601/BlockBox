/**
 * @file   HorizonGameInstaller.h
 * @brief  Rust 版游戏本体的下载与安装（按镜像目录条目落地）
 * @author BlockBox Team
 * @date   2026-12-05
 *
 * 官方 CLI 在 GitHub 隐藏 Horizo n 期间列不出、也装不了游戏本体，
 * 但镜像目录里每个版本都给了文件路径、大小和 SHA-256。这里按官方
 * 启动器的安装布局自己落盘：解压到 runtime/versions/<tag>/ 并写
 * 空的 .installed 标记——之后的 prepare / play 仍交给官方 CLI，
 * 它认的就是这个标记。
 */

#ifndef HORIZONGAMEINSTALLER_H
#define HORIZONGAMEINSTALLER_H

#include <QObject>
#include <QString>
#include <QVector>

class HorizonDownload;

struct HorizonBuild
{
    QString tag;
    QString title;        ///< 展示名（目录里的标题，本地版本用 tag）
    QString mcVersion;    ///< 对应的原版版本，例如 26.3
    QString publishedAt;
    bool installed = false;
    bool prepared = false;
    bool hasSounds = false;
    bool available = false;  ///< 镜像目录里还能下到
    qint64 downloadSize = 0;
};

class HorizonGameInstaller : public QObject
{
    Q_OBJECT

public:
    static HorizonGameInstaller *instance();

    /** 已安装的版本（本地扫描，不联网） */
    QVector<HorizonBuild> installedBuilds() const;

    /** 最近安装的版本 tag；没有返回空 */
    QString newestInstalledTag() const;

    /** 合并"已安装"与"可安装"：界面统一展示 */
    QVector<HorizonBuild> allBuilds() const;

    bool isInstalling() const { return m_installing; }
    QString installingTag() const { return m_tag; }

    /** 从镜像目录安装指定版本 */
    void install(const QString &tag);

    /** 删除已安装的版本（官方 CLI 的 remove 在镜像期同样不可用，直接删目录） */
    bool removeBuild(const QString &tag);

    void abort();

signals:
    void progress(const QString &stage, int percent);
    void installFinished(const QString &tag, bool ok, const QString &message);
    void logLine(const QString &line);

private slots:
    void onDownloadProgress(qint64 received, qint64 total);
    void onDownloadFinished(bool ok, const QString &error, const QString &path);

private:
    explicit HorizonGameInstaller(QObject *parent = nullptr);

    void finish(bool ok, const QString &message);
    static QString findTopFolder(const QString &unpackedDir);
    static bool looksLikeGameDir(const QString &dir);

    static HorizonGameInstaller *s_instance;

    HorizonDownload *m_download = nullptr;
    QString m_tag;
    QString m_archivePath;
    bool m_installing = false;
};

#endif // HORIZONGAMEINSTALLER_H
