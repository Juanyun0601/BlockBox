# ============================================================
#  validate_plugin.ps1 —— 校验方块盒子插件是否合规
#
#  检查清单字段、权限声明、脚本引用、敏感操作越权、包结构，
#  输出人类可读的问题列表与机器可解析的 RESULT 行。
#
#  用法：
#    powershell -NoProfile -ExecutionPolicy Bypass -File validate_plugin.ps1 `
#      -Silent -Path <插件目录 或 .BlockBox 文件>
#
#  退出码：0 = 通过（可能有警告），1 = 有错误
# ============================================================
param(
    [switch]$Silent,
    [string]$Path = ''
)

$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::Default

. (Join-Path $PSScriptRoot 'spec.ps1')

$script:Errors   = New-Object System.Collections.Generic.List[string]
$script:Warnings = New-Object System.Collections.Generic.List[string]
$script:Infos    = New-Object System.Collections.Generic.List[string]

function Get-Prop {
    <# 安全读取对象属性：字段缺失时返回 $null，不触发 StrictMode 报错 #>
    param($Obj, [string]$Key)
    if ($null -eq $Obj) { return $null }
    $p = $Obj.PSObject.Properties[$Key]
    if ($null -eq $p) { return $null }
    return $p.Value
}

function Add-Err  { param([string]$m) $script:Errors.Add($m) }
function Add-Warn { param([string]$m) $script:Warnings.Add($m) }
function Add-Info { param([string]$m) $script:Infos.Add($m) }

# ============================================================
# 把 .BlockBox 解压到临时目录，返回可检查的目录
# ============================================================
function Expand-IfPackage {
    param([string]$Target, [ref]$TempRoot)
    if (Test-Path $Target -PathType Container) { return $Target }
    if (-not (Test-Path $Target -PathType Leaf)) { return '' }

    Add-Type -AssemblyName System.IO.Compression | Out-Null
    Add-Type -AssemblyName System.IO.Compression.FileSystem | Out-Null
    $tmp = Join-Path ([System.IO.Path]::GetTempPath()) ("bb_validate_" + [Guid]::NewGuid().ToString('N'))
    $null = New-Item -ItemType Directory -Path $tmp -Force
    $TempRoot.Value = $tmp
    try {
        [System.IO.Compression.ZipFile]::ExtractToDirectory($Target, $tmp)
    } catch {
        Add-Err "无法解压插件包：$($_.Exception.Message)"
        return ''
    }

    # 包根可能就是 plugin.json，也可能外面套了一层目录
    if (Test-Path (Join-Path $tmp 'plugin.json')) { return $tmp }
    $sub = Get-ChildItem -Path $tmp -Directory | Where-Object { Test-Path (Join-Path $_.FullName 'plugin.json') }
    if ($sub.Count -ge 1) {
        Add-Warn "包内 plugin.json 不在根目录（位于 $($sub[0].Name)/），宿主将无法识别；请重新打包，使 plugin.json 位于包根。"
        return $sub[0].FullName
    }
    Add-Err '插件包内缺少 plugin.json（包根必须包含此文件）。'
    return $tmp
}

