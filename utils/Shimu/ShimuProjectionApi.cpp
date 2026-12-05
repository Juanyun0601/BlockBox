/**
 * @file   ShimuProjectionApi.cpp
 * @brief  拾木空间投影列表与下载实现
 * @author BlockBox Team
 * @date   2026-11-27
 */

#include "ShimuProjectionApi.h"

#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPointer>
#include <QRegularExpression>
#include <QSharedPointer>
#include <QUrl>
#include <QUrlQuery>

#include "ShimuAuth.h"

namespace {

const QString kSiteBaseUrl = QStringLiteral("https://www.mcimg.com");
const QString kApiBaseUrl = QStringLiteral("https://www.mcimg.com/shimu/api");

/** 正文里的 HTML 实体（文件名偶尔带引号或 &） */
QString decodeHtmlEntities(const QString &text)
{
    QString out = text;
    out.replace(QStringLiteral("&quot;"), QStringLiteral("\""));
    out.replace(QStringLiteral("&#39;"), QStringLiteral("'"));
    out.replace(QStringLiteral("&apos;"), QStringLiteral("'"));
    out.replace(QStringLiteral("&lt;"), QStringLiteral("<"));
    out.replace(QStringLiteral("&gt;"), QStringLiteral(">"));
    out.replace(QStringLiteral("&nbsp;"), QStringLiteral(" "));
    out.replace(QStringLiteral("&amp;"), QStringLiteral("&"));
    return out;
}

/** 从属性里取一个值（没写就是空） */
QString attributeValue(const QString &tag, const QString &attribute)
{
    const QRegularExpression re(QStringLiteral("%1\\s*=\\s*\"([^\"]*)\"").arg(attribute));
    const QRegularExpressionMatch match = re.match(tag);
    return match.hasMatch() ? decodeHtmlEntities(match.captured(1)) : QString();
}

/** 正文里的投影文件块：<div class="re-file" data-name … data-url …> */
QList<ShimuFileInfo> extractFiles(const QString &html)
{
    QList<ShimuFileInfo> files;
    if (html.isEmpty())
        return files;

    static const QRegularExpression blockRe(QStringLiteral("<div[^>]*re-file[^>]*>"),
                                            QRegularExpression::CaseInsensitiveOption);
    QRegularExpressionMatchIterator it = blockRe.globalMatch(html);
    while (it.hasNext())
    {
        const QString tag = it.next().captured(0);
        ShimuFileInfo file;
        file.name = attributeValue(tag, QStringLiteral("data-name")).trimmed();
        file.url = attributeValue(tag, QStringLiteral("data-url")).trimmed();
        file.size = attributeValue(tag, QStringLiteral("data-size")).toLongLong();
        file.tag = QStringLiteral("投影");
        if (file.isValid())
            files.append(file);
    }
    return files;
}

/** 站内相对路径拼成完整地址；本来就是完整地址的原样返回 */
QString absoluteSiteUrl(const QString &src)
{
    const QString trimmed = src.trimmed();
    if (trimmed.isEmpty())
        return trimmed;
    if (trimmed.startsWith(QStringLiteral("http")))
        return trimmed;
    if (trimmed.startsWith(QStringLiteral("/")))
        return kSiteBaseUrl + trimmed;
    return kSiteBaseUrl + QStringLiteral("/") + trimmed;
}

/** 正文里的预览图：<img class="re-img" src="…">（正视图 / 侧视图 / 俯视图…） */
QStringList extractImageUrls(const QString &html)
{
    QStringList urls;
    if (html.isEmpty())
        return urls;

    static const QRegularExpression imgRe(QStringLiteral("<img[^>]*>"),
                                          QRegularExpression::CaseInsensitiveOption);
    QRegularExpressionMatchIterator it = imgRe.globalMatch(html);
    while (it.hasNext())
    {
        const QString tag = it.next().captured(0);
        if (!tag.contains(QStringLiteral("re-img"), Qt::CaseInsensitive))
            continue;
        const QString url = absoluteSiteUrl(attributeValue(tag, QStringLiteral("src")));
        if (!url.isEmpty())
            urls.append(url);
    }
    return urls;
}

/** 正文压成纯文本当摘要（列表里的 content 是 HTML） */
QString plainTextOf(const QString &html)
{
    QString text = html;
    static const QRegularExpression tagRe(QStringLiteral("<[^>]+>"));
    text.remove(tagRe);
    text = decodeHtmlEntities(text);
    text.replace(QRegularExpression(QStringLiteral("[\\r\\n\\t]+")), QStringLiteral(" "));
    return text.simplified();
}

bool truthyFlag(const QJsonValue &value)
{
    if (value.isBool())
        return value.toBool();
    if (value.isDouble())
        return value.toInt() != 0;
    const QString text = value.toString().trimmed().toLower();
    return text == QLatin1String("1") || text == QLatin1String("true");
}

ShimuPostInfo parsePost(const QJsonObject &obj)
{
    ShimuPostInfo post;
    post.postId = obj.value(QStringLiteral("postId")).toInt();
    post.title = obj.value(QStringLiteral("title")).toString().trimmed();
    post.categoryName = obj.value(QStringLiteral("categoryName")).toString().trimmed();
    post.authorName = obj.value(QStringLiteral("authorName")).toString().trimmed();
    post.authorAvatar = absoluteSiteUrl(obj.value(QStringLiteral("authorAvatar")).toString());
    post.userId = obj.value(QStringLiteral("userId")).toInt();
    post.createTime = obj.value(QStringLiteral("createTime")).toString().trimmed();
    post.isPaid = truthyFlag(obj.value(QStringLiteral("isPaid")));
    post.payAmount = obj.value(QStringLiteral("payAmount")).toVariant().toDouble();
    // 免费内容没有购买概念；付费内容才看 purchased 字段
    post.purchased = !post.isPaid || truthyFlag(obj.value(QStringLiteral("purchased")));
    post.viewCount = obj.value(QStringLiteral("viewCount")).toInt();
    post.likeCount = obj.value(QStringLiteral("likeCount")).toInt();
    post.commentCount = obj.value(QStringLiteral("commentCount")).toInt();
    post.collectCount = obj.value(QStringLiteral("collectCount")).toInt();
    post.purchaseCount = obj.value(QStringLiteral("purchaseCount")).toInt();
    post.isFeatured = truthyFlag(obj.value(QStringLiteral("isFeatured")));
    post.isTop = truthyFlag(obj.value(QStringLiteral("isTop")));
    post.cover = absoluteSiteUrl(obj.value(QStringLiteral("cover")).toString());

    const QString content = obj.value(QStringLiteral("content")).toString();
    post.files = extractFiles(content);
    post.imageUrls = extractImageUrls(content);

    post.summary = obj.value(QStringLiteral("summary")).toString().trimmed();
    if (post.summary.isEmpty())
        post.summary = plainTextOf(content);
    if (post.title.isEmpty() && post.hasFile())
        post.title = post.files.first().name;
    return post;
}

/** 服务端业务错误统一放在 msg 里 */
QString apiMessage(const QJsonObject &root, const QString &fallback)
{
    const QString message = root.value(QStringLiteral("msg")).toString().trimmed();
    return message.isEmpty() ? fallback : message;
}

/**
 * 带上账号令牌（没绑定就不带）
 *
 * 列表里的「已购买」标记要靠令牌才认得出来：不带令牌时付费帖一律显示未购买。
 */
void applyAccountAuth(QNetworkRequest &request)
{
    if (ShimuAuth::instance()->isLoggedIn())
        request.setRawHeader("Authorization",
                             "Bearer " + ShimuAuth::instance()->accessToken().toUtf8());
}

} // namespace

