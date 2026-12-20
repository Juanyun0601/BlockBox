package com.blockbox.launcher;

import android.app.Activity;
import android.content.ActivityNotFoundException;
import android.content.Context;
import android.content.Intent;
import android.graphics.Color;
import android.net.Uri;
import android.os.Handler;
import android.os.Looper;
import android.util.Log;
import android.view.View;
import android.view.ViewGroup;
import android.view.ViewParent;
import android.webkit.RenderProcessGoneDetail;
import android.webkit.WebResourceError;
import android.webkit.WebResourceRequest;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;

import java.util.Locale;

/**
 * 手机端第三方登录（微信 / QQ）的应用内拉起器。
 *
 * 启动器登录时不再把授权页交给系统浏览器：这里用一个 1×1、看不见的 WebView
 * 在当前软件里打开设备码授权地址，等页面加载完自动点页面上的「打开微信授权 /
 * 一键登录」，截住随后跳出的微信 / QQ 协议链接，直接交给系统拉起对应软件。
 * 授权结果仍由 C++ 侧的设备码轮询收尾，所以这里拉起成功后就可以销毁 WebView。
 *
 * 只接受 http(s) 授权地址；目标应用没装、页面打不开或超时（例如 QuickAuth
 * 改版导致找不到按钮）时，退回系统浏览器打开同一个授权地址，保证还能登录。
 */
public final class AuthAppBrowser {
    private static final String TAG = "BlockBoxAuth";
    private static final long FALLBACK_DELAY_MS = 10_000L;
    private static final Handler MAIN = new Handler(Looper.getMainLooper());

    private static Session sSession;

    private AuthAppBrowser() {
    }

    /**
     * 在软件内打开授权页并自动拉起微信 / QQ。
     *
     * @param context  当前 Activity（QtActivity）
     * @param url      设备码授权地址（必须为 http/https）
     * @param provider provider id：wechat 或 qq
     * @return 是否已排队开始加载；false 时调用方应回退系统浏览器
     */
    public static boolean open(Context context, String url, String provider) {
        if (!(context instanceof Activity) || url == null || provider == null) {
            return false;
        }
        final Activity activity = (Activity) context;
        final String id = provider.trim().toLowerCase(Locale.ROOT);
        if (!"wechat".equals(id) && !"qq".equals(id)) {
            return false;
        }
        final Uri uri = Uri.parse(url);
        final String scheme = uri.getScheme();
        if (!"http".equalsIgnoreCase(scheme) && !"https".equalsIgnoreCase(scheme)) {
            return false;
        }
        final String finalUrl = url;
        activity.runOnUiThread(() -> start(activity, finalUrl, id));
        return true;
    }

