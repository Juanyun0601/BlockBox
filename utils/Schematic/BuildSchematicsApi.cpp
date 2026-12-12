/**
 * @file   BuildSchematicsApi.cpp
 * @brief  BuildSchematics 列表页 / 详情页解析 + 直接下载实现
 * @author BlockBox Team
 * @date   2026-12-05
 */

#include "BuildSchematicsApi.h"

#include <QFile>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkCookieJar>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPointer>
#include <QRegularExpression>
#include <QUrl>
#include <QUrlQuery>

namespace {

const QString kSiteBaseUrl = QStringLiteral("https://buildschematics.com");

/** 站点会看 Referer 判断是不是从自己页面点过去的 */
const QByteArray kReferer = QByteArrayLiteral("https://buildschematics.com/");

const QByteArray kUserAgent = QByteArrayLiteral("BlockBoxLauncher");

/** 下载时最多跟几次跳转（中转页 → 文件站，正常两次） */
constexpr int kMaxDownloadHops = 6;

/** 卡片外边那句「Showing 1-56 of 12641 schematics」 */
const QRegularExpression &totalRe()
{
    static const QRegularExpression re(QStringLiteral("Showing\\s+\\d+\\s*-\\s*\\d+\\s+of\\s+([\\d,]+)"),
                                       QRegularExpression::CaseInsensitiveOption);
    return re;
}

/** 分页栏的「Page 1 of 226」 */
const QRegularExpression &pagesRe()
{
    static const QRegularExpression re(QStringLiteral("Page\\s+(\\d+)\\s+of\\s+(\\d+)"),
                                       QRegularExpression::CaseInsensitiveOption);
    return re;
}

QString decodeHtmlEntities(const QString &text)
{
    QString out = text;
    out.replace(QStringLiteral("&quot;"), QStringLiteral("\""));
    out.replace(QStringLiteral("&#39;"), QStringLiteral("'"));
    out.replace(QStringLiteral("&apos;"), QStringLiteral("'"));
    out.replace(QStringLiteral("&lt;"), QStringLiteral("<"));
    out.replace(QStringLiteral("&gt;"), QStringLiteral(">"));
    out.replace(QStringLiteral("&nbsp;"), QStringLiteral(" "));
    out.replace(QStringLiteral("&mdash;"), QStringLiteral("—"));
    out.replace(QStringLiteral("&amp;"), QStringLiteral("&"));
    return out;
}

/** 去掉标签只留文字（详情页那几个字段都这么取） */
QString stripTags(const QString &html)
{
    QString out;
    out.reserve(html.size());
    bool inTag = false;
    for (const QChar ch : html)
    {
        if (ch == QLatin1Char('<'))
        {
            inTag = true;
            continue;
        }
        if (ch == QLatin1Char('>'))
        {
            inTag = false;
            continue;
        }
        if (!inTag)
            out.append(ch);
    }
    return decodeHtmlEntities(out).simplified();
}

/** 「5 KB」「60.3 KB」「1.2 MB」换算成字节 */
qint64 parseSizeText(const QString &text)
{
    static const QRegularExpression re(QStringLiteral("([\\d.]+)\\s*(B|KB|MB|GB)"),
                                       QRegularExpression::CaseInsensitiveOption);
    const QRegularExpressionMatch match = re.match(text);
    if (!match.hasMatch())
        return 0;
    const double value = match.captured(1).toDouble();
    const QString unit = match.captured(2).toUpper();
    double factor = 1.0;
    if (unit == QLatin1String("KB"))
        factor = 1024.0;
    else if (unit == QLatin1String("MB"))
        factor = 1024.0 * 1024.0;
    else if (unit == QLatin1String("GB"))
        factor = 1024.0 * 1024.0 * 1024.0;
    return static_cast<qint64>(value * factor);
}

/** 带千分位的「4,005」转数字 */
int parseCountText(const QString &text)
{
    QString digits = text;
    digits.remove(QLatin1Char(','));
    digits.remove(QLatin1Char(' '));
    bool ok = false;
    const int value = digits.toInt(&ok);
    return ok ? value : 0;
}

/** 「Houses · 26.1.2 · 48 x 48 x 32」拆成分类 / 版本 / 尺寸 */
void splitMeta(const QString &meta, BuildSchematicInfo &item)
{
    item.metaText = meta.trimmed();
    const QStringList parts = item.metaText.split(QStringLiteral("·"), Qt::SkipEmptyParts);
    if (parts.isEmpty())
        return;

    item.category = parts.first().trimmed();
    static const QRegularExpression sizeRe(QStringLiteral("^\\d+\\s*x\\s*\\d+\\s*x\\s*\\d+$"),
                                           QRegularExpression::CaseInsensitiveOption);
    for (int i = 1; i < parts.size(); ++i)
    {
        const QString part = parts.at(i).trimmed();
        if (part.isEmpty())
            continue;
        if (sizeRe.match(part).hasMatch())
            item.dimension = part;
        else if (item.version.isEmpty())
            item.version = part;
    }
}

/** <meta name="description" content="…"> 两种属性顺序都认 */
QString metaContent(const QString &html, const QString &attrName, const QString &attrValue)
{
    const QString escaped = QRegularExpression::escape(attrValue);
    const QStringList patterns{
        QStringLiteral("<meta[^>]*%1=\"%2\"[^>]*content=\"([^\"]*)\"").arg(attrName, escaped),
        QStringLiteral("<meta[^>]*content=\"([^\"]*)\"[^>]*%1=\"%2\"").arg(attrName, escaped),
    };
    for (const QString &pattern : patterns)
    {
        const QRegularExpression re(pattern, QRegularExpression::CaseInsensitiveOption);
        const QRegularExpressionMatch match = re.match(html);
        if (match.hasMatch())
            return decodeHtmlEntities(match.captured(1)).trimmed();
    }
    return QString();
}

/** 详情页「Build at a glance」那块：<dt>Category</dt><dd>…</dd> */
void parseGlance(const QString &html, BuildSchematicDetail &detail)
{
    static const QRegularExpression pairRe(
        QStringLiteral("<dt[^>]*>(.*?)</dt>\\s*<dd[^>]*>(.*?)</dd>"),
        QRegularExpression::CaseInsensitiveOption
            | QRegularExpression::DotMatchesEverythingOption);
    QRegularExpressionMatchIterator it = pairRe.globalMatch(html);
    static const QRegularExpression versionRe(QStringLiteral("(\\d+\\.\\d+(?:\\.(?:\\d+|x))?)"));
    while (it.hasNext())
    {
        const QRegularExpressionMatch match = it.next();
        const QString key = stripTags(match.captured(1));
        const QString rawValue = match.captured(2);
        const QString value = stripTags(rawValue);
        if (key.compare(QLatin1String("Category"), Qt::CaseInsensitive) == 0)
            detail.category = value;
        else if (key.compare(QLatin1String("Theme"), Qt::CaseInsensitive) == 0)
            detail.theme = value;
        else if (key.compare(QLatin1String("Dimensions"), Qt::CaseInsensitive) == 0)
            detail.dimension = value;
        else if (key.compare(QLatin1String("Blocks"), Qt::CaseInsensitive) == 0)
            detail.blockCount = parseCountText(value);
        else if (key.compare(QLatin1String("Format"), Qt::CaseInsensitive) == 0)
            detail.format = value;
        else if (key.compare(QLatin1String("File size"), Qt::CaseInsensitive) == 0)
        {
            detail.fileSizeText = value;
            detail.fileSize = parseSizeText(value);
        }
        else if (key.compare(QLatin1String("Minecraft"), Qt::CaseInsensitive) == 0)
        {
            // dd 里每个版本各是一个 <span>（收起来的那些进展开面板），
            // 不能直接去标签：相邻的 span 会连成一串，得逐个取出来对一下
            static const QRegularExpression spanRe(QStringLiteral("<span[^>]*>([^<]*)</span>"));
            static const QRegularExpression versionOnlyRe(
                QStringLiteral("^\\d+\\.(?:\\d+|x)(?:\\.(?:\\d+|x))?$"));
            QRegularExpressionMatchIterator vit = spanRe.globalMatch(rawValue);
            while (vit.hasNext())
            {
                const QString version = stripTags(vit.next().captured(1)).trimmed();
                if (version.isEmpty() || !versionOnlyRe.match(version).hasMatch())
                    continue;
                if (!detail.versions.contains(version))
                    detail.versions.append(version);
            }
        }
    }
}

/** 材料清单：Materials 底下那个 <ul> 里的每一格（方块名 + 数量） */
void parseMaterials(const QString &html, BuildSchematicDetail &detail)
{
    // 「72 types · 4,005 blocks」
    static const QRegularExpression summaryRe(
        QStringLiteral("([\\d,]+)\\s*types\\s*·\\s*([\\d,]+)\\s*blocks"));
    const QRegularExpressionMatch summaryMatch = summaryRe.match(html);
    if (summaryMatch.hasMatch())
    {
        detail.materialTypes = parseCountText(summaryMatch.captured(1));
        if (detail.blockCount <= 0)
            detail.blockCount = parseCountText(summaryMatch.captured(2));
    }

    const int headingAt = html.indexOf(QStringLiteral(">Materials</h2>"));
    if (headingAt < 0)
        return;
    const int listAt = html.indexOf(QStringLiteral("<ul"), headingAt);
    const int listEnd = html.indexOf(QStringLiteral("</ul>"), listAt);
    if (listAt < 0 || listEnd <= listAt)
        return;

    const QString block = html.mid(listAt, listEnd - listAt);
    static const QRegularExpression itemRe(
        QStringLiteral("<li[^>]*>(.*?)</li>"),
        QRegularExpression::CaseInsensitiveOption | QRegularExpression::DotMatchesEverythingOption);
    static const QRegularExpression nameRe(
        QStringLiteral("title=\"([^\"]+)\"[^>]*>([^<]*)</span>"));
    static const QRegularExpression countRe(
        QStringLiteral("<span[^>]*font-semibold[^>]*>([\\d,]+)</span>"));

    QRegularExpressionMatchIterator it = itemRe.globalMatch(block);
    while (it.hasNext())
    {
        const QString item = it.next().captured(1);
        const QRegularExpressionMatch nameMatch = nameRe.match(item);
        const QRegularExpressionMatch countMatch = countRe.match(item);
        if (!countMatch.hasMatch())
            continue;
        BuildSchematicMaterial material;
        material.name = nameMatch.hasMatch()
                            ? stripTags(nameMatch.captured(2))
                            : QString();
        if (material.name.isEmpty())
            continue;
        material.count = parseCountText(countMatch.captured(1));
        detail.materials.append(material);
    }
}

} // namespace

