#pragma once

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QSet>
#include <QString>
#include <QVector>

class QFile;

// 多线程分段下载器：
// - 分段数据随下载流式落盘（不整段缓存于内存）
// - 单个分段失败（超时/断连等）自动从断点续传重试，不再拖垮整个下载
class MultiThreadDownloader : public QObject
{
    Q_OBJECT

public:
    explicit MultiThreadDownloader(QObject *parent = nullptr);
    ~MultiThreadDownloader();

    void startDownload(const QString &url, const QString &savePath, int threadCount,
                       const QString &taskId, const QString &userAgent = QString());
    void cancelDownload();

signals:
    void downloadProgress(const QString &taskId, qint64 bytesReceived, qint64 bytesTotal);
    void downloadCompleted(const QString &taskId, const QString &savePath);
    void downloadFailed(const QString &taskId, const QString &error);

private:
    void fetchFileSize(int attempt = 0);
    void startSegmentDownloads();
    void requestSegment(int index);
    bool consumeReplyData(int index, QNetworkReply *reply, int status);
    void onSegmentFinished();
    void finalizeSegment(int index);
    void retrySegment(int index, const QString &reason);
    void mergeSegments();
    void cleanup();
    void failDownload(const QString &error);
    void updateProgress();
    qint64 segmentLength(int index) const;

    struct Segment {
        int index = 0;
        qint64 start = 0;
        qint64 end = 0;
        QString tempPath;
        QNetworkReply *reply = nullptr;
        QFile *file = nullptr;
        qint64 received = 0;    // 本分段已落盘字节数（续传点）
        qint64 progressMark = 0; // 上次判定「有进展」时的续传点（用于判断是否白重试）
        qint64 pendingSkip = 0; // 当前请求需丢弃的前导字节（服务器忽略 Range 时）
        QString lastError;
        int retries = 0;
        bool completed = false;
    };

    QNetworkAccessManager *m_networkManager;
    QString m_url;
    QString m_savePath;
    QString m_taskId;
    QString m_userAgent;
    qint64 m_fileSize;
    int m_threadCount;
    bool m_cancelled;
    bool m_finished;

    QVector<Segment> m_segments;
    int m_completedSegments;
    QSet<QNetworkReply*> m_activeReplies;
    QString m_tempDir;

    static const int kMaxSegmentRetries = 10;
};
