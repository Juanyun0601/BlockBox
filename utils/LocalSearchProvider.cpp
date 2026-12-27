#include "LocalSearchProvider.h"

#include <algorithm>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>

#include "utils/ChatBookmarkStore.h"
#include "utils/DownloadTaskManager.h"
#include "utils/ForumChatService.h"
#include "utils/ServersDatIO.h"
#include "utils/SettingsManager.h"
#include "utils/bedrock/BedrockInstanceManager.h"
#include "utils/horizon/HorizonInstanceManager.h"
#include "utils/plugin/PluginManager.h"
#include "utils/search/SearchMatch.h"

namespace {

/** 内容分组结果条数上限：即时本地结果贵在准不在全 */
constexpr int kMaxFeatures = 10;
constexpr int kMaxInstances = 8;
constexpr int kMaxInstanceContent = 14;
constexpr int kMaxContentPerDir = 4;
constexpr int kMaxServers = 8;
constexpr int kMaxFavorites = 6;
constexpr int kMaxPlugins = 6;
constexpr int kMaxTasks = 6;
constexpr int kMaxFriends = 8;
constexpr int kMaxChatBookmarks = 6;
constexpr int kMaxLibraryDocs = 8;
constexpr int kMaxMods = 12;
constexpr int kMaxUsers = 8;
constexpr int kMaxSettingsRows = 6;
constexpr int kMaxOtherWorlds = 8;

/** 大小格式化：与任务卡片同一观感 */
QString formatBytes(qint64 bytes)
{
    if (bytes < 0)
        return QString();
    if (bytes < 1024)
        return QObject::tr("%1 B").arg(bytes);
    if (bytes < 1024 * 1024)
        return QObject::tr("%1 KB").arg(qRound(bytes / 1024.0));
    if (bytes < 1024 * 1024 * 1024)
        return QString::number(bytes / 1024.0 / 1024.0, 'f', 1) + QStringLiteral(" MB");
    return QString::number(bytes / 1024.0 / 1024.0 / 1024.0, 'f', 2) + QStringLiteral(" GB");
}

/** 单行简介：去掉换行与连续空白，过长时截断 */
QString singleLine(const QString &text, int maxChars = 120)
{
    const QString out = text.simplified();
    if (out.length() > maxChars)
        return out.left(maxChars) + QStringLiteral("…");
    return out;
}

/** 正文片段：优先从命中的关键词附近截，让用户一眼看到为什么搜到它 */
QString snippetAround(const QString &text, const QStringList &terms, int maxChars = 100)
{
    const QString flat = text.simplified();
    if (flat.length() <= maxChars)
        return flat;

    int at = -1;
    for (const QString &term : terms) {
        const int found = flat.indexOf(term, 0, Qt::CaseInsensitive);
        if (found >= 0 && (at < 0 || found < at))
            at = found;
    }
    if (at < 0)
        return flat.left(maxChars) + QStringLiteral("…");

    int start = qMax(0, at - maxChars / 3);
    if (start + maxChars >= flat.length())
        start = qMax(0, flat.length() - maxChars);
    QString out = flat.mid(start, maxChars);
    if (start > 0)
        out.prepend(QStringLiteral("…"));
    if (start + maxChars < flat.length())
        out.append(QStringLiteral("…"));
    return out;
}

/** 功能入口定义：标题 + 别名 + 跳转标识 */
struct FeatureEntry
{
    const char *title;
    const char *aliases;   ///< 空格分隔的别名（含拼音缩写/英文）
    const char *featureId;
    const char *kindLabel; // 功能 / 资源 / 更多…
};

/** 设置页签定义：settingsTabId 取 SettingsPage::SettingsTabId 的枚举值 */
struct SettingsFeatureEntry
{
    const char *title;
    const char *aliases;
    int settingsTabId;
    bool javaOnly;         ///< 基岩版模式没有的 Java 专属设置
};

/** 实例管理页的子页入口：childIndex 与侧边栏子导航顺序一致 */
struct InstanceChildEntry
{
    const char *title;
    const char *aliases;
    int childIndex;
};

const FeatureEntry kFeatureEntries[] = {
    // Rust 版入口：搜「rust / horizon」时把它的各个页面也带出来
    {QT_TR_NOOP("Rust 版首页"), "rust rust版 horizon 锈 俄罗斯版 rust版首页 控制台 rustbbage", "rust_overview", QT_TR_NOOP("Rust")},
    {QT_TR_NOOP("Rust 版本与更新"), "rust 版本 更新 运行时 horizon 准备资源 rustbbgx", "rust_builds", QT_TR_NOOP("Rust")},
    {QT_TR_NOOP("Rust 实例管理"), "rust 实例 实例列表 horizon 新建实例 rustslgl", "rust_instances", QT_TR_NOOP("Rust")},
    {QT_TR_NOOP("Rust 账号与登录"), "rust 账号 登录 微软 horizon 正版 rustzhdl", "rust_account", QT_TR_NOOP("Rust")},
    {QT_TR_NOOP("Rust 日志与诊断"), "rust 日志 崩溃 诊断 horizon 报错 rustrzyzd", "rust_logs", QT_TR_NOOP("Rust")},
    {QT_TR_NOOP("Rust 存档与内容"), "rust 存档 备份 资源包 数据包 模组 horizon rustcdynr", "rust_content", QT_TR_NOOP("Rust")},
    {QT_TR_NOOP("Rust 实例设置"), "rust 实例设置 图标 改名 启动参数 服务器 自动备份 horizon rustslsz", "rust_settings", QT_TR_NOOP("Rust")},
    // 启动游戏单独生成（需要动态可点），这里不重复列
    {QT_TR_NOOP("切换实例"), "切换实例 选择实例 实例列表 实例 qhsl xzsl", "instance_select", QT_TR_NOOP("实例")},
    {QT_TR_NOOP("实例管理"), "实例管理 管理实例 概览 instance slgl", "instance_manage", QT_TR_NOOP("实例")},
    {QT_TR_NOOP("安装新实例"), "安装新实例 安装 新实例 装游戏 下载游戏 azxsl anzhuang", "install_instance", QT_TR_NOOP("资源")},
    {QT_TR_NOOP("下载模组"), "下载模组 模组 mods mod mod xzmz xiazaimozu", "mod_download", QT_TR_NOOP("资源")},
    {QT_TR_NOOP("下载整合包"), "下载整合包 整合包 整合包下载 modpack xzzhb", "modpack_download", QT_TR_NOOP("资源")},
    {QT_TR_NOOP("导入整合包"), "导入整合包 导入 整合包导入 import drzhb", "modpack_import", QT_TR_NOOP("资源")},
    {QT_TR_NOOP("下载资源包"), "下载资源包 资源包 材质 texture resourcepack xzzyb", "resourcepack_download", QT_TR_NOOP("资源")},
    {QT_TR_NOOP("下载光影包"), "下载光影包 光影 光影包 shader shaders 光追 xzgyb", "shader_download", QT_TR_NOOP("资源")},
    {QT_TR_NOOP("下载数据包"), "下载数据包 数据包 datapack datapacks xzsjb", "datapack_download", QT_TR_NOOP("资源")},
    {QT_TR_NOOP("下载地图"), "下载地图 地图 世界 world 存档下载 xzdt", "world_download", QT_TR_NOOP("资源")},
    {QT_TR_NOOP("皮肤库"), "皮肤库 皮肤 皮肤社区 skin skins pfk", "skin_library", QT_TR_NOOP("资源")},
    {QT_TR_NOOP("投影分享"), "投影分享 投影 蓝图 schematic schematics 建筑分享 tyfx", "schematic_list", QT_TR_NOOP("资源")},
    {QT_TR_NOOP("插件广场"), "插件广场 插件下载 插件市场 plugin plugins cjgc", "plugin_market", QT_TR_NOOP("资源")},
    {QT_TR_NOOP("任务列表"), "任务列表 任务 下载任务 task tasks rwlb", "task_list", QT_TR_NOOP("功能")},
    {QT_TR_NOOP("AI 助手"), "ai 助手 人工智能 聊天 gpt deepseek 大模型", "ai_chat", QT_TR_NOOP("功能")},
    {QT_TR_NOOP("皮肤编辑器"), "皮肤编辑器 编辑皮肤 皮肤制作 pfbjq", "skin_editor", QT_TR_NOOP("功能")},
    {QT_TR_NOOP("种子地图"), "种子地图 种子 seed seeds zzdt", "seed_map", QT_TR_NOOP("功能")},
    {QT_TR_NOOP("投影编辑器"), "投影编辑器 投影 编辑投影 tybjq", "projection_editor", QT_TR_NOOP("功能")},
    {QT_TR_NOOP("方块图书馆"), "方块图书馆 图书馆 百科 wiki 文档 教程 fktsg", "library", QT_TR_NOOP("更多")},
    {QT_TR_NOOP("方块皮肤站"), "方块皮肤站 皮肤站 皮肤站 fkp fkpfz", "skin_station", QT_TR_NOOP("更多")},
    {QT_TR_NOOP("文件传输"), "文件传输 传输 局域网 互传 wjcs", "lan_transfer", QT_TR_NOOP("更多")},
    {QT_TR_NOOP("多线程下载"), "多线程下载 多线程 直链 dxcxz", "multi_thread_download", QT_TR_NOOP("更多")},
    {QT_TR_NOOP("内存优化"), "内存优化 内存 优化 卡顿 调优 ncyh", "memory_optimize", QT_TR_NOOP("更多")},
    {QT_TR_NOOP("迁移向导"), "迁移向导 迁移 启动器导入 换电脑 qydx", "migration", QT_TR_NOOP("更多")},
    {QT_TR_NOOP("新手引导"), "新手引导 新手 引导 教程 入门 xsyd", "onboarding", QT_TR_NOOP("更多")},
    {QT_TR_NOOP("年度报告"), "年度报告 游玩统计 时长 统计 报告 回忆 annual nbdg", "annual_report", QT_TR_NOOP("更多")},
    {QT_TR_NOOP("资讯动态"), "资讯 新闻 动态 公告 news zxdt", "news", QT_TR_NOOP("社区")},
    {QT_TR_NOOP("社区论坛"), "社区论坛 论坛 社区 帖子 板块 forum sqlt", "forum", QT_TR_NOOP("社区")},
    {QT_TR_NOOP("意见反馈"), "意见反馈 反馈 bug 建议 报错 fk", "feedback", QT_TR_NOOP("社区")},
    {QT_TR_NOOP("发布中心"), "发布中心 发布 投稿 上传 fbzx", "publish", QT_TR_NOOP("社区")},
    {QT_TR_NOOP("账户管理"), "账户管理 账号 账户 登录 注册 皮肤头像 account zhgl", "account", QT_TR_NOOP("功能")},
};

const SettingsFeatureEntry kSettingsEntries[] = {
    // 编号 = SettingsPage::SettingsTabId 的枚举值（见 pages/SettingsPage.h），
    // 顺序与设置子导航的「启动器 / 游戏 / AI / 更多」分组一致
    {QT_TR_NOOP("常规"), "常规 常规设置 基础设置 语言 检查更新 启动 关闭 cg cgsz", 0, false},
    {QT_TR_NOOP("样式"), "样式 界面设置 界面 外观 主题 主题色 深色 浅色 壁纸 字体 动画 毛玻璃 ys jmsz", 1, false},
    {QT_TR_NOOP("操作设置"), "操作设置 触屏 电脑触屏 电脑控件 触控 手柄 摇杆 视角 czsz", 2, false},
    {QT_TR_NOOP("按键绑定"), "按键绑定 按键 快捷键 热键 组合键 ajbd", 3, false},
    {QT_TR_NOOP("高级"), "高级 高级设置 代理 镜像源 诊断 网络 下载源 缓存 日志 gjsz", 4, true},
    {QT_TR_NOOP("全局游戏"), "全局游戏 全局游戏设置 游戏设置 游戏参数 分辨率 全屏 窗口 qjyx qjyxsz", 5, false},
    {QT_TR_NOOP("实例"), "实例 实例设置 内存 显存 jvm 参数 slslsz", 7, true},
    {QT_TR_NOOP("Java"), "java java管理 java路径 内存 运行时 jdk jre javagl", 8, true},
    {QT_TR_NOOP("图形层"), "图形层 渲染层 画面优化 图形层包 txtc", 9, true},
    {QT_TR_NOOP("AI 常规"), "ai助手设置 ai设置 ai常规 模型 api 密钥 温度 思考 aisz aicg", 10, false},
    {QT_TR_NOOP("AI 服务商"), "ai服务商 服务商 提供商 api 密钥 地址 model provider aifws", 11, false},
    {QT_TR_NOOP("AI MCP"), "ai mcp mcp服务器 插件 dsh zcode 浏览器扩展 aimcp", 12, false},
    {QT_TR_NOOP("投影编辑器设置"), "投影编辑器设置 投影设置 快捷键 tysz", 13, true},
    {QT_TR_NOOP("系统信息"), "系统信息 电脑配置 配置 硬件 显卡 处理器 xtxx", 14, false},
    {QT_TR_NOOP("关于"), "关于 版本 更新 about 开源 许可 gy", 15, false},
};

/** 实例管理页子导航索引（与主窗口侧边栏顺序一致） */
const InstanceChildEntry kInstanceChildEntries[] = {
    {QT_TR_NOOP("实例设置"), "实例设置 内存分配 启动参数 jvm slsz", 1},
    {QT_TR_NOOP("实例存档"), "实例存档 世界 存档列表 slcd", 5},
    {QT_TR_NOOP("实例服务器"), "实例服务器 本地开服 开服 联机端口 slfwq", 6},
    {QT_TR_NOOP("实例投影"), "实例投影 蓝图 投影列表 slty", 7},
    {QT_TR_NOOP("实例截图"), "实例截图 截图 jt", 8},
    {QT_TR_NOOP("实例录像"), "实例录像 回放 录像 lx", 9},
    {QT_TR_NOOP("实例模组"), "实例模组 本地模组 slmz", 10},
    {QT_TR_NOOP("实例资源包"), "实例资源包 材质包 slyzb", 11},
    {QT_TR_NOOP("实例光影包"), "实例光影包 光影 slgyb", 12},
    {QT_TR_NOOP("实例数据包"), "实例数据包 数据包 slsjb", 13},
    {QT_TR_NOOP("实例日志"), "实例日志 日志 崩溃 报错 latest.log slider slrz", 14},
};constexpr int kSaveChildNav = 5;
constexpr int kServerChildNav = 6;
constexpr int kSchematicChildNav = 7;
constexpr int kScreenshotChildNav = 8;
constexpr int kRecordingChildNav = 9;
constexpr int kResourcePackChildNav = 11;
constexpr int kShaderPackChildNav = 12;
constexpr int kDataPackChildNav = 13;
constexpr int kLogChildNav = 14;

/** 各数据源的字段拼装 + 打分，统一在一处，方便新增来源时照着写 */
int scoreHit(const QStringList &terms, const QStringList &titles, const QStringList &aliases,
             const QStringList &summaries, const QStringList &chips = QStringList())
{
    QVector<SearchMatch::Field> fields;
    for (const QString &text : titles)
        fields.append(SearchMatch::Field(text, SearchMatch::kWeightTitle));
    for (const QString &text : aliases)
        fields.append(SearchMatch::Field(text, SearchMatch::kWeightAlias));
    for (const QString &text : chips)
        fields.append(SearchMatch::Field(text, SearchMatch::kWeightChip));
    for (const QString &text : summaries)
        fields.append(SearchMatch::Field(text, SearchMatch::kWeightSummary));

    const SearchMatch::Result result = SearchMatch::score(terms, fields);
    return result.matched ? result.score : -1;
}

} // namespace

