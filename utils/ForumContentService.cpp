/**
 * @file   ForumContentService.cpp
 * @brief  方块盒子论坛内容服务实现
 * @author BlockBox Team
 * @date   2026-11-01
 */

#include "ForumContentService.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTextDocument>
#include <QUrl>
#include <QUrlQuery>

#include <algorithm>
#include <memory>

namespace {

/** 把标签数组 / 逗号分隔字符串统一成 QStringList */
QStringList parseTags(const QJsonValue &value)
{
    QStringList tags;
    if (value.isArray())
    {
        const QJsonArray array = value.toArray();
        for (const QJsonValue &item : array)
        {
            const QString tag = item.toString().trimmed();
            if (!tag.isEmpty())
                tags.append(tag);
        }
    }
    else if (value.isString())
    {
        const QStringList parts = value.toString().split(QLatin1Char(','));
        for (const QString &part : parts)
        {
            const QString tag = part.trimmed();
            if (!tag.isEmpty())
                tags.append(tag);
        }
    }
    return tags;
}

/** 相关链接 → 请求体 JSON 数组（[{label, url}]） */
QJsonArray resourceLinksToJson(const QVector<ForumResourceLink> &links)
{
    QJsonArray array;
    for (const ForumResourceLink &link : links)
    {
        if (!link.isValid())
            continue;
        QJsonObject item;
        item.insert(QStringLiteral("label"), link.label);
        item.insert(QStringLiteral("url"), link.url);
        array.append(item);
    }
    return array;
}

/** 作品来源 → 请求体：只有转载才带字段，原创留空让服务端走默认 */
void appendWorkSource(QJsonObject &body, const ForumWorkSource &source)
{
    if (!source.isRepost())
        return;
    body.insert(QStringLiteral("source_type"), QStringLiteral("repost"));
    body.insert(QStringLiteral("source_url"), source.url);
    body.insert(QStringLiteral("source_note"), source.note);
}

/** 作品合集 → 请求体：选了已有合集给 id，选了「新建」给标题，都不选就不带字段 */
void appendCollectionPick(QJsonObject &body, const ForumCollectionPick &collection)
{
    if (collection.id > 0)
        body.insert(QStringLiteral("collection_id"), collection.id);
    else if (!collection.title.trimmed().isEmpty())
        body.insert(QStringLiteral("collection_title"), collection.title.trimmed());
}

/** 轮播条目 → 请求体 JSON 数组：图床图带 upload_id、外链图带完整地址，B 站视频带规范化链接 */QJsonArray carouselItemsToJson(const QVector<ForumCarouselItem> &items)
{
    QJsonArray array;
    for (const ForumCarouselItem &item : items)
    {
        if (!item.isValid())
            continue;
        QJsonObject entry;
        if (item.isImage())
        {
            entry.insert(QStringLiteral("type"), QStringLiteral("image"));
            if (item.uploadId > 0)
                entry.insert(QStringLiteral("upload_id"), item.uploadId);
            else
                entry.insert(QStringLiteral("url"), item.url);
        }
        else
        {
            entry.insert(QStringLiteral("type"), QStringLiteral("bilibili"));
            entry.insert(QStringLiteral("url"), item.url);
        }
        array.append(entry);
    }
    return array;
}

/** 服务端返回的 links 数组 → 结构体列表（脏数据直接跳过） */
QVector<ForumResourceLink> parseResourceLinks(const QJsonValue &value)
{
    QVector<ForumResourceLink> links;
    const QJsonArray array = value.toArray();
    for (const QJsonValue &item : array)
    {
        const QJsonObject object = item.toObject();
        ForumResourceLink link;
        link.label = object.value(QStringLiteral("label")).toString();
        link.url = object.value(QStringLiteral("url")).toString();
        if (link.isValid())
            links.append(link);
    }
    return links;
}

} // namespace

/** 从规范化链接里取出 BV 号（https://www.bilibili.com/video/BVxxx → BVxxx） */
QString ForumCarouselItem::bv() const
{
    if (!isBilibili())
        return QString();
    const int index = url.lastIndexOf(QLatin1String("BV"));
    return index >= 0 ? url.mid(index) : QString();
}

ForumContentService *ForumContentService::instance()
{
    static ForumContentService *s_instance = new ForumContentService();
    return s_instance;
}

ForumContentService::ForumContentService(QObject *parent) : QObject(parent) {}

// ────────────────────────────────────────────────────────────── 浏览

void ForumContentService::fetchBoards(std::function<void(const QVector<ForumBoard> &)> onOk,
                                      FailHandler onFail)
{
    ForumAccountService::instance()->getJson(
        QStringLiteral("/api/boards"),
        [this, onOk](const QJsonObject &root) {
            QVector<ForumBoard> boards;
            const QJsonArray array = root.value(QStringLiteral("boards")).toArray();
            for (const QJsonValue &value : array)
                boards.append(parseBoard(value.toObject()));
            if (onOk)
                onOk(boards);
        },
        std::move(onFail));
}

void ForumContentService::fetchTags(std::function<void(const QVector<ForumTagInfo> &)> onOk,
                                    FailHandler onFail)
{
    ForumAccountService::instance()->getJson(
        QStringLiteral("/api/tags"),
        [onOk](const QJsonObject &root) {
            QVector<ForumTagInfo> tags;
            const QJsonArray array = root.value(QStringLiteral("tags")).toArray();
            for (const QJsonValue &value : array)
            {
                const QJsonObject item = value.toObject();
                ForumTagInfo info;
                info.tag = item.value(QStringLiteral("tag")).toString().trimmed();
                info.count = item.value(QStringLiteral("n")).toInt();
                info.featured = item.value(QStringLiteral("featured")).toBool();
                if (!info.tag.isEmpty())
                    tags.append(info);
            }
            if (onOk)
                onOk(tags);
        },
        std::move(onFail));
}

void ForumContentService::fetchBoardThreads(
    const QString &slug, const QString &sort, int page,
    std::function<void(const ForumBoard &, const QVector<ForumThreadInfo> &,
                       const ForumPagination &)> onOk,
    FailHandler onFail)
{
    QUrlQuery query;
    if (!sort.isEmpty())
        query.addQueryItem(QStringLiteral("sort"), sort);
    if (page > 1)
        query.addQueryItem(QStringLiteral("page"), QString::number(page));

    QString path = QStringLiteral("/api/boards/%1").arg(slug);
    if (!query.isEmpty())
        path += QLatin1Char('?') + query.toString(QUrl::FullyEncoded);

    ForumAccountService::instance()->getJson(
        path,
        [this, onOk](const QJsonObject &root) {
            const ForumBoard board = parseBoard(root.value(QStringLiteral("board")).toObject());
            QVector<ForumThreadInfo> threads;
            const QJsonArray array = root.value(QStringLiteral("threads")).toArray();
            for (const QJsonValue &value : array)
                threads.append(parseThreadInfo(value.toObject()));
            const ForumPagination pagination = parsePagination(root.value(QStringLiteral("pagination")).toObject());
            if (onOk)
                onOk(board, threads, pagination);
        },
        std::move(onFail));
}

void ForumContentService::fetchTagThreads(
    const QString &tag, const QString &sort, int page,
    std::function<void(const QVector<ForumThreadInfo> &, const ForumPagination &)> onOk,
    FailHandler onFail)
{
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("tag"), tag);
    if (!sort.isEmpty())
        query.addQueryItem(QStringLiteral("sort"), sort);
    if (page > 1)
        query.addQueryItem(QStringLiteral("page"), QString::number(page));

    const QString path = QStringLiteral("/api/threads?") + query.toString(QUrl::FullyEncoded);
    ForumAccountService::instance()->getJson(
        path,
        [this, onOk](const QJsonObject &root) {
            QVector<ForumThreadInfo> threads;
            const QJsonArray array = root.value(QStringLiteral("threads")).toArray();
            for (const QJsonValue &value : array)
                threads.append(parseThreadInfo(value.toObject()));
            const ForumPagination pagination = parsePagination(root.value(QStringLiteral("pagination")).toObject());
            if (onOk)
                onOk(threads, pagination);
        },
        std::move(onFail));
}

void ForumContentService::searchThreads(
    const QString &queryText, int page,
    std::function<void(const QString &, const QVector<ForumThreadInfo> &,
                       const ForumPagination &)> onOk,
    FailHandler onFail, const QString &boardSlug)
{
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("q"), queryText);
    if (!boardSlug.isEmpty())
        query.addQueryItem(QStringLiteral("board"), boardSlug);
    if (page > 1)
        query.addQueryItem(QStringLiteral("page"), QString::number(page));

    const QString path = QStringLiteral("/api/search?") + query.toString(QUrl::FullyEncoded);
    ForumAccountService::instance()->getJson(
        path,
        [this, onOk](const QJsonObject &root) {
            const QString echoed = root.value(QStringLiteral("query")).toString();
            QVector<ForumThreadInfo> results;
            const QJsonArray array = root.value(QStringLiteral("results")).toArray();
            for (const QJsonValue &value : array)
            {
                ForumThreadInfo info = parseThreadInfo(value.toObject());
                // 搜索结果没有作者等信息，但带命中片段
                info.snippet = value.toObject().value(QStringLiteral("snippet")).toString();
                results.append(info);
            }
            const ForumPagination pagination = parsePagination(root.value(QStringLiteral("pagination")).toObject());
            if (onOk)
                onOk(echoed, results, pagination);
        },
        std::move(onFail));
}

void ForumContentService::fetchThread(int threadId, int page,
                                      std::function<void(const ForumThreadDetail &)> onOk,
                                      FailHandler onFail)
{
    QString path = QStringLiteral("/api/threads/%1").arg(threadId);
    if (page > 1)
        path += QStringLiteral("?page=%1").arg(page);

    ForumAccountService::instance()->getJson(
        path,
        [this, onOk](const QJsonObject &root) {
            ForumThreadDetail detail;
            detail.info = parseThreadInfo(root.value(QStringLiteral("thread")).toObject());
            const QJsonArray array = root.value(QStringLiteral("posts")).toArray();
            for (const QJsonValue &value : array)
                detail.posts.append(parsePost(value.toObject()));
            detail.pagination = parsePagination(root.value(QStringLiteral("pagination")).toObject());
            if (onOk)
                onOk(detail);
        },
        std::move(onFail));
}

void ForumContentService::fetchUser(int userId,
                                    std::function<void(const ForumUserProfile &)> onOk,
                                    FailHandler onFail)
{
    ForumAccountService::instance()->getJson(
        QStringLiteral("/api/users/%1").arg(userId),
        [this, onOk](const QJsonObject &root) {
            ForumUserProfile profile;
            profile.user = parseAuthor(root.value(QStringLiteral("user")).toObject());

            const QJsonObject userObject = root.value(QStringLiteral("user")).toObject();
            profile.user.threadCount = userObject.value(QStringLiteral("thread_count")).toInt();
            profile.user.postCount = userObject.value(QStringLiteral("post_count")).toInt();
            profile.friendship = root.value(QStringLiteral("friendship")).toString();
            // 关注：单向关系 + 关注 / 粉丝数，个人主页的按钮和统计都靠这几个字段
            profile.user.following = root.value(QStringLiteral("following")).toBool();
            profile.user.followerCount = root.value(QStringLiteral("follower_count")).toInt();
            profile.user.followingCount = root.value(QStringLiteral("following_count")).toInt();

            const QJsonArray threads = root.value(QStringLiteral("threads")).toArray();
            for (const QJsonValue &value : threads)
                profile.recentThreads.append(parseThreadInfo(value.toObject()));

            const QJsonArray replies = root.value(QStringLiteral("replies")).toArray();
            for (const QJsonValue &value : replies)
            {
                const QJsonObject item = value.toObject();
                ForumUserReplyItem reply;
                reply.threadId = item.value(QStringLiteral("thread_id")).toInt();
                reply.threadTitle = item.value(QStringLiteral("thread_title")).toString();
                reply.snippet = item.value(QStringLiteral("snippet")).toString();
                profile.recentReplies.append(reply);
            }
            if (onOk)
                onOk(profile);
        },
        std::move(onFail));
}

void ForumContentService::fetchUserThreads(
    int userId, int page,
    std::function<void(const QVector<ForumThreadInfo> &, const ForumPagination &)> onOk,
    FailHandler onFail)
{
    QString path = QStringLiteral("/api/users/%1/threads").arg(userId);
    if (page > 1)
        path += QStringLiteral("?page=%1").arg(page);

    ForumAccountService::instance()->getJson(
        path,
        [this, onOk](const QJsonObject &root) {
            QVector<ForumThreadInfo> threads;
            const QJsonArray array = root.value(QStringLiteral("threads")).toArray();
            for (const QJsonValue &value : array)
                threads.append(parseThreadInfo(value.toObject()));
            const ForumPagination pagination = parsePagination(root.value(QStringLiteral("pagination")).toObject());
            if (onOk)
                onOk(threads, pagination);
        },
        std::move(onFail));
}

void ForumContentService::fetchUserPosts(
    int userId, int page,
    std::function<void(const QVector<ForumUserReplyItem> &, const ForumPagination &)> onOk,
    FailHandler onFail)
{
    QString path = QStringLiteral("/api/users/%1/posts").arg(userId);
    if (page > 1)
        path += QStringLiteral("?page=%1").arg(page);

    ForumAccountService::instance()->getJson(
        path,
        [onOk](const QJsonObject &root) {
            QVector<ForumUserReplyItem> posts;
            const QJsonArray array = root.value(QStringLiteral("posts")).toArray();
            for (const QJsonValue &value : array)
            {
                const QJsonObject item = value.toObject();
                ForumUserReplyItem reply;
                reply.threadId = item.value(QStringLiteral("thread_id")).toInt();
                reply.threadTitle = item.value(QStringLiteral("thread_title")).toString();
                reply.snippet = item.value(QStringLiteral("snippet")).toString();
                posts.append(reply);
            }
            const ForumPagination pagination = parsePagination(root.value(QStringLiteral("pagination")).toObject());
            if (onOk)
                onOk(posts, pagination);
        },
        std::move(onFail));
}

