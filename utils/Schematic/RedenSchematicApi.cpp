/**
 * @file   RedenSchematicApi.cpp
 * @brief  Reden（redenmc.com）投影列表、搜索与下载实现
 * @author BlockBox Team
 * @date   2026-12-05
 */

#include "RedenSchematicApi.h"

#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPointer>
#include <QUrl>
#include <QUrlQuery>

namespace {

const QString kSiteBaseUrl = QStringLiteral("https://redenmc.com");
const QString kApiBaseUrl = QStringLiteral("https://redenmc.com/api/mc-services");

/** 站点接口的下载代理认 Referer，文件站还防直链：每个请求都带着 */
const QByteArray kReferer = QByteArrayLiteral("https://redenmc.com/");

/** 列表接口的 pageSize 硬上限 */
constexpr int kMaxPageSize = 24;

/** 最多跟几次 302（下载代理 → 文件站，正常一次） */
constexpr int kMaxHops = 4;

/** 文件不在 Reden 自己的文件站上时给的说明（网盘 / 第三方存放） */
QString browserNeededMessage(const QString &host)
{
    if (host.contains(QStringLiteral("quark")))
        return QObject::tr("这份投影作者放在了夸克网盘，得去 Reden 网站上打开原帖下载");
    if (host.contains(QStringLiteral("lanzou")) || host.contains(QStringLiteral("123pan"))
        || host.contains(QStringLiteral("baidu")))
        return QObject::tr("这份投影作者放在了网盘里，得去 Reden 网站上打开原帖下载");
    return QObject::tr("这份投影要去 Reden 网站上取，点「看原帖」打开网页再下载");
}

int attachmentIndexFromUrl(const QString &url, int fallback)
{
    const QString tail = QFileInfo(url).fileName();
    bool ok = false;
    const int value = tail.toInt(&ok);
    return ok && value > 0 ? value : fallback;
}

RedenSchematicInfo parseItem(const QJsonObject &obj)
{
    RedenSchematicInfo item;
    item.key = obj.value(QStringLiteral("key")).toString().trimmed();
    item.name = obj.value(QStringLiteral("name")).toString().trimmed();
    item.type = obj.value(QStringLiteral("type")).toString().trimmed();
    QString summary = obj.value(QStringLiteral("summary")).toString().trimmed();
    item.description = obj.value(QStringLiteral("description")).toString().trimmed();
    if (summary.isEmpty())
        summary = item.description;
    item.summary = summary;
    item.imageUrl = obj.value(QStringLiteral("thumbnailUrl")).toString().trimmed();
    if (item.imageUrl.isEmpty())
        item.imageUrl = obj.value(QStringLiteral("imageUrl")).toString().trimmed();
    item.sourceLink = obj.value(QStringLiteral("link")).toString().trimmed();
    item.downloads = static_cast<qint64>(obj.value(QStringLiteral("downloads")).toDouble());
    item.upVotes = obj.value(QStringLiteral("upVotes")).toInt();
    item.updatedAt = static_cast<qint64>(obj.value(QStringLiteral("updatedAt")).toDouble());

    const QJsonArray images = obj.value(QStringLiteral("images")).toArray();
    for (const QJsonValue &value : images)
    {
        const QString url = value.toString().trimmed();
        if (!url.isEmpty() && !item.images.contains(url))
            item.images.append(url);
    }
    if (item.images.isEmpty() && !item.imageUrl.isEmpty())
        item.images.append(item.imageUrl);

    const QJsonObject author = obj.value(QStringLiteral("author")).toObject();
    item.authorName = author.value(QStringLiteral("username")).toString().trimmed();
    item.authorAvatar = author.value(QStringLiteral("avatarUrl")).toString().trimmed();

    const QJsonArray versions = obj.value(QStringLiteral("versions")).toArray();
    for (const QJsonValue &value : versions)
    {
        const QString version = value.toString().trimmed();
        if (!version.isEmpty())
            item.versions.append(version);
    }

    const QJsonArray tags = obj.value(QStringLiteral("featureTags")).toArray();
    for (const QJsonValue &value : tags)
    {
        const QString name = value.toObject().value(QStringLiteral("name")).toString().trimmed();
        if (!name.isEmpty())
            item.tags.append(name);
    }

    const QJsonArray attachments = obj.value(QStringLiteral("attachments")).toArray();
    int position = 0;
    for (const QJsonValue &value : attachments)
    {
        ++position;
        const QJsonObject obj2 = value.toObject();
        RedenAttachmentInfo attachment;
        attachment.name = obj2.value(QStringLiteral("name")).toString().trimmed();
        attachment.url = obj2.value(QStringLiteral("url")).toString().trimmed();
        attachment.size = static_cast<qint64>(obj2.value(QStringLiteral("size")).toDouble());
        attachment.index = attachmentIndexFromUrl(attachment.url, position);
        if (attachment.isValid())
            item.attachments.append(attachment);
    }
    return item;
}

} // namespace