LocalSearchProvider::LocalSearchProvider(QObject *parent)
    : QObject(parent)
    , m_modScanner(new ModScanner(this))
{
    connect(m_modScanner, &ModScanner::scanCompleted, this, [this](const LocalModList &list) {
        m_modsScanInFlight = false;
        m_modsCache = list.mods;
        m_modsCachePath = m_instancePath;
        m_modsCacheStamp = QFileInfo(m_instancePath + QStringLiteral("/mods")).lastModified();
        if (!m_pendingModsKeyword.isEmpty())
            emit modsFound(filterMods(m_pendingModsKeyword));
    });
    connect(m_modScanner, &ModScanner::scanFailed, this, [this](const QString &) {
        m_modsScanInFlight = false;
    });
}

void LocalSearchProvider::setInstanceContext(const QString &instancePath, bool bedrockEdition)
{
    if (m_instancePath != instancePath) {
        m_modsCache.clear();
        m_modsCachePath.clear();
        m_modsCacheStamp = QDateTime();
        m_dirCache.clear();
    }
    m_instancePath = instancePath;
    m_bedrockEdition = bedrockEdition;
}

void LocalSearchProvider::setLibraryCachePath(const QString &path)
{
    if (m_libraryCachePath == path)
        return;
    m_libraryCachePath = path;
    // 换了数据目录（换账号 / 迁移）时旧索引作废
    m_libraryStamp = -1;
    m_libraryDocs.clear();
}

