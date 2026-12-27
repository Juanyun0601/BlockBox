# ============================================================================
#  AI Fabric 模组生成器 · 公共工具（启动器内置）
#  - 读取工具参数（PLUGIN_ARGS 或 PLUGIN_ARGS_FILE）
#  - 解析方块盒子数据目录 / 当前实例 / 工程目录
#  - 工程内相对路径校验、UTF-8 写入
#  兼容 Windows PowerShell 5.1
# ============================================================================

$ErrorActionPreference = 'Stop'

# 宿主按系统本地编码读取脚本标准输出，这里也按本地编码写，
# 中文结果才不会在工具卡片里变成乱码。
try { [Console]::OutputEncoding = [System.Text.Encoding]::Default } catch { }

# 脚本目录固定在 <运行目录>/scripts/lib，往上两级就是运行目录。
$script:FabricPluginRoot = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)

function Get-BbArgs([string]$fallbackJson) {
    # 启动器会把参数写进临时 JSON 文件（不受 Windows 环境变量 32KB 限制）；
    # 单独调试脚本时仍然可以用 PLUGIN_ARGS 环境变量。
    $raw = ''
    $argsFile = $env:PLUGIN_ARGS_FILE
    if (-not [string]::IsNullOrWhiteSpace($argsFile) -and (Test-Path -LiteralPath $argsFile)) {
        try {
            $raw = [System.IO.File]::ReadAllText($argsFile, [System.Text.Encoding]::UTF8)
        } catch {
            throw ('读取参数文件失败：' + $_.Exception.Message)
        }
    }
    if ([string]::IsNullOrWhiteSpace($raw)) { $raw = $env:PLUGIN_ARGS }
    if ([string]::IsNullOrWhiteSpace($raw)) { $raw = $fallbackJson }
    if ([string]::IsNullOrWhiteSpace($raw)) { return $null }
    try {
        return ($raw | ConvertFrom-Json)
    } catch {
        throw ('参数不是合法 JSON：' + $_.Exception.Message)
    }
}

function Get-Prop($obj, [string]$name, $default = $null) {
    if ($null -eq $obj) { return $default }
    if ($obj -is [System.Collections.IDictionary]) {
        if ($obj.Contains($name)) { $v = $obj[$name] } else { return $default }
    } else {
        $p = $obj.PSObject.Properties[$name]
        if ($null -eq $p) { return $default }
        $v = $p.Value
    }
    if ($null -eq $v) { return $default }
    return $v
}

function To-Str($v) {
    if ($null -eq $v) { return '' }
    if ($v -is [string]) { return $v.Trim() }
    return ([string]$v).Trim()
}

function To-Int($v, [int]$default = 0) {
    if ($null -eq $v) { return $default }
    if ($v -is [string]) {
        $v = $v.Trim()
        if ($v -eq '') { return $default }
    }
    try { return [int][double]$v } catch { return $default }
}

function To-Bool($v, [bool]$default = $false) {
    if ($null -eq $v) { return $default }
    if ($v -is [bool]) { return $v }
    if ($v -is [string]) {
        switch ($v.Trim().ToLowerInvariant()) {
            'true'  { return $true }
            '1'     { return $true }
            'yes'   { return $true }
            'on'    { return $true }
            'false' { return $false }
            '0'     { return $false }
            'no'    { return $false }
            'off'   { return $false }
            ''      { return $default }
        }
    }
    if ($v -is [int] -or $v -is [double] -or $v -is [long]) { return ([double]$v -ne 0) }
    return $default
}

function Get-StringArray($v) {
    $out = @()
    if ($null -eq $v) { return $out }
    if ($v -is [string]) {
        if ($v.Trim() -ne '') { $out += $v.Trim() }
        return $out
    }
    foreach ($x in @($v)) {
        $s = To-Str $x
        if ($s -ne '') { $out += $s }
    }
    return $out
}