    private static void start(Activity activity, String url, String provider) {
        cleanup();
        final WebView webView = new WebView(activity);
        final Session session = new Session(activity, webView, provider, url);
        sSession = session;
        try {
            // 页面必须真的在画（JS 定时器和跳转才会正常跑），但只占 1×1 且几乎透明，
            // 用户看不到它，只会看到系统切到微信 / QQ。
            webView.setAlpha(0.01f);
            webView.setBackgroundColor(Color.TRANSPARENT);
            webView.setClickable(false);
            webView.setFocusable(false);
            webView.setFocusableInTouchMode(false);

            final WebSettings settings = webView.getSettings();
            settings.setJavaScriptEnabled(true);
            settings.setDomStorageEnabled(true);
            settings.setDatabaseEnabled(true);
            settings.setAllowFileAccess(false);
            settings.setAllowContentAccess(false);
            settings.setSupportMultipleWindows(false);
            settings.setJavaScriptCanOpenWindowsAutomatically(false);
            settings.setMediaPlaybackRequiresUserGesture(true);
            settings.setCacheMode(WebSettings.LOAD_NO_CACHE);
            if (android.os.Build.VERSION.SDK_INT >= android.os.Build.VERSION_CODES.LOLLIPOP) {
                settings.setMixedContentMode(WebSettings.MIXED_CONTENT_NEVER_ALLOW);
            }

            webView.setWebViewClient(new WebViewClient() {
                @Override
                public boolean shouldOverrideUrlLoading(WebView view, WebResourceRequest request) {
                    return handleNavigation(session, request != null ? request.getUrl() : null);
                }

                @Override
                @SuppressWarnings("deprecation")
                public boolean shouldOverrideUrlLoading(WebView view, String navigationUrl) {
                    return handleNavigation(session, navigationUrl == null ? null : Uri.parse(navigationUrl));
                }

                @Override
                public void onPageFinished(WebView view, String loadedUrl) {
                    if (sSession == session && !session.finished) {
                        injectAutoClick(view);
                    }
                }

                @Override
                public void onReceivedError(WebView view, WebResourceRequest request, WebResourceError error) {
                    if (request != null && request.isForMainFrame()) {
                        Log.w(TAG, "auth page failed to load: "
                                + (error != null ? error.getDescription() : "unknown"));
                        if (sSession == session) {
                            fallbackToBrowser(session);
                        }
                    }
                }

                @Override
                public boolean onRenderProcessGone(WebView view, RenderProcessGoneDetail detail) {
                    Log.w(TAG, "auth webview renderer gone, didCrash="
                            + (detail != null ? detail.didCrash() : false));
                    if (sSession == session) {
                        fallbackToBrowser(session);
                    }
                    return true;
                }
            });

            activity.addContentView(webView, new ViewGroup.LayoutParams(1, 1));
            webView.loadUrl(url);
            MAIN.postDelayed(session.fallback, FALLBACK_DELAY_MS);
        } catch (Throwable error) {
            Log.w(TAG, "in-app auth webview failed, falling back to browser", error);
            fallbackToBrowser(session);
        }
    }

    /** 页面里要点的按钮：微信一键授权页是 #auth-btn，QQ 一键登录页是 #onekey。 */
    private static void injectAutoClick(WebView view) {
        final String script =
                "(function(){"
                + "if(window.__bbAuthAutoClicking)return;"
                + "window.__bbAuthAutoClicking=true;"
                + "var tries=0,clicks=0,last=0;"
                + "function visible(el){"
                + "  if(!el||el.disabled)return false;"
                + "  var r=el.getBoundingClientRect();"
                + "  var st=window.getComputedStyle(el);"
                + "  return st&&st.display!=='none'&&st.visibility!=='hidden'&&(r.width>0||r.height>0);"
                + "}"
                + "function findButton(){"
                + "  var direct=document.getElementById('auth-btn')||document.getElementById('onekey');"
                + "  if(direct)return direct;"
                + "  var nodes=document.querySelectorAll('button,a,[role=button],.weui-btn');"
                + "  for(var i=0;i<nodes.length;i++){"
                + "    var text=(nodes[i].textContent||'').replace(/\\s+/g,'');"
                + "    if(text.indexOf('打开微信授权')>=0||text.indexOf('拉起微信')>=0||text.indexOf('一键登录')>=0)return nodes[i];"
                + "  }"
                + "  return null;"
                + "}"
                + "var timer=setInterval(function(){"
                + "  var button=findButton();"
                + "  if(!visible(button)){"
                + "    if(++tries>60)clearInterval(timer);"
                + "    return;"
                + "  }"
                + "  var now=Date.now();"
                + "  if(now-last<1200)return;"
                + "  last=now;clicks++;"
                // QQ 在安卓上给「一键登录」绑的是 touchstart，只补一个 click() 点不动
                + "  try{button.dispatchEvent(new Event('touchstart',{bubbles:true,cancelable:true}));}catch(e){}"
                + "  try{button.dispatchEvent(new Event('touchend',{bubbles:true,cancelable:true}));}catch(e){}"
                + "  try{button.click();}catch(e){}"
                + "  if(clicks>=6)clearInterval(timer);"
                + "},300);"
                + "})();";
        view.evaluateJavascript(script, null);
    }