void LocalSearchProvider::setSettingsRows(const QVector<SettingsRowHit> &rows)
{
    m_settingsRows = rows;
}

QVector<LocalSearchHit> LocalSearchProvider::search(const QString &keyword)
{
    QVector<LocalSearchHit> out;
    if (keyword.isEmpty())
        return out;

    const QStringList terms = SearchMatch::splitTerms(keyword);
    if (terms.isEmpty())
        return out;

    collectFeatures(keyword, out);
    collectInstances(keyword, out);
    collectInstanceContent(keyword, out);
    collectOtherWorlds(keyword, out);
    collectServers(keyword, out);
    collectFavorites(keyword, out);
    collectPlugins(keyword, out);
    collectTasks(keyword, out);
    collectChatBookmarks(keyword, out);
    collectLibraryDocs(keyword, out);
    collectSettingsRows(keyword, out);

    // 同一分区里按得分排序：搜索页会把每条结果塞进它所属的分区
    std::stable_sort(out.begin(), out.end(),
                     [](const LocalSearchHit &a, const LocalSearchHit &b) {
                         if (a.score != b.score)
                             return a.score > b.score;
                         return a.title.size() < b.title.size();
                     });
    return out;
}

// ── 功能入口与设置 ─────────────────────────────────────────────────────────

void LocalSearchProvider::collectFeatures(const QString &kw, QVector<LocalSearchHit> &out)
{
    const QStringList terms = SearchMatch::splitTerms(kw);
    if (terms.isEmpty())
        return;

    // 「启动游戏」放在最前：搜「启动」时第一顺位可直接开游戏
    const int launchScore = scoreHit(terms, {QObject::tr("启动游戏")},
                                     {QStringLiteral("启动 launch play 开始游戏 进入游戏 打开游戏 qdyx")},
                                     {});
    if (launchScore > 0) {
        LocalSearchHit hit;
        hit.action = LocalSearchHit::LaunchGame;
        hit.score = launchScore + 1000;   // 直接开游戏的入口永远排最前
        hit.title = QObject::tr("启动游戏");
        hit.summary = m_instancePath.isEmpty()
                          ? QObject::tr("启动当前选择的实例")
                          : QObject::tr("启动：%1").arg(QFileInfo(m_instancePath).fileName());
        hit.kindLabel = QObject::tr("功能");
        out.append(hit);
    }

    int added = 0;
    for (const FeatureEntry &entry : kFeatureEntries) {
        if (added >= kMaxFeatures)
            break;

        const QString title = QObject::tr(entry.title);
        const QString aliases = QString::fromUtf8(entry.aliases);
        const int score = scoreHit(terms, {title}, {aliases}, {}, {});
        if (score < 0)
            continue;

        LocalSearchHit hit;
        hit.action = LocalSearchHit::Feature;
        hit.score = score;
        hit.title = title;
        hit.kindLabel = QObject::tr(entry.kindLabel);
        hit.featureId = QString::fromUtf8(entry.featureId);
        hit.summary = QObject::tr("跳转到「%1」").arg(hit.title);
        out.append(hit);
        ++added;
    }

    for (const SettingsFeatureEntry &entry : kSettingsEntries) {
        if (added >= kMaxFeatures)
            break;
        if (entry.javaOnly && m_bedrockEdition)
            continue;

        const QString title = QObject::tr(entry.title);
        const int score = scoreHit(terms, {title}, {QString::fromUtf8(entry.aliases)},
                                   {QObject::tr("设置")});
        if (score < 0)
            continue;

        LocalSearchHit hit;
        hit.action = LocalSearchHit::Feature;
        hit.score = score;
        hit.title = title;
        hit.kindLabel = QObject::tr("设置");
        hit.featureId = QStringLiteral("settings_tab");
        hit.settingsTabId = entry.settingsTabId;
        hit.summary = QObject::tr("打开设置中的「%1」").arg(hit.title);
        out.append(hit);
        ++added;
    }

    for (const InstanceChildEntry &entry : kInstanceChildEntries) {
        if (added >= kMaxFeatures)
            break;

        const QString title = QObject::tr(entry.title);
        const int score = scoreHit(terms, {title}, {QString::fromUtf8(entry.aliases)},
                                   {QObject::tr("实例管理")});
        if (score < 0)
            continue;

        LocalSearchHit hit;
        hit.action = LocalSearchHit::Feature;
        hit.score = score;
        hit.title = title;
        hit.kindLabel = QObject::tr("实例");
        hit.featureId = QStringLiteral("instance_child");
        hit.childNavIndex = entry.childIndex;
        hit.summary = QObject::tr("打开实例管理里的「%1」").arg(title);
        out.append(hit);
        ++added;
    }
}

// ── 本地实例 ──────────────────────────────────────────────────────────────

