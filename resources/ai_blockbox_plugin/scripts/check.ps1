# ============================================================================
#  AI 方块盒子插件编写工具 —— bb_plugin_check
#  校验插件清单、权限、脚本引用和 PowerShell 语法
# ============================================================================

$ErrorActionPreference = 'Stop'

. (Join-Path $PSScriptRoot 'lib/bb.ps1')

try {
    $req = Get-BbArgs ''
    $dirArg = To-Str (Get-Prop $req 'dir' '')
    $projectDir = Resolve-PluginProjectDir $dirArg -Existing
    try { Set-LastProject $projectDir } catch { }

    $validation = Invoke-PluginValidator $projectDir
    $syntaxErrors = @(Get-PluginScriptSyntaxErrors $projectDir)
    $failed = ($validation.Code -ne 0) -or ($syntaxErrors.Count -gt 0)

    if ($failed) {
        Write-Output '检查不通过：请看下面的问题，修好后再试。'
    } else {
        Write-Output '检查通过：可以 bb_plugin_build 打包。'
    }
    Write-Output ''
    Write-Output ('工程目录：' + $projectDir)
    Write-Output ''

    if ($validation.Output -ne '') { Write-Output $validation.Output }

    if ($syntaxErrors.Count -gt 0) {
        Write-Output ''
        Write-Output ('【脚本语法】' + $syntaxErrors.Count + ' 项')
        foreach ($s in $syntaxErrors) { Write-Output ('  [错误] ' + $s) }
    } else {
        Write-Output ''
        Write-Output '脚本语法：PowerShell 语法检查通过（本机有 Node 时也会检查 Mixin 的 .js）。'
    }

    Write-Output ''
    if ($failed) {
        Write-Output '改好后重新调用 bb_plugin_check；检查通过前不要 bb_plugin_build。'
    } else {
        Write-Output '下一步：调用 bb_plugin_build 打包。'
    }
    exit 0
} catch {
    Write-Output ('检查失败：' + $_.Exception.Message)
    exit 0
}
