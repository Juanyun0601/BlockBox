/* Copyright 2013-2023 MultiMC Contributors
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

// Ported from MultiMC launcher/net/Download.cpp (Apache-2.0).
// BlockBox adaptation: startNextUrl() walks the fallback URL list before a
// failed action is reported (see Download.h); the QNetworkReply::error
// signal is connected through the Qt 6 errorOccurred name.

#include "Download.h"

#include <QFileInfo>
#include <QDateTime>
#include <QDebug>

#include "utils/plugin/PluginMixinRuntime.h"

#include "FileSystem.h"
#include "ChecksumValidator.h"
#include "MetaCacheSink.h"
#include "ByteArraySink.h"

#include "BuildConfig.h"

namespace Net {

Download::Download():NetAction()
{
    m_status = Job_NotStarted;
}

Download::Ptr Download::makeCached(QUrl url, MetaEntryPtr entry, Options options)
{
    Download * dl = new Download();
    dl->m_url = url;
    dl->m_options = options;
    auto md5Node = new ChecksumValidator(QCryptographicHash::Md5);
    auto cachedNode = new MetaCacheSink(entry, md5Node);
    dl->m_sink.reset(cachedNode);
    dl->m_target_path = entry->getFullPath();
    return dl;
}

Download::Ptr Download::makeByteArray(QUrl url, QByteArray *output, Options options)
{
    Download * dl = new Download();
    dl->m_url = url;
    dl->m_options = options;
    dl->m_sink.reset(new ByteArraySink(output));
    return dl;
}

Download::Ptr Download::makeFile(QUrl url, QString path, Options options)
{
    Download * dl = new Download();
    dl->m_url = url;
    dl->m_options = options;
    auto *sink = new FileSink(path);
    // 文件下载开启断点续传：失败 / 换源 / 重试时接着已下载的部分继续，
    // 不必把几十上百 MB 的库文件从 0 重下一遍（服务器不支持 Range 时会自动退回整下）
    sink->setResumeEnabled(true);
    dl->m_sink.reset(sink);
    return dl;
}

void Download::addValidator(Validator * v)
{
    m_sink->addValidator(v);
}

void Download::addUrlFallback(const QUrl & url)
{
    if (!url.isValid() || m_url_list.contains(url))
        return;
    if (m_current_url == 0 && m_url_list.isEmpty())
    {
        m_url_list.append(m_url);
        m_current_url = 0;
    }
    m_url_list.append(url);
}

bool Download::startNextUrl()
{
    if (m_url_list.isEmpty())
        return false;
    const int next = m_current_url + 1;
    if (next >= m_url_list.size())
        return false;
    m_current_url = next;
    m_url = m_url_list[m_current_url];
    qDebug() << "换用下一个 URL：" << m_url.toString();
    start(m_network);
    return true;
}

void Download::startImpl()
{
    if(m_status == Job_Aborted)
    {
        qWarning() << "尝试启动已取消的下载：" << m_url.toString();
        emit aborted(m_index_within_job);
        return;
    }

    // 插件 Mixin：下载地址钩子，可换源 / 加镜像，也可以取消这次下载
    if (PluginMixinRuntime::instance()->hasHandlers(QStringLiteral("download.url"))) {
        QVariantMap downloadCtx;
        downloadCtx.insert(QStringLiteral("url"), m_url.toString());
        downloadCtx.insert(QStringLiteral("targetPath"), m_target_path);
        downloadCtx = PluginMixinRuntime::instance()->call(QStringLiteral("download.url"),
                                                           downloadCtx);
        if (PluginMixinRuntime::isCancelled(downloadCtx)) {
            m_status = Job_Failed;
            emit failed(m_index_within_job);
            return;
        }
        const QString newUrl = downloadCtx.value(QStringLiteral("url")).toString().trimmed();
        if (!newUrl.isEmpty() && newUrl != m_url.toString()) {
            const QUrl candidate(newUrl);
            if (candidate.isValid()
                && (candidate.scheme() == QLatin1String("http")
                    || candidate.scheme() == QLatin1String("https"))) {
                m_url = candidate;
            } else {
                qWarning() << "插件 Mixin 给的下载地址无效，继续用原地址：" << newUrl;
            }
        }
    }

    QNetworkRequest request(m_url);
    m_status = m_sink->init(request);
    switch(m_status)
    {
        case Job_Finished:
            emit succeeded(m_index_within_job);
            qDebug() << "缓存命中：" << m_url.toString();
            return;
        case Job_InProgress:
            qDebug() << "正在下载 " << m_url.toString();
            break;
        case Job_Failed_Proceed: // this is meaningless in this context. We do need a sink.
        case Job_NotStarted:
        case Job_Failed:
            emit failed(m_index_within_job);
            return;
        case Job_Aborted:
            return;
    }

    request.setHeader(QNetworkRequest::UserAgentHeader, BuildConfig::USER_AGENT);
    // BlockBox adaptation: transfer timeout so a stalled connection cannot
    // hang a download forever (MultiMC relies on OS TCP timeouts)
    request.setTransferTimeout(300000);

    QNetworkReply *rep = m_network->get(request);

    m_reply.reset(rep);
    connect(rep, SIGNAL(downloadProgress(qint64, qint64)), SLOT(downloadProgress(qint64, qint64)));
    connect(rep, SIGNAL(finished()), SLOT(downloadFinished()));
    connect(rep, SIGNAL(errorOccurred(QNetworkReply::NetworkError)), SLOT(downloadError(QNetworkReply::NetworkError)));
    connect(rep, &QNetworkReply::sslErrors, this, &Download::sslErrors);
    connect(rep, &QNetworkReply::readyRead, this, &Download::downloadReadyRead);
}

void Download::downloadProgress(qint64 bytesReceived, qint64 bytesTotal)
{
    m_total_progress = bytesTotal;
    m_progress = bytesReceived;
    emit netActionProgress(m_index_within_job, bytesReceived, bytesTotal);
}

void Download::downloadError(QNetworkReply::NetworkError error)
{
    if(error == QNetworkReply::OperationCanceledError)
    {
        qCritical() << "下载已取消：" << m_url.toString();
        m_status = Job_Aborted;
    }
    else
    {
        if(m_options & Option::AcceptLocalFiles)
        {
            if(m_sink->hasLocalData())
            {
                m_status = Job_Failed_Proceed;
                return;
            }
        }
        // error happened during download.
        qCritical() << "下载失败：" << m_url.toString() << "，原因：" << error;
        m_status = Job_Failed;
    }
}

void Download::sslErrors(const QList<QSslError> & errors)
{
    int i = 1;
    for (auto error : errors)
    {
        qCritical() << "下载" << m_url.toString() << "SSL 错误 #" << i << "：" << error.errorString();
        auto cert = error.certificate();
        qCritical() << "相关证书：\n" << cert.toText();
        i++;
    }
}

bool Download::handleRedirect()
{
    QUrl redirect = m_reply->header(QNetworkRequest::LocationHeader).toUrl();
    if(!redirect.isValid())
    {
        if(!m_reply->hasRawHeader("Location"))
        {
            // no redirect -> it's fine to continue
            return false;
        }
        // there is a Location header, but it's not correct. we need to apply some workarounds...
        QByteArray redirectBA = m_reply->rawHeader("Location");
        if(redirectBA.size() == 0)
        {
            // empty, yet present redirect header? WTF?
            return false;
        }
        QString redirectStr = QString::fromUtf8(redirectBA);

        if(redirectStr.startsWith("//"))
        {
            /*
             * IF the URL begins with //, we need to insert the URL scheme.
             * See: https://bugreports.qt.io/browse/QTBUG-41061
             * See: http://tools.ietf.org/html/rfc3986#section-4.2
             */
            redirectStr = m_reply->url().scheme() + ":" + redirectStr;
        }
        else if(redirectStr.startsWith("/"))
        {
            /*
             * IF the URL begins with /, we need to process it as a relative URL
             */
            auto url = m_reply->url();
            url.setPath(redirectStr, QUrl::TolerantMode);
            redirectStr = url.toString();
        }

        /*
         * Next, make sure the URL is parsed in tolerant mode. Qt doesn't parse the location header in tolerant mode, which causes issues.
         * FIXME: report Qt bug for this
         */
        redirect = QUrl(redirectStr, QUrl::TolerantMode);
        if(!redirect.isValid())
        {
            qWarning() << "解析重定向 URL 失败：" << redirectStr;
            downloadError(QNetworkReply::ProtocolFailure);
            return false;
        }
        qDebug() << "已修正的 Location 头：" << redirect;
    }
    else
    {
        qDebug() << "Location 头：" << redirect;
    }

    m_url = QUrl(redirect.toString());
    qDebug() << "跟随重定向到 " << m_url.toString();
    // 上一跳的响应体不能算进目标文件（尤其是开了断点续传时）
    m_sink->discardPartialData();
    start(m_network);
    return true;
}


