/**
 * @file   EmbeddedBrowserWidget.cpp
 * @brief  应用内嵌浏览器控件实现（Windows 使用系统 WebView2，其余平台为空实现）
 */
#include "EmbeddedBrowserWidget.h"
#include "HorizonWebTranslate.h"
#include "utils/Safety.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QHideEvent>
#include <QMouseEvent>
#include <QPointer>
#include <QShowEvent>
#include <QStandardPaths>
#include <QTimer>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <objbase.h>

// WebView2 的 C++ 头只在这个文件里出现，避免污染其它 Qt 源码
#include "WebView2.h"

#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#endif

namespace {

QString translateText(const char *text)
{
    return QCoreApplication::translate("EmbeddedBrowserWidget", text);
}

} // namespace

#ifdef Q_OS_WIN

namespace {

/// WebView2 初始化状态：异步回调只拿它，不直接拿控件指针，控件销毁后也不会悬空。
struct Wv2State
{
    QPointer<EmbeddedBrowserWidget> widget;
    ICoreWebView2Environment *environment = nullptr;
    ICoreWebView2Controller *controller = nullptr;
    ICoreWebView2 *webview = nullptr;
    QTimer *initTimer = nullptr;
    bool ready = false;
    bool failed = false;
    bool navigationBlocked = false;
    bool downloadCancelled = false;
    std::function<QString(const QUrl &, const QString &)> downloadDirectoryProvider;
    QUrl currentUrl;
    QUrl pendingUrl;
    EventRegistrationToken navStartingToken{};
    EventRegistrationToken navCompletedToken{};
    EventRegistrationToken sourceChangedToken{};
    EventRegistrationToken titleChangedToken{};
    EventRegistrationToken newWindowToken{};
    EventRegistrationToken processFailedToken{};
    EventRegistrationToken downloadStartingToken{};

    void shutdown()
    {
        if (controller) {
            controller->Close();
            controller->Release();
            controller = nullptr;
        }
        if (webview) {
            webview->Release();
            webview = nullptr;
        }
        if (environment) {
            environment->Release();
            environment = nullptr;
        }
    }

    ~Wv2State() { shutdown(); }
};

void failInit(const std::shared_ptr<Wv2State> &state, const QString &message)
{
    if (!state || state->failed || state->ready)
        return;
    state->failed = true;
    if (state->initTimer)
        state->initTimer->stop();
    if (auto *widget = state->widget.data())
        emit widget->failed(message);
}

QString fromCoString(LPWSTR value)
{
    if (!value)
        return QString();
    const QString result = QString::fromWCharArray(value);
    CoTaskMemFree(value);
    return result;
}

QString hresultText(HRESULT hr)
{
    return QStringLiteral("0x%1").arg(static_cast<quint32>(hr), 8, 16, QLatin1Char('0'));
}

template <class TIface, class TDerived>
class Wv2ComBase : public TIface
{
public:
    explicit Wv2ComBase(const IID &iid) : m_iid(iid) {}

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppv) override
    {
        if (!ppv)
            return E_POINTER;
        if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, m_iid)) {
            *ppv = static_cast<TIface *>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override
    {
        return static_cast<ULONG>(InterlockedIncrement(&m_refs));
    }
    ULONG STDMETHODCALLTYPE Release() override
    {
        const LONG refs = InterlockedDecrement(&m_refs);
        if (refs == 0)
            delete static_cast<TDerived *>(this);
        return static_cast<ULONG>(refs);
    }

private:
    LONG m_refs = 1;
    IID m_iid;
};

class ScriptAddedHandler final
    : public Wv2ComBase<ICoreWebView2AddScriptToExecuteOnDocumentCreatedCompletedHandler,
                        ScriptAddedHandler>
{
public:
    ScriptAddedHandler()
        : Wv2ComBase(IID_ICoreWebView2AddScriptToExecuteOnDocumentCreatedCompletedHandler)
    {
    }
    HRESULT STDMETHODCALLTYPE Invoke(HRESULT, LPCWSTR) override
    {
        return S_OK;
    }
};