    private static boolean handleNavigation(Session session, Uri uri) {
        if (session == null || session.finished || uri == null || uri.getScheme() == null) {
            return false;
        }
        final String scheme = uri.getScheme().toLowerCase(Locale.ROOT);
        final boolean target;
        if ("wechat".equals(session.provider)) {
            target = "weixin".equals(scheme) || "wxopensdk".equals(scheme) || scheme.startsWith("wx");
        } else {
            target = "wtloginmqq".equals(scheme) || scheme.startsWith("mqq")
                    || "qq".equals(scheme) || scheme.startsWith("tencent");
        }
        if (!target) {
            return false;
        }
        Log.i(TAG, "target scheme intercepted: " + scheme);
        launchTarget(session, uri);
        return true;
    }

    private static void launchTarget(Session session, Uri uri) {
        if (session.finished) {
            return;
        }
        session.finished = true;
        MAIN.removeCallbacks(session.fallback);
        // 先发 Intent 再把 WebView 收走：在 shouldOverrideUrlLoading 回调里同步
        // destroy 正在导航的 WebView，会让渲染进程报崩溃（这台机器上实测会闪一下）。
        final boolean started = startExternalView(session.activity, uri);
        if (!started) {
            openInBrowser(session);
        }
        MAIN.postDelayed(() -> cleanup(session), 500L);
    }

    private static boolean startExternalView(Activity activity, Uri uri) {
        // 浏览器拉起 App 一般带 BROWSABLE；先按浏览器的方式试，个别页面
        // 的 Intent Filter 没写这个分类时再退回普通 VIEW，避免无谓打不开。
        for (boolean browsable : new boolean[] {true, false}) {
            try {
                final Intent intent = new Intent(Intent.ACTION_VIEW, uri);
                if (browsable) {
                    intent.addCategory(Intent.CATEGORY_BROWSABLE);
                }
                intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
                activity.startActivity(intent);
                Log.i(TAG, "target app launched for scheme=" + uri.getScheme());
                return true;
            } catch (ActivityNotFoundException | SecurityException error) {
                Log.w(TAG, "target app launch failed (browsable=" + browsable + "): "
                        + uri.getScheme());
            } catch (Throwable error) {
                Log.w(TAG, "target app launch error: " + uri.getScheme(), error);
            }
        }
        return false;
    }

    private static void fallbackToBrowser(Session session) {
        if (session == null || session.finished) {
            return;
        }
        session.finished = true;
        MAIN.removeCallbacks(session.fallback);
        openInBrowser(session);
        MAIN.postDelayed(() -> cleanup(session), 500L);
    }

    private static void openInBrowser(Session session) {
        try {
            final Intent intent = new Intent(Intent.ACTION_VIEW, Uri.parse(session.originalUrl));
            intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            session.activity.startActivity(intent);
        } catch (Throwable error) {
            Log.w(TAG, "fallback browser failed", error);
        }
    }

    private static void cleanup() {
        if (sSession != null) {
            cleanup(sSession);
        }
    }

    private static void cleanup(Session session) {
        if (session == null) {
            return;
        }
        MAIN.removeCallbacks(session.fallback);
        if (sSession == session) {
            sSession = null;
        }
        final WebView webView = session.webView;
        if (webView == null) {
            return;
        }
        try {
            webView.setWebViewClient(new WebViewClient());
            webView.stopLoading();
        } catch (Throwable ignored) {
        }
        final ViewParent parent = webView.getParent();
        if (parent instanceof ViewGroup) {
            try {
                ((ViewGroup) parent).removeView(webView);
            } catch (Throwable ignored) {
            }
        }
        try {
            webView.destroy();
        } catch (Throwable ignored) {
        }
    }

    private static final class Session {
        final Activity activity;
        final WebView webView;
        final String provider;
        final String originalUrl;
        final Runnable fallback;
        boolean finished;

        Session(Activity activity, WebView webView, String provider, String originalUrl) {
            this.activity = activity;
            this.webView = webView;
            this.provider = provider;
            this.originalUrl = originalUrl;
            this.fallback = () -> fallbackToBrowser(this);
        }
    }
}