ShimuProjectionApi *ShimuProjectionApi::instance()
{
    static ShimuProjectionApi s_instance;
    return &s_instance;
}

ShimuProjectionApi::ShimuProjectionApi(QObject *parent)
    : QObject(parent)
    , m_net(new QNetworkAccessManager(this))
{
}

QString ShimuProjectionApi::apiBaseUrl()
{
    return kApiBaseUrl;
}

QString ShimuProjectionApi::siteBaseUrl()
{
    return kSiteBaseUrl;
}

QString ShimuProjectionApi::webUrlFor(const ShimuPostInfo &post)
{
    return QStringLiteral("%1/post/%2").arg(siteBaseUrl()).arg(post.postId);
}

void ShimuProjectionApi::fetchCategories(
    std::function<void(const QList<ShimuCategoryInfo> &)> done, FailCallback fail)
{
    QNetworkRequest request(QUrl(apiBaseUrl() + QStringLiteral("/forum/category/list")));
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("BlockBoxLauncher"));
    applyAccountAuth(request);
    request.setTransferTimeout(20000);

    QNetworkReply *reply = m_net->get(request);
    QPointer<ShimuProjectionApi> guard(this);
    connect(reply, &QNetworkReply::finished, this, [reply, guard, done, fail]() {
        reply->deleteLater();
        if (!guard)
            return;

        const QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();
        if (reply->error() != QNetworkReply::NoError && root.isEmpty())
        {
            if (fail)
                fail(reply->errorString(), 0);
            return;
        }

        QList<ShimuCategoryInfo> categories;
        const QJsonArray rows = root.value(QStringLiteral("data")).toArray();
        for (const QJsonValue &value : rows)
        {
            const QJsonObject obj = value.toObject();
            ShimuCategoryInfo category;
            category.categoryId = obj.value(QStringLiteral("categoryId")).toInt();
            category.name = obj.value(QStringLiteral("name")).toString().trimmed();
            category.postCount = obj.value(QStringLiteral("postCount")).toInt();
            if (category.isValid())
                categories.append(category);
        }
        if (done)
            done(categories);
    });
}

