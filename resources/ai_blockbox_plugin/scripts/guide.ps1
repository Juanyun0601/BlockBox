# ============================================================================
#  AI 方块盒子插件编写工具 —— bb_plugin_guide
#  给 AI 助手看的用法与写法说明
# ============================================================================

$ErrorActionPreference = 'Stop'

. (Join-Path $PSScriptRoot 'lib/bb.ps1')

$doc = @'
# 方块盒子插件编写工具 · 用法

## 工具顺序（先看这个）

1. `bb_plugin_init`：要写一个还不存在的新插件时，先建工程；已经有工程时不要重复建。
2. `bb_plugin_read`：改任何文件前先读；至少先看 `plugin.json` 和要改的脚本。
3. `bb_plugin_write`：写完整文件（文本用 `files`，图片等二进制用 `files_base64`，大文件用 `append=true` 分段追加）。
4. `bb_plugin_check`：校验清单、脚本引用、权限、编码、PowerShell 语法；有错误必须修。
5. `bb_plugin_build`：校验通过后打包成 `.BlockBox`。没构建成功不要对用户说写好了。
6. `bb_plugin_install`：把构建好的 `.BlockBox` 导入启动器，会先弹出信任确认；用户没明确要求安装时先问一句。

插件的 id、名称、权限、是否安装由用户最终决定；不确定时用 `ask_user` 问清楚。

## 插件包长什么样

`.BlockBox` 本质是 zip，**包根目录必须直接有 `plugin.json`**：

```
my_plugin/
├── plugin.json           插件清单（包内必需）
├── scripts/xxx.ps1       脚本（可选；.ps1 / .bat / .cmd）
├── mixins/main.js        Mixin 脚本（仅 mixin 插件）
├── styles/theme.qss      样式文件（仅 style 插件，可选）
├── assets/icon.png       图标（建议 128×128 PNG）
└── README.md             说明文档
```

默认工程在启动器数据目录的 `ai_blockbox_plugin/projects/<插件id>` 下，默认插件包是工程同级目录的 `<插件id>.BlockBox`。

## 三种常见插件

### script（默认）
通过清单的 `ui.actions`、`commands` 或 `aiTools` 执行包内 PowerShell 脚本。适合做清理、下载、查询、调用本地工具等。

### style
只改启动器外观：

```json
{
  "id": "my_style",
  "name": "我的样式",
  "permissions": ["ui:style"],
  "kind": "style",
  "style": { "qss": "/* 内联 QSS，可空 */", "file": "styles/theme.qss" }
}
```

`style` 也可以直接写字符串。必须声明权限 `ui:style`。QSS 支持 `@PRIMARY@`、`@BG_CARD@`、`@TEXT_PRIMARY@`、`@BORDER@` 等主题占位符，随深浅主题自适应。

### mixin
写 JS 脚本挂在启动器的关键动作上（类似 Fabric Mixin）：

```json
{
  "id": "my_mixin",
  "name": "我的 Mixin",
  "permissions": ["mixin"],
  "kind": "mixin",
  "entry": "mixins/main.js",
  "mixins": ["mixins/main.js"]
}
```

必须声明权限 `mixin`，只能加载 `.js`；`entry` 以 `.js` 结尾时也会自动作为 Mixin 入口。`mixin` 是高权限，脚本直接跑在启动器进程里。

**native 插件不支持用这些工具生成**：`native://` 指向启动器本体里编译好的模块，只有启动器内置模块能用。

## plugin.json 常用字段

| 字段 | 类型 | 说明 |
| --- | --- | --- |
| `id` | string | 必填，英文小写/数字/下划线，如 `quick_tools` |
| `name` | string | 必填，显示名称 |
| `version` | string | 必填，如 `1.0.0` |
| `description` | string | 一句话说明这个插件做什么 |
| `author` / `license` / `homepage` / `category` / `tags` | | 作者、许可证、主页、分类（工具/美化/功能/其他）、标签 |
| `icon` | string | 包内图标路径，如 `assets/icon.png` |
| `entry` | string | 入口脚本（script 插件可省略） |
| `apiVersion` / `minApiVersion` | string | 默认 `1.0` |
| `kind` | string | `script`（默认）/ `style` / `mixin` |
| `permissions` | array | 能力权限 token，见下方 |
| `settings` | array | 插件设置项：`{key,label,type,default,options?}`，type 为 text/path/number/bool/select |
| `commands` | array | 命令/动作：`{id,label,kind,target,risk?,riskNote?}` |
| `ui` | object | 插件页界面，见下方 |
| `style` | string/object | 启动器样式，需 `ui:style` |
| `aiTools` | array | 提供给 AI 助手的工具，需 `ai:tool` |
| `vars` | object | 私有变量，`aiTools` 里的 http 可用 `{plugin.<键>}` 引用 |
| `mixins` | string/array | Mixin JS 路径，需 `mixin` |