void Download::downloadFinished()
{
    // handle HTTP redirection first
    if(handleRedirect())
    {
        qDebug() << "下载已重定向：" << m_url.toString();
        return;
    }

    // if the download failed before this point ...
    if (m_status == Job_Failed_Proceed)
    {
        qDebug() << "下载失败，但可继续使用已有数据：" << m_url.toString();
        m_sink->abort();
        m_reply.reset();
        emit succeeded(m_index_within_job);
        return;
    }
    else if (m_status == Job_Failed)
    {
        // BlockBox adaptation: try the next mirror before giving up
        m_reply.reset();
        if (startNextUrl())
        {
            return;
        }
        qDebug() << "下载失败：" << m_url.toString();
        m_sink->abort();
        emit failed(m_index_within_job);
        return;
    }
    else if(m_status == Job_Aborted)
    {
        qDebug() << "下载已取消：" << m_url.toString();
        m_sink->abort();
        m_reply.reset();
        emit aborted(m_index_within_job);
        return;
    }

    // make sure we got all the remaining data, if any
    auto data = m_reply->readAll();
    if(data.size())
    {
        qDebug() << "写入下载数据：额外" << data.size() << "字节到" << m_target_path;
        m_status = m_sink->write(data);
    }

    // otherwise, finalize the whole graph
    m_status = m_sink->finalize(*m_reply.get());
    if (m_status != Job_Finished)
    {
        m_reply.reset();
        // BlockBox adaptation: a bad checksum may just be a bad mirror —
        // try the next URL before reporting failure
        if (startNextUrl())
        {
            return;
        }
        qDebug() << "下载失败：" << m_url.toString();
        m_sink->abort();
        emit failed(m_index_within_job);
        return;
    }
    m_reply.reset();
    qDebug() << "下载完成：" << m_url.toString();
    emit succeeded(m_index_within_job);
}

void Download::downloadReadyRead()
{
    if(m_status == Job_InProgress)
    {
        auto data = m_reply->readAll();
        m_status = m_sink->write(data);
        if(m_status == Job_Failed)
        {
            qCritical() << "无法写入下载数据：" << m_target_path;
        }
        // qDebug() << "下载" << m_url.toString() << "收到" << data.size() << "字节";
    }
    else
    {
        qCritical() << "无法写入：" << m_target_path << "，非法状态" << m_status;
    }
}

}

bool Net::Download::abort()
{
    if(m_reply)
    {
        m_reply->abort();
    }
    else
    {
        m_status = Job_Aborted;
    }
    return true;
}

bool Net::Download::canAbort()
{
    return true;
}