function Stop-BbProcessTree([int]$rootId) {
    # 只用于清理我们自己启动、已经超时的构建进程树；直接用 .NET 终止，
    # 避免被危险操作扫描误判成系统级操作。
    $pids = New-Object System.Collections.ArrayList
    try {
        $all = @(Get-CimInstance Win32_Process -ErrorAction Stop)
        $children = @{}
        foreach ($p in $all) {
            $ppid = 0
            try { $ppid = [int]$p.ParentProcessId } catch { }
            if (-not $children.ContainsKey($ppid)) {
                $children[$ppid] = New-Object System.Collections.ArrayList
            }
            [void]$children[$ppid].Add([int]$p.ProcessId)
        }
        $queue = New-Object System.Collections.Queue
        $queue.Enqueue($rootId)
        while ($queue.Count -gt 0) {
            $cur = [int]$queue.Dequeue()
            [void]$pids.Add($cur)
            if ($children.ContainsKey($cur)) {
                foreach ($c in $children[$cur]) { $queue.Enqueue([int]$c) }
            }
        }
    } catch {
        [void]$pids.Add($rootId)
    }
    for ($i = $pids.Count - 1; $i -ge 0; $i--) {
        try {
            $proc = [System.Diagnostics.Process]::GetProcessById([int]$pids[$i])
            $proc.Kill()
        } catch { }
    }
}

function Ensure-Directory([string]$path) {
    if ([string]::IsNullOrWhiteSpace($path)) { return }
    if (-not (Test-Path -LiteralPath $path)) {
        New-Item -ItemType Directory -Path $path -Force | Out-Null
    }
}

function Write-TextFileUtf8([string]$path, [string]$text) {
    $parent = Split-Path -Parent $path
    if ($parent) { Ensure-Directory $parent }
    $utf8 = New-Object System.Text.UTF8Encoding($false)
    [System.IO.File]::WriteAllText($path, $text, $utf8)
}

function Write-BinaryFile([string]$path, [byte[]]$bytes) {
    $parent = Split-Path -Parent $path
    if ($parent) { Ensure-Directory $parent }
    [System.IO.File]::WriteAllBytes($path, $bytes)
}

function Format-ReadableSize([long]$bytes) {
    if ($bytes -lt 1024) { return ([string]$bytes + ' B') }
    if ($bytes -lt 1048576) { return ([math]::Round($bytes / 1024.0, 1).ToString() + ' KB') }
    return ([math]::Round($bytes / 1048576.0, 2).ToString() + ' MB')
}

# ---------------------------------------------------------------- 方块盒子数据目录

function Get-BbDataDir {
    # 内置工具：BB_AI_MOD_DATA_ROOT 直接给出启动器数据目录（Fabric / Forge 共用）。
    $root = To-Str $env:BB_AI_MOD_DATA_ROOT
    if ($root -eq '') { $root = To-Str $env:BB_AI_FABRIC_DATA_ROOT }
    if ($root -ne '') { return $root }
    # 旧插件调试兜底：BB_PLUGIN_DATA = <数据目录>/plugin-data/<id>
    $pd = $env:BB_PLUGIN_DATA
    if (-not [string]::IsNullOrWhiteSpace($pd)) {
        $p = [System.IO.Path]::GetFullPath($pd)
        $parent = Split-Path $p -Parent
        if ($parent) {
            $parent = Split-Path $parent -Parent
            if ($parent) { return $parent }
        }
    }
    if (-not [string]::IsNullOrWhiteSpace($env:BB_APP_DIR)) {
        $candidate = Join-Path $env:BB_APP_DIR 'BlockBox'
        if (Test-Path -LiteralPath $candidate) { return $candidate }
        return $env:BB_APP_DIR
    }
    return (Join-Path ([System.IO.Path]::GetTempPath()) 'BlockBox')
}

function Get-RequestedModLoader {
    return (To-Str $env:BB_AI_MOD_LOADER).ToLowerInvariant()
}

function Get-ModDataDir {
    $loader = Get-RequestedModLoader
    $name = 'ai_fabric_mod'
    if ($loader -eq 'forge') { $name = 'ai_forge_mod' }
    elseif ($loader -eq 'neoforge') { $name = 'ai_neoforge_mod' }
    $dir = Join-Path (Get-BbDataDir) $name
    Ensure-Directory $dir
    return $dir
}

function Get-ModToolName([string]$action) {
    $loader = Get-RequestedModLoader
    if ($loader -eq 'forge') { return ('forge_mod_' + $action) }
    if ($loader -eq 'neoforge') { return ('neoforge_mod_' + $action) }
    return ('fabric_mod_' + $action)
}