BuildSchematicsApi *BuildSchematicsApi::instance()
{
    static BuildSchematicsApi s_instance;
    return &s_instance;
}

BuildSchematicsApi::BuildSchematicsApi(QObject *parent)
    : QObject(parent)
    , m_net(new QNetworkAccessManager(this))
{
    // 下载要复用中转页发下来的会话 cookie，没这个罐子第二次请求就拿不到文件
    m_cookieJar = new QNetworkCookieJar(this);
    m_net->setCookieJar(m_cookieJar);
}

QString BuildSchematicsApi::webUrlForSlug(const QString &slug)
{
    const QString trimmed = slug.trimmed();
    if (trimmed.isEmpty())
        return kSiteBaseUrl + QStringLiteral("/presets");
    return QStringLiteral("%1/presets/%2").arg(kSiteBaseUrl, trimmed);
}

QString BuildSchematicsApi::webUrlFor(const BuildSchematicInfo &item)
{
    return webUrlForSlug(item.slug);
}

void BuildSchematicsApi::fetchItems(int page, const QString &keyword, ListCallback done,
                                    FailCallback fail)
{
    const int wantedPage = qMax(1, page);
    const QString trimmed = keyword.trimmed();

    QUrl url;
    if (trimmed.isEmpty())
    {
        url = QUrl(QStringLiteral("%1/presets/page/%2").arg(kSiteBaseUrl).arg(wantedPage));
    }
    else
    {
        url = QUrl(kSiteBaseUrl + QStringLiteral("/presets/search"));
        QUrlQuery query;
        query.addQueryItem(QStringLiteral("q"), trimmed);
        query.addQueryItem(QStringLiteral("page"), QString::number(wantedPage));
        url.setQuery(query);
    }

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("BlockBoxLauncher"));
    request.setTransferTimeout(25000);

    QPointer<BuildSchematicsApi> guard(this);
    QNetworkReply *reply = m_net->get(request);
    connect(reply, &QNetworkReply::finished, this,
            [reply, guard, done, fail, wantedPage]() {
                reply->deleteLater();
                if (!guard)
                    return;

                const int status = reply->attribute(
                    QNetworkRequest::HttpStatusCodeAttribute).toInt();
                const QString html = QString::fromUtf8(reply->readAll());
                if (reply->error() != QNetworkReply::NoError || html.trimmed().isEmpty())
                {
                    if (fail)
                        fail(status > 0 ? QObject::tr("BuildSchematics 返回了 %1").arg(status)
                                        : QObject::tr("连不上 BuildSchematics，检查一下网络"),
                             status);
                    return;
                }

                QList<BuildSchematicInfo> items;
                static const QRegularExpression cardRe(
                    QStringLiteral("<a\\s+href=\"/presets/([a-z0-9\\-]+)\""),
                    QRegularExpression::CaseInsensitiveOption);
                static const QRegularExpression imgRe(
                    QStringLiteral("<img[^>]*src=\"([^\"]+)\""),
                    QRegularExpression::CaseInsensitiveOption);
                static const QRegularExpression altRe(
                    QStringLiteral("<img[^>]*alt=\"([^\"]*)\""),
                    QRegularExpression::CaseInsensitiveOption);
                static const QRegularExpression textRe(
                    QStringLiteral(">([^<>]{1,300})</span>"));

                // 一次把每张卡片的 <a …>…</a> 取出来，导航 / 分页链接里没有 <img>，会被筛掉
                QRegularExpressionMatchIterator it = cardRe.globalMatch(html);
                while (it.hasNext())
                {
                    const QRegularExpressionMatch match = it.next();
                    const int start = match.capturedStart(0);
                    const int end = html.indexOf(QStringLiteral("</a>"), start);
                    if (end < 0)
                        continue;
                    const QString block = html.mid(start, end - start);
                    if (!block.contains(QStringLiteral("<img")))
                        continue;

                    BuildSchematicInfo item;
                    item.slug = match.captured(1);

                    const QRegularExpressionMatch img = imgRe.match(block);
                    if (img.hasMatch())
                        item.previewUrl = decodeHtmlEntities(img.captured(1)).trimmed();
                    const QRegularExpressionMatch alt = altRe.match(block);
                    if (alt.hasMatch())
                        item.title = decodeHtmlEntities(alt.captured(1)).trimmed();

                    QStringList texts;
                    QRegularExpressionMatchIterator textIt = textRe.globalMatch(block);
                    while (textIt.hasNext())
                    {
                        const QString text =
                            decodeHtmlEntities(textIt.next().captured(1)).trimmed();
                        if (!text.isEmpty())
                            texts.append(text);
                    }
                    if (item.title.isEmpty() && texts.size() >= 2)
                        item.title = texts.last();
                    if (!texts.isEmpty())
                        splitMeta(texts.first(), item);
                    if (item.title.isEmpty())
                        item.title = item.slug;

                    if (item.isValid())
                        items.append(item);
                }

                // 总页数：优先用分页栏，没有就按总条数算
                int totalPages = 1;
                const QRegularExpressionMatch pagesMatch = pagesRe().match(html);
                if (pagesMatch.hasMatch())
                {
                    totalPages = pagesMatch.captured(2).toInt();
                }
                else
                {
                    const QRegularExpressionMatch totalMatch = totalRe().match(html);
                    if (totalMatch.hasMatch())
                    {
                        QString digits = totalMatch.captured(1);
                        digits.remove(QLatin1Char(','));
                        totalPages = qMax(1, (digits.toInt() + kPageSize - 1) / kPageSize);
                    }
                }

                if (done)
                    done(items, qMax(1, totalPages), wantedPage, kPageSize);
            });
}