void LocalSearchProvider::collectInstances(const QString &kw, QVector<LocalSearchHit> &out)
{
    const QStringList terms = SearchMatch::splitTerms(kw);
    if (terms.isEmpty())
        return;

    // Java 实例：与实例选择页同规则（versions/<名称>/<名称>.json 即实例）
    int added = 0;
    const QString currentName = m_instancePath.isEmpty()
                                    ? QString()
                                    : QFileInfo(m_instancePath).fileName();
    SettingsManager *settings = SettingsManager::instance();
    const QList<InstanceFolderInfo> folders = settings->getInstanceFolders();

    for (const InstanceFolderInfo &folder : folders) {
        if (added >= kMaxInstances)
            break;
        QDir versionsDir(folder.path + QStringLiteral("/versions"));
        if (!versionsDir.exists())
            continue;
        const QFileInfoList entries =
            versionsDir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QFileInfo &entry : entries) {
            if (added >= kMaxInstances)
                break;
            const QString dirName = entry.fileName();
            if (dirName.startsWith(QLatin1Char('.')))
                continue;
            if (!QFile::exists(entry.absoluteFilePath() + QLatin1Char('/') + dirName
                               + QStringLiteral(".json")))
                continue;

            const QString absPath = QDir(entry.absoluteFilePath()).absolutePath();
            const QString customName =
                settings->getProperty(QStringLiteral("instance/") + absPath
                                      + QStringLiteral("/displayName")).toString();
            const QString displayName = customName.isEmpty() ? dirName : customName;

            // 只用名称匹配：实例目录路径会把「D」「minecraft」这类词全命中，纯噪音
            const int score = scoreHit(terms, {displayName}, {dirName}, {});
            if (score < 0)
                continue;

            // 命中后才读版本 JSON 拿游戏版本 / 加载器，避免没必要的文件 IO
            QFile jsonFile(entry.absoluteFilePath() + QLatin1Char('/') + dirName
                           + QStringLiteral(".json"));
            QString version = dirName;
            QString loader;
            if (jsonFile.open(QIODevice::ReadOnly)) {
                const QJsonDocument doc = QJsonDocument::fromJson(jsonFile.readAll());
                const QJsonObject root = doc.object();
                const QString inherits = root.value(QStringLiteral("inheritsFrom")).toString();
                const QString clientVersion =
                    root.value(QStringLiteral("clientVersion")).toString();
                const QString id = root.value(QStringLiteral("id")).toString();
                if (!inherits.isEmpty())
                    version = inherits;
                else if (!clientVersion.isEmpty())
                    version = clientVersion;
                else if (!id.isEmpty())
                    version = id;

                const QString mainClass = root.value(QStringLiteral("mainClass")).toString().toLower();
                if (mainClass.contains(QLatin1String("fabric")))
                    loader = QStringLiteral("Fabric");
                else if (mainClass.contains(QLatin1String("quilt")))
                    loader = QStringLiteral("Quilt");
                else if (mainClass.contains(QLatin1String("neoforge")))
                    loader = QStringLiteral("NeoForge");
                else if (mainClass.contains(QLatin1String("forge")))
                    loader = QStringLiteral("Forge");
                if (loader.isEmpty()) {
                    const QJsonArray libs =
                        root.value(QStringLiteral("libraries")).toArray();
                    for (const QJsonValue &lib : libs) {
                        const QString coords =
                            lib.toObject().value(QStringLiteral("name")).toString().toLower();
                        if (coords.contains(QLatin1String("net.fabricmc:fabric-loader"))) {
                            loader = QStringLiteral("Fabric");
                            break;
                        }
                        if (coords.contains(QLatin1String("org.quiltmc:quilt-loader"))) {
                            loader = QStringLiteral("Quilt");
                            break;
                        }
                        if (coords.contains(QLatin1String("net.neoforged"))) {
                            loader = QStringLiteral("NeoForge");
                            break;
                        }
                        if (coords.contains(QLatin1String("net.minecraftforge"))) {
                            loader = QStringLiteral("Forge");
                            break;
                        }
                    }
                }
            }
            if (loader.isEmpty())
                loader = QObject::tr("原版");

            LocalSearchHit hit;
            hit.action = LocalSearchHit::JavaInstance;
            hit.score = score;
            hit.title = displayName;
            hit.summary = customName.isEmpty() ? QString() : dirName;
            hit.kindLabel = QObject::tr("实例");
            hit.payload = absPath;
            hit.chips << version << loader;
            if (currentName == dirName)
                hit.chips << QObject::tr("当前");
            out.append(hit);
            ++added;
        }
    }

    // 基岩版实例
    BedrockInstanceManager *bedrockMgr = BedrockInstanceManager::instance();
    bedrockMgr->ensureInitialized();
    const QString activeId = bedrockMgr->activeInstanceId();
    const QVector<BedrockInstance> bedrockInstances = bedrockMgr->instances();
    int bedrockAdded = 0;
    for (const BedrockInstance &inst : bedrockInstances) {
        if (bedrockAdded >= kMaxInstances)
            break;
        const int score = scoreHit(terms, {inst.name}, {}, {}, {inst.version});
        if (score < 0)
            continue;
        LocalSearchHit hit;
        hit.action = LocalSearchHit::BedrockInstance;
        hit.score = score;
        hit.title = inst.name;
        hit.kindLabel = QObject::tr("实例");
        hit.chips << QObject::tr("基岩版") << inst.version;
        if (inst.id == activeId)
            hit.chips << QObject::tr("当前");
        out.append(hit);
        ++bedrockAdded;
    }

    // Rust 版实例
    HorizonInstanceManager *rustMgr = HorizonInstanceManager::instance();
    const QString rustActiveId = rustMgr->activeInstanceId();
    const QVector<HorizonInstance> rustInstances = rustMgr->instances();
    int rustAdded = 0;
    for (const HorizonInstance &inst : rustInstances) {
        if (rustAdded >= kMaxInstances)
            break;
        const int score = scoreHit(terms, {inst.name}, {}, {}, {inst.tag});
        if (score < 0)
            continue;
        LocalSearchHit hit;
        hit.action = LocalSearchHit::RustInstance;
        hit.score = score;
        hit.title = inst.name;
        hit.kindLabel = QObject::tr("Rust 实例");
        hit.payload = inst.id;
        hit.chips << QObject::tr("Rust 版");
        if (!inst.tag.isEmpty())
            hit.chips << inst.tag;
        if (inst.id == rustActiveId)
            hit.chips << QObject::tr("当前");
        out.append(hit);
        ++rustAdded;
    }
}

// ── 实例内容：存档 / 资源包 / 光影包 / 截图 / 录像 / 数据包 / 投影 ──────────

