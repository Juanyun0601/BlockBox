package com.blockbox.launcher;

import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.net.Uri;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.text.TextUtils;
import android.util.Log;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.ViewParent;
import android.webkit.DownloadListener;
import android.webkit.RenderProcessGoneDetail;
import android.webkit.URLUtil;
import android.webkit.WebResourceError;
import android.webkit.WebResourceRequest;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.TextView;

import org.json.JSONObject;

import java.util.Locale;

/**
 * 手机端的内嵌网页窗口。
 *
 * 两个用途共用这一层全屏 WebView：
 *  - 微软正版登录：在方块盒子的界面上盖一层带标题和「关闭」按钮的网页，
 *    验证页会自动带上设备码（otc 参数）并尝试补填，返回键先走网页后退、退到头再关窗；
 *  - 普通网页：在线资源详情页里选择「方块盒子内置窗口」打开的链接。
 *
 * 只接受 http(s) 地址；页面打不开、渲染进程崩掉或用户关窗会回调 C++ 侧
 * （登录走 BlockBoxBridge.dispatchWebLoginError / dispatchWebLoginClosed，
 *  普通网页走 dispatchWebPageError / dispatchWebPageClosed）。
 */
public final class AuthWebWindow {
    private static final String TAG = "BlockBoxAuthWeb";
    private static final Handler MAIN = new Handler(Looper.getMainLooper());
    private static Session sSession;
    private static volatile String sPageTranslateScript = "";

    private AuthWebWindow() {
    }

    /** C++ 侧设置普通网页窗口里要注入的控件中文翻译脚本。 */
    public static void setPageTranslateScript(String script) {
        sPageTranslateScript = script == null ? "" : script;
    }

    /**
     * 打开内嵌登录窗口。
     *
     * @param context      当前 Activity（QtActivity）
     * @param url          微软验证页地址（必须为 http/https）
     * @param title        标题栏文字
     * @param autoFillCode 设备码，非空时自动填入页面
     * @param hint         标题栏下方的一行说明
     * @param accentColor  标题栏底色（方块盒子当前主题色，缺省用品牌绿）
     * @return 是否已排队开始打开；false 时调用方应回退系统浏览器
     */
    public static boolean open(Context context, String url, String title,
                               String autoFillCode, String hint, String accentColor) {
        return openInternal(context, url, title, autoFillCode, hint, accentColor, true, "");
    }

    /**
     * 打开内嵌网页窗口（普通网页，不做登录补填）。
     *
     * @param context     当前 Activity（QtActivity）
     * @param url         网页地址（必须为 http/https）
     * @param title       标题栏文字
     * @param hint        标题栏下方的一行说明
     * @param accentColor 标题栏底色（方块盒子当前主题色，缺省用品牌绿）
     * @return 是否已排队开始打开；false 时调用方应回退系统浏览器
     */
    public static boolean openPage(Context context, String url, String title,
                                   String hint, String accentColor) {
        return openPage(context, url, title, hint, accentColor, "");
    }

    /**
     * 打开内嵌网页窗口（普通网页，不做登录补填）。
     *
     * @param stayHosts 逗号分隔的域名列表；非空时只把这些域名（含子域名）的链接留在
     *                  内置窗口里，其它 http(s) 链接交给系统浏览器。空字符串表示全部留在窗口里。
     */
    public static boolean openPage(Context context, String url, String title,
                                   String hint, String accentColor, String stayHosts) {
        return openInternal(context, url, title, "", hint, accentColor, false, stayHosts);
    }

    private static boolean openInternal(Context context, String url, String title,
                                        String autoFillCode, String hint, String accentColor,
                                        boolean loginMode, String stayHosts) {
        if (!(context instanceof Activity) || url == null || url.isEmpty()) {
            return false;
        }
        final Uri parsed = Uri.parse(url);
        final String scheme = parsed.getScheme();
        if (scheme == null) {
            return false;
        }
        final String lower = scheme.toLowerCase(Locale.ROOT);
        if (!"http".equals(lower) && !"https".equals(lower)) {
            return false;
        }
        final Activity activity = (Activity) context;
        final String finalUrl = url;
        final String finalTitle = title == null ? "" : title;
        final String finalCode = autoFillCode == null ? "" : autoFillCode;
        final String finalHint = hint == null ? "" : hint;
        final String finalAccent = accentColor == null ? "" : accentColor;
        final String finalStayHosts = stayHosts == null ? "" : stayHosts;
        activity.runOnUiThread(
                () -> start(activity, finalUrl, finalTitle, finalCode, finalHint, finalAccent,
                        loginMode, finalStayHosts));
        return true;
    }

