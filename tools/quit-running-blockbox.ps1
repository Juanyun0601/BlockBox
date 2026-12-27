# 构建前请正在运行的方块盒子正常退出，走和托盘菜单「退出方块盒子」同一条收尾流程，
# 避免直接 taskkill 留下「上次没有正常结束」的记录。
# 没有实例在运行，或运行的是没有这个退出通道的旧版本时静默返回，
# 由构建脚本后面的 taskkill 兜底。
$ErrorActionPreference = 'Stop'
$pipeName = 'BlockBox-quit-ipc'
try {
    $pipe = New-Object System.IO.Pipes.NamedPipeClientStream('.', $pipeName, [System.IO.Pipes.PipeDirection]::Out)
    $pipe.Connect(500)
    $writer = New-Object System.IO.StreamWriter($pipe)
    $writer.WriteLine('quit')
    $writer.Flush()
    # 等对方退出（最多 10 秒），让构建脚本能继续链接
    $deadline = (Get-Date).AddSeconds(10)
    while ((Get-Date) -lt $deadline) {
        Start-Sleep -Milliseconds 200
        if (-not (Get-Process -Name 'BlockBoxWindows' -ErrorAction SilentlyContinue)) { break }
    }
    $writer.Dispose()
    $pipe.Dispose()
} catch {
    # 没有在运行或旧版本没有这个通道：什么都不做
}
exit 0