`commands[].kind`：`command`（命令输入框动作）、`script`（打开包内脚本）、`url`（打开链接）、`label`（分类标题）、`native`（原生插件用）。`target` 为 `run:scripts/xxx.ps1` 时会执行包内脚本；风险等级是 `low` / `medium` / `high`。

## 权限（permissions）

| token | 含义 |
| --- | --- |
| `file:read` | 读取启动器目录文件 |
| `file:write` | 修改启动器文件/代码、删除文件 |
| `registry` | 读写 Windows 注册表 |
| `network` | 访问网络 |
| `admin` | 请求管理员权限（UAC 提权） |
| `system` | 执行系统级操作（服务、关机、格式化等） |
| `ui:style` | 修改启动器界面样式（仅外观） |
| `ui:page` | 在「更多」页加插件入口，或在实例助手里加扩展页签 |
| `ai:tool` | 让 AI 助手调用插件提供的工具 |
| `mixin` | 运行 JS Mixin 脚本（高风险） |

**按需声明最小权限**：脚本做了删除/写入却没声明 `file:write`、联网却没声明 `network`、改注册表却没声明 `registry`，会被判为越权并升为高风险。不要为了省事把所有权限都写上，也不要在没声明对应权限的情况下做敏感操作。

## 插件页界面（ui）

```json
"ui": {
  "fields": [
    { "key": "url", "label": "链接", "type": "text", "required": true },
    { "key": "mode", "label": "模式", "type": "select", "options": ["快速", "彻底"] }
  ],
  "actions": [
    { "id": "run", "label": "开始", "script": "scripts/run.ps1",
      "args": { "Silent": "true", "Url": "url", "Mode": "mode" }, "risk": "low" }
  ]
}
```

- `args` 的值写字段 `key` 就取表单值，写别的就当字面值传；宿主自动加 `-Silent`；
- 字段 type：`text` / `path` / `number` / `bool` / `select`（select 必须有 `options` 数组）；
- 每个 action 的 `script` 必须是包内存在的脚本。

在「更多」页加入口（需 `ui:page`）：

```json
"ui": {
  "moreEntries": [
    { "id": "open", "title": "打开工具", "description": "一句话说明",
      "kind": "script", "target": "scripts/run.ps1", "icon": "assets/icon.png", "color": "#0EA5E9" }
  ]
}
```

`kind` 为 `url`（target 是链接）或 `script`（target 是包内脚本）。

让插件也出现在「实例助手」的「扩展」页签：在 `ui.placements` 里加上 `"instanceAssistant"`，并声明 `ui:page`。不写等价于 `["pluginCard"]`。

## 给 AI 助手提供工具（aiTools，需 ai:tool）

```json
"permissions": ["ai:tool", "network"],
"vars": { "region": "cn" },
"aiTools": [
  {
    "name": "my_plugin_query",
    "description": "查询某个词条，返回简短结果",
    "parameters": {
      "type": "object",
      "properties": { "query": { "type": "string", "description": "要查询的词" } },
      "required": ["query"]
    },
    "http": {
      "method": "GET",
      "url": "https://example.com/api?q={query}&region={plugin.region}",
      "headers": { "Authorization": "Bearer {plugin.token}" }
    }
  }
]
```

- 工具执行二选一：`script`（包内 `.ps1`/`.bat`/`.cmd`，参数以 `-Key Value` 传入，完整参数 JSON 在 `PLUGIN_ARGS` 环境变量里）或 `http`（宿主直接发请求，只支持 http/https，URL 支持 `{参数名}` 占位符）；
- 工具名必须是 ASCII 字母、数字、下划线或连字符，1~64 个字符，建议 `插件id_动作`；与内置工具或其它插件重名会被跳过；
- 工具必须有 `description`，否则模型不知道什么时候调用；
- 脚本输出的标准输出会作为工具结果回填给 AI；
- 输出整体是 `{ "bb_image": "图片路径或 data URL", "text": "说明" }` 时，宿主会把图片交给支持图片的模型（最多 2 张，png/jpeg/webp）。

`vars` 里四个保留键不用声明：`token`（随机令牌）、`port`（空闲端口）、`data`（插件私有数据目录）、`app`（启动器目录）。在 `http` 的 `url` / `headers` / `body` 里用 `{plugin.token}` 这种写法引用，模型看不到实际值；引用了未声明的键会直接报错。

脚本能拿到的环境变量：