void ForumContentService::setUserFollow(int userId, bool follow,
                                        std::function<void(const ForumFollowResult &)> onOk,
                                        FailHandler onFail)
{
    const QString path = QStringLiteral("/api/users/%1/follow").arg(userId);
    ForumAccountService::instance()->sendJson(
        follow ? QByteArrayLiteral("POST") : QByteArrayLiteral("DELETE"), path, QJsonObject(),
        [onOk](const QJsonObject &root) {
            ForumFollowResult result;
            result.following = root.value(QStringLiteral("following")).toBool();
            result.followerCount = root.value(QStringLiteral("follower_count")).toInt();
            result.followingCount = root.value(QStringLiteral("following_count")).toInt();
            if (onOk)
                onOk(result);
        },
        std::move(onFail));
}

void ForumContentService::fetchUserFollows(
    int userId, bool followers, int page,
    std::function<void(const QVector<ForumUser> &, const ForumPagination &)> onOk,
    FailHandler onFail)
{
    QString path = QStringLiteral("/api/users/%1/%2")
                       .arg(userId)
                       .arg(followers ? QStringLiteral("followers") : QStringLiteral("following"));
    if (page > 1)
        path += QStringLiteral("?page=%1").arg(page);

    ForumAccountService::instance()->getJson(
        path,
        [this, onOk](const QJsonObject &root) {
            QVector<ForumUser> users;
            const QJsonArray array = root.value(QStringLiteral("users")).toArray();
            for (const QJsonValue &value : array)
            {
                const QJsonObject item = value.toObject();
                ForumUser user = parseAuthor(item);
                user.following = item.value(QStringLiteral("following")).toBool();
                users.append(user);
            }
            const ForumPagination pagination = parsePagination(root.value(QStringLiteral("pagination")).toObject());
            if (onOk)
                onOk(users, pagination);
        },
        std::move(onFail));
}

// ────────────────────────────────────────────────────────────── 互动

void ForumContentService::createThread(const QString &boardSlug, const QString &title,
                                       const QString &content, const QStringList &tags,
                                       std::function<void(int threadId)> onOk, FailHandler onFail,
                                       const ForumCollectionPick &collection)
{
    QJsonObject body;
    if (!boardSlug.isEmpty())
        body.insert(QStringLiteral("board"), boardSlug);
    body.insert(QStringLiteral("title"), title);
    body.insert(QStringLiteral("content"), content);
    if (!tags.isEmpty())
    {
        QJsonArray tagArray;
        for (const QString &tag : tags)
            tagArray.append(tag);
        body.insert(QStringLiteral("tags"), tagArray);
    }
    appendCollectionPick(body, collection);

    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("POST"), QStringLiteral("/api/threads"), body,
        [onOk](const QJsonObject &root) {
            if (onOk)
                onOk(root.value(QStringLiteral("id")).toInt());
        },
        std::move(onFail));
}

void ForumContentService::createPluginThread(const QString &boardSlug, const QString &title,
                                             const QString &content, const QStringList &tags,
                                             int pluginUploadId,
                                             const QVector<ForumResourceLink> &links,
                                             const ForumWorkSource &source,
                                             const QVector<ForumCarouselItem> &carousel,
                                             int coverUploadId,
                                             std::function<void(int threadId)> onOk,
                                             FailHandler onFail,
                                             const ForumCollectionPick &collection)
{
    if (pluginUploadId <= 0)
    {
        createThread(boardSlug, title, content, tags, std::move(onOk), std::move(onFail), collection);
        return;
    }
    QJsonObject body;
    if (!boardSlug.isEmpty())
        body.insert(QStringLiteral("board"), boardSlug);
    body.insert(QStringLiteral("title"), title);
    body.insert(QStringLiteral("content"), content);
    if (!tags.isEmpty())
    {
        QJsonArray tagArray;
        for (const QString &tag : tags)
            tagArray.append(tag);
        body.insert(QStringLiteral("tags"), tagArray);
    }
    body.insert(QStringLiteral("plugin_upload_id"), pluginUploadId);
    body.insert(QStringLiteral("links"), resourceLinksToJson(links));
    appendWorkSource(body, source);
    body.insert(QStringLiteral("carousel"), carouselItemsToJson(carousel));
    if (coverUploadId > 0)
        body.insert(QStringLiteral("cover_upload_id"), coverUploadId);
    appendCollectionPick(body, collection);

    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("POST"), QStringLiteral("/api/threads"), body,
        [onOk](const QJsonObject &root) {
            if (onOk)
                onOk(root.value(QStringLiteral("id")).toInt());
        },
        std::move(onFail));
}

void ForumContentService::createSchematicThread(const QString &boardSlug, const QString &title,
                                                const QString &content, const QStringList &tags,
                                                const QVector<ForumSchematicBinding> &uploads,
                                                const QVector<ForumResourceLink> &links,
                                                const ForumWorkSource &source,
                                                const QVector<ForumCarouselItem> &carousel,
                                                int coverUploadId,
                                                std::function<void(int threadId)> onOk,
                                                FailHandler onFail,
                                                const ForumCollectionPick &collection)
{
    // 只留真正上传成功的那些（发布页会在上传未完成时先拦下来）
    QJsonArray uploadArray;
    for (const ForumSchematicBinding &binding : uploads)
    {
        if (!binding.isValid())
            continue;
        QJsonObject item;
        item.insert(QStringLiteral("upload_id"), binding.uploadId);
        if (!binding.label.trimmed().isEmpty())
            item.insert(QStringLiteral("label"), binding.label.trimmed());
        uploadArray.append(item);
    }
    if (uploadArray.isEmpty())
    {
        createThread(boardSlug, title, content, tags, std::move(onOk), std::move(onFail), collection);
        return;
    }
    QJsonObject body;
    if (!boardSlug.isEmpty())
        body.insert(QStringLiteral("board"), boardSlug);
    body.insert(QStringLiteral("title"), title);
    body.insert(QStringLiteral("content"), content);
    if (!tags.isEmpty())
    {
        QJsonArray tagArray;
        for (const QString &tag : tags)
            tagArray.append(tag);
        body.insert(QStringLiteral("tags"), tagArray);
    }
    body.insert(QStringLiteral("schematic_uploads"), uploadArray);
    body.insert(QStringLiteral("links"), resourceLinksToJson(links));
    appendWorkSource(body, source);
    body.insert(QStringLiteral("carousel"), carouselItemsToJson(carousel));
    if (coverUploadId > 0)
        body.insert(QStringLiteral("cover_upload_id"), coverUploadId);
    appendCollectionPick(body, collection);

    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("POST"), QStringLiteral("/api/threads"), body,
        [onOk](const QJsonObject &root) {
            if (onOk)
                onOk(root.value(QStringLiteral("id")).toInt());
        },
        std::move(onFail));
}

void ForumContentService::addSchematicFile(
    int threadId, int uploadId, const QString &label,
    std::function<void(const QVector<ForumSchematicFileInfo> &)> onOk, FailHandler onFail)
{
    QJsonObject body;
    body.insert(QStringLiteral("upload_id"), uploadId);
    if (!label.trimmed().isEmpty())
        body.insert(QStringLiteral("label"), label.trimmed());
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("POST"),
        QStringLiteral("/api/threads/%1/schematic/files").arg(threadId), body,
        [onOk](const QJsonObject &root) {
            if (onOk)
                onOk(parseSchematicFiles(root.value(QStringLiteral("files"))));
        },
        std::move(onFail));
}

void ForumContentService::renameSchematicFile(
    int threadId, int fileId, const QString &label,
    std::function<void(const QVector<ForumSchematicFileInfo> &)> onOk, FailHandler onFail)
{
    QJsonObject body;
    body.insert(QStringLiteral("label"), label.trimmed());
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("PATCH"),
        QStringLiteral("/api/threads/%1/schematic/files/%2").arg(threadId).arg(fileId), body,
        [onOk](const QJsonObject &root) {
            if (onOk)
                onOk(parseSchematicFiles(root.value(QStringLiteral("files"))));
        },
        std::move(onFail));
}

void ForumContentService::deleteSchematicFile(
    int threadId, int fileId,
    std::function<void(const QVector<ForumSchematicFileInfo> &)> onOk, FailHandler onFail)
{
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("DELETE"),
        QStringLiteral("/api/threads/%1/schematic/files/%2").arg(threadId).arg(fileId), QJsonObject(),
        [onOk](const QJsonObject &root) {
            if (onOk)
                onOk(parseSchematicFiles(root.value(QStringLiteral("files"))));
        },
        std::move(onFail));
}

void ForumContentService::createTutorialThread(const QString &title, const QString &content,
                                               const QStringList &tags,
                                               const QVector<int> &attachmentUploadIds,
                                               int coverUploadId,
                                               std::function<void(int threadId)> onOk,
                                               FailHandler onFail,
                                               const ForumCollectionPick &collection)
{
    QJsonObject body;
    // 教程固定发进「教程分享」板块，网页版同一口径
    body.insert(QStringLiteral("board"), QStringLiteral("tutorial-share"));
    body.insert(QStringLiteral("title"), title);
    body.insert(QStringLiteral("content"), content);
    if (!tags.isEmpty())
    {
        QJsonArray tagArray;
        for (const QString &tag : tags)
            tagArray.append(tag);
        body.insert(QStringLiteral("tags"), tagArray);
    }
    body.insert(QStringLiteral("tutorial"), true);
    if (!attachmentUploadIds.isEmpty())
    {
        QJsonArray attachmentArray;
        for (int uploadId : attachmentUploadIds)
            attachmentArray.append(uploadId);
        body.insert(QStringLiteral("attachment_ids"), attachmentArray);
    }
    if (coverUploadId > 0)
        body.insert(QStringLiteral("cover_upload_id"), coverUploadId);
    appendCollectionPick(body, collection);

    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("POST"), QStringLiteral("/api/threads"), body,
        [onOk](const QJsonObject &root) {
            if (onOk)
                onOk(root.value(QStringLiteral("id")).toInt());
        },
        std::move(onFail));
}

void ForumContentService::createQuestionThread(const QString &title, const QString &content,
                                               const QStringList &tags, int bounty,
                                               std::function<void(int threadId)> onOk,
                                               FailHandler onFail,
                                               const ForumCollectionPick &collection)
{
    QJsonObject body;
    // 问答固定发进「有奖问答」板块，板块由服务端兜底指定，这里不用传
    body.insert(QStringLiteral("title"), title);
    body.insert(QStringLiteral("content"), content);
    if (!tags.isEmpty())
    {
        QJsonArray tagArray;
        for (const QString &tag : tags)
            tagArray.append(tag);
        body.insert(QStringLiteral("tags"), tagArray);
    }
    body.insert(QStringLiteral("question"), true);
    body.insert(QStringLiteral("bounty"), bounty);
    appendCollectionPick(body, collection);

    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("POST"), QStringLiteral("/api/threads"), body,
        [onOk](const QJsonObject &root) {
            if (onOk)
                onOk(root.value(QStringLiteral("id")).toInt());
        },
        std::move(onFail));
}

void ForumContentService::createNavigationThread(const QString &kind, const QString &url,
                                                 const QString &title, const QString &content,
                                                 const QStringList &tags,
                                                 const QVector<ForumCarouselItem> &carousel,
                                                 int coverUploadId,
                                                 std::function<void(int threadId)> onOk,
                                                 FailHandler onFail,
                                                 const ForumCollectionPick &collection)
{
    QJsonObject body;
    // 导航固定发进「网站导航 / 服务器导航」板块，板块由服务端按类型指定，这里不用传
    body.insert(QStringLiteral("title"), title);
    body.insert(QStringLiteral("content"), content);
    if (!tags.isEmpty())
    {
        QJsonArray tagArray;
        for (const QString &tag : tags)
            tagArray.append(tag);
        body.insert(QStringLiteral("tags"), tagArray);
    }
    body.insert(QStringLiteral("navigation"), true);
    body.insert(QStringLiteral("navigation_kind"), kind);
    body.insert(QStringLiteral("navigation_url"), url);
    body.insert(QStringLiteral("carousel"), carouselItemsToJson(carousel));
    if (coverUploadId > 0)
        body.insert(QStringLiteral("cover_upload_id"), coverUploadId);
    appendCollectionPick(body, collection);

    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("POST"), QStringLiteral("/api/threads"), body,
        [onOk](const QJsonObject &root) {
            if (onOk)
                onOk(root.value(QStringLiteral("id")).toInt());
        },
        std::move(onFail));
}

// ────────────────────────────────────────────────────────────── 作品合集

void ForumContentService::fetchMyCollections(
    std::function<void(const QVector<ForumCollectionInfo> &)> onOk, FailHandler onFail)
{
    ForumAccountService::instance()->getJson(
        QStringLiteral("/api/collections/mine"),
        [onOk](const QJsonObject &root) {
            QVector<ForumCollectionInfo> collections;
            const QJsonArray array = root.value(QStringLiteral("collections")).toArray();
            for (const QJsonValue &value : array)
            {
                const ForumCollectionInfo collection = parseCollectionInfo(value.toObject());
                if (collection.isValid())
                    collections.append(collection);
            }
            if (onOk)
                onOk(collections);
        },
        std::move(onFail));
}

void ForumContentService::fetchCollection(
    int collectionId,
    std::function<void(const ForumCollectionInfo &, const QVector<ForumThreadInfo> &)> onOk,
    FailHandler onFail)
{
    if (collectionId <= 0)
    {
        if (onFail)
            onFail(tr("这个合集不存在"), 0);
        return;
    }
    ForumAccountService::instance()->getJson(
        QStringLiteral("/api/collections/%1").arg(collectionId),
        [onOk](const QJsonObject &root) {
            const ForumCollectionInfo collection =
                parseCollectionInfo(root.value(QStringLiteral("collection")).toObject());
            QVector<ForumThreadInfo> threads;
            const QJsonArray array = root.value(QStringLiteral("threads")).toArray();
            for (const QJsonValue &value : array)
            {
                const ForumThreadInfo thread = parseThreadInfo(value.toObject());
                if (thread.isValid())
                    threads.append(thread);
            }
            if (onOk)
                onOk(collection, threads);
        },
        std::move(onFail));
}