class EnvReadyHandler final
    : public Wv2ComBase<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler, EnvReadyHandler>
{
public:
    using Callback = std::function<void(HRESULT, ICoreWebView2Environment *)>;
    explicit EnvReadyHandler(Callback callback)
        : Wv2ComBase(IID_ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler),
          m_callback(std::move(callback))
    {
    }
    HRESULT STDMETHODCALLTYPE Invoke(HRESULT result, ICoreWebView2Environment *environment) override
    {
        if (m_callback)
            m_callback(result, environment);
        return S_OK;
    }

private:
    Callback m_callback;
};

class ControllerReadyHandler final
    : public Wv2ComBase<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler, ControllerReadyHandler>
{
public:
    using Callback = std::function<void(HRESULT, ICoreWebView2Controller *)>;
    ControllerReadyHandler(const std::shared_ptr<Wv2State> &state, Callback callback)
        : Wv2ComBase(IID_ICoreWebView2CreateCoreWebView2ControllerCompletedHandler),
          m_state(state), m_callback(std::move(callback))
    {
    }
    HRESULT STDMETHODCALLTYPE Invoke(HRESULT result, ICoreWebView2Controller *controller) override
    {
        if (m_callback)
            m_callback(result, controller);
        return S_OK;
    }

private:
    std::shared_ptr<Wv2State> m_state;
    Callback m_callback;
};

class NavigationStartingHandler final
    : public Wv2ComBase<ICoreWebView2NavigationStartingEventHandler, NavigationStartingHandler>
{
public:
    explicit NavigationStartingHandler(const std::shared_ptr<Wv2State> &state)
        : Wv2ComBase(IID_ICoreWebView2NavigationStartingEventHandler), m_state(state)
    {
    }
    HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2 *,
                                     ICoreWebView2NavigationStartingEventArgs *args) override
    {
        if (!m_state || !args)
            return S_OK;
        EmbeddedBrowserWidget *widget = m_state->widget.data();
        if (!widget)
            return S_OK;

        LPWSTR uri = nullptr;
        args->get_Uri(&uri);
        const QString urlText = fromCoString(uri);
        const QUrl url(urlText);
        m_state->currentUrl = url;
        m_state->navigationBlocked = false;
        emit widget->navigationStarting(url);
        if (m_state->navigationBlocked)
            args->put_Cancel(TRUE);
        return S_OK;
    }

private:
    std::shared_ptr<Wv2State> m_state;
};

class NavigationCompletedHandler final
    : public Wv2ComBase<ICoreWebView2NavigationCompletedEventHandler, NavigationCompletedHandler>
{
public:
    explicit NavigationCompletedHandler(const std::shared_ptr<Wv2State> &state)
        : Wv2ComBase(IID_ICoreWebView2NavigationCompletedEventHandler), m_state(state)
    {
    }
    HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2 *sender,
                                     ICoreWebView2NavigationCompletedEventArgs *args) override
    {
        Q_UNUSED(sender);
        if (!m_state)
            return S_OK;
        EmbeddedBrowserWidget *widget = m_state->widget.data();
        if (!widget)
            return S_OK;
        BOOL success = FALSE;
        if (args)
            args->get_IsSuccess(&success);
        if (m_state->currentUrl.isValid())
            emit widget->urlChanged(m_state->currentUrl);
        emit widget->loadFinished(success != FALSE);
        return S_OK;
    }

private:
    std::shared_ptr<Wv2State> m_state;
};

class SourceChangedHandler final : public Wv2ComBase<ICoreWebView2SourceChangedEventHandler, SourceChangedHandler>
{
public:
    explicit SourceChangedHandler(const std::shared_ptr<Wv2State> &state)
        : Wv2ComBase(IID_ICoreWebView2SourceChangedEventHandler), m_state(state)
    {
    }
    HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2 *sender,
                                     ICoreWebView2SourceChangedEventArgs *) override
    {
        if (!m_state)
            return S_OK;
        EmbeddedBrowserWidget *widget = m_state->widget.data();
        if (!widget || !sender)
            return S_OK;
        LPWSTR uri = nullptr;
        sender->get_Source(&uri);
        const QUrl url(fromCoString(uri));
        m_state->currentUrl = url;
        emit widget->urlChanged(url);
        return S_OK;
    }

