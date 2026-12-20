/**
 * @file   EmbeddedBrowserWidget.h
 * @brief  应用内嵌浏览器控件（微软正版登录页用；Windows 走 WebView2）
 *
 * 控件本身只是一个宿主：Windows 桌面端把系统自带的 WebView2 运行时嵌进来，
 * 其它平台没有实现时 isPlatformSupported() 返回 false，调用方会退回系统浏览器。
 * 网页导航、页面脚本、初始化失败都通过信号交给上层处理。
 */
#ifndef EMBEDDEDBROWSERWIDGET_H
#define EMBEDDEDBROWSERWIDGET_H

#include <QUrl>
#include <QWidget>

#include <functional>
#include <memory>

class EmbeddedBrowserWidget : public QWidget
{
    Q_OBJECT

public:
    explicit EmbeddedBrowserWidget(QWidget *parent = nullptr);
    ~EmbeddedBrowserWidget() override;

    /// 当前平台是否支持内嵌浏览器（目前只有 Windows 桌面端）
    static bool isPlatformSupported();
    /// WebView2 运行时是否装好了（Windows）；没装时调用方直接退回系统浏览器
    static bool isRuntimeAvailable();

    /// 加载网址；内嵌浏览器还没就绪时先记下来，就绪后自动打开
    void load(const QUrl &url);
    /// 最近一次开始加载的地址
    QUrl currentUrl() const;
    /// 在页面里执行一段脚本（还没就绪时丢弃）
    void runJavaScript(const QString &script);
    /// 在 navigationStarting 槽里调用：阻止接下来这次跳转
    void blockCurrentNavigation();
    /// 在 downloadRequested 槽里调用：取消这次下载，改用方块盒子自己的流程处理
    void cancelCurrentDownload();
    /**
     * @brief 设置下载保存目录回调
     *
     * 回调收到下载地址和建议文件名，返回非空目录时，这次下载会直接保存到该目录
     * （文件名会清洗并避免重名），不再使用浏览器默认的下载位置。
     * 不设置回调或返回空字符串时保持原有下载行为。
     */
    void setDownloadDirectoryProvider(
        std::function<QString(const QUrl &url, const QString &fileName)> provider);
    void stop();

signals:
    void ready();
    /// 导航开始前发出；槽里调用 blockCurrentNavigation() 可以让这次跳转不加载
    void navigationStarting(const QUrl &url);
    void urlChanged(const QUrl &url);
    void titleChanged(const QString &title);
    /// 网页里开始下载文件；槽里调用 cancelCurrentDownload() 可以不下载而改用方块盒子的流程
    void downloadRequested(const QUrl &url, const QString &fileName);
    /// 指定了保存目录的下载已经结束；success=false 表示被中断或失败
    void fileDownloadFinished(const QUrl &url, const QString &fileName,
                              const QString &filePath, bool success);
    void loadFinished(bool ok);
    /// 内嵌浏览器初始化失败（缺少组件、运行时不可用、超时或进程异常）
    void failed(const QString &message);

protected:
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
    QUrl m_pendingUrl;
    QUrl m_currentUrl;
    bool m_initRequested = false;

    void ensureInit();
    void updateBounds();
};

#endif // EMBEDDEDBROWSERWIDGET_H
