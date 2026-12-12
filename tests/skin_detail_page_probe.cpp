/**
 * @file   skin_detail_page_probe.cpp
 * @brief  皮肤库作品详情页探针：本地假皮肤站 + 真页面截图 + 3D 取帧校验
 *
 * 用途：
 *   1. 起一个只回 /skin.png 与 /api/textures/1 的本地假皮肤站，把页面完整跑起来；
 *   2. 按「页面切换动画（QGraphicsOpacityEffect）」的真实链路走一遍，
 *      分别用整窗截图与 grabFramebuffer 检查 3D 预览到底有没有画出来；
 *   3. 宽屏 / 窄屏各存一张整页图，方便和网站皮肤详情页对照版式。
 *
 * 产物：probe_out/skin_detail_*.png
 */
#include "components/Skin3DWidget.h"
#include "pages/CommunitySkinDetailPage.h"
#include "pages/SkinLibraryItem.h"
#include "utils/ThemeManager.h"

#include <QApplication>
#include <QBuffer>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QGraphicsOpacityEffect>
#include <QHostAddress>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPainter>
#include <QPropertyAnimation>
#include <QScreen>
#include <QSurfaceFormat>
#include <QTcpServer>
#include <QTcpSocket>
#include <QThread>
#include <QTimer>

#include <cstdio>

namespace
{

/** 极简 HTTP 服务：只认 /skin.png（返回皮肤 PNG）与 /api/textures/1（返回详情 JSON） */
class FakeSkinSite : public QTcpServer
{
public:
    QByteArray png;

    bool start()
    {
        if (!listen(QHostAddress::LocalHost, 0))
            return false;
        connect(this, &QTcpServer::newConnection, this, [this]() {
            fprintf(stderr, "[probe] 新连接\n");
            while (QTcpSocket *socket = nextPendingConnection())
            {
                auto *buffer = new QByteArray();
                connect(socket, &QTcpSocket::readyRead, this, [this, socket, buffer]() {
                    buffer->append(socket->readAll());
                    if (!buffer->contains("\r\n\r\n"))
                        return;
                    const QByteArray request = *buffer;
                    buffer->clear();
                    reply(socket, request);
                });
                connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
                connect(socket, &QTcpSocket::disconnected, this, [buffer]() { delete buffer; });
            }
        });
        return true;
    }