void LocalSearchProvider::collectInstanceContent(const QString &kw,
                                                 QVector<LocalSearchHit> &out)
{
    if (m_instancePath.isEmpty())
        return;

    const QStringList terms = SearchMatch::splitTerms(kw);
    if (terms.isEmpty())
        return;

    struct ContentDir
    {
        const char *subdir;
        const char *kindLabel;
        int childNav;
        bool worldDirs;   ///< 只有带 level.dat 的目录才算存档
    };
    const ContentDir kDirs[] = {
        {"saves", QT_TR_NOOP("存档"), kSaveChildNav, true},
        {"resourcepacks", QT_TR_NOOP("资源包"), kResourcePackChildNav, false},
        {"shaderpacks", QT_TR_NOOP("光影包"), kShaderPackChildNav, false},
        {"screenshots", QT_TR_NOOP("截图"), kScreenshotChildNav, false},
        {"replay_recordings", QT_TR_NOOP("录像"), kRecordingChildNav, false},
        {"flashback/replays", QT_TR_NOOP("录像"), kRecordingChildNav, false},
        {"datapacks", QT_TR_NOOP("数据包"), kDataPackChildNav, false},
        {"schematics", QT_TR_NOOP("投影"), kSchematicChildNav, false},
        // 日志与崩溃报告：出问题时直接搜文件名就能到日志页
        {"logs", QT_TR_NOOP("日志"), kLogChildNav, false},
        {"crash-reports", QT_TR_NOOP("崩溃报告"), kLogChildNav, false},
    };

    int added = 0;
    for (const ContentDir &dir : kDirs) {
        if (added >= kMaxInstanceContent)
            break;
        const QString dirPath = m_instancePath + QLatin1Char('/') + QString::fromUtf8(dir.subdir);
        const QList<QFileInfo> entries = cachedEntries(dirPath);
        if (entries.isEmpty())
            continue;

        int dirAdded = 0;
        for (const QFileInfo &entry : entries) {
            if (added >= kMaxInstanceContent || dirAdded >= kMaxContentPerDir)
                break;
            const QString name = entry.fileName();
            if (name.startsWith(QLatin1Char('.')))
                continue;
            if (dir.worldDirs && entry.isDir()
                && !QFile::exists(entry.absoluteFilePath() + QStringLiteral("/level.dat")))
                continue;   // 存档目录必须有 level.dat 才算世界
            if (dir.childNav == kScreenshotChildNav && entry.isDir())
                continue;   // 截图只有文件

            // 资源包 / 光影包跳过「.disabled」后缀的停用项名尾
            QString display = name;
            if (display.endsWith(QStringLiteral(".disabled"), Qt::CaseInsensitive))
                display.chop(9);

            const int score = scoreHit(terms, {display}, {name},
                                       {}, {QObject::tr(dir.kindLabel)});
            if (score < 0)
                continue;

            LocalSearchHit hit;
            hit.action = LocalSearchHit::InstanceContent;
            hit.score = score;
            hit.title = display;
            hit.kindLabel = QObject::tr(dir.kindLabel);
            hit.payload = m_instancePath;
            hit.childNavIndex = dir.childNav;
            if (entry.isDir())
                hit.chips << QObject::tr("文件夹");
            else
                hit.chips << formatBytes(entry.size());
            const QDateTime modified = entry.lastModified();
            if (modified.isValid())
                hit.chips << modified.toString(QStringLiteral("yyyy-MM-dd"));
            if (name.endsWith(QStringLiteral(".disabled"), Qt::CaseInsensitive))
                hit.chips << QObject::tr("已停用");
            out.append(hit);
            ++added;
            ++dirAdded;
        }
    }
}

// ── 服务器列表（启动器清单 + 游戏内多人列表） ─────────────────────────────

void LocalSearchProvider::collectServers(const QString &kw, QVector<LocalSearchHit> &out)
{
    if (m_instancePath.isEmpty())
        return;

    const QStringList terms = SearchMatch::splitTerms(kw);
    if (terms.isEmpty())
        return;

    struct ServerItem
    {
        QString name;
        QString host;
        quint16 port = 25565;
        QString description;
    };
    QVector<ServerItem> servers;
    QHash<QString, int> indexByKey;
    const auto keyOf = [](const QString &host, quint16 port) {
        return ServersDatIO::addressKey(host, port);
    };

    // 1) 启动器自维护清单（带描述）
    QFile jsonFile(m_instancePath + QStringLiteral("/servers.json"));
    if (jsonFile.open(QIODevice::ReadOnly)) {
        const QJsonArray array = QJsonDocument::fromJson(jsonFile.readAll()).array();
        for (const QJsonValue &value : array) {
            const QJsonObject object = value.toObject();
            ServerItem item;
            item.name = object.value(QStringLiteral("name")).toString();
            item.host = object.value(QStringLiteral("address")).toString().trimmed();
            item.port = static_cast<quint16>(object.value(QStringLiteral("port")).toInt(25565));
            item.description = object.value(QStringLiteral("description")).toString();
            if (item.host.isEmpty())
                continue;
            indexByKey.insert(keyOf(item.host, item.port), servers.size());
            servers.append(item);
        }
    }

    // 2) 游戏内多人列表 servers.dat（多个候选位置都要看，随版本隔离开关变化）
    for (const QString &datPath : ServersDatIO::candidatePaths(m_instancePath)) {
        const QList<ServersDatIO::Entry> gameServers = ServersDatIO::read(datPath);
        for (const ServersDatIO::Entry &game : gameServers) {
            const QString key = keyOf(game.host, game.port);
            if (indexByKey.contains(key)) {
                // 游戏内名称是权威显示名
                ServerItem &existing = servers[indexByKey.value(key)];
                if (!game.name.trimmed().isEmpty())
                    existing.name = game.name;
                continue;
            }
            ServerItem item;
            item.name = game.name;
            item.host = game.host;
            item.port = game.port;
            indexByKey.insert(key, servers.size());
            servers.append(item);
        }
    }

    int added = 0;
    for (const ServerItem &server : servers) {
        if (added >= kMaxServers)
            break;
        const QString address = server.port == 25565
                                    ? server.host
                                    : QStringLiteral("%1:%2").arg(server.host).arg(server.port);
        const QString title = server.name.trimmed().isEmpty() ? address : server.name;
        const int score = scoreHit(terms, {title}, {address, server.name},
                                   {server.description}, {QObject::tr("服务器")});
        if (score < 0)
            continue;

        LocalSearchHit hit;
        hit.action = LocalSearchHit::Server;
        hit.score = score;
        hit.title = title;
        hit.summary = singleLine(server.description);
        hit.kindLabel = QObject::tr("服务器");
        hit.payload = m_instancePath;
        hit.childNavIndex = kServerChildNav;
        hit.chips << address;
        out.append(hit);
        ++added;
    }
}

// ── 收藏夹 ────────────────────────────────────────────────────────────────

void LocalSearchProvider::collectFavorites(const QString &kw, QVector<LocalSearchHit> &out)
{
    const QStringList terms = SearchMatch::splitTerms(kw);
    if (terms.isEmpty())
        return;

    FavoritesManager *favMgr = FavoritesManager::instance();
    const QList<FavoriteFolder> folders = favMgr->folders();

    int added = 0;
    for (const FavoriteFolder &folder : folders) {
        if (added >= kMaxFavorites)
            break;
        const int folderScore = scoreHit(terms, {folder.name}, {},
                                         {QObject::tr("%1 个收藏").arg(folder.items.size())});
        if (folderScore >= 0) {
            LocalSearchHit hit;
            hit.action = LocalSearchHit::FavoriteFolder;
            hit.score = folderScore;
            hit.title = folder.name;
            hit.kindLabel = QObject::tr("收藏夹");
            hit.payload = folder.id;
            hit.summary = QObject::tr("%1 个收藏").arg(folder.items.size());
            out.append(hit);
            ++added;
        }
        for (const FavoriteItem &item : folder.items) {
            if (added >= kMaxFavorites)
                break;
            const int score = scoreHit(terms, {item.displayName()},
                                       {item.name, item.chineseName, item.englishName},
                                       {item.description}, {item.displayType(), folder.name});
            if (score < 0)
                continue;
            LocalSearchHit hit;
            hit.action = LocalSearchHit::OnlineFavorite;
            hit.score = score;
            hit.title = item.displayName();
            hit.summary = singleLine(item.description);
            hit.kindLabel = QObject::tr("收藏");
            hit.favorite = item;
            hit.chips << item.displayType() << folder.name;
            if (item.downloadCount > 0)
                hit.stat = QObject::tr("%1 下载").arg(item.downloadCount);
            out.append(hit);
            ++added;
        }
    }
}

