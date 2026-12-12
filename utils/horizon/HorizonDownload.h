/**
 * @file   HorizonDownload.h
 * @brief  Horizon 运行时/游戏包的下载器（SHA-256 校验、进度、可取消）
 * @author BlockBox Team
 * @date   2026-12-05
 */

#ifndef HORIZONDOWNLOAD_H
#define HORIZONDOWNLOAD_H

#include <QFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QObject>
#include <QString>
#include <QStringList>

class QCryptographicHash;

/**
 * @brief 单个文件的下载任务
 *
 * 官方镜像上的每个文件都带 SHA-256，下载完成后先算哈希再交给调用方，
 * 对不上就删文件并报错，避免把半个包或换过的包解压进运行时目录。
 */
class HorizonDownload : public QObject
{
    Q_OBJECT

public:
    explicit HorizonDownload(QObject *parent = nullptr);
    ~HorizonDownload() override;

    /**
     * @brief 开始下载
     * @param url         直链
     * @param destPath    保存路径（父目录自动创建）
     * @param expectedSha 期望的 SHA-256（小写，可为空表示不校验）
     * @param expectedSize 期望大小（0 表示未知，仅用于进度）
     */
    void start(const QString &url, const QString &destPath, const QString &expectedSha,
               qint64 expectedSize = 0);

    /**
     * @brief 多源下载：按顺序尝试候选地址，任一成功即结束
     *
     * 典型顺序是「方块盒子镜像 → 官方源」；镜像返回 404、超时或哈希不符时
     * 自动换下一个，全部失败才报错。
     */
    void start(const QStringList &urls, const QString &destPath, const QString &expectedSha,
               qint64 expectedSize = 0);

    void abort();
    bool isRunning() const;
    QString destination() const { return m_destPath; }

signals:
    /** 已下载 / 总大小（总大小未知时为 -1） */
    void progress(qint64 received, qint64 total);
    /** 成功：文件已在 destPath 且哈希匹配 */
    void finished(bool ok, const QString &error, const QString &destPath);
    /** 切换到下一个候选源（用于日志里说明「镜像失败，改用官方源」） */
    void sourceChanged(const QString &url);

private slots:
    void onReadyRead();
    void onReplyFinished();
    void onReplyError(QNetworkReply::NetworkError code);

private:
    void cleanup();
    void fail(const QString &message);
    void beginCurrentUrl();
    void retryNextUrl(const QString &reason);

    QNetworkAccessManager *m_manager = nullptr;
    QNetworkReply *m_reply = nullptr;
    QFile m_file;
    QCryptographicHash *m_hash = nullptr;
    QStringList m_urls;
    int m_urlIndex = 0;
    QString m_url;
    QString m_destPath;
    QString m_expectedSha;
    qint64 m_expectedSize = 0;
    qint64 m_received = 0;
    QString m_lastError;
    bool m_finished = false;
};

#endif // HORIZONDOWNLOAD_H