void ShimuProjectionApi::fetchPosts(int page, int pageSize, int categoryId,
                                    const QString &keyword, const QString &sort,
                                    PostListCallback done, FailCallback fail)
{
    QUrl url(apiBaseUrl() + QStringLiteral("/forum/post/list"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("pageNum"), QString::number(qMax(1, page)));
    query.addQueryItem(QStringLiteral("pageSize"), QString::number(qBound(1, pageSize, 100)));
    query.addQueryItem(QStringLiteral("hasProjection"), QStringLiteral("1"));
    if (categoryId > 0)
        query.addQueryItem(QStringLiteral("categoryId"), QString::number(categoryId));
    if (!sort.trimmed().isEmpty())
        query.addQueryItem(QStringLiteral("sort"), sort.trimmed());
    if (!keyword.trimmed().isEmpty())
        query.addQueryItem(QStringLiteral("keyword"), keyword.trimmed());
    url.setQuery(query);

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("BlockBoxLauncher"));
    applyAccountAuth(request);
    request.setTransferTimeout(25000);

    QPointer<ShimuProjectionApi> guard(this);
    QNetworkReply *reply = m_net->get(request);
    connect(reply, &QNetworkReply::finished, this, [reply, guard, done, fail, page, pageSize]() {
        reply->deleteLater();
        if (!guard)
            return;

        const QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();
        if (reply->error() != QNetworkReply::NoError && root.isEmpty())
        {
            if (fail)
                fail(reply->errorString(), 0);
            return;
        }
        if (root.value(QStringLiteral("code")).toInt(200) != 200)
        {
            if (fail)
                fail(apiMessage(root, QObject::tr("拾木空间返回了错误")),
                     root.value(QStringLiteral("code")).toInt());
            return;
        }

        QList<ShimuPostInfo> posts;
        const QJsonArray rows = root.value(QStringLiteral("rows")).toArray();
        for (const QJsonValue &value : rows)
        {
            const ShimuPostInfo post = parsePost(value.toObject());
            // 只留真挂了投影文件的帖子：求投影、纯讨论不进列表
            if (post.isValid() && post.hasFile())
                posts.append(post);
        }

        if (done)
            done(posts, root.value(QStringLiteral("total")).toInt(), page, pageSize);
    });
}