// ── 插件 ──────────────────────────────────────────────────────────────────

void LocalSearchProvider::collectPlugins(const QString &kw, QVector<LocalSearchHit> &out)
{
    const QStringList terms = SearchMatch::splitTerms(kw);
    if (terms.isEmpty())
        return;

    const QList<PluginInfo> plugins = PluginManager::instance()->plugins();
    int added = 0;
    for (const PluginInfo &plugin : plugins) {
        if (added >= kMaxPlugins)
            break;
        const int score = scoreHit(terms, {plugin.name}, {plugin.id, plugin.tags.join(QLatin1Char(' '))},
                                   {plugin.description}, {plugin.author});
        if (score < 0)
            continue;
        LocalSearchHit hit;
        hit.action = LocalSearchHit::Plugin;
        hit.score = score;
        hit.title = plugin.name;
        hit.summary = singleLine(plugin.description);
        hit.kindLabel = QObject::tr("插件");
        hit.chips << plugin.version;
        if (!plugin.author.isEmpty())
            hit.chips << plugin.author;
        hit.chips << (PluginManager::instance()->isEnabled(plugin.id)
                          ? QObject::tr("已启用")
                          : QObject::tr("已停用"));
        out.append(hit);
        ++added;
    }
}

// ── 下载任务 ──────────────────────────────────────────────────────────────

void LocalSearchProvider::collectTasks(const QString &kw, QVector<LocalSearchHit> &out)
{
    const QStringList terms = SearchMatch::splitTerms(kw);
    if (terms.isEmpty())
        return;

    const QList<DownloadTask> tasks = DownloadTaskManager::instance()->getAllTasks();
    int added = 0;
    for (const DownloadTask &task : tasks) {
        if (added >= kMaxTasks)
            break;
        const QString typeName = taskTypeDisplayName(task.type);
        const QString subject = task.displayTitle().isEmpty() ? task.mcVersion
                                                              : task.displayTitle();
        const QString title = subject.isEmpty() ? typeName
                                                : QStringLiteral("%1 · %2").arg(typeName, subject);
        const int score = scoreHit(terms, {title}, {task.taskId, typeName},
                                   {}, {task.instanceName, task.mcVersion, task.displayStatus});
        if (score < 0)
            continue;

        LocalSearchHit hit;
        hit.action = LocalSearchHit::Task;
        hit.score = score;
        hit.title = title;
        hit.kindLabel = QObject::tr("任务");
        hit.payload = task.taskId;
        hit.stat = task.displayStatus;
        hit.chips << typeName;
        if (!task.loaders.isEmpty())
            hit.chips << task.loaders.first();
        out.append(hit);
        ++added;
    }
}

// ── 聊天收藏（本机快照） ──────────────────────────────────────────────────

void LocalSearchProvider::collectChatBookmarks(const QString &kw, QVector<LocalSearchHit> &out)
{
    const QStringList terms = SearchMatch::splitTerms(kw);
    if (terms.isEmpty())
        return;

    const QVector<ChatBookmark> marks = ChatBookmarkStore::instance()->bookmarks();
    if (marks.isEmpty())
        return;

    int added = 0;
    for (const ChatBookmark &mark : marks) {
        if (added >= kMaxChatBookmarks)
            break;
        const int score = scoreHit(terms, {mark.conversationName},
                                   {mark.senderName, mark.fileName}, {mark.body});
        if (score < 0)
            continue;

        // 会话 key 形如 f12 / g3：朋友直接开会话，群聊打开聊天面板的群列表
        int conversationId = 0;
        if (mark.conversationKey.startsWith(QLatin1Char('f'))) {
            bool ok = false;
            const int id = mark.conversationKey.mid(1).toInt(&ok);
            if (ok)
                conversationId = id;
        }

        LocalSearchHit hit;
        hit.action = LocalSearchHit::Friend;
        hit.score = score;
        hit.title = mark.conversationName.isEmpty() ? QObject::tr("聊天收藏") : mark.conversationName;
        hit.summary = singleLine(mark.body);
        hit.kindLabel = QObject::tr("聊天收藏");
        hit.userId = conversationId;
        hit.chips << mark.senderName;
        if (mark.createdAt > 0)
            hit.chips << QDateTime::fromSecsSinceEpoch(mark.createdAt)
                             .toString(QStringLiteral("yyyy-MM-dd"));
        out.append(hit);
        ++added;
    }
}

// ── 教程文档（方块图书馆本地文档包） ──────────────────────────────────────

void LocalSearchProvider::ensureLibraryIndex()
{
    if (m_libraryCachePath.isEmpty())
        return;

    const QFileInfo info(m_libraryCachePath);
    if (!info.exists()) {
        if (!m_libraryDocs.isEmpty())
            m_libraryDocs.clear();
        m_libraryStamp = -1;
        return;
    }

    const qint64 stamp = info.lastModified().toMSecsSinceEpoch() * 1000 + info.size();
    if (stamp == m_libraryStamp)
        return;
    m_libraryStamp = stamp;
    m_libraryDocs.clear();

    QFile file(m_libraryCachePath);
    if (!file.open(QIODevice::ReadOnly))
        return;

    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject())
        return;
    const QJsonObject root = doc.object();

    // 分卷 ID → 显示名（结果卡片上标「来自哪一卷」）
    QHash<QString, QString> volumeNames;
    const QJsonArray volumes = root.value(QStringLiteral("volumes")).toArray();
    for (const QJsonValue &value : volumes) {
        const QJsonObject object = value.toObject();
        const QString volumeId = object.value(QStringLiteral("id")).toString();
        if (volumeId.isEmpty())
            continue;
        QString name = object.value(QStringLiteral("short")).toString();
        if (name.isEmpty())
            name = object.value(QStringLiteral("name")).toString();
        volumeNames.insert(volumeId, name);
    }

    // 文档包自带一份「小节级」检索索引：直接用，省得在启动器里再解析 HTML
    const QJsonArray search = root.value(QStringLiteral("search")).toArray();
    for (const QJsonValue &value : search) {
        const QJsonObject object = value.toObject();
        LibraryDoc entry;
        entry.volume = object.value(QStringLiteral("v")).toString();
        entry.chapterId = object.value(QStringLiteral("ci")).toString();
        entry.anchor = object.value(QStringLiteral("i")).toString();
        entry.heading = object.value(QStringLiteral("h")).toString();
        entry.chapter = object.value(QStringLiteral("c")).toString();
        entry.text = object.value(QStringLiteral("x")).toString();
        entry.volumeName = volumeNames.value(entry.volume);
        if (entry.volume.isEmpty() || entry.heading.isEmpty())
            continue;
        m_libraryDocs.append(entry);
    }

    // 没有全文索引时退一步：至少让章节标题能搜到
    if (m_libraryDocs.isEmpty()) {
        for (const QJsonValue &value : volumes) {
            const QJsonObject object = value.toObject();
            const QString volumeId = object.value(QStringLiteral("id")).toString();
            for (const QJsonValue &chapterValue : object.value(QStringLiteral("chapters")).toArray()) {
                const QJsonObject chapter = chapterValue.toObject();
                LibraryDoc entry;
                entry.volume = volumeId;
                entry.volumeName = volumeNames.value(volumeId);
                entry.chapterId = chapter.value(QStringLiteral("id")).toString();
                entry.heading = chapter.value(QStringLiteral("title")).toString();
                entry.chapter = entry.heading;
                if (entry.chapterId.isEmpty() || entry.heading.isEmpty())
                    continue;
                m_libraryDocs.append(entry);
            }
        }
    }
}