    QString baseUrl() const
    {
        return QStringLiteral("http://127.0.0.1:%1").arg(serverPort());
    }

private:
    void reply(QTcpSocket *socket, const QByteArray &request) const
    {
        const QList<QByteArray> parts = request.split(' ');
        const QByteArray path = parts.size() > 1 ? parts.at(1) : QByteArray();
        fprintf(stderr, "[probe] 请求 %s\n", path.constData());

        QByteArray body;
        QByteArray contentType;
        QByteArray status = "200 OK";
        if (path.startsWith("/skin.png"))
        {
            body = png;
            contentType = "image/png";
        }
        else if (path.startsWith("/api/textures/") && path.endsWith("/comments"))
        {
            body = QByteArrayLiteral(
                "{\"items\":[{\"id\":11,\"content\":\"这件皮肤手感不错，头发那块配色很舒服。\","
                "\"created_at\":1764900000,\"user\":{\"id\":2,\"username\":\"notch\","
                "\"display_name\":\"Notch\",\"player_name\":\"Notch\"}},"
                "{\"id\":12,\"content\":\"求同款披风。\",\"created_at\":1764003600,"
                "\"user\":{\"id\":3,\"username\":\"alex\",\"display_name\":\"Alex\"}}],"
                "\"count\":3}");
            contentType = "application/json";
        }
        else if (path.startsWith("/api/textures/"))
        {
            QJsonObject texture;
            texture.insert(QStringLiteral("id"), 1);
            texture.insert(QStringLiteral("kind"), QStringLiteral("skin"));
            texture.insert(QStringLiteral("name"), QStringLiteral("探针皮肤"));
            texture.insert(QStringLiteral("model"), QStringLiteral("classic"));
            texture.insert(QStringLiteral("public"), true);
            texture.insert(QStringLiteral("likes"), 128);
            texture.insert(QStringLiteral("downloads"), 456);
            texture.insert(QStringLiteral("comments"), 3);
            texture.insert(QStringLiteral("created_at"), 1764000000);
            texture.insert(QStringLiteral("url"), QStringLiteral("/skin.png"));
            QJsonObject owner;
            owner.insert(QStringLiteral("id"), 2);
            owner.insert(QStringLiteral("username"), QStringLiteral("notch"));
            owner.insert(QStringLiteral("display_name"), QStringLiteral("Notch"));
            owner.insert(QStringLiteral("player_name"), QStringLiteral("Notch"));
            texture.insert(QStringLiteral("owner"), owner);

            QJsonObject root;
            root.insert(QStringLiteral("texture"), texture);
            root.insert(QStringLiteral("favorite_count"), 42);
            QJsonArray related;
            for (int i = 2; i <= 3; ++i)
            {
                QJsonObject item;
                item.insert(QStringLiteral("id"), i);
                item.insert(QStringLiteral("kind"), QStringLiteral("skin"));
                item.insert(QStringLiteral("name"), QStringLiteral("同作者作品 %1").arg(i));
                item.insert(QStringLiteral("model"), QStringLiteral("classic"));
                item.insert(QStringLiteral("likes"), 20 * i);
                item.insert(QStringLiteral("url"), QStringLiteral("/skin.png"));
                item.insert(QStringLiteral("public"), true);
                related.append(item);
            }
            root.insert(QStringLiteral("related"), related);
            body = QJsonDocument(root).toJson(QJsonDocument::Compact);
            contentType = "application/json";
        }
        else
        {
            status = "404 Not Found";
            body = QByteArrayLiteral("{\"error\":\"not found\"}");
            contentType = "application/json";
        }

        QByteArray response = "HTTP/1.1 " + status + "\r\n";
        response += "Content-Type: " + contentType + "\r\n";
        response += "Content-Length: " + QByteArray::number(body.size()) + "\r\n";
        response += "Connection: close\r\n\r\n";
        response += body;
        socket->write(response);
        socket->flush();
        socket->disconnectFromHost();
    }
};

/** 画一张一眼能认出来的 64×64 测试皮肤（橙头、青身、蓝腿），不依赖资源文件 */
QImage makeProbeSkin()
{
    QImage skin(64, 64, QImage::Format_ARGB32);
    skin.fill(Qt::transparent);
    QPainter p(&skin);
    // 头（四面同色，方便从任何角度都看出模型确实有纹理）
    p.fillRect(0, 0, 32, 16, QColor(230, 145, 56));
    p.fillRect(0, 0, 8, 8, QColor(40, 40, 40));       // 头发/眼睛区
    p.fillRect(16, 16, 24, 16, QColor(0, 188, 212));  // 身体
    p.fillRect(40, 16, 16, 16, QColor(69, 90, 220));  // 手臂
    p.fillRect(0, 16, 16, 16, QColor(69, 90, 220));
    p.fillRect(0, 32, 16, 16, QColor(120, 60, 40));   // 腿
    p.fillRect(16, 32, 16, 16, QColor(120, 60, 40));
    p.fillRect(40, 32, 16, 16, QColor(120, 60, 40));
    p.fillRect(0, 48, 48, 16, QColor(120, 60, 40));
    p.end();
    return skin;
}

void waitMs(int ms)
{
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
}

void saveShot(QWidget *widget, const QString &path)
{
    if (!widget)
        return;
    QPixmap shot = widget->grab();
    const bool ok = shot.save(path);
    fprintf(stderr, "[probe] %s %dx%d %s\n", qPrintable(path), shot.width(), shot.height(),
            ok ? "ok" : "FAILED");
}

/** 整窗真实像素（含 QOpenGLWidget 的 GL 内容） */
QImage screenShot(QWidget *widget)
{
    if (!widget || !widget->screen())
        return QImage();
    const QRect geo = widget->frameGeometry();
    return widget->screen()->grabWindow(0, geo.x(), geo.y(), geo.width(), geo.height()).toImage();
}

/** 统计图像里「非背景」像素比例，用来判断模型/纹理是否真的画出来了 */
double nonBackgroundRatio(const QImage &image, const QColor &background, int tolerance = 12)
{
    if (image.isNull())
        return 0.0;
    const QImage rgb = image.convertToFormat(QImage::Format_RGB32);
    qint64 painted = 0;
    qint64 total = 0;
    for (int y = 0; y < rgb.height(); y += 2)
    {
        const QRgb *line = reinterpret_cast<const QRgb *>(rgb.constScanLine(y));
        for (int x = 0; x < rgb.width(); x += 2)
        {
            const QRgb px = line[x];
            ++total;
            if (qAbs(qRed(px) - background.red()) > tolerance
                || qAbs(qGreen(px) - background.green()) > tolerance
                || qAbs(qBlue(px) - background.blue()) > tolerance)
                ++painted;
        }
    }
    return total > 0 ? double(painted) / double(total) : 0.0;
}

} // namespace