private:
    std::shared_ptr<Wv2State> m_state;
};

class TitleChangedHandler final
    : public Wv2ComBase<ICoreWebView2DocumentTitleChangedEventHandler, TitleChangedHandler>
{
public:
    explicit TitleChangedHandler(const std::shared_ptr<Wv2State> &state)
        : Wv2ComBase(IID_ICoreWebView2DocumentTitleChangedEventHandler), m_state(state)
    {
    }
    HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2 *sender, IUnknown *) override
    {
        if (!m_state)
            return S_OK;
        EmbeddedBrowserWidget *widget = m_state->widget.data();
        if (!widget || !sender)
            return S_OK;
        LPWSTR title = nullptr;
        sender->get_DocumentTitle(&title);
        emit widget->titleChanged(fromCoString(title));
        return S_OK;
    }

private:
    std::shared_ptr<Wv2State> m_state;
};

class NewWindowHandler final : public Wv2ComBase<ICoreWebView2NewWindowRequestedEventHandler, NewWindowHandler>
{
public:
    explicit NewWindowHandler(const std::shared_ptr<Wv2State> &state)
        : Wv2ComBase(IID_ICoreWebView2NewWindowRequestedEventHandler), m_state(state)
    {
    }
    HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2 *sender,
                                     ICoreWebView2NewWindowRequestedEventArgs *args) override
    {
        // 登录页里的新窗口请求留在同一个内嵌浏览器里打开，别弹到外部窗口
        if (!m_state || !sender || !args)
            return S_OK;
        LPWSTR uri = nullptr;
        args->get_Uri(&uri);
        const QString urlText = fromCoString(uri);
        args->put_Handled(TRUE);
        if (!urlText.isEmpty())
            sender->Navigate(urlText.toStdWString().c_str());
        return S_OK;
    }

private:
    std::shared_ptr<Wv2State> m_state;
};

class ProcessFailedHandler final
    : public Wv2ComBase<ICoreWebView2ProcessFailedEventHandler, ProcessFailedHandler>
{
public:
    explicit ProcessFailedHandler(const std::shared_ptr<Wv2State> &state)
        : Wv2ComBase(IID_ICoreWebView2ProcessFailedEventHandler), m_state(state)
    {
    }
    HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2 *,
                                     ICoreWebView2ProcessFailedEventArgs *) override
    {
        failInit(m_state, translateText("内嵌浏览器进程异常退出，已改用系统浏览器"));
        return S_OK;
    }

private:
    std::shared_ptr<Wv2State> m_state;
};

class DownloadStateChangedHandler final
    : public Wv2ComBase<ICoreWebView2StateChangedEventHandler,
                        DownloadStateChangedHandler>
{
public:
    DownloadStateChangedHandler(EmbeddedBrowserWidget *widget, const QUrl &url,
                                const QString &fileName, const QString &filePath)
        : Wv2ComBase(IID_ICoreWebView2StateChangedEventHandler),
          m_widget(widget),
          m_url(url),
          m_fileName(fileName),
          m_filePath(filePath)
    {
    }

    HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2DownloadOperation *sender,
                                     IUnknown *) override
    {
        if (!sender || m_finished)
            return S_OK;
        COREWEBVIEW2_DOWNLOAD_STATE downloadState = COREWEBVIEW2_DOWNLOAD_STATE_IN_PROGRESS;
        if (FAILED(sender->get_State(&downloadState))
            || downloadState == COREWEBVIEW2_DOWNLOAD_STATE_IN_PROGRESS) {
            return S_OK;
        }
        m_finished = true;
        const bool ok = downloadState == COREWEBVIEW2_DOWNLOAD_STATE_COMPLETED;
        QPointer<EmbeddedBrowserWidget> widget = m_widget;
        if (!widget)
            return S_OK;
        const QUrl url = m_url;
        const QString fileName = m_fileName;
        const QString filePath = m_filePath;
        QTimer::singleShot(0, widget.data(),
                           [widget, url, fileName, filePath, ok]() {
            if (widget)
                emit widget->fileDownloadFinished(url, fileName, filePath, ok);
        });
        return S_OK;
    }

