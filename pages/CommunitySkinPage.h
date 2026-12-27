/**
 * @file   CommunitySkinPage.h
 * @brief  资源页「皮肤」子页：方块皮肤站皮肤库
 * @author BlockBox Team
 * @date   2026-11-22
 *
 * 数据来自方块皮肤站（skin.mcblockbox.top）的皮肤库 /api/library，
 * 卡片外观与「模组」「投影」等社区资源列表页一致。
 * 点卡片进入整页的作品详情（CommunitySkinDetailPage），
 * 在详情页里 3D 预览、穿上到皮肤站角色（进游戏生效）、
 * 应用为离线账户皮肤（Images/Skins/{用户名}.png），或导出 PNG。
 */
#pragma once

#include <QHash>
#include <QImage>
#include <QJsonObject>
#include <QPixmap>
#include <QStringList>
#include <QVector>
#include <QWidget>

#include <functional>

#include "SkinLibraryItem.h"
#include "components/ContentViewSwitch.h"

class QComboBox;
class QEvent;
class QGridLayout;
class QLabel;
class QLineEdit;
class MasonryLayout;
class QNetworkAccessManager;
class QPushButton;
class QScrollArea;
class Skin3DWidget;
class SearchSuggestPopup;
class QTimer;

class CommunitySkinPage : public QWidget
{
    Q_OBJECT

public:
    explicit CommunitySkinPage(QWidget *parent = nullptr);

    /** 打开页面并从第 1 页重新拉取 */
    void openPage();

    /** 子导航搜索框分发：同步到页内搜索框（走服务端关键字搜索） */
    Q_INVOKABLE void applyPageFilter(const QString &query);

signals:
    /** 未登录 / 登录失效时提示跳账户管理页 */
    void loginRequested();

    /** 点皮肤卡：请求打开这件作品的整页详情 */
    void skinDetailRequested(const SkinLibraryItem &item);

private:
    void buildUi();
    void loadPage(int page);
    void renderLoaded();
    void rebuildCards();
    void clearCards();
    void onViewModeChanged(ContentViewSwitch::ViewMode mode);
    QWidget *createListCard(const SkinLibraryItem &item);
    QWidget *createMasonryCard(const SkinLibraryItem &item);
    QPixmap renderModelPreview(const QImage &skin, const QString &model, const QString &url);
    QPixmap composeCardBanner(const SkinLibraryItem &item, const QImage &skin,
                              const QPixmap &modelPreview) const;
    void showStatus(const QString &text, bool error = false);
    void updatePager();
    /** 按回车 / 点搜索 / 点联想词：应用关键字、记历史并重新加载 */
    void onSearchCommitted();
    /** 搜索框联想词：点到空框看历史 / 猜你想搜，输入后看候选 */
    void setupSearchSuggestions();
    void refreshSearchSuggestions();
    void rememberSearchKeyword(const QString &keyword);

    // ── 网络小工具（与皮肤站整页 / 详情页同款逻辑） ──
    QString skinSiteBaseUrl() const;
    using JsonCb = std::function<void(bool ok, int httpStatus, const QJsonObject &root)>;
    void sendRequest(const QString &path, const QString &method, const QByteArray &contentType,
                     const QByteArray &body, JsonCb done);
    void getJson(const QString &path, JsonCb done);
    void fetchPng(const QString &url, const std::function<void(bool ok, const QByteArray &)> &done);

    QComboBox *m_sortCombo = nullptr;
    QComboBox *m_modelCombo = nullptr;
    QLabel *m_statusLabel = nullptr;
    QLineEdit *m_searchEdit = nullptr;
    SearchSuggestPopup *m_suggest = nullptr;
    QTimer *m_suggestTimer = nullptr;
    QStringList m_recentSearches;
    QScrollArea *m_scroll = nullptr;
    QWidget *m_cardHost = nullptr;
    QGridLayout *m_gridLayout = nullptr;          ///< 列表式卡片布局（竖排）
    MasonryLayout *m_masonryLayout = nullptr;     ///< 瀑布流卡片布局
    QVector<QWidget *> m_cardWidgets;             ///< 当前页已建好的卡片
    ContentViewSwitch *m_viewSwitch = nullptr;
    ContentViewSwitch::ViewMode m_viewMode = ContentViewSwitch::Masonry;
    Skin3DWidget *m_previewRenderer = nullptr;    ///< 离屏渲染 3D 预览用的隐藏控件
    QString m_previewModel;                       ///< 预览控件当前用的模型（classic / slim）
    bool m_previewUnavailable = false;            ///< 拿不到 GL 时退回头部图标
    QWidget *m_paginationBar = nullptr;
    QPushButton *m_firstButton = nullptr;
    QPushButton *m_prevButton = nullptr;
    QPushButton *m_nextButton = nullptr;
    QPushButton *m_lastButton = nullptr;
    QLabel *m_pageLabel = nullptr;

    QNetworkAccessManager *m_net = nullptr;
    QHash<QString, QByteArray> m_pngCache;   ///< 皮肤 PNG 原始字节缓存（按 URL）
    QVector<SkinLibraryItem> m_skins;
    int m_page = 1;
    int m_totalPages = 1;
    int m_total = 0;
    QString m_sort = QStringLiteral("hot");
    QString m_model;                         ///< 空 = 全部模型
    QString m_query;                         ///< 服务端关键字搜索

protected:
    /** 点皮肤卡：打开这件作品的整页详情 */
    bool eventFilter(QObject *watched, QEvent *event) override;
};
