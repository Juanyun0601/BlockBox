/**
 * @file   WebPageWindow.h
 * @brief  方块盒子自己的网页窗口（在线资源详情页打开链接用）
 *
 * 把网页放进方块盒子的窗口里看，而不是每次都切到系统浏览器：
 *  - Windows 桌面端：窗口里嵌系统自带的 WebView2 运行时；
 *  - 安卓端：在方块盒子界面上盖一层带关闭按钮的 WebView；
 *  - 其它平台：isSupported() 为 false，由调用方回退默认浏览器。
 */
#ifndef WEBPAGEWINDOW_H
#define WEBPAGEWINDOW_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QUrl>

#include <memory>

class QWidget;

class WebPageWindow : public QObject
{
    Q_OBJECT

public:
    explicit WebPageWindow(QObject *parent = nullptr);
    ~WebPageWindow() override;

    /// 当前平台能不能在方块盒子窗口里打开网页
    static bool isSupported();

    /**
     * @brief 打开窗口并加载网页
     * @param url          要打开的网页（只接受 http / https）
     * @param title        窗口标题；留空时先用域名，页面加载完换成网页标题
     * @param parentWindow 窗口挂靠的主窗口（可为空，默认用当前活动窗口）
     * @param stayHosts    留在窗口里浏览的域名（如 "mcapks.net"）；非空时点到其它域名的
     *                     链接会交给系统浏览器打开。留空表示照旧全部留在窗口里。
     * @return 是否已经开始打开内嵌窗口；false 时调用方应改用默认浏览器
     */
    bool open(const QUrl &url, const QString &title = QString(),
              QWidget *parentWindow = nullptr,
              const QStringList &stayHosts = QStringList());
    /// 程序关掉窗口（不发 closed 信号）
    void close();
    void raise();
    bool isOpen() const;
    QUrl currentUrl() const;

    /**
     * @brief 在浏览器窗口里提示资源下载状态
     *
     * 下载开始时传 busy=true 显示「正在下载…」；结束或失败时传 busy=false 显示结果，
     * text 留空则恢复默认提示。
     */
    void setDownloadStatus(const QString &text, bool busy = false);

    /**
     * @brief 把网页里发起的下载直接保存到指定目录
     *
     * 只对从 sourceHosts（含子域名）页面里点出来的下载生效；sourceHosts 留空表示
     * 窗口里的下载都保存到该目录。设置后，这类下载不再使用浏览器默认下载位置。
     */
    void setDownloadDirectory(const QString &directory,
                              const QStringList &sourceHosts = QStringList());

    /// 这个地址是不是 Horizon 注册表的资源文件（网页里点下载时要接住）
    static bool isHorizonResourceDownload(const QUrl &url, const QUrl &pageUrl = QUrl());

signals:
    /// 用户自己关掉了窗口
    void closed();
    /// 网页里点了 Horizon 资源的下载；方块盒子已经挡下浏览器下载，交给调用方装进实例
    void downloadRequested(const QUrl &url, const QString &fileName, const QUrl &pageUrl);
    /// 配置了保存目录的下载已结束（success=false 表示被中断或失败）
    void fileDownloadFinished(const QUrl &url, const QString &fileName,
                              const QString &filePath, bool success);
    /// 内嵌浏览器不可用或初始化失败；调用方应回退默认浏览器
    void failed(const QString &message);

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

#endif // WEBPAGEWINDOW_H
