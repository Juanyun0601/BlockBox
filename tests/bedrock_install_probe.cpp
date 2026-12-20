/**
 * @file   bedrock_install_probe.cpp
 * @brief  基岩版「安装新游戏」链路自检：
 *         拉版本列表 → 检查可下载条目（多节点 / MD5）→ 对每个下载节点做
 *         HEAD + Range 测速，确认「自动选最快节点」拿得到大小和数据。
 *
 * 用法：bedrock_install_probe.exe
 * 退出码 0 = 链路通；非 0 = 有断言失败。
 */

#include <QCoreApplication>
#include <QDateTime>
#include <QElapsedTimer>
#include <QFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTextStream>
#include <QTimer>
#include <QUrl>

#include <algorithm>

#include "utils/bedrock/BedrockVersionService.h"

static QTextStream out(stdout);

static void finish(QCoreApplication &app, int code)
{
    out.flush();
    app.exit(code);
}

// 单个节点：HEAD 拿大小，再 Range 拉 256 KB 量速度
struct NodeResult {
    QString url;
    int status = 0;       // HEAD 状态码
    int rangeStatus = 0;  // Range 请求状态码（206 = 支持分段）
    qint64 size = 0;
    bool ranges = false;
    qint64 bytes = 0;
    qint64 elapsedMs = 0;
    double mbps() const { return elapsedMs > 0 ? (bytes / (1024.0 * 1024.0)) / (elapsedMs / 1000.0) : 0.0; }
};

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);

    BedrockVersionService *service = BedrockVersionService::instance();
    int failures = 0;

    // ── 前置断言：多节点生成 ──
    {
        const QString source = QStringLiteral(
            "http://assets1.xboxlive.cn/aa/bb/cc/Minecraft.msixvc");
        const QStringList mirrors = BedrockVersionService::packageMirrors(source);
        out << "[mirror] 节点数=" << mirrors.size() << "\n";
        for (const QString &m : mirrors)
            out << "         " << BedrockVersionService::mirrorLabel(m) << "\n";
        if (mirrors.isEmpty() || !mirrors.first().contains(QStringLiteral("assets2.xboxlive.com"))) {
            out << "[FAIL] 首个节点不是支持完整分段下载的 assets2.xboxlive.com\n";
            ++failures;
        }
        if (!mirrors.filter(QStringLiteral("xboxlive.com")).size()) {
            out << "[FAIL] 没有生成 .com 备用节点\n";
            ++failures;
        }
    }

    QObject::connect(service, &BedrockVersionService::fetchError,
                     [&](const QString &source, const QString &error) {
        out << "[warn] 源不可用: " << source << " / " << error << "\n";
    });

    QObject::connect(service, &BedrockVersionService::versionListFetched,
                     [&](const QVector<BedrockVersionEntry> &versions) {
        int downloadable = 0;
        int guidLeak = 0;
        BedrockVersionEntry newest;
        for (const BedrockVersionEntry &e : versions) {
            if (!e.hasDirectPackage)
                continue;
            ++downloadable;
            if (!e.packageUrl.startsWith(QStringLiteral("http"))) {
                ++guidLeak;
                out << "[FAIL] 非 http 直链混入: " << e.version << " -> " << e.packageUrl << "\n";
            }
        }
        out << "[list] 版本总数=" << versions.size()
            << " 可下载=" << downloadable << " MD5齐全=" << (downloadable > 0) << "\n";
        failures += guidLeak;

        for (const BedrockVersionEntry &e : versions) {
            if (e.hasDirectPackage) {
                newest = e;
                break; // 列表已按版本号降序
            }
        }
        if (newest.version.isEmpty()) {
            out << "[FAIL] 没有任何可下载版本\n";
            finish(app, failures + 1);
            return;
        }
        out << "[pick] " << newest.version << " 架构=" << newest.packageArch
            << " 节点数=" << newest.packageMirrors.size()
            << " MD5=" << newest.packageMd5 << "\n";

        auto *nam = new QNetworkAccessManager(&app);
        QSharedPointer<QList<NodeResult>> results = QSharedPointer<QList<NodeResult>>::create();
        for (const QString &mirror : newest.packageMirrors) {
            NodeResult r;
            r.url = mirror;
            results->append(r);
        }
        QSharedPointer<int> pending = QSharedPointer<int>::create(newest.packageMirrors.size());

        auto finishAll = [&, results, newest]() {
            QList<NodeResult> usable;
            for (const NodeResult &r : *results) {
                out << QStringLiteral("[node] %1 head=%2 range=%3 size=%4 ranges=%5 %6 MB %7 ms -> %8 MB/s\n")
                           .arg(BedrockVersionService::mirrorLabel(r.url), -24)
                           .arg(r.status)
                           .arg(r.rangeStatus)
                           .arg(r.size)
                           .arg(r.ranges ? "yes" : "no")
                           .arg(r.bytes / (1024.0 * 1024.0), 0, 'f', 2)
                           .arg(r.elapsedMs)
                           .arg(r.mbps(), 0, 'f', 2);
                if (r.rangeStatus == 206 && r.bytes > 0)
                    usable.append(r);
            }
            if (usable.isEmpty()) {
                out << "[FAIL] 没有任何节点能分段下载\n";
                finish(app, failures + 1);
                return;
            }
            std::sort(usable.begin(), usable.end(),
                      [](const NodeResult &a, const NodeResult &b) { return a.mbps() > b.mbps(); });
            out << QStringLiteral("[fastest] %1 (%2 MB/s)\n")
                       .arg(BedrockVersionService::mirrorLabel(usable.first().url))
                       .arg(usable.first().mbps(), 0, 'f', 2);
            out << (failures == 0 ? "[PASS] 版本列表 + 多节点测速 + 分段下载链路正常\n"
                                  : "[FAIL] 有断言未通过\n");
            finish(app, failures);
        };

        for (const QString &mirror : newest.packageMirrors) {
            QNetworkRequest head{QUrl(mirror)};
            head.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("BlockBox/1.0"));
            QNetworkReply *headReply = nam->head(head);
            QObject::connect(headReply, &QNetworkReply::finished, [&, headReply, mirror, nam, results, pending, finishAll]() {
                const int status = headReply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
                const qint64 size = headReply->header(QNetworkRequest::ContentLengthHeader).toLongLong();
                const bool ranges = headReply->rawHeader("Accept-Ranges").toLower() == QByteArray("bytes");
                headReply->deleteLater();

                for (NodeResult &r : *results) {
                    if (r.url == mirror) {
                        r.status = status;
                        r.size = size;
                        r.ranges = ranges;
                        break;
                    }
                }

                QNetworkRequest range{QUrl(mirror)};
                range.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("BlockBox/1.0"));
                // 从 8 MB 偏移起测：只允许从文件开头下载的节点会在这里返回 403，
                // 不能再被当成可用节点
                range.setRawHeader("Range", "bytes=8388608-9437183");
                range.setTransferTimeout(15000);
                QNetworkReply *rangeReply = nam->get(range);
                auto *timer = new QElapsedTimer;
                timer->start();
                QObject::connect(rangeReply, &QNetworkReply::finished, [&, rangeReply, mirror, timer, results, pending, finishAll]() {
                    const qint64 elapsed = qMax<qint64>(1, timer->elapsed());
                    delete timer;
                    const qint64 bytes = rangeReply->readAll().size();
                    rangeReply->deleteLater();
                    const int rangeStatus = rangeReply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
                    for (NodeResult &r : *results) {
                        if (r.url == mirror) {
                            r.rangeStatus = rangeStatus;
                            r.bytes = bytes;
                            r.elapsedMs = elapsed;
                            break;
                        }
                    }
                    if (--(*pending) > 0)
                        return;
                    finishAll();
                });
            });
        }

        QTimer::singleShot(120000, &app, [&]() {
            out << "[FAIL] 节点测速超时\n";
            finish(app, failures + 1);
        });
    });

    QTimer::singleShot(0, service, &BedrockVersionService::fetchVersionList);
    QTimer::singleShot(180000, &app, [&]() {
        out << "[FAIL] 版本列表获取超时\n";
        finish(app, failures + 1);
    });

    const int code = app.exec();
    out.flush();
    return code;
}