void ShimuProjectionApi::fetchPost(int postId, std::function<void(const ShimuPostInfo &)> done,
                                   FailCallback fail)
{
    QNetworkRequest request(QUrl(apiBaseUrl() + QStringLiteral("/forum/post/%1").arg(postId)));
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("BlockBoxLauncher"));
    applyAccountAuth(request);
    request.setTransferTimeout(25000);

    QPointer<ShimuProjectionApi> guard(this);
    QNetworkReply *reply = m_net->get(request);
    connect(reply, &QNetworkReply::finished, this, [reply, guard, done, fail]() {
        reply->deleteLater();
        if (!guard)
            return;

        const QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();
        if (root.isEmpty())
        {
            if (fail)
                fail(QObject::tr("帖子详情解析失败"), 0);
            return;
        }
        if (root.value(QStringLiteral("code")).toInt(200) != 200)
        {
            if (fail)
                fail(apiMessage(root, QObject::tr("拿不到帖子详情")), 0);
            return;
        }

        if (done)
            done(parsePost(root.value(QStringLiteral("data")).toObject()));
    });
}

QString ShimuProjectionApi::downloadFile(const ShimuPostInfo &post, const ShimuFileInfo &file,
                                         const QString &targetPath,
                                         std::function<void(qint64, qint64)> progress,
                                         std::function<void()> done, FailCallback fail,
                                         std::function<void()> cancelled)
{
    auto ctx = QSharedPointer<DownloadContext>::create();
    ctx->downloadId = QStringLiteral("shimu-dl-%1").arg(++m_nextDownloadId);
    ctx->post = post;
    ctx->file = file;
    ctx->targetPath = targetPath;
    ctx->needsAuth = file.url.trimmed().isEmpty();
    ctx->progress = progress;
    ctx->done = done;
    ctx->fail = fail;
    ctx->cancelled = cancelled;

    if (ctx->needsAuth && !ShimuAuth::instance()->isLoggedIn())
    {
        if (fail)
            fail(QObject::tr("这份投影要登录后才能下载，先绑定拾木空间账号。"), 401);
        return QString();
    }

    // 锁定内容要先带上没过期的令牌：快过期就续一下再发请求
    if (ctx->needsAuth)
    {
        ShimuAuth::instance()->ensureFreshToken([this, ctx](bool ok) {
            if (!ok)
            {
                if (ctx->fail)
                    ctx->fail(QObject::tr("拾木空间登录已过期，请重新绑定账号。"), 401);
                return;
            }
            startDownload(ctx);
        });
    }
    else
    {
        startDownload(ctx);
    }
    return ctx->downloadId;
}

void ShimuProjectionApi::cancelDownload(const QString &downloadId)
{
    QNetworkReply *reply = m_activeReplies.take(downloadId);
    if (reply)
        reply->abort();
}

