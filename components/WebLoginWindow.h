/**
 * @file   WebLoginWindow.h
 * @brief  方块盒子自己的网页登录窗口（微软正版设备码登录用）
 *
 * 把微软登录页放进方块盒子的窗口里完成，不再把用户丢给系统浏览器：
 *  - Windows 桌面端：窗口里嵌系统自带的 WebView2 运行时；
 *  - 安卓端：在方块盒子界面上盖一层带关闭按钮的 WebView；
 *  - 其它平台：isSupported() 为 false / open() 返回 false，由调用方回退系统浏览器。
 */
#ifndef WEBLOGINWINDOW_H
#define WEBLOGINWINDOW_H

#include <QObject>
#include <QString>
#include <QUrl>

#include <memory>

class WebLoginWindow : public QObject
{
    Q_OBJECT

public:
    explicit WebLoginWindow(QObject *parent = nullptr);
    ~WebLoginWindow() override;

    /// 当前平台能不能在方块盒子窗口里打开网页
    static bool isSupported();

    /**
     * @brief 打开登录窗口并加载验证页
     * @param url      微软验证页地址（如 https://www.microsoft.com/link）
     * @param title    窗口标题
     * @param userCode 设备码；非空时自动用 otc 预填到验证页里
     * @return 是否已经开始打开内嵌窗口；false 时调用方应改用系统浏览器
     */
    bool open(const QString &url, const QString &title, const QString &userCode = QString());
    /// 程序关掉窗口（不发 closed 信号）
    void close();
    void raise();
    bool isOpen() const;
    QUrl currentUrl() const;

signals:
    /// 用户自己关掉了登录窗口
    void closed();
    /// 内嵌浏览器不可用或初始化失败；调用方应回退系统浏览器
    void failed(const QString &message);

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

/// 给微软设备码验证页带上 otc 参数（非设备码页原样返回）
QUrl webLoginVerificationUrl(const QUrl &url, const QString &userCode);
/// 这个地址是不是微软设备码输入页
bool webLoginIsDeviceCodePage(const QUrl &url);
/// 验证页不认 otc 参数时的设备码补填脚本
QString webLoginAutoFillScript(const QString &userCode);

#endif // WEBLOGINWINDOW_H
