# ============================================================
#  pluginspec.ps1 —— 方块盒子插件格式的「单一事实来源」
#
#  这个文件把方块盒子插件清单（plugin.json）的全部合法字段、
#  取值、权限 token 集中定义在一处，供 create_plugin.ps1 /
#  validate_plugin.ps1 / plugin_spec.ps1 共同引用。
#
#  AI 只需要读 spec 输出即可写出合规插件，不必猜格式。
# ============================================================

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

# ---------- 权限 token 表 ----------
$script:BB_Permissions = [ordered]@{
    'file:read'  = @{ desc = '读取方块盒子（启动器）目录文件';            risk = 'low'    }
    'file:write' = @{ desc = '修改方块盒子文件/代码（config.ini、资源等）'; risk = 'medium' }
    'registry'   = @{ desc = '读写 Windows 注册表';                        risk = 'medium' }
    'network'    = @{ desc = '访问网络';                                   risk = 'low'    }
    'admin'      = @{ desc = '请求管理员权限（UAC 提权）';                 risk = 'high'   }
    'system'     = @{ desc = '执行系统级操作（服务、关机、格式化等）';      risk = 'high'   }
    'ui:style'   = @{ desc = '修改启动器界面样式（仅外观）';               risk = 'low'    }
    'ui:page'    = @{ desc = '在「更多」页添加插件入口（ui.moreEntries）';  risk = 'low'    }
    'ai:tool'    = @{ desc = '让 AI 助手调用插件提供的工具（aiTools）';     risk = 'medium' }
    'mixin'      = @{ desc = '运行 JS Mixin 脚本、修改启动器行为与界面（mixins）'; risk = 'high' }
}

# ---------- 清单合法字段 ----------
$script:BB_ManifestFields = [ordered]@{
    'id'             = @{ type = 'string'; required = $true;  desc = '插件唯一标识（英文/数字/下划线）' }
    'name'           = @{ type = 'string'; required = $true;  desc = '插件显示名称' }
    'version'        = @{ type = 'string'; required = $true;  desc = '语义化版本号，如 1.0.0' }
    'author'         = @{ type = 'string'; required = $false; desc = '作者' }
    'description'    = @{ type = 'string'; required = $false; desc = '一句话描述' }
    'icon'           = @{ type = 'string'; required = $false; desc = '包内图标路径，如 assets/icon.png' }
    'entry'          = @{ type = 'string'; required = $false; desc = '入口脚本路径，如 scripts/main.ps1' }
    'apiVersion'     = @{ type = 'string'; required = $false; desc = '插件 API 版本，默认 1.0' }
    'minApiVersion'  = @{ type = 'string'; required = $false; desc = '要求的最低宿主 API 版本' }
    'kind'           = @{ type = 'string'; required = $false; desc = 'script（默认）/ native / style / mixin' }
    'category'       = @{ type = 'string'; required = $false; desc = '分类：工具/美化/功能/其他' }
    'license'        = @{ type = 'string'; required = $false; desc = '许可证，如 MIT' }
    'homepage'       = @{ type = 'string'; required = $false; desc = '插件主页' }
    'updateUrl'      = @{ type = 'string'; required = $false; desc = '更新检查地址（指向新版 .BlockBox）' }
    'tags'           = @{ type = 'array';  required = $false; desc = '标签字符串数组' }
    'dependencies'   = @{ type = 'array';  required = $false; desc = '依赖的插件 id 数组' }
    'permissions'    = @{ type = 'array';  required = $false; desc = '能力权限 token 数组' }
    'settings'       = @{ type = 'array';  required = $false; desc = '设置项定义数组' }
    'commands'       = @{ type = 'array';  required = $false; desc = '对外命令/动作数组' }
    'ui'             = @{ type = 'object'; required = $false; desc = '内嵌界面定义：fields + actions，可选 moreEntries（更多页入口）、placements（是否进实例助手）' }
    'style'          = @{ type = 'any';    required = $false; desc = '启动器样式贡献（字符串或 {qss,file}），需 ui:style 权限' }
    'aiTools'        = @{ type = 'array';  required = $false; desc = '提供给 AI 助手的工具数组，需 ai:tool 权限' }
    'vars'           = @{ type = 'object'; required = $false; desc = '插件私有变量：aiTools 里可用 {plugin.<键>} 引用（token/port/data/app 为保留键）' }
    'mixins'         = @{ type = 'any';    required = $false; desc = 'Mixin JS 脚本：字符串或字符串数组（包内 .js），需 mixin 权限；.js 的 entry 也会自动加载' }
}

