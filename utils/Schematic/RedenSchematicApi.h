/**
 * @file   RedenSchematicApi.h
 * @brief  Reden（redenmc.com）投影列表、搜索与下载
 * @author BlockBox Team
 * @date   2026-12-05
 *
 * 只读接入 Reden 公开接口（网页端同一套，无需登录）：
 *   - 列表：GET /api/mc-services/yisibite/ ?page=&pageSize=（最多 24）&order=downloads|createdAt
 *   - 搜索：GET /api/mc-services/litematica/search ?q=&page=&pageSize=
 *   - 详情：GET /api/mc-services/yisibite/{key}/info/{lang}（投影文件清单在这里）
 *   - 下载：GET /api/mc-services/yisibite/{key}/download/{n}，会 302 到文件站，
 *           文件站有防盗链，必须带 Referer: https://redenmc.com/；
 *           也有作者把文件放在网盘里（302 到 pan.quark.cn），这种只能去网站下载。
 *
 * 站点把投影分成两类：
 *   - LitematicaShare：作者上传了 .litematic，能直接下；
 *   - LitematicaGen：按尺寸参数在网站上现场生成，游客只能去网站生成。
 */
#pragma once

#include <QHash>
#include <QList>
#include <QObject>
#include <QSharedPointer>
#include <QString>
#include <QStringList>
#include <functional>

class QNetworkAccessManager;
class QNetworkReply;
class QFile;

/** Reden 投影里的一份附件（.litematic） */
struct RedenAttachmentInfo
{
    QString name;     // 文件名（含后缀）
    QString url;      // 原始地址（有防盗链，实际下载走 download 代理）
    qint64 size = 0;  // 字节数，未知为 0
    int index = 0;    // 下载代理里的序号（/download/{index}）

    bool isValid() const { return !name.trimmed().isEmpty(); }
};

/** 一条 Reden 投影 */
struct RedenSchematicInfo
{
    QString key;          // 详情页 slug，详情页 = /litematica/{key}
    QString name;         // 投影名
    QString type;         // LitematicaShare / LitematicaGen
    QString authorName;
    QString authorAvatar;
    QString summary;      // 简介（列表里常为空）
    QString description;  // 作者写的详细介绍（列表里常为空，详情接口才有）
    QString imageUrl;     // 封面图
    QStringList images;   // 详情里的预览图（可能为空）
    QString sourceLink;   // 作者原帖（B 站 / Discord 等，可能为空）
    QStringList versions; // 适配的游戏版本
    QStringList tags;     // 特性标签（世界吞噬者…）
    qint64 downloads = 0;
    int upVotes = 0;
    qint64 updatedAt = 0; ///< 毫秒时间戳
    QList<RedenAttachmentInfo> attachments; ///< 列表接口常为空，详情接口才全

    bool isValid() const
    {
        return !key.trimmed().isEmpty() && !name.trimmed().isEmpty();
    }
    /** 网站现场按参数生成：游客下不到文件，只能去网站生成 */
    bool isGenerator() const
    {
        return type.compare(QStringLiteral("LitematicaGen"), Qt::CaseInsensitive) == 0;
    }
    bool isShare() const
    {
        return type.compare(QStringLiteral("LitematicaShare"), Qt::CaseInsensitive) == 0;
    }
    /** 兼容版本给人看：取最新那个，例如 1.21.x */
    QString newestVersion() const { return versions.isEmpty() ? QString() : versions.last(); }
};

class RedenSchematicApi : public QObject
{
    Q_OBJECT

public:
    static RedenSchematicApi *instance();

    using ListCallback = std::function<void(const QList<RedenSchematicInfo> &items, int total,
                                            int page, int pageSize)>;
    using DetailCallback = std::function<void(const RedenSchematicInfo &item)>;
    using FailCallback = std::function<void(const QString &message, int httpStatus)>;

    /** 下载时要用户去网页端收尾（网盘 / 参数生成）时用的状态码 */
    static constexpr int kNeedsBrowserStatus = 302;

    /**
     * @brief 拉一页投影列表（关键字非空时走搜索接口）
     * @param order downloads（最热）/ createdAt（最新）
     * @param pageSize 站点上限 24，超过会静默截断
     */
    void fetchItems(int page, int pageSize, const QString &keyword, const QString &order,
                    ListCallback done, FailCallback fail = nullptr);

    /** 补一份投影的文件清单（列表接口不返回附件，点下载时再拉） */
    void fetchAttachments(const RedenSchematicInfo &item,
                          std::function<void(const QList<RedenAttachmentInfo> &)> done,
                          FailCallback fail = nullptr);

    /**
     * @brief 拉一份投影的完整信息（详细介绍 / 预览图 / 文件清单 / 统计）
     *
     * 列表接口只给封面和标签，详情接口才有作者介绍和截图；
     * 拿不到时把列表里的那份原样回调回去，页面至少还能显示基础信息。
     */
    void fetchDetail(const RedenSchematicInfo &item, DetailCallback done,
                     FailCallback fail = nullptr);

    /**
     * @brief 下载一份附件到 targetPath
     *
     * 走站点代理并自动跟随 302：落到文件站就直接写文件；
     * 落到网盘就回报 kNeedsBrowserStatus（由页面引导去浏览器）。
     *
     * @return 本次下载的编号（传给 cancelDownload 用来取消）；同步失败返回空串
     */
    QString downloadAttachment(const RedenSchematicInfo &item, int attachmentIndex,
                               const QString &targetPath,
                               std::function<void(qint64 received, qint64 total)> progress,
                               std::function<void()> done, FailCallback fail = nullptr,
                               std::function<void()> cancelled = {});

    /** 取消进行中的一次下载（downloadId 来自 downloadAttachment 的返回值） */
    void cancelDownload(const QString &downloadId);

    /** 详情页在网页端的地址 */
    static QString webUrlFor(const RedenSchematicInfo &item);

private:
    explicit RedenSchematicApi(QObject *parent = nullptr);

    struct DownloadContext
    {
        QString downloadId;
        RedenSchematicInfo item;
        int attachmentIndex = 1;
        QString targetPath;
        int hops = 0; ///< 已经跟了几次 302
        std::function<void(qint64, qint64)> progress;
        std::function<void()> done;
        FailCallback fail;
        std::function<void()> cancelled;
    };

    static QString siteBaseUrl();
    static QString apiBaseUrl();

    /** 发一次请求；302 由这里接着跟，落到文件才往文件里写 */
    void sendRequest(const QSharedPointer<DownloadContext> &ctx, const QUrl &url,
                     const QSharedPointer<QFile> &outFile,
                     const QSharedPointer<QByteArray> &errorBody);

    QNetworkAccessManager *m_net = nullptr;
    QHash<QString, QNetworkReply *> m_activeReplies;
    int m_nextDownloadId = 0;
};
