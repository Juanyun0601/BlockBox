/**
 * @file   ShimuPostDetailPage.h
 * @brief  拾木空间投影帖详情页：头部信息 + 预览图 + 文件清单 + 浏览器原帖入口
 * @author BlockBox Team
 * @date   2026-11-29
 *
 * 「资源>投影」来源切到拾木空间后点「查看详情」进来（ForumSchematicListPage）：
 *   - 头部卡：标题 + 角标（精华 / 置顶 / 付费价格）+ 作者 + 分类 + 时间 + 浏览/点赞/评论/收藏；
 *   - 介绍卡：帖子摘要（正文纯文本）；
 *   - 预览图卡：正文里的预览图（正视图 / 侧视图 / 俯视图…），点开可放大翻看；
 *   - 文件卡：每个投影文件一行，下载按钮复用列表页同一条任务栏下载链路；
 *   - 底部「在浏览器打开原帖」。
 *
 * 数据来源：/shimu/api/forum/post/{id}（ShimuProjectionApi::fetchPost）。
 * 点赞 / 收藏 / 评论互动要等拾木空间批下对应能力，这里只展示计数。
 */
#pragma once

#include <QWidget>

#include "utils/Shimu/ShimuProjectionApi.h"

class QFrame;
class QHBoxLayout;
class QLabel;
class QPushButton;
class QScrollArea;
class QVBoxLayout;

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
    // ── 搭骨架 ──
    void buildUi();

    // ── 取数据 ──
    void loadDetail();

    // ── 渲染 ──
    void renderPost();
    void renderHero();
    void renderSummary();
    void renderImages();
    void renderFiles();
    void setStatus(const QString &text, bool error = false);

    // ── 交互 ──
    void openWebPost();
    /**
     * @brief 下载帖子里的一份投影文件
     *        付费未购先引导去原帖购买；有实例直接存进 schematics，没选实例弹保存框
     */
    void downloadFile(const ShimuFileInfo &file);

    bool eventFilter(QObject *watched, QEvent *event) override;

    ShimuPostInfo m_post;
    bool m_postLoaded = false;   ///< 详情接口是否拉到过（文件清单以详情为准）
    bool m_loading = false;
    int m_loadGeneration = 0;    ///< 请求代号：换帖后旧详情回来直接丢弃
    QString m_instancePath;

    // ── UI ──
    QScrollArea *m_scroll = nullptr;
    QWidget *m_content = nullptr;
    QVBoxLayout *m_contentLayout = nullptr;
    QLabel *m_statusLabel = nullptr;
    QPushButton *m_retryButton = nullptr;

    QFrame *m_heroCard = nullptr;
    QVBoxLayout *m_heroBody = nullptr;
    QFrame *m_summaryCard = nullptr;
    QVBoxLayout *m_summaryBody = nullptr;
    QFrame *m_imagesCard = nullptr;
    QVBoxLayout *m_imagesBody = nullptr;
    QFrame *m_filesCard = nullptr;
    QVBoxLayout *m_filesBody = nullptr;

    QVector<QImage> m_imageCache;       ///< 已加载的预览图（与正文图片一一对应）
    QVector<QWidget *> m_imageLabels;   ///< 可点击放大的图片标签（eventFilter 按它识别）
};