void ForumContentService::createCollection(const QString &title, const QString &summary,
                                           std::function<void(const ForumCollectionInfo &)> onOk,
                                           FailHandler onFail)
{
    QJsonObject body;
    body.insert(QStringLiteral("title"), title.trimmed());
    if (!summary.trimmed().isEmpty())
        body.insert(QStringLiteral("summary"), summary.trimmed());
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("POST"), QStringLiteral("/api/collections"), body,
        [onOk](const QJsonObject &root) {
            if (onOk)
                onOk(parseCollectionInfo(root.value(QStringLiteral("collection")).toObject()));
        },
        std::move(onFail));
}

void ForumContentService::updateCollection(int collectionId, const QString &title,
                                           const QString &summary,
                                           std::function<void(const ForumCollectionInfo &)> onOk,
                                           FailHandler onFail)
{
    if (collectionId <= 0)
    {
        if (onFail)
            onFail(tr("这个合集不存在"), 0);
        return;
    }
    QJsonObject body;
    if (!title.trimmed().isEmpty())
        body.insert(QStringLiteral("title"), title.trimmed());
    // 简介始终带上：空串表示清空，不带则服务端不动
    body.insert(QStringLiteral("summary"), summary.trimmed());
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("PATCH"), QStringLiteral("/api/collections/%1").arg(collectionId), body,
        [onOk](const QJsonObject &root) {
            if (onOk)
                onOk(parseCollectionInfo(root.value(QStringLiteral("collection")).toObject()));
        },
        std::move(onFail));
}

void ForumContentService::deleteCollection(int collectionId, std::function<void()> onOk,
                                           FailHandler onFail)
{
    if (collectionId <= 0)
    {
        if (onFail)
            onFail(tr("这个合集不存在"), 0);
        return;
    }
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("DELETE"), QStringLiteral("/api/collections/%1").arg(collectionId),
        QJsonObject(),
        [onOk](const QJsonObject &) {
            if (onOk)
                onOk();
        },
        std::move(onFail));
}

void ForumContentService::setThreadCollection(int threadId, int collectionId,
                                              const QString &newTitle,
                                              std::function<void()> onOk, FailHandler onFail)
{
    if (threadId <= 0)
    {
        if (onFail)
            onFail(tr("作品不存在"), 0);
        return;
    }
    QJsonObject body;
    if (!newTitle.trimmed().isEmpty())
        body.insert(QStringLiteral("collection_title"), newTitle.trimmed());
    else
        body.insert(QStringLiteral("collection_id"), qMax(0, collectionId));
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("PATCH"), QStringLiteral("/api/threads/%1").arg(threadId), body,
        [onOk](const QJsonObject &) {
            if (onOk)
                onOk();
        },
        std::move(onFail));
}

void ForumContentService::acceptQuestionAnswer(int threadId, int postId,
                                               std::function<void()> onOk, FailHandler onFail)
{
    if (threadId <= 0 || postId <= 0)
    {
        if (onFail)
            onFail(tr("没有选中要采纳的楼层"), 0);
        return;
    }
    QJsonObject body;
    body.insert(QStringLiteral("post_id"), postId);

    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("POST"),
        QStringLiteral("/api/threads/%1/question/accept").arg(threadId), body,
        [onOk](const QJsonObject &) {
            if (onOk)
                onOk();
        },
        std::move(onFail));
}

void ForumContentService::uploadPluginPackage(
    const QString &filePath, std::function<void(int percent)> onProgress,
    std::function<void(const ForumPluginUpload &)> onOk, FailHandler onFail)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly))
    {
        if (onFail)
            onFail(tr("插件包读不出来，文件可能被占用"), 0);
        return;
    }
    const QByteArray data = file.readAll();
    file.close();
    if (data.isEmpty())
    {
        if (onFail)
            onFail(tr("插件包是空的"), 0);
        return;
    }

    static QNetworkAccessManager *s_manager = nullptr;
    if (!s_manager)
        s_manager = new QNetworkAccessManager();

    QNetworkRequest request{QUrl(ForumAccountService::instance()->absoluteUrl(
        QStringLiteral("/api/upload/plugin")))};
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/octet-stream"));
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("BlockBoxLauncher"));
    request.setRawHeader("Accept", "application/json");
    request.setTransferTimeout(120000);
    const QString token = ForumAccountService::instance()->token();
    if (!token.isEmpty())
        request.setRawHeader("Cookie", QStringLiteral("bbf_sid=%1").arg(token).toUtf8());
    const QString humanToken = ForumAccountService::instance()->humanCheckToken();
    if (!humanToken.isEmpty())
        request.setRawHeader("X-Human-Token", humanToken.toUtf8());

    QNetworkReply *reply = s_manager->post(request, data);
    QObject::connect(reply, &QNetworkReply::uploadProgress, reply,
                     [onProgress](qint64 sent, qint64 total) {
                         if (onProgress && total > 0)
                             onProgress(int(sent * 100 / total));
                     });
    QObject::connect(reply, &QNetworkReply::finished, reply,
                     [reply, onOk, onFail]() {
                         reply->deleteLater();
                         const QByteArray raw = reply->readAll();
                         if (reply->error() != QNetworkReply::NoError)
                         {
                             QJsonParseError parseError{};
                             const QJsonDocument doc = QJsonDocument::fromJson(raw, &parseError);
                             QString message = parseError.error == QJsonParseError::NoError
                                                   ? doc.object().value(QStringLiteral("error")).toString()
                                                   : QString();
                             if (message.isEmpty())
                                 message = tr("插件上传失败，请稍后再试");
                             if (onFail)
                                 onFail(message,
                                        reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt());
                             return;
                         }
                         const QJsonObject root = QJsonDocument::fromJson(raw).object();
                         ForumPluginUpload upload;
                         upload.uploadId = root.value(QStringLiteral("upload_id")).toInt();
                         upload.pluginId = root.value(QStringLiteral("plugin_id")).toString();
                         upload.name = root.value(QStringLiteral("name")).toString();
                         upload.version = root.value(QStringLiteral("version")).toString();
                         upload.author = root.value(QStringLiteral("author")).toString();
                         upload.description = root.value(QStringLiteral("description")).toString();
                         upload.icon = root.value(QStringLiteral("icon")).toString();
                         upload.fileSize = static_cast<qint64>(root.value(QStringLiteral("file_size")).toDouble());
                         upload.fileHash = root.value(QStringLiteral("file_hash")).toString();
                         upload.url = root.value(QStringLiteral("url")).toString();
                         if (!upload.isValid())
                         {
                             if (onFail)
                                 onFail(tr("插件上传失败，请稍后再试"), 0);
                             return;
                         }
                         if (onOk)
                             onOk(upload);
                     });
}

void ForumContentService::uploadSchematicFile(
    const QString &filePath, std::function<void(int percent)> onProgress,
    std::function<void(const ForumSchematicUpload &)> onOk, FailHandler onFail)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly))
    {
        if (onFail)
            onFail(tr("投影文件读不出来，文件可能被占用"), 0);
        return;
    }
    const QByteArray data = file.readAll();
    const QString fileName = QFileInfo(filePath).fileName();
    file.close();
    if (data.isEmpty())
    {
        if (onFail)
            onFail(tr("投影文件是空的"), 0);
        return;
    }

    static QNetworkAccessManager *s_manager = nullptr;
    if (!s_manager)
        s_manager = new QNetworkAccessManager();

    QNetworkRequest request{QUrl(ForumAccountService::instance()->absoluteUrl(
        QStringLiteral("/api/upload/schematic")))};
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/octet-stream"));
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("BlockBoxLauncher"));
    // 服务端不解析投影清单，原文件名靠这个头带过去（聊天上传同款约定）
    request.setRawHeader("X-File-Name", QUrl::toPercentEncoding(fileName));
    request.setRawHeader("Accept", "application/json");
    request.setTransferTimeout(300000);
    const QString token = ForumAccountService::instance()->token();
    if (!token.isEmpty())
        request.setRawHeader("Cookie", QStringLiteral("bbf_sid=%1").arg(token).toUtf8());
    const QString humanToken = ForumAccountService::instance()->humanCheckToken();
    if (!humanToken.isEmpty())
        request.setRawHeader("X-Human-Token", humanToken.toUtf8());

    QNetworkReply *reply = s_manager->post(request, data);
    QObject::connect(reply, &QNetworkReply::uploadProgress, reply,
                     [onProgress](qint64 sent, qint64 total) {
                         if (onProgress && total > 0)
                             onProgress(int(sent * 100 / total));
                     });
    QObject::connect(reply, &QNetworkReply::finished, reply,
                     [reply, fileName, onOk, onFail]() {
                         reply->deleteLater();
                         const QByteArray raw = reply->readAll();
                         if (reply->error() != QNetworkReply::NoError)
                         {
                             QJsonParseError parseError{};
                             const QJsonDocument doc = QJsonDocument::fromJson(raw, &parseError);
                             QString message = parseError.error == QJsonParseError::NoError
                                                   ? doc.object().value(QStringLiteral("error")).toString()
                                                   : QString();
                             if (message.isEmpty())
                                 message = tr("投影上传失败，请稍后再试");
                             if (onFail)
                                 onFail(message,
                                        reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt());
                             return;
                         }
                         const QJsonObject root = QJsonDocument::fromJson(raw).object();
                         ForumSchematicUpload upload;
                         upload.uploadId = root.value(QStringLiteral("upload_id")).toInt();
                         upload.name = root.value(QStringLiteral("name")).toString();
                         upload.fileName = root.value(QStringLiteral("file_name")).toString();
                         if (upload.fileName.isEmpty())
                             upload.fileName = fileName;
                         upload.fileSize = static_cast<qint64>(root.value(QStringLiteral("file_size")).toDouble());
                         upload.fileHash = root.value(QStringLiteral("file_hash")).toString();
                         upload.url = root.value(QStringLiteral("url")).toString();
                         if (!upload.isValid())
                         {
                             if (onFail)
                                 onFail(tr("投影上传失败，请稍后再试"), 0);
                             return;
                         }
                         if (onOk)
                             onOk(upload);
                     });
}

void ForumContentService::uploadAttachmentFile(
    const QString &filePath, std::function<void(int percent)> onProgress,
    std::function<void(const ForumAttachmentUpload &)> onOk, FailHandler onFail)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly))
    {
        if (onFail)
            onFail(tr("附件读不出来，文件可能被占用"), 0);
        return;
    }
    const QByteArray data = file.readAll();
    const QString fileName = QFileInfo(filePath).fileName();
    file.close();
    if (data.isEmpty())
    {
        if (onFail)
            onFail(tr("附件是空的"), 0);
        return;
    }

    static QNetworkAccessManager *s_manager = nullptr;
    if (!s_manager)
        s_manager = new QNetworkAccessManager();

    QNetworkRequest request{QUrl(ForumAccountService::instance()->absoluteUrl(
        QStringLiteral("/api/upload/file")))};
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/octet-stream"));
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("BlockBoxLauncher"));
    // 服务端不读附件内容，原文件名靠这个头带过去（投影上传同款约定）
    request.setRawHeader("X-File-Name", QUrl::toPercentEncoding(fileName));
    request.setRawHeader("Accept", "application/json");
    request.setTransferTimeout(300000);
    const QString token = ForumAccountService::instance()->token();
    if (!token.isEmpty())
        request.setRawHeader("Cookie", QStringLiteral("bbf_sid=%1").arg(token).toUtf8());
    const QString humanToken = ForumAccountService::instance()->humanCheckToken();
    if (!humanToken.isEmpty())
        request.setRawHeader("X-Human-Token", humanToken.toUtf8());

    QNetworkReply *reply = s_manager->post(request, data);
    QObject::connect(reply, &QNetworkReply::uploadProgress, reply,
                     [onProgress](qint64 sent, qint64 total) {
                         if (onProgress && total > 0)
                             onProgress(int(sent * 100 / total));
                     });
    QObject::connect(reply, &QNetworkReply::finished, reply,
                     [reply, fileName, onOk, onFail]() {
                         reply->deleteLater();
                         const QByteArray raw = reply->readAll();
                         if (reply->error() != QNetworkReply::NoError)
                         {
                             QJsonParseError parseError{};
                             const QJsonDocument doc = QJsonDocument::fromJson(raw, &parseError);
                             QString message = parseError.error == QJsonParseError::NoError
                                                   ? doc.object().value(QStringLiteral("error")).toString()
                                                   : QString();
                             if (message.isEmpty())
                                 message = tr("附件上传失败，请稍后再试");
                             if (onFail)
                                 onFail(message,
                                        reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt());
                             return;
                         }
                         const QJsonObject root = QJsonDocument::fromJson(raw).object();
                         ForumAttachmentUpload upload;
                         upload.uploadId = root.value(QStringLiteral("upload_id")).toInt();
                         upload.name = root.value(QStringLiteral("name")).toString();
                         upload.fileName = root.value(QStringLiteral("file_name")).toString();
                         if (upload.fileName.isEmpty())
                             upload.fileName = fileName;
                         upload.fileSize = static_cast<qint64>(root.value(QStringLiteral("file_size")).toDouble());
                         upload.fileHash = root.value(QStringLiteral("file_hash")).toString();
                         upload.url = root.value(QStringLiteral("url")).toString();
                         if (!upload.isValid())
                         {
                             if (onFail)
                                 onFail(tr("附件上传失败，请稍后再试"), 0);
                             return;
                         }
                         if (onOk)
                             onOk(upload);
                     });
}

void ForumContentService::fetchAttachmentDownload(int threadId, int attachmentId,
                                                  std::function<void(const ForumAttachmentDownload &)> onOk,
                                                  FailHandler onFail)
{
    ForumAccountService::instance()->getJson(
        QStringLiteral("/api/threads/%1/attachments/%2/download").arg(threadId).arg(attachmentId),
        [onOk](const QJsonObject &root) {
            ForumAttachmentDownload download;
            const QString url = root.value(QStringLiteral("url")).toString();
            if (url.startsWith(QLatin1String("/uploads/")))
                download.url = ForumAccountService::instance()->absoluteUrl(url);
            else
                download.url = url;   // 配了 CDN 时直接是绝对地址
            download.fileSize = static_cast<qint64>(root.value(QStringLiteral("size")).toDouble());
            download.filename = root.value(QStringLiteral("filename")).toString();
            if (onOk)
                onOk(download);
        },
        std::move(onFail));
}

