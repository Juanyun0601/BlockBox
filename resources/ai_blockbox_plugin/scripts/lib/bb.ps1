# ============================================================================
#  AI 方块盒子插件编写工具 · 公共工具（启动器内置）
#  - 读取工具参数（PLUGIN_ARGS 或 PLUGIN_ARGS_FILE）
#  - 解析启动器数据目录 / 插件工程目录
#  - 工程内相对路径校验、插件编码（plugin.json / .ps1 自动带 BOM）
#  - 打包、图标、PowerShell 语法检查
#  兼容 Windows PowerShell 5.1
# ============================================================================

$ErrorActionPreference = 'Stop'

# 宿主按系统本地编码读取脚本标准输出，这里也按本地编码写，
# 中文结果才不会在工具卡片里变成乱码。
try { [Console]::OutputEncoding = [System.Text.Encoding]::Default } catch { }

$script:BBPluginLibDir = $PSScriptRoot
$script:BBPluginToolPrefix = 'bb_plugin_'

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
    # 内置工具：BB_AI_PLUGIN_DATA_ROOT 直接给出启动器数据目录。
    $root = To-Str $env:BB_AI_PLUGIN_DATA_ROOT
    if ($root -ne '') { return $root }
    if (-not [string]::IsNullOrWhiteSpace($env:BB_APP_DIR)) {
        $candidate = Join-Path $env:BB_APP_DIR 'BlockBox'
        if (Test-Path -LiteralPath $candidate) { return $candidate }
        return $env:BB_APP_DIR
    }
    return (Join-Path ([System.IO.Path]::GetTempPath()) 'BlockBox')
}

function Get-PluginDataDir {
    $dir = Join-Path (Get-BbDataDir) 'ai_blockbox_plugin'
    Ensure-Directory $dir
    return $dir
}

function Get-ProjectsDir {
    $dir = Join-Path (Get-PluginDataDir) 'projects'
    Ensure-Directory $dir
    return $dir
}

function Get-LastProject {
    $file = Join-Path (Get-PluginDataDir) 'last_project.txt'
    if (-not (Test-Path -LiteralPath $file)) { return '' }
    try {
        $line = (Get-Content -LiteralPath $file -Encoding UTF8 -TotalCount 1)
        if ($line) { return $line.Trim().Trim('"') }
    } catch { }
    return ''
}

function Set-LastProject([string]$dir) {
    $file = Join-Path (Get-PluginDataDir) 'last_project.txt'
    Write-TextFileUtf8 $file ($dir + [Environment]::NewLine)
}

function Get-LastPackage {
    $file = Join-Path (Get-PluginDataDir) 'last_package.txt'
    if (-not (Test-Path -LiteralPath $file)) { return '' }
    try {
        $line = (Get-Content -LiteralPath $file -Encoding UTF8 -TotalCount 1)
        if ($line) { return $line.Trim().Trim('"') }
    } catch { }
    return ''
}

function Set-LastPackage([string]$path) {
    $file = Join-Path (Get-PluginDataDir) 'last_package.txt'
    Write-TextFileUtf8 $file ($path + [Environment]::NewLine)
}

# ---------------------------------------------------------------- 工作区限制（和启动器内置工具保持一致）