void LocalSearchProvider::collectLibraryDocs(const QString &kw, QVector<LocalSearchHit> &out)
{
    ensureLibraryIndex();
    if (m_libraryDocs.isEmpty())
        return;

    const QStringList terms = SearchMatch::splitTerms(kw);
    if (terms.isEmpty())
        return;

    int added = 0;
    for (const LibraryDoc &doc : m_libraryDocs) {
        if (added >= kMaxLibraryDocs)
            break;
        const int score = scoreHit(terms, {doc.heading}, {doc.chapter, doc.volumeName},
                                   {doc.text});
        if (score < 0)
            continue;

        LocalSearchHit hit;
        hit.action = LocalSearchHit::LibraryDoc;
        hit.score = score;
        hit.title = doc.heading;
        hit.summary = snippetAround(doc.text, terms);
        hit.kindLabel = QObject::tr("教程");
        hit.libraryVolume = doc.volume;
        hit.libraryChapter = doc.chapterId;
        hit.libraryAnchor = doc.anchor;
        if (!doc.volumeName.isEmpty())
            hit.chips << doc.volumeName;
        if (!doc.chapter.isEmpty() && doc.chapter != doc.heading)
            hit.chips << doc.chapter;
        out.append(hit);
        ++added;
    }
}

// ── 具体设置项（设置页注入的索引） ────────────────────────────────────────

void LocalSearchProvider::collectSettingsRows(const QString &kw, QVector<LocalSearchHit> &out)
{
    if (m_settingsRows.isEmpty())
        return;

    const QStringList terms = SearchMatch::splitTerms(kw);
    if (terms.isEmpty())
        return;

    // 先按得分挑出最像的几条：设置项太多，全铺出来会把「功能与设置」分区淹掉
    QVector<QPair<int, int>> scored;   // (得分, 索引)
    scored.reserve(m_settingsRows.size());
    for (int i = 0; i < m_settingsRows.size(); ++i) {
        const SettingsRowHit &row = m_settingsRows.at(i);
        if (row.title.isEmpty())
            continue;
        QString pageName = row.pageTitle;
        // 「设置>界面设置」这种标题只留后半截当芯片
        const int sep = pageName.indexOf(QChar(u'>'));
        if (sep >= 0)
            pageName = pageName.mid(sep + 1);

        const int score = scoreHit(terms, {row.title}, {row.cardTitle},
                                   {pageName}, {});
        if (score >= 0)
            scored.append(qMakePair(score, i));
    }
    if (scored.isEmpty())
        return;

    std::stable_sort(scored.begin(), scored.end(),
                     [](const QPair<int, int> &a, const QPair<int, int> &b) {
                         return a.first > b.first;
                     });

    const int maxItems = qMin(scored.size(), kMaxSettingsRows);
    for (int k = 0; k < maxItems; ++k) {
        const SettingsRowHit &row = m_settingsRows.at(scored.at(k).second);
        QString pageName = row.pageTitle;
        const int sep = pageName.indexOf(QChar(u'>'));
        if (sep >= 0)
            pageName = pageName.mid(sep + 1);

        LocalSearchHit hit;
        hit.action = LocalSearchHit::SettingsItem;
        hit.score = scored.at(k).first;
        hit.title = row.title;
        if (!row.cardTitle.isEmpty() && !pageName.isEmpty())
            hit.summary = QObject::tr("%1 · %2").arg(pageName, row.cardTitle);
        else
            hit.summary = row.cardTitle.isEmpty() ? pageName : row.cardTitle;
        hit.kindLabel = QObject::tr("设置项");
        hit.settingsTabIndex = row.stackIndex;
        hit.settingsRowText = row.title;
        if (!pageName.isEmpty())
            hit.chips << pageName;
        out.append(hit);
    }
}

// ── 其它实例里的存档（本地所有世界都能搜到，不只看当前实例） ──────────────

void LocalSearchProvider::collectOtherWorlds(const QString &kw, QVector<LocalSearchHit> &out)
{
    const QStringList terms = SearchMatch::splitTerms(kw);
    if (terms.isEmpty())
        return;

    SettingsManager *settings = SettingsManager::instance();
    const QList<InstanceFolderInfo> folders = settings->getInstanceFolders();
    const bool isolation = settings->isVersionIsolationEnabled();
    const QString currentPath = QDir::cleanPath(m_instancePath);

    QSet<QString> seenWorlds;
    int added = 0;
    for (const InstanceFolderInfo &folder : folders) {
        if (added >= kMaxOtherWorlds)
            break;

        QDir versionsDir(folder.path + QStringLiteral("/versions"));
        if (!versionsDir.exists())
            continue;
        const QFileInfoList instances = versionsDir.entryInfoList(
            QDir::Dirs | QDir::NoDotAndDotDot);

        for (const QFileInfo &instance : instances) {
            if (added >= kMaxOtherWorlds)
                break;

            const QString instancePath = QDir::cleanPath(instance.absoluteFilePath());
            // 当前实例的存档已经由 collectInstanceContent 出过，这里只补别的实例
            if (instancePath == currentPath)
                continue;
            const QString instanceName = instance.fileName();

            // 版本隔离关闭时，游戏的存档目录其实是实例文件夹根目录
            const QString gameDir = isolation ? instancePath : QDir::cleanPath(folder.path);
            const QList<QFileInfo> worlds = cachedEntries(gameDir + QStringLiteral("/saves"));
            for (const QFileInfo &world : worlds) {
                if (added >= kMaxOtherWorlds)
                    break;
                if (!world.isDir())
                    continue;
                const QString name = world.fileName();
                if (name.startsWith(QLatin1Char('.')))
                    continue;
                if (!QFile::exists(world.absoluteFilePath() + QStringLiteral("/level.dat")))
                    continue;
                if (seenWorlds.contains(world.absoluteFilePath()))
                    continue;
                seenWorlds.insert(world.absoluteFilePath());

                const int score = scoreHit(terms, {name}, {}, {}, {QObject::tr("存档")});
                if (score < 0)
                    continue;

                LocalSearchHit hit;
                hit.action = LocalSearchHit::InstanceContent;
                hit.score = score;
                hit.title = name;
                hit.kindLabel = QObject::tr("存档");
                hit.payload = instancePath;
                hit.childNavIndex = kSaveChildNav;
                hit.summary = QObject::tr("实例：%1").arg(instanceName);
                hit.chips << instanceName;
                const QDateTime modified = world.lastModified();
                if (modified.isValid())
                    hit.chips << modified.toString(QStringLiteral("yyyy-MM-dd"));
                out.append(hit);
                ++added;
            }
        }
    }
}

// ── 好友（论坛网络请求） ──────────────────────────────────────────────────

