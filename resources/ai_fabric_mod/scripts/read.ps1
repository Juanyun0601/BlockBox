# ============================================================================
#  AI 模组生成器 —— 模组文件读取（fabric_mod_read / forge_mod_read）
#  列出工程文件 / 读取指定文件
# ============================================================================

$ErrorActionPreference = 'Stop'

. (Join-Path $PSScriptRoot 'lib/bb.ps1')
. (Join-Path $PSScriptRoot 'lib/fabric.ps1')

function Read-ProjectText([string]$fullPath) {
    $text = [System.IO.File]::ReadAllText($fullPath, [System.Text.Encoding]::UTF8)
    if ($text.IndexOf([char]0xFFFD) -ge 0) {
        $alt = [System.IO.File]::ReadAllText($fullPath, [System.Text.Encoding]::Default)
        if ($alt.IndexOf([char]0xFFFD) -lt 0) { $text = $alt }
    }
    return $text
}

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
    $input = Get-BbArgs ''
    $dirArg = To-Str (Get-Prop $input 'dir' '')
    $projectDir = Resolve-ProjectDir $dirArg -Existing
    Assert-ModProject $projectDir (Get-RequestedModLoader) | Out-Null

    $paths = @(Get-StringArray (Get-Prop $input 'paths' $null))
    $maxBytes = To-Int (Get-Prop $input 'max_bytes' 60000) 60000
    if ($maxBytes -lt 500) { $maxBytes = 500 }
    if ($maxBytes -gt 400000) { $maxBytes = 400000 }

    Write-Output ('工程目录：' + $projectDir)

    if ($paths.Count -eq 0) {
        $skipPrefixes = @('.git/', '.gradle/', 'build/', 'run/', 'run-data/', 'out/', 'gradle/wrapper/')
        $all = @(Get-ChildItem -LiteralPath $projectDir -Recurse -File -Force -ErrorAction SilentlyContinue)
        $rows = @()
        foreach ($f in $all) {
            $rel = $f.FullName.Substring($projectDir.Length).TrimStart('\', '/').Replace('\', '/')
            $lower = $rel.ToLowerInvariant()
            $skip = $false
            foreach ($pre in $skipPrefixes) {
                if ($lower.StartsWith($pre)) { $skip = $true; break }
            }
            if ($lower -eq 'gradlew' -or $lower -eq 'gradlew.bat') { $skip = $true }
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

        $jars = @(Get-BuiltJars $projectDir)
        Write-Output ''
        if ($jars.Count -eq 0) {
            Write-Output '构建产物：还没有（build/libs 里暂时没有 jar）。'
        } else {
            Write-Output '构建产物（build/libs）：'
            foreach ($j in $jars) {
                Write-Output ('  ' + $j.Name + ' | ' + (Format-ReadableSize $j.Length) + ' | ' + $j.LastWriteTime.ToString('yyyy-MM-dd HH:mm'))
            }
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
            $full = Resolve-ProjectPath $projectDir $rel $false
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
            $text = Read-ProjectText $full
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
