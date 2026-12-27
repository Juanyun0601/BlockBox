/**
 * @file   ForumSchematicListPage.h
 * @brief  资源>投影：投影下载列表（方块盒子论坛 + 拾木空间 + Reden + BuildSchematics）
 * @author BlockBox Team
 * @date   2026-11-28
 *
 * 顶部「来源」下拉决定列表从哪儿取：
 *   - 全部来源：几边一起列（拾木空间要登录后才带上，没登录时只有方块盒子）；
 *   - 方块盒子：论坛「投影分享」（schematic-share）板块的主题列表；
 *   - 拾木空间：拾木空间（mcimg.com）挂了投影文件的帖子，必须绑定拾木空间账号才能用；
 *   - Reden：redenmc.com 的投影（作者上传的能直接下，参数生成型要去网站生成）；
 *   - BuildSchematics：buildschematics.com 的投影（只列卡片，下载走官网页面）。
 *
 * 卡片外观与「下载模组」「插件」等列表页一致；点「下载」直接把投影存进当前实例的
 * schematics 目录，点「看原帖」跳到对应网站看介绍与评论。整张卡片也可以单击进详情：
 * 四个来源都进应用内的详情页，Reden / BuildSchematics 的统一用外部投影详情页。
 */
#pragma once

#include <QList>
#include <QStringList>
#include <QVector>
#include <QWidget>

#include "utils/ForumContentService.h"
#include "utils/Schematic/BuildSchematicsApi.h"
#include "utils/Schematic/RedenSchematicApi.h"
#include "utils/Shimu/ShimuProjectionApi.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QScrollArea;
class QVBoxLayout;
class QPushButton;
class SearchSuggestPopup;
class QTimer;

class ForumSchematicListPage : public QWidget
{
    Q_OBJECT

public:
    explicit ForumSchematicListPage(QWidget *parent = nullptr);

    /** 打开页面并从第 1 页重新拉取 */
    void openPage();

    /** 当前实例路径：决定投影下载到哪个实例的 schematics 目录 */
    void setInstancePath(const QString &path);

    /** 子导航搜索框分发：同步到页内搜索框（复用本地过滤） */
    Q_INVOKABLE void applyPageFilter(const QString &query);

    /**
     * @brief 处理 blockbox://oauth/callback?code=…
     *
     * 浏览器绑定完拾木空间账号会带着授权码回到启动器，由主窗口转进来收尾。
     */
    bool handleOAuthCallback(const QString &url);

signals:
    /** 点了某张投影卡：跳到该投影的原帖 */
    void threadOpenRequested(int threadId);

    /** 点了拾木空间投影帖的「查看详情」：进应用内详情页 */
    void shimuPostOpenRequested(const ShimuPostInfo &post);

    /** 点了 Reden 投影卡：进应用内的投影详情页 */
    void redenItemOpenRequested(const RedenSchematicInfo &item);

    /** 点了 BuildSchematics 投影卡：进应用内的投影详情页 */
    void buildSchematicOpenRequested(const BuildSchematicInfo &item);

    /** 网络失败需要登录/人机验证时提示跳账户页 */
    void loginRequested();

    /** 「去发布」：跳到发布中心的投影发布页 */
    void composeRequested();

    /** 有投影下载完成（实例的投影列表可据此刷新） */
    void projectionSaved();

    /** 实例还没有投影目录、也没装投影模组：请求自动装好并把目录建出来 */
    void projectionModMissing();

private:
    void buildUi();
    void loadPage(int page);
    /** 拉方块盒子论坛那一半（失败只影响这一半） */
    void loadBlockBoxPage(int page, int generation);
    /** 拉拾木空间那一半（要登录，失败只影响这一半） */
    void loadShimuPage(int page, int generation);
    /** 拉 Reden 那一半（公开接口，不用登录） */
    void loadRedenPage(int page, int generation);
    /** 拉 BuildSchematics 那一半（读列表页，公开） */
    void loadBuildSchematicsPage(int page, int generation);
    /** 各半都回来之后才渲染：谁先到都不半截显示 */
    void finishRequest();
    void clearList();
    void renderLoaded();
    void renderBlockBoxCard(const ForumThreadInfo &thread);
    void renderShimuCard(const ShimuPostInfo &post);
    void renderRedenCard(const RedenSchematicInfo &item);
    void renderBuildSchematicCard(const BuildSchematicInfo &item);

    /** 按来源 + 登录态决定：拾木登录卡显示什么、底部文案怎么写 */
    void refreshSourceUi();
    void onSourceChanged(int index);
    void onShimuBindClicked();
    void onShimuUnbindClicked();
    /** 还没有 client_id 时，让维护者先把它填进来 */
    void promptForClientId();

    /** 拉一次拾木空间的板块分类喂给「分类」下拉（成功一次就不再拉） */
    void ensureCategoriesLoaded();
    /** 换了分类：拾木那一半按新分类重来 */
    void onCategoryChanged(int index);
    /** 账号卡头像：绑定了就按拾木空间的头像异步加载，圆形裁切 */
    void refreshShimuAvatar();

