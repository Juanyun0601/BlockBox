/**
 * @file   ai_chat_style_probe.cpp
 * @brief  AI 助手回答样式探针：真实升级任务 + 全部内置工具 + 完整 Markdown
 *
 * 场景：用户要把 1.21.1 Fabric 整合包升级到 1.21.4，让 AI 先做体检再给最小改动方案。
 * 运行过程会铺满内置的 32 个 Agent 工具，最终回答覆盖标题、列表、任务列表、表格、
 * 引用、代码块、行内代码、链接和分隔线。探针输出浅色 / 换主题色 / 深色三组截图，
 * 方便肉眼核对气泡、过程卡片和 Markdown 排版。
 */

#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QFontDatabase>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QThread>
#include <QVBoxLayout>
#include <QWidget>

#include <cstdio>

#define private public
#include "utils/AiMarkdownStyle.h"
#include "utils/ThemeManager.h"
#include "pages/AiChatPage.h"
#undef private

namespace
{
void pump()
{
    for (int i = 0; i < 12; ++i)
    {
        QApplication::processEvents();
    }
}

void waitMs(int ms)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < ms)
    {
        QApplication::processEvents(QEventLoop::AllEvents, 10);
        QThread::msleep(5);
    }
}

void report(const char *tag, bool ok)
{
    fprintf(stderr, "[%s] %s\n", ok ? "PASS" : "FAIL", tag);
}

QString compactJson(const QJsonObject &obj)
{
    return QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Compact));
}

QJsonObject args(std::initializer_list<QPair<QString, QJsonValue>> values)
{
    QJsonObject obj;
    for (const auto &pair : values)
    {
        obj.insert(pair.first, pair.second);
    }
    return obj;
}

AgentToolCall makeTool(const QString &name, const QJsonObject &arguments,
                       const QString &summary, const QString &result,
                       qint64 durationMs, bool success = true)
{
    AgentToolCall call;
    call.name = name;
    call.arguments = compactJson(arguments);
    call.resultSummary = summary;
    call.result = result;
    call.durationMs = durationMs;
    call.success = success;
    return call;
}

QJsonArray taskArray(const QList<AgentTask> &tasks)
{
    QJsonArray array;
    for (const AgentTask &task : tasks)
    {
        QJsonObject obj;
        obj["id"] = task.id;
        obj["content"] = task.content;
        obj["status"] = task.status;
        obj["priority"] = task.priority;
        array.append(obj);
    }
    return array;
}