# ---------- 命令 kind ----------
$script:BB_CommandKinds = @{
    'command' = '在命令输入框输入命令（target 为命令名）'
    'script'  = '用系统默认方式打开包内脚本（target 为包内路径）'
    'url'     = '打开外部链接（target 为完整地址）'
    'label'   = '仅作分类标题展示，不执行动作'
    'native'  = '原生插件命令（kind=native 的插件使用）'
}

# ---------- 输入控件类型 ----------
$script:BB_FieldTypes = @{
    'text'   = @{ desc = '单行输入框';        extra = '' }
    'path'   = @{ desc = '路径选择（带浏览按钮）'; extra = '' }
    'number' = @{ desc = '数字输入';          extra = '' }
    'bool'   = @{ desc = '复选框';            extra = '' }
    'select' = @{ desc = '下拉框';            extra = '需提供 options 数组' }
}

# ---------- 风险等级 ----------
$script:BB_RiskLevels = @('low', 'medium', 'high')

# ---------- 敏感命令扫描规则（供校验使用） ----------
$script:BB_SensitivePatterns = @(
    @{ pattern = 'Remove-Item|rm\s+-rf|del\s+/[fq]';      need = 'file:write'; desc = '删除文件' }
    @{ pattern = 'Set-ItemProperty.*HKLM|New-ItemProperty.*HKLM|reg\s+add'; need = 'registry'; desc = '写注册表' }
    @{ pattern = 'shutdown|Restart-Computer|Stop-Computer'; need = 'system';   desc = '关机/重启' }
    @{ pattern = 'Format-Volume|diskpart';                 need = 'system';    desc = '磁盘操作' }
    @{ pattern = 'Start-Process.*-Verb\s+RunAs|UAC';       need = 'admin';     desc = '提权' }
    @{ pattern = 'Invoke-WebRequest|Invoke-RestMethod|curl|wget'; need = 'network'; desc = '网络访问' }
    @{ pattern = 'hosts';                                  need = 'file:write'; desc = '修改 hosts' }
)

function Get-BBPluginSpec {
    <#
    .SYNOPSIS
        返回方块盒子插件格式的完整说明对象。
    #>
    return [ordered]@{
        manifestFields  = $script:BB_ManifestFields
        permissions     = $script:BB_Permissions
        commandKinds    = $script:BB_CommandKinds
        fieldTypes      = $script:BB_FieldTypes
        riskLevels      = $script:BB_RiskLevels
        packageSuffix   = '.BlockBox'
        manifestName    = 'plugin.json'
        packageNote     = '.BlockBox 本质是 zip，包根目录必须含 plugin.json'
    }
}