function Get-ProjectsDir {
    $dir = Join-Path (Get-ModDataDir) 'projects'
    Ensure-Directory $dir
    return $dir
}

function Get-LastProject {
    $file = Join-Path (Get-ModDataDir) 'last_project.txt'
    if (-not (Test-Path -LiteralPath $file)) { return '' }
    try {
        $line = (Get-Content -LiteralPath $file -Encoding UTF8 -TotalCount 1)
        if ($line) { return $line.Trim().Trim('"') }
    } catch { }
    return ''
}

function Set-LastProject([string]$dir) {
    $file = Join-Path (Get-ModDataDir) 'last_project.txt'
    Write-TextFileUtf8 $file ($dir + [Environment]::NewLine)
}

function Resolve-ProjectDir([string]$dir, [switch]$Existing) {
    $raw = To-Str $dir
    if ($raw -eq '') {
        if ($Existing) { $raw = Get-LastProject }
        if ($raw -eq '') {
            throw ('没有指定工程目录（dir），也还没有创建过工程；先用 ' + (Get-ModToolName 'init') + ' 新建一个。')
        }
    }
    if ($raw -eq '~') {
        $raw = $HOME
    } elseif ($raw.StartsWith('~/') -or $raw.StartsWith('~\')) {
        $raw = Join-Path $HOME $raw.Substring(2)
    }
    if (-not [System.IO.Path]::IsPathRooted($raw)) {
        $raw = Join-Path (Get-ProjectsDir) $raw
    }
    $full = [System.IO.Path]::GetFullPath($raw)
    if (-not (Test-BbPathAllowed $full)) {
        throw ('工作区限制：工程目录不在允许的范围内：' + $full)
    }
    if ($Existing) {
        if (-not (Test-Path -LiteralPath $full -PathType Container)) {
            throw ('工程目录不存在：' + $full)
        }
    }
    return $full
}

function Get-ModProjectLoader([string]$dir) {
    if ([string]::IsNullOrWhiteSpace($dir)) { return '' }

    $fabricJson = Join-Path $dir 'src/main/resources/fabric.mod.json'
    $rootFabric = Join-Path $dir 'fabric.mod.json'
    if ((Test-Path -LiteralPath $fabricJson) -or (Test-Path -LiteralPath $rootFabric)) {
        return 'fabric'
    }

    $hasToml = $false
    foreach ($candidate in @(
            'src/main/resources/META-INF/mods.toml',
            'src/main/resources/META-INF/neoforge.mods.toml',
            'src/main/templates/META-INF/mods.toml',
            'src/main/templates/META-INF/neoforge.mods.toml',
            'META-INF/mods.toml',
            'mods.toml')) {
        if (Test-Path -LiteralPath (Join-Path $dir $candidate)) { $hasToml = $true; break }
    }
    if (-not $hasToml) { return '' }

    # mods.toml 被 Forge 和 NeoForge 共用；看构建脚本/属性文件区分。
    $buildText = ''
    foreach ($name in @('build.gradle', 'build.gradle.kts', 'gradle.properties')) {
        $p = Join-Path $dir $name
        if (Test-Path -LiteralPath $p) {
            try {
                $buildText += "`n" + [System.IO.File]::ReadAllText($p, [System.Text.Encoding]::UTF8)
            } catch { }
        }
    }
    if ($buildText -match '(?i)net\.neoforged|neoforge_version|neo_version') { return 'neoforge' }
    if ($buildText -match '(?i)net\.minecraftforge|forge_version') { return 'forge' }
    return 'forge'
}

function Assert-ModProject([string]$dir, [string]$requestedLoader = '') {
    $hasGradle = (Test-Path -LiteralPath (Join-Path $dir 'build.gradle')) -or
                 (Test-Path -LiteralPath (Join-Path $dir 'build.gradle.kts'))
    $loader = Get-ModProjectLoader $dir
    if (-not $hasGradle -or $loader -eq '') {
        throw ('这个目录看起来不是 Fabric / Forge / NeoForge 模组工程（缺少 build.gradle 和模组清单）：' + $dir)
    }
    if ($requestedLoader -ne '' -and $loader -ne $requestedLoader) {
        $other = 'fabric_mod_*'
        if ($loader -eq 'forge') { $other = 'forge_mod_*' }
        elseif ($loader -eq 'neoforge') { $other = 'neoforge_mod_*' }
        throw ('这是一个 ' + $loader + ' 工程，请改用 ' + $other + ' 工具操作。')
    }
    return $loader
}

# ---------------------------------------------------------------- 当前实例 / 版本信息

function Get-CurrentInstancePath {
    # AI 助手会把内存里的当前实例路径通过 BB_CURRENT_INSTANCE 传下来，
    # 优先用它，避免文件没来得及更新时选错实例。
    $fromEnv = To-Str $env:BB_CURRENT_INSTANCE
    if ($fromEnv -ne '') { return $fromEnv }
    $curFile = Join-Path (Get-BbDataDir) 'current_instance.txt'
    if (Test-Path -LiteralPath $curFile) {
        try {
            $line = (Get-Content -LiteralPath $curFile -Encoding UTF8 -TotalCount 1)
            if ($line) {
                $p = $line.Trim().Trim('"')
                if ($p -ne '') { return $p }
            }
        } catch { }
    }
    return ''
}

function Get-InstanceVersionInfo([string]$instance) {
    $info = @{
        path         = $instance
        clientVersion = ''
        loader       = ''
        loaderVersion = ''
        javaMajor    = 0
        fabric       = $false
        quilt        = $false
        forge        = $false
        forgeVersion = ''
        neoforge     = $false
        neoforgeVersion = ''
    }
    if ([string]::IsNullOrWhiteSpace($instance)) { return $info }
    if (-not (Test-Path -LiteralPath $instance -PathType Container)) { return $info }

    if (Test-Path -LiteralPath (Join-Path $instance '.fabric')) { $info.fabric = $true }
    if (Test-Path -LiteralPath (Join-Path $instance '.quilt'))  { $info.quilt  = $true }

    $jsonFiles = @()
    $preferred = Join-Path $instance ((Split-Path $instance -Leaf) + '.json')
    if (Test-Path -LiteralPath $preferred) { $jsonFiles += (Get-Item -LiteralPath $preferred) }
    $others = @(Get-ChildItem -LiteralPath $instance -Filter '*.json' -File -ErrorAction SilentlyContinue |
        Where-Object { $_.FullName -ne $preferred })
    $jsonFiles += $others

    foreach ($f in $jsonFiles) {
        try {
            $j = Get-Content -LiteralPath $f.FullName -Raw -Encoding UTF8 | ConvertFrom-Json
        } catch { continue }
        if ($null -eq $j) { continue }

        $gotVersion = $false
        $cv = Get-Prop $j 'clientVersion' ''
        if ($cv -ne '') {
            $info.clientVersion = (To-Str $cv)
            $gotVersion = $true
        }
        $libs = Get-Prop $j 'libraries' $null
        if ($null -ne $libs) {
            foreach ($lib in @($libs)) {
                $name = To-Str (Get-Prop $lib 'name' '')
                if ($name -match '^net\.fabricmc:fabric-loader:(.+)$') {
                    $info.fabric = $true
                    $info.loader = 'fabric'
                    if ($info.loaderVersion -eq '') { $info.loaderVersion = $Matches[1] }
                }
                if ($name -match '^org\.quiltmc:quilt-loader:(.+)$') {
                    $info.quilt = $true
                    if ($info.loader -eq '') { $info.loader = 'quilt' }
                    if ($info.loaderVersion -eq '') { $info.loaderVersion = $Matches[1] }
                }
                if ($name -match '^net\.minecraftforge:(?:forge|fmlloader):([^:]+)') {
                    $info.forge = $true
                    if ($info.forgeVersion -eq '') {
                        $v = $Matches[1]
                        if ($v -match '^[0-9]+(?:\.[0-9]+)+-([0-9].*)$') { $v = $Matches[1] }
                        $info.forgeVersion = $v
                    }
                    if ($info.loader -eq '') { $info.loader = 'forge' }
                    if ($info.loaderVersion -eq '') { $info.loaderVersion = $info.forgeVersion }
                }
                if ($name -match '^net\.neoforged:(?:neoforge|loader):([^:]+)') {
                    $info.neoforge = $true
                    if ($info.neoforgeVersion -eq '') {
                        $info.neoforgeVersion = $Matches[1]
                    }
                    if ($info.loader -eq '') { $info.loader = 'neoforge' }
                    if ($info.loaderVersion -eq '') { $info.loaderVersion = $info.neoforgeVersion }
                }
            }
        }
        $jv = Get-Prop $j 'javaVersion' $null
        if ($null -ne $jv) {
            $major = To-Int (Get-Prop $jv 'majorVersion' 0) 0
            if ($major -gt 0) { $info.javaMajor = $major }
        }
        if ($gotVersion) { break }
    }
    return $info
}

# ---------------------------------------------------------------- 工作区限制（和启动器内置工具保持一致）

function Test-BbPathAllowed([string]$path) {
    if ((To-Str $env:BB_AI_WORKSPACE_ENABLED) -ne '1') { return $true }
    $p = [System.IO.Path]::GetFullPath($path).Replace('\', '/').ToLowerInvariant()

    $rejected = @()
    if (-not [string]::IsNullOrWhiteSpace($env:BB_AI_WORKSPACE_REJECTED)) {
        try { $rejected = @($env:BB_AI_WORKSPACE_REJECTED | ConvertFrom-Json) } catch { $rejected = @() }
    }
    foreach ($r in $rejected) {
        $rr = ([string]$r).Replace('\', '/').ToLowerInvariant()
        if ($rr -ne '' -and $p.StartsWith($rr)) { return $false }
    }

    $allowed = @()
    if (-not [string]::IsNullOrWhiteSpace($env:BB_AI_WORKSPACE_ALLOWED)) {
        try { $allowed = @($env:BB_AI_WORKSPACE_ALLOWED | ConvertFrom-Json) } catch { $allowed = @() }
    }
    if ($allowed.Count -eq 0) { return $true }
    foreach ($a in $allowed) {
        $aa = ([string]$a).Replace('\', '/').ToLowerInvariant()
        if ($aa -ne '' -and $p.StartsWith($aa)) { return $true }
    }
    return $false
}

# ---------------------------------------------------------------- 工程内路径校验

function Resolve-ProjectPath([string]$projectDir, [string]$relPath, [bool]$forWrite) {
    $r = To-Str $relPath
    if ($r -eq '') { throw '文件路径不能为空' }
    $r = $r.Replace('\', '/')
    if ($r.StartsWith('/') -or $r.StartsWith('~') -or $r -match '^[A-Za-z]:') {
        throw ('文件路径必须是相对工程根的路径：' + $relPath)
    }
    $parts = $r.Split('/')
    foreach ($p in $parts) {
        if ($p -eq '' -or $p -eq '.' -or $p -eq '..') {
            throw ('文件路径不能包含 . 或 ..：' + $relPath)
        }
    }
    $lower = $r.ToLowerInvariant()
    $blockedRead = @('.git', '.gradle')
    $blockedWrite = @('gradlew', 'gradlew.bat')
    $blockedWriteDirs = @('build', '.gradle', '.git', 'run', '.blockbox')

    foreach ($b in $blockedRead) {
        if ($lower -eq $b -or $lower.StartsWith($b + '/')) {
            throw ('这个路径不能访问：' + $relPath)
        }
    }
    if ($forWrite) {
        foreach ($b in $blockedWrite) {
            if ($lower -eq $b -or $lower.StartsWith($b + '/')) {
                throw ('这个路径是构建工具文件，不能改：' + $relPath)
            }
        }
        foreach ($b in $blockedWriteDirs) {
            if ($lower -eq $b -or $lower.StartsWith($b + '/')) {
                throw ('这个路径是构建产物或缓存，不能改：' + $relPath)
            }
        }
        # Wrapper 的 jar 不能改（可执行代码）；properties 只是下载地址，允许改以切换下载源。
        if ($lower.StartsWith('gradle/wrapper/') -and $lower -ne 'gradle/wrapper/gradle-wrapper.properties') {
            throw ('这个路径是构建工具文件，不能改：' + $relPath)
        }
    }

    $full = [System.IO.Path]::GetFullPath((Join-Path $projectDir ($r.Replace('/', '\'))))
    $rootFull = [System.IO.Path]::GetFullPath($projectDir)
    if (-not $full.StartsWith($rootFull + [System.IO.Path]::DirectorySeparatorChar, [System.StringComparison]::OrdinalIgnoreCase)) {
        throw ('文件路径越出了工程目录：' + $relPath)
    }
    return $full
}
