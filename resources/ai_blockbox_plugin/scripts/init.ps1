# ============================================================================
#  AI 方块盒子插件编写工具 —— bb_plugin_init
#  新建一个方块盒子插件工程（plugin.json + 默认脚本/样式/Mixin + 图标 + README）
# ============================================================================

$ErrorActionPreference = 'Stop'

. (Join-Path $PSScriptRoot 'lib/bb.ps1')

function Get-RecommendedPermissions([string]$Text) {
    $t = "$Text".ToLowerInvariant()
    $perms = New-Object System.Collections.Generic.List[string]
    $rules = @(
        @{ words = @('下载','网络','联网','在线','获取','update','download','http','api','搜索','网页'); perm = 'network' }
        @{ words = @('清理','删除','写入','修改','保存','导出','生成文件','delete','clean','write'); perm = 'file:write' }
        @{ words = @('读取','查看','扫描','列出','分析','read','scan','list','info'); perm = 'file:read' }
        @{ words = @('注册表','registry','hosts'); perm = 'registry' }
        @{ words = @('关机','重启','服务','系统','system','shutdown'); perm = 'system' }
        @{ words = @('管理员','提权','admin','uac'); perm = 'admin' }
        @{ words = @('主题','样式','皮肤','美化','style','theme','skin'); perm = 'ui:style' }
        @{ words = @('更多页','更多入口','moreentries','ui:page'); perm = 'ui:page' }
        @{ words = @('ai 工具','ai工具','aitools','给 ai 调用','给ai调用'); perm = 'ai:tool' }
        @{ words = @('mixin','钩子','挂载点'); perm = 'mixin' }
    )
    foreach ($rule in $rules) {
        foreach ($w in $rule.words) {
            if ($t.Contains($w.ToLowerInvariant())) {
                if (-not $perms.Contains($rule.perm)) { $perms.Add($rule.perm) }
                break
            }
        }
    }
    if ($perms.Count -eq 0) { $perms.Add('file:read') }
    return @($perms)
}

function Get-SafeScriptBase([string]$Source, [string]$Fallback = 'action') {
    $base = [System.IO.Path]::GetFileNameWithoutExtension($Source.Trim())
    if ([string]::IsNullOrWhiteSpace($base)) { $base = $Source.Trim() }
    $sb = New-Object System.Text.StringBuilder
    foreach ($ch in $base.ToCharArray()) {
        if (($ch -ge 'a' -and $ch -le 'z') -or ($ch -ge 'A' -and $ch -le 'Z') -or
            ($ch -ge '0' -and $ch -le '9') -or $ch -eq '_' -or $ch -eq '-') {
            $null = $sb.Append($ch)
        } elseif ($ch -eq ' ') {
            $null = $sb.Append('_')
        }
    }
    $r = $sb.ToString().Trim('_', '-').ToLowerInvariant()
    if ([string]::IsNullOrWhiteSpace($r)) { return $Fallback }
    return $r
}