private:
    QPointer<EmbeddedBrowserWidget> m_widget;
    QUrl m_url;
    QString m_fileName;
    QString m_filePath;
    bool m_finished = false;
};

class DownloadStartingHandler final
    : public Wv2ComBase<ICoreWebView2DownloadStartingEventHandler, DownloadStartingHandler>
{
public:
    explicit DownloadStartingHandler(const std::shared_ptr<Wv2State> &state)
        : Wv2ComBase(IID_ICoreWebView2DownloadStartingEventHandler), m_state(state)
    {
    }
    HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2 *,
                                     ICoreWebView2DownloadStartingEventArgs *args) override
    {
        if (!m_state || !args)
            return S_OK;
        EmbeddedBrowserWidget *widget = m_state->widget.data();
        if (!widget)
            return S_OK;

        QString urlText;
        QString fileName;
        ICoreWebView2DownloadOperation *operation = nullptr;
        if (SUCCEEDED(args->get_DownloadOperation(&operation)) && operation) {
            LPWSTR uri = nullptr;
            if (SUCCEEDED(operation->get_Uri(&uri)))
                urlText = fromCoString(uri);
            LPWSTR resultPath = nullptr;
            if (SUCCEEDED(operation->get_ResultFilePath(&resultPath)))
                fileName = QFileInfo(fromCoString(resultPath)).fileName();
        }
        if (fileName.isEmpty())
            fileName = QFileInfo(QUrl(urlText).path()).fileName();

        m_state->downloadCancelled = false;
        emit widget->downloadRequested(QUrl(urlText), fileName);
        if (m_state->downloadCancelled) {
            args->put_Cancel(TRUE);
            if (operation)
                operation->Release();
            return S_OK;
        }

        // 调用方指定了保存目录（例如 MinecraftMaps 地图直接下到当前存档文件夹）
        QString routedTargetPath;
        if (m_state->downloadDirectoryProvider) {
            const QString directory =
                m_state->downloadDirectoryProvider(QUrl(urlText), fileName);
            if (!directory.isEmpty() && QDir().mkpath(directory)
                && !QDir(directory).absolutePath().isEmpty()) {
                const QDir targetDir(QDir(directory).absolutePath());
                QString safeName = Safety::safeFileName(fileName, QStringLiteral("download"));
                const QFileInfo info(safeName);
                const QString base = info.completeBaseName();
                const QString suffix = info.suffix();
                QString targetPath = targetDir.filePath(safeName);
                int duplicate = 1;
                while (QFileInfo::exists(targetPath)) {
                    targetPath = targetDir.filePath(
                        suffix.isEmpty()
                            ? QStringLiteral("%1 (%2)").arg(base).arg(duplicate)
                            : QStringLiteral("%1 (%2).%3").arg(base).arg(duplicate).arg(suffix));
                    ++duplicate;
                }
                args->put_ResultFilePath(targetPath.toStdWString().c_str());
                routedTargetPath = targetPath;
            }
        }

        // 接住下载结束事件，方便调用方在下载完成后处理压缩包等内容
        if (operation && !routedTargetPath.isEmpty()) {
            auto *stateHandler = new DownloadStateChangedHandler(
                widget, QUrl(urlText), QFileInfo(routedTargetPath).fileName(), routedTargetPath);
            EventRegistrationToken token{};
            operation->add_StateChanged(stateHandler, &token);
            stateHandler->Release();
        }
        if (operation)
            operation->Release();
        return S_OK;
    }

private:
    std::shared_ptr<Wv2State> m_state;
};