// ────────────────────────────────────────────────────────────── 资源分享

void ForumContentService::searchForumResources(
    const QString &query, const QString &kind, const QString &gameVersion,
    const QString &loader, const QString &sort, int page, int perPage,
    std::function<void(const QVector<ForumResourceInfo> &, const ForumPagination &)> onOk,
    FailHandler onFail)
{
    QString path = QStringLiteral("/api/forum-resources?page=%1&per_page=%2")
                       .arg(qMax(1, page))
                       .arg(qBound(1, perPage, 60));
    if (!sort.isEmpty())
        path += QStringLiteral("&sort=") + QString::fromLatin1(QUrl::toPercentEncoding(sort));
    const QString keyword = query.trimmed();
    if (!keyword.isEmpty())
        path += QStringLiteral("&q=") + QString::fromLatin1(QUrl::toPercentEncoding(keyword));
    if (!kind.isEmpty())
        path += QStringLiteral("&kind=") + QString::fromLatin1(QUrl::toPercentEncoding(kind));
    if (!gameVersion.isEmpty())
        path += QStringLiteral("&game_version=") + QString::fromLatin1(QUrl::toPercentEncoding(gameVersion));
    if (!loader.isEmpty())
        path += QStringLiteral("&loader=") + QString::fromLatin1(QUrl::toPercentEncoding(loader));

    ForumAccountService::instance()->getJson(
        path,
        [onOk](const QJsonObject &root) {
            QVector<ForumResourceInfo> resources;
            const QJsonArray array = root.value(QStringLiteral("resources")).toArray();
            for (const QJsonValue &value : array)
            {
                ForumResourceInfo resource = parseResourceInfo(value.toObject());
                if (resource.isValid())
                    resources.append(resource);
            }
            if (onOk)
                onOk(resources, parsePagination(root.value(QStringLiteral("pagination")).toObject()));
        },
        std::move(onFail));
}

void ForumContentService::fetchForumResource(int resourceId,
                                             std::function<void(const ForumResourceInfo &)> onOk,
                                             FailHandler onFail)
{
    if (resourceId <= 0)
    {
        if (onFail)
            onFail(tr("资源不存在"), 0);
        return;
    }
    ForumAccountService::instance()->getJson(
        QStringLiteral("/api/forum-resources/%1").arg(resourceId),
        [onOk](const QJsonObject &root) {
            const ForumResourceInfo resource =
                parseResourceInfo(root.value(QStringLiteral("resource")).toObject());
            if (onOk)
                onOk(resource);
        },
        std::move(onFail));
}

namespace {

/** 服务端 JSON 错误里的 error 字段；没有就退回通用文案 */
QString r2UploadErrorText(const QByteArray &raw, const QString &fallback)
{
    const QJsonDocument doc = QJsonDocument::fromJson(raw);
    const QString message = doc.isObject() ? doc.object().value(QStringLiteral("error")).toString() : QString();
    return message.isEmpty() ? fallback : message;
}

ForumResourceUpload parseResourceUploadReply(const QJsonObject &root, const QString &fallbackName)
{
    ForumResourceUpload upload;
    upload.uploadId = root.value(QStringLiteral("upload_id")).toInt();
    upload.kind = root.value(QStringLiteral("kind")).toString();
    upload.fileName = root.value(QStringLiteral("file_name")).toString();
    if (upload.fileName.isEmpty())
        upload.fileName = fallbackName;
    upload.fileSize = static_cast<qint64>(root.value(QStringLiteral("file_size")).toDouble());
    upload.fileHash = root.value(QStringLiteral("file_hash")).toString();
    upload.url = root.value(QStringLiteral("url")).toString();
    return upload;
}

/** 资源文件分片直传时的中间状态：顺序读文件、逐片上传并累计 SHA-256 */
struct R2ResourceUploadState
{
    QFile file;
    qint64 totalBytes = 0;
    qint64 partSize = 0;
    qint64 doneBytes = 0;
    int nextIndex = 0;
    QVector<QPair<int, QString>> parts; // partNumber, 预签名地址
    QVector<QJsonObject> uploaded;      // {part_number, etag}
    QString uploadToken;
    QCryptographicHash hash{QCryptographicHash::Sha256};
    std::function<void()> uploadNext;
};

} // namespace

void ForumContentService::uploadResourceFile(
    const QString &kind, const QString &filePath, std::function<void(int percent)> onProgress,
    std::function<void(const ForumResourceUpload &)> onOk, FailHandler onFail)
{
    static const QStringList kKinds = {
        QStringLiteral("mod"), QStringLiteral("resourcepack"),
        QStringLiteral("shader"), QStringLiteral("datapack"),
    };
    if (!kKinds.contains(kind))
    {
        if (onFail)
            onFail(tr("资源类型不正确"), 0);
        return;
    }

    const QFileInfo info(filePath);
    const QString fileName = info.fileName();
    const qint64 fileSize = info.size();
    if (!info.exists() || !info.isReadable())
    {
        if (onFail)
            onFail(tr("资源文件读不出来，文件可能被占用"), 0);
        return;
    }
    if (fileSize <= 0)
    {
        if (onFail)
            onFail(tr("资源文件是空的"), 0);
        return;
    }

    static QNetworkAccessManager *s_manager = nullptr;
    if (!s_manager)
        s_manager = new QNetworkAccessManager();

    // 原有的整包上传：小文件、未配置 R2、或论坛还是老版本时走这条
    auto legacyUpload = [kind, filePath, fileName, onProgress, onOk, onFail]() {
        QFile file(filePath);
        if (!file.open(QIODevice::ReadOnly))
        {
            if (onFail)
                onFail(ForumContentService::tr("资源文件读不出来，文件可能被占用"), 0);
            return;
        }
        const QByteArray data = file.readAll();
        file.close();
        if (data.isEmpty())
        {
            if (onFail)
                onFail(ForumContentService::tr("资源文件是空的"), 0);
            return;
        }

        QNetworkRequest request{QUrl(ForumAccountService::instance()->absoluteUrl(
            QStringLiteral("/api/upload/resource?kind=%1").arg(kind)))};
        request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/octet-stream"));
        request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("BlockBoxLauncher"));
        // 服务端按扩展名 / 文件头校验类型，原文件名靠这个头带过去
        request.setRawHeader("X-File-Name", QUrl::toPercentEncoding(fileName));
        request.setRawHeader("Accept", "application/json");
        request.setTransferTimeout(600000);
        const QString token = ForumAccountService::instance()->token();
        if (!token.isEmpty())
            request.setRawHeader("Cookie", QStringLiteral("bbf_sid=%1").arg(token).toUtf8());
        const QString humanToken = ForumAccountService::instance()->humanCheckToken();
        if (!humanToken.isEmpty())
            request.setRawHeader("X-Human-Token", humanToken.toUtf8());

        QNetworkReply *reply = s_manager->post(request, data);
        QObject::connect(reply, &QNetworkReply::uploadProgress, reply,
                         [onProgress](qint64 sent, qint64 total) {
                             if (onProgress && total > 0)
                                 onProgress(int(sent * 100 / total));
                         });
        QObject::connect(reply, &QNetworkReply::finished, reply,
                         [reply, fileName, onOk, onFail]() {
                             const int status =
                                 reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
                             const QByteArray raw = reply->readAll();
                             const QNetworkReply::NetworkError error = reply->error();
                             reply->deleteLater();
                             if (error != QNetworkReply::NoError)
                             {
                                 const QString message = r2UploadErrorText(
                                     raw, ForumContentService::tr("资源上传失败，请稍后再试"));
                                 if (onFail)
                                     onFail(message, status);
                                 return;
                             }
                             const ForumResourceUpload upload = parseResourceUploadReply(
                                 QJsonDocument::fromJson(raw).object(), fileName);
                             if (!upload.isValid())
                             {
                                 if (onFail)
                                     onFail(ForumContentService::tr("资源上传失败，请稍后再试"), 0);
                                 return;
                             }
                             if (onOk)
                                 onOk(upload);
                         });
    };

    // 先问服务端：文件大于阈值且配置了 R2 时走分片直传，否则回 mode=direct
    QJsonObject prepareBody;
    prepareBody.insert(QStringLiteral("kind"), kind);
    prepareBody.insert(QStringLiteral("file_name"), fileName);
    prepareBody.insert(QStringLiteral("size"), static_cast<double>(fileSize));

    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("POST"), QStringLiteral("/api/upload/resource/direct/start"), prepareBody,
        [legacyUpload, onProgress, onOk, onFail, fileName, filePath, fileSize](
            const QJsonObject &root) {
            if (root.value(QStringLiteral("mode")).toString() != QLatin1String("r2"))
            {
                legacyUpload();
                return;
            }

            auto state = std::make_shared<R2ResourceUploadState>();
            state->file.setFileName(filePath);
            if (!state->file.open(QIODevice::ReadOnly))
            {
                if (onFail)
                    onFail(ForumContentService::tr("资源文件读不出来，文件可能被占用"), 0);
                return;
            }
            state->totalBytes = fileSize;
            state->partSize = static_cast<qint64>(root.value(QStringLiteral("part_size")).toDouble());
            state->uploadToken = root.value(QStringLiteral("upload_token")).toString();
            const QJsonArray partArray = root.value(QStringLiteral("parts")).toArray();
            for (const QJsonValue &value : partArray)
            {
                const QJsonObject item = value.toObject();
                const int number = item.value(QStringLiteral("part_number")).toInt();
                const QString url = item.value(QStringLiteral("url")).toString();
                if (number > 0 && !url.isEmpty() && QUrl(url).isValid())
                    state->parts.append(qMakePair(number, url));
            }
            std::sort(state->parts.begin(), state->parts.end(),
                      [](const QPair<int, QString> &a, const QPair<int, QString> &b) {
                          return a.first < b.first;
                      });

            const int expectedParts =
                state->partSize > 0 ? int((state->totalBytes + state->partSize - 1) / state->partSize)
                                    : 0;
            bool partsOk = state->uploadToken.size() >= 16 && state->partSize > 0 &&
                           expectedParts > 0 && state->parts.size() == expectedParts;
            for (int i = 0; partsOk && i < state->parts.size(); ++i)
                partsOk = state->parts.at(i).first == i + 1;
            if (!partsOk)
            {
                if (onFail)
                    onFail(ForumContentService::tr("云存储返回的分片信息不正确，请稍后再试"), 0);
                return;
            }

            std::weak_ptr<R2ResourceUploadState> weak = state;
            state->uploadNext = [weak, onProgress, onOk, onFail, fileName]() {
                const auto current = weak.lock();
                if (!current || current->nextIndex >= current->parts.size())
                    return;
                const int partNumber = current->parts.at(current->nextIndex).first;
                const QString partUrl = current->parts.at(current->nextIndex).second;
                const qint64 offset = static_cast<qint64>(partNumber - 1) * current->partSize;
                if (!current->file.seek(offset))
                {
                    if (onFail)
                        onFail(ForumContentService::tr("资源文件读不出来，文件可能被占用"), 0);
                    return;
                }
                const QByteArray chunk = current->file.read(current->partSize);
                if (chunk.isEmpty())
                {
                    if (onFail)
                        onFail(ForumContentService::tr("资源文件读不出来，文件可能被占用"), 0);
                    return;
                }
                current->hash.addData(chunk);

                QNetworkRequest request{QUrl(partUrl)};
                request.setHeader(QNetworkRequest::ContentTypeHeader,
                                  QStringLiteral("application/octet-stream"));
                request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("BlockBoxLauncher"));
                request.setTransferTimeout(600000);
                QNetworkReply *reply = s_manager->put(request, chunk);
                QObject::connect(reply, &QNetworkReply::uploadProgress, reply,
                                 [weak, onProgress](qint64 sent, qint64) {
                                     const auto state = weak.lock();
                                     if (state && onProgress && state->totalBytes > 0)
                                     {
                                         const qint64 sofar = state->doneBytes + sent;
                                         qint64 percent = sofar * 100 / state->totalBytes;
                                         if (percent < 0)
                                             percent = 0;
                                         if (percent > 100)
                                             percent = 100;
                                         onProgress(int(percent));
                                     }
                                 });
                QObject::connect(reply, &QNetworkReply::finished, reply,
                                 [reply, weak, chunkSize = chunk.size(), fileName, onOk, onFail]() {
                                     const int status = reply->attribute(
                                         QNetworkRequest::HttpStatusCodeAttribute).toInt();
                                     const QByteArray raw = reply->readAll();
                                     const QNetworkReply::NetworkError error = reply->error();
                                     QString etag = QString::fromLatin1(reply->rawHeader("ETag")).trimmed();
                                     reply->deleteLater();
                                     const auto state = weak.lock();
                                     if (!state)
                                         return;
                                     if (error != QNetworkReply::NoError || status < 200 || status >= 300)
                                     {
                                         if (onFail)
                                             onFail(r2UploadErrorText(
                                                        raw, ForumContentService::tr("分片上传失败，请检查网络后重试")),
                                                    status);
                                         return;
                                     }
                                     if (etag.startsWith(QLatin1Char('"')) &&
                                         etag.endsWith(QLatin1Char('"')) && etag.size() >= 2)
                                         etag = etag.mid(1, etag.size() - 2);
                                     if (etag.isEmpty())
                                     {
                                         if (onFail)
                                             onFail(ForumContentService::tr(
                                                        "云存储没有返回分片校验值，请稍后再试"),
                                                    0);
                                         return;
                                     }
                                     QJsonObject part;
                                     part.insert(QStringLiteral("part_number"),
                                                 state->parts.at(state->nextIndex).first);
                                     part.insert(QStringLiteral("etag"), etag);
                                     state->uploaded.append(part);
                                     state->doneBytes += chunkSize;
                                     state->nextIndex += 1;
                                     if (state->nextIndex < state->parts.size())
                                     {
                                         state->uploadNext();
                                         return;
                                     }

                                     QJsonArray partsArray;
                                     for (const QJsonObject &item : state->uploaded)
                                         partsArray.append(item);
                                     QJsonObject body;
                                     body.insert(QStringLiteral("upload_token"), state->uploadToken);
                                     body.insert(QStringLiteral("parts"), partsArray);
                                     body.insert(QStringLiteral("sha256"),
                                                 QString::fromLatin1(state->hash.result().toHex()));
                                     ForumAccountService::instance()->sendJson(
                                         QByteArrayLiteral("POST"),
                                         QStringLiteral("/api/upload/resource/direct/complete"), body,
                                         [fileName, onOk, onFail](const QJsonObject &response) {
                                             const ForumResourceUpload upload =
                                                 parseResourceUploadReply(response, fileName);
                                             if (!upload.isValid())
                                             {
                                                 if (onFail)
                                                     onFail(ForumContentService::tr(
                                                                "资源上传失败，请稍后再试"),
                                                            0);
                                                 return;
                                             }
                                             if (onOk)
                                                 onOk(upload);
                                         },
                                         onFail);
                                 });
            };
            state->uploadNext();
        },
        [legacyUpload, onFail](const QString &message, int status) {
            // 老论坛还没有直传接口：退回整包上传
            if (status == 404 || status == 405 || status == 501)
            {
                legacyUpload();
                return;
            }
            if (onFail)
                onFail(message, status);
        });
}