# ============================================================
# 主校验逻辑
# ============================================================
function Invoke-Validate {
    param([string]$Target)

    if ([string]::IsNullOrWhiteSpace($Target)) {
        Add-Err '未指定要校验的插件路径（-Path）。'
        return
    }

    $tempRoot = ''
    $dir = Expand-IfPackage -Target $Target -TempRoot ([ref]$tempRoot)
    if ([string]::IsNullOrWhiteSpace($dir)) {
        Add-Err "路径不存在：$Target"
        return
    }

    $manifestPath = Join-Path $dir 'plugin.json'
    if (-not (Test-Path $manifestPath)) { return }  # Expand-IfPackage 已记录错误

    # ---- 解析 JSON ----
    $raw = [System.IO.File]::ReadAllText($manifestPath, [System.Text.Encoding]::UTF8)
    $raw = $raw.TrimStart([char]0xFEFF)
    $manifest = $null
    try {
        $manifest = $raw | ConvertFrom-Json
    } catch {
        Add-Err "plugin.json 不是合法 JSON：$($_.Exception.Message)"
        return
    }
    Add-Info 'plugin.json 解析通过。'

    # ---- 编码检查 ----
    $bytes = [System.IO.File]::ReadAllBytes($manifestPath)
    if ($bytes.Length -ge 3 -and $bytes[0] -eq 0xEF -and $bytes[1] -eq 0xBB -and $bytes[2] -eq 0xBF) {
        Add-Info 'plugin.json 编码为 UTF-8 BOM（推荐）。'
    } else {
        Add-Warn 'plugin.json 未使用 UTF-8 BOM 编码，中文可能显示为乱码；建议另存为「UTF-8 带签名」。'
    }

    # ---- 必填字段 ----
    foreach ($field in @('id', 'name', 'version')) {
        $val = $manifest.PSObject.Properties[$field]
        if ($null -eq $val -or [string]::IsNullOrWhiteSpace("$($val.Value)")) {
            Add-Err "缺少必填字段：$field"
        }
    }

    # ---- id 合法性 ----
    $pluginId = "$(Get-Prop $manifest 'id')"
    if (-not [string]::IsNullOrWhiteSpace($pluginId)) {
        if ($pluginId -notmatch '^[A-Za-z0-9_\-]+$') {
            Add-Err "id 只能包含英文字母、数字、下划线或连字符，当前为「$pluginId」。"
        }
        if ($pluginId -ne $pluginId.ToLower()) {
            Add-Warn "id 建议使用小写，当前为「$pluginId」。"
        }
        if ($pluginId -match '^\d') {
            Add-Warn "id 以数字开头，部分场景可能出问题，建议以字母开头。"
        }
    }

    # ---- version 语义化 ----
    $ver = "$(Get-Prop $manifest 'version')"
    if (-not [string]::IsNullOrWhiteSpace($ver) -and $ver -notmatch '^\d+\.\d+(\.\d+)?([\-\+].+)?$') {
        Add-Warn "version「$ver」不是常见的语义化版本（建议 1.0.0 形式）。"
    }

    # ---- kind ----
    $kind = "$(Get-Prop $manifest 'kind')"
    if ([string]::IsNullOrWhiteSpace($kind)) { $kind = 'script' }
    if ($kind -notin @('script', 'native', 'style', 'mixin')) {
        Add-Err "kind 取值必须是 script / native / style / mixin，当前为「$kind」。"
    }

    # ---- 未知字段提示 ----
    $knownFields = @($script:BB_ManifestFields.Keys)
    foreach ($p in $manifest.PSObject.Properties) {
        if ($p.Name -notin $knownFields) {
            Add-Warn "清单包含宿主不认识的字段「$($p.Name)」，将被忽略。"
        }
    }

    # ---- 权限 ----
    $perms = @()
    $perms = @(Get-Prop $manifest 'permissions')
    $knownPerms = @($script:BB_Permissions.Keys)
    $declaredPerms = @()
    foreach ($p in $perms) {
        $token = "$p".Trim().ToLower()
        if ([string]::IsNullOrWhiteSpace($token)) { continue }
        $declaredPerms += $token
        if ($token -notin $knownPerms) {
            Add-Err "未知权限 token「$token」；可用：$($knownPerms -join ', ')。"
        }
    }
    if ($declaredPerms.Count -gt 0) { Add-Info "已声明权限：$($declaredPerms -join ', ')" }

    # ---- style 需要 ui:style ----
    $styleVal = $manifest.PSObject.Properties['style']
    if ($null -ne $styleVal -and $null -ne $styleVal.Value) {
        if ($declaredPerms -notcontains 'ui:style') {
            Add-Err '声明了 style（界面样式）但未声明权限「ui:style」，样式不会生效。'
        }
        $sv = $styleVal.Value
        if ($sv -is [PSCustomObject] -and $sv.PSObject.Properties['file']) {
            $styleFile = Join-Path $dir "$($sv.file)".Replace('/', '\')
            if (-not (Test-Path $styleFile)) { Add-Err "style.file 指向的文件不存在：$($sv.file)" }
        }
    }

    # ---- 脚本引用检查 ----
    $referencedScripts = New-Object System.Collections.Generic.List[string]

    function Test-ScriptRef {
        param([string]$Rel, [string]$Where)
        if ([string]::IsNullOrWhiteSpace($Rel)) { return }
        if ($Rel -match '^(run:|native://)') { $Rel = $Rel -replace '^(run:|native://)', '' }
        if ($Rel -match '^(https?://|native://)') { return }
        $full = Join-Path $dir ($Rel -replace '/', '\')
        if (-not (Test-Path $full)) {
            Add-Err "$Where 引用的文件不存在：$Rel"
        } else {
            $referencedScripts.Add($full)
            $ext = [System.IO.Path]::GetExtension($full).ToLower()
            if ($ext -notin @('.ps1', '.bat', '.cmd', '.js')) {
                Add-Warn "$Where 引用的脚本扩展名「$ext」不是宿主直接支持的（支持 .ps1/.bat/.cmd；.js 需走 Mixin）。"
            }
        }
    }

    $entryVal = Get-Prop $manifest 'entry'
    if (-not [string]::IsNullOrWhiteSpace("$entryVal") -and "$entryVal" -notmatch '^native://') {
        Test-ScriptRef "$entryVal" 'entry'
    }

    # ---- Mixin 脚本（mixins）----
    $mixinsVal = Get-Prop $manifest 'mixins'
    if ($null -ne $mixinsVal) {
        if ($declaredPerms -notcontains 'mixin') {
            Add-Err '声明了 mixins（Mixin 脚本）但未声明权限「mixin」，脚本不会加载。'
        }
        $mixinFiles = @()
        if ($mixinsVal -is [string]) {
            $mixinFiles = @($mixinsVal)
        } elseif ($mixinsVal -is [System.Object[]]) {
            $mixinFiles = @($mixinsVal)
        } elseif ($mixinsVal -is [PSCustomObject]) {
            $mfilesVal = Get-Prop $mixinsVal 'files'
            if ($null -ne $mfilesVal) { $mixinFiles = @($mfilesVal) }
        }
        if ($mixinFiles.Count -eq 0) {
            Add-Warn 'mixins 字段里没有可用的脚本路径。'
        }
        foreach ($mf in $mixinFiles) {
            $mstr = "$mf".Trim()
            if ([string]::IsNullOrWhiteSpace($mstr)) { continue }
            if (-not $mstr.EndsWith('.js', [System.StringComparison]::OrdinalIgnoreCase)) {
                Add-Err "mixins 里的「$mstr」不是 .js 脚本，宿主只会加载 .js。"
                continue
            }
            if ($mstr -match '^(/|\\)' -or $mstr -match '\.\.') {
                Add-Err "mixins 里的「$mstr」必须是包内相对路径，不能是绝对路径或包含 ..。"
                continue
            }
            Test-ScriptRef $mstr 'mixins'
        }
    }
    if ($kind -eq 'mixin') {
        if ($declaredPerms -notcontains 'mixin') {
            Add-Err 'kind=mixin 的插件必须声明权限「mixin」。'
        }
        $hasMixinScript = ($null -ne $mixinsVal) -or ("$entryVal".EndsWith('.js', [System.StringComparison]::OrdinalIgnoreCase))
        if (-not $hasMixinScript) {
            Add-Err 'kind=mixin 的插件需要提供 mixins（或 .js 的 entry）。'
        }
    }

    # ---- 插件私有变量（vars）与 AI 工具（aiTools）----
    $varsVal = Get-Prop $manifest 'vars'
    $knownVars = @('token', 'port', 'data', 'app')
    if ($null -ne $varsVal) {
        if ($varsVal -is [PSCustomObject]) {
            foreach ($vp in $varsVal.PSObject.Properties) {
                if ($vp.Name -notin @('token', 'port', 'data', 'app')) { $knownVars += $vp.Name }
            }
        } elseif ($varsVal -is [System.Collections.IDictionary]) {
            foreach ($k in $varsVal.Keys) {
                if ("$k" -notin @('token', 'port', 'data', 'app')) { $knownVars += "$k" }
            }
        } else {
            Add-Err 'vars 必须是 JSON 对象（键值都是字符串）。'
        }
    }
    $aiToolsVal = Get-Prop $manifest 'aiTools'
    if ($null -ne $aiToolsVal) {
        if ($declaredPerms -notcontains 'ai:tool') {
            Add-Err '声明了 aiTools（AI 工具）但未声明权限「ai:tool」，这些工具不会注入 AI 助手。'
        }
        $seenAiToolNames = @()
        foreach ($tool in @($aiToolsVal)) {
            if ($null -eq $tool) { continue }
            $toolName = "$(Get-Prop $tool 'name')".Trim()
            if ($toolName -eq '') { Add-Err 'aiTools[] 中存在缺少 name 的条目。'; continue }
            if ($toolName -notmatch '^[A-Za-z0-9_-]{1,64}$') {
                Add-Err "AI 工具名「$toolName」不合法：只能包含 ASCII 字母、数字、下划线和连字符，长度 1~64。"
            }
            if ($seenAiToolNames -contains $toolName) {
                Add-Warn "AI 工具名「$toolName」重复，后面的同名工具会被宿主跳过。"
            }
            $seenAiToolNames += $toolName
            $toolDesc = "$(Get-Prop $tool 'description')"
            if ([string]::IsNullOrWhiteSpace($toolDesc)) {
                Add-Warn "AI 工具「$toolName」缺少 description，模型可能不知道什么时候该调用它。"
            }
            $toolScript = Get-Prop $tool 'script'
            $toolHttp = Get-Prop $tool 'http'
            $hasScript = ($null -ne $toolScript) -and ("$toolScript".Trim() -ne '')
            $hasHttp = ($null -ne $toolHttp)
            if ($hasScript -and $hasHttp) {
                Add-Err "AI 工具「$toolName」同时声明了 script 和 http，宿主只会按其中一种执行。"
            }
            if (-not $hasScript -and -not $hasHttp) {
                Add-Err "AI 工具「$toolName」需要 script（包内脚本）或 http（宿主发起请求）之一。"
            }
            if ($hasScript) { Test-ScriptRef "$toolScript" "AI 工具「$toolName」" }
            if ($hasHttp) {
                if ($toolHttp -is [string]) {
                    Add-Err "AI 工具「$toolName」的 http 必须是对象（method/url/headers/body）。"
                } else {
                    $httpUrl = "$(Get-Prop $toolHttp 'url')".Trim()
                    if ($httpUrl -eq '') {
                        Add-Err "AI 工具「$toolName」的 http.url 不能为空。"
                    } elseif ($httpUrl -notmatch '^https?://' -and $httpUrl -notmatch '^\{[A-Za-z0-9_.\-]+\}') {
                        Add-Err "AI 工具「$toolName」的 http.url 只支持 http/https，或按占位符拼出来的 http/https 地址：$httpUrl"
                    }
                    $httpText = $httpUrl
                    $httpHeaders = Get-Prop $toolHttp 'headers'
                    if ($httpHeaders -is [PSCustomObject]) {
                        foreach ($h in $httpHeaders.PSObject.Properties) {
                            $httpText += "`n" + $h.Name + '=' + "$($h.Value)"
                        }
                    } elseif ($httpHeaders -is [System.Collections.IDictionary]) {
                        foreach ($hk in $httpHeaders.Keys) { $httpText += "`n" + "$hk" + '=' + "$($httpHeaders[$hk])" }
                    }
                    $httpBody = Get-Prop $toolHttp 'body'
                    if ($null -ne $httpBody) {
                        if ($httpBody -is [string]) {
                            $httpText += "`n" + $httpBody
                        } else {
                            try { $httpText += "`n" + ($httpBody | ConvertTo-Json -Depth 8 -Compress) } catch { }
                        }
                    }
                    foreach ($m in [regex]::Matches($httpText, '\{plugin\.([A-Za-z0-9_\-]+)\}')) {
                        $varKey = $m.Groups[1].Value
                        if ($knownVars -notcontains $varKey) {
                            Add-Err "AI 工具「$toolName」引用了未声明的变量 {plugin.$varKey}；请在清单 vars 里声明，或用保留键 token/port/data/app。"
                        }
                    }
                }
            }
            $toolParams = Get-Prop $tool 'parameters'
            if ($null -ne $toolParams) {
                if ($toolParams -is [string] -or $toolParams -is [ValueType] -or $toolParams -is [System.Array]) {
                    Add-Warn "AI 工具「$toolName」的 parameters 应为 JSON Schema 对象。"
                }
            }
        }
    }

    foreach ($c in @(Get-Prop $manifest 'commands')) {
        if ($null -eq $c) { continue }
        $cid   = "$(Get-Prop $c 'id')"
        $clbl  = "$(Get-Prop $c 'label')"
        $ck    = "$(Get-Prop $c 'kind')"
        $crk   = "$(Get-Prop $c 'risk')"
        $ctgt  = "$(Get-Prop $c 'target')"
        if ([string]::IsNullOrWhiteSpace($cid)) { Add-Err 'commands[] 中存在缺少 id 的条目。' }
        if ([string]::IsNullOrWhiteSpace($clbl)) { Add-Warn "命令「$cid」缺少 label（显示名称）。" }
        if (-not [string]::IsNullOrWhiteSpace($ck) -and -not $BB_CommandKinds.ContainsKey($ck)) {
            Add-Err "命令「$cid」的 kind「$ck」无效；可用：$($BB_CommandKinds.Keys -join ', ')。"
        }
        if (-not [string]::IsNullOrWhiteSpace($crk) -and $crk -notin $BB_RiskLevels) {
            Add-Err "命令「$cid」的 risk「$crk」无效；可用：low / medium / high。"
        }
        if (-not [string]::IsNullOrWhiteSpace($ctgt)) {
            Test-ScriptRef $ctgt "命令「$cid」"
        }
    }

    # ---- ui 检查 ----
    $ui = Get-Prop $manifest 'ui'
    if ($null -ne $ui) {
        $fieldKeys = @()
        foreach ($f in @(Get-Prop $ui 'fields')) {
            if ($null -eq $f) { continue }
            $fk = "$(Get-Prop $f 'key')"
            if ([string]::IsNullOrWhiteSpace($fk)) { Add-Err 'ui.fields[] 中存在缺少 key 的条目。'; continue }
            $fieldKeys += $fk
            $ft = "$(Get-Prop $f 'type')"
            if ([string]::IsNullOrWhiteSpace($ft)) { $ft = 'text' }
            if (-not $BB_FieldTypes.ContainsKey($ft)) {
                Add-Err "字段「$fk」的 type「$ft」无效；可用：$($BB_FieldTypes.Keys -join ', ')。"
            }
            if ($ft -eq 'select') {
                # 注意：@($null).Count 在 PowerShell 中为 1，必须先判空
                $opts = Get-Prop $f 'options'
                if ($null -eq $opts -or @($opts).Count -eq 0) {
                    Add-Err "字段「$fk」是 select 类型但没有提供 options 数组。"
                }
            }
        }
        $actionCount = 0
        foreach ($a in @(Get-Prop $ui 'actions')) {
            if ($null -eq $a) { continue }
            $actionCount++
            $aid  = "$(Get-Prop $a 'id')"
            $albl = "$(Get-Prop $a 'label')"
            $as   = "$(Get-Prop $a 'script')"
            $ark  = "$(Get-Prop $a 'risk')"
            if ([string]::IsNullOrWhiteSpace($aid)) { Add-Err 'ui.actions[] 中存在缺少 id 的条目。' }
            if ([string]::IsNullOrWhiteSpace($albl)) { Add-Warn "界面动作「$aid」缺少 label（按钮文字）。" }
            if ([string]::IsNullOrWhiteSpace($as)) {
                Add-Err "界面动作「$aid」缺少 script。"
            } else {
                Test-ScriptRef $as "界面动作「$aid」"
            }
            if (-not [string]::IsNullOrWhiteSpace($ark) -and $ark -notin $BB_RiskLevels) {
                Add-Err "界面动作「$aid」的 risk「$ark」无效；可用：low / medium / high。"
            }
            # args 的值若不是字段 key，就当字面值，给出提示即可
            $aargs = Get-Prop $a 'args'
            if ($null -ne $aargs) {
                foreach ($ap in $aargs.PSObject.Properties) {
                    $v = "$($ap.Value)"
                    if ($v -notin $fieldKeys -and $v -notin @('true', 'false')) {
                        Add-Info "界面动作「$aid」参数 $($ap.Name) 使用字面值「$v」（未匹配到任何字段 key），这是允许的。"
                    }
                }
            }
        }
        # ui.moreEntries：在「更多」页添加的插件入口（需 ui:page 权限）
        $moreEntryCount = 0
        foreach ($e in @(Get-Prop $ui 'moreEntries')) {
            if ($null -eq $e) { continue }
            $moreEntryCount++
            $eid    = "$(Get-Prop $e 'id')"
            $etitle = "$(Get-Prop $e 'title')"
            $ekind  = "$(Get-Prop $e 'kind')"
            $etgt   = "$(Get-Prop $e 'target')"
            if ([string]::IsNullOrWhiteSpace($eid)) { Add-Err 'ui.moreEntries[] 中存在缺少 id 的条目。' }
            if ([string]::IsNullOrWhiteSpace($etitle)) { Add-Err "「更多」页入口「$eid」缺少 title（卡片标题）。" }
            if ($ekind -notin @('url', 'script')) {
                Add-Err "「更多」页入口「$eid」的 kind 必须是 url 或 script，当前为「$ekind」。"
            } elseif ($ekind -eq 'script') {
                Test-ScriptRef $etgt "「更多」页入口「$eid」"
            } elseif ([string]::IsNullOrWhiteSpace($etgt)) {
                Add-Err "「更多」页入口「$eid」缺少 target（链接地址）。"
            }
            $eicon = "$(Get-Prop $e 'icon')"
            if (-not [string]::IsNullOrWhiteSpace($eicon)) {
                $eiconFull = Join-Path $dir ($eicon -replace '/', '\')
                if (-not (Test-Path $eiconFull)) {
                    Add-Err "「更多」页入口「$eid」的图标不存在：$eicon"
                }
            }
        }
        if ($moreEntryCount -gt 0 -and $declaredPerms -notcontains 'ui:page') {
            Add-Err '声明了 ui.moreEntries（更多页入口）但未声明权限「ui:page」，入口不会显示。'
        }

        # ui.placements：是否在实例助手窗口里多一个「扩展」页签（需 ui:page 权限）
        $placementsVal = Get-Prop $ui 'placements'
        if ($null -ne $placementsVal) {
            $placementList = @()
            if ($placementsVal -is [string]) {
                $placementList = @($placementsVal -split '[,;，、\s]+' | Where-Object { -not [string]::IsNullOrWhiteSpace($_) })
            } else {
                $placementList = @($placementsVal)
            }
            $knownPlacements = @('pluginCard', 'instanceAssistant')
            foreach ($pl in $placementList) {
                $pls = "$pl".Trim()
                if ($pls -ne '' -and $pls -notin $knownPlacements) {
                    Add-Warn "ui.placements 里的「$pls」不是已知位置（pluginCard / instanceAssistant），宿主会忽略它。"
                }
                if ($pls -eq 'instanceAssistant' -and $declaredPerms -notcontains 'ui:page') {
                    Add-Err '声明了 ui.placements 包含 instanceAssistant（实例助手扩展页）但未声明权限「ui:page」，页签不会出现。'
                }
            }
        }

        $aiToolsForCount = Get-Prop $manifest 'aiTools'
        $aiToolCount = 0
        if ($null -ne $aiToolsForCount) { $aiToolCount = @($aiToolsForCount).Count }
        $commandsForCount = Get-Prop $manifest 'commands'
        $commandCountAll = 0
        if ($null -ne $commandsForCount) { $commandCountAll = @($commandsForCount).Count }

        if ($actionCount -eq 0 -and $moreEntryCount -eq 0 -and $aiToolCount -eq 0 -and $commandCountAll -eq 0 -and $kind -notin @('style', 'mixin')) {
            Add-Warn 'ui 存在但没有任何 actions，插件页不会显示可点的按钮。'
        }
    } else {
        $cmdCount = @(Get-Prop $manifest 'commands').Count
        if ($cmdCount -eq 0 -and $kind -notin @('native', 'style', 'mixin')) {
            Add-Warn '插件既没有 ui.actions 也没有 commands，安装后没有任何可执行入口。'
        }
    }

    # ---- 图标 ----
    $iconRel = "$(Get-Prop $manifest 'icon')"
    if (-not [string]::IsNullOrWhiteSpace($iconRel)) {
        $iconFull = Join-Path $dir ($iconRel -replace '/', '\')
        if (-not (Test-Path $iconFull)) {
            Add-Err "清单声明的图标不存在：$iconRel"
        } else {
            $len = (Get-Item $iconFull).Length
            if ($len -lt 100) { Add-Warn "图标文件过小（$len 字节），可能不是有效的 PNG。" }
            if ([System.IO.Path]::GetExtension($iconFull).ToLower() -ne '.png') {
                Add-Warn '图标建议使用 PNG 格式（128x128）。'
            }
        }
    } else {
        Add-Warn '清单未声明 icon，插件将没有图标。'
    }

    # ---- 敏感操作越权扫描 ----
    # 只看"真正会被执行的代码"：剥掉注释与字符串字面量，避免把
    # 帮助文本里出现的 shutdown / registry 等词误判为危险操作。
    $scriptFiles = Get-ChildItem -Path $dir -Recurse -File -Include *.ps1, *.bat, *.cmd, *.js -ErrorAction SilentlyContinue
    foreach ($sf in $scriptFiles) {
        $raw = ''
        try { $raw = [System.IO.File]::ReadAllText($sf.FullName, [System.Text.Encoding]::UTF8) } catch { continue }

        $content = $raw
        if ([System.IO.Path]::GetExtension($sf.FullName).ToLower() -eq '.ps1') {
            # 去掉块注释 <# ... #>、行注释 #...
            $content = [regex]::Replace($content, '(?s)<#.*?#>', ' ')
            $content = [regex]::Replace($content, '(?m)#.*$', ' ')
        } else {
            $content = [regex]::Replace($content, '(?m)(^\s*::.*$|^\s*rem\s.*$)', ' ')
        }
        # 去掉单引号与双引号字符串（保留中间的变量插值不校验，宁可少报不误报）
        $content = [regex]::Replace($content, "'[^'\r\n]*'", "'' ")
        $content = [regex]::Replace($content, '"[^"\r\n]*"', '"" ')

        foreach ($rule in $BB_SensitivePatterns) {
            if ($content -match $rule.pattern) {
                $need = $rule.need
                if ($declaredPerms -notcontains $need) {
                    Add-Err "脚本 $($sf.Name) 中检测到「$($rule.desc)」操作，但清单未声明权限「$need」——属于越权，导入时会被判为高风险。"
                } else {
                    Add-Info "脚本 $($sf.Name) 含「$($rule.desc)」操作，已正确声明权限「$need」。"
                }
            }
        }
        # 编码检查：只有 PowerShell / 批处理脚本必须带 BOM（5.1 没 BOM 会按 ANSI 读中文），
        # .js / .py 本身就是 UTF-8，加 BOM 反而多余
        $needBom = $sf.Extension -in @('.ps1', '.bat', '.cmd', '.vbs')
        $b = [System.IO.File]::ReadAllBytes($sf.FullName)
        if ($b.Length -ge 3 -and $b[0] -eq 0xEF -and $b[1] -eq 0xBB -and $b[2] -eq 0xBF) {
            Add-Info "脚本 $($sf.Name) 为 UTF-8 BOM 编码。"
        } elseif ($needBom -and $raw -match '[\u4e00-\u9fa5]') {
            Add-Warn "脚本 $($sf.Name) 含中文但未使用 UTF-8 BOM，运行时可能乱码。"
        }
    }

    # ---- 清理临时目录 ----
    if (-not [string]::IsNullOrWhiteSpace($tempRoot) -and (Test-Path $tempRoot)) {
        Remove-Item $tempRoot -Recurse -Force -ErrorAction SilentlyContinue
    }
}

# ============================================================
# 入口
# ============================================================
Invoke-Validate -Target $Path

if (-not $Silent) {
    Write-Output ''
    Write-Output '================================================================'
    Write-Output ' 插件合规校验报告'
    Write-Output '================================================================'
}
Write-Output "校验对象：$Path"
Write-Output ''

if ($script:Errors.Count -gt 0) {
    Write-Output "【错误】$($script:Errors.Count) 项 —— 必须修复，否则插件可能无法导入或运行"
    foreach ($e in $script:Errors) { Write-Output "  [错误] $e" }
    Write-Output ''
}
if ($script:Warnings.Count -gt 0) {
    Write-Output "【警告】$($script:Warnings.Count) 项 —— 建议修复"
    foreach ($w in $script:Warnings) { Write-Output "  [警告] $w" }
    Write-Output ''
}
if ($script:Infos.Count -gt 0 -and -not $Silent) {
    Write-Output "【信息】$($script:Infos.Count) 项"
    foreach ($i in $script:Infos) { Write-Output "  [信息] $i" }
    Write-Output ''
}

if ($script:Errors.Count -eq 0) {
    if ($script:Warnings.Count -eq 0) {
        Write-Output '结果：通过，完全合规，可以直接导入方块盒子。'
    } else {
        Write-Output '结果：通过，合规，可以导入（有若干建议项）。'
    }
    Write-Output "RESULT:OK|errors=0|warnings=$($script:Warnings.Count)"
    $global:BBValidateCode = 0
} else {
    Write-Output "结果：不通过，有 $($script:Errors.Count) 项错误需要修复。"
    Write-Output "RESULT:FAIL|errors=$($script:Errors.Count)|warnings=$($script:Warnings.Count)"
    $global:BBValidateCode = 1
}

# 输出全部写完后，用真实退出码告诉调用方校验结果（0=通过，1=有错误）
exit $global:BBValidateCode