void LocalSearchProvider::searchFriends(const QString &keyword)
{
    // 先同步在途关键词：换词后迟到的回包不能再按旧词出结果
    m_pendingFriendKeyword = keyword;
    if (keyword.isEmpty())
        return;
    if (m_friendRequestInFlight)
        return;
    m_friendRequestInFlight = true;

    ForumChatService::instance()->fetchFriends(
        [this](const ForumFriendSnapshot &snapshot) {
            m_friendRequestInFlight = false;
            collectFriends(snapshot, m_pendingFriendKeyword);
            if (!m_pendingFriendKeyword.isEmpty()) {
                // 请求期间关键词又变过：接着追最新一次
                const QString latest = m_pendingFriendKeyword;
                m_pendingFriendKeyword.clear();
                searchFriends(latest);
            }
        },
        [this](const QString &, int) {
            m_friendRequestInFlight = false;
            m_pendingFriendKeyword.clear();
        });
}

void LocalSearchProvider::searchCommunityUsers(const QString &keyword)
{
    m_pendingUserKeyword = keyword;
    if (keyword.isEmpty())
        return;
    if (m_userRequestInFlight)
        return;
    m_userRequestInFlight = true;

    ForumChatService::instance()->searchUsers(
        keyword,
        [this](const QVector<ForumFriendInfo> &users) {
            m_userRequestInFlight = false;
            const QString kw = m_pendingUserKeyword;
            const QStringList terms = SearchMatch::splitTerms(kw);
            QVector<LocalSearchHit> hits;
            int added = 0;
            for (const ForumFriendInfo &user : users) {
                if (added >= kMaxUsers)
                    break;
                const QString display = user.displayName.isEmpty() ? user.username
                                                                   : user.displayName;
                const int score = scoreHit(terms, {display}, {user.username}, {},
                                           {user.official ? QObject::tr("官方") : QString()});
                if (score < 0)
                    continue;
                LocalSearchHit hit;
                hit.action = LocalSearchHit::ForumUser;
                hit.score = score;
                hit.title = display;
                hit.summary = user.username.isEmpty() ? QString()
                                                      : QStringLiteral("@%1").arg(user.username);
                hit.kindLabel = QObject::tr("用户");
                hit.userId = user.id;
                hit.online = user.online;
                if (user.online)
                    hit.stat = QObject::tr("在线");
                hits.append(hit);
                ++added;
            }
            if (!hits.isEmpty())
                emit usersFound(kw, hits);
            // 请求期间关键词又变过：接着追最新一次
            if (m_pendingUserKeyword != kw && !m_pendingUserKeyword.isEmpty()) {
                const QString latest = m_pendingUserKeyword;
                searchCommunityUsers(latest);
            }
        },
        [this](const QString &, int) { m_userRequestInFlight = false; });
}

void LocalSearchProvider::collectFriends(const ForumFriendSnapshot &snapshot, const QString &kw)
{
    const QStringList terms = SearchMatch::splitTerms(kw);
    if (terms.isEmpty())
        return;

    QVector<LocalSearchHit> out;
    int added = 0;
    for (const ForumFriendInfo &friendInfo : snapshot.friends) {
        if (added >= kMaxFriends)
            break;
        const QString display = friendInfo.displayName.isEmpty() ? friendInfo.username
                                                                 : friendInfo.displayName;
        const int score = scoreHit(terms, {display}, {friendInfo.username},
                                   {friendInfo.lastMessageBody});
        if (score < 0)
            continue;
        LocalSearchHit hit;
        hit.action = LocalSearchHit::Friend;
        hit.score = score;
        hit.title = display;
        hit.summary = singleLine(friendInfo.lastMessageBody, 60);
        hit.kindLabel = QObject::tr("好友");
        hit.userId = friendInfo.id;
        hit.online = friendInfo.online;
        hit.stat = friendInfo.online ? QObject::tr("在线") : QString();
        out.append(hit);
        ++added;
    }
    for (const ForumGroupInfo &group : snapshot.groups) {
        if (added >= kMaxFriends)
            break;
        const int score = scoreHit(terms, {group.name}, {}, {group.lastMessageBody});
        if (score < 0)
            continue;
        LocalSearchHit hit;
        hit.action = LocalSearchHit::Friend;
        hit.score = score;
        hit.title = group.name;
        hit.summary = singleLine(group.lastMessageBody, 60);
        hit.kindLabel = QObject::tr("群聊");
        hit.userId = -group.id;   // 负数表示群聊，主窗口据此打开群会话
        hit.stat = QObject::tr("%1 人").arg(group.memberCount);
        out.append(hit);
        ++added;
    }
    if (!out.isEmpty())
        emit friendsFound(out);
}

// ── 本地模组（缓存 + 后台扫描） ───────────────────────────────────────────

void LocalSearchProvider::searchMods(const QString &keyword)
{
    // 先同步在途关键词：清空输入后迟到的扫描回包不能再按旧词出结果
    m_pendingModsKeyword = keyword;
    if (m_instancePath.isEmpty() || keyword.isEmpty())
        return;

    // 基岩版模式没有 mods 目录概念
    if (m_bedrockEdition)
        return;

    const QDateTime dirStamp =
        QFileInfo(m_instancePath + QStringLiteral("/mods")).lastModified();
    const bool cacheValid = !m_modsCachePath.isEmpty()
                            && m_modsCachePath == m_instancePath
                            && m_modsCacheStamp == dirStamp;
    if (cacheValid) {
        emit modsFound(filterMods(keyword));
        return;
    }
    if (m_modsScanInFlight) {
        return;
    }
    m_modsScanInFlight = true;
    m_modScanner->scanMods(m_instancePath);
}

QVector<LocalSearchHit> LocalSearchProvider::filterMods(const QString &kw)
{
    QVector<LocalSearchHit> out;
    const QStringList terms = SearchMatch::splitTerms(kw);
    if (terms.isEmpty())
        return out;

    int added = 0;
    for (const ModInfo &mod : m_modsCache) {
        if (added >= kMaxMods)
            break;
        const QString title = mod.chineseName.isEmpty()
                                  ? (mod.name.isEmpty() ? mod.fileName : mod.name)
                                  : mod.chineseName;
        const int score = scoreHit(terms, {title},
                                   {mod.fileName, mod.name, mod.englishName, mod.chineseName},
                                   {mod.description}, {mod.versionRange});
        if (score < 0)
            continue;
        LocalSearchHit hit;
        hit.action = LocalSearchHit::LocalMod;
        hit.score = score;
        hit.title = title;
        hit.summary = singleLine(mod.description);
        hit.kindLabel = QObject::tr("模组");
        hit.modInfo = mod;
        hit.chips << mod.fileName;
        if (!mod.versionRange.isEmpty())
            hit.chips << mod.versionRange;
        hit.chips << (mod.enabled ? QObject::tr("已启用") : QObject::tr("已停用"));
        out.append(hit);
        ++added;
    }

    std::stable_sort(out.begin(), out.end(),
                     [](const LocalSearchHit &a, const LocalSearchHit &b) {
                         return a.score > b.score;
                     });
    return out;
}

// ── 目录缓存 ──────────────────────────────────────────────────────────────

QList<QFileInfo> LocalSearchProvider::cachedEntries(const QString &dirPath)
{
    QDir dir(dirPath);
    if (!dir.exists())
        return QList<QFileInfo>();

    const QDateTime stamp = QFileInfo(dirPath).lastModified();
    const auto it = m_dirCache.constFind(dirPath);
    if (it != m_dirCache.constEnd() && it->stamp == stamp)
        return it->entries;

    DirCache cache;
    cache.stamp = stamp;
    cache.entries = dir.entryInfoList(QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot);
    const QList<QFileInfo> entries = cache.entries;
    m_dirCache.insert(dirPath, cache);
    return entries;
}