void ForumContentService::createResourceThread(const ForumResourcePublishRequest &request,
                                               std::function<void(int threadId)> onOk,
                                               FailHandler onFail)
{
    QJsonObject body;
    body.insert(QStringLiteral("board"), QStringLiteral("resource-share"));
    body.insert(QStringLiteral("title"), request.title);
    body.insert(QStringLiteral("content"), request.content);
    if (!request.tags.isEmpty())
    {
        QJsonArray tagArray;
        for (const QString &tag : request.tags)
            tagArray.append(tag);
        body.insert(QStringLiteral("tags"), tagArray);
    }
    body.insert(QStringLiteral("links"), resourceLinksToJson(request.links));
    appendWorkSource(body, request.source);
    body.insert(QStringLiteral("carousel"), carouselItemsToJson(request.carousel));
    if (request.coverUploadId > 0)
        body.insert(QStringLiteral("cover_upload_id"), request.coverUploadId);
    appendCollectionPick(body, request.collection);

    // 资源作品（Modrinth 的项目字段；版本文件在发布后单独上传）
    body.insert(QStringLiteral("resource_kind"), request.kind);
    if (!request.summary.trimmed().isEmpty())
        body.insert(QStringLiteral("resource_summary"), request.summary.trimmed());
    if (!request.categories.isEmpty())
    {
        QJsonArray categoryArray;
        for (const QString &category : request.categories)
            categoryArray.append(category);
        body.insert(QStringLiteral("resource_categories"), categoryArray);
    }
    if (!request.license.trimmed().isEmpty())
        body.insert(QStringLiteral("resource_license"), request.license.trimmed());
    if (request.iconUploadId > 0)
        body.insert(QStringLiteral("resource_icon_upload_id"), request.iconUploadId);

    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("POST"), QStringLiteral("/api/threads"), body,
        [onOk](const QJsonObject &root) {
            if (onOk)
                onOk(root.value(QStringLiteral("id")).toInt());
        },
        std::move(onFail));
}

void ForumContentService::addResourceVersion(
    int resourceId, int uploadId, const ForumResourceVersionInfo &version,
    std::function<void(const ForumResourceVersionInfo &)> onOk, FailHandler onFail)
{
    QJsonObject versionBody;
    versionBody.insert(QStringLiteral("name"), version.name);
    versionBody.insert(QStringLiteral("version"), version.version);
    versionBody.insert(QStringLiteral("game_versions"), QJsonArray::fromStringList(version.gameVersions));
    versionBody.insert(QStringLiteral("loaders"), QJsonArray::fromStringList(version.loaders));
    versionBody.insert(QStringLiteral("release_type"),
                       version.releaseType.isEmpty() ? QStringLiteral("release") : version.releaseType);
    versionBody.insert(QStringLiteral("changelog"), version.changelog);

    QJsonObject body;
    body.insert(QStringLiteral("upload_id"), uploadId);
    body.insert(QStringLiteral("version"), versionBody);

    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("POST"),
        QStringLiteral("/api/forum-resources/%1/versions").arg(resourceId), body,
        [onOk](const QJsonObject &root) {
            if (onOk)
                onOk(parseResourceVersionInfo(root.value(QStringLiteral("version")).toObject()));
        },
        std::move(onFail));
}

void ForumContentService::fetchPluginDownload(int threadId,
                                              std::function<void(const ForumPluginDownload &)> onOk,
                                              FailHandler onFail)
{
    ForumAccountService::instance()->getJson(
        QStringLiteral("/api/threads/%1/plugin/download").arg(threadId),
        [onOk](const QJsonObject &root) {
            ForumPluginDownload download;
            const QString url = root.value(QStringLiteral("url")).toString();
            if (url.startsWith(QLatin1String("/uploads/")))
                download.url = ForumAccountService::instance()->absoluteUrl(url);
            else
                download.url = url;   // 配了 CDN 时直接是绝对地址
            download.fileSize = static_cast<qint64>(root.value(QStringLiteral("size")).toDouble());
            download.filename = root.value(QStringLiteral("filename")).toString();
            if (onOk)
                onOk(download);
        },
        std::move(onFail));
}

void ForumContentService::fetchSchematicDownload(int threadId, int fileId,
                                                 std::function<void(const ForumSchematicDownload &)> onOk,
                                                 FailHandler onFail)
{
    QString path = QStringLiteral("/api/threads/%1/schematic/download").arg(threadId);
    // 一帖多份投影：选中的那份按 file= 版本 id 取，不传就是第一份
    if (fileId > 0)
        path += QStringLiteral("?file=%1").arg(fileId);
    ForumAccountService::instance()->getJson(
        path,
        [onOk](const QJsonObject &root) {
            ForumSchematicDownload download;
            const QString url = root.value(QStringLiteral("url")).toString();
            if (url.startsWith(QLatin1String("/uploads/")))
                download.url = ForumAccountService::instance()->absoluteUrl(url);
            else
                download.url = url;   // 配了 CDN 时直接是绝对地址
            download.fileSize = static_cast<qint64>(root.value(QStringLiteral("size")).toDouble());
            download.filename = root.value(QStringLiteral("filename")).toString();
            download.fileId = root.value(QStringLiteral("file_id")).toInt();
            download.label = root.value(QStringLiteral("label")).toString();
            if (onOk)
                onOk(download);
        },
        std::move(onFail));
}

void ForumContentService::fetchPluginVersions(
    int threadId, std::function<void(const QVector<ForumPluginVersionInfo> &)> onOk,
    FailHandler onFail)
{
    ForumAccountService::instance()->getJson(
        QStringLiteral("/api/threads/%1/plugin/versions").arg(threadId),
        [onOk](const QJsonObject &root) {
            QVector<ForumPluginVersionInfo> versions;
            const QJsonArray array = root.value(QStringLiteral("versions")).toArray();
            for (const QJsonValue &value : array)
            {
                const QJsonObject object = value.toObject();
                ForumPluginVersionInfo version;
                version.id = object.value(QStringLiteral("id")).toInt();
                version.uploadId = static_cast<qint64>(object.value(QStringLiteral("upload_id")).toDouble());
                version.version = object.value(QStringLiteral("version")).toString();
                version.fileSize = static_cast<qint64>(object.value(QStringLiteral("file_size")).toDouble());
                version.downloads = object.value(QStringLiteral("downloads")).toInt();
                version.createdAt = static_cast<qint64>(object.value(QStringLiteral("created_at")).toDouble());
                version.current = object.value(QStringLiteral("current")).toBool();
                if (version.isValid())
                    versions.append(version);
            }
            if (onOk)
                onOk(versions);
        },
        std::move(onFail));
}

void ForumContentService::uploadPluginVersion(int threadId, const QString &filePath,
                                              std::function<void(int percent)> onProgress,
                                              std::function<void()> onOk, FailHandler onFail)
{
    // 两步走：先传包拿 upload_id，再把它绑成这条主题的新版本
    uploadPluginPackage(
        filePath, std::move(onProgress),
        [threadId, onOk, onFail](const ForumPluginUpload &upload) mutable {
            if (!upload.isValid())
            {
                if (onFail)
                    onFail(QCoreApplication::tr("插件包上传失败，请重试"), 0);
                return;
            }
            QJsonObject body;
            body.insert(QStringLiteral("upload_id"), upload.uploadId);
            ForumAccountService::instance()->sendJson(
                QByteArrayLiteral("POST"),
                QStringLiteral("/api/threads/%1/plugin/versions").arg(threadId), body,
                [onOk](const QJsonObject &) {
                    if (onOk)
                        onOk();
                },
                std::move(onFail));
        },
        std::move(onFail));
}

void ForumContentService::replyToThread(int threadId, const QString &content, int replyToPostId,
                                        std::function<void()> onOk, FailHandler onFail)
{
    QJsonObject body;
    body.insert(QStringLiteral("content"), content);
    if (replyToPostId > 0)
        body.insert(QStringLiteral("reply_to"), replyToPostId);

    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("POST"), QStringLiteral("/api/threads/%1/posts").arg(threadId), body,
        [onOk](const QJsonObject &) {
            if (onOk)
                onOk();
        },
        std::move(onFail));
}

void ForumContentService::togglePostLike(int postId,
                                         std::function<void(bool liked, int likes)> onOk,
                                         FailHandler onFail)
{
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("POST"), QStringLiteral("/api/posts/%1/like").arg(postId), QJsonObject(),
        [onOk](const QJsonObject &root) {
            if (onOk)
                onOk(root.value(QStringLiteral("liked")).toBool(),
                     root.value(QStringLiteral("likes")).toInt());
        },
        std::move(onFail));
}

void ForumContentService::toggleThreadBookmark(int threadId,
                                               std::function<void(bool bookmarked)> onOk,
                                               FailHandler onFail)
{
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("POST"), QStringLiteral("/api/threads/%1/bookmark").arg(threadId),
        QJsonObject(),
        [onOk](const QJsonObject &root) {
            if (onOk)
                onOk(root.value(QStringLiteral("bookmarked")).toBool());
        },
        std::move(onFail));
}

void ForumContentService::tipThread(int threadId, int amount,
                                    std::function<void(int points)> onOk, FailHandler onFail)
{
    QJsonObject body;
    body.insert(QStringLiteral("amount"), amount);
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("POST"), QStringLiteral("/api/threads/%1/tip").arg(threadId), body,
        [onOk](const QJsonObject &root) {
            if (onOk)
            {
                // 服务端不回新余额时不硬凑一个 0，-1 表示「不知道」，调用方自己别乱改
                onOk(root.contains(QStringLiteral("points"))
                         ? root.value(QStringLiteral("points")).toInt()
                         : -1);
            }
        },
        std::move(onFail));
}

// ── 资源收藏同步 ─────────────────────────────────────────

namespace {

/** ContentType 枚举值 → 接口的 content_type 关键字 */
QString contentFavoriteTypeKey(int contentType)
{
    switch (static_cast<ContentType>(contentType))
    {
    case ContentType::DataPack: return QStringLiteral("datapack");
    case ContentType::ResourcePack: return QStringLiteral("resourcepack");
    case ContentType::ShaderPack: return QStringLiteral("shaderpack");
    case ContentType::World: return QStringLiteral("world");
    case ContentType::Modpack: return QStringLiteral("modpack");
    case ContentType::Mod:
    default: return QStringLiteral("mod");
    }
}

int contentFavoriteTypeFromKey(const QString &key)
{
    if (key == QLatin1String("datapack")) return int(ContentType::DataPack);
    if (key == QLatin1String("resourcepack")) return int(ContentType::ResourcePack);
    if (key == QLatin1String("shaderpack")) return int(ContentType::ShaderPack);
    if (key == QLatin1String("world")) return int(ContentType::World);
    if (key == QLatin1String("modpack")) return int(ContentType::Modpack);
    return int(ContentType::Mod);
}

/** 收藏条目 → 服务端 meta 快照（字段与 FavoriteItem 对应，缺省字段不下发） */
QJsonObject contentFavoriteMeta(const FavoriteItem &item)
{
    QJsonObject meta;
    meta.insert(QStringLiteral("name"), item.name);
    if (!item.chineseName.isEmpty())
        meta.insert(QStringLiteral("chineseName"), item.chineseName);
    if (!item.englishName.isEmpty())
        meta.insert(QStringLiteral("englishName"), item.englishName);
    if (!item.description.isEmpty())
        meta.insert(QStringLiteral("description"), item.description);
    if (!item.iconUrl.isEmpty())
        meta.insert(QStringLiteral("iconUrl"), item.iconUrl);
    if (!item.pageUrl.isEmpty())
        meta.insert(QStringLiteral("pageUrl"), item.pageUrl);
    if (!item.author.isEmpty())
        meta.insert(QStringLiteral("author"), item.author);
    if (item.downloadCount > 0)
        meta.insert(QStringLiteral("downloadCount"), double(item.downloadCount));
    if (item.bedrockClassId > 0)
        meta.insert(QStringLiteral("bedrockClassId"), item.bedrockClassId);
    if (!item.bedrockCategory.isEmpty())
        meta.insert(QStringLiteral("bedrockCategory"), item.bedrockCategory);
    return meta;
}

/** 服务端单条资源收藏 → FavoriteItem（id 格式与 FavoritesManager::makeItemId 一致） */
FavoriteItem contentFavoriteFromJson(const QJsonObject &object)
{
    FavoriteItem item;
    item.source = object.value(QStringLiteral("source")).toString();
    item.remoteId = object.value(QStringLiteral("remote_id")).toString();
    item.id = item.source + QLatin1Char(':') + item.remoteId;
    item.contentType = contentFavoriteTypeFromKey(
        object.value(QStringLiteral("content_type")).toString());

    const QJsonObject meta = object.value(QStringLiteral("meta")).toObject();
    item.name = meta.value(QStringLiteral("name")).toString();
    item.chineseName = meta.value(QStringLiteral("chineseName")).toString();
    item.englishName = meta.value(QStringLiteral("englishName")).toString();
    item.description = meta.value(QStringLiteral("description")).toString();
    item.iconUrl = meta.value(QStringLiteral("iconUrl")).toString();
    item.pageUrl = meta.value(QStringLiteral("pageUrl")).toString();
    item.author = meta.value(QStringLiteral("author")).toString();
    item.downloadCount = qint64(meta.value(QStringLiteral("downloadCount")).toDouble());
    item.bedrockClassId = meta.value(QStringLiteral("bedrockClassId")).toInt();
    item.bedrockCategory = meta.value(QStringLiteral("bedrockCategory")).toString();
    item.addedAt = qint64(object.value(QStringLiteral("created_at")).toDouble()) * 1000;  // 秒 → 毫秒
    return item;
}

}  // namespace

