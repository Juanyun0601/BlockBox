/**
 * @file   CommunitySkinDetailPage.h
 * @brief  皮肤库作品详情页：方块皮肤站皮肤库的一件作品（整页展示）
 * @author BlockBox Team
 * @date   2026-11-25
 *
 * 版式与皮肤站网页版的皮肤详情页对齐（skin.html）：
 *   - 左栏：3D 舞台（左上角 Classic / Slim 角标、底部操作提示）+ 工具条
 *     （正面 / 左侧 / 背面 / 右侧 / 自动旋转 / 保存预览图）；
 *   - 右栏：名称、作者、状态胶囊（我的作品 / 已公开 / 仅自己可见）、
 *     事实胶囊（类型 / 模型 / 点赞 / 收藏 / 下载 / 评论 / 发布于）、说明文字、
 *     动作按钮（使用这套皮肤 / 下载 PNG / 点赞 / 收藏 / 分享 / 举报）；
 *   - 下方：同作者的其他作品（点卡片直接翻到那件作品）、评论（列表 + 发表 / 删除）。
 *
 * 网络请求沿用皮肤站那一套（论坛登录令牌直连皮肤站），
 * 详情接口 /api/textures/{id} 会把点赞、收藏、评论数、上传日期、同作者作品补全。
 */
#pragma once

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QVector>
#include <QWidget>

#include <functional>

#include "SkinLibraryItem.h"

class FlowLayout;
class QBoxLayout;
class QFrame;
class QLabel;
class QNetworkAccessManager;
class QPushButton;
class QResizeEvent;
class QScrollArea;
class QTextEdit;
class QVBoxLayout;
class Skin3DWidget;

class CommunitySkinDetailPage : public QWidget
{
    Q_OBJECT

public:
    explicit CommunitySkinDetailPage(QWidget *parent = nullptr);

    /** 打开一件作品的详情：先用列表里已有的字段铺开，再拉一次详情补全 */
    void openItem(const SkinLibraryItem &item);

    /** 当前展示的作品（还没打开任何作品时 id 为 -1） */
    SkinLibraryItem item() const { return m_item; }

    /** 页面切换动画结束后重绘 3D 预览（动画的透明效果会破坏 GL 渲染） */
    void refreshPreviewAfterTransition();

public slots:
    /** 顶栏「刷新」：重新拉一次当前作品的详情与评论 */
    void refresh();

signals:
    /** 没登录 / 登录失效：请求跳账户管理页登录 */
    void loginRequested();

    /** 点了「同作者的其他作品」里的卡片：请求打开那件作品的详情 */
    void itemRequested(const SkinLibraryItem &item);

protected:
    void resizeEvent(QResizeEvent *event) override;
    /** 3D 舞台的圆角遮罩（GL 内容按圆角裁切，和网页版舞台的 22px 圆角对齐） */
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void buildUi();
    void applyStyle();
    /** 宽屏左右两栏，窄屏（手机 / 小窗口）上下堆叠 */
    void applyLayoutMode();
    /** 名称 / 作者 / 状态胶囊 / 事实胶囊 / 说明 / 按钮文案 */
    void renderItem();
    void renderRelated();
    void renderComments(const QJsonArray &comments, int count);
    /** 评论区输入框：登录与否决定显示输入表单还是「去登录」提示 */
    void updateComposer();
    /** 重建事实胶囊（点赞 / 收藏数变化时调用） */
    void buildFactChips();

    /** 拉一次 /api/textures/{id}：补全点赞 / 收藏 / 评论 / 上传日期 / 同作者作品 */
    void loadDetail();
    void loadComments();
    /** 按当前作品的地址下载纹理并贴到 3D 预览上 */
    void loadPreviewTexture();
    void setStatus(const QString &text, bool error = false);
    void setBusy(bool busy);
    /** 需要登录才能用的动作：未登录时提示并跳登录页 */
    bool ensureLoggedIn(const QString &actionText);