void ShimuProjectionApi::startDownload(const QSharedPointer<DownloadContext> &ctx)
{
    QUrl url;
    if (ctx->needsAuth)
    {
        // 付费 / 锁定内容：走资源接口，必须带账号令牌
        url = QUrl(apiBaseUrl() + QStringLiteral("/forum/post/%1/resource").arg(ctx->post.postId));
        QUrlQuery query;
        query.addQueryItem(QStringLiteral("name"), ctx->file.name);
        url.setQuery(query);
    }
    else
    {
        // 免费内容正文里带直链，直接取文件本身
        url = QUrl(ctx->file.url.startsWith(QStringLiteral("http"))
                       ? ctx->file.url
                       : siteBaseUrl() + ctx->file.url);
    }

    auto outFile = QSharedPointer<QFile>::create(ctx->targetPath);
    if (!outFile->open(QIODevice::WriteOnly))
    {
        if (ctx->fail)
            ctx->fail(QObject::tr("投影文件写不进目标目录，检查一下磁盘空间"), 0);
        return;
    }
    // 资源接口出错时返回的是 JSON：先攒着，别写进投影文件里
    auto errorBody = QSharedPointer<QByteArray>::create();

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("BlockBoxLauncher"));
    request.setTransferTimeout(300000);
    if (ctx->needsAuth)
        request.setRawHeader("Authorization",
                             "Bearer " + ShimuAuth::instance()->accessToken().toUtf8());

    QPointer<ShimuProjectionApi> guard(this);
    QNetworkReply *reply = m_net->get(request);
    m_activeReplies.insert(ctx->downloadId, reply);

    connect(reply, &QNetworkReply::readyRead, this, [reply, outFile, errorBody]() {
        const QByteArray chunk = reply->readAll();
        if (chunk.isEmpty())
            return;
        // 401/403 之类会带着 JSON 正文回来，混进投影文件就毁了
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (status >= 400)
        {
            errorBody->append(chunk);
            return;
        }
        outFile->write(chunk);
    });
    connect(reply, &QNetworkReply::downloadProgress, this,
            [ctx](qint64 received, qint64 total) {
                if (ctx->progress)
                    ctx->progress(received, total);
            });
    connect(reply, &QNetworkReply::finished, this,
            [this, reply, guard, ctx, outFile, errorBody]() mutable {
                reply->deleteLater();
                m_activeReplies.remove(ctx->downloadId);
                if (!guard)
                    return;

                if (outFile->isOpen())
                {
                    // finished 之后可能还有尾巴没读
                    const QByteArray tail = reply->readAll();
                    if (!tail.isEmpty())
                    {
                        const int status =
                            reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
                        if (status >= 400)
                            errorBody->append(tail);
                        else
                            outFile->write(tail);
                    }
                    outFile->close();
                }

                const int status = reply->attribute(
                    QNetworkRequest::HttpStatusCodeAttribute).toInt();

                // 用户点了取消：清掉半截文件，安静收场（任务状态由页面负责）
                if (reply->error() == QNetworkReply::OperationCanceledError)
                {
                    outFile.clear();
                    QFile::remove(ctx->targetPath);
                    if (ctx->cancelled)
                        ctx->cancelled();
                    return;
                }

                const bool failed = reply->error() != QNetworkReply::NoError || status >= 400
                                    || outFile->size() == 0;
                if (!failed)
                {
                    if (ctx->done)
                        ctx->done();
                    return;
                }

                // 令牌在下载途中被服务端判失效：续期一次再重发，还不行才认输
                if (status == 401 && ctx->needsAuth && !ctx->retried)
                {
                    ShimuAuth::instance()->refreshAccessToken([this, ctx](bool ok) {
                        if (ok)
                        {
                            ctx->retried = true;
                            startDownload(ctx);
                        }
                        else if (ctx->fail)
                        {
                            ctx->fail(QObject::tr("拾木空间登录已过期，请重新绑定账号。"), 401);
                        }
                    });
                    return;
                }

                outFile.clear();
                QFile::remove(ctx->targetPath);

                // 服务端在 msg 里给的原因比 HTTP 码更好懂
                const QJsonObject errorRoot = QJsonDocument::fromJson(*errorBody).object();
                const QString serverMessage =
                    errorRoot.value(QStringLiteral("msg")).toString().trimmed();

                QString message;
                if (status == 401)
                    message = QObject::tr("这份投影要绑定拾木空间账号后才能下载。");
                else if (status == 403)
                    message = QObject::tr("这份是付费投影，需要先在拾木空间购买。");
                else if (!serverMessage.isEmpty())
                    message = serverMessage;
                else if (reply->error() != QNetworkReply::NoError)
                    message = QObject::tr("下载失败：%1").arg(reply->errorString());
                else
                    message = QObject::tr("下载失败，请稍后再试");

                if (ctx->fail)
                    ctx->fail(message, status);
            });
}