RedenSchematicApi *RedenSchematicApi::instance()
{
    static RedenSchematicApi s_instance;
    return &s_instance;
}

RedenSchematicApi::RedenSchematicApi(QObject *parent)
    : QObject(parent)
    , m_net(new QNetworkAccessManager(this))
{
}

QString RedenSchematicApi::siteBaseUrl()
{
    return kSiteBaseUrl;
}

QString RedenSchematicApi::apiBaseUrl()
{
    return kApiBaseUrl;
}

QString RedenSchematicApi::webUrlFor(const RedenSchematicInfo &item)
{
    if (item.key.trimmed().isEmpty())
        return kSiteBaseUrl;
    return QStringLiteral("%1/litematica/%2").arg(kSiteBaseUrl, item.key.trimmed());
}

void RedenSchematicApi::fetchItems(int page, int pageSize, const QString &keyword,
                                   const QString &order, ListCallback done, FailCallback fail)
{
    const int size = qBound(1, pageSize, kMaxPageSize);
    const int wantedPage = qMax(1, page);
    const QString trimmed = keyword.trimmed();

    QUrl url;
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("lang"), QStringLiteral("zh_cn"));
    query.addQueryItem(QStringLiteral("page"), QString::number(wantedPage));
    query.addQueryItem(QStringLiteral("pageSize"), QString::number(size));

    if (trimmed.isEmpty())
    {
        url = QUrl(apiBaseUrl() + QStringLiteral("/yisibite/"));
        query.addQueryItem(QStringLiteral("order"),
                           order.trimmed().isEmpty() ? QStringLiteral("createdAt") : order.trimmed());
    }
    else
    {
        url = QUrl(apiBaseUrl() + QStringLiteral("/litematica/search"));
        query.addQueryItem(QStringLiteral("q"), trimmed);
    }
    url.setQuery(query);

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("BlockBoxLauncher"));
    request.setRawHeader("Referer", kReferer);
    request.setTransferTimeout(25000);

    QPointer<RedenSchematicApi> guard(this);
    QNetworkReply *reply = m_net->get(request);
    connect(reply, &QNetworkReply::finished, this,
            [reply, guard, done, fail, wantedPage, size]() {
                reply->deleteLater();
                if (!guard)
                    return;

                const QByteArray body = reply->readAll();
                const QJsonObject root = QJsonDocument::fromJson(body).object();
                const int status = reply->attribute(
                    QNetworkRequest::HttpStatusCodeAttribute).toInt();

                if (root.isEmpty())
                {
                    if (fail)
                        fail(status >= 400
                                 ? QObject::tr("Reden 返回了 %1").arg(status)
                                 : QObject::tr("Reden 返回的数据看不懂，稍后再试"),
                             status);
                    return;
                }

                QList<RedenSchematicInfo> items;
                const QJsonArray rows = root.value(QStringLiteral("d")).toArray();
                for (const QJsonValue &value : rows)
                {
                    const RedenSchematicInfo item = parseItem(value.toObject());
                    if (item.isValid())
                        items.append(item);
                }

                // 列表接口给命中总数；搜索接口封顶 100，用两个字段里能拿到的那个
                int total = root.value(QStringLiteral("count")).toInt();
                const int hits = root.value(QStringLiteral("estimatedTotalHits")).toInt();
                if (hits > total)
                    total = hits;
                if (total <= 0)
                    total = items.size();

                if (done)
                    done(items, total, wantedPage, size);
            });
}

