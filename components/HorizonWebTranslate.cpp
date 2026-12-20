/**
 * @file   HorizonWebTranslate.cpp
 * @brief  方块盒子内置网页里的 Horizon 控件文字中文化脚本
 */
#include "HorizonWebTranslate.h"

QString horizonWebTranslateScript()
{
    static const QString script = QString::fromUtf8(R"BBJS((function () {
    "use strict";
    if (!/(^|\.)playhorizon\.dev$/i.test(location.hostname))
        return;
    if (window.__bbHorizonTranslateInstalled)
        return;
    window.__bbHorizonTranslateInstalled = true;

    var textEntries = {
        "About": "关于",
        "SMP": "服务器",
        "Hub": "中心",
        "Benchmarks": "性能测试",
        "Mods": "模组",
        "Releases": "版本发布",
        "Docs": "文档",
        "Players": "玩家",
        "Download": "下载",
        "Mod policy": "模组政策",
        "Make a mod": "制作模组",
        "Your mods": "我的模组",
        "Submit yours": "提交作品",
        "Every mod": "所有模组",
        "Advanced": "高级",
        "Copy": "复制",
        "Copied": "已复制",
        "Copied!": "已复制",
        "Copy code": "复制代码",
        "Copy command": "复制命令",
        "Source code": "源代码",
        "All": "全部",
        "Native mods": "原生模组",
        "Modpacks": "整合包",
        "Resource packs": "资源包",
        "Shader packs": "光影包",
        "Shader packs (shaders/ folder)": "光影包（shaders/ 文件夹）",
        "Data packs": "数据包",
        "Most downloaded": "下载最多",
        "Best rated": "评分最高",
        "Name": "名称",
        "Mark all as seen": "全部标为已读",
        "Overview": "概览",
        "Roadmap": "路线图",
        "Kanban": "看板",
        "Journal": "日志",
        "Contribute": "参与贡献",
        "People": "成员",
        "Simple": "简洁",
        "Technical": "技术",
        "Everything": "全部",
        "Game releases": "游戏版本",
        "Launcher": "启动器",
        "Nightly": "每日构建",
        "Not released yet": "尚未发布",
        "Open the issue on GitHub": "在 GitHub 上打开 Issue",
        "Search the open bugs first": "先搜索已有问题",
        "Copy for Discord": "复制到 Discord",
        "Run it again": "重新运行",
        "Play": "播放",
        "Real time": "实时",
        "Playback speed": "播放速度",
        "Render distance": "渲染距离",
        "Computer": "电脑",
        "In short": "简要",
        "Show": "显示",
        "On this page": "本页内容",
        "Docs menu": "文档菜单",
        "Next": "下一页",
        "Previous": "上一页",
        "Back": "返回",
        "Close": "关闭",
        "Open": "打开",
        "Search": "搜索",
        "Search mods": "搜索模组",
        "Search the docs": "搜索文档",
        "Clear": "清除",
        "Filter": "筛选",
        "Filters": "筛选",
        "Filter the cards": "筛选卡片",
        "Filter by title, #number or author": "按标题、#编号或作者筛选",
        "Sort": "排序",
        "Kind": "类型",
        "Order": "排序",
        "Main": "主导航",
        "Documentation": "文档",
        "Breadcrumb": "面包屑导航",
        "Next and previous pages": "上一页和下一页",
        "Categories and tags": "分类和标签",
        "Copy the install command": "复制安装命令",
        "Copy the command": "复制命令",
        "Copy the benchmark command": "复制基准测试命令",
        "About this computer's runs": "关于这台电脑的测试记录",
        "Open the menu": "打开菜单",
        "Detail": "详情",
        "Load more": "加载更多",
        "Show more": "展开更多",
        "Show less": "收起",
        "More": "更多",
        "View": "查看",
        "View more": "查看更多",
        "Install": "安装",
        "Update": "更新",
        "Remove": "移除",
        "Delete": "删除",
        "Confirm": "确认",
        "Cancel": "取消",
        "Save": "保存",
        "Apply": "应用",
        "Reset": "重置",
        "Retry": "重试",
        "Refresh": "刷新",
        "Settings": "设置",
        "Help": "帮助",
        "Sign in": "登录",
        "Log in": "登录",
        "Sign up": "注册",
        "Subscribe": "订阅",
        "Share": "分享",
        "Report": "举报",
        "Submit": "提交",
        "Continue": "继续",
        "Done": "完成",
        "Open in new tab": "在新标签页打开",
        "Browse releases": "浏览版本发布",
        "All releases on GitHub": "GitHub 上的全部版本",
        "Sign in with GitHub to rate": "用 GitHub 登录后评分",
        "Help wanted": "求助",
        "Report a bug": "反馈问题",
        "Suggest something": "提出建议",
        "Compare a computer": "对比电脑",
        "Estimate yours": "估算你的电脑",
        "Find one used on": "二手购买",
        "More in the docs": "更多文档",
        "New": "新",
        "Read more": "了解更多",
        "Learn more": "了解更多",
        "View all": "查看全部",
        "See all": "查看全部",
        "Release notes": "更新日志",
        "Download now": "立即下载",
        "Install now": "立即安装",
        "opens in a new tab": "在新标签页打开"
    };

    var attrEntries = {
        "Main": "主导航",
        "Detail": "详情"
    };

    var textMap = Object.create(null);
    var attrMap = Object.create(null);
    var key;
    for (key in textEntries) {
        if (Object.prototype.hasOwnProperty.call(textEntries, key)) {
            textMap[key.toLowerCase()] = textEntries[key];
            attrMap[key.toLowerCase()] = textEntries[key];
        }
    }
    for (key in attrEntries) {
        if (Object.prototype.hasOwnProperty.call(attrEntries, key))
            attrMap[key.toLowerCase()] = attrEntries[key];
    }

    var textPatterns = [
        [/^(\d+)x slower$/i, "慢 $1 倍"],
        [/^(\d+)x faster$/i, "快 $1 倍"],
        [/^show (\d+) more$/i, "再显示 $1 个"],
        [/^(\d+)\s*\(default\)$/i, "$1（默认）"],
        [/^(\d+)\s*\(far\)$/i, "$1（远）"],
        [/^download\s+(.+)$/i, "下载 $1"],
        [/^(\d+) new$/i, "$1 条新内容"],
        [/^(\d+)\+, (\d+) new$/i, "$1+, $2 条新内容"],
        [/^,\s*(\d+)\s+new$/i, "，$1 条新内容"],
        [/^([\d,]+)\s+views?$/i, "$1 次浏览"],
        [/^([\d,]+)\s+downloads?$/i, "$1 次下载"],
        [/^\(opens in a new tab\)$/i, "（在新标签页打开）"]
    ];

    var attrPatterns = [
        [/^search (\d+) projects$/i, "搜索 $1 个项目"],
        [/^open the (.+)$/i, "打开 $1"],
        [/^copy the (.+)$/i, "复制 $1"]
    ];

    function hasHan(text) {
        return /[\u3400-\u9fff]/.test(text);
    }

    function lookup(core, isAttr) {
        var lower = core.toLowerCase();
        if (isAttr && attrMap[lower])
            return attrMap[lower];
        if (textMap[lower])
            return textMap[lower];
        var patterns = isAttr ? attrPatterns.concat(textPatterns) : textPatterns;
        for (var i = 0; i < patterns.length; ++i) {
            if (patterns[i][0].test(core))
                return core.replace(patterns[i][0], patterns[i][1]);
        }
        return null;
    }

    function translateText(text, isAttr) {
        if (!text)
            return text;
        var leading = text.match(/^\s*/)[0];
        var trailing = text.match(/\s*$/)[0];
        var core = text.slice(leading.length, text.length - trailing.length);
        if (!core || hasHan(core))
            return text;
        var translated = lookup(core, isAttr);
        if (!translated || translated === core)
            return text;
        return leading + translated + trailing;
    }

    var CONTROL_SELECTOR = "a,button,summary,option,[role=\"button\"],[role=\"menuitem\"]," +
        "[role=\"menuitemradio\"],[role=\"menuitemcheckbox\"],[role=\"tab\"],[role=\"option\"]," +
        "input[type=\"button\"],input[type=\"submit\"],input[type=\"reset\"]";
    var SKIP_TEXT_TAGS = /^(SCRIPT|STYLE|NOSCRIPT|TEXTAREA)$/;

    // 按钮样式的链接才算控件；资源卡片这类整块 <a> 里是标题正文，不能去翻
    function isAnchorControl(el) {
        if (!el || el.nodeType !== 1)
            return false;
        if (el.closest && el.closest("nav, header, footer, [role=\"navigation\"], " +
                                      "[role=\"menu\"], [role=\"menubar\"]"))
            return true;
        var cls = typeof el.className === "string" ? el.className : "";
        return /(^|\s)(inline-flex|inline-block|btn|button)(\s|$)/i.test(cls);
    }

    function isControlElement(el) {
        if (!el || el.nodeType !== 1)
            return false;
        if (el.tagName === "A")
            return isAnchorControl(el);
        return true;
    }

    function controlAncestor(node) {
        if (!node)
            return null;
        var el = node.nodeType === 1 ? node : node.parentElement;
        if (!el || !el.closest)
            return null;
        var control = el.closest(CONTROL_SELECTOR);
        return control && isControlElement(control) ? control : null;
    }

    function translateAttributes(el) {
        if (!el || el.nodeType !== 1 || !el.getAttribute)
            return;
        var attrs = ["placeholder", "aria-label", "title"];
        for (var i = 0; i < attrs.length; ++i) {
            var name = attrs[i];
            if (!el.hasAttribute(name))
                continue;
            var value = el.getAttribute(name);
            var changed = translateText(value, true);
            if (changed !== value)
                el.setAttribute(name, changed);
        }
        if (el.tagName === "INPUT") {
            var type = (el.getAttribute("type") || "").toLowerCase();
            if (type === "button" || type === "submit" || type === "reset") {
                var val = el.getAttribute("value");
                if (val) {
                    var translated = translateText(val, false);
                    if (translated !== val)
                        el.setAttribute("value", translated);
                }
            }
        }
    }

    function isSkippedTextParent(parent) {
        if (!parent || SKIP_TEXT_TAGS.test(parent.tagName))
            return true;
        return !!(parent.closest && parent.closest("pre, code, [contenteditable=\"true\"]"));
    }

    function collectTextNodes(el) {
        var result = [];
        if (!el || !document.createTreeWalker)
            return result;
        var walker = document.createTreeWalker(el, NodeFilter.SHOW_TEXT, null);
        var node;
        while ((node = walker.nextNode())) {
            if (!node.nodeValue || !node.nodeValue.trim())
                continue;
            if (isSkippedTextParent(node.parentElement))
                continue;
            result.push(node);
        }
        return result;
    }

    function translateTextNode(node) {
        if (!node || node.nodeType !== 3 || !node.nodeValue)
            return;
        if (isSkippedTextParent(node.parentElement))
            return;
        var changed = translateText(node.nodeValue, false);
        if (changed !== node.nodeValue)
            node.nodeValue = changed;
    }

    function translateControl(el) {
        if (!el || el.nodeType !== 1 || !isControlElement(el))
            return;
        translateAttributes(el);
        if (el.tagName === "INPUT")
            return;
        var nodes = collectTextNodes(el);
        if (!nodes.length)
            return;
        var full = "";
        for (var i = 0; i < nodes.length; ++i)
            full += nodes[i].nodeValue;
        full = full.replace(/\s+/g, " ").trim();
        if (full && !hasHan(full)) {
            var fullTranslation = lookup(full, false);
            if (fullTranslation && nodes.length > 1) {
                // 标签被拆成多个文本节点（如逐词高亮、图标旁多余的 span）时，整条换掉
                nodes[0].nodeValue = fullTranslation;
                for (var k = 1; k < nodes.length; ++k)
                    nodes[k].nodeValue = "";
                return;
            }
        }
        for (var j = 0; j < nodes.length; ++j)
            translateTextNode(nodes[j]);
    }

    function scanElement(root) {
        if (!root || root.nodeType !== 1)
            return;
        translateAttributes(root);
        if (root.matches && root.matches(CONTROL_SELECTOR) && isControlElement(root))
            translateControl(root);
        if (!root.querySelectorAll)
            return;
        var controls = root.querySelectorAll(CONTROL_SELECTOR);
        for (var i = 0; i < controls.length; ++i) {
            if (isControlElement(controls[i]))
                translateControl(controls[i]);
        }
        var attrNodes = root.querySelectorAll("[placeholder],[aria-label],[title]");
        for (var j = 0; j < attrNodes.length; ++j)
            translateAttributes(attrNodes[j]);
    }

    function scanNode(root) {
        if (!root)
            return;
        if (root.nodeType === 3) {
            var control = controlAncestor(root);
            if (control)
                translateControl(control);
            return;
        }
        if (root.nodeType !== 1 && root.nodeType !== 9 && root.nodeType !== 11)
            return;
        if (root.nodeType === 1) {
            scanElement(root);
        } else if (root.querySelectorAll) {
            var controls = root.querySelectorAll(CONTROL_SELECTOR);
            for (var i = 0; i < controls.length; ++i) {
                if (isControlElement(controls[i]))
                    translateControl(controls[i]);
            }
            var attrNodes = root.querySelectorAll("[placeholder],[aria-label],[title]");
            for (var j = 0; j < attrNodes.length; ++j)
                translateAttributes(attrNodes[j]);
        }
    }

    var pendingNodes = [];
    var pendingAttrs = [];
    var flushTimer = 0;

    function scheduleFlush() {
        if (flushTimer)
            return;
        flushTimer = setTimeout(flush, 40);
    }

    function queueNode(node) {
        if (!node)
            return;
        pendingNodes.push(node);
        scheduleFlush();
    }

    function flush() {
        flushTimer = 0;
        var attrs = pendingAttrs;
        var nodes = pendingNodes;
        pendingAttrs = [];
        pendingNodes = [];
        var i;
        for (i = 0; i < attrs.length; ++i)
            translateAttributes(attrs[i]);
        for (i = 0; i < nodes.length; ++i)
            scanNode(nodes[i]);
    }

    function onMutations(records) {
        for (var i = 0; i < records.length; ++i) {
            var record = records[i];
            if (record.type === "attributes") {
                pendingAttrs.push(record.target);
                scheduleFlush();
            } else if (record.type === "characterData") {
                queueNode(record.target);
            } else if (record.type === "childList") {
                for (var j = 0; j < record.addedNodes.length; ++j)
                    queueNode(record.addedNodes[j]);
            }
        }
    }

    var started = false;
    function start() {
        if (started)
            return;
        var root = document.documentElement;
        if (!root) {
            setTimeout(start, 60);
            return;
        }
        started = true;
        if (window.MutationObserver) {
            try {
                var observer = new MutationObserver(onMutations);
                observer.observe(root, {
                    subtree: true,
                    childList: true,
                    characterData: true,
                    attributes: true,
                    attributeFilter: ["placeholder", "aria-label", "title", "value"]
                });
            } catch (e) {
            }
        }
        scanNode(root);
    }

    if (document.readyState === "complete") {
        setTimeout(start, 200);
    } else {
        window.addEventListener("load", function () {
            setTimeout(start, 250);
        });
        setTimeout(start, 1500);
    }
})();)BBJS");
    return script;
}
