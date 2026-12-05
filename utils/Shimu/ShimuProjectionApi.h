/**
 * @file   ShimuProjectionApi.h
 * @brief  拾木空间投影（.litematic / .schematic）列表与下载
 * @author BlockBox Team
 * @date   2026-11-27
 *
 * 只读接入拾木空间公开接口（网页端 /shimu/api 同一套）：
 *   - 分类：/forum/category/list
 *   - 列表：/forum/post/list?hasProjection=1（只取挂了投影文件的帖子）
 *   - 详情：/forum/post/{id}，投影文件从正文 HTML 的 re-file 块里取
 *   - 下载：免费投影有直链；付费投影走 /forum/post/{id}/resource（要已购买 + 已绑定账号）
 */
#pragma once

#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QSharedPointer>
#include <QString>
#include <QStringList>
#include <functional>

class QNetworkAccessManager;
class QNetworkReply;

/** 帖子里的一份投影文件 */
struct ShimuFileInfo
{
    QString name;      // 文件名（含后缀）
    QString url;       // 免费内容的直链；付费内容为空，要走资源接口
    qint64 size = 0;   // 字节数，未知为 0
    QString tag;       // 「投影」「存档」等标签（正文里自带）

    bool isValid() const { return !name.trimmed().isEmpty(); }
};

/** 一条投影帖（列表与详情共用） */
struct ShimuPostInfo
{
    int postId = 0;
    QString title;
    QString categoryName;
    QString authorName;
    QString authorAvatar; // 作者头像地址（可能为空）
    int userId = 0;
    QString summary;      // 帖子摘要（正文纯文本时更好读）
    QString createTime;
    bool isPaid = false;  // 付费内容
    double payAmount = 0.0;
    bool purchased = true; // 付费内容当前账号是否已购买
    int viewCount = 0;
    int likeCount = 0;
    int commentCount = 0;
    int collectCount = 0;
    int purchaseCount = 0;
    bool isFeatured = false; // 精华帖
    bool isTop = false;      // 置顶帖
    QString cover;           // 封面图地址（可能为空）
    QStringList imageUrls;   // 正文里的预览图（正视图 / 侧视图 / 俯视图…）
    QList<ShimuFileInfo> files;

    bool isValid() const { return postId > 0; }
    bool hasFile() const { return !files.isEmpty(); }
    /** 卡片 / 详情封面用：优先封面图，没有就取正文第一张预览图 */
    QString previewImageUrl() const
    {
        if (!cover.trimmed().isEmpty())
            return cover;
        return imageUrls.isEmpty() ? QString() : imageUrls.first();
    }
    qint64 totalSize() const
    {
        qint64 total = 0;
        for (const ShimuFileInfo &file : files)
            total += file.size;
        return total;
    }
};

/** 一个板块分类（分类筛选下拉用） */
struct ShimuCategoryInfo
{
    int categoryId = 0;
    QString name;
    int postCount = 0;

    bool isValid() const { return categoryId > 0 && !name.trimmed().isEmpty(); }
};

class ShimuProjectionApi : public QObject
{
    Q_OBJECT

public:
    static ShimuProjectionApi *instance();

    using PostListCallback =
        std::function<void(const QList<ShimuPostInfo> &posts, int total, int page, int pageSize)>;
    using FailCallback = std::function<void(const QString &message, int httpStatus)>;

    /** 分类列表（categoryId + 名称 + 帖子数） */
    void fetchCategories(std::function<void(const QList<ShimuCategoryInfo> &categories)> done,
                         FailCallback fail = nullptr);

    /**
     * @brief 拉一页投影列表
     * @param categoryId 0 表示全部板块
     * @param keyword    标题 / 正文关键字，空表示不过滤
     * @param sort       new / hot
     */
    void fetchPosts(int page, int pageSize, int categoryId, const QString &keyword,
                    const QString &sort, PostListCallback done, FailCallback fail = nullptr);

    /** 帖子详情（补齐正文里的文件清单；列表接口只有前几条，详情更全） */
    void fetchPost(int postId, std::function<void(const ShimuPostInfo &post)> done,
                   FailCallback fail = nullptr);

    /**
     * @brief 把一份投影下载到 targetPath
     *
     * 免费内容走直链；付费 / 锁定内容走资源接口，需要账号已绑定且已购买。
     * 发请求前会确保令牌没过期；下载中遇到 401 会自动续期并重试一次。
     *
     * @return 本次下载的编号（传给 cancelDownload 用来取消）；同步失败返回空串
     */
    QString downloadFile(const ShimuPostInfo &post, const ShimuFileInfo &file,
                         const QString &targetPath,
                         std::function<void(qint64 received, qint64 total)> progress,
                         std::function<void()> done, FailCallback fail = nullptr,
                         std::function<void()> cancelled = {});

    /** 取消进行中的一次下载（downloadId 来自 downloadFile 的返回值） */
    void cancelDownload(const QString &downloadId);

    /** 帖子在网页端的地址（「看原帖」用） */
    static QString webUrlFor(const ShimuPostInfo &post);

private:
    explicit ShimuProjectionApi(QObject *parent = nullptr);

    /** 一次下载的全部上下文：续期重试、取消时都靠它接着走 */
    struct DownloadContext
    {
        QString downloadId;
        ShimuPostInfo post;
        ShimuFileInfo file;
        QString targetPath;
        bool needsAuth = false;
        bool retried = false;
        std::function<void(qint64, qint64)> progress;
        std::function<void()> done;
        FailCallback fail;
        std::function<void()> cancelled;
    };

    /** 发出（或重发）一次下载请求，错误处理与重试都在 finished 里 */
    void startDownload(const QSharedPointer<DownloadContext> &ctx);

    static QString apiBaseUrl();
    static QString siteBaseUrl();

    QNetworkAccessManager *m_net = nullptr;
    QHash<QString, QNetworkReply *> m_activeReplies;   ///< 下载编号 → 进行中的请求（取消用）
    int m_nextDownloadId = 0;
};