void BuildSchematicsApi::fetchDetail(const BuildSchematicInfo &item, DetailCallback done,
                                     FailCallback fail)
{
    if (!item.isValid())
    {
        if (fail)
            fail(QObject::tr("这条投影信息不完整，打不开详情"), 0);
        return;
    }

    QNetworkRequest request(QUrl(webUrlFor(item)));
    request.setHeader(QNetworkRequest::UserAgentHeader, kUserAgent);
    request.setRawHeader("Referer", kReferer);
    request.setTransferTimeout(25000);

    QPointer<BuildSchematicsApi> guard(this);
    QNetworkReply *reply = m_net->get(request);
    connect(reply, &QNetworkReply::finished, this,
            [reply, guard, done, fail, item]() {
                reply->deleteLater();
                if (!guard)
                    return;

                const int status = reply->attribute(
                    QNetworkRequest::HttpStatusCodeAttribute).toInt();
                const QString html = QString::fromUtf8(reply->readAll());
                if (reply->error() != QNetworkReply::NoError || html.trimmed().isEmpty())
                {
                    if (fail)
                        fail(status > 0 ? QObject::tr("BuildSchematics 返回了 %1").arg(status)
                                        : QObject::tr("连不上 BuildSchematics，检查一下网络"),
                             status);
                    return;
                }

                BuildSchematicDetail detail;
                detail.slug = item.slug;
                if (!item.title.trimmed().isEmpty())
                    detail.title = item.title.trimmed();

                // 标题：详情页的 <h1> 最准；抓不到就沿用列表里的标题
                static const QRegularExpression h1Re(
                    QStringLiteral("<h1[^>]*>(.*?)</h1>"),
                    QRegularExpression::CaseInsensitiveOption
                        | QRegularExpression::DotMatchesEverythingOption);
                const QRegularExpressionMatch h1Match = h1Re.match(html);
                if (h1Match.hasMatch())
                {
                    const QString title = stripTags(h1Match.captured(1));
                    if (!title.isEmpty())
                        detail.title = title;
                }

                detail.description = metaContent(html, QStringLiteral("name"),
                                                 QStringLiteral("description"));
                detail.previewUrl = metaContent(html, QStringLiteral("property"),
                                                QStringLiteral("og:image"));
                if (detail.previewUrl.isEmpty())
                    detail.previewUrl = metaContent(html, QStringLiteral("name"),
                                                    QStringLiteral("twitter:image"));

                // 作者：og:title 是「Roman Style House by xfranro | BuildSchematics」
                const QString ogTitle = metaContent(html, QStringLiteral("property"),
                                                    QStringLiteral("og:title"));
                const int byAt = ogTitle.lastIndexOf(QStringLiteral(" by "));
                if (byAt > 0)
                {
                    QString author = ogTitle.mid(byAt + 4);
                    const int pipeAt = author.indexOf(QStringLiteral(" | "));
                    if (pipeAt > 0)
                        author = author.left(pipeAt);
                    detail.authorName = author.trimmed();
                }

                parseGlance(html, detail);
                parseMaterials(html, detail);

                // 下载地址：详情页上「Download .litematic」那条
                static const QRegularExpression dlRe(
                    QStringLiteral("href=\"(https?://[^\"]*dl2\\.php\\?file=[^\"]+)\""),
                    QRegularExpression::CaseInsensitiveOption);
                const QRegularExpressionMatch dlMatch = dlRe.match(html);
                if (dlMatch.hasMatch())
                {
                    detail.downloadUrl = decodeHtmlEntities(dlMatch.captured(1)).trimmed();
                    const QUrlQuery query(QUrl(detail.downloadUrl));
                    detail.downloadFile = query.queryItemValue(QStringLiteral("file"));
                    if (detail.downloadFile.isEmpty())
                        detail.downloadFile =
                            QFileInfo(QUrl(detail.downloadUrl).path()).fileName();
                }

                // 列表接口没给的那几项，用详情页补齐，页面标题不至于空着
                if (detail.category.isEmpty())
                    detail.category = item.category;
                if (detail.dimension.isEmpty())
                    detail.dimension = item.dimension;

                if (done)
                    done(detail);
            });
}