void RedenSchematicApi::fetchAttachments(
    const RedenSchematicInfo &item,
    std::function<void(const QList<RedenAttachmentInfo> &)> done, FailCallback fail)
{
    if (!item.attachments.isEmpty())
    {
        if (done)
            done(item.attachments);
        return;
    }
    if (!item.isValid())
    {
        if (fail)
            fail(QObject::tr("这条投影信息不完整，拿不到下载地址"), 0);
        return;
    }

    const QUrl url(QStringLiteral("%1/yisibite/%2/info/zh_cn").arg(apiBaseUrl(), item.key));
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("BlockBoxLauncher"));
    request.setRawHeader("Referer", kReferer);
    request.setTransferTimeout(25000);

    QPointer<RedenSchematicApi> guard(this);
    QNetworkReply *reply = m_net->get(request);
    connect(reply, &QNetworkReply::finished, this,
            [reply, guard, done, fail]() {
                reply->deleteLater();
                if (!guard)
                    return;

                const QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();
                const int status = reply->attribute(
                    QNetworkRequest::HttpStatusCodeAttribute).toInt();
                const QJsonArray rows = root.value(QStringLiteral("d")).toArray();
                if (rows.isEmpty())
                {
                    if (fail)
                        fail(QObject::tr("Reden 没给出这份投影的文件清单"), status);
                    return;
                }

                QList<RedenAttachmentInfo> attachments;
                const QJsonArray files =
                    rows.first().toObject().value(QStringLiteral("attachments")).toArray();
                int position = 0;
                for (const QJsonValue &value : files)
                {
                    ++position;
                    const QJsonObject obj = value.toObject();
                    RedenAttachmentInfo attachment;
                    attachment.name = obj.value(QStringLiteral("name")).toString().trimmed();
                    attachment.url = obj.value(QStringLiteral("url")).toString().trimmed();
                    attachment.size =
                        static_cast<qint64>(obj.value(QStringLiteral("size")).toDouble());
                    attachment.index = attachmentIndexFromUrl(attachment.url, position);
                    if (attachment.isValid())
                        attachments.append(attachment);
                }

                if (done)
                    done(attachments);
            });
}