    /** 程序主动关掉窗口（不回调 C++ 侧的「用户关窗」）。 */
    public static void close() {
        MAIN.post(() -> cleanup(sSession, false, null));
    }

    /** 程序主动关掉普通网页窗口；当前是登录窗口时不动它。 */
    public static void closePage() {
        MAIN.post(() -> {
            final Session session = sSession;
            if (session != null && !session.loginMode) {
                cleanup(session, false, null);
            }
        });
    }

    /**
     * 更新网页窗口顶部的提示条（下载中 / 下载完成 / 失败）。
     * 传空字符串恢复默认提示；登录窗口不受影响。
     */
    public static void setStatus(String text, boolean busy) {
        final String finalText = text == null ? "" : text;
        final boolean finalBusy = busy;
        MAIN.post(() -> {
            final Session session = sSession;
            if (session == null || session.finished || session.loginMode
                    || session.hintView == null) {
                return;
            }
            if (finalText.isEmpty()) {
                session.hintView.setText("这个网页在方块盒子内置窗口中打开");
                session.hintView.setTextColor(Color.parseColor("#5F6368"));
                session.hintView.setBackgroundColor(Color.parseColor("#F7F7F7"));
                return;
            }
            session.hintView.setText(finalText);
            session.hintView.setTextColor(Color.parseColor(finalBusy ? "#1B5E20" : "#5F6368"));
            session.hintView.setBackgroundColor(Color.parseColor(finalBusy ? "#E8F5E9" : "#F7F7F7"));
        });
    }

    /** 返回键：网页能后退就先后退，否则关窗并回调。没有内嵌网页窗口时返回 false。 */
    public static boolean handleBackPressed() {
        final Session session = sSession;
        if (session == null) {
            return false;
        }
        final WebView view = session.webView;
        if (view != null && view.canGoBack()) {
            view.goBack();
            return true;
        }
        MAIN.post(() -> {
            final Session current = sSession;
            if (current != null) {
                cleanup(current, true, null);
            }
        });
        return true;
    }