QString BuildSchematicsApi::downloadFile(
    const BuildSchematicDetail &detail, const QString &targetPath,
    std::function<void(qint64, qint64)> progress, std::function<void()> done, FailCallback fail,
    std::function<void()> cancelled)
{
    if (detail.downloadUrl.trimmed().isEmpty())
    {
        if (fail)
            fail(QObject::tr("详情页上没找到下载地址，去官网点一次下载吧"), kNeedsBrowserStatus);
        return QString();
    }
    if (targetPath.trimmed().isEmpty())
    {
        if (fail)
            fail(QObject::tr("保存位置不对，检查一下实例目录"), 0);
        return QString();
    }

    auto ctx = QSharedPointer<DownloadContext>::create();
    ctx->downloadId = QStringLiteral("bs-dl-%1").arg(++m_nextDownloadId);
    ctx->targetPath = targetPath;
    ctx->progress = progress;
    ctx->done = done;
    ctx->fail = fail;
    ctx->cancelled = cancelled;
    ctx->file = QSharedPointer<QFile>::create(targetPath);

    requestInterstitial(ctx, QUrl(detail.downloadUrl));
    return ctx->downloadId;
}

void BuildSchematicsApi::requestInterstitial(const QSharedPointer<DownloadContext> &ctx,
                                             const QUrl &url)
{
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, kUserAgent);
    request.setRawHeader("Referer", kReferer);
    request.setTransferTimeout(30000);
    // 跟到广告中转页就停：真正给文件的地址在那一页里
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);

    QPointer<BuildSchematicsApi> guard(this);
    QNetworkReply *reply = m_net->get(request);
    m_activeReplies.insert(ctx->downloadId, reply);

    connect(reply, &QNetworkReply::finished, this, [this, reply, guard, ctx]() {
        reply->deleteLater();
        m_activeReplies.remove(ctx->downloadId);
        if (!guard)
            return;

        const int status =
            reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QString html = QString::fromUtf8(reply->readAll());
        if (reply->error() == QNetworkReply::OperationCanceledError)
        {
            if (ctx->cancelled)
                ctx->cancelled();
            return;
        }
        if (reply->error() != QNetworkReply::NoError || html.trimmed().isEmpty())
        {
            if (ctx->fail)
                ctx->fail(QObject::tr("拿不到 BuildSchematics 的下载页（%1），去官网点一次下载吧")
                              .arg(status > 0 ? QString::number(status) : reply->errorString()),
                          kNeedsBrowserStatus);
            return;
        }

        // 中转页把真正的地址放在结构化数据里（广告页改成直接给链接时也认）
        static const QRegularExpression jsonRe(
            QStringLiteral("\"downloadUrl\"\\s*:\\s*\"([^\"]+)\""));
        static const QRegularExpression hrefRe(
            QStringLiteral("\"((?:https?://)?[^\"]*dl2\\.php\\?file=[^\"]*dl=1[^\"]*)\""));
        QString target;
        const QRegularExpressionMatch jsonMatch = jsonRe.match(html);
        if (jsonMatch.hasMatch())
            target = decodeHtmlEntities(jsonMatch.captured(1)).trimmed();
        if (target.isEmpty())
        {
            const QRegularExpressionMatch hrefMatch = hrefRe.match(html);
            if (hrefMatch.hasMatch())
                target = decodeHtmlEntities(hrefMatch.captured(1)).trimmed();
        }
        if (target.isEmpty())
        {
            if (ctx->fail)
                ctx->fail(QObject::tr("BuildSchematics 的下载页改版了，去官网点一次下载吧"),
                          kNeedsBrowserStatus);
            return;
        }

        const QUrl fileUrl = reply->url().resolved(QUrl(target));
        requestFile(ctx, fileUrl, 0);
    });
}