void RedenSchematicApi::fetchDetail(const RedenSchematicInfo &item, DetailCallback done,
                                    FailCallback fail)
{
    if (!item.isValid())
    {
        if (fail)
            fail(QObject::tr("这条投影信息不完整，打不开详情"), 0);
        return;
    }

    const QUrl url(QStringLiteral("%1/yisibite/%2/info/zh_cn").arg(apiBaseUrl(), item.key));
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("BlockBoxLauncher"));
    request.setRawHeader("Referer", kReferer);
    request.setTransferTimeout(25000);

    QPointer<RedenSchematicApi> guard(this);
    QNetworkReply *reply = m_net->get(request);
    connect(reply, &QNetworkReply::finished, this,
            [reply, guard, done, fail, item]() {
                reply->deleteLater();
                if (!guard)
                    return;

                const QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();
                const int status = reply->attribute(
                    QNetworkRequest::HttpStatusCodeAttribute).toInt();
                const QJsonArray rows = root.value(QStringLiteral("d")).toArray();

                // 详情接口回一个单元素列表；偶尔会夹带别的，按 key 挑出来
                QJsonObject chosen;
                for (const QJsonValue &value : rows)
                {
                    const QJsonObject obj = value.toObject();
                    if (obj.value(QStringLiteral("key")).toString().trimmed()
                        == item.key.trimmed())
                    {
                        chosen = obj;
                        break;
                    }
                }
                if (chosen.isEmpty() && !rows.isEmpty())
                    chosen = rows.first().toObject();
                if (chosen.isEmpty())
                {
                    if (fail)
                        fail(QObject::tr("Reden 没给出这份投影的详情"), status);
                    return;
                }

                RedenSchematicInfo detail = parseItem(chosen);
                // 详情里缺的字段用列表带过来的那份补，页面不要空着
                if (detail.key.isEmpty())
                    detail.key = item.key;
                if (detail.name.isEmpty())
                    detail.name = item.name;
                if (detail.type.isEmpty())
                    detail.type = item.type;
                if (detail.authorName.isEmpty())
                    detail.authorName = item.authorName;
                if (detail.authorAvatar.isEmpty())
                    detail.authorAvatar = item.authorAvatar;
                if (detail.summary.isEmpty())
                    detail.summary = item.summary;
                if (detail.description.isEmpty())
                    detail.description = item.description;
                if (detail.imageUrl.isEmpty())
                    detail.imageUrl = item.imageUrl;
                if (detail.images.isEmpty())
                    detail.images = item.images;
                if (detail.sourceLink.isEmpty())
                    detail.sourceLink = item.sourceLink;
                if (detail.versions.isEmpty())
                    detail.versions = item.versions;
                if (detail.tags.isEmpty())
                    detail.tags = item.tags;
                if (detail.downloads <= 0)
                    detail.downloads = item.downloads;
                if (detail.upVotes <= 0)
                    detail.upVotes = item.upVotes;
                if (detail.updatedAt <= 0)
                    detail.updatedAt = item.updatedAt;
                if (detail.attachments.isEmpty())
                    detail.attachments = item.attachments;

                if (done)
                    done(detail);
            });
}

QString RedenSchematicApi::downloadAttachment(
    const RedenSchematicInfo &item, int attachmentIndex, const QString &targetPath,
    std::function<void(qint64, qint64)> progress, std::function<void()> done, FailCallback fail,
    std::function<void()> cancelled)
{
    if (!item.isValid() || attachmentIndex <= 0 || targetPath.trimmed().isEmpty())
    {
        if (fail)
            fail(QObject::tr("这条投影拿不到可下载的文件"), 0);
        return QString();
    }

    auto ctx = QSharedPointer<DownloadContext>::create();
    ctx->downloadId = QStringLiteral("reden-dl-%1").arg(++m_nextDownloadId);
    ctx->item = item;
    ctx->attachmentIndex = attachmentIndex;
    ctx->targetPath = targetPath;
    ctx->progress = progress;
    ctx->done = done;
    ctx->fail = fail;
    ctx->cancelled = cancelled;

    auto outFile = QSharedPointer<QFile>::create(ctx->targetPath);
    auto errorBody = QSharedPointer<QByteArray>::create();

    const QUrl url(QStringLiteral("%1/yisibite/%2/download/%3")
                       .arg(apiBaseUrl(), item.key)
                       .arg(attachmentIndex));
    sendRequest(ctx, url, outFile, errorBody);
    return ctx->downloadId;
}

void RedenSchematicApi::cancelDownload(const QString &downloadId)
{
    QNetworkReply *reply = m_activeReplies.take(downloadId);
    if (reply)
        reply->abort();
}

