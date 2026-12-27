# ============================================================================
#  AI 方块盒子插件编写工具 —— bb_plugin_read
#  列出插件工程文件 / 读取指定文件
# ============================================================================

$ErrorActionPreference = 'Stop'

. (Join-Path $PSScriptRoot 'lib/bb.ps1')

function Test-ProbablyBinary([string]$fullPath) {
    $ext = ([System.IO.Path]::GetExtension($fullPath)).ToLowerInvariant()
    $binaryExts = @('.png', '.jpg', '.jpeg', '.gif', '.ico', '.webp', '.jar', '.zip', '.class', '.ogg', '.wav', '.mp3', '.ttf', '.otf', '.bin')
    if ($binaryExts -contains $ext) { return $true }
    try {
        $fs = [System.IO.File]::OpenRead($fullPath)
        try {
            $buf = New-Object byte[] 4096
            $n = $fs.Read($buf, 0, $buf.Length)
            for ($i = 0; $i -lt $n; $i++) {
                if ($buf[$i] -eq 0) { return $true }
            }
        } finally { $fs.Dispose() }
    } catch { }
    return $false
}

try {
    $req = Get-BbArgs ''
    $dirArg = To-Str (Get-Prop $req 'dir' '')
    $projectDir = Resolve-PluginProjectDir $dirArg -Existing

    $paths = @(Get-StringArray (Get-Prop $req 'paths' $null))
    $maxBytes = To-Int (Get-Prop $req 'max_bytes' 60000) 60000
    if ($maxBytes -lt 500) { $maxBytes = 500 }
    if ($maxBytes -gt 400000) { $maxBytes = 400000 }

    $manifestId = Get-PluginIdForProject $projectDir
    Write-Output ('工程目录：' + $projectDir)
    if ($manifestId -ne '') { Write-Output ('插件 id：' + $manifestId) }

    if ($paths.Count -eq 0) {
        $skipPrefixes = @('.git/', '.tmp/')
        $all = @(Get-ChildItem -LiteralPath $projectDir -Recurse -File -Force -ErrorAction SilentlyContinue)
        $rows = @()
        foreach ($f in $all) {
            $rel = $f.FullName.Substring($projectDir.Length).TrimStart('\', '/').Replace('\', '/')
            $lower = $rel.ToLowerInvariant()
            if ($lower.EndsWith('.blockbox')) { continue }
            $skip = $false
            foreach ($pre in $skipPrefixes) {
                if ($lower.StartsWith($pre)) { $skip = $true; break }
            }
            if ($skip) { continue }
            $rows += $rel + ' | ' + (Format-ReadableSize $f.Length)
        }
        $rows = @($rows | Sort-Object)
        Write-Output ''
        if ($rows.Count -eq 0) {
            Write-Output '工程里还没有文件。'
        } else {
            Write-Output ('工程文件（' + $rows.Count + ' 个）：')
            $show = $rows
            if ($show.Count -gt 300) { $show = $show | Select-Object -First 300 }
            foreach ($r in $show) { Write-Output ('  ' + $r) }
            if ($rows.Count -gt 300) { Write-Output ('  …还有 ' + ($rows.Count - 300) + ' 个文件，没有全部列出。') }
        }

        $package = Find-PluginPackage $projectDir
        Write-Output ''
        if ($package -eq '') {
            Write-Output '构建产物：还没有（调用 bb_plugin_build 后会生成 .BlockBox）。'
        } else {
            $pi = Get-Item -LiteralPath $package
            Write-Output ('构建产物：' + $pi.FullName + ' | ' + (Format-ReadableSize $pi.Length) + ' | ' + $pi.LastWriteTime.ToString('yyyy-MM-dd HH:mm'))
        }
        exit 0
    }

    if ($paths.Count -gt 20) {
        throw '一次最多读 20 个文件；先挑最关键的几个。'
    }

    $totalLimit = 180000
    $total = 0
    foreach ($rel in $paths) {
        if ($total -ge $totalLimit) {
            Write-Output '…已经达到一次返回的总长度上限，后面的文件没有读取；分批再读。'
            break
        }
        Write-Output ''
        try {
            $full = Resolve-PluginProjectPath $projectDir $rel $false
        } catch {
            Write-Output ('===== ' + $rel + ' =====')
            Write-Output ('读取失败：' + $_.Exception.Message)
            continue
        }
        if (-not (Test-Path -LiteralPath $full -PathType Leaf)) {
            Write-Output ('===== ' + $rel + ' =====')
            Write-Output '文件不存在。'
            continue
        }
        $fi = Get-Item -LiteralPath $full
        Write-Output ('===== ' + $rel + '（' + (Format-ReadableSize $fi.Length) + '）=====')
        if (Test-ProbablyBinary $full) {
            Write-Output ('[二进制文件，' + $fi.Length + ' 字节，不显示内容]')
            continue
        }
        try {
            $text = Read-PluginText $full
        } catch {
            Write-Output ('读取失败：' + $_.Exception.Message)
            continue
        }
        if ($text.Length -gt $maxBytes) {
            $text = $text.Substring(0, $maxBytes)
            $text += "`n…（已截断，原文件共 " + $fi.Length + ' 字节；要读更多可调大 max_bytes，或只读需要的片段）'
        }
        $remaining = $totalLimit - $total
        if ($text.Length -gt $remaining) {
            $text = $text.Substring(0, $remaining)
            $text += "`n…（总长度达到上限，已截断）"
        }
        Write-Output $text
        $total += $text.Length
    }
    exit 0
} catch {
    Write-Output ('读取失败：' + $_.Exception.Message)
    exit 0
}