    /** 下载方块盒子论坛的投影并直接存进当前实例的 schematics 目录 */
    void downloadSchematic(int threadId, const QString &displayName, const QString &fileName);
    /** 下载拾木空间的投影（一份文件） */
    void downloadShimuFile(const ShimuPostInfo &post, const ShimuFileInfo &file);
    /** 拾木投影的下载落点：有实例进 schematics，没实例弹保存框 */
    QString targetPathForShimuFile(const ShimuFileInfo &file);

    /** 点 Reden 投影的下载：先补齐文件清单，再挑一份下（生成型直接去网站） */
    void downloadRedenItem(const RedenSchematicInfo &item);
    /** 真正下一份 Reden 附件（生成型不走这里） */
    void downloadRedenAttachment(const RedenSchematicInfo &item,
                                 const RedenAttachmentInfo &attachment);

    /** 任意投影的下载落点：有实例进 schematics，没实例弹保存框；建不出目录返回空 */
    QString resolveTargetPath(const QString &fileName);

    /** 筛选按钮：按文件格式筛选当前页的投影 */
    void onFilterClicked();
    /** 根据当前生效的筛选刷新按钮文字 / 高亮 */
    void updateFilterButton();
    /** 当前页筛选结果为空时是否仍显示分页（便于翻页继续找） */
    void updatePager();
    /** 按回车 / 点搜索 / 点联想词：应用关键字、记历史并重新拉取 */
    void onSearchCommitted();
    /** 搜索框联想词：点到空框看历史 / 猜你想搜，输入后看候选 */
    void setupSearchSuggestions();
    void refreshSearchSuggestions();
    void rememberSearchKeyword(const QString &keyword);

    bool sourceIncludesBlockBox() const;
    bool sourceIncludesShimu() const;
    bool sourceIncludesReden() const;
    bool sourceIncludesBuildSchematics() const;

    QScrollArea *m_scroll = nullptr;
    QWidget *m_listHost = nullptr;
    QVBoxLayout *m_listLayout = nullptr;
    QLabel *m_statusLabel = nullptr;
    QLineEdit *m_searchEdit = nullptr;
    SearchSuggestPopup *m_suggest = nullptr;
    QTimer *m_suggestTimer = nullptr;
    QStringList m_recentSearches;
    QComboBox *m_sourceCombo = nullptr;
    QComboBox *m_sortCombo = nullptr;
    /** 拾木空间的板块分类（来源含拾木时才出现） */
    QLabel *m_categoryLabel = nullptr;
    QComboBox *m_categoryCombo = nullptr;
    QPushButton *m_filterBtn = nullptr;

    // 拾木空间登录卡（来源含拾木时才出现）
    QWidget *m_shimuCard = nullptr;
    QLabel *m_shimuAvatar = nullptr;
    QLabel *m_shimuLabel = nullptr;
    QLabel *m_shimuHint = nullptr;
    QPushButton *m_shimuButton = nullptr;

    QWidget *m_paginationBar = nullptr;
    QPushButton *m_firstButton = nullptr;
    QPushButton *m_prevButton = nullptr;
    QPushButton *m_nextButton = nullptr;
    QPushButton *m_lastButton = nullptr;
    QLabel *m_pageLabel = nullptr;

    int m_page = 1;
    int m_totalPages = 1;
    QString m_source = QStringLiteral("all");  ///< all / blockbox / shimu / reden / buildschematics
    QString m_keyword;                         ///< 客户端过滤关键字（方块盒子那一半）
    QString m_sort = QStringLiteral("new");    ///< 服务端排序：new / latest / hot
    int m_shimuCategory = 0;                   ///< 拾木空间的分类筛选（0 = 全部分类）
    QList<ShimuCategoryInfo> m_categories;     ///< 拾木空间分类缓存（进页面拉一次）
    QString m_format;                          ///< 客户端格式筛选（空 = 全部格式）
    QString m_instancePath;                    ///< 当前实例路径（下载落点）
    QVector<ForumThreadInfo> m_threads;        ///< 方块盒子那一半（只留挂了投影的帖子）
    QList<ShimuPostInfo> m_shimuPosts;         ///< 拾木空间那一半
    QList<RedenSchematicInfo> m_redenItems;    ///< Reden 那一半
    QList<BuildSchematicInfo> m_bsItems;       ///< BuildSchematics 那一半
    int m_bbPages = 1;                         ///< 方块盒子的总页数
    int m_shimuPages = 1;                      ///< 拾木空间的总页数
    int m_redenPages = 1;                      ///< Reden 的总页数
    int m_bsPages = 1;                         ///< BuildSchematics 的总页数
    int m_pendingRequests = 0;                 ///< 还没回来的请求数
    int m_loadGeneration = 0;                  ///< 第几次加载：旧请求回来时直接丢掉
    QString m_blockBoxError;                   ///< 方块盒子那半的失败原因
    QString m_shimuError;                      ///< 拾木空间那半的失败原因
    QString m_redenError;                      ///< Reden 那半的失败原因
    QString m_bsError;                         ///< BuildSchematics 那半的失败原因
};