int main(int argc, char *argv[])
{
    const QString shotDir = QStringLiteral("probe_out");
    QDir().mkpath(shotDir);

    // 与 main.cpp 一致：必须在 QApplication 之前设默认 GL 表面格式，
    // 否则 QOpenGLWidget 拿不到 3.3 Core 上下文（会刷 "Failed to create context"）
    {
        QSurfaceFormat format;
        format.setVersion(3, 3);
        format.setProfile(QSurfaceFormat::CoreProfile);
        format.setDepthBufferSize(24);
        format.setStencilBufferSize(0);
        format.setSamples(0);
        QSurfaceFormat::setDefaultFormat(format);
    }

    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("BlockBox"));

    if (ThemeManager::instance())
        ThemeManager::instance()->loadTheme(ThemeManager::LightTheme);
    QApplication::processEvents();

    FakeSkinSite site;
    QImage skin = makeProbeSkin();
    QByteArray pngBytes;
    {
        QBuffer buffer(&pngBytes);
        buffer.open(QIODevice::WriteOnly);
        skin.save(&buffer, "PNG");
    }
    site.png = pngBytes;
    if (!site.start())
    {
        fprintf(stderr, "[probe] 假皮肤站没起来\n");
        return 2;
    }
    qputenv("BLOCKBOX_SKIN_SITE_URL", site.baseUrl().toUtf8());
    fprintf(stderr, "[probe] 假皮肤站 %s（环境变量读回=%s）\n", qPrintable(site.baseUrl()),
            qgetenv("BLOCKBOX_SKIN_SITE_URL").constData());

    // 先自测一遍假皮肤站，确认 QNAM 能拿到详情 JSON（页面本身的请求再来一遍）
    {
        QNetworkAccessManager probeNet;
        QNetworkReply *reply = probeNet.get(QNetworkRequest(QUrl(site.baseUrl()
                                                                 + QStringLiteral("/api/textures/1"))));
        QEventLoop loop;
        QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
        QTimer::singleShot(3000, &loop, &QEventLoop::quit);
        loop.exec();
        fprintf(stderr, "[probe] 自测详情接口：status=%d 错误=%s 长度=%d\n",
                reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt(),
                qPrintable(reply->errorString()), int(reply->readAll().size()));
    }

    CommunitySkinDetailPage page;
    page.resize(1280, 1460);
    page.show();
    waitMs(300);

    SkinLibraryItem item;
    item.id = 1;
    item.kind = QStringLiteral("skin");
    item.name = QStringLiteral("探针皮肤 · 版式对照");
    item.model = QStringLiteral("classic");
    item.url = QStringLiteral("/skin.png");
    item.likes = 128;
    item.downloads = 456;
    item.ownerName = QStringLiteral("Notch");
    item.isPublic = true;
    item.createdAt = QStringLiteral("2026-11-25");
    page.openItem(item);
    waitMs(1200);

    auto *view3d = page.findChild<Skin3DWidget *>();
    fprintf(stderr, "[probe] 3D 控件 %s\n", view3d ? "找到" : "没找到");
    {
        int withPixmap = 0;
        for (auto *label : page.findChildren<QLabel *>())
            if (!label->pixmap().isNull())
                ++withPixmap;
        fprintf(stderr, "[probe] 带图标/头像的 QLabel = %d\n", withPixmap);
    }
    if (view3d)
    {
        fprintf(stderr, "[probe] 3D 尺寸 %dx%d visible=%d\n", view3d->width(), view3d->height(),
                view3d->isVisible() ? 1 : 0);
        const QImage fb = view3d->grabFramebuffer();
        fb.save(shotDir + QStringLiteral("/skin_detail_gl_plain.png"));
        fprintf(stderr, "[probe] GL 帧 %dx%d 非背景比例=%.3f\n", fb.width(), fb.height(),
                nonBackgroundRatio(fb, QColor(232, 245, 233)));
    }

    const QImage plain = screenShot(&page);
    plain.save(shotDir + QStringLiteral("/skin_detail_plain.png"));
    saveShot(&page, shotDir + QStringLiteral("/skin_detail_widget_plain.png"));

    // ── 复刻真实链路：页面切换时给整页套 QGraphicsOpacityEffect，动画完摘掉再重绘 ──
    {
        auto *effect = new QGraphicsOpacityEffect(&page);
        effect->setOpacity(0.0);
        page.setGraphicsEffect(effect);
        auto *animation = new QPropertyAnimation(effect, "opacity", &page);
        animation->setDuration(350);
        animation->setStartValue(0.0);
        animation->setEndValue(1.0);
        animation->start(QAbstractAnimation::DeleteWhenStopped);
        waitMs(420);
        page.setGraphicsEffect(nullptr);
        page.refreshPreviewAfterTransition();
        waitMs(300);
    }
    if (view3d)
    {
        const QImage fb = view3d->grabFramebuffer();
        fb.save(shotDir + QStringLiteral("/skin_detail_gl_after_transition.png"));
        fprintf(stderr, "[probe] 切页后 GL 帧 非背景比例=%.3f\n",
                nonBackgroundRatio(fb, QColor(232, 245, 233)));
    }
    const QImage afterTransition = screenShot(&page);
    afterTransition.save(shotDir + QStringLiteral("/skin_detail_after_transition.png"));

    // ── 窄屏（手机 / 小窗口）：应改成上下堆叠 ──
    page.resize(700, 1460);
    waitMs(600);
    const QImage narrow = screenShot(&page);
    narrow.save(shotDir + QStringLiteral("/skin_detail_narrow.png"));
    saveShot(&page, shotDir + QStringLiteral("/skin_detail_widget_narrow.png"));

    fprintf(stderr, "[probe] 完成\n");
    return 0;
}
