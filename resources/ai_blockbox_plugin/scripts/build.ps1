# ============================================================================
#  AI 方块盒子插件编写工具 —— bb_plugin_build
#  校验通过后把插件工程打包成 .BlockBox
# ============================================================================

$ErrorActionPreference = 'Stop'

. (Join-Path $PSScriptRoot 'lib/bb.ps1')

function Resolve-BuildOutputPath([string]$projectDir, [string]$id, [string]$outputArg) {
    $parent = Split-Path -Parent $projectDir
    $raw = To-Str $outputArg
    if ($raw -eq '') {
        return [System.IO.Path]::GetFullPath((Join-Path $parent ($id + '.BlockBox')))
    }
    if ($raw -eq '~') {
        $raw = $HOME
    } elseif ($raw.StartsWith('~/') -or $raw.StartsWith('~\')) {
        $raw = Join-Path $HOME $raw.Substring(2)
    }
    if (-not [System.IO.Path]::IsPathRooted($raw)) {
        $raw = Join-Path $parent $raw
    }
    if ((Test-Path -LiteralPath $raw -PathType Container) -or $raw.EndsWith('\') -or $raw.EndsWith('/')) {
        return [System.IO.Path]::GetFullPath((Join-Path $raw ($id + '.BlockBox')))
    }
    if (-not $raw.EndsWith('.BlockBox', [System.StringComparison]::OrdinalIgnoreCase)) {
        $raw = $raw + '.BlockBox'
    }
    return [System.IO.Path]::GetFullPath($raw)
}

try {
    $req = Get-BbArgs ''
    $dirArg = To-Str (Get-Prop $req 'dir' '')
    $projectDir = Resolve-PluginProjectDir $dirArg -Existing
    try { Set-LastProject $projectDir } catch { }

    $validation = Invoke-PluginValidator $projectDir
    $syntaxErrors = @(Get-PluginScriptSyntaxErrors $projectDir)

    if ($validation.Code -ne 0 -or $syntaxErrors.Count -gt 0) {
        Write-Output '构建失败：插件校验没有通过，还没有生成 .BlockBox。'
        Write-Output ''
        Write-Output ('工程目录：' + $projectDir)
        if ($validation.Output -ne '') { Write-Output $validation.Output }
        if ($syntaxErrors.Count -gt 0) {
            Write-Output ''
            Write-Output ('【脚本语法】' + $syntaxErrors.Count + ' 项')
            foreach ($s in $syntaxErrors) { Write-Output ('  [错误] ' + $s) }
        }
        Write-Output ''
        Write-Output '先用 bb_plugin_check 查看问题，用 bb_plugin_write 修好后重新构建。'
        exit 0
    }

    $manifest = Read-PluginManifest $projectDir
    $id = To-Str (Get-Prop $manifest 'id' '')
    if ($id -eq '') { throw 'plugin.json 里没有 id，无法命名插件包。' }

    $outputArg = To-Str (Get-Prop $req 'output' '')
    $packagePath = Resolve-BuildOutputPath $projectDir $id $outputArg
    if (-not (Test-BbPathAllowed $packagePath)) {
        throw ('工作区限制：插件包输出路径不在允许的范围内：' + $packagePath)
    }
    $appDir = To-Str $env:BB_APP_DIR
    if ($appDir -ne '') {
        $launcherPluginDir = [System.IO.Path]::GetFullPath((Join-Path $appDir 'BlockBox'))
        $packageFull = [System.IO.Path]::GetFullPath($packagePath)
        $launcherPluginDirLower = $launcherPluginDir.TrimEnd('\') + '\'
        if ($packageFull.StartsWith($launcherPluginDirLower, [System.StringComparison]::OrdinalIgnoreCase)) {
            throw '插件包不要直接输出到启动器插件目录：请输出到别的目录，再用 bb_plugin_install 安装（会先弹出信任确认）。'
        }
    }
    if (Test-Path -LiteralPath $packagePath -PathType Container) {
        throw ('输出路径是一个文件夹，不是 .BlockBox 文件：' + $packagePath)
    }

    $warnings = @()
    if ($validation.Output -match '\[警告\]') {
        $warnings = @($validation.Output -split "`r?`n" | Where-Object { $_ -match '\[警告\]' })
    }

    $fileCount = New-PluginZipPackage -SourceDir $projectDir -DestFile $packagePath
    if ($fileCount -le 0) { throw '没有可打包的文件。' }
    $fi = Get-Item -LiteralPath $packagePath
    try { Set-LastPackage $packagePath } catch { }

    Write-Output '构建成功'
    Write-Output ''
    Write-Output ('工程目录：' + $projectDir)
    Write-Output ('插件 id：' + $id)
    Write-Output ('插件包：' + $fi.FullName)
    Write-Output ('大小：' + (Format-ReadableSize $fi.Length) + '，共 ' + $fileCount + ' 个文件')
    if ($warnings.Count -gt 0) {
        Write-Output ''
        Write-Output '校验提醒（不阻挡打包）：'
        foreach ($w in $warnings) { Write-Output ('  ' + $w.Trim()) }
    }
    Write-Output ''
    Write-Output ('下一步：用 ' + $script:BBPluginToolPrefix + 'install 把插件包装进启动器；用户没明确说要安装时先问一句。')
    exit 0
} catch {
    Write-Output ('构建失败：' + $_.Exception.Message)
    exit 0
}