QString upgradeAnswer()
{
    return QStringLiteral(R"MD(# 升级体检报告：1.21.1 → 1.21.4

先说结论：**这次可以升级，但不建议一次替换全部模组。** 先升级 Fabric 加载器和 6 个基础库，再把 9 个有更新的模组分两批处理，能最大限度保留现有存档。

> 我读取了你的实例、启动器配置、游戏日志和最近一次崩溃报告。服务器探测有一项失败，但和本次版本升级无关。

## 1. 体检结果

| 项目 | 当前 | 目标 / 建议 | 状态 |
| --- | --- | --- | --- |
| 游戏版本 | 1.21.1 | 1.21.4 | 可升级 |
| 加载器 | Fabric 0.16.9 | Fabric 0.17.2 | 建议升级 |
| Java | 21.0.5 | 21 | 通过 |
| 内存 | 4096 MB | 6144 MB | 建议提高 |
| 模组 | 38 个 | 36 个 | 2 个需禁用 |
| 存档 | 3 个 | 升级前备份 | 必做 |

- **必做**：先备份 `saves/` 和 `config/`，再改版本。
- **先做**：升级 Fabric API、Sodium、Lithium 等 6 个基础库。
- **后做**：9 个有更新的模组按批次替换，避免一次全部更新。

### 1.1 日志里发现的冲突

最近一次崩溃报告里出现了 `mixin` 冲突：

```log
[main/ERROR] Mixin apply failed for mixins from sodium-extra
Caused by: java.lang.NoSuchMethodError: net.minecraft.class_...
```

修复顺序：

1. 把 `sodium-extra` 更新到适配 1.21.4 的版本；
2. 暂时禁用 `indium` 和旧版 `continuity`；
3. 清理 `config/sodium-options.json` 里旧版本留下的渲染项。

### 1.2 最小改动清单

- [x] 备份 `saves/`、`config/`、`mods/`
- [x] 确认 Java 21 和 Fabric 兼容
- [ ] 把实例版本改到 1.21.4
- [ ] 升级 6 个基础库
- [ ] 启动一次，确认没有崩溃
- [ ] 再处理剩下的 9 个模组

> **提示**：`ping_server` 探测到测试服当前离线，升级完成后记得再点一次；这和本次升级无关。

## 2. 可直接执行的步骤

先备份，再改版本：

```powershell
# 在实例目录下执行
Copy-Item -Recurse .\saves .\backups\saves-1.21.1
Copy-Item -Recurse .\config .\backups\config-1.21.1
```

然后在启动器里选择 **Fabric 0.17.2 + 1.21.4**，首次启动前把内存调到 `6144 MB`。如果启动失败，把 `logs/latest.log` 最后 200 行发给我。

### 2.1 需要你确认的一件事

> 你刚才选择了「先升级加载器，模组等下周」。我会按这个节奏执行；如果改主意想一次全部升级，回复「全部升级」即可。

---

**参考**：[Fabric 1.21.4 升级说明](https://fabricmc.net/wiki/install) · [Sodium 兼容列表](https://modrinth.com/mod/sodium)
)MD");
}

QList<AgentToolCall> buildToolRun(const QList<AgentTask> &tasks)
{
    QList<AgentToolCall> tools;

    tools.append(makeTool("update_task_list", args({{"tasks", taskArray(tasks)}}),
                          QStringLiteral("更新 6 项任务"),
                          QStringLiteral("任务清单已更新：6 项，4 项已完成，2 项待办。"), 420));

    tools.append(makeTool("list_instances", QJsonObject(),
                          QStringLiteral("2 个实例"),
                          QStringLiteral("1. Mechanical Age 1.21.1 · Fabric · 1.21.1\n"
                                         "2. Vanilla Test · 原版 · 1.21.4"), 860));

    tools.append(makeTool("get_settings", QJsonObject(),
                          QStringLiteral("内存 4096 MB"),
                          QStringLiteral("内存分配 4096 MB，下载源 BMCLAPI，版本隔离开启，账户 1 个。"), 310));

    tools.append(makeTool("detect_java", QJsonObject(),
                          QStringLiteral("Java 21.0.5"),
                          QStringLiteral("Java 21.0.5 (Oracle) · C:/Program Files/Java/jdk-21/bin/java.exe"), 540));

    tools.append(makeTool("get_game_versions", QJsonObject(),
                          QStringLiteral("1.21.4 已发布"),
                          QStringLiteral("最新正式版 1.21.4，快照 25w03a；1.21.1 仍可回退。"), 780));

    tools.append(makeTool("check_loader_compatibility",
                          args({{"loader", "Fabric"},
                                {"installed_loaders", QJsonArray{QStringLiteral("Fabric")}}}),
                          QStringLiteral("Fabric 兼容"),
                          QStringLiteral("Fabric 0.17.2 支持 1.21.4，与当前 Fabric 不冲突，无额外依赖。"), 610));

    tools.append(makeTool("list_mods", args({{"instance_path", "D:/BlockBox/instances/MechanicalAge"}}),
                          QStringLiteral("共 38 个模组"),
                          QStringLiteral("扫描到 38 个模组，其中 2 个为旧版本，6 个为基础库。"), 1260));

    tools.append(makeTool("check_mod_updates",
                          args({{"instance_path", "D:/BlockBox/instances/MechanicalAge"},
                                {"resource_type", "mod"}}),
                          QStringLiteral("9 个有更新"),
                          QStringLiteral("38 个模组中 9 个有可用更新：sodium-extra、indium、continuity 等。"), 4830));

    tools.append(makeTool("search_resources",
                          args({{"query", "sodium 1.21.4"},
                                {"content_type", "mod"}}),
                          QStringLiteral("12 个候选资源"),
                          QStringLiteral("CurseForge / Modrinth 共 12 个候选，按下载量和 1.21.4 支持筛选。"), 2140));

    tools.append(makeTool("get_resource_detail",
                          args({{"project_id", "AANobbMI"}, {"source", "modrinth"}}),
                          QStringLiteral("Sodium 0.6.5"),
                          QStringLiteral("Sodium 0.6.5 · 作者 jellysquid3 · 支持 1.21.4 · 依赖 Fabric API。"), 1520));

    tools.append(makeTool("list_resource_files",
                          args({{"project_id", "AANobbMI"}, {"source", "modrinth"}}),
                          QStringLiteral("6 个可用版本"),
                          QStringLiteral("找到 6 个 1.21.4 版本文件，最新 release 为 sodium-fabric-0.6.5.jar。"), 940));

    tools.append(makeTool("search_forum",
                          args({{"query", "1.21.4 sodium 兼容"}}),
                          QStringLiteral("命中 8 个帖子"),
                          QStringLiteral("社区里有 8 个相关帖子，其中 3 个附带了 1.21.4 兼容清单。"), 1880));

    tools.append(makeTool("get_forum_thread",
                          args({{"thread_id", 4821}}),
                          QStringLiteral("帖子 #4821"),
                          QStringLiteral("《1.21.4 渲染模组兼容清单》· 作者 BlockBox 社区 · 含 Sodium / Iris 组合说明。"), 720));

    tools.append(makeTool("web_search",
                          args({{"query", "Fabric 1.21.4 Sodium compatibility"}}),
                          QStringLiteral("6 条网页结果"),
                          QStringLiteral("检索到 6 条结果，优先采用 Fabric 官方 wiki 和 Sodium 发布页。"), 1370));

    tools.append(makeTool("fetch_webpage",
                          args({{"url", "https://fabricmc.net/wiki/install"}}),
                          QStringLiteral("已读取升级说明"),
                          QStringLiteral("读取 Fabric 安装文档：先更新加载器，再替换模组，保留旧版本以便回退。"), 1120));

    tools.append(makeTool("read_game_log",
                          args({{"instance_path", "D:/BlockBox/instances/MechanicalAge"},
                                {"lines", 200}}),
                          QStringLiteral("日志末尾 200 行"),
                          QStringLiteral("latest.log 末尾 200 行，最后一次启动在 2 小时前，含 1 条 Mixin 错误。"), 830));

    tools.append(makeTool("read_crash_report",
                          args({{"instance_path", "D:/BlockBox/instances/MechanicalAge"},
                                {"report_index", 1}}),
                          QStringLiteral("最近一份崩溃报告"),
                          QStringLiteral("crash-2026-12-24_21.13.08-client.txt，错误指向 sodium-extra Mixin。"), 760));

    tools.append(makeTool("analyze_crash_log",
                          args({{"log_text", "Mixin apply failed for mixins from sodium-extra"}}),
                          QStringLiteral("定位到 Mixin 冲突"),
                          QStringLiteral("错误类型：Mixin 注入失败；建议更新 sodium-extra，并检查 indium 版本。"), 930));

    tools.append(makeTool("list_saves",
                          args({{"instance_path", "D:/BlockBox/instances/MechanicalAge"}}),
                          QStringLiteral("3 个存档"),
                          QStringLiteral("主世界生存、创造测试、空岛挑战，共 3 个存档。"), 480));

    tools.append(makeTool("read_save_info",
                          args({{"instance_path", "D:/BlockBox/instances/MechanicalAge"},
                                {"save", "主世界生存"}}),
                          QStringLiteral("种子 123456789"),
                          QStringLiteral("种子 123456789，出生点 (128, 64, -240)，游戏模式生存，累计 82 小时。"), 690));

    tools.append(makeTool("find_structure",
                          args({{"seed", "123456789"},
                                {"structures", QJsonArray{QStringLiteral("fortress")}},
                                {"radius", 2000}}),
                          QStringLiteral("找到 2 个下界要塞"),
                          QStringLiteral("种子 123456789 在 2000 格范围内找到 2 个下界要塞。"), 1430));

    tools.append(makeTool("manage_world_backup",
                          args({{"action", "create"},
                                {"save", "主世界生存"},
                                {"instance_path", "D:/BlockBox/instances/MechanicalAge"}}),
                          QStringLiteral("已创建升级前备份"),
                          QStringLiteral("已创建备份：主世界生存-1.21.1-20261225-2110，大小 186 MB。"), 2210));

    tools.append(makeTool("list_servers",
                          args({{"instance_path", "D:/BlockBox/instances/MechanicalAge"}}),
                          QStringLiteral("2 个服务器"),
                          QStringLiteral("测试服 127.0.0.1:25565、Hypixel 测试服 mc.hypixel.net。"), 440));

    tools.append(makeTool("ping_server",
                          args({{"address", "mc.hypixel.net"}}),
                          QStringLiteral("离线"),
                          QStringLiteral("连接超时：mc.hypixel.net 未在 3 秒内响应。"), 3120, false));

    tools.append(makeTool("list_download_tasks", QJsonObject(),
                          QStringLiteral("当前 0 个任务"),
                          QStringLiteral("下载队列为空，没有正在进行的资源或实例任务。"), 260));

    tools.append(makeTool("read_litematic",
                          args({{"file_path", "D:/BlockBox/instances/MechanicalAge/schematics/redstone_castle.litematic"}}),
                          QStringLiteral("投影：红石城堡"),
                          QStringLiteral("红石城堡 · 包围盒 96×64×96 · 总方块 128,640 · 材料清单已生成。"), 1640));

    tools.append(makeTool("ask_user",
                          args({{"question", "要现在升级加载器，还是等模组一起升级？"},
                                {"options", QJsonArray{QStringLiteral("先升级加载器"),
                                                       QStringLiteral("全部一起升级"),
                                                       QStringLiteral("先不升级")}}}),
                          QStringLiteral("用户选择先升级加载器"),
                          QStringLiteral("用户选择：先升级加载器，模组等下周再处理。"), 2200));

    tools.append(makeTool("download_resource",
                          args({{"project_id", "P7dR8mSH"},
                                {"source", "modrinth"},
                                {"instance_path", "D:/BlockBox/instances/MechanicalAge"}}),
                          QStringLiteral("已触发下载"),
                          QStringLiteral("已触发下载 fabric-api-0.116.0+1.21.4.jar，目标 mods/。"), 530));

    tools.append(makeTool("modify_instance",
                          args({{"instance_path", "D:/BlockBox/instances/MechanicalAge"},
                                {"new_version", "1.21.4"},
                                {"loader", "Fabric"},
                                {"loader_version", "0.17.2"}}),
                          QStringLiteral("已加入升级队列"),
                          QStringLiteral("实例将升级到 1.21.4 + Fabric 0.17.2，旧版本目录保留。"), 570));

    tools.append(makeTool("download_instance",
                          args({{"version_id", "1.21.4"},
                                {"instance_path", "D:/BlockBox/instances/MechanicalAge-1.21.4"}}),
                          QStringLiteral("已加入下载队列"),
                          QStringLiteral("已创建 1.21.4 新实例任务，下载进度可在下载页查看。"), 590));

    tools.append(makeTool("manage_mods",
                          args({{"instance_path", "D:/BlockBox/instances/MechanicalAge"},
                                {"action", "disable"},
                                {"file_names", QJsonArray{QStringLiteral("indium.jar"),
                                                          QStringLiteral("continuity.jar")}}}),
                          QStringLiteral("禁用 2 个不兼容模组"),
                          QStringLiteral("已禁用 indium 和 continuity，可随时在模组页重新启用。"), 620));

    tools.append(makeTool("launch_game",
                          args({{"instance_path", "D:/BlockBox/instances/MechanicalAge"}}),
                          QStringLiteral("启动成功"),
                          QStringLiteral("游戏已启动并进入主菜单，日志未出现新的崩溃信息。"), 4810));

    return tools;
}

QPixmap grabFullContent(AiChatPage *page)
{
    QWidget *content = page->m_messageContainer;
    return content->grab();
}

void scrollToWidget(AiChatPage *page, QWidget *widget, int offset = 0)
{
    if (!widget)
        return;
    const int y = widget->mapTo(page->m_messageContainer, QPoint(0, 0)).y() + offset;
    page->m_messageArea->verticalScrollBar()->setValue(qMax(0, y));
    pump();
    waitMs(180);
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("BlockBoxStyleProbe"));
    QCoreApplication::setApplicationName(QStringLiteral("BlockBoxStyleProbe"));

    for (const QString &path : {QStringLiteral("C:/Windows/Fonts/msyh.ttc"),
                                QStringLiteral("C:/Windows/Fonts/msyhbd.ttc"),
                                QStringLiteral("C:/Windows/Fonts/consola.ttf")})
    {
        QFontDatabase::addApplicationFont(path);
    }
    QFont probeFont(QStringLiteral("Microsoft YaHei"));
    probeFont.setPixelSize(13);
    app.setFont(probeFont);

    QDir().mkpath(QStringLiteral("probe_out"));
    ThemeManager::instance()->loadTheme(ThemeManager::LightTheme);
    ThemeManager::instance()->setThemeColor(QStringLiteral("#2E7D32"));

    auto *host = new QWidget;
    host->setObjectName(QStringLiteral("probeHost"));
    host->resize(1280, 920);
    auto *hostLayout = new QVBoxLayout(host);
    hostLayout->setContentsMargins(0, 0, 0, 0);
    hostLayout->setSpacing(0);

    auto *page = new AiChatPage(host);
    hostLayout->addWidget(page, 1);
    page->setCompactMode(false);
    page->setChatOnlyMode(false);

    host->show();
    pump();
    waitMs(500);

    page->showWelcome(false);

    Conversation conv;
    conv.id = QStringLiteral("style-probe");
    conv.title = QStringLiteral("1.21.1 → 1.21.4 升级体检");
    conv.mode = 1;
    page->m_conversations.clear();
    page->m_conversations.append(conv);
    page->m_currentConvIndex = 0;
    if (page->m_convTitleLabel)
        page->m_convTitleLabel->setText(conv.title);

    ChatMessage userMsg;
    userMsg.role = QStringLiteral("user");
    userMsg.content = QStringLiteral("我准备把 1.21.1 Fabric 整合包升级到 1.21.4，先帮我做一次完整检查，再给一个最小改动的升级方案。");
    ResourceReference ref;
    ref.category = QStringLiteral("整合包");
    ref.name = QStringLiteral("Mechanical Age 1.21.1");
    ref.path = QStringLiteral("D:/BlockBox/instances/MechanicalAge");
    ref.extra = QStringLiteral("Fabric 0.16.9 · 38 个模组");
    userMsg.references.append(ref);
    page->addMessageBubble(userMsg);

    QList<AgentTask> tasks;
    tasks << AgentTask{QStringLiteral("1"), QStringLiteral("确认实例、配置和 Java 环境"), QStringLiteral("completed"), QStringLiteral("high")}
          << AgentTask{QStringLiteral("2"), QStringLiteral("检查版本与加载器兼容性"), QStringLiteral("completed"), QStringLiteral("high")}
          << AgentTask{QStringLiteral("3"), QStringLiteral("扫描模组并检查可用更新"), QStringLiteral("completed"), QStringLiteral("medium")}
          << AgentTask{QStringLiteral("4"), QStringLiteral("读取日志、崩溃报告和存档信息"), QStringLiteral("completed"), QStringLiteral("medium")}
          << AgentTask{QStringLiteral("5"), QStringLiteral("备份存档并准备升级队列"), QStringLiteral("completed"), QStringLiteral("high")}
          << AgentTask{QStringLiteral("6"), QStringLiteral("输出最小改动升级方案"), QStringLiteral("completed"), QStringLiteral("high")};
    page->rebuildTaskListCard(tasks);

    const QList<AgentToolCall> tools = buildToolRun(tasks);

    ChatMessage aiMsg;
    aiMsg.role = QStringLiteral("assistant");
    aiMsg.reasoning = QStringLiteral(
        "用户要升级的是 1.21.1 Fabric 整合包，目标 1.21.4。先确认实例、加载器、Java 和内存，"
        "再扫描模组与日志，避免只根据版本号给出建议。日志里出现了 sodium-extra 的 Mixin 冲突，"
        "说明部分渲染模组需要先处理；社区帖子也提到 1.21.4 的兼容清单。"
        "服务器探测失败与升级无关，但要在回答里说明。");
    aiMsg.content = upgradeAnswer();
    aiMsg.stats = QStringLiteral(
        "✓ 已完成 · 输入 18,432 · 输出 2,318 · 共 20,750 tokens · 耗时 12.4s · ≈ $0.0126");
    aiMsg.toolCalls = tools;
    page->addMessageBubble(aiMsg);

    pump();
    waitMs(800);
    pump();

    const int toolCards = page->findChildren<QWidget *>(QStringLiteral("agentToolStepCard")).size();
    const int userBubbles = page->findChildren<QFrame *>(QStringLiteral("aiChatUserBubble")).size();
    const int aiBubbles = page->findChildren<QFrame *>(QStringLiteral("aiChatAiBubble")).size();
    const int aiHeaders = page->findChildren<QWidget *>(QStringLiteral("aiChatAiHeader")).size();
    bool hasBrandLabel = false;
    for (QLabel *label : page->findChildren<QLabel *>())
    {
        if (label->text() == QStringLiteral("BlockBox AI"))
        {
            hasBrandLabel = true;
            break;
        }
    }
    const bool hasTaskCard = page->findChild<QFrame *>(QStringLiteral("taskListCard")) != nullptr;
    QFrame *stepsGroup = page->findChild<QFrame *>(QStringLiteral("agentStepsContainer"));
    auto *stepsSummaryLabel = stepsGroup
        ? stepsGroup->findChild<QLabel *>(QStringLiteral("agentStepsSummaryLabel"))
        : nullptr;
    auto *stepsSummaryRow = stepsGroup
        ? stepsGroup->findChild<QPushButton *>(QStringLiteral("agentStepsSummaryRow"))
        : nullptr;
    int visibleToolCards = 0;
    for (QWidget *card : page->findChildren<QWidget *>(QStringLiteral("agentToolStepCard")))
    {
        if (card->isVisible())
        {
            ++visibleToolCards;
        }
    }
    const QString stepsSummaryText = stepsSummaryLabel ? stepsSummaryLabel->text() : QString();

    fprintf(stderr, "[info] 工具步骤 %d 个，用户气泡 %d 个，AI 气泡 %d 个，AI 头部 %d 个\n",
            toolCards, userBubbles, aiBubbles, aiHeaders);
    fprintf(stderr, "[info] 工具摘要：%s\n", qPrintable(stepsSummaryText));
    report("all 32 built-in tools rendered", toolCards == 32);
    report("user bubble rendered", userBubbles == 1);
    report("AI answer bubble rendered", aiBubbles == 1);
    report("AI header removed", aiHeaders == 0);
    report("BlockBox AI brand label removed", !hasBrandLabel);
    report("task list card rendered", hasTaskCard);
    report("tool steps grouped card rendered", stepsGroup != nullptr);
    report("tool steps collapsed by default", visibleToolCards == 0);
    report("tool summary row rendered", stepsSummaryRow != nullptr && stepsSummaryLabel != nullptr);
    report("tool summary text", stepsSummaryText == QStringLiteral("已调用32个工具"));

    // 摘要格式：已调用N个工具，修改N行代码，运行N行命令
    {
        auto makeCall = [](const QString &name, const QJsonObject &args) {
            AgentToolCall call;
            call.name = name;
            call.arguments = QString::fromUtf8(
                QJsonDocument(args).toJson(QJsonDocument::Compact));
            return call;
        };
        QJsonObject writeArgs;
        writeArgs["path"] = QStringLiteral("Test.java");
        QStringList writeLines;
        for (int i = 1; i <= 10; ++i)
        {
            writeLines << QStringLiteral("line %1").arg(i);
        }
        writeArgs["content"] = writeLines.join(QLatin1Char('\n'));
        QJsonObject runArgs1;
        runArgs1["command"] = QStringLiteral("echo 1\necho 2\necho 3");
        QJsonObject runArgs2;
        runArgs2["command"] = QStringLiteral("cd project\n./gradlew build");

        QList<AgentToolCall> summaryCalls;
        summaryCalls << makeCall(QStringLiteral("write_file"), writeArgs)
                     << makeCall(QStringLiteral("run_command"), runArgs1)
                     << makeCall(QStringLiteral("run_command"), runArgs2)
                     << makeCall(QStringLiteral("read_file"), QJsonObject())
                     << makeCall(QStringLiteral("web_search"), QJsonObject());
        QWidget *summaryGroup = page->createAgentStepsWidget(summaryCalls);
        auto *summaryLabel = summaryGroup
            ? summaryGroup->findChild<QLabel *>(QStringLiteral("agentStepsSummaryLabel"))
            : nullptr;
        const QString summaryText = summaryLabel ? summaryLabel->text() : QString();
        fprintf(stderr, "[info] 摘要格式样例：%s\n", qPrintable(summaryText));
        report("tool summary format", summaryText
               == QStringLiteral("已调用5个工具，修改10行代码，运行5行命令"));
        delete summaryGroup;
    }

    // 取回答标签，确认 Markdown 已经进入富文本而不是纯文本
    QLabel *answerLabel = nullptr;
    for (QLabel *label : page->findChildren<QLabel *>(QStringLiteral("msgContent")))
    {
        if (label->property("bbAiMarkdown").isValid())
        {
            answerLabel = label;
            break;
        }
    }
    report("answer label carries markdown", answerLabel != nullptr);
    if (answerLabel)
    {
        const QString markdown = AiMarkdownStyle::markdownOf(answerLabel);
        report("answer markdown includes heading", markdown.contains(QStringLiteral("# ")));
        report("answer markdown includes table", markdown.contains(QStringLiteral("| ---")));
        report("answer markdown includes code fence", markdown.contains(QStringLiteral("```")));
        report("answer markdown includes inline code", markdown.contains(QStringLiteral("`saves/`")));
        report("answer markdown includes task list", markdown.contains(QStringLiteral("- [x]")));
        report("answer markdown includes ordered list", markdown.contains(QStringLiteral("1. ")));
        report("answer markdown includes quote", markdown.contains(QStringLiteral("> ")));
        report("answer markdown includes bold", markdown.contains(QStringLiteral("**")));
        report("answer markdown includes link", markdown.contains(QStringLiteral("https://")));
        report("answer markdown includes rule", markdown.contains(QStringLiteral("\n---")));
        report("answer rendered as rich text", answerLabel->textFormat() == Qt::RichText);
        report("answer html contains a table", answerLabel->text().contains(QStringLiteral("<table")));
        report("answer html contains inline code", answerLabel->text().contains(QStringLiteral("sodium-extra")));
    }

    // 浅色默认主题：用户气泡 / 任务清单 / 运行过程 / 回答
    QFrame *userBubble = page->findChild<QFrame *>(QStringLiteral("aiChatUserBubble"));
    if (userBubble)
        scrollToWidget(page, userBubble, -16);
    host->grab().save(QStringLiteral("probe_out/ai_style_01_run_top.png"));

    QWidget *steps = stepsGroup;
    if (steps)
    {
        scrollToWidget(page, steps, 0);
        host->grab().save(QStringLiteral("probe_out/ai_style_02_tools_collapsed.png"));
    }

    // 点击摘要行展开整串工具步骤；这是查看明细的入口
    if (stepsSummaryRow)
    {
        stepsSummaryRow->click();
    }
    pump();
    waitMs(200);
    int expandedToolCards = 0;
    for (QWidget *card : page->findChildren<QWidget *>(QStringLiteral("agentToolStepCard")))
    {
        if (card->isVisible())
        {
            ++expandedToolCards;
        }
    }
    report("tool steps expand from summary", expandedToolCards == 32);
    if (steps)
    {
        scrollToWidget(page, steps, 0);
        host->grab().save(QStringLiteral("probe_out/ai_style_02_tools.png"));
    }

    // 展开一个失败工具，看看详情面板和危险色
    for (QWidget *card : page->findChildren<QWidget *>(QStringLiteral("agentToolStepCard")))
    {
        if (card->property("toolName").toString() == QLatin1String("ping_server"))
        {
            if (auto *header = card->findChild<QPushButton *>(QStringLiteral("agentToolStepHeaderRow")))
                header->click();
            break;
        }
    }
    pump();
    waitMs(200);
    scrollToWidget(page, steps, 0);
    host->grab().save(QStringLiteral("probe_out/ai_style_03_tool_expanded.png"));

    QFrame *aiBubble = page->findChild<QFrame *>(QStringLiteral("aiChatAiBubble"));
    if (aiBubble)
    {
        scrollToWidget(page, aiBubble, 0);
        host->grab().save(QStringLiteral("probe_out/ai_style_04_answer_top.png"));
        scrollToWidget(page, aiBubble, 420);
        host->grab().save(QStringLiteral("probe_out/ai_style_05_answer_md.png"));
    }

    const QPixmap full = grabFullContent(page);
    full.save(QStringLiteral("probe_out/ai_style_full.png"));
    fprintf(stderr, "[info] 整页长图 %dx%d\n", full.width(), full.height());

    // 换一个主题色，确认已发出的回答也会跟着换色
    ThemeManager::instance()->setThemeColor(QStringLiteral("#2563EB"));
    pump();
    waitMs(500);
    if (aiBubble)
        scrollToWidget(page, aiBubble, 0);
    host->grab().save(QStringLiteral("probe_out/ai_style_06_blue.png"));

    // 深色主题：用户气泡、AI 卡片和 Markdown 一起检查
    ThemeManager::instance()->loadTheme(ThemeManager::DarkTheme);
    pump();
    waitMs(500);
    if (aiBubble)
        scrollToWidget(page, aiBubble, 0);
    host->grab().save(QStringLiteral("probe_out/ai_style_07_dark.png"));

    if (userBubble)
        scrollToWidget(page, userBubble, -16);
    host->grab().save(QStringLiteral("probe_out/ai_style_08_dark_top.png"));

    host->close();
    page->deleteLater();
    host->deleteLater();
    pump();

    fprintf(stderr, "STYLE-PROBE-DONE\n");
    return 0;
}