| 变量 | 内容 |
| --- | --- |
| `PLUGIN_ARGS` / `PLUGIN_ID` / `PLUGIN_TOOL` | 参数 JSON、插件 id、工具名 |
| `BB_PLUGIN_DIR` | 本次解包目录（定位包内资源） |
| `BB_PLUGIN_DATA` | 插件私有数据目录 |
| `BB_APP_DIR` | 启动器目录 |
| `BB_PLUGIN_TOKEN` / `BB_PLUGIN_PORT` | 私有令牌 / 端口（声明了对应 `vars`） |
| `BB_PLUGIN_VARS` | 全部变量的 JSON |

## 脚本插件约定

- 用 `param([switch]$Silent, [string]$InputValue = '')` 接收参数；界面动作会传 `-Silent` 和其它参数；
- 静默模式下不要弹窗、不要 `Read-Host`，用 `Write-Output` 返回结果；
- `.ps1` / `.bat` / `.cmd` / `plugin.json` 保存为 **UTF-8 BOM**，否则中文在 Windows PowerShell 5.1 下可能乱码（`bb_plugin_write` 会自动处理这些扩展名）；
- 兼容 Windows PowerShell 5.1：不要用 PowerShell 7 才有的语法（如 `??`、`?:`）；
- 可用 `BB_PLUGIN_DIR` 找包内文件、用 `BB_PLUGIN_DATA` 存插件自己的数据；超出这两个目录的读写要声明 `file:read` / `file:write`。

## Mixin 脚本（需 mixin 权限）

```js
BlockBox.on("launch.command", function (ctx) {
    ctx.args.push("-Dmy_plugin.demo=true");
});
```

可用挂载点：

| 挂载点 | 时机 / 能做什么 |
| --- | --- |
| `app.ready` | 主窗口显示后，`{firstRun}`；适合用 `BlockBox.find()` 改界面 |
| `ui.page.shown` | 页面切换后，`{index, pageName, className}` |
| `theme.stylesheet` | 每次套用主题样式前，`{theme, dark, stylesheet}`，改 `ctx.stylesheet` |
| `launch.before` | 点启动、准备开始前（可取消），`{instancePath, extraGameArgs}` |
| `launch.command` | 启动参数最终确定时，`{instancePath, args, maxMemory, minMemory, windowWidth, windowHeight, accountName}` |
| `download.url` | 每次发起下载前（可取消），`{url, targetPath}` |

用 `ctx.cancel("原因")` 可以取消可取消的挂载点。常用 API：`BlockBox.on` / `mixin`、`emit`、`log`、`notify`、`openUrl`、`getSetting` / `setSetting`、`readFile` / `writeFile` / `exists` / `listDir` / `removeFile`、`http({url, method, headers, body})`、`find("控件名")`、`window()`。控件对象可读写 `text` / `visible` / `enabled` / `tooltip` / `style` / `checked`，也能 `setText` / `show` / `hide` / `click` / `on(信号, 函数)` / `addButton` / `invoke`。

停用或删除插件后，修改过的控件属性和追加的按钮会自动恢复；`invoke` 的副作用不会自动还原。鸿蒙版不加载 Mixin。

## 检查与打包

- `bb_plugin_check` 会检查：必填字段、id 合法性、未知字段、权限 token、脚本引用是否存在、`ui.fields` 类型、图标、编码、敏感操作越权、aiTools 结构，并用 PowerShell 解析器检查 `.ps1` 语法（本机有 Node 时也会顺便检查 `.js` 语法）；
- `bb_plugin_build` 会先跑同样的校验，再打包，只有校验通过才会产出 `.BlockBox`；
- 生成的包默认在工程同级的 `<插件id>.BlockBox`，也可以用 `output` 指定别的路径；包内不会带上 `.git` 和已有的 `.BlockBox`；
- 不要直接把插件包输出到启动器的插件目录：安装请用 `bb_plugin_install`，它还会显示信任确认；
- 安装（`bb_plugin_install`）会显示和手动导入一致的信任确认；用户确认后才复制到启动器插件目录。已有同 id 的插件会被新包替换。

## 安全与边界

- 插件能运行脚本、修改界面甚至挂到启动器进程里，写完后要按实际能力声明权限，并向用户说明插件会做什么、需要什么权限；
- 用户没有明确说「装进去」时，先问清楚要不要安装；
- 安装后提示用户重启方块盒子使新插件完全生效——**不要主动关闭正在运行的方块盒子**；
- 启用了工作区限制时，工程目录、插件包路径和启动器插件目录都必须在允许范围内；
- 不要为了绕过限制去改启动器目录外的文件，也不要伪造校验结果。
'@

Write-Output $doc
