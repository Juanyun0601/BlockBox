# ============================================================================
#  AI Forge 模组生成器 —— forge_mod_init
#  下载官方 Forge MDK 并改成指定 mod_id / 名字 / 包名的可构建工程
# ============================================================================

$ErrorActionPreference = 'Stop'

. (Join-Path $PSScriptRoot 'lib/bb.ps1')
. (Join-Path $PSScriptRoot 'lib/fabric.ps1')
. (Join-Path $PSScriptRoot 'lib/scaffold.ps1')
. (Join-Path $PSScriptRoot 'lib/forge.ps1')

if ((Get-RequestedModLoader) -eq '') { $env:BB_AI_MOD_LOADER = 'forge' }

function Replace-FilePairs([string]$path, $pairs) {
    if (-not (Test-Path -LiteralPath $path)) { return }
    $text = [System.IO.File]::ReadAllText($path, [System.Text.Encoding]::UTF8)
    foreach ($p in $pairs) {
        $old = To-Str $p[0]
        $new = To-Str $p[1]
        if ($old -ne '') { $text = $text.Replace($old, $new) }
    }
    Write-TextFileUtf8 $path $text
}

function Set-PropertyValues([string]$path, $values) {
    if (-not (Test-Path -LiteralPath $path)) { return }
    $lines = [System.IO.File]::ReadAllLines($path, [System.Text.Encoding]::UTF8)
    $found = @{}
    for ($i = 0; $i -lt $lines.Count; $i++) {
        foreach ($k in $values.Keys) {
            if ($lines[$i] -match ('^\s*' + [regex]::Escape($k) + '\s*=')) {
                $lines[$i] = $k + '=' + [string]$values[$k]
                $found[$k] = $true
                break
            }
        }
    }
    $toAdd = @()
    foreach ($k in $values.Keys) {
        if (-not $found.ContainsKey($k)) { $toAdd += ($k + '=' + [string]$values[$k]) }
    }
    if ($toAdd.Count -gt 0) {
        $out = New-Object System.Collections.ArrayList
        foreach ($l in $lines) { [void]$out.Add($l) }
        if ($out.Count -gt 0 -and $out[$out.Count - 1] -ne '') { [void]$out.Add('') }
        [void]$out.Add('# Added by BlockBox forge_mod_init')
        foreach ($l in $toAdd) { [void]$out.Add($l) }
        $lines = $out.ToArray()
    }
    Write-TextFileUtf8 $path (($lines -join "`n") + "`n")
}