void ForumContentService::addContentFavorite(const FavoriteItem &item,
                                             std::function<void()> onOk, FailHandler onFail)
{
    QJsonObject body;
    body.insert(QStringLiteral("source"), item.source);
    body.insert(QStringLiteral("remote_id"), item.remoteId);
    body.insert(QStringLiteral("content_type"), contentFavoriteTypeKey(item.contentType));
    body.insert(QStringLiteral("meta"), contentFavoriteMeta(item));
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("POST"), QStringLiteral("/api/me/content-favorites"), body,
        [onOk](const QJsonObject &) {
            if (onOk)
                onOk();
        },
        std::move(onFail));
}

void ForumContentService::removeContentFavorite(const QString &source, const QString &remoteId,
                                                std::function<void()> onOk, FailHandler onFail)
{
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("DELETE"),
        QStringLiteral("/api/me/content-favorites/%1/%2").arg(source, remoteId),
        QJsonObject(),
        [onOk](const QJsonObject &) {
            if (onOk)
                onOk();
        },
        std::move(onFail));
}

void ForumContentService::fetchContentFavorites(
    int page, int perPage,
    std::function<void(const QVector<FavoriteItem> &, int total)> onOk, FailHandler onFail)
{
    const QString path =
        QStringLiteral("/api/me/content-favorites?page=%1&per_page=%2").arg(page).arg(perPage);
    ForumAccountService::instance()->getJson(
        path,
        [onOk](const QJsonObject &root) {
            QVector<FavoriteItem> items;
            const QJsonArray array = root.value(QStringLiteral("items")).toArray();
            items.reserve(array.size());
            for (const QJsonValue &value : array)
            {
                items.append(contentFavoriteFromJson(value.toObject()));
            }
            const int total = root.value(QStringLiteral("pagination"))
                                  .toObject()
                                  .value(QStringLiteral("total"))
                                  .toInt();
            if (onOk)
                onOk(items, total);
        },
        std::move(onFail));
}

void ForumContentService::pushContentFavoritesBulk(const QVector<FavoriteItem> &items,
                                                   std::function<void(int added)> onOk,
                                                   FailHandler onFail)
{
    QJsonArray array;
    for (const FavoriteItem &item : items)
    {
        QJsonObject entry;
        entry.insert(QStringLiteral("source"), item.source);
        entry.insert(QStringLiteral("remote_id"), item.remoteId);
        entry.insert(QStringLiteral("content_type"), contentFavoriteTypeKey(item.contentType));
        entry.insert(QStringLiteral("meta"), contentFavoriteMeta(item));
        array.append(entry);
    }
    QJsonObject body;
    body.insert(QStringLiteral("items"), array);
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("POST"), QStringLiteral("/api/me/content-favorites/bulk"), body,
        [onOk](const QJsonObject &root) {
            if (onOk)
                onOk(root.value(QStringLiteral("added")).toInt());
        },
        std::move(onFail));
}

void ForumContentService::editPost(int postId, const QString &content,
                                   std::function<void()> onOk, FailHandler onFail)
{
    QJsonObject body;
    body.insert(QStringLiteral("content"), content);
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("PATCH"), QStringLiteral("/api/posts/%1").arg(postId), body,
        [onOk](const QJsonObject &) {
            if (onOk)
                onOk();
        },
        std::move(onFail));
}

void ForumContentService::deletePost(int postId, std::function<void()> onOk, FailHandler onFail)
{
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("DELETE"), QStringLiteral("/api/posts/%1").arg(postId), QJsonObject(),
        [onOk](const QJsonObject &) {
            if (onOk)
                onOk();
        },
        std::move(onFail));
}

void ForumContentService::editThread(int threadId, const QString &title, const QStringList &tags,
                                     const QVector<ForumResourceLink> &links,
                                     std::function<void()> onOk, FailHandler onFail)
{
    QJsonObject body;
    if (!title.isEmpty())
        body.insert(QStringLiteral("title"), title);
    if (!tags.isEmpty())
        body.insert(QStringLiteral("tags"), tags.join(QStringLiteral(",")));
    // 链接始终带上：空数组表示「全部清空」，服务端只对挂了插件/投影的帖子生效
    body.insert(QStringLiteral("links"), resourceLinksToJson(links));
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("PATCH"), QStringLiteral("/api/threads/%1").arg(threadId), body,
        [onOk](const QJsonObject &) {
            if (onOk)
                onOk();
        },
        std::move(onFail));
}

void ForumContentService::deleteThread(int threadId, std::function<void()> onOk, FailHandler onFail)
{
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("DELETE"), QStringLiteral("/api/threads/%1").arg(threadId), QJsonObject(),
        [onOk](const QJsonObject &) {
            if (onOk)
                onOk();
        },
        std::move(onFail));
}

void ForumContentService::updateThreadCarousel(int threadId, const QVector<ForumCarouselItem> &items,
                                               std::function<void()> onOk, FailHandler onFail)
{
    // 整体替换式：服务端收到 carousel 字段就全量重建；空数组 = 清空轮播
    QJsonObject body;
    body.insert(QStringLiteral("carousel"), carouselItemsToJson(items));
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("PATCH"), QStringLiteral("/api/threads/%1").arg(threadId), body,
        [onOk](const QJsonObject &) {
            if (onOk)
                onOk();
        },
        std::move(onFail));
}

void ForumContentService::reportPost(int postId, const QString &category, const QString &reason,
                                     std::function<void()> onOk, FailHandler onFail)
{
    QJsonObject body;
    body.insert(QStringLiteral("post_id"), postId);
    body.insert(QStringLiteral("category"), category);
    body.insert(QStringLiteral("reason"), reason);
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("POST"), QStringLiteral("/api/reports"), body,
        [onOk](const QJsonObject &) {
            if (onOk)
                onOk();
        },
        std::move(onFail));
}

// ── 资源帖评论 ───────────────────────────────────────────

void ForumContentService::fetchComments(
    int threadId, int page,
    std::function<void(const QVector<ForumComment> &, const ForumPagination &)> onOk,
    FailHandler onFail)
{
    QString path = QStringLiteral("/api/threads/%1/comments").arg(threadId);
    if (page > 1)
        path += QStringLiteral("?page=%1").arg(page);

    ForumAccountService::instance()->getJson(
        path,
        [this, onOk](const QJsonObject &root) {
            QVector<ForumComment> comments;
            const QJsonArray array = root.value(QStringLiteral("comments")).toArray();
            for (const QJsonValue &value : array)
                comments.append(parseComment(value.toObject()));
            const ForumPagination pagination =
                parsePagination(root.value(QStringLiteral("pagination")).toObject());
            if (onOk)
                onOk(comments, pagination);
        },
        std::move(onFail));
}

void ForumContentService::postComment(int threadId, const QString &content,
                                      std::function<void(const ForumComment &)> onOk,
                                      FailHandler onFail)
{
    QJsonObject body;
    body.insert(QStringLiteral("content"), content);
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("POST"), QStringLiteral("/api/threads/%1/comments").arg(threadId), body,
        [this, onOk](const QJsonObject &root) {
            if (onOk)
                onOk(parseComment(root.value(QStringLiteral("comment")).toObject()));
        },
        std::move(onFail));
}

void ForumContentService::toggleCommentLike(int commentId,
                                            std::function<void(bool liked, int likes)> onOk,
                                            FailHandler onFail)
{
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("POST"), QStringLiteral("/api/comments/%1/like").arg(commentId),
        QJsonObject(),
        [onOk](const QJsonObject &root) {
            if (onOk)
                onOk(root.value(QStringLiteral("liked")).toBool(),
                     root.value(QStringLiteral("likes")).toInt());
        },
        std::move(onFail));
}

void ForumContentService::deleteComment(int commentId, std::function<void()> onOk,
                                        FailHandler onFail)
{
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("DELETE"), QStringLiteral("/api/comments/%1").arg(commentId),
        QJsonObject(),
        [onOk](const QJsonObject &) {
            if (onOk)
                onOk();
        },
        std::move(onFail));
}

void ForumContentService::reportComment(int commentId, const QString &category,
                                        const QString &reason, std::function<void()> onOk,
                                        FailHandler onFail)
{
    QJsonObject body;
    body.insert(QStringLiteral("category"), category);
    body.insert(QStringLiteral("reason"), reason);
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("POST"), QStringLiteral("/api/comments/%1/report").arg(commentId), body,
        [onOk](const QJsonObject &) {
            if (onOk)
                onOk();
        },
        std::move(onFail));
}

void ForumContentService::setThreadPinned(int threadId, bool pinned, std::function<void()> onOk,
                                          FailHandler onFail)
{
    QJsonObject body;
    body.insert(QStringLiteral("pinned"), pinned);
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("PATCH"), QStringLiteral("/api/admin/threads/%1").arg(threadId), body,
        [onOk](const QJsonObject &) {
            if (onOk)
                onOk();
        },
        std::move(onFail));
}

void ForumContentService::setThreadLocked(int threadId, bool locked, std::function<void()> onOk,
                                          FailHandler onFail)
{
    QJsonObject body;
    body.insert(QStringLiteral("locked"), locked);
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("PATCH"), QStringLiteral("/api/admin/threads/%1").arg(threadId), body,
        [onOk](const QJsonObject &) {
            if (onOk)
                onOk();
        },
        std::move(onFail));
}

// ────────────────────────────────────────────────────────────── 转载认领

void ForumContentService::createClaim(int threadId, const QString &message,
                                      std::function<void(const ForumClaimInfo &)> onOk,
                                      FailHandler onFail)
{
    QJsonObject body;
    body.insert(QStringLiteral("message"), message);
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("POST"), QStringLiteral("/api/threads/%1/claim").arg(threadId), body,
        [this, onOk](const QJsonObject &root) {
            if (onOk)
                onOk(parseClaim(root.value(QStringLiteral("claim")).toObject()));
        },
        std::move(onFail));
}

void ForumContentService::fetchClaims(
    bool incoming, int threadId, const QString &status, int page,
    std::function<void(const QVector<ForumClaimInfo> &, const ForumPagination &)> onOk,
    FailHandler onFail)
{
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("box"), incoming ? QStringLiteral("incoming")
                                                       : QStringLiteral("outgoing"));
    if (!status.isEmpty())
        query.addQueryItem(QStringLiteral("status"), status);
    if (threadId > 0)
        query.addQueryItem(QStringLiteral("thread_id"), QString::number(threadId));
    if (page > 1)
        query.addQueryItem(QStringLiteral("page"), QString::number(page));

    const QString path = QStringLiteral("/api/me/claims?") + query.toString(QUrl::FullyEncoded);
    ForumAccountService::instance()->getJson(
        path,
        [this, onOk](const QJsonObject &root) {
            QVector<ForumClaimInfo> claims;
            const QJsonArray array = root.value(QStringLiteral("claims")).toArray();
            for (const QJsonValue &value : array)
                claims.append(parseClaim(value.toObject()));
            const ForumPagination pagination =
                parsePagination(root.value(QStringLiteral("pagination")).toObject());
            if (onOk)
                onOk(claims, pagination);
        },
        std::move(onFail));
}

void ForumContentService::fetchClaim(int claimId,
                                     std::function<void(const ForumClaimDetail &)> onOk,
                                     FailHandler onFail)
{
    ForumAccountService::instance()->getJson(
        QStringLiteral("/api/claims/%1").arg(claimId),
        [this, onOk](const QJsonObject &root) {
            ForumClaimDetail detail;
            detail.claim = parseClaim(root.value(QStringLiteral("claim")).toObject());
            detail.myRole = root.value(QStringLiteral("my_role")).toString();
            const QJsonArray messages = root.value(QStringLiteral("messages")).toArray();
            for (const QJsonValue &value : messages)
                detail.messages.append(parseClaimMessage(value.toObject()));
            if (onOk)
                onOk(detail);
        },
        std::move(onFail));
}

void ForumContentService::sendClaimMessage(int claimId, const QString &content,
                                           std::function<void()> onOk, FailHandler onFail)
{
    QJsonObject body;
    body.insert(QStringLiteral("content"), content);
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("POST"), QStringLiteral("/api/claims/%1/messages").arg(claimId), body,
        [onOk](const QJsonObject &) {
            if (onOk)
                onOk();
        },
        std::move(onFail));
}

void ForumContentService::approveClaim(int claimId, std::function<void()> onOk, FailHandler onFail)
{
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("POST"), QStringLiteral("/api/claims/%1/approve").arg(claimId), QJsonObject(),
        [onOk](const QJsonObject &) {
            if (onOk)
                onOk();
        },
        std::move(onFail));
}

void ForumContentService::rejectClaim(int claimId, const QString &reply,
                                      std::function<void()> onOk, FailHandler onFail)
{
    QJsonObject body;
    body.insert(QStringLiteral("reply"), reply);
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("POST"), QStringLiteral("/api/claims/%1/reject").arg(claimId), body,
        [onOk](const QJsonObject &) {
            if (onOk)
                onOk();
        },
        std::move(onFail));
}

void ForumContentService::cancelClaim(int claimId, std::function<void()> onOk, FailHandler onFail)
{
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("POST"), QStringLiteral("/api/claims/%1/cancel").arg(claimId), QJsonObject(),
        [onOk](const QJsonObject &) {
            if (onOk)
                onOk();
        },
        std::move(onFail));
}