QString webViewUserDataDir()
{
    QString base = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (base.isEmpty())
        base = QDir::tempPath() + QStringLiteral("/BlockBox");
    base += QStringLiteral("/webview2");
    QDir().mkpath(base);
    return base;
}

void updateControllerBounds(const std::shared_ptr<Wv2State> &state)
{
    if (!state || !state->controller || !state->widget)
        return;
    const HWND hwnd = reinterpret_cast<HWND>(state->widget->winId());
    if (!hwnd)
        return;
    RECT bounds{};
    GetClientRect(hwnd, &bounds);
    state->controller->put_Bounds(bounds);
}

void navigateTo(const std::shared_ptr<Wv2State> &state, const QUrl &url)
{
    if (!url.isValid() || url.isEmpty())
        return;
    state->pendingUrl = url;
    if (!state->ready || !state->webview)
        return;
    state->pendingUrl = QUrl();
    state->currentUrl = url;
    state->webview->Navigate(url.toString().toStdWString().c_str());
}

void onControllerReady(const std::shared_ptr<Wv2State> &state, HRESULT result,
                       ICoreWebView2Controller *controller)
{
    if (!state)
        return;
    if (state->failed || !state->widget) {
        // 回调参数是借用引用，没有存下来就不动它
        return;
    }
    if (FAILED(result) || !controller) {
        failInit(state, translateText("内嵌浏览器创建失败（%1），已改用系统浏览器")
                             .arg(hresultText(result)));
        return;
    }

    state->controller = controller;
    controller->AddRef();

    if (FAILED(controller->get_CoreWebView2(&state->webview)) || !state->webview) {
        failInit(state, translateText("内嵌浏览器初始化失败，已改用系统浏览器"));
        return;
    }

    ICoreWebView2Settings *settings = nullptr;
    if (SUCCEEDED(state->webview->get_Settings(&settings)) && settings) {
        settings->put_IsScriptEnabled(TRUE);
        settings->put_AreDefaultScriptDialogsEnabled(TRUE);
        settings->put_AreDefaultContextMenusEnabled(FALSE);
        settings->put_AreDevToolsEnabled(FALSE);
        settings->put_IsStatusBarEnabled(FALSE);
        settings->put_IsZoomControlEnabled(FALSE);
        settings->Release();
    }

    // Horizon 页面的按钮、导航和菜单在网页里就显示中文；脚本只对 playhorizon.dev 生效
    const QString translateScript = horizonWebTranslateScript();
    if (!translateScript.isEmpty()) {
        const std::wstring script = translateScript.toStdWString();
        auto *scriptAdded = new ScriptAddedHandler();
        state->webview->AddScriptToExecuteOnDocumentCreated(script.c_str(), scriptAdded);
        scriptAdded->Release();
    }

    auto *navStarting = new NavigationStartingHandler(state);
    state->webview->add_NavigationStarting(navStarting, &state->navStartingToken);
    navStarting->Release();
    auto *navCompleted = new NavigationCompletedHandler(state);
    state->webview->add_NavigationCompleted(navCompleted, &state->navCompletedToken);
    navCompleted->Release();
    auto *sourceChanged = new SourceChangedHandler(state);
    state->webview->add_SourceChanged(sourceChanged, &state->sourceChangedToken);
    sourceChanged->Release();
    auto *titleChanged = new TitleChangedHandler(state);
    state->webview->add_DocumentTitleChanged(titleChanged, &state->titleChangedToken);
    titleChanged->Release();
    auto *newWindow = new NewWindowHandler(state);
    state->webview->add_NewWindowRequested(newWindow, &state->newWindowToken);
    newWindow->Release();
    auto *processFailed = new ProcessFailedHandler(state);
    state->webview->add_ProcessFailed(processFailed, &state->processFailedToken);
    processFailed->Release();

    // 下载拦截需要 WebView2 1.0.622 以上的接口；旧运行时拿不到就保持默认下载行为
    ICoreWebView2_4 *webview4 = nullptr;
    if (SUCCEEDED(state->webview->QueryInterface(IID_ICoreWebView2_4,
                                                 reinterpret_cast<void **>(&webview4)))
        && webview4) {
        auto *downloadStarting = new DownloadStartingHandler(state);
        webview4->add_DownloadStarting(downloadStarting, &state->downloadStartingToken);
        downloadStarting->Release();
        webview4->Release();
    }

    controller->put_IsVisible(TRUE);
    updateControllerBounds(state);

    state->ready = true;
    if (state->initTimer)
        state->initTimer->stop();
    if (EmbeddedBrowserWidget *widget = state->widget.data())
        emit widget->ready();

    const QUrl pending = state->pendingUrl;
    if (pending.isValid() && !pending.isEmpty())
        navigateTo(state, pending);
}