function Test-BbPathAllowed([string]$path) {
    if ((To-Str $env:BB_AI_WORKSPACE_ENABLED) -ne '1') { return $true }
    if ([string]::IsNullOrWhiteSpace($path)) { return $false }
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

# ---------------------------------------------------------------- 插件工程目录 / 路径

function Resolve-PluginProjectDir([string]$dir, [switch]$Existing) {
    $raw = To-Str $dir
    if ($raw -eq '') {
        if ($Existing) { $raw = Get-LastProject }
        if ($raw -eq '') {
            throw ('没有指定工程目录（dir），也还没有创建过插件工程；先用 ' + $script:BBPluginToolPrefix + 'init 新建一个。')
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

function Resolve-PluginProjectPath([string]$projectDir, [string]$relPath, [bool]$forWrite) {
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
    if ($lower -eq '.git' -or $lower.StartsWith('.git/')) {
        throw ('这个路径不能访问：' + $relPath)
    }
    if ($forWrite) {
        if ($lower.EndsWith('.blockbox')) {
            throw ('插件包请用 ' + $script:BBPluginToolPrefix + 'build 生成，不要直接写 .BlockBox 文件：' + $relPath)
        }
        if ($lower -eq 'last_package.txt' -or $lower -eq 'last_project.txt') {
            throw ('这个路径保留给工具使用，不能写：' + $relPath)
        }
    }
    $full = [System.IO.Path]::GetFullPath((Join-Path $projectDir ($r.Replace('/', '\'))))
    $rootFull = [System.IO.Path]::GetFullPath($projectDir)
    if (-not $full.StartsWith($rootFull + [System.IO.Path]::DirectorySeparatorChar, [System.StringComparison]::OrdinalIgnoreCase)) {
        throw ('文件路径越出了工程目录：' + $relPath)
    }
    return $full
}

function Read-PluginText([string]$fullPath) {
    $text = [System.IO.File]::ReadAllText($fullPath, [System.Text.Encoding]::UTF8)
    if ($text.IndexOf([char]0xFFFD) -ge 0) {
        $alt = [System.IO.File]::ReadAllText($fullPath, [System.Text.Encoding]::Default)
        if ($alt.IndexOf([char]0xFFFD) -lt 0) { $text = $alt }
    }
    return $text
}

function Read-PluginManifest([string]$projectDir) {
    $manifestPath = Join-Path $projectDir 'plugin.json'
    if (-not (Test-Path -LiteralPath $manifestPath -PathType Leaf)) {
        throw ('工程根目录缺少 plugin.json：' + $projectDir)
    }
    $raw = Read-PluginText $manifestPath
    $raw = $raw.TrimStart([char]0xFEFF)
    try {
        $obj = $raw | ConvertFrom-Json
    } catch {
        throw ('plugin.json 不是合法 JSON：' + $_.Exception.Message)
    }
    if ($null -eq $obj) { throw 'plugin.json 是空的。' }
    return $obj
}

function Get-PluginIdForProject([string]$projectDir) {
    try {
        $m = Read-PluginManifest $projectDir
        return (To-Str (Get-Prop $m 'id' ''))
    } catch {
        return ''
    }
}

function Find-PluginPackage([string]$projectDir) {
    $id = Get-PluginIdForProject $projectDir
    $parent = Split-Path -Parent $projectDir
    $dirName = Split-Path -Leaf $projectDir
    $candidates = @()
    if ($id -ne '') { $candidates += (Join-Path $parent ($id + '.BlockBox')) }
    $candidates += (Join-Path $parent ($dirName + '.BlockBox'))
    foreach ($c in $candidates) {
        if (Test-Path -LiteralPath $c -PathType Leaf) {
            return (Get-Item -LiteralPath $c).FullName
        }
    }
    return ''
}

function Test-PluginBomExtension([string]$path) {
    $ext = ([System.IO.Path]::GetExtension($path)).ToLowerInvariant()
    return @('.json', '.ps1', '.bat', '.cmd', '.vbs') -contains $ext
}

function Write-PluginText([string]$path, [string]$text, [bool]$append) {
    $parent = Split-Path -Parent $path
    if ($parent) { Ensure-Directory $parent }
    $exists = Test-Path -LiteralPath $path -PathType Leaf
    if ($append -and $exists) {
        # 追加时绝不写 BOM，否则 BOM 会跑到文件中间。
        [System.IO.File]::AppendAllText($path, $text, (New-Object System.Text.UTF8Encoding($false)))
    } elseif (Test-PluginBomExtension $path) {
        [System.IO.File]::WriteAllText($path, $text, (New-Object System.Text.UTF8Encoding($true)))
    } else {
        [System.IO.File]::WriteAllText($path, $text, (New-Object System.Text.UTF8Encoding($false)))
    }
}

# ---------------------------------------------------------------- 图标 / 打包

function New-PluginIcon {
    param([string]$Path, [string]$Letter, [string]$Seed = '')
    Add-Type -AssemblyName System.Drawing
    $size = 128
    $bmp = New-Object System.Drawing.Bitmap($size, $size)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    try {
        $g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
        $g.Clear([System.Drawing.Color]::Transparent)

        $palette = @(
            @(0x3B, 0x82, 0xF6), @(0x10, 0xB9, 0x81), @(0xF5, 0x9E, 0x0B),
            @(0xEF, 0x44, 0x44), @(0x8B, 0x5C, 0xF6), @(0x06, 0xB6, 0xD4)
        )
        $hash = 0
        foreach ($c in "$Seed$Letter".ToCharArray()) { $hash = ($hash * 31 + [int]$c) -band 0x7FFFFFFF }
        $rgb = $palette[$hash % $palette.Count]

        $rect = New-Object System.Drawing.Rectangle(4, 4, 120, 120)
        $path2 = New-Object System.Drawing.Drawing2D.GraphicsPath
        $r = 26
        $path2.AddArc($rect.X, $rect.Y, $r, $r, 180, 90)
        $path2.AddArc($rect.Right - $r, $rect.Y, $r, $r, 270, 90)
        $path2.AddArc($rect.Right - $r, $rect.Bottom - $r, $r, $r, 0, 90)
        $path2.AddArc($rect.X, $rect.Bottom - $r, $r, $r, 90, 90)
        $path2.CloseFigure()

        $brush = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(255, $rgb[0], $rgb[1], $rgb[2]))
        $g.FillPath($brush, $path2)

        if (-not [string]::IsNullOrWhiteSpace($Letter)) {
            $font = New-Object System.Drawing.Font('Segoe UI', 64, [System.Drawing.FontStyle]::Bold, [System.Drawing.GraphicsUnit]::Pixel)
            $fmt = New-Object System.Drawing.StringFormat
            $fmt.Alignment = [System.Drawing.StringAlignment]::Center
            $fmt.LineAlignment = [System.Drawing.StringAlignment]::Center
            $g.DrawString($Letter.ToUpper(), $font, [System.Drawing.Brushes]::White, (New-Object System.Drawing.RectangleF(0, 0, $size, $size)), $fmt)
        }
        $parent = Split-Path -Parent $Path
        if ($parent) { Ensure-Directory $parent }
        $bmp.Save($Path, [System.Drawing.Imaging.ImageFormat]::Png)
    } finally {
        $g.Dispose()
        $bmp.Dispose()
    }
}

function New-PluginZipPackage {
    param([string]$SourceDir, [string]$DestFile)
    Add-Type -AssemblyName System.IO.Compression | Out-Null
    Add-Type -AssemblyName System.IO.Compression.FileSystem | Out-Null

    $destDir = Split-Path -Parent $DestFile
    if ($destDir) { Ensure-Directory $destDir }
    if (Test-Path -LiteralPath $DestFile) { [System.IO.File]::Delete($DestFile) }

    $sourceFull = [System.IO.Path]::GetFullPath($SourceDir).TrimEnd('\', '/')
    $count = 0
    $zip = [System.IO.Compression.ZipFile]::Open($DestFile, [System.IO.Compression.ZipArchiveMode]::Create)
    try {
        $files = @(Get-ChildItem -LiteralPath $sourceFull -Recurse -File -Force)
        foreach ($f in $files) {
            $rel = $f.FullName.Substring($sourceFull.Length).TrimStart('\', '/')
            $entryName = $rel -replace '\\', '/'
            $lower = $entryName.ToLowerInvariant()
            if ($lower -eq '.git' -or $lower.StartsWith('.git/')) { continue }
            if ($lower.EndsWith('.blockbox')) { continue }
            if ($lower.StartsWith('.tmp/')) { continue }
            $null = [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile(
                $zip, $f.FullName, $entryName, [System.IO.Compression.CompressionLevel]::Optimal)
            $count++
        }
    } finally {
        $zip.Dispose()
    }
    return $count
}

# ---------------------------------------------------------------- 脚本语法检查

function Get-PluginScriptSyntaxErrors([string]$projectDir) {
    $problems = @()

    # PowerShell 自己的解析器：只检查语法，不执行脚本。
    $psFiles = @(Get-ChildItem -LiteralPath $projectDir -Recurse -File -Filter '*.ps1' -ErrorAction SilentlyContinue)
    foreach ($f in $psFiles) {
        $rel = $f.FullName.Substring($projectDir.Length).TrimStart('\', '/').Replace('\', '/')
        if ($rel.ToLowerInvariant().StartsWith('.git/')) { continue }
        $tokens = $null
        $parseErrors = $null
        try {
            [void][System.Management.Automation.Language.Parser]::ParseFile($f.FullName, [ref]$tokens, [ref]$parseErrors)
        } catch {
            $problems += ($rel + '：PowerShell 语法检查失败：' + $_.Exception.Message)
            continue
        }
        if ($null -eq $parseErrors) { continue }
        foreach ($e in @($parseErrors)) {
            if ($null -eq $e) { continue }
            $line = 0
            if ($null -ne $e.Extent) { $line = $e.Extent.StartLineNumber }
            $problems += ($rel + ':' + $line + '：' + $e.Message)
        }
    }

    # 有 Node 就顺便检查 Mixin 的 .js 语法；没有就跳过。
    $node = Get-Command node -ErrorAction SilentlyContinue
    if ($null -ne $node) {
        $jsFiles = @(Get-ChildItem -LiteralPath $projectDir -Recurse -File -Filter '*.js' -ErrorAction SilentlyContinue)
        foreach ($f in $jsFiles) {
            $rel = $f.FullName.Substring($projectDir.Length).TrimStart('\', '/').Replace('\', '/')
            if ($rel.ToLowerInvariant().StartsWith('.git/')) { continue }
            try {
                $nodeOut = @(& $node.Source --check $f.FullName 2>&1)
            } catch {
                continue
            }
            if ($LASTEXITCODE -ne 0) {
                $text = (($nodeOut | ForEach-Object { [string]$_ }) -join ' ').Trim()
                if ($text.Length -gt 300) { $text = $text.Substring(0, 300) + '…' }
                $problems += ($rel + '：JavaScript 语法错误：' + $text)
            }
        }
    }

    return $problems
}

function Invoke-PluginValidator([string]$projectDir) {
    $validator = Join-Path $script:BBPluginLibDir 'validate.ps1'
    $out = @(& $validator -Silent -Path $projectDir 2>&1)
    $code = 0
    if ($null -ne $LASTEXITCODE) { $code = [int]$LASTEXITCODE }
    return @{
        Code   = $code
        Output = (($out | ForEach-Object { [string]$_ }) -join [Environment]::NewLine)
    }
}