function Get-BBSpecText {
    <#
    .SYNOPSIS
        把插件格式说明渲染成便于 AI / 人阅读的纯文本。
    #>
    $sb = New-Object System.Text.StringBuilder
    $null = $sb.AppendLine('================================================================')
    $null = $sb.AppendLine(' 方块盒子插件格式说明（plugin.json 清单）')
    $null = $sb.AppendLine('================================================================')
    $null = $sb.AppendLine('')
    $null = $sb.AppendLine('【包结构】.BlockBox 文件本质是 zip，包根目录必须包含 plugin.json：')
    $null = $sb.AppendLine('  my_plugin.BlockBox')
    $null = $sb.AppendLine('  ├── plugin.json      必需，插件清单')
    $null = $sb.AppendLine('  ├── scripts/xxx.ps1  工具脚本（脚本插件）')
    $null = $sb.AppendLine('  ├── assets/icon.png  插件图标（128x128 PNG）')
    $null = $sb.AppendLine('  └── README.md        说明文档')
    $null = $sb.AppendLine('')
    $null = $sb.AppendLine('【清单字段】(* = 必需)')
    foreach ($k in $script:BB_ManifestFields.Keys) {
        $f = $script:BB_ManifestFields[$k]
        $mark = if ($f.required) { '*' } else { ' ' }
        $null = $sb.AppendLine(('  {0} {1,-15} {2,-7} {3}' -f $mark, $k, $f.type, $f.desc))
    }
    $null = $sb.AppendLine('')
    $null = $sb.AppendLine('【能力权限 permissions[]】按需声明，声明后导入时会提示用户')
    foreach ($k in $script:BB_Permissions.Keys) {
        $p = $script:BB_Permissions[$k]
        $null = $sb.AppendLine(('  {0,-12} 风险:{1,-7} {2}' -f $k, $p.risk, $p.desc))
    }
    $null = $sb.AppendLine('')
    $null = $sb.AppendLine('【命令 kind】commands[] 中每条命令的 kind 取值')
    foreach ($k in $script:BB_CommandKinds.Keys) {
        $null = $sb.AppendLine(('  {0,-9} {1}' -f $k, $script:BB_CommandKinds[$k]))
    }
    $null = $sb.AppendLine('')
    $null = $sb.AppendLine('【界面控件类型】ui.fields[] 中 type 取值')
    foreach ($k in $script:BB_FieldTypes.Keys) {
        $f = $script:BB_FieldTypes[$k]
        $null = $sb.AppendLine(('  {0,-8} {1} {2}' -f $k, $f.desc, $f.extra))
    }
    $null = $sb.AppendLine('')
    $null = $sb.AppendLine('【两种常用写法】')
    $null = $sb.AppendLine('')
    $null = $sb.AppendLine('写法 A —— ui 表单式（推荐，不弹独立窗口，结果显示在插件页）：')
    $null = $sb.AppendLine('  "ui": {')
    $null = $sb.AppendLine('    "fields":  [ { "key":"url", "label":"链接", "type":"text", "required":true } ],')
    $null = $sb.AppendLine('    "actions": [ { "id":"run", "label":"开始", "script":"scripts/run.ps1",')
    $null = $sb.AppendLine('                   "args": { "Silent":"true", "Url":"url" } } ]')
    $null = $sb.AppendLine('  }')
    $null = $sb.AppendLine('  说明：args 的值写字段 key 就取表单值，写别的就当字面值传。')
    $null = $sb.AppendLine('')
    $null = $sb.AppendLine('写法 B —— 直接跑脚本：')
    $null = $sb.AppendLine('  "commands": [ { "id":"run", "label":"立即执行", "kind":"command",')
    $null = $sb.AppendLine('                  "target":"run:scripts/run.ps1" } ]')
    $null = $sb.AppendLine('')
    $null = $sb.AppendLine('写法 C —— 在「更多」页挂入口（需声明 ui:page 权限）：')
    $null = $sb.AppendLine('  "ui": { "moreEntries": [ { "id":"scan", "title":"日志扫描",')
    $null = $sb.AppendLine('            "description":"扫一遍实例日志，圈出崩溃原因", "kind":"script",')
    $null = $sb.AppendLine('            "target":"scripts/scan.ps1" } ] }')
    $null = $sb.AppendLine('  说明：kind 为 url（打开链接）或 script（跑包内脚本）；更多页卡片与左侧')
    $null = $sb.AppendLine('')
    $null = $sb.AppendLine('【Mixin 脚本（类似 Fabric Mixin，需声明 mixin 权限）】')
    $null = $sb.AppendLine('  "permissions": ["mixin"],')
    $null = $sb.AppendLine('  "entry": "mixins/main.js",')
    $null = $sb.AppendLine('  "mixins": ["mixins/main.js"]      // 字符串或数组；.js 的 entry 也会自动加载')
    $null = $sb.AppendLine('  脚本示例：')
    $null = $sb.AppendLine('    BlockBox.on("launch.command", function (ctx) { ctx.args.push("-Ddemo=1"); });')
    $null = $sb.AppendLine('    BlockBox.on("app.ready", function () { BlockBox.find("launchGameBtn").setText("开始"); });')
    $null = $sb.AppendLine('  常用挂载点：')
    $null = $sb.AppendLine('    app.ready / ui.page.shown（事件，ctx 里有页面信息）')
    $null = $sb.AppendLine('    launch.before（可改 extraGameArgs、ctx.cancel("原因")）')
    $null = $sb.AppendLine('    launch.command（改 ctx.args，即最终启动参数）')
    $null = $sb.AppendLine('    theme.stylesheet（改 ctx.stylesheet）、download.url（改 ctx.url / cancel）')
    $null = $sb.AppendLine('  API：BlockBox.on / mixin、emit、log、notify、openUrl、getSetting / setSetting、')
    $null = $sb.AppendLine('       readFile / writeFile / exists / listDir / removeFile、http({url, method, headers, body})、')
    $null = $sb.AppendLine('       find("控件名")、window()；控件对象：text / setText、visible、enabled、click()、')
    $null = $sb.AppendLine('       prop / setProp、invoke(方法, 参数数组)、on(信号, 函数)、addButton(文字, 函数)')
    $null = $sb.AppendLine('  停用 / 删除插件后脚本立即停止，改过的控件属性与追加的按钮会恢复。')
    $null = $sb.AppendLine('【脚本约定】')
    $null = $sb.AppendLine('  - 用 param() 接收参数，宿主以 -Name value 形式传入；')
    $null = $sb.AppendLine('  - 加 [switch]$Silent，静默模式下不要弹窗，用 Write-Output 输出结果；')
    $null = $sb.AppendLine('  - 脚本需保存为 UTF-8 BOM，避免中文乱码。')
    return $sb.ToString()
}
