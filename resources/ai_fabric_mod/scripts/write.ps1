# ============================================================================
#  AI 模组生成器 —— 模组文件写入（fabric_mod_write / forge_mod_write）
#  往工程里写文本 / 二进制文件（只允许工程内的相对路径）
# ============================================================================

$ErrorActionPreference = 'Stop'

. (Join-Path $PSScriptRoot 'lib/bb.ps1')

function Get-ObjectEntries($obj) {
    $list = @()
    if ($null -eq $obj) { return $list }
    if ($obj -is [System.Collections.IDictionary]) {
        foreach ($k in $obj.Keys) {
            $list += @{ name = [string]$k; value = $obj[$k] }
        }
        return $list
    }
    if ($obj -is [string] -or $obj -is [ValueType] -or $obj -is [System.Collections.IEnumerable]) {
        throw '必须是 JSON 对象（键是文件路径，值是内容），不能是字符串或数组。'
    }
    foreach ($p in $obj.PSObject.Properties) {
        $list += @{ name = $p.Name; value = $p.Value }
    }
    return $list
}

try {
    $input = Get-BbArgs ''
    $dirArg = To-Str (Get-Prop $input 'dir' '')
    $projectDir = Resolve-ProjectDir $dirArg -Existing
    Assert-ModProject $projectDir (Get-RequestedModLoader) | Out-Null

    $appendMode = To-Bool (Get-Prop $input 'append' $false) $false
    $textEntries = @(Get-ObjectEntries (Get-Prop $input 'files' $null))
    $binEntries = @(Get-ObjectEntries (Get-Prop $input 'files_base64' $null))
    if ($textEntries.Count -eq 0 -and $binEntries.Count -eq 0) {
        throw '没有要写的文件：files 或 files_base64 至少给一个。'
    }
    if (($textEntries.Count + $binEntries.Count) -gt 100) {
        throw '一次最多写入 100 个文件；分几批写。'
    }

    $textLimit = 1000000
    $b64Limit = 6000000
    $totalLimit = 8000000
    $total = 0

    $ops = @()
    foreach ($e in $textEntries) {
        $value = $e.value
        if ($value -isnot [string]) {
            throw ('files["' + $e.name + '"] 必须是字符串（文件的完整文本内容）。')
        }
        $content = [string]$value
        if ($content.Length -gt $textLimit) {
            throw ('文件太大：' + $e.name + '（' + $content.Length + ' 字符，单文件上限 ' + $textLimit + ' 字符）。')
        }
        $full = Resolve-ProjectPath $projectDir $e.name $true
        $bytes = [System.Text.Encoding]::UTF8.GetByteCount($content)
        $total += $bytes
        if ($total -gt $totalLimit) { throw ('这批文件总计太大（超过 ' + $totalLimit + ' 字节），分几批写。') }
        $ops += @{ kind = 'text'; rel = $e.name; full = $full; content = $content }
    }
    foreach ($e in $binEntries) {
        $value = $e.value
        if ($value -isnot [string]) {
            throw ('files_base64["' + $e.name + '"] 必须是 Base64 字符串。')
        }
        $s = ([string]$value).Trim()
        if ($s.Length -eq 0) { throw ('files_base64["' + $e.name + '"] 是空的。') }
        if ($s.Length -gt $b64Limit) {
            throw ('二进制文件太大：' + $e.name + '（Base64 长度 ' + $s.Length + '，上限 ' + $b64Limit + '）。')
        }
        try {
            $bytes = [Convert]::FromBase64String($s)
        } catch {
            throw ('files_base64["' + $e.name + '"] 不是合法的 Base64。')
        }
        $full = Resolve-ProjectPath $projectDir $e.name $true
        $total += $bytes.Length
        if ($total -gt $totalLimit) { throw ('这批文件总计太大（超过 ' + $totalLimit + ' 字节），分几批写。') }
        $ops += @{ kind = 'bin'; rel = $e.name; full = $full; bytes = $bytes }
    }

    $created = 0
    $replaced = 0
    $appended = 0
    Write-Output ('工程目录：' + $projectDir)
    foreach ($op in $ops) {
        $existed = Test-Path -LiteralPath $op.full
        if ($appendMode) {
            $parent = Split-Path -Parent $op.full
            if ($parent) { Ensure-Directory $parent }
            if ($op.kind -eq 'text') {
                [System.IO.File]::AppendAllText($op.full, $op.content, (New-Object System.Text.UTF8Encoding($false)))
                $size = [System.Text.Encoding]::UTF8.GetByteCount($op.content)
            } else {
                $fs = [System.IO.File]::Open($op.full, [System.IO.FileMode]::Append, [System.IO.FileAccess]::Write)
                try { $fs.Write($op.bytes, 0, $op.bytes.Length) } finally { $fs.Dispose() }
                $size = $op.bytes.Length
            }
        } elseif ($op.kind -eq 'text') {
            Write-TextFileUtf8 $op.full $op.content
            $size = [System.Text.Encoding]::UTF8.GetByteCount($op.content)
        } else {
            Write-BinaryFile $op.full $op.bytes
            $size = $op.bytes.Length
        }
        $verb = '新建'
        if ($appendMode -and $existed) {
            $verb = '追加'
            $appended++
        } elseif ($existed) {
            $verb = '覆盖'
            $replaced++
        } else {
            $created++
        }
        Write-Output ('  ' + $verb + '：' + $op.rel + ' | ' + (Format-ReadableSize $size) + ' | ' + $op.full)
    }
    Write-Output ''
    Write-Output ('完成：新建 ' + $created + ' 个，覆盖 ' + $replaced + ' 个，追加 ' + $appended + ' 个，共 ' + $ops.Count + ' 个文件。')
    Write-Output ('改完用 ' + (Get-ModToolName 'build') + ' 构建；不确定代码对不对就先构建一次看报错。')
    try { Set-LastProject $projectDir } catch { }
    exit 0
} catch {
    Write-Output ('写入失败：' + $_.Exception.Message)
    exit 0
}