    // ── 动作：穿上 / 离线皮肤 / 下载 / 预览图 / 点赞 / 收藏 / 分享 / 举报 / 评论 ──
    void applyToSkinStation();
    /** 他人作品不能直接穿时：下载一份上传到自己的衣柜再穿上 */
    void uploadCopyAndApply();
    void applyToOfflineAccount();
    void downloadPng();
    void savePreviewImage();
    void toggleLike();
    void toggleFavorite();
    void shareLink();
    void reportItem();
    void openAuthorPage();
    void submitComment();
    void deleteComment(int commentId);

    // ── 网络小工具（与皮肤库列表页同款逻辑） ──
    QString skinSiteBaseUrl() const;
    using JsonCb = std::function<void(bool ok, int httpStatus, const QJsonObject &root)>;
    void sendRequest(const QString &path, const QString &method, const QByteArray &contentType,
                     const QByteArray &body, JsonCb done);
    void getJson(const QString &path, JsonCb done);
    void postJson(const QString &path, const QJsonObject &body, JsonCb done);
    void postPng(const QString &path, const QByteArray &png, JsonCb done);
    void fetchPng(const QString &url, const std::function<void(bool ok, const QByteArray &)> &done);
    static int extractTextureId(const QJsonObject &root);
    static SkinLibraryItem itemFromJson(const QJsonObject &object);

    SkinLibraryItem m_item;
    QVector<SkinLibraryItem> m_related;   ///< 同作者的其他公开作品
    bool m_liked = false;
    bool m_favorited = false;
    bool m_canManage = false;
    int m_favoriteCount = 0;
    int m_commentCount = 0;

    QScrollArea *m_scroll = nullptr;
    QBoxLayout *m_bodyLayout = nullptr;    ///< 宽屏左右 / 窄屏上下的两栏
    QWidget *m_previewCard = nullptr;
    QWidget *m_stage = nullptr;            ///< 3D 舞台容器（负责圆角裁切）
    QWidget *m_infoCard = nullptr;
    Skin3DWidget *m_preview3D = nullptr;
    QLabel *m_stageBadge = nullptr;        ///< 舞台左上角 Classic / Slim 角标
    QPushButton *m_rotateButton = nullptr;
    QLabel *m_nameLabel = nullptr;
    QLabel *m_authorLabel = nullptr;
    QLabel *m_mineChip = nullptr;
    QLabel *m_publicChip = nullptr;
    FlowLayout *m_factLayout = nullptr;    ///< 事实胶囊（每次重建）
    QLabel *m_descLabel = nullptr;
    QPushButton *m_useButton = nullptr;
    QPushButton *m_downloadBtn = nullptr;
    QPushButton *m_likeButton = nullptr;
    QPushButton *m_favoriteButton = nullptr;
    QPushButton *m_shareButton = nullptr;
    QPushButton *m_offlineButton = nullptr;  ///< 应用为离线皮肤（本机独有，网页版没有）
    QPushButton *m_reportButton = nullptr;
    QLabel *m_statusLabel = nullptr;

    QWidget *m_relatedSection = nullptr;
    FlowLayout *m_relatedLayout = nullptr;
    QLabel *m_relatedSubtitle = nullptr;
    QPushButton *m_authorPageButton = nullptr;

    QWidget *m_commentsSection = nullptr;
    QLabel *m_commentCountLabel = nullptr;
    QVBoxLayout *m_commentListLayout = nullptr;
    QWidget *m_composerHost = nullptr;
    QVBoxLayout *m_composerLayout = nullptr;
    QTextEdit *m_commentInput = nullptr;
    QLabel *m_commentHint = nullptr;
    QPushButton *m_commentSendButton = nullptr;

    QNetworkAccessManager *m_net = nullptr;
    QHash<QString, QByteArray> m_pngCache;   ///< 皮肤 PNG 原始字节缓存（按 URL）
    int m_layoutMode = -1;                  ///< 当前版面（宽屏 / 窄屏），避免 resize 反复重排
    bool m_busy = false;                    ///< 动作进行中（按钮统一禁用）
    bool m_commentBusy = false;             ///< 评论提交中
};