using CreateEnvFn = HRESULT(STDAPICALLTYPE *)(PCWSTR, PCWSTR,
                                              ICoreWebView2EnvironmentOptions *,
                                              ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *);
using EnvCallback = std::function<void(HRESULT, ICoreWebView2Environment *)>;

/// 整个进程只建一个 WebView2 环境（同一个用户数据目录不允许同进程建两个），
/// 所有内嵌登录控件共用它；控件销毁时各自只释放自己的控制器和 WebView。
class EnvironmentBroker
{
public:
    void request(const EnvCallback &waiter)
    {
        if (m_environment) {
            waiter(S_OK, m_environment);
            return;
        }
        m_waiters.push_back(waiter);
        if (m_creating)
            return;
        m_creating = true;

        if (!m_createEnvironment) {
            const QString loaderPath = QDir::toNativeSeparators(
                QCoreApplication::applicationDirPath() + QStringLiteral("/WebView2Loader.dll"));
            HMODULE loader = LoadLibraryW(loaderPath.toStdWString().c_str());
            if (!loader)
                loader = LoadLibraryW(L"WebView2Loader.dll");
            if (loader) {
                m_createEnvironment = reinterpret_cast<CreateEnvFn>(reinterpret_cast<void *>(
                    GetProcAddress(loader, "CreateCoreWebView2EnvironmentWithOptions")));
            }
            if (!m_createEnvironment) {
                m_creating = false;
                finish(HRESULT_FROM_WIN32(ERROR_MOD_NOT_FOUND), nullptr);
                return;
            }
        }

        const QString userDataDir = webViewUserDataDir();
        auto *handler = new EnvReadyHandler([this](HRESULT result, ICoreWebView2Environment *environment) {
            m_creating = false;
            if (SUCCEEDED(result) && environment) {
                if (!m_environment) {
                    m_environment = environment;
                    m_environment->AddRef();
                }
                result = S_OK;
            }
            finish(FAILED(result) ? result : S_OK, m_environment ? m_environment : environment);
        });
        const HRESULT hr =
            m_createEnvironment(nullptr, userDataDir.toStdWString().c_str(), nullptr, handler);
        handler->Release();
        if (FAILED(hr)) {
            m_creating = false;
            finish(hr, nullptr);
        }
    }

private:
    void finish(HRESULT result, ICoreWebView2Environment *environment)
    {
        // 先把等待者取出来再逐个回调：回调里可能又发来新的请求
        std::vector<EnvCallback> waiters;
        waiters.swap(m_waiters);
        for (auto &waiter : waiters)
            waiter(result, environment);
    }

    CreateEnvFn m_createEnvironment = nullptr;
    ICoreWebView2Environment *m_environment = nullptr;
    bool m_creating = false;
    std::vector<EnvCallback> m_waiters;
};

EnvironmentBroker &environmentBroker()
{
    // 故意不提供析构释放：进程退出时 WebView2 运行时可能已经先一步卸载
    static EnvironmentBroker *broker = new EnvironmentBroker();
    return *broker;
}