    private static void start(Activity activity, String url, String title,
                              String autoFillCode, String hint, String accentColor,
                              boolean loginMode, String stayHosts) {
        final Session previous = sSession;
        if (previous != null) {
            cleanup(previous, false, null);
        }
        Session session = null;
        try {
            int accent = Color.parseColor("#2E7D32");
            try {
                accent = Color.parseColor(accentColor);
            } catch (Throwable ignored) {
            }

            final LinearLayout root = new LinearLayout(activity);
            root.setOrientation(LinearLayout.VERTICAL);
            root.setBackgroundColor(Color.WHITE);
            root.setClickable(true);

            // 顶部栏：方块盒子当前主题色底 + 白字标题 + 圆角「关闭」胶囊
            final LinearLayout topBar = new LinearLayout(activity);
            topBar.setOrientation(LinearLayout.HORIZONTAL);
            topBar.setGravity(Gravity.CENTER_VERTICAL);
            topBar.setBackgroundColor(accent);
            topBar.setPadding(dp(activity, 18), 0, dp(activity, 10), 0);
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP) {
                topBar.setElevation(dp(activity, 2));
            }

            final TextView titleView = new TextView(activity);
            titleView.setText(title.isEmpty()
                    ? (loginMode ? "登录微软账号" : "方块盒子") : title);
            titleView.setTextColor(Color.WHITE);
            titleView.setTextSize(17);
            titleView.setTypeface(Typeface.DEFAULT_BOLD);
            titleView.setSingleLine(true);
            titleView.setEllipsize(TextUtils.TruncateAt.END);
            titleView.setGravity(Gravity.CENTER_VERTICAL);
            topBar.addView(titleView, new LinearLayout.LayoutParams(
                    0, ViewGroup.LayoutParams.MATCH_PARENT, 1f));

            final Button closeButton = new Button(activity);
            closeButton.setText("关闭");
            closeButton.setAllCaps(false);
            closeButton.setTextColor(Color.WHITE);
            closeButton.setTextSize(13);
            closeButton.setTypeface(Typeface.DEFAULT_BOLD);
            closeButton.setMinWidth(0);
            closeButton.setMinimumWidth(0);
            closeButton.setMinHeight(0);
            closeButton.setMinimumHeight(0);
            closeButton.setPadding(dp(activity, 14), 0, dp(activity, 14), 0);
            final GradientDrawable closeBg = new GradientDrawable();
            closeBg.setColor(0x33FFFFFF);
            closeBg.setCornerRadius(dp(activity, 16));
            closeButton.setBackground(closeBg);
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP) {
                closeButton.setStateListAnimator(null);
            }
            topBar.addView(closeButton, new LinearLayout.LayoutParams(
                    ViewGroup.LayoutParams.WRAP_CONTENT, dp(activity, 32)));
            root.addView(topBar, new LinearLayout.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT, dp(activity, 52)));

            TextView hintView = null;
            if (!hint.isEmpty()) {
                hintView = new TextView(activity);
                hintView.setText(hint);
                hintView.setTextColor(Color.parseColor("#5F6368"));
                hintView.setTextSize(12);
                hintView.setLineSpacing(0f, 1.15f);
                hintView.setPadding(dp(activity, 18), dp(activity, 9),
                        dp(activity, 18), dp(activity, 9));
                hintView.setBackgroundColor(Color.parseColor("#F7F7F7"));
                root.addView(hintView, new LinearLayout.LayoutParams(
                        ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));

                final View divider = new View(activity);
                divider.setBackgroundColor(Color.parseColor("#E5E5E5"));
                root.addView(divider, new LinearLayout.LayoutParams(
                        ViewGroup.LayoutParams.MATCH_PARENT, dp(activity, 1)));
            }

            final WebView webView = new WebView(activity);
            final WebSettings settings = webView.getSettings();
            settings.setJavaScriptEnabled(true);
            settings.setDomStorageEnabled(true);
            settings.setDatabaseEnabled(true);
            settings.setAllowFileAccess(false);
            settings.setAllowContentAccess(false);
            settings.setSupportMultipleWindows(false);
            settings.setJavaScriptCanOpenWindowsAutomatically(false);
            settings.setMediaPlaybackRequiresUserGesture(true);
            settings.setCacheMode(WebSettings.LOAD_DEFAULT);
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP) {
                settings.setMixedContentMode(WebSettings.MIXED_CONTENT_NEVER_ALLOW);
            }
            webView.setBackgroundColor(Color.WHITE);
            root.addView(webView, new LinearLayout.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f));

            session = new Session(activity, root, webView, url, autoFillCode, loginMode,
                    stayHosts);
            session.hintView = hintView;
            sSession = session;

            final Session current = session;
            closeButton.setOnClickListener(v -> cleanup(current, true, null));
            webView.setDownloadListener(new DownloadListener() {
                @Override
                public void onDownloadStart(String downloadUrl, String userAgent,
                                            String contentDisposition, String mimetype,
                                            long contentLength) {
                    if (sSession != current || current.finished || current.loginMode
                            || downloadUrl == null || downloadUrl.isEmpty()) {
                        return;
                    }
                    String name = URLUtil.guessFileName(
                            downloadUrl, contentDisposition, mimetype);
                    if (name == null || name.isEmpty()) {
                        name = Uri.parse(downloadUrl).getLastPathSegment();
                    }
                    try {
                        BlockBoxBridge.dispatchWebPageDownload(
                                downloadUrl, name == null ? "" : name, webView.getUrl());
                    } catch (Throwable error) {
                        Log.w(TAG, "dispatch download failed", error);
                    }
                }
            });
            webView.setWebViewClient(new WebViewClient() {
                @Override
                public boolean shouldOverrideUrlLoading(WebView view, WebResourceRequest request) {
                    if (request == null || !request.isForMainFrame()) {
                        return false;
                    }
                    return handleNavigation(current, request.getUrl());
                }

                @Override
                @SuppressWarnings("deprecation")
                public boolean shouldOverrideUrlLoading(WebView view, String navigationUrl) {
                    return handleNavigation(current, navigationUrl == null ? null : Uri.parse(navigationUrl));
                }

                @Override
                public void onPageFinished(WebView view, String loadedUrl) {
                    if (sSession == current && !current.finished
                            && !current.userCode.isEmpty()
                            && isDeviceCodePage(loadedUrl)) {
                        injectAutoFill(view, current.userCode);
                    }
                    if (sSession == current && !current.finished && !current.loginMode) {
                        final String translateScript = sPageTranslateScript;
                        if (!translateScript.isEmpty()) {
                            try {
                                view.evaluateJavascript(translateScript, null);
                            } catch (Throwable error) {
                                Log.w(TAG, "inject page translation failed", error);
                            }
                        }
                    }
                }

                @Override
                public void onReceivedError(WebView view, WebResourceRequest request,
                                            WebResourceError error) {
                    if (request != null && request.isForMainFrame()
                            && sSession == current && !current.finished) {
                        final CharSequence detail = error != null ? error.getDescription() : null;
                        cleanup(current, false,
                                (loginMode ? "登录页加载失败" : "页面加载失败")
                                        + (detail != null && detail.length() > 0
                                        ? "：" + detail : ""));
                    }
                }

                @Override
                public boolean onRenderProcessGone(WebView view, RenderProcessGoneDetail detail) {
                    if (sSession == current && !current.finished) {
                        cleanup(current, false,
                                loginMode ? "内嵌登录页进程异常退出" : "内嵌网页进程异常退出");
                    }
                    return true;
                }
            });

            activity.addContentView(root, new ViewGroup.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
            webView.loadUrl(withDeviceCode(current.url, current.userCode));
        } catch (Throwable error) {
            Log.w(TAG, loginMode ? "open embedded login failed" : "open embedded page failed", error);
            final String failure = loginMode ? "内嵌登录窗口打不开" : "内嵌网页窗口打不开";
            if (session != null) {
                cleanup(session, false, failure);
            } else {
                try {
                    if (loginMode) {
                        BlockBoxBridge.dispatchWebLoginError(failure);
                    } else {
                        BlockBoxBridge.dispatchWebPageError(failure);
                    }
                } catch (Throwable inner) {
                    Log.w(TAG, "dispatch error failed", inner);
                }
            }
        }
    }

    /**
     * 主框架跳转：非 http(s) 链接交给系统打开（例如协议唤起别的 App）；
     * 指定了 stayHosts 时，站外 http(s) 链接也交给系统浏览器（网盘、下载页在浏览器里更好用）。
     */
    private static boolean handleNavigation(Session session, Uri uri) {
        if (session == null || session.finished || uri == null) {
            return false;
        }
        final String scheme = uri.getScheme();
        if (scheme == null) {
            return false;
        }
        final String lower = scheme.toLowerCase(Locale.ROOT);
        if ("http".equals(lower) || "https".equals(lower)) {
            if (TextUtils.isEmpty(session.stayHosts)
                    || isStayHost(uri.getHost(), session.stayHosts)) {
                return false;
            }
            return openExternally(session, uri);
        }
        return openExternally(session, uri);
    }

    /** stayHosts 里写的是逗号分隔的域名；同一个域名和它的子域名都算留在内置窗口里。 */
    private static boolean isStayHost(String host, String stayHosts) {
        if (host == null || host.isEmpty() || TextUtils.isEmpty(stayHosts)) {
            return false;
        }
        final String lowerHost = host.toLowerCase(Locale.ROOT);
        for (String item : stayHosts.split(",")) {
            final String pattern = item.trim().toLowerCase(Locale.ROOT);
            if (pattern.isEmpty()) {
                continue;
            }
            if (lowerHost.equals(pattern) || lowerHost.endsWith("." + pattern)) {
                return true;
            }
        }
        return false;
    }

    private static boolean openExternally(Session session, Uri uri) {
        try {
            final Intent intent = new Intent(Intent.ACTION_VIEW, uri);
            intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            session.activity.startActivity(intent);
            return true;
        } catch (Throwable error) {
            Log.w(TAG, "cannot open external link", error);
            return true;
        }
    }

    private static void cleanup(final Session session, final boolean fromUser, final String error) {
        if (session == null) {
            return;
        }
        if (session.finished) {
            return;
        }
        session.finished = true;
        if (sSession == session) {
            sSession = null;
        }
        // 拆视图放到下一帧：页面报错 / 渲染进程崩掉时还在 WebView 回调里，
        // 当场 destroy 正在干活的 WebView 会让宿主跟着闪退。
        MAIN.post(() -> teardown(session, fromUser, error));
    }

    private static void teardown(Session session, boolean fromUser, String error) {
        try {
            final WebView webView = session.webView;
            webView.stopLoading();
            webView.setWebViewClient(new WebViewClient());
            final ViewParent webParent = webView.getParent();
            if (webParent instanceof ViewGroup) {
                ((ViewGroup) webParent).removeView(webView);
            }
            webView.destroy();
        } catch (Throwable ignored) {
        }
        try {
            final ViewParent rootParent = session.root.getParent();
            if (rootParent instanceof ViewGroup) {
                ((ViewGroup) rootParent).removeView(session.root);
            }
        } catch (Throwable ignored) {
        }
        try {
            if (error != null) {
                if (session.loginMode) {
                    BlockBoxBridge.dispatchWebLoginError(error);
                } else {
                    BlockBoxBridge.dispatchWebPageError(error);
                }
            } else if (fromUser) {
                if (session.loginMode) {
                    BlockBoxBridge.dispatchWebLoginClosed();
                } else {
                    BlockBoxBridge.dispatchWebPageClosed();
                }
            }
        } catch (Throwable failure) {
            Log.w(TAG, "notify native side failed", failure);
        }
    }

    private static boolean isDeviceCodePage(String url) {
        if (url == null || url.isEmpty()) {
            return false;
        }
        final Uri uri = Uri.parse(url);
        final String host = uri.getHost();
        final String path = uri.getPath();
        if (host == null || path == null) {
            return false;
        }
        final String lowerHost = host.toLowerCase(Locale.ROOT);
        final String lowerPath = path.toLowerCase(Locale.ROOT);
        if (("www.microsoft.com".equals(lowerHost) || "microsoft.com".equals(lowerHost))
                && ("/link".equals(lowerPath) || lowerPath.startsWith("/devicelogin"))) {
            return true;
        }
        if ("login.live.com".equals(lowerHost) && lowerPath.contains("remoteconnect")) {
            return true;
        }
        return lowerHost.endsWith("microsoftonline.com") && lowerPath.contains("deviceauth");
    }

    private static String withDeviceCode(String url, String userCode) {
        if (userCode == null || userCode.isEmpty() || !isDeviceCodePage(url)) {
            return url;
        }
        final Uri uri = Uri.parse(url);
        if (!TextUtils.isEmpty(uri.getQueryParameter("otc"))) {
            return url;
        }
        return uri.buildUpon().appendQueryParameter("otc", userCode).build().toString();
    }

    /** 验证页不认 otc 参数时的兜底：自动把设备码填进页面并点下一步。 */
    private static void injectAutoFill(WebView view, String userCode) {
        final String literal = JSONObject.quote(userCode);
        final String script =
                "(function(){"
                + "var code=" + literal + ";"
                + "if(window.__bbLoginCodeFilled)return;"
                + "function vis(el){if(!el||el.disabled||el.readOnly)return false;"
                + "var st=window.getComputedStyle(el);"
                + "if(!st||st.display==='none'||st.visibility==='hidden')return false;"
                + "var r=el.getBoundingClientRect();return r.width>0&&r.height>0;}"
                + "function fill(){var list=document.querySelectorAll('input');"
                + "for(var i=0;i<list.length;i++){var el=list[i];"
                + "var t=(el.type||'text').toLowerCase();"
                + "if(t!=='text'&&t!=='tel'&&t!=='search')continue;"
                + "if(!vis(el))continue;"
                + "var meta=((el.getAttribute('aria-label')||'')+' '+(el.placeholder||'')+' '+(el.name||'')+' '+(el.id||'')).toLowerCase();"
                + "if(meta.indexOf('email')>=0||meta.indexOf('phone')>=0||meta.indexOf('password')>=0"
                + "||meta.indexOf('邮件')>=0||meta.indexOf('电话')>=0||meta.indexOf('密码')>=0)"
                + "continue;"
                + "var proto=el.tagName==='TEXTAREA'?window.HTMLTextAreaElement.prototype:window.HTMLInputElement.prototype;"
                + "var setter=Object.getOwnPropertyDescriptor(proto,'value');"
                + "if(!setter||!setter.set)continue;"
                + "setter.set.call(el,code);"
                + "el.dispatchEvent(new Event('input',{bubbles:true}));"
                + "el.dispatchEvent(new Event('change',{bubbles:true}));"
                + "window.__bbLoginCodeFilled=true;"
                + "setTimeout(function(){var btn=document.querySelector('#idSIButton9,button[type=submit],input[type=submit]');"
                + "if(btn&&vis(btn))btn.click();},350);return true;}return false;}"
                + "fill();var n=0;var timer=setInterval(function(){"
                + "if(window.__bbLoginCodeFilled||++n>30)clearInterval(timer);else fill();},400);"
                + "})();";
        view.evaluateJavascript(script, null);
    }

    private static int dp(Context context, int value) {
        return Math.round(value * context.getResources().getDisplayMetrics().density);
    }

    private static final class Session {
        final Activity activity;
        final LinearLayout root;
        final WebView webView;
        final String url;
        final String userCode;
        final boolean loginMode;
        final String stayHosts;
        TextView hintView;
        boolean finished;

        Session(Activity activity, LinearLayout root, WebView webView,
                String url, String userCode, boolean loginMode, String stayHosts) {
            this.activity = activity;
            this.root = root;
            this.webView = webView;
            this.url = url;
            this.userCode = userCode;
            this.loginMode = loginMode;
            this.stayHosts = stayHosts == null ? "" : stayHosts;
        }
    }
}
