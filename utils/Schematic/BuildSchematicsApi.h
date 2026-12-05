/**
 * @file   BuildSchematicsApi.h
 * @brief  BuildSchematics（buildschematics.com）投影列表
 * @author BlockBox Team
 * @date   2026-12-05
 *
 * 站点没有公开接口，只能读列表页 HTML：
 *   - 列表：GET /presets/page/{n}（每页 56 条）
 *   - 搜索：GET /presets/search?q={关键字}&page={n}
 * 卡片里只有标题、分类、版本 / 尺寸和封面图，作者与文件格式得进详情页才有。
 *
 * 下载要经过站点的广告中转页（需要执行网页脚本）才给文件，
 * 所以这里只负责「列出 + 打开官网下载页」，不在启动器里硬下。
 */
#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <functional>

class QNetworkAccessManager;
class QNetworkReply;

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

class BuildSchematicsApi : public QObject
{
    Q_OBJECT

public:
    static BuildSchematicsApi *instance();

    using ListCallback = std::function<void(const QList<BuildSchematicInfo> &items, int totalPages,
                                            int page, int pageSize)>;
    using FailCallback = std::function<void(const QString &message, int httpStatus)>;

    /** 每页条数（站点固定 56 条一页） */
    static constexpr int kPageSize = 56;

    /** 拉一页列表；关键字非空时走站内搜索 */
    void fetchItems(int page, const QString &keyword, ListCallback done,
                    FailCallback fail = nullptr);

    /** 详情页在网页端的地址（下载就从这里点） */
    static QString webUrlFor(const BuildSchematicInfo &item);

private:
    explicit BuildSchematicsApi(QObject *parent = nullptr);

    QNetworkAccessManager *m_net = nullptr;
};
