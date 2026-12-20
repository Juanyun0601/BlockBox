/**
 * @file   ShimuPostDetailPage.h
 * @brief  拾木空间投影帖详情页（与方块盒子论坛的投影帖详情页同一套版式）
 * @author BlockBox Team
 * @date   2026-11-29
 *
 * 「资源>投影」来源切到拾木空间后点「查看详情」进来（ForumSchematicListPage）：
 *   - 通栏主题头：标题 + 角标（精华 / 置顶 / 付费价格）+ 作者 + 分类 + 时间 + 浏览/点赞/评论/收藏；
 *   - 左栏「下载」：版本下拉 + 主下载按钮 + 说明 + 进度，下面一张「帖子信息」；
 *   - 右栏「展示图」：正文里的预览图，点开可放大翻看；「详细信息」：帖子摘要；
 *   - 窄窗口两栏自动叠成一栏。
 *
 * 数据来源：/shimu/api/forum/post/{id}（ShimuProjectionApi::fetchPost）。
 * 点赞 / 收藏 / 评论互动要等拾木空间批下对应能力，这里只展示计数。
 */
#pragma once

#include <functional>

#include <QImage>
#include <QVector>
#include <QWidget>

#include "utils/Shimu/ShimuProjectionApi.h"

class QLabel;
class QPushButton;
class QScrollArea;
class SchematicDetailShell;

class ShimuPostDetailPage : public QWidget
{
    Q_OBJECT

public:
    explicit ShimuPostDetailPage(QWidget *parent = nullptr);

    /** 打开一条拾木投影帖：先用列表带来的数据渲染，再拉详情补齐文件清单 */
    void openPost(const ShimuPostInfo &post);

    /** 当前实例路径：下载时直接存进它的 schematics（空则弹保存框） */
    void setInstancePath(const QString &instancePath) { m_instancePath = instancePath; }

    /** 清空内容，避免切换帖子时短暂看到上一帖的残留 */
    void clearContent();

signals:
    /** 投影下载完成：实例的投影列表可据此刷新 */
    void projectionSaved();

    /** 实例还没有投影目录、也没装投影模组：请求自动装好并把目录建出来 */
    void projectionModMissing();

    /** 下载遇到要绑定 / 重新绑定才能过的情况：引导去绑定 */
    void loginRequested();

private:
    void buildUi();
    void loadDetail();

    void renderPost();
    void renderHero();
    void renderRail();
    void renderMain();
    void appendImages(const QStringList &urls);
    void setRailStatus(const QString &text, bool error = false);

    void openWebPost();
    /**
     * @brief 下载帖子里的一份投影文件
     *        付费未购先引导去原帖购买；有实例直接存进 schematics，没选实例弹保存框
     */
    void downloadFile(const ShimuFileInfo &file);

    /** 把某一份投影取回临时缓存，用于预览 / 材料清单（不用先保存文件） */
    void ensureFileCached(int index, const QString &purpose,
                          const std::function<void(const QString &)> &onReady);
    void previewFile(int index);
    void showFileMaterials(int index);
    void setPreviewButtonsEnabled(bool enabled);
    QString fileCacheKey(int index) const;
    QString fileDisplayName(int index) const;

    bool eventFilter(QObject *watched, QEvent *event) override;

    ShimuPostInfo m_post;
    bool m_postLoaded = false;   ///< 详情接口是否拉到过（文件清单以详情为准）
    bool m_loading = false;
    int m_loadGeneration = 0;    ///< 请求代号：换帖后旧详情回来直接丢弃
    QString m_instancePath;

    SchematicDetailShell *m_shell = nullptr;
    QLabel *m_railStatus = nullptr;
    QPushButton *m_retryButton = nullptr;
    QPushButton *m_previewButton = nullptr;   ///< 「投影预览」按钮（下载卡里）
    QPushButton *m_materialButton = nullptr;  ///< 「材料列表」按钮（下载卡里）
    bool m_previewBusy = false;               ///< 正在取回投影用于预览 / 材料清单

    QVector<QImage> m_imageCache;       ///< 已加载的预览图（与正文图片一一对应）
    QVector<QWidget *> m_imageLabels;   ///< 可点击放大的图片标签（eventFilter 按它识别）
};