// ────────────────────────────────────────────────────────────── 通知

void ForumContentService::fetchNotifications(
    int page,
    std::function<void(const QVector<ForumNotificationItem> &, int unread,
                       const ForumPagination &)> onOk,
    FailHandler onFail)
{
    QString path = QStringLiteral("/api/notifications?per_page=20");
    if (page > 1)
        path += QStringLiteral("&page=%1").arg(page);

    ForumAccountService::instance()->getJson(
        path,
        [this, onOk](const QJsonObject &root) {
            QVector<ForumNotificationItem> items;
            const QJsonArray array = root.value(QStringLiteral("items")).toArray();
            for (const QJsonValue &value : array)
            {
                const QJsonObject object = value.toObject();
                ForumNotificationItem item;
                item.id = object.value(QStringLiteral("id")).toInt();
                item.type = object.value(QStringLiteral("type")).toString();
                item.targetKind = object.value(QStringLiteral("target_kind")).toString();
                item.threadId = object.value(QStringLiteral("thread_id")).toInt();
                item.postId = object.value(QStringLiteral("post_id")).toInt();
                item.threadTitle = object.value(QStringLiteral("thread_title")).toString();
                item.excerpt = object.value(QStringLiteral("excerpt")).toString();
                item.count = object.value(QStringLiteral("count")).toInt();
                if (item.count <= 0)
                    item.count = 1;
                item.unread = object.value(QStringLiteral("unread")).toBool();
                item.unreadCount = object.value(QStringLiteral("unread_count")).toInt();
                item.requestId = object.value(QStringLiteral("request_id")).toInt();
                item.createdAt = static_cast<qint64>(object.value(QStringLiteral("created_at")).toDouble());

                const QJsonArray actors = object.value(QStringLiteral("actors")).toArray();
                for (const QJsonValue &actor : actors)
                {
                    const QJsonObject actorObject = actor.toObject();
                    QString name = actorObject.value(QStringLiteral("display_name")).toString();
                    if (name.isEmpty())
                        name = actorObject.value(QStringLiteral("username")).toString();
                    if (!name.isEmpty())
                        item.actorNames.append(name);
                    const int actorId = actorObject.value(QStringLiteral("id")).toInt();
                    if (actorId > 0)
                        item.actorIds.append(actorId);
                }

                const QJsonArray ids = object.value(QStringLiteral("ids")).toArray();
                for (const QJsonValue &id : ids)
                    item.ids.append(id.toInt());
                if (item.ids.isEmpty())
                    item.ids.append(item.id);

                items.append(item);
            }
            const int unread = root.value(QStringLiteral("unread")).toInt();
            const ForumPagination pagination = parsePagination(root.value(QStringLiteral("pagination")).toObject());
            if (onOk)
                onOk(items, unread, pagination);
        },
        std::move(onFail));
}

void ForumContentService::markNotificationsRead(const QVector<int> &ids,
                                                std::function<void(int unread)> onOk,
                                                FailHandler onFail)
{
    QJsonObject body;
    if (!ids.isEmpty())
    {
        QJsonArray idArray;
        for (int id : ids)
            idArray.append(id);
        body.insert(QStringLiteral("ids"), idArray);
    }
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("POST"), QStringLiteral("/api/notifications/read"), body,
        [onOk](const QJsonObject &root) {
            if (onOk)
                onOk(root.value(QStringLiteral("unread")).toInt());
        },
        std::move(onFail));
}

// ────────────────────────────────────────────────────────────── 解析

ForumClaimInfo ForumContentService::parseClaim(const QJsonObject &object)
{
    ForumClaimInfo claim;
    claim.id = object.value(QStringLiteral("id")).toInt();
    claim.threadId = object.value(QStringLiteral("thread_id")).toInt();
    claim.threadTitle = object.value(QStringLiteral("thread")).toObject()
                            .value(QStringLiteral("title")).toString();
    claim.message = object.value(QStringLiteral("message")).toString();
    claim.status = object.value(QStringLiteral("status")).toString();
    claim.createdAt = static_cast<qint64>(object.value(QStringLiteral("created_at")).toDouble());
    claim.updatedAt = static_cast<qint64>(object.value(QStringLiteral("updated_at")).toDouble());
    claim.handledAt = static_cast<qint64>(object.value(QStringLiteral("handled_at")).toDouble());
    claim.claimant = parseAuthor(object.value(QStringLiteral("claimant")).toObject());
    claim.author = parseAuthor(object.value(QStringLiteral("author")).toObject());
    claim.messageCount = object.value(QStringLiteral("message_count")).toInt();
    claim.lastMessage = object.value(QStringLiteral("last_message")).toString();
    claim.lastMessageAt =
        static_cast<qint64>(object.value(QStringLiteral("last_message_at")).toDouble());
    return claim;
}

ForumClaimMessage ForumContentService::parseClaimMessage(const QJsonObject &object)
{
    ForumClaimMessage message;
    message.id = object.value(QStringLiteral("id")).toInt();
    message.content = object.value(QStringLiteral("content")).toString();
    message.createdAt = static_cast<qint64>(object.value(QStringLiteral("created_at")).toDouble());
    message.sender = parseAuthor(object.value(QStringLiteral("sender")).toObject());
    return message;
}

ForumBoard ForumContentService::parseBoard(const QJsonObject &object)
{
    ForumBoard board;
    board.id = object.value(QStringLiteral("id")).toInt();
    board.slug = object.value(QStringLiteral("slug")).toString();
    board.name = object.value(QStringLiteral("name")).toString();
    board.description = object.value(QStringLiteral("description")).toString();
    board.icon = object.value(QStringLiteral("icon")).toString();
    board.threads = object.value(QStringLiteral("thread_count")).toInt();
    board.posts = object.value(QStringLiteral("post_count")).toInt();
    return board;
}

ForumThreadInfo ForumContentService::parseThreadInfo(const QJsonObject &object)
{
    ForumThreadInfo info;
    info.id = object.value(QStringLiteral("id")).toInt();
    info.title = object.value(QStringLiteral("title")).toString();
    info.pinned = object.value(QStringLiteral("pinned")).toBool();
    info.locked = object.value(QStringLiteral("locked")).toBool();
    info.views = object.value(QStringLiteral("views")).toInt();
    info.replies = object.value(QStringLiteral("reply_count")).toInt();
    info.comments = object.value(QStringLiteral("comment_count")).toInt();
    info.createdAt = static_cast<qint64>(object.value(QStringLiteral("created_at")).toDouble());
    info.lastPostAt = static_cast<qint64>(object.value(QStringLiteral("last_post_at")).toDouble());
    info.bookmarked = object.value(QStringLiteral("bookmarked")).toBool();
    info.snippet = object.value(QStringLiteral("snippet")).toString();
    info.tags = parseTags(object.value(QStringLiteral("tags")));

    const QJsonObject board = object.value(QStringLiteral("board")).toObject();
    info.boardSlug = board.value(QStringLiteral("slug")).toString();
    info.boardName = board.value(QStringLiteral("name")).toString();

    const QJsonObject author = object.value(QStringLiteral("author")).toObject();
    info.authorId = author.value(QStringLiteral("id")).toInt();
    info.authorName = authorName(author);
    info.authorAvatar = author.value(QStringLiteral("avatar")).toString();
    info.plugin = parsePluginInfo(object.value(QStringLiteral("plugin")).toObject());
    info.schematic = parseSchematicInfo(object.value(QStringLiteral("schematic")).toObject());
    info.resource = parseResourceInfo(object.value(QStringLiteral("resource")).toObject());
    info.tutorial = object.value(QStringLiteral("tutorial")).toBool();
    info.question = parseQuestionInfo(object.value(QStringLiteral("question")).toObject());
    info.navigation = parseNavigationInfo(object.value(QStringLiteral("navigation")).toObject());
    const QJsonObject coverObject = object.value(QStringLiteral("cover")).toObject();
    info.cover.url = coverObject.value(QStringLiteral("url")).toString();
    info.cover.thumb = coverObject.value(QStringLiteral("thumb")).toString();
    info.cover.cdn = coverObject.value(QStringLiteral("cdn")).toString();
    if (object.contains(QStringLiteral("carousel")))
    {
        const QJsonArray carousel = object.value(QStringLiteral("carousel")).toArray();
        for (const QJsonValue &value : carousel)
        {
            const QJsonObject item = value.toObject();
            ForumCarouselItem entry;
            const QString kind = item.value(QStringLiteral("kind")).toString();
            entry.url = item.value(QStringLiteral("url")).toString();
            if (kind == QLatin1String("bilibili"))
            {
                entry.type = ForumCarouselItem::Bilibili;
            }
            else
            {
                entry.type = ForumCarouselItem::Image;
                entry.uploadId = item.value(QStringLiteral("upload_id")).toInt();
                entry.thumb = item.value(QStringLiteral("thumb")).toString();
            }
            if (entry.isValid())
                info.carousel.append(entry);
        }
    }
    const QJsonObject source = object.value(QStringLiteral("source")).toObject();
    info.source.type = source.value(QStringLiteral("type")).toString();
    info.source.url = source.value(QStringLiteral("url")).toString();
    info.source.note = source.value(QStringLiteral("note")).toString();
    // 作品合集：只有进了合集的帖子才带 collection 对象
    const QJsonObject collection = object.value(QStringLiteral("collection")).toObject();
    info.collectionId = collection.value(QStringLiteral("id")).toInt();
    info.collectionTitle = collection.value(QStringLiteral("title")).toString();
    // 转载认领：只有转载帖的详情接口才带 claim（列表接口不带）
    const QJsonObject claimObject = object.value(QStringLiteral("claim")).toObject();
    if (!claimObject.isEmpty())
    {
        info.claim.present = true;
        info.claim.canClaim = claimObject.value(QStringLiteral("can_claim")).toBool();
        info.claim.incoming = claimObject.value(QStringLiteral("incoming")).toInt();
        const QJsonObject mine = claimObject.value(QStringLiteral("mine")).toObject();
        if (!mine.isEmpty())
        {
            info.claim.mineId = mine.value(QStringLiteral("id")).toInt();
            info.claim.mineStatus = mine.value(QStringLiteral("status")).toString();
            info.claim.mineMessage = mine.value(QStringLiteral("message")).toString();
            info.claim.mineCreatedAt =
                static_cast<qint64>(mine.value(QStringLiteral("created_at")).toDouble());
        }
    }
    if (object.contains(QStringLiteral("attachments")))
    {
        const QJsonArray attachments = object.value(QStringLiteral("attachments")).toArray();
        for (const QJsonValue &value : attachments)
            info.attachments.append(parseAttachmentInfo(value.toObject()));
    }
    return info;
}

ForumQuestionInfo ForumContentService::parseQuestionInfo(const QJsonObject &object)
{
    ForumQuestionInfo question;
    question.bounty = object.value(QStringLiteral("bounty")).toInt();
    question.status = object.value(QStringLiteral("status")).toString();
    question.deadline = static_cast<qint64>(object.value(QStringLiteral("deadline")).toDouble());
    question.winnerPostId = object.value(QStringLiteral("winner_post_id")).toInt();
    question.winnerUserId = object.value(QStringLiteral("winner_user_id")).toInt();
    question.settleSource = object.value(QStringLiteral("settle_source")).toString();
    question.settledAt = static_cast<qint64>(object.value(QStringLiteral("settled_at")).toDouble());
    question.remaining = static_cast<qint64>(object.value(QStringLiteral("remaining")).toDouble());
    question.daysLeft = object.value(QStringLiteral("days_left")).toInt();
    question.canAccept = object.value(QStringLiteral("can_accept")).toBool();

    // 中奖人：详情接口给 { post_id, floor, user }，列表接口只有 id
    const QJsonObject winner = object.value(QStringLiteral("winner")).toObject();
    if (!winner.isEmpty())
    {
        question.winnerPostId = winner.value(QStringLiteral("post_id")).toInt(question.winnerPostId);
        question.winnerFloor = winner.value(QStringLiteral("floor")).toInt();
        const QJsonObject user = winner.value(QStringLiteral("user")).toObject();
        question.winnerUserId = user.value(QStringLiteral("id")).toInt(question.winnerUserId);
        question.winnerName = authorName(user);
        question.winnerAvatar = user.value(QStringLiteral("avatar")).toString();
    }
    return question;
}

ForumNavigationInfo ForumContentService::parseNavigationInfo(const QJsonObject &object)
{
    ForumNavigationInfo navigation;
    navigation.kind = object.value(QStringLiteral("kind")).toString();
    navigation.url = object.value(QStringLiteral("url")).toString();
    return navigation;
}

ForumCollectionInfo ForumContentService::parseCollectionInfo(const QJsonObject &object)
{
    ForumCollectionInfo collection;
    collection.id = object.value(QStringLiteral("id")).toInt();
    collection.title = object.value(QStringLiteral("title")).toString();
    collection.summary = object.value(QStringLiteral("summary")).toString();
    collection.threadCount = object.value(QStringLiteral("thread_count")).toInt();
    collection.createdAt = static_cast<qint64>(object.value(QStringLiteral("created_at")).toDouble());
    collection.updatedAt = static_cast<qint64>(object.value(QStringLiteral("updated_at")).toDouble());
    const QJsonObject cover = object.value(QStringLiteral("cover")).toObject();
    collection.cover.url = cover.value(QStringLiteral("url")).toString();
    collection.cover.thumb = cover.value(QStringLiteral("thumb")).toString();
    collection.cover.cdn = cover.value(QStringLiteral("cdn")).toString();
    collection.author = parseAuthor(object.value(QStringLiteral("author")).toObject());
    return collection;
}

ForumAttachmentInfo ForumContentService::parseAttachmentInfo(const QJsonObject &object)
{    ForumAttachmentInfo attachment;
    attachment.id = object.value(QStringLiteral("id")).toInt();
    attachment.name = object.value(QStringLiteral("name")).toString();
    attachment.fileName = object.value(QStringLiteral("file_name")).toString();
    if (attachment.fileName.isEmpty())
        attachment.fileName = object.value(QStringLiteral("filename")).toString();
    attachment.fileSize = static_cast<qint64>(object.value(QStringLiteral("file_size")).toDouble());
    attachment.downloads = object.value(QStringLiteral("downloads")).toInt();
    attachment.url = object.value(QStringLiteral("url")).toString();
    return attachment;
}