function Set-TomlStringField([string]$path, [string]$field, [string]$value) {
    if (-not (Test-Path -LiteralPath $path)) { return }
    $text = [System.IO.File]::ReadAllText($path, [System.Text.Encoding]::UTF8)
    $escaped = $value.Replace('\', '\\').Replace('"', '\"')
    $pattern = '(?m)^(\s*' + [regex]::Escape($field) + '\s*=\s*)["''](?:[^"'']*)["'']'
    $text = [regex]::Replace($text, $pattern, {
        param($m)
        $m.Groups[1].Value + '"' + $escaped + '"'
    })
    Write-TextFileUtf8 $path $text
}

function Set-TomlDescription([string]$path, [string]$value) {
    if (-not (Test-Path -LiteralPath $path)) { return }
    $text = [System.IO.File]::ReadAllText($path, [System.Text.Encoding]::UTF8)
    $safe = $value.Replace("'''", "''")
    $text = [regex]::Replace($text, "(?ms)^(\s*description\s*=\s*)'''.*?'''", {
        param($m)
        $m.Groups[1].Value + "'''" + $safe + "'''"
    })
    Write-TextFileUtf8 $path $text
}

function Set-ModsTomlLogo([string]$path, [string]$modId) {
    if (-not (Test-Path -LiteralPath $path)) { return }
    $text = [System.IO.File]::ReadAllText($path, [System.Text.Encoding]::UTF8)
    $logoLine = 'logoFile="' + $modId + '.png"'
    if ($text -match '(?m)^\s*#\s*logoFile\s*=\s*"[^"]*"') {
        $text = [regex]::Replace($text, '(?m)^\s*#\s*logoFile\s*=\s*"[^"]*".*$', {
            param($m)
            $logoLine
        })
    } elseif ($text -notmatch '(?m)^\s*logoFile\s*=') {
        $text = [regex]::Replace($text, '(?m)^(\s*displayName\s*=\s*"[^"]*".*)$', {
            param($m)
            $m.Groups[1].Value + "`n" + $logoLine
        })
    }
    Write-TextFileUtf8 $path $text
}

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

    if ($modId -notmatch '^[a-z][a-z0-9_]{1,63}$') {
        throw 'Forge 的 mod_id 不合法：必须以小写字母开头，只能用 0-9、a-z 和下划线（不能用连字符），长度 2–64。'
    }
    $reserved = @('minecraft', 'forge', 'minecraftforge', 'neoforge', 'java', 'fml')
    if ($reserved -contains $modId) {
        throw ('mod_id "' + $modId + '" 是保留名，换一个名字。')
    }

    $packageName = To-Str (Get-Prop $input 'package' '')
    if ($packageName -eq '') {
        $packageName = 'com.example.' + $modId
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
    foreach ($blockedPkg in @('java', 'javax', 'net.minecraft', 'net.minecraftforge', 'net.neoforged', 'com.mojang',
            'net.fabricmc', 'cpw.mods', 'org.spongepowered', 'sun', 'jdk')) {
        if ($packageName -eq $blockedPkg -or $packageName.StartsWith($blockedPkg + '.')) {
            throw ('package 不能以 ' + $blockedPkg + ' 开头（会和 Java / Minecraft / Forge 的包冲突）。')
        }
    }

    $modVersion = To-Str (Get-Prop $input 'mod_version' '1.0.0')
    if ($modVersion -eq '') { $modVersion = '1.0.0' }
    if ($modVersion -notmatch '^[0-9A-Za-z][0-9A-Za-z._+\-]*$') {
        throw 'mod_version 不合法：例如 1.0.0、0.2.1-beta。'
    }

    $description = To-Str (Get-Prop $input 'description' '')
    if ($description -eq '') { $description = '由方块盒子 AI 助手生成的 Forge 模组。' }
    $description = ($description -replace "`r?`n", ' ')
    if ($description.Length -gt 500) { $description = $description.Substring(0, 500) }

    $authors = @(Get-StringArray (Get-Prop $input 'authors' $null))
    if ($authors.Count -eq 0) {
        $userName = ''
        try { $userName = [Environment]::UserName } catch { }
        if ($userName -eq '') { $userName = 'Minecraft Player' }
        $authors = @($userName)
    }
    $authorsJoined = ($authors -join ', ')
    if ($authorsJoined.Length -gt 200) { $authorsJoined = $authorsJoined.Substring(0, 200) }

    $license = To-Str (Get-Prop $input 'license' 'All Rights Reserved')
    if ($license -eq '') { $license = 'All Rights Reserved' }
    if ($license.Length -gt 80) { $license = $license.Substring(0, 80) }

    $force = To-Bool (Get-Prop $input 'force' $false) $false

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

    # 目标版本：没填就参考当前实例；当前实例是 Forge 且同版本时沿用它的 Forge 版本。
    $instancePath = Get-CurrentInstancePath
    $instanceInfo = Get-InstanceVersionInfo $instancePath

    $mc = To-Str (Get-Prop $input 'mc_version' '')
    if ($mc -eq '') {
        $mc = To-Str $instanceInfo.clientVersion
        if ($mc -eq '') { $mc = Get-FabricLatestStableGame }
    }
    if ($mc -eq '') { throw '无法确定目标 Minecraft 版本，请传 mc_version。' }

    $forge = Resolve-ForgeVersion $mc (To-Str (Get-Prop $input 'forge_version' '')) $instanceInfo

    $baseForge = Get-ForgeMdkBaseVersion $mc
    $mdkForge = $forge
    if ($baseForge -ne '') { $mdkForge = $baseForge }
    $mdkUrl = Get-ForgeMdkUrl $mc $mdkForge

    $tmpRoot = Join-Path ([System.IO.Path]::GetTempPath()) ('BlockBox_forge_' + [guid]::NewGuid().ToString('N'))
    $zipPath = Join-Path $tmpRoot 'mdk.zip'
    $extractDir = Join-Path $tmpRoot 'mdk'
    $extracted = $false
    try {
        Ensure-Directory $extractDir
        Write-Output ('正在下载 Forge MDK（Minecraft ' + $mc + '，底包 ' + $mdkForge + '）……')
        $ProgressPreference = 'SilentlyContinue'
        try {
            Invoke-WebRequest -Uri $mdkUrl -OutFile $zipPath -UseBasicParsing -TimeoutSec 180 -Headers @{ 'User-Agent' = $script:FabricUserAgent }
        } finally {
            $ProgressPreference = 'Continue'
        }
        if (-not (Test-Path -LiteralPath $zipPath)) { throw ('下载 Forge MDK 失败：' + $mdkUrl) }
        Add-Type -AssemblyName System.IO.Compression.FileSystem -ErrorAction SilentlyContinue
        [System.IO.Compression.ZipFile]::ExtractToDirectory($zipPath, $extractDir)
        if (-not (Test-Path -LiteralPath (Join-Path $extractDir 'build.gradle'))) {
            throw '下载的 Forge MDK 里没有 build.gradle；可能镜像文件不完整。'
        }
        Ensure-Directory $projectDir
        foreach ($item in @(Get-ChildItem -LiteralPath $extractDir -Force -ErrorAction SilentlyContinue)) {
            Copy-Item -LiteralPath $item.FullName -Destination $projectDir -Recurse -Force
        }
        $extracted = $true
    } finally {
        try { if (Test-Path -LiteralPath $tmpRoot) { [System.IO.Directory]::Delete($tmpRoot, $true) } } catch { }
    }
    if (-not $extracted) { throw 'Forge MDK 解压失败。' }

    $javaRoot = Join-Path $projectDir 'src/main/java'
    $javaFiles = @(Get-ChildItem -LiteralPath $javaRoot -Recurse -Filter '*.java' -File -ErrorAction SilentlyContinue)
    if ($javaFiles.Count -eq 0) { throw 'Forge MDK 里没有 src/main/java 源码。' }

    $mainFile = $null
    foreach ($f in $javaFiles) {
        try {
            $t = [System.IO.File]::ReadAllText($f.FullName, [System.Text.Encoding]::UTF8)
            if ($t -match '@Mod\s*\(') { $mainFile = $f; break }
        } catch { }
    }
    if ($null -eq $mainFile) { throw 'Forge MDK 里没找到带 @Mod 的主类；可能 MDK 结构变了。' }

    $mainText = [System.IO.File]::ReadAllText($mainFile.FullName, [System.Text.Encoding]::UTF8)
    $oldPackage = ''
    if ($mainText -match '(?m)^\s*package\s+([A-Za-z0-9_.]+)\s*;') { $oldPackage = $Matches[1] }
    if ($oldPackage -eq '') { throw '读不出 Forge MDK 主类的 package。' }

    $oldClass = [System.IO.Path]::GetFileNameWithoutExtension($mainFile.Name)
    $oldModId = ''
    if ($mainText -match 'MODID\s*=\s*"([^"]+)"') { $oldModId = $Matches[1] }
    if ($oldModId -eq '') { $oldModId = Get-GradleProperty $projectDir 'mod_id' }
    if ($oldModId -eq '') { $oldModId = 'examplemod' }

    $className = Get-ClassNameFromModId $modId
    $pairs = @(
        @($oldPackage, $packageName),
        @($oldClass, $className),
        @($oldModId, $modId)
    )

    $textFiles = @()
    foreach ($nameInProject in @('build.gradle', 'build.gradle.kts', 'gradle.properties')) {
        $p = Join-Path $projectDir $nameInProject
        if (Test-Path -LiteralPath $p) { $textFiles += $p }
    }
    $modsToml = Join-Path $projectDir 'src/main/resources/META-INF/mods.toml'
    if (-not (Test-Path -LiteralPath $modsToml)) {
        $modsToml = Join-Path $projectDir 'mods.toml'
    }
    if (Test-Path -LiteralPath $modsToml) { $textFiles += $modsToml }
    $packMcmeta = Join-Path $projectDir 'src/main/resources/pack.mcmeta'
    if (Test-Path -LiteralPath $packMcmeta) { $textFiles += $packMcmeta }
    foreach ($f in $javaFiles) { $textFiles += $f.FullName }

    foreach ($f in $textFiles) { Replace-FilePairs $f $pairs }

    $gradleProps = Join-Path $projectDir 'gradle.properties'
    $propValues = [ordered]@{
        mod_id = $modId
        mod_name = $name
        mod_license = $license
        mod_version = $modVersion
        mod_group_id = $packageName
        mod_authors = $authorsJoined
        mod_description = $description
        minecraft_version = $mc
        forge_version = $forge
    }
    Set-PropertyValues $gradleProps $propValues

    $buildGradle = Join-Path $projectDir 'build.gradle'
    if (Test-Path -LiteralPath $buildGradle) {
        $bt = [System.IO.File]::ReadAllText($buildGradle, [System.Text.Encoding]::UTF8)
        $bt = [regex]::Replace($bt, '(?m)^(\s*version\s*=\s*)[''"][^''"]*[''"]\s*$', {
            param($m)
            $m.Groups[1].Value + "'" + $modVersion + "'"
        })
        $bt = [regex]::Replace($bt, '(?m)^(\s*group\s*=\s*)[''"][^''"]*[''"]\s*$', {
            param($m)
            $m.Groups[1].Value + "'" + $packageName + "'"
        })
        Write-TextFileUtf8 $buildGradle $bt
    }

    $settingsGradle = Join-Path $projectDir 'settings.gradle'
    $settingsText = @"
pluginManagement {
    repositories {
        gradlePluginPortal()
        maven {
            name = 'MinecraftForge'
            url = 'https://maven.minecraftforge.net/'
        }
    }
}

rootProject.name = '$modId'
"@
    Write-TextFileUtf8 $settingsGradle $settingsText

    $wrapperProps = Join-Path $projectDir 'gradle/wrapper/gradle-wrapper.properties'
    if (Test-Path -LiteralPath $wrapperProps) {
        $w = [System.IO.File]::ReadAllText($wrapperProps, [System.Text.Encoding]::UTF8)
        $ver = ''
        if ($w -match 'gradle-([0-9]+(?:\.[0-9]+)+)-(?:bin|all)\.zip') { $ver = $Matches[1] }
        if ($ver -ne '') {
            $newUrl = 'https\://mirrors.huaweicloud.com/gradle/gradle-' + $ver + '-bin.zip'
            $w = [regex]::Replace($w, '(?m)^distributionUrl=.*$', {
                param($m)
                'distributionUrl=' + $newUrl
            })
            $sha = ''
            try {
                $shaResp = Invoke-WebRequest -Uri ('https://mirrors.huaweicloud.com/gradle/gradle-' + $ver + '-bin.zip.sha256') -UseBasicParsing -TimeoutSec 25 -Headers @{ 'User-Agent' = $script:FabricUserAgent }
                $shaContent = $shaResp.Content
                if ($shaContent -is [byte[]]) { $shaContent = [System.Text.Encoding]::ASCII.GetString($shaContent) } else { $shaContent = [string]$shaContent }
                $sha = ([regex]::Match($shaContent, '[0-9a-fA-F]{64}')).Value.ToLowerInvariant()
            } catch { }
            $w = [regex]::Replace($w, '(?m)^distributionSha256Sum=.*\r?\n?', '')
            if ($sha -ne '') {
                if ($w -notmatch '(?m)^distributionSha256Sum=') {
                    $w = $w.TrimEnd() + "`ndistributionSha256Sum=" + $sha
                }
            }
            if ($w -notmatch '(?m)^networkTimeout=') {
                $w = $w.TrimEnd() + "`nnetworkTimeout=60000"
            }
            Write-TextFileUtf8 $wrapperProps ($w.TrimEnd() + "`n")
        }
    }

    if (Test-Path -LiteralPath $modsToml) {
        Set-TomlStringField $modsToml 'version' $modVersion
        Set-TomlStringField $modsToml 'displayName' $name
        Set-TomlStringField $modsToml 'authors' $authorsJoined
        Set-TomlStringField $modsToml 'license' $license
        Set-TomlDescription $modsToml $description
        Set-ModsTomlLogo $modsToml $modId
    }
    if (Test-Path -LiteralPath $packMcmeta) {
        $pm = [System.IO.File]::ReadAllText($packMcmeta, [System.Text.Encoding]::UTF8)
        $pm = $pm.Replace('${mod_id}', $modId)
        Write-TextFileUtf8 $packMcmeta $pm
    }

    $oldPkgDir = Join-Path $javaRoot ($oldPackage.Replace('.', '\'))
    $newPkgDir = Join-Path $javaRoot ($packageName.Replace('.', '\'))
    if (Test-Path -LiteralPath $oldPkgDir) {
        if ($oldPkgDir.TrimEnd('\').ToLowerInvariant() -ne $newPkgDir.TrimEnd('\').ToLowerInvariant()) {
            Ensure-Directory $newPkgDir
            foreach ($file in @(Get-ChildItem -LiteralPath $oldPkgDir -Recurse -File -ErrorAction SilentlyContinue)) {
                $rel = $file.FullName.Substring($oldPkgDir.Length).TrimStart('\')
                $dest = Join-Path $newPkgDir $rel
                if ($file.FullName -eq $mainFile.FullName) {
                    $dest = Join-Path (Split-Path -Parent $dest) ($className + '.java')
                }
                Ensure-Directory (Split-Path -Parent $dest)
                Move-Item -LiteralPath $file.FullName -Destination $dest -Force
            }
            $newRoot = $newPkgDir.TrimEnd('\') + '\'
            $oldRoot = $oldPkgDir.TrimEnd('\') + '\'
            if (-not $newRoot.StartsWith($oldRoot, [System.StringComparison]::OrdinalIgnoreCase)) {
                try { [System.IO.Directory]::Delete($oldPkgDir, $true) } catch { }
            }
        } else {
            $newMain = Join-Path $oldPkgDir ($className + '.java')
            if ($mainFile.FullName -ne $newMain) {
                Move-Item -LiteralPath $mainFile.FullName -Destination $newMain -Force
            }
        }
    }

    $iconSrc = Join-Path (Split-Path -Parent $PSScriptRoot) 'assets/icon.png'
    if (Test-Path -LiteralPath $iconSrc) {
        $iconDst = Join-Path $projectDir ('src/main/resources/' + $modId + '.png')
        Ensure-Directory (Split-Path -Parent $iconDst)
        Copy-Item -LiteralPath $iconSrc -Destination $iconDst -Force
    }

    $readme = @'
# __NAME__

__DESCRIPTION__

- Minecraft: __MC__
- Forge: __FORGE__
- Java: __JAVA__
- mod_id: __MODID__
- 包名: __PACKAGE__
- 主类: __PACKAGE__.__MAINCLASS__

这是由方块盒子 AI 助手基于官方 Forge MDK 生成的工程。构建：

```
gradlew.bat build --console=plain --no-daemon
```

生成的 jar 在 `build/libs/` 下，安装时用不带 `-unobfuscated` 的 jar。装进 Forge 实例的 `mods` 目录即可。

如果本机没有构建需要的 JDK，`forge_mod_build` 会自动下载一个（放在启动器数据目录的 `ai_jdks` 下），也可以自己指定 `java_home`。
'@
    $readme = $readme.Replace('__NAME__', $name).Replace('__DESCRIPTION__', $description).Replace('__MC__', $mc).
        Replace('__FORGE__', $forge).Replace('__JAVA__', (Get-McVersionFacts $mc).javaRelease.ToString()).
        Replace('__MODID__', $modId).Replace('__PACKAGE__', $packageName).Replace('__MAINCLASS__', $className)
    Write-TextFileUtf8 (Join-Path $projectDir 'README.txt') $readme

    $facts = Get-McVersionFacts $mc
    $requiredJava = $facts.javaRelease
    $jdk = $null
    try { $jdk = Find-UsableJdk -minimumMajor $requiredJava } catch { }
    $jdkOk = ($null -ne $jdk -and $jdk.major -eq $requiredJava)
    $forgeGradleMajor = Get-ForgeGradleMajor $projectDir
    $jdkWarning = ''
    if (-not $jdkOk) {
        $jdkWarning = '本机没找到 JDK ' + $requiredJava + '；第一次 forge_mod_build 会自动下载（约 180MB），也可以先安装 JDK ' + $requiredJava + '。'
    }
    if ($forgeGradleMajor -ge 7 -and $requiredJava -lt 25) {
        $jdkWarning += ' 这个 MC 版本的 MDK 用的是 ForgeGradle 7，构建需要同时有 JDK 25 和 JDK ' + $requiredJava + '；受支持的版本会自动选 ForgeGradle 6。'
    }

    try { Set-LastProject $projectDir } catch { }

    Write-Output '已新建 Forge 模组工程'
    Write-Output ''
    Write-Output ('工程目录：' + $projectDir)
    Write-Output ('mod_id：' + $modId)
    Write-Output ('显示名：' + $name)
    Write-Output ('包名：' + $packageName)
    Write-Output ('主类：' + $packageName + '.' + $className)
    Write-Output ('Minecraft：' + $mc)
    Write-Output ('Forge：' + $forge + '（MDK 底包 ' + $mdkForge + '，ForgeGradle ' + $forgeGradleMajor + '）')
    Write-Output ('编译用 Java：' + $requiredJava)
    if ($jdkOk) {
        Write-Output ('构建用 JDK：' + $jdk.home + '（Java ' + $jdk.major + '）')
    } else {
        Write-Output ('构建用 JDK：本机没有 Java ' + $requiredJava + '，构建时会自动下载')
    }
    Write-Output ''
    Write-Output '下一步：'
    Write-Output '1. 用 forge_mod_read 看工程（官方 MDK 自带 ExampleMod.java / Config.java 示例，按目标版本照着改）。'
    Write-Output '2. 用 forge_mod_write 写 Java 代码和资源。'
    Write-Output '3. 用 forge_mod_build 构建；构建成功后用 forge_mod_install 装进 Forge 实例。'
    if ($jdkWarning -ne '') {
        Write-Output ''
        Write-Output ('提醒：' + $jdkWarning)
    }
    if ($instanceInfo.fabric -or $instanceInfo.quilt) {
        Write-Output ''
        Write-Output '提醒：当前实例是 Fabric/Quilt 实例，Forge 模组不能装进去；安装时需要选一个 Forge 实例（没有的话可以让用户新建/下载一个）。'
    }
    exit 0
} catch {
    Write-Output ('新建失败：' + $_.Exception.Message)
    exit 0
}
