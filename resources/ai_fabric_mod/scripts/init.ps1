# ============================================================================
#  AI Fabric 模组生成器 —— fabric_mod_init
#  新建一个可构建的 Java 版 Fabric 模组工程
# ============================================================================

$ErrorActionPreference = 'Stop'

. (Join-Path $PSScriptRoot 'lib/bb.ps1')
. (Join-Path $PSScriptRoot 'lib/fabric.ps1')
. (Join-Path $PSScriptRoot 'lib/scaffold.ps1')

try {
    $input = Get-BbArgs ''
    if ($null -eq $input) {
        throw '缺少参数：至少需要 mod_id 和 name。'
    }

    $modId = To-Str (Get-Prop $input 'mod_id' '')
    $name = To-Str (Get-Prop $input 'name' '')
    if ($modId -eq '') { throw '缺少 mod_id（模组的唯一 id，例如 auto_sort）。' }
    if ($name -eq '') { throw '缺少 name（模组的显示名称）。' }
    if ($name.Length -gt 80) { $name = $name.Substring(0, 80) }

    if ($modId -notmatch '^[a-z][a-z0-9_-]{0,63}$') {
        throw 'mod_id 不合法：必须以小写字母开头，只能用 0-9、a-z、下划线和连字符，最长 64 个字符。'
    }
    $reserved = @('minecraft', 'fabric', 'fabric-api', 'fabricloader', 'java', 'quilt', 'quilt_loader')
    if ($reserved -contains $modId) {
        throw ('mod_id "' + $modId + '" 是保留名，换一个名字。')
    }

    $packageName = To-Str (Get-Prop $input 'package' '')
    if ($packageName -eq '') {
        $packageName = 'com.example.' + ($modId -replace '-', '_')
    }
    if ($packageName -notmatch '^[a-z_][a-z0-9_]*(\.[a-z_][a-z0-9_]*)*$') {
        throw 'package 不是合法的 Java 包名：只能用小写字母、数字、下划线，用点分隔，例如 com.example.mymod。'
    }
    $javaKeywords = @('abstract', 'assert', 'boolean', 'break', 'byte', 'case', 'catch', 'char', 'class', 'const',
        'continue', 'default', 'do', 'double', 'else', 'enum', 'extends', 'final', 'finally', 'float', 'for', 'goto',
        'if', 'implements', 'import', 'instanceof', 'int', 'interface', 'long', 'native', 'new', 'package', 'private',
        'protected', 'public', 'return', 'short', 'static', 'strictfp', 'super', 'switch', 'synchronized', 'this',
        'throw', 'throws', 'transient', 'try', 'void', 'volatile', 'while', 'true', 'false', 'null')
    foreach ($seg in $packageName.Split('.')) {
        if ($javaKeywords -contains $seg) { throw ('package 里的 "' + $seg + '" 是 Java 关键字，换一个包名。') }
    }
    foreach ($blockedPkg in @('java', 'javax', 'net.minecraft', 'com.mojang', 'net.fabricmc', 'org.spongepowered', 'sun', 'jdk')) {
        if ($packageName -eq $blockedPkg -or $packageName.StartsWith($blockedPkg + '.')) {
            throw ('package 不能以 ' + $blockedPkg + ' 开头（会和 Java / Minecraft 的包冲突）。')
        }
    }

    $mappings = (To-Str (Get-Prop $input 'mappings' '')).ToLowerInvariant()
    if ($mappings -eq '') { $mappings = 'yarn' }
    if ($mappings -ne 'yarn' -and $mappings -ne 'mojmap') {
        throw 'mappings 只能是 yarn 或 mojmap。'
    }

    $environment = To-Str (Get-Prop $input 'environment' '*')
    if ($environment -eq '') { $environment = '*' }
    if ($environment -ne '*' -and $environment -ne 'client') {
        throw 'environment 只能是 *（客户端和服务端）或 client（仅客户端）。'
    }

    $modVersion = To-Str (Get-Prop $input 'mod_version' '1.0.0')
    if ($modVersion -eq '') { $modVersion = '1.0.0' }
    if ($modVersion -notmatch '^[0-9A-Za-z][0-9A-Za-z._+\-]*$') {
        throw 'mod_version 不合法：例如 1.0.0、0.2.1-beta。'
    }

    $description = To-Str (Get-Prop $input 'description' '')
    if ($description -eq '') { $description = '由方块盒子 AI 助手生成的 Fabric 模组。' }
    if ($description.Length -gt 500) { $description = $description.Substring(0, 500) }

    $authors = @(Get-StringArray (Get-Prop $input 'authors' $null))
    if ($authors.Count -eq 0) {
        $userName = ''
        try { $userName = [Environment]::UserName } catch { }
        if ($userName -eq '') { $userName = 'Minecraft Player' }
        $authors = @($userName)
    }

    $force = To-Bool (Get-Prop $input 'force' $false) $false
    $clientEntry = To-Bool (Get-Prop $input 'client_entry' $true) $true

    $explicitDir = To-Str (Get-Prop $input 'dir' '')
    if ($explicitDir -eq '') {
        $projectDir = [System.IO.Path]::GetFullPath((Join-Path (Get-ProjectsDir) $modId))
    } else {
        $projectDir = Resolve-ProjectDir $explicitDir
    }
    if (-not (Test-BbPathAllowed $projectDir)) {
        throw ('工作区限制：这个工程目录不在允许的范围内：' + $projectDir + '。请用 dir 参数指定一个允许的目录（或让用户在设置里调整工作区限制）。')
    }
    if (Test-Path -LiteralPath $projectDir -PathType Leaf) {
        throw ('目标路径是一个文件，不是目录：' + $projectDir)
    }
    if (Test-Path -LiteralPath $projectDir -PathType Container) {
        $existing = @(Get-ChildItem -LiteralPath $projectDir -Force -ErrorAction SilentlyContinue)
        if ($existing.Count -gt 0 -and -not $force) {
            throw ('目标目录已经有文件了：' + $projectDir + '。换个目录，或传 force=true 覆盖。')
        }
    }

    # 目标版本：没填就参考方块盒子当前实例，再退到 Fabric 最新稳定版
    $instancePath = Get-CurrentInstancePath
    $instanceInfo = Get-InstanceVersionInfo $instancePath

    $target = Resolve-FabricTarget `
        -mcVersion (To-Str (Get-Prop $input 'mc_version' '')) `
        -loaderVersion (To-Str (Get-Prop $input 'loader_version' '')) `
        -yarnVersion (To-Str (Get-Prop $input 'yarn_version' '')) `
        -fabricApiVersion (To-Str (Get-Prop $input 'fabric_api_version' '')) `
        -mappings $mappings `
        -modVersion $modVersion `
        -instanceInfo $instanceInfo

    $info = Write-FabricScaffold `
        -ProjectDir $projectDir `
        -ModId $modId `
        -Name $name `
        -PackageName $packageName `
        -Description $description `
        -Authors $authors `
        -Environment $environment `
        -ModVersion $modVersion `
        -ClientEntry $clientEntry `
        -Target $target

    try { Set-LastProject $projectDir } catch { }

    $neededJdk = [Math]::Max([int]$target.jvmMinimum, [int]$target.javaRelease)
    $jdk = $null
    try { $jdk = Find-UsableJdk -minimumMajor $neededJdk } catch { }

    Write-Output '已创建 Fabric 模组工程'
    Write-Output ''
    Write-Output ('工程目录：' + $projectDir)
    Write-Output ('模组 id：' + $modId)
    Write-Output ('显示名称：' + $name)
    Write-Output ('包名：' + $packageName)
    Write-Output ('入口类：' + $info.mainFqcn)
    if ($clientEntry) { Write-Output ('客户端入口：' + $info.clientFqcn) }
    Write-Output ('Minecraft：' + $target.mcVersion)
    Write-Output ('Fabric Loader：' + $target.loaderVersion)
    if ($target.mappings -eq 'yarn') { Write-Output ('Yarn 映射：' + $target.yarnVersion) }
    elseif ($target.mappings -eq 'mojmap') { Write-Output '映射：Mojang 官方映射' }
    else { Write-Output '映射：不需要（这个 Minecraft 版本已不再混淆）' }
    if ($target.fabricApiVersion -ne '') { Write-Output ('Fabric API：' + $target.fabricApiVersion) }
    else { Write-Output 'Fabric API：未依赖（之后需要时可以自己加）' }
    Write-Output ('Java：' + $target.javaRelease + '（编译目标）')
    Write-Output ('构建用 JDK：至少 Java ' + $neededJdk + '（Loom ' + $target.loomVersion + ' 的要求）')
    if ($null -eq $jdk) {
        Write-Output ('提醒：本机没有找到 Java ' + $neededJdk + ' 或更高的 JDK，fabric_mod_build 会失败；请先安装 JDK ' + $neededJdk + '（或让用户先装好）。')
    } else {
        Write-Output ('本机可用 JDK：' + $jdk.home + '（Java ' + $jdk.major + '）')
    }
    Write-Output ('Gradle：' + $target.gradleVersion + ' / Loom ' + $target.loomVersion)
    Write-Output ('作者：' + ($authors -join ', '))
    Write-Output ('简介：' + $description)
    Write-Output ''
    Write-Output 'Gradle Wrapper、build.gradle、gradle.properties、fabric.mod.json、入口类和 README 都已写好。'
    Write-Output '下一步：用 fabric_mod_write 写源码和资源 → fabric_mod_build 构建 → fabric_mod_install 装进实例。'
    Write-Output '写代码前如果不确定 API，先调用 fabric_mod_guide。'
    if ($target.notes.Count -gt 0) {
        Write-Output ''
        Write-Output '版本解析记录：'
        foreach ($n in $target.notes) { Write-Output ('- ' + $n) }
    }
    exit 0
} catch {
    Write-Output ('新建失败：' + $_.Exception.Message)
    exit 0
}