ForumPluginInfo ForumContentService::parsePluginInfo(const QJsonObject &object)
{
    ForumPluginInfo plugin;
    plugin.id = object.value(QStringLiteral("id")).toInt();
    plugin.uploadId = object.value(QStringLiteral("upload_id")).toInt();
    plugin.pluginId = object.value(QStringLiteral("plugin_id")).toString();
    plugin.name = object.value(QStringLiteral("name")).toString();
    plugin.version = object.value(QStringLiteral("version")).toString();
    plugin.author = object.value(QStringLiteral("author")).toString();
    plugin.description = object.value(QStringLiteral("description")).toString();
    plugin.icon = object.value(QStringLiteral("icon")).toString();
    plugin.fileSize = static_cast<qint64>(object.value(QStringLiteral("file_size")).toDouble());
    plugin.links = parseResourceLinks(object.value(QStringLiteral("links")));
    plugin.downloads = object.value(QStringLiteral("downloads")).toInt();
    return plugin;
}

ForumSchematicInfo ForumContentService::parseSchematicInfo(const QJsonObject &object)
{
    ForumSchematicInfo schematic;
    schematic.id = object.value(QStringLiteral("id")).toInt();
    schematic.uploadId = object.value(QStringLiteral("upload_id")).toInt();
    schematic.name = object.value(QStringLiteral("name")).toString();
    schematic.fileName = object.value(QStringLiteral("file_name")).toString();
    if (schematic.fileName.isEmpty())
        schematic.fileName = object.value(QStringLiteral("filename")).toString();
    schematic.fileSize = static_cast<qint64>(object.value(QStringLiteral("file_size")).toDouble());
    schematic.fileCount = object.value(QStringLiteral("file_count")).toInt();
    schematic.files = parseSchematicFiles(object.value(QStringLiteral("files")));
    schematic.links = parseResourceLinks(object.value(QStringLiteral("links")));
    schematic.downloads = object.value(QStringLiteral("downloads")).toInt();
    return schematic;
}

QVector<ForumSchematicFileInfo> ForumContentService::parseSchematicFiles(const QJsonValue &value)
{
    QVector<ForumSchematicFileInfo> files;
    const QJsonArray array = value.toArray();
    for (const QJsonValue &entry : array)
    {
        const QJsonObject object = entry.toObject();
        ForumSchematicFileInfo file;
        file.id = object.value(QStringLiteral("id")).toInt();
        file.uploadId = object.value(QStringLiteral("upload_id")).toInt();
        file.label = object.value(QStringLiteral("label")).toString();
        file.fileName = object.value(QStringLiteral("file_name")).toString();
        if (file.label.isEmpty())
            file.label = QFileInfo(file.fileName).completeBaseName();
        file.fileSize = static_cast<qint64>(object.value(QStringLiteral("file_size")).toDouble());
        file.downloads = object.value(QStringLiteral("downloads")).toInt();
        if (file.isValid())
            files.append(file);
    }
    return files;
}

ForumResourceVersionInfo ForumContentService::parseResourceVersionInfo(const QJsonObject &object)
{
    ForumResourceVersionInfo version;
    version.id = object.value(QStringLiteral("id")).toInt();
    version.uploadId = static_cast<qint64>(object.value(QStringLiteral("upload_id")).toDouble());
    version.name = object.value(QStringLiteral("name")).toString();
    version.version = object.value(QStringLiteral("version")).toString();
    version.gameVersions = parseTags(object.value(QStringLiteral("game_versions")));
    version.loaders = parseTags(object.value(QStringLiteral("loaders")));
    const QString releaseType = object.value(QStringLiteral("release_type")).toString();
    if (!releaseType.isEmpty())
        version.releaseType = releaseType;
    version.changelog = object.value(QStringLiteral("changelog")).toString();
    version.fileName = object.value(QStringLiteral("file_name")).toString();
    version.fileSize = static_cast<qint64>(object.value(QStringLiteral("file_size")).toDouble());
    version.fileHash = object.value(QStringLiteral("file_hash")).toString();
    version.downloads = object.value(QStringLiteral("downloads")).toInt();
    version.createdAt = static_cast<qint64>(object.value(QStringLiteral("created_at")).toDouble());
    version.downloadUrl = object.value(QStringLiteral("download_url")).toString();
    return version;
}

ForumResourceInfo ForumContentService::parseResourceInfo(const QJsonObject &object)
{
    ForumResourceInfo resource;
    resource.id = object.value(QStringLiteral("id")).toInt();
    resource.threadId = object.value(QStringLiteral("thread_id")).toInt();
    resource.kind = object.value(QStringLiteral("kind")).toString();
    resource.name = object.value(QStringLiteral("name")).toString();
    resource.summary = object.value(QStringLiteral("summary")).toString();
    resource.description = object.value(QStringLiteral("description")).toString();
    resource.categories = parseTags(object.value(QStringLiteral("categories")));
    resource.license = object.value(QStringLiteral("license")).toString();
    resource.icon = object.value(QStringLiteral("icon")).toString();
    resource.gallery = parseTags(object.value(QStringLiteral("gallery")));
    resource.links = parseResourceLinks(object.value(QStringLiteral("links")));
    resource.downloads = static_cast<qint64>(object.value(QStringLiteral("downloads")).toDouble());
    resource.versionCount = object.value(QStringLiteral("version_count")).toInt();
    resource.createdAt = static_cast<qint64>(object.value(QStringLiteral("created_at")).toDouble());
    resource.threadTitle = object.value(QStringLiteral("title")).toString();
    resource.author = parseAuthor(object.value(QStringLiteral("author")).toObject());
    if (object.contains(QStringLiteral("latest_version")))
        resource.latestVersion =
            parseResourceVersionInfo(object.value(QStringLiteral("latest_version")).toObject());
    const QJsonArray versions = object.value(QStringLiteral("versions")).toArray();
    for (const QJsonValue &entry : versions)
    {
        const ForumResourceVersionInfo version = parseResourceVersionInfo(entry.toObject());
        if (version.isValid())
            resource.versions.append(version);
    }
    if (resource.versions.isEmpty() && resource.latestVersion.isValid())
        resource.versions.append(resource.latestVersion);
    if (resource.versionCount <= 0)
        resource.versionCount = resource.versions.size();
    return resource;
}

ForumPost ForumContentService::parsePost(const QJsonObject &object)
{
    ForumPost post;
    post.id = object.value(QStringLiteral("id")).toInt();
    post.floor = object.value(QStringLiteral("floor")).toInt();
    post.parentPostId = object.value(QStringLiteral("parent_post_id")).toInt();
    post.content = object.value(QStringLiteral("content")).toString();
    post.likes = object.value(QStringLiteral("likes")).toInt();
    post.liked = object.value(QStringLiteral("liked")).toBool();
    post.deleted = object.value(QStringLiteral("deleted")).toBool();
    post.editCount = object.value(QStringLiteral("edit_count")).toInt();
    post.createdAt = static_cast<qint64>(object.value(QStringLiteral("created_at")).toDouble());
    post.author = parseAuthor(object.value(QStringLiteral("author")).toObject());

    const QJsonArray children = object.value(QStringLiteral("children")).toArray();
    for (const QJsonValue &value : children)
        post.children.append(parsePost(value.toObject()));
    return post;
}

ForumComment ForumContentService::parseComment(const QJsonObject &object)
{
    ForumComment comment;
    comment.id = object.value(QStringLiteral("id")).toInt();
    comment.threadId = object.value(QStringLiteral("thread_id")).toInt();
    comment.content = object.value(QStringLiteral("content")).toString();
    comment.likes = object.value(QStringLiteral("likes")).toInt();
    comment.liked = object.value(QStringLiteral("liked")).toBool();
    comment.deleted = object.value(QStringLiteral("deleted")).toBool();
    comment.createdAt = static_cast<qint64>(object.value(QStringLiteral("created_at")).toDouble());
    comment.author = parseAuthor(object.value(QStringLiteral("author")).toObject());
    return comment;
}

ForumPagination ForumContentService::parsePagination(const QJsonObject &object)
{
    ForumPagination pagination;
    pagination.page = object.value(QStringLiteral("page")).toInt();
    pagination.perPage = object.value(QStringLiteral("per_page")).toInt();
    pagination.total = object.value(QStringLiteral("total")).toInt();
    pagination.pages = object.value(QStringLiteral("pages")).toInt();
    if (pagination.page <= 0)
        pagination.page = 1;
    if (pagination.pages <= 0)
        pagination.pages = 1;
    return pagination;
}

QString ForumContentService::authorName(const QJsonObject &author)
{
    QString name = author.value(QStringLiteral("display_name")).toString();
    if (name.isEmpty())
        name = author.value(QStringLiteral("username")).toString();
    return name;
}

ForumUser ForumContentService::parseAuthor(const QJsonObject &author)
{
    ForumUser user;
    user.id = author.value(QStringLiteral("id")).toInt();
    user.username = author.value(QStringLiteral("username")).toString();
    user.displayName = author.value(QStringLiteral("display_name")).toString();
    if (user.displayName.isEmpty())
        user.displayName = user.username;
    user.avatar = author.value(QStringLiteral("avatar")).toString();
    user.cover = author.value(QStringLiteral("cover")).toString();
    user.role = author.value(QStringLiteral("role")).toString();
    user.status = author.value(QStringLiteral("status")).toString();
    // 个人简介：用户主页按 Markdown 渲染，楼层作者里通常没有这个字段
    user.bio = author.value(QStringLiteral("bio")).toString();
    user.threadCount = author.value(QStringLiteral("thread_count")).toInt();
    user.postCount = author.value(QStringLiteral("post_count")).toInt();
    // 楼层里的作者用 joined_at，个人资料接口用 created_at
    qint64 joined = static_cast<qint64>(author.value(QStringLiteral("joined_at")).toDouble());
    if (joined <= 0)
        joined = static_cast<qint64>(author.value(QStringLiteral("created_at")).toDouble());
    user.createdAt = joined;
    return user;
}

// ────────────────────────────────────────────────────────────── 论坛资源 → 在线资源

ModInfo forumResourceToModInfo(const ForumResourceInfo &resource, bool withVersions)
{
    ModInfo info;
    if (!resource.isValid())
        return info;

    const auto absolute = [](const QString &path) {
        return path.isEmpty() ? QString() : ForumAccountService::instance()->absoluteUrl(path);
    };

    info.id = QString::number(resource.id);
    info.name = resource.name.isEmpty() ? resource.threadTitle : resource.name;
    info.description = resource.summary;
    if (!resource.description.isEmpty())
    {
        // 正文是 Markdown，详情页的「详细信息」按 HTML 显示，和 Modrinth 的 body 同一处理
        QTextDocument document;
        document.setMarkdown(resource.description);
        info.detailedDescription = document.toHtml();
    }
    info.author = resource.author.displayName.isEmpty() ? resource.author.username
                                                        : resource.author.displayName;
    info.iconUrl = absolute(resource.icon);
    info.pageUrl = absolute(QStringLiteral("/thread.html?id=%1").arg(resource.threadId));
    info.source = QStringLiteral("blockbox");
    info.contentKind = resource.kind;
    info.categories = resource.categories;
    info.downloadCount = resource.downloads;
    info.projectStatus = QStringLiteral("approved");
    if (resource.createdAt > 0)
    {
        const QDateTime published = QDateTime::fromSecsSinceEpoch(resource.createdAt);
        info.datePublished = published;
        info.dateModified = published;
    }

    // 画廊 = 详情页的截图轮播；封面优先用第一张展示图
    for (const QString &url : resource.gallery)
    {
        ModScreenshot shot;
        shot.url = absolute(url);
        if (!shot.url.isEmpty())
            info.screenshots.append(shot);
    }
    info.coverUrl = info.screenshots.isEmpty() ? info.iconUrl
                                               : info.screenshots.first().url;

    for (const ForumResourceLink &link : resource.links)
        info.externalLinks.append({link.label, link.url});

    const ForumResourceVersionInfo latest = resource.latestVersion.isValid()
                                                ? resource.latestVersion
                                                : (resource.versions.isEmpty()
                                                       ? ForumResourceVersionInfo()
                                                       : resource.versions.first());
    if (latest.isValid())
    {
        info.latestVersion = latest.name.isEmpty() ? latest.version : latest.name;
        info.gameVersions = latest.gameVersions;
        info.loaders = latest.loaders;
        info.downloadUrl = absolute(latest.downloadUrl);
    }

    // 左侧版本 / 加载器筛选要覆盖全部版本（和 Modrinth 项目字段的口径一致），
    // 列表接口只带最新版，详情接口带全部版本时再并一次
    for (const ForumResourceVersionInfo &version : resource.versions)
    {
        for (const QString &gameVersion : version.gameVersions)
        {
            if (!info.gameVersions.contains(gameVersion))
                info.gameVersions.append(gameVersion);
        }
        for (const QString &loader : version.loaders)
        {
            if (!info.loaders.contains(loader))
                info.loaders.append(loader);
        }
    }

    if (withVersions)
    {
        for (const ForumResourceVersionInfo &version : resource.versions)
        {
            ModVersionFile file;
            file.version = version.name.isEmpty() ? version.version : version.name;
            if (file.version.isEmpty())
                file.version = version.fileName;
            file.gameVersions = version.gameVersions;
            file.loaders = version.loaders;
            file.downloadUrl = absolute(version.downloadUrl);
            file.fileName = version.fileName;
            file.datePublished = version.createdAt > 0
                                     ? QDateTime::fromSecsSinceEpoch(version.createdAt)
                                     : QDateTime();
            file.fileSize = version.fileSize;
            file.releaseType = version.releaseType.isEmpty()
                                   ? QStringLiteral("release")
                                   : version.releaseType;
            file.projectId = info.id;
            if (file.version.isEmpty() && file.downloadUrl.isEmpty())
                continue;
            info.versionFiles.append(file);
        }
    }
    return info;
}

