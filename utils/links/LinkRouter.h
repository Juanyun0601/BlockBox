#ifndef LINKROUTER_H
#define LINKROUTER_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QUrl>

#include <functional>

#include "utils/content/ContentData.h"
#include "utils/mod/ModData.h"

class QTextBrowser;
class QWidget;
class WebPageWindow;

/**
 * @brief 「点了一个链接」的统一入口
 *
 * 详情页（帖子正文、资源描述、相关链接、房间简介…）里点到的链接都先过这里：
 *   · 方块盒子自己的链接：blockbox:// 一键加入、论坛帖子 / 板块 —— 留在软件里打开；
 *   · CurseForge / Modrinth 资源页链接 —— 反查成软件自己的资源详情页再打开；
 *   · 其它链接 —— 照旧交给系统浏览器。
 *
 * 资源链接反查要走一次网络（CurseForge 得把项目页的 slug 换成数字 id，
 * Modrinth 用 slug 取一次项目信息），拿不到就退回浏览器，不会把链接吞掉。
 *
 * 页面只需要调 open()，具体「打开哪个页面」由 MainWindow 注册的 Handlers 决定，
 * 页面本身不依赖主窗口。在线资源详情页会传 OpenMode::Ask：点网页链接时先问用户
 * 用方块盒子内置窗口还是默认浏览器打开。
 */
class LinkRouter : public QObject
{
    Q_OBJECT

public:
    /** 链接归类结果 */
    enum class Kind
    {
        External,      ///< 站外链接：交给系统浏览器
        ForumThread,   ///< 论坛帖子：thread.html?id=
        ForumBoard,    ///< 论坛板块：board.html?slug=
        CurseForge,    ///< CurseForge 资源页
        Modrinth,      ///< Modrinth 资源页
        BlockBoxJoin   ///< blockbox:// 一键加入
    };

    struct Target
    {
        Kind kind = Kind::External;
        QUrl url;                 ///< 原始链接（反查失败时用它兜底开浏览器）
        QString slug;             ///< 资源页最后一段（CF / Modrinth 的 slug）
        QString contentTypeKey;   ///< mod / modpack / resourcepack / shader / datapack / world
        int threadId = 0;
        QString boardSlug;
        QString boardName;
    };

    /** 打开网页链接时的方式 */
    enum class OpenMode
    {
        Direct,   ///< 按默认规则直接打开（资源页留在软件内，其它走系统浏览器）
        Ask       ///< 先问用户用方块盒子内置窗口还是默认浏览器打开
    };

    /** 由主窗口注册：把「打开某个页面」的具体动作交回主窗口 */
    struct Handlers
    {
        std::function<void(int threadId)> openForumThread;
        std::function<void(const QString &slug, const QString &boardName)> openForumBoard;
        std::function<void(const QString &url)> handleJoinLink;
        std::function<void(const ModInfo &info, ContentType type)> openContentDetail;
        /** 内置网页窗口里点了 Horizon 资源的下载：交给主窗口装进当前实例 */
        std::function<void(const QUrl &url, const QString &fileName, const QUrl &pageUrl,
                           const QString &kindKey)>
            handleHorizonDownload;
    };

    static LinkRouter *instance();

    /** 只看链接本身，不发请求：给调用方判断「这条链接值不值得自己接」 */
    static Target classify(const QUrl &url);

    /**
     * @brief 给正文渲染控件接上智能链接
     *
     * QTextBrowser 默认把外链直接甩给系统浏览器，接上以后点链接会先过 open()。
     * 论坛正文控件（ForumPostBrowser）有自己的折叠 / 图片逻辑，不要用它替换。
     */
    static void wireTextBrowser(QTextBrowser *browser, OpenMode mode = OpenMode::Direct);

    void setHandlers(const Handlers &handlers);

    /**
     * @brief 打开一条链接
     * @param url     要打开的链接
     * @param context 触发点击的控件（只用来决定提示挂在哪个窗口上，可为空）
     * @param mode    打开方式；Ask 时网页链接会先弹窗询问
     */
    void open(const QUrl &url, QWidget *context = nullptr,
              OpenMode mode = OpenMode::Direct);

    /**
     * @brief 直接用方块盒子内置网页窗口打开一个网页（不弹选择）
     *
     * 在线资源列表里 Horizon 来源的项目页走这里；窗口里点下载会走
     * Handlers::handleHorizonDownload。返回 false 时调用方应回退系统浏览器。
     *
     * @param stayHosts 留在内置窗口里浏览的域名（如 "mcapks.net"）；非空时页面里点到
     *                  其它域名的链接会交给系统浏览器打开。留空表示照旧全部留在窗口里。
     */
    bool openInAppWindow(const QUrl &url, const QString &title = QString(),
                         QWidget *context = nullptr,
                         const QString &kindKey = QString(),
                         const QStringList &stayHosts = QStringList());

    /** 在内置网页窗口底部显示下载状态（没有打开内置窗口时什么也不做） */
    void setWebPageDownloadStatus(const QString &text, bool busy = false);

private:
    explicit LinkRouter(QObject *parent = nullptr);

    /** 弹窗询问后的选择 */
    enum class OpenChoice
    {
        Cancelled,
        InApp,
        Browser
    };

    OpenChoice askWhereToOpen(const QUrl &url, QWidget *context);
    void openInWebWindow(const QUrl &url, QWidget *context);
    void openInBrowser(const QUrl &url);
    /** 左下角提示：拿不到合适的窗口就不弹，避免提示飘到屏幕左上角 */
    void notify(QWidget *context, const QString &text);
    void openContent(const ModInfo &info, const QString &contentTypeKey,
                     const QUrl &fallback, QWidget *context);
    void resolveCurseForge(const Target &target, QWidget *context);
    void resolveModrinth(const Target &target, QWidget *context);

    Handlers m_handlers;
    WebPageWindow *m_pageWindow = nullptr;
    /** 列表里点开项目页时记下的内容类型，下载 .zip 这类分不清的资源时用 */
    QString m_pageKindKey;
    QUrl m_pageUrl;
};

#endif // LINKROUTER_H