void ensureWebView2(EmbeddedBrowserWidget *widget, const std::shared_ptr<Wv2State> &state)
{
    if (!widget || !state || state->ready || state->failed)
        return;

    const HWND hwnd = reinterpret_cast<HWND>(widget->winId());
    if (!hwnd)
        return;

    // WebView2 要求调用线程初始化过 COM；Qt 主线程可能还是未初始化状态。
    // RPC_E_CHANGED_MODE（线程已是 MTA）等情况忽略即可，不在这里配对反初始化。
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    // 环境回调 / 控制器回调都可能卡住（安全软件拦截、运行时不完整等），
    // 超过时限就退回系统浏览器，别让登录窗口一直空等。
    state->initTimer = new QTimer(widget);
    state->initTimer->setSingleShot(true);
    QObject::connect(state->initTimer, &QTimer::timeout, widget, [state]() {
        failInit(state, translateText("内嵌浏览器启动超时，已改用系统浏览器"));
    });
    state->initTimer->start(12000);

    environmentBroker().request([state](HRESULT result, ICoreWebView2Environment *environment) {
        if (!state)
            return;
        if (state->failed || !state->widget)
            return;
        if (FAILED(result) || !environment) {
            failInit(state, translateText("内嵌浏览器初始化失败（%1），已改用系统浏览器")
                                 .arg(hresultText(result)));
            return;
        }
        state->environment = environment;
        environment->AddRef();
        const HWND hwnd = reinterpret_cast<HWND>(state->widget->winId());
        auto *controllerHandler = new ControllerReadyHandler(
            state, [state](HRESULT controllerResult, ICoreWebView2Controller *controller) {
                onControllerReady(state, controllerResult, controller);
            });
        const HRESULT createResult =
            environment->CreateCoreWebView2Controller(hwnd, controllerHandler);
        controllerHandler->Release();
        if (FAILED(createResult)) {
            failInit(state, translateText("内嵌浏览器创建失败（%1），已改用系统浏览器")
                                 .arg(hresultText(createResult)));
        }
    });
}

} // namespace

struct EmbeddedBrowserWidget::Impl
{
    std::shared_ptr<Wv2State> state;
};

#else // 非 Windows：没有内嵌浏览器实现

struct EmbeddedBrowserWidget::Impl
{
};

#endif // Q_OS_WIN

EmbeddedBrowserWidget::EmbeddedBrowserWidget(QWidget *parent) : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setFocusPolicy(Qt::StrongFocus);
#ifdef Q_OS_WIN
    m_impl.reset(new Impl);
    m_impl->state.reset(new Wv2State);
    m_impl->state->widget = this;
    setAttribute(Qt::WA_NativeWindow);
    setAttribute(Qt::WA_DontCreateNativeAncestors, false);
#else
    m_impl.reset(new Impl);
#endif
}

EmbeddedBrowserWidget::~EmbeddedBrowserWidget()
{
#ifdef Q_OS_WIN
    if (m_impl && m_impl->state) {
        m_impl->state->widget = nullptr;
        if (m_impl->state->initTimer)
            m_impl->state->initTimer->stop();
        m_impl->state->shutdown();
    }
#endif
}

bool EmbeddedBrowserWidget::isPlatformSupported()
{
#ifdef Q_OS_WIN
    return true;
#else
    return false;
#endif
}

bool EmbeddedBrowserWidget::isRuntimeAvailable()
{
#ifdef Q_OS_WIN
    // 先只问「装了哪个版本的 WebView2」，不真的拉起浏览器进程：
    // 运行时没装（比如 Windows 7 / 精简系统）就直接回退系统浏览器，不空等。
    using GetVersionFn = HRESULT(STDAPICALLTYPE *)(PCWSTR, LPWSTR *);
    const QString loaderPath = QDir::toNativeSeparators(
        QCoreApplication::applicationDirPath() + QStringLiteral("/WebView2Loader.dll"));
    HMODULE loader = LoadLibraryW(loaderPath.toStdWString().c_str());
    if (!loader)
        loader = LoadLibraryW(L"WebView2Loader.dll");
    if (!loader)
        return false;
    auto getVersion = reinterpret_cast<GetVersionFn>(reinterpret_cast<void *>(
        GetProcAddress(loader, "GetAvailableCoreWebView2BrowserVersionString")));
    if (!getVersion)
        return false;
    LPWSTR version = nullptr;
    const HRESULT hr = getVersion(nullptr, &version);
    if (version)
        CoTaskMemFree(version);
    return SUCCEEDED(hr);
#else
    return false;
#endif
}

