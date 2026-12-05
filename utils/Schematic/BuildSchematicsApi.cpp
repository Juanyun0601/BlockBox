/**
 * @file   BuildSchematicsApi.cpp
 * @brief  BuildSchematics 列表页解析实现
 * @author BlockBox Team
 * @date   2026-12-05
 */

#include "BuildSchematicsApi.h"

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPointer>
#include <QRegularExpression>
#include <QUrl>
#include <QUrlQuery>

namespace {

const QString kSiteBaseUrl = QStringLiteral("https://buildschematics.com");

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
}

QString BuildSchematicsApi::webUrlFor(const BuildSchematicInfo &item)
{
    if (item.slug.trimmed().isEmpty())
        return kSiteBaseUrl + QStringLiteral("/presets");
    return QStringLiteral("%1/presets/%2").arg(kSiteBaseUrl, item.slug.trimmed());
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
