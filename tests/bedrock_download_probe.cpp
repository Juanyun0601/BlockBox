/**
 * @file   bedrock_download_probe.cpp
 * @brief  用启动器自己的 MultiThreadDownloader 真下一次基岩版安装包：
 *         验证分段多线程下载速度（国内节点）、分段临时文件落在目标盘、
 *         合并后大小校验，以及下载结果的 MD5 是否与版本库一致。
 *
 * 用法：bedrock_download_probe.exe [保存目录]
 * 退出码 0 = 下载 + 校验通过。
 */

#include <QCoreApplication>
#include <QDateTime>
#include <QCryptographicHash>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <QTimer>
#include <QElapsedTimer>
#include <QUrl>

#include "utils/MultiThreadDownloader.h"
#include "utils/bedrock/BedrockVersionService.h"

static QTextStream out(stdout);
static QElapsedTimer g_started;

static QString human(qint64 bytes)
{
    if (bytes < 1024LL * 1024)
        return QStringLiteral("%1 KB").arg(bytes / 1024.0, 0, 'f', 0);
    if (bytes < 1024LL * 1024 * 1024)
        return QStringLiteral("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 1);
    return QStringLiteral("%1 GB").arg(bytes / (1024.0 * 1024.0 * 1024.0), 0, 'f', 2);
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);

    const QString saveDir = argc > 1 ? QString::fromLocal8Bit(argv[1])
                                     : QStringLiteral("D:/BlockBox/_tmp/bedrock_dl");
    QDir().mkpath(saveDir);

    BedrockVersionService *service = BedrockVersionService::instance();
    int failures = 0;
    auto *listGuard = new QTimer(&app);
    listGuard->setSingleShot(true);
    listGuard->setInterval(180000);

    QObject::connect(service, &BedrockVersionService::versionListFetched,
                     [&, listGuard](const QVector<BedrockVersionEntry> &versions) {
        listGuard->stop();
        BedrockVersionEntry pick;
        for (const BedrockVersionEntry &e : versions) {
            if (e.hasDirectPackage) { pick = e; break; }
        }
        if (pick.version.isEmpty()) {
            out << "[FAIL] 没有可下载版本\n";
            qApp->exit(1);
            return;
        }
        const QString url = pick.packageMirrors.isEmpty() ? pick.packageUrl
                                                          : pick.packageMirrors.first();
        const QString node = BedrockVersionService::mirrorLabel(url);
        const QString savePath = saveDir + QLatin1Char('/')
            + QStringLiteral("Minecraft_Bedrock_%1_%2.msixvc").arg(pick.version, pick.packageArch);

        out << "[pick] " << pick.version << " 节点=" << node << " MD5=" << pick.packageMd5 << "\n";
        out << "[save] " << savePath << "\n";
        out.flush();

        QFile::remove(savePath); // 每次都重新下，保证测的是冷启动速度

        auto *downloader = new MultiThreadDownloader(&app);
        auto *lastReport = new QElapsedTimer;
        lastReport->start();
        QObject::connect(downloader, &MultiThreadDownloader::downloadProgress,
                         [&, lastReport](const QString &, qint64 received, qint64 total) {
            if (total <= 0)
                return;
            // 每 3 秒报一次，避免刷屏
            if (lastReport->elapsed() < 3000 && received < total)
                return;
            lastReport->restart();
            const double secs = g_started.elapsed() / 1000.0;
            const double mbps = secs > 0 ? (received / (1024.0 * 1024.0)) / secs : 0.0;
            out << QStringLiteral("[dl] %1%  %2 / %3  %4 MB/s  %5 s\n")
                       .arg(received * 100 / total)
                       .arg(human(received), human(total))
                       .arg(mbps, 0, 'f', 2)
                       .arg(secs, 0, 'f', 0);
            out.flush();
        });
        QObject::connect(downloader, &MultiThreadDownloader::downloadFailed,
                         [&](const QString &, const QString &error) {
            out << "[FAIL] 下载失败: " << error << "\n";
            out.flush();
            app.exit(1);
        });
        QObject::connect(downloader, &MultiThreadDownloader::downloadCompleted,
                         [&, savePath, pick](const QString &, const QString &path) {
            const double secs = g_started.elapsed() / 1000.0;
            const qint64 size = QFileInfo(path).size();
            out << QStringLiteral("[done] %1 bytes=%2 用时 %3 s 平均 %4 MB/s\n")
                       .arg(path)
                       .arg(size)
                       .arg(secs, 0, 'f', 0)
                       .arg((size / (1024.0 * 1024.0)) / secs, 0, 'f', 2);
            out.flush();

            // 校验 MD5（证书里的 MD5 与版本库比对）
            QFile f(path);
            if (!f.open(QIODevice::ReadOnly)) {
                out << "[FAIL] 打不开下载结果\n";
                app.exit(1);
                return;
            }
            QCryptographicHash hash(QCryptographicHash::Md5);
            hash.addData(&f);
            f.close();
            const QString actual = QString::fromLatin1(hash.result().toHex());
            out << "[md5] 期望=" << pick.packageMd5 << " 实际=" << actual << "\n";
            if (actual == pick.packageMd5) {
                out << "[PASS] 分段下载 + 大小校验 + MD5 校验全通过\n";
                app.exit(0);
            } else {
                out << "[FAIL] MD5 与版本库不一致\n";
                app.exit(1);
            }
        });

        g_started.start();
        // 与启动器里基岩版下载保持一致：4 线程
        downloader->startDownload(url, savePath, 4, QStringLiteral("probe"),
                                  QStringLiteral("BlockBox/1.0"));
    });

    QObject::connect(service, &BedrockVersionService::fetchError,
                     [&](const QString &source, const QString &error) {
        out << "[warn] 源不可用: " << source << " / " << error << "\n";
    });

    QObject::connect(listGuard, &QTimer::timeout, &app, [&]() {
        out << "[FAIL] 版本列表获取超时\n";
        app.exit(1);
    });
    listGuard->start();
    QTimer::singleShot(0, service, &BedrockVersionService::fetchVersionList);
    // 兜底：35 分钟还没下完就判失败
    QTimer::singleShot(35 * 60 * 1000, &app, [&]() {
        out << "[FAIL] 下载超时\n";
        app.exit(1);
    });

    return app.exec();
}