void EmbeddedBrowserWidget::ensureInit()
{
#ifdef Q_OS_WIN
    if (m_initRequested || !m_impl || !m_impl->state)
        return;
    if (m_impl->state->failed)
        return;
    m_initRequested = true;
    ensureWebView2(this, m_impl->state);
#endif
}

void EmbeddedBrowserWidget::load(const QUrl &url)
{
    if (!url.isValid() || url.isEmpty())
        return;
    m_currentUrl = url;
    m_pendingUrl = url;
#ifdef Q_OS_WIN
    if (m_impl && m_impl->state) {
        navigateTo(m_impl->state, url);
        return;
    }
#endif
    emit failed(translateText("当前平台暂不支持内嵌浏览器"));
}

QUrl EmbeddedBrowserWidget::currentUrl() const
{
#ifdef Q_OS_WIN
    if (m_impl && m_impl->state && m_impl->state->currentUrl.isValid())
        return m_impl->state->currentUrl;
#endif
    return m_currentUrl;
}

void EmbeddedBrowserWidget::runJavaScript(const QString &script)
{
    if (script.isEmpty())
        return;
#ifdef Q_OS_WIN
    if (m_impl && m_impl->state && m_impl->state->ready && m_impl->state->webview)
        m_impl->state->webview->ExecuteScript(script.toStdWString().c_str(), nullptr);
#endif
}

void EmbeddedBrowserWidget::blockCurrentNavigation()
{
#ifdef Q_OS_WIN
    if (m_impl && m_impl->state)
        m_impl->state->navigationBlocked = true;
#endif
}

void EmbeddedBrowserWidget::cancelCurrentDownload()
{
#ifdef Q_OS_WIN
    if (m_impl && m_impl->state)
        m_impl->state->downloadCancelled = true;
#endif
}

void EmbeddedBrowserWidget::setDownloadDirectoryProvider(
    std::function<QString(const QUrl &url, const QString &fileName)> provider)
{
#ifdef Q_OS_WIN
    if (m_impl && m_impl->state)
        m_impl->state->downloadDirectoryProvider = std::move(provider);
#else
    Q_UNUSED(provider);
#endif
}

void EmbeddedBrowserWidget::stop()
{
#ifdef Q_OS_WIN
    if (m_impl && m_impl->state && m_impl->state->webview)
        m_impl->state->webview->Stop();
#endif
}

void EmbeddedBrowserWidget::updateBounds()
{
#ifdef Q_OS_WIN
    if (m_impl && m_impl->state)
        updateControllerBounds(m_impl->state);
#endif
}

void EmbeddedBrowserWidget::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    ensureInit();
    updateBounds();
#ifdef Q_OS_WIN
    if (m_impl && m_impl->state && m_impl->state->controller)
        m_impl->state->controller->put_IsVisible(TRUE);
#endif
}

void EmbeddedBrowserWidget::hideEvent(QHideEvent *event)
{
#ifdef Q_OS_WIN
    if (m_impl && m_impl->state && m_impl->state->controller)
        m_impl->state->controller->put_IsVisible(FALSE);
#endif
    QWidget::hideEvent(event);
}

void EmbeddedBrowserWidget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    updateBounds();
}

void EmbeddedBrowserWidget::focusInEvent(QFocusEvent *event)
{
    QWidget::focusInEvent(event);
#ifdef Q_OS_WIN
    if (m_impl && m_impl->state && m_impl->state->controller)
        m_impl->state->controller->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
#endif
}

void EmbeddedBrowserWidget::mousePressEvent(QMouseEvent *event)
{
    QWidget::mousePressEvent(event);
    setFocus(Qt::MouseFocusReason);
}
