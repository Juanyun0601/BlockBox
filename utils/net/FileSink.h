#pragma once

// Ported from MultiMC launcher/net/FileSink.h (Apache-2.0)

#include "Sink.h"
#include <QFile>

namespace Net {
class FileSink : public Sink
{
public: /* con/des */
    FileSink(QString filename);
    virtual ~FileSink();

public: /* methods */
    JobStatus init(QNetworkRequest & request) override;
    JobStatus write(QByteArray & data) override;
    JobStatus abort() override;
    JobStatus finalize(QNetworkReply & reply) override;
    bool hasLocalData() override;

    /**
     * 断点续传开关（默认关闭）。
     *
     * 下载内容先落到 "<目标>.part"，校验通过后才整体改名成目标文件。打开开关后，
     * 半成品会被保留：失败 / 换源 / 重试时带 Range 头从断点接着下；服务器不支持
     * 分段（回 200 而不是 206）时判失败并清掉半成品，不会写出坏文件。
     *
     * 默认关闭的原因：这条链路是所有下载（游戏库、资源、整合包）的公共路径，
     * 需要先在真实镜像上验证 206 语义、重定向与校验器的组合后再打开。
     */
    void setResumeEnabled(bool enabled) { m_resumeEnabled = enabled; }
    bool resumeEnabled() const { return m_resumeEnabled; }

    /** 半成品文件路径（"<目标>.part"） */
    QString partFilePath() const;

    /** 重定向等场景需要丢掉半成品，避免把上一跳的响应体接进最终文件 */
    void discardPartialData() override;

protected: /* methods */
    virtual JobStatus initCache(QNetworkRequest &);
    virtual JobStatus finalizeCache(QNetworkReply &reply);

    /** 把已经落盘的半成品内容喂给校验器，保证续传后的哈希仍是整份文件的哈希 */
    bool feedExistingDataToValidators();

    void closePartFile(bool removeIt);

protected: /* data */
    QString m_filename;
    bool wroteAnyData = false;

    // 半成品文件：所有写入都落在这里，成功后再改名成目标文件
    std::unique_ptr<QFile> m_part_file;

    // 续传相关
    bool m_resumeEnabled = false;
    bool m_resuming = false;
    qint64 m_resumeOffset = 0;
    /** 本次请求的主机名：用来记住「不支持 Range」的镜像 */
    QString m_lastHost;
};
}