function ConvertTo-PluginActionDefs($ActionsValue) {
    $items = @()
    foreach ($line in @(Get-StringArray $ActionsValue)) {
        foreach ($part in ($line -split "[\r\n;|]+")) {
            $l = $part.Trim()
            if ($l -eq '') { continue }
            if ($l -match '^(.*?)\s*[=:：]\s*(.+)$') {
                $label = $Matches[1].Trim()
                $scriptName = $Matches[2].Trim()
            } else {
                $label = $l
                $scriptName = ''
            }
            if ([string]::IsNullOrWhiteSpace($label)) { $label = '运行' }
            if ([string]::IsNullOrWhiteSpace($scriptName)) {
                $scriptName = (Get-SafeScriptBase $label 'action') + '.ps1'
            }
            $scriptName = $scriptName.Replace('\', '/')
            if ($scriptName -notmatch '\.(ps1|bat|cmd)$') {
                if ($scriptName -match '\.[A-Za-z0-9]+$') {
                    throw ('动作脚本只支持 .ps1 / .bat / .cmd：' + $scriptName)
                }
                $scriptName += '.ps1'
            }
            if ($scriptName -notmatch '^scripts/') {
                $scriptName = 'scripts/' + $scriptName
            }
            $items += @{
                id     = Get-SafeScriptBase (Split-Path -Leaf $scriptName) 'action'
                label  = $label
                script = $scriptName
            }
        }
    }
    return $items
}

function Write-ActionSkeleton([string]$fullPath, [string]$label, [string]$pluginName) {
    $ext = ([System.IO.Path]::GetExtension($fullPath)).ToLowerInvariant()
    if ($ext -eq '.bat' -or $ext -eq '.cmd') {
        $text = "@echo off`r`nchcp 65001 >nul`r`necho $label - $pluginName`r`necho 请在 $fullPath 里实现具体功能`r`n"
        Write-PluginText $fullPath $text $false
        return
    }
    $code = @"
# ============================================================
#  $label —— $pluginName
#  由方块盒子 AI 助手的 bb_plugin_init 生成，请在这里实现具体逻辑。
#
#  约定：
#    - 宿主会自动追加 -Silent；界面字段以 -<参数名> <值> 传入
#    - 静默模式下不要弹窗，用 Write-Output 输出结果
# ============================================================
param(
    [switch]`$Silent,
    [string]`$InputValue = ''
)

`$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::Default

if (-not `$Silent) {
    Write-Host '$label - $pluginName' -ForegroundColor Cyan
    Write-Host ''
}

# ---- 在这里实现插件功能 ----

Write-Output "插件「$pluginName」的「$label」已执行。"
Write-Output "收到参数 InputValue = `$InputValue"

if (-not `$Silent) {
    Write-Host ''
    Read-Host '按回车键退出'
}
"@
    Write-PluginText $fullPath $code $false
}

try {
    $req = Get-BbArgs ''
    if ($null -eq $req) { throw '缺少参数：至少需要 plugin_id 和 name。' }

    $pluginId = To-Str (Get-Prop $req 'plugin_id' '')
    $name = To-Str (Get-Prop $req 'name' '')
    if ($pluginId -eq '') { throw '缺少 plugin_id（插件唯一 id，例如 quick_tools）。' }
    if ($name -eq '') { throw '缺少 name（插件显示名称）。' }
    if ($name.Length -gt 80) { $name = $name.Substring(0, 80) }
    if ($pluginId -notmatch '^[a-z][a-z0-9_-]{0,63}$') {
        throw 'plugin_id 不合法：必须以小写字母开头，只能用 a-z、0-9、下划线和连字符，最长 64 个字符。'
    }

    $kind = To-Str (Get-Prop $req 'kind' 'script').ToLowerInvariant()
    if ($kind -eq '') { $kind = 'script' }
    if (@('script', 'style', 'mixin') -notcontains $kind) {
        throw 'kind 只能是 script、style 或 mixin（native 插件只能由启动器内置提供，AI 不能生成）。'
    }

    $version = To-Str (Get-Prop $req 'version' '1.0.0')
    if ($version -eq '') { $version = '1.0.0' }
    if ($version -notmatch '^[0-9A-Za-z][0-9A-Za-z._+\-]*$') {
        throw 'version 不合法：例如 1.0.0、0.2.1-beta。'
    }

    $author = To-Str (Get-Prop $req 'author' '')
    if ($author -eq '') {
        try { $author = [Environment]::UserName } catch { }
        if ($author -eq '') { $author = 'BlockBox Player' }
    }

    $description = To-Str (Get-Prop $req 'description' '')
    if ($description -eq '') { $description = '由方块盒子 AI 助手生成的插件。' }
    if ($description.Length -gt 500) { $description = $description.Substring(0, 500) }

    $knownPermissions = @('file:read', 'file:write', 'registry', 'network', 'admin', 'system', 'ui:style', 'ui:page', 'ai:tool', 'mixin')
    $permList = New-Object System.Collections.Generic.List[string]
    $rawPermissions = @(Get-StringArray (Get-Prop $req 'permissions' $null))
    foreach ($rp in $rawPermissions) {
        foreach ($token in ($rp -split '[,;，、\s]+')) {
            $pt = $token.Trim().ToLowerInvariant()
            if ($pt -eq '') { continue }
            if ($knownPermissions -notcontains $pt) {
                Write-Output ('提醒：忽略无法识别的权限 token：' + $pt)
                continue
            }
            if (-not $permList.Contains($pt)) { $permList.Add($pt) }
        }
    }
    if ($permList.Count -eq 0) {
        foreach ($p in @(Get-RecommendedPermissions "$name $description")) { $permList.Add($p) }
    }
    if ($kind -eq 'style' -and -not $permList.Contains('ui:style')) { $permList.Add('ui:style') }
    if ($kind -eq 'mixin' -and -not $permList.Contains('mixin')) { $permList.Add('mixin') }

    $dirArg = To-Str (Get-Prop $req 'dir' '')
    if ($dirArg -eq '') {
        $projectDir = [System.IO.Path]::GetFullPath((Join-Path (Get-ProjectsDir) $pluginId))
    } else {
        $projectDir = Resolve-PluginProjectDir $dirArg
    }
    if (-not (Test-BbPathAllowed $projectDir)) {
        throw ('工作区限制：这个工程目录不在允许的范围内：' + $projectDir + '。请用 dir 指定一个允许的目录，或让用户调整工作区限制。')
    }
    if (Test-Path -LiteralPath $projectDir -PathType Leaf) {
        throw ('目标路径是一个文件，不是目录：' + $projectDir)
    }
    $force = To-Bool (Get-Prop $req 'force' $false) $false
    if (Test-Path -LiteralPath $projectDir -PathType Container) {
        $existing = @(Get-ChildItem -LiteralPath $projectDir -Force -ErrorAction SilentlyContinue)
        if ($existing.Count -gt 0 -and -not $force) {
            throw ('目标目录已经有文件了：' + $projectDir + '。换个目录，或传 force=true 覆盖同名文件。')
        }
    }
    $null = New-Item -ItemType Directory -Path $projectDir -Force

    # ---- 图标（生成失败时不声明 icon，插件仍可用）----
    $iconPath = Join-Path $projectDir 'assets\icon.png'
    $iconOk = $false
    try {
        $letter = if ($name.Length -gt 0) { $name.Substring(0, 1) } else { 'P' }
        New-PluginIcon -Path $iconPath -Letter $letter -Seed $pluginId
        $iconOk = Test-Path -LiteralPath $iconPath -PathType Leaf
    } catch {
        Write-Output ('提醒：图标生成失败（' + $_.Exception.Message + '），插件仍可正常使用。')
    }

    # ---- 动作按钮 ----
    $actionDefs = @()
    $rawActions = Get-Prop $req 'actions' $null
    if ($null -ne $rawActions) {
        $actionDefs = @(ConvertTo-PluginActionDefs $rawActions)
    }
    if ($actionDefs.Count -eq 0 -and $kind -eq 'script') {
        $actionDefs = @(@{ id = 'run'; label = '运行插件'; script = 'scripts/run.ps1' })
    }
    # 同一个脚本只保留一个动作，避免 id 重复
    $seenScripts = @{}
    $uniqueActions = @()
    foreach ($a in $actionDefs) {
        $key = $a.script.ToLowerInvariant()
        if ($seenScripts.ContainsKey($key)) { continue }
        $seenScripts[$key] = $true
        $uniqueActions += $a
    }
    $actionDefs = $uniqueActions

    # ---- 样式 / Mixin 的单文件 ----
    $styleArg = To-Str (Get-Prop $req 'style' '')
    if ($kind -eq 'style' -and $styleArg -eq '') {
        Write-PluginText (Join-Path $projectDir 'styles\theme.qss') "/* 样式示例：启用后追加到启动器样式表末尾，可覆盖内置主题。 */`r`n/* 支持 @PRIMARY@、@BG_CARD@、@TEXT_PRIMARY@、@BORDER@ 等占位符。 */`r`n/* 在这里写 QSS 规则，例如： */`r`n/* QPushButton#launchGameBtn { border-radius: 16px; } */`r`n" $false
    }
    if ($kind -eq 'mixin') {
        $js = @"
// $name —— Mixin 入口由 bb_plugin_init 生成。
// 通过全局 BlockBox 挂接启动器钩子（类似 Fabric Mixin），常用挂载点见 bb_plugin_guide。
BlockBox.on("app.ready", function (ctx) {
    BlockBox.log("$name 已加载");
});

// 启动游戏时给 JVM 追加参数（不需要可以删掉）
BlockBox.on("launch.command", function (ctx) {
    if (Array.isArray(ctx.args)) {
        ctx.args.push("-Dblockbox.mixin.$pluginId=true");
    }
});
"@
        Write-PluginText (Join-Path $projectDir 'mixins\main.js') $js $false
    }

    # ---- 脚本骨架 ----
    foreach ($a in $actionDefs) {
        $scriptFull = Resolve-PluginProjectPath $projectDir $a.script $true
        Write-ActionSkeleton $scriptFull $a.label $name
    }

    # ---- plugin.json ----
    $manifest = [ordered]@{
        id            = $pluginId
        name          = $name
        version       = $version
        author        = $author
        description   = $description
        icon          = 'assets/icon.png'
        apiVersion    = '1.0'
        minApiVersion = '1.0'
        kind          = $kind
        category      = '工具'
        license       = 'MIT'
        homepage      = ''
        updateUrl     = ''
        tags          = @('工具')
        dependencies  = @()
        permissions   = @($permList)
        settings      = @()
    }
    if (-not $iconOk) { $manifest.Remove('icon') }

    $entry = ''
    if ($kind -eq 'mixin') {
        $entry = 'mixins/main.js'
    } elseif ($actionDefs.Count -gt 0) {
        $entry = $actionDefs[0].script
    }
    if ($entry -ne '') { $manifest['entry'] = $entry }

    if ($kind -eq 'style') {
        if ($styleArg -ne '') {
            $manifest['style'] = $styleArg
        } else {
            $manifest['style'] = [ordered]@{ qss = ''; file = 'styles/theme.qss' }
        }
        $manifest['category'] = '美化'
        $manifest['tags'] = @('美化')
    }
    if ($kind -eq 'mixin') {
        $manifest['mixins'] = @('mixins/main.js')
        $manifest['category'] = '开发者'
        $manifest['tags'] = @('Mixin', '开发者')
    }

    if ($actionDefs.Count -gt 0) {
        $uiActionList = @()
        $cmdList = @()
        foreach ($a in $actionDefs) {
            $uiActionList += [ordered]@{
                id     = $a.id
                label  = $a.label
                script = $a.script
                args   = [ordered]@{ Silent = 'true'; InputValue = 'inputValue' }
                risk   = 'medium'
            }
            $cmdList += [ordered]@{
                id     = $a.id
                label  = $a.label
                kind   = 'command'
                target = 'run:' + $a.script
                risk   = 'medium'
            }
        }
        $manifest['commands'] = @($cmdList)
        $manifest['ui'] = [ordered]@{
            fields = @([ordered]@{
                key         = 'inputValue'
                label       = '输入内容'
                type        = 'text'
                default     = ''
                placeholder = '按插件需要填写，可删掉这个字段'
                required    = $false
            })
            actions = @($uiActionList)
        }
    }

    $manifestPath = Join-Path $projectDir 'plugin.json'
    Write-PluginText $manifestPath ($manifest | ConvertTo-Json -Depth 20) $false

    # ---- README ----
    $actionLines = @()
    foreach ($a in $actionDefs) { $actionLines += ('| ' + $a.label + ' | `' + $a.script + '` |') }
    $actionTable = if ($actionLines.Count -gt 0) { ($actionLines -join "`r`n") } else { '（无按钮；可通过 Mixin / 样式生效）' }
    $readme = @"
# $name

- **ID**：$pluginId
- **版本**：$version
- **作者**：$author
- **描述**：$description
- **类型**：$kind
- **权限**：$($permList -join ', ')

## 功能

| 按钮 | 脚本 |
| --- | --- |
$actionTable

## 目录结构

~~~
$pluginId/
├── plugin.json       插件清单（包内必需）
├── scripts/          工具脚本
├── assets/icon.png   插件图标
└── README.md         本说明
~~~

## 使用

在方块盒子「插件」页导入 `$pluginId.BlockBox`，或让 AI 助手用 `bb_plugin_install` 安装。
"@
    Write-PluginText (Join-Path $projectDir 'README.md') $readme $false

    try { Set-LastProject $projectDir } catch { }

    Write-Output '已创建方块盒子插件工程'
    Write-Output ''
    Write-Output ('工程目录：' + $projectDir)
    Write-Output ('插件 id：' + $pluginId)
    Write-Output ('显示名称：' + $name)
    Write-Output ('类型：' + $kind)
    Write-Output ('权限：' + ($(if ($permList.Count -gt 0) { $permList -join ', ' } else { '（无）' })))
    Write-Output ''
    $fileRows = @(Get-ChildItem -LiteralPath $projectDir -Recurse -File -Force -ErrorAction SilentlyContinue |
        ForEach-Object {
            $rel = $_.FullName.Substring($projectDir.Length).TrimStart('\', '/').Replace('\', '/')
            $rel + ' | ' + (Format-ReadableSize $_.Length)
        } | Sort-Object)
    if ($fileRows.Count -gt 0) {
        Write-Output ('工程文件（' + $fileRows.Count + ' 个）：')
        foreach ($r in $fileRows) { Write-Output ('  ' + $r) }
    }
    Write-Output ''
    Write-Output '下一步：先 bb_plugin_read 看清单，再 bb_plugin_write 写脚本和资源 → bb_plugin_check → bb_plugin_build → bb_plugin_install。'
    Write-Output '不确定写法时先调用 bb_plugin_guide。'
    Write-Output ''
    $validation = Invoke-PluginValidator $projectDir
    if ($validation.Output -ne '') {
        Write-Output '初始校验：'
        Write-Output $validation.Output
    }
    exit 0
} catch {
    Write-Output ('新建失败：' + $_.Exception.Message)
    exit 0
}