void BuildSchematicsApi::requestFile(const QSharedPointer<DownloadContext> &ctx, const QUrl &url,
                                    int hops)
{
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, kUserAgent);
    request.setRawHeader("Referer", kReferer);
    request.setTransferTimeout(300000);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);

    QPointer<BuildSchematicsApi> guard(this);
    QNetworkReply *reply = m_net->get(request);
    m_activeReplies.insert(ctx->downloadId, reply);

    connect(reply, &QNetworkReply::readyRead, this, [reply, ctx]() {
        const QByteArray chunk = reply->readAll();
        if (chunk.isEmpty())
            return;
        const int status =
            reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (status < 200 || status >= 300)
            return; // 跳转正文别写进文件
        if (!ctx->file->isOpen() && !ctx->file->open(QIODevice::WriteOnly))
            return;
        ctx->file->write(chunk);
    });

    connect(reply, &QNetworkReply::downloadProgress, this,
            [ctx](qint64 received, qint64 total) {
                if (ctx->progress)
                    ctx->progress(received, total);
            });

    connect(reply, &QNetworkReply::finished, this, [this, reply, guard, ctx, hops]() {
        reply->deleteLater();
        m_activeReplies.remove(ctx->downloadId);
        if (!guard)
            return;

        const int status =
            reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();

        if (reply->error() == QNetworkReply::OperationCanceledError)
        {
            if (ctx->file->isOpen())
                ctx->file->close();
            QFile::remove(ctx->targetPath);
            if (ctx->cancelled)
                ctx->cancelled();
            return;
        }

        // 还有跳转没跟完（文件站偶尔多跳一次）
        if ((status == 301 || status == 302 || status == 303 || status == 307 || status == 308)
            && hops < kMaxDownloadHops)
        {
            QUrl location = reply->header(QNetworkRequest::LocationHeader).toUrl();
            if (!location.isValid())
                location = QUrl(QString::fromUtf8(reply->rawHeader("Location")));
            if (location.isValid())
            {
                if (location.isRelative())
                    location = reply->url().resolved(location);
                if (ctx->file->isOpen())
                    ctx->file->close();
                QFile::remove(ctx->targetPath);
                requestFile(ctx, location, hops + 1);
                return;
            }
        }

        // finished 之后可能还有尾巴没读完
        const QByteArray tail = reply->readAll();
        if (!tail.isEmpty() && status >= 200 && status < 300)
        {
            if (!ctx->file->isOpen())
                ctx->file->open(QIODevice::WriteOnly);
            ctx->file->write(tail);
        }
        if (ctx->file->isOpen())
            ctx->file->close();

        const qint64 written = ctx->file->size();
        bool looksLikeHtml = false;
        if (written > 0 && ctx->file->open(QIODevice::ReadOnly))
        {
            const QByteArray head = ctx->file->read(16).trimmed();
            ctx->file->close();
            looksLikeHtml = head.startsWith('<');
        }

        if (reply->error() != QNetworkReply::NoError || status >= 400 || written <= 0
            || looksLikeHtml)
        {
            QFile::remove(ctx->targetPath);
            QString message;
            if (looksLikeHtml)
                message = QObject::tr("BuildSchematics 这次给的是网页不是文件，去官网点一次下载吧");
            else if (status == 404)
                message = QObject::tr("BuildSchematics 上没有这份文件了，可能已被删除");
            else if (reply->error() != QNetworkReply::NoError)
                message = QObject::tr("下载失败：%1").arg(reply->errorString());
            else
                message = QObject::tr("下载失败，请稍后再试");
            if (ctx->fail)
                ctx->fail(message, looksLikeHtml ? kNeedsBrowserStatus : status);
            return;
        }

        if (ctx->done)
            ctx->done();
    });
}

void BuildSchematicsApi::cancelDownload(const QString &downloadId)
{
    QNetworkReply *reply = m_activeReplies.take(downloadId);
    if (reply)
        reply->abort();
}