void RedenSchematicApi::sendRequest(const QSharedPointer<DownloadContext> &ctx, const QUrl &url,
                                    const QSharedPointer<QFile> &outFile,
                                    const QSharedPointer<QByteArray> &errorBody)
{
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("BlockBoxLauncher"));
    request.setRawHeader("Referer", kReferer);
    request.setTransferTimeout(300000);
    // 302 自己去跟：文件站要 Referer，网盘要去浏览器，两者处理方式不一样
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::ManualRedirectPolicy);

    QPointer<RedenSchematicApi> guard(this);
    QNetworkReply *reply = m_net->get(request);
    m_activeReplies.insert(ctx->downloadId, reply);

    connect(reply, &QNetworkReply::readyRead, this, [reply, outFile, errorBody]() {
        const QByteArray chunk = reply->readAll();
        if (chunk.isEmpty())
            return;
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (status >= 400)
        {
            errorBody->append(chunk);
            return;
        }
        if (status < 200 || status >= 300)
            return; // 302 之类的跳转正文，别写进文件
        if (!outFile->isOpen() && !outFile->open(QIODevice::WriteOnly))
            return;
        outFile->write(chunk);
    });

    connect(reply, &QNetworkReply::downloadProgress, this,
            [ctx](qint64 received, qint64 total) {
                if (ctx->progress)
                    ctx->progress(received, total);
            });

    connect(reply, &QNetworkReply::finished, this,
            [this, reply, guard, ctx, outFile, errorBody]() {
                reply->deleteLater();
                m_activeReplies.remove(ctx->downloadId);
                if (!guard)
                    return;

                const int status = reply->attribute(
                    QNetworkRequest::HttpStatusCodeAttribute).toInt();

                // 取消：清掉半截文件，安静收场
                if (reply->error() == QNetworkReply::OperationCanceledError)
                {
                    if (outFile->isOpen())
                        outFile->close();
                    QFile::remove(ctx->targetPath);
                    if (ctx->cancelled)
                        ctx->cancelled();
                    return;
                }

                // 顶点跳转：跟着 Location 走，网盘之类交回页面开浏览器
                if (status == 301 || status == 302 || status == 303 || status == 307
                    || status == 308)
                {
                    QUrl location =
                        reply->header(QNetworkRequest::LocationHeader).toUrl();
                    if (!location.isValid())
                        location = QUrl(QString::fromUtf8(reply->rawHeader("Location")));
                    if (!location.isValid())
                    {
                        if (outFile->isOpen())
                            outFile->close();
                        QFile::remove(ctx->targetPath);
                        if (ctx->fail)
                            ctx->fail(QObject::tr("Reden 没给出文件地址，稍后再试"), status);
                        return;
                    }
                    if (location.isRelative())
                        location = reply->url().resolved(location);

                    const QString host = location.host().toLower();
                    const bool siteHost = host.endsWith(QStringLiteral("redenmc.com"));
                    if (!siteHost || ctx->hops >= kMaxHops)
                    {
                        if (outFile->isOpen())
                            outFile->close();
                        QFile::remove(ctx->targetPath);
                        if (ctx->fail)
                            ctx->fail(browserNeededMessage(host), kNeedsBrowserStatus);
                        return;
                    }
                    ++ctx->hops;
                    sendRequest(ctx, location, outFile, errorBody);
                    return;
                }

                // finished 之后可能还有尾巴没读完
                const QByteArray tail = reply->readAll();
                if (!tail.isEmpty())
                {
                    if (status >= 400)
                        errorBody->append(tail);
                    else if (status >= 200 && status < 300)
                    {
                        if (!outFile->isOpen())
                            outFile->open(QIODevice::WriteOnly);
                        outFile->write(tail);
                    }
                }
                if (outFile->isOpen())
                    outFile->close();

                const qint64 written = outFile->size();
                const bool failed = reply->error() != QNetworkReply::NoError || status >= 400
                                    || written <= 0;
                if (!failed)
                {
                    if (ctx->done)
                        ctx->done();
                    return;
                }

                QFile::remove(ctx->targetPath);

                QString message;
                if (status == 200 && written <= 0)
                {
                    // 服务端 200 但一个字节都没有：作者传的就是个空文件
                    message = QObject::tr("Reden 上这份文件是空的（作者可能没传完整），去原帖看看");
                }
                else switch (status)
                {
                case 401:
                case 403:
                    message = QObject::tr("Reden 拒绝了这次下载，去网站上打开一次再回来试");
                    break;
                case 404:
                    message = QObject::tr("Reden 上没有这份文件了，可能作者已删除");
                    break;
                default:
                    message = reply->error() != QNetworkReply::NoError
                                  ? QObject::tr("下载失败：%1").arg(reply->errorString())
                                  : QObject::tr("下载失败，请稍后再试");
                    break;
                }
                if (ctx->fail)
                    ctx->fail(message, status);
            });
}
