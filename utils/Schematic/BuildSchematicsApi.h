/**
 * @file   BuildSchematicsApi.h
 * @brief  BuildSchematics（buildschematics.com）投影列表、详情与下载
 * @author BlockBox Team
 * @date   2026-12-05
 *
 * 站点没有公开接口，只能读网页 HTML：
 *   - 列表：GET /presets/page/{n}（每页 56 条）
 *   - 搜索：GET /presets/search?q={关键字}&page={n}
 *   - 详情：GET /presets/{slug}（作者、尺寸、方块数、适配版本、材料清单都在这一页）
 * 卡片里只有标题、分类、版本 / 尺寸和封面图，作者与文件格式要进详情页才有。
 *
 * 下载要经过站点的广告中转页才给文件，这里替用户把这段走完：
 *   /dl2.php?file=x → dl2.9mcbox.com 的中转页 → 同一会话里点「下载」→ 真实文件；
 * 站点改了流程时退回「用浏览器打开」，不让下载卡在半路。
 */
#pragma once

#include <QHash>
#include <QList>
#include <QObject>
#include <QSharedPointer>
#include <QString>
#include <QStringList>
#include <functional>

class QFile;
class QNetworkAccessManager;
class QNetworkCookieJar;
class QNetworkReply;
class QUrl;

/** 一条 BuildSchematics 投影 */
struct BuildSchematicInfo
{
    QString slug;      // 详情页 = /presets/{slug}
    QString title;
    QString category;  // Houses / Redstone / Mob Farm…
    QString version;   // 适配版本（可能为空）
    QString dimension; // 尺寸，例如 35 x 25 x 35
    QString previewUrl;
    QString metaText;  // 卡片上那行原始文案

    bool isValid() const { return !slug.trimmed().isEmpty() && !title.trimmed().isEmpty(); }
};

/** 材料清单里的一格：方块名 + 数量 */
struct BuildSchematicMaterial
{
    QString name;
    int count = 0;
};

/** 详情页上的完整信息 */
struct BuildSchematicDetail
{
    QString slug;
    QString title;
    QString authorName;
    QString description;  // 站点给的一句话介绍
    QString category;
    QString theme;        // 主题标签，逗号分隔的原文
    QString dimension;
    QStringList versions; // 适配的游戏版本（从新到旧）
    QString format;       // .litematic / .schematic
    QString fileSizeText; // 站点原文，例如 5 KB
    qint64 fileSize = 0;
    int blockCount = 0;
    int materialTypes = 0;
    QString previewUrl;
    QString downloadUrl;  // 中转页地址（下载从这里进）
    QString downloadFile; // 文件名，例如 Roman-Style-House.litematic
    QList<BuildSchematicMaterial> materials;

    bool isValid() const { return !slug.trimmed().isEmpty() && !title.trimmed().isEmpty(); }
};

class BuildSchematicsApi : public QObject
{
    Q_OBJECT

public:
    static BuildSchematicsApi *instance();

    using ListCallback = std::function<void(const QList<BuildSchematicInfo> &items, int totalPages,
                                            int page, int pageSize)>;
    using DetailCallback = std::function<void(const BuildSchematicDetail &detail)>;
    using FailCallback = std::function<void(const QString &message, int httpStatus)>;

    /** 每页条数（站点固定 56 条一页） */
    static constexpr int kPageSize = 56;

    /** 中转页走不通、只能让用户去浏览器时用的状态码 */
    static constexpr int kNeedsBrowserStatus = 302;

    /** 拉一页列表；关键字非空时走站内搜索 */
    void fetchItems(int page, const QString &keyword, ListCallback done,
                    FailCallback fail = nullptr);

    /** 拉一份投影的详情（作者 / 尺寸 / 方块数 / 材料清单 / 下载地址） */
    void fetchDetail(const BuildSchematicInfo &item, DetailCallback done,
                     FailCallback fail = nullptr);

    /**
     * @brief 把投影下载到 targetPath（自己走完广告中转页）
     *
     * @return 本次下载的编号（传给 cancelDownload 用来取消）；同步失败返回空串
     */
    QString downloadFile(const BuildSchematicDetail &detail, const QString &targetPath,
                         std::function<void(qint64 received, qint64 total)> progress,
                         std::function<void()> done, FailCallback fail = nullptr,
                         std::function<void()> cancelled = {});

    /** 取消进行中的一次下载 */
    void cancelDownload(const QString &downloadId);

    /** 详情页在网页端的地址 */
    static QString webUrlFor(const BuildSchematicInfo &item);
    static QString webUrlForSlug(const QString &slug);

private:
    explicit BuildSchematicsApi(QObject *parent = nullptr);

    struct DownloadContext
    {
        QString downloadId;
        QString targetPath;
        std::function<void(qint64, qint64)> progress;
        std::function<void()> done;
        FailCallback fail;
        std::function<void()> cancelled;
        QSharedPointer<QFile> file;
    };

    /** 第一步：打开中转页，从里面找出真正给文件的地址 */
    void requestInterstitial(const QSharedPointer<DownloadContext> &ctx, const QUrl &url);
    /** 第二步：跟着中转页给出的地址取文件（允许跳转到文件站） */
    void requestFile(const QSharedPointer<DownloadContext> &ctx, const QUrl &url, int hops);

    QNetworkAccessManager *m_net = nullptr;
    /** 下载要复用中转页发下来的会话 cookie，否则拿不到文件 */
    QNetworkCookieJar *m_cookieJar = nullptr;
    QHash<QString, QNetworkReply *> m_activeReplies;
    int m_nextDownloadId = 0;
};
