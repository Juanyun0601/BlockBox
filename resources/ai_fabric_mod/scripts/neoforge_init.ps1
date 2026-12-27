# ============================================================================
#  AI NeoForge 模组生成器 —— neoforge_mod_init
#  生成一个可直接构建的 ModDevGradle NeoForge 工程（1.21.1+）
# ============================================================================

$ErrorActionPreference = 'Stop'

. (Join-Path $PSScriptRoot 'lib/bb.ps1')
. (Join-Path $PSScriptRoot 'lib/fabric.ps1')
. (Join-Path $PSScriptRoot 'lib/scaffold.ps1')
. (Join-Path $PSScriptRoot 'lib/neoforge.ps1')

if ((Get-RequestedModLoader) -eq '') { $env:BB_AI_MOD_LOADER = 'neoforge' }

function Render-Template([string]$text, $values) {
    foreach ($k in $values.Keys) {
        $text = $text.Replace('__' + $k + '__', [string]$values[$k])
    }
    return $text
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
        throw 'NeoForge 的 mod_id 不合法：必须以小写字母开头，只能用 0-9、a-z 和下划线（不能用连字符），长度 2–64。'
    }
    $reserved = @('minecraft', 'neoforge', 'forge', 'java', 'fml')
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
    foreach ($blockedPkg in @('java', 'javax', 'net.minecraft', 'net.neoforged', 'net.minecraftforge', 'com.mojang',
            'net.fabricmc', 'cpw.mods', 'org.spongepowered', 'sun', 'jdk')) {
        if ($packageName -eq $blockedPkg -or $packageName.StartsWith($blockedPkg + '.')) {
            throw ('package 不能以 ' + $blockedPkg + ' 开头（会和 Java / Minecraft / NeoForge 的包冲突）。')
        }
    }

    $modVersion = To-Str (Get-Prop $input 'mod_version' '1.0.0')
    if ($modVersion -eq '') { $modVersion = '1.0.0' }
    if ($modVersion -notmatch '^[0-9A-Za-z][0-9A-Za-z._+\-]*$') {
        throw 'mod_version 不合法：例如 1.0.0、0.2.1-beta。'
    }

    $description = To-Str (Get-Prop $input 'description' '')
    if ($description -eq '') { $description = '由方块盒子 AI 助手生成的 NeoForge 模组。' }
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

    $instancePath = Get-CurrentInstancePath
    $instanceInfo = Get-InstanceVersionInfo $instancePath

    $mc = To-Str (Get-Prop $input 'mc_version' '')
    if ($mc -eq '') {
        $mc = To-Str $instanceInfo.clientVersion
        if ($mc -eq '') { $mc = Get-FabricLatestStableGame }
    }
    if ($mc -eq '') { throw '无法确定目标 Minecraft 版本，请传 mc_version。' }
    if (-not (Test-NeoForgeMcSupported $mc)) {
        throw ('当前 NeoForge 模组工具支持 Minecraft 1.21.1 及以上；' + $mc + ' 不在支持范围内。请换一个 1.21.1+ 的 mc_version，或改用 Forge（1.20.x / 1.21.0 可以写 Forge 模组）。')
    }

    $neoVersion = Resolve-NeoForgeVersion $mc (To-Str (Get-Prop $input 'neoforge_version' '')) $instanceInfo
    $pluginVersion = Get-NeoForgePluginVersion
    $facts = Get-McVersionFacts $mc
    $requiredJava = $facts.javaRelease

    $before1205 = ((Compare-McVersion $mc '1.20.5') -lt 0)
    $modsTomlFile = 'neoforge.mods.toml'
    if ($before1205) { $modsTomlFile = 'mods.toml' }

    $className = Get-ClassNameFromModId $modId
    $packagePath = $packageName.Replace('.', '\')
    $iconSrc = Join-Path (Split-Path -Parent $PSScriptRoot) 'assets/icon.png'
    $templateRoot = Join-Path (Split-Path -Parent $PSScriptRoot) 'neoforge_template'

    Ensure-Directory $projectDir
    Ensure-Directory (Join-Path $projectDir 'gradle\wrapper')
    Ensure-Directory (Join-Path $projectDir ('src\main\java\' + $packagePath))
    Ensure-Directory (Join-Path $projectDir 'src\main\resources')
    Ensure-Directory (Join-Path $projectDir 'src\main\templates\META-INF')

    # Gradle Wrapper / 模板许可证
    foreach ($rel in @('gradlew', 'gradlew.bat', 'LICENSE.txt', 'gradle\wrapper\gradle-wrapper.jar', 'gradle\wrapper\gradle-wrapper.properties')) {
        $src = Join-Path $templateRoot $rel
        $dst = Join-Path $projectDir $rel
        if (Test-Path -LiteralPath $src) { Copy-Item -LiteralPath $src -Destination $dst -Force }
    }

    $tokens = @{
        MOD_ID        = $modId
        NEO_VERSION   = $neoVersion
        JAVA_VERSION  = [int]$requiredJava
        PLUGIN_VERSION = $pluginVersion
        MC_VERSION    = $mc
    }

    $settings = @'
pluginManagement {
    repositories {
        maven {
            name = 'NeoForged Mirror'
            url = 'https://neoforged.forgecdn.net/releases'
        }
        gradlePluginPortal()
    }
}

rootProject.name = '__MOD_ID__'
'@
    Write-TextFileUtf8 (Join-Path $projectDir 'settings.gradle') (Render-Template $settings $tokens)

    $buildGradle = @'
import org.gradle.api.artifacts.repositories.MavenArtifactRepository

plugins {
    id 'java-library'
    id 'maven-publish'
    id 'net.neoforged.moddev' version '__PLUGIN_VERSION__'
    id 'idea'
}

repositories {
    mavenCentral()
    all { repo ->
        if (repo instanceof MavenArtifactRepository) {
            def u = repo.url.toString()
            if (u.startsWith('https://maven.neoforged.net/')) {
                repo.url = uri(u.replace('https://maven.neoforged.net/', 'https://neoforged.forgecdn.net/'))
            } else if (u.startsWith('https://libraries.minecraft.net')) {
                repo.url = uri('https://bmclapi2.bangbang93.com/maven/')
            }
        }
    }
}

version = mod_version
group = mod_group_id

sourceSets.main.resources {
    srcDir('src/generated/resources')
}

base {
    archivesName = mod_id
}

java.toolchain.languageVersion = JavaLanguageVersion.of(__JAVA_VERSION__)

neoForge {
    version = project.neo_version

    mods {
        "${mod_id}" {
            sourceSet(sourceSets.main)
        }
    }
}

configurations {
    runtimeClasspath.extendsFrom localRuntime
}

var generateModMetadata = tasks.register("generateModMetadata", ProcessResources) {
    var replaceProperties = [
            minecraft_version      : minecraft_version,
            minecraft_version_range: minecraft_version_range,
            neo_version            : neo_version,
            loader_version_range   : loader_version_range,
            mod_id                 : mod_id,
            mod_name               : mod_name,
            mod_license            : mod_license,
            mod_version            : mod_version,
            mod_authors            : mod_authors,
            mod_description        : mod_description,
    ]
    inputs.properties replaceProperties
    expand replaceProperties
    from "src/main/templates"
    into "build/generated/sources/modMetadata"
}

sourceSets.main.resources.srcDir generateModMetadata
neoForge.ideSyncTask generateModMetadata

tasks.withType(JavaCompile).configureEach {
    options.encoding = 'UTF-8'
}
'@
    Write-TextFileUtf8 (Join-Path $projectDir 'build.gradle') (Render-Template $buildGradle $tokens)

    $props = @'
org.gradle.jvmargs=-Xmx3G
org.gradle.daemon=false
org.gradle.parallel=true
org.gradle.caching=true
org.gradle.configuration-cache=true

minecraft_version=__MC_VERSION__
minecraft_version_range=[__MC_VERSION__]
neo_version=__NEO_VERSION__
loader_version_range=[1,)

mod_id=__MOD_ID__
mod_name=__MOD_NAME__
mod_license=__MOD_LICENSE__
mod_version=__MOD_VERSION__
mod_group_id=__MOD_GROUP_ID__
mod_authors=__MOD_AUTHORS__
mod_description=__MOD_DESCRIPTION__
'@
    $propTokens = $tokens.Clone()
    $propTokens['MOD_NAME'] = $name
    $propTokens['MOD_LICENSE'] = $license
    $propTokens['MOD_VERSION'] = $modVersion
    $propTokens['MOD_GROUP_ID'] = $packageName
    $propTokens['MOD_AUTHORS'] = $authorsJoined
    $propTokens['MOD_DESCRIPTION'] = $description
    Write-TextFileUtf8 (Join-Path $projectDir 'gradle.properties') (Render-Template $props $propTokens)

    $modLoaderLine = ''
    if ($before1205) {
        $modLoaderLine = "modLoader=`"javafml`"`nloaderVersion=`"`${loader_version_range}`"`n`n"
    }
    $metadata = $modLoaderLine + @'
license="${mod_license}"

[[mods]]
modId="${mod_id}"
version="${mod_version}"
displayName="${mod_name}"
logoFile="${mod_id}.png"
authors="${mod_authors}"
description='''${mod_description}'''

[[dependencies.${mod_id}]]
modId="neoforge"
type="required"
versionRange="[${neo_version},)"
ordering="NONE"
side="BOTH"

[[dependencies.${mod_id}]]
modId="minecraft"
type="required"
versionRange="${minecraft_version_range}"
ordering="NONE"
side="BOTH"
'@
    Write-TextFileUtf8 (Join-Path $projectDir ('src\main\templates\META-INF\' + $modsTomlFile)) $metadata

    if ($before1205) {
        $modClass = @'
package __PACKAGE__;

import com.mojang.logging.LogUtils;
import net.neoforged.bus.api.IEventBus;
import net.neoforged.fml.common.Mod;
import org.slf4j.Logger;

@Mod(__CLASS__.MODID)
public class __CLASS__ {
    public static final String MODID = "__MOD_ID__";
    public static final Logger LOGGER = LogUtils.getLogger();

    public __CLASS__(IEventBus modEventBus) {
        LOGGER.info("NeoForge mod loaded");
        // 在这里注册物品、方块、事件等
    }
}
'@
    } else {
        $modClass = @'
package __PACKAGE__;

import com.mojang.logging.LogUtils;
import net.neoforged.bus.api.IEventBus;
import net.neoforged.fml.ModContainer;
import net.neoforged.fml.common.Mod;
import org.slf4j.Logger;

@Mod(__CLASS__.MODID)
public class __CLASS__ {
    public static final String MODID = "__MOD_ID__";
    public static final Logger LOGGER = LogUtils.getLogger();

    public __CLASS__(IEventBus modEventBus, ModContainer modContainer) {
        LOGGER.info("NeoForge mod loaded");
        // 在这里注册物品、方块、事件等
    }
}
'@
    }
    $classTokens = $tokens.Clone()
    $classTokens['PACKAGE'] = $packageName
    $classTokens['CLASS'] = $className
    Write-TextFileUtf8 (Join-Path $projectDir ('src\main\java\' + $packagePath + '\' + $className + '.java')) (Render-Template $modClass $classTokens)

    if (Test-Path -LiteralPath $iconSrc) {
        Copy-Item -LiteralPath $iconSrc -Destination (Join-Path $projectDir ('src\main\resources\' + $modId + '.png')) -Force
    }

    $gitignore = @'
.gradle/
build/
run/
runs/
src/generated/resources/
.idea/
'@
    Write-TextFileUtf8 (Join-Path $projectDir '.gitignore') $gitignore

    $readme = @'
# __NAME__

__DESCRIPTION__

- Minecraft: __MC__
- NeoForge: __NEO__
- Java: __JAVA__
- mod_id: __MOD_ID__
- 包名: __PACKAGE__
- 主类: __PACKAGE__.__CLASS__

这是由方块盒子 AI 助手基于 NeoForge 官方模组模板生成的工程，使用 ModDevGradle。

构建：

```
gradlew.bat build --console=plain --no-daemon
```

第一次构建会下载并处理 Minecraft / NeoForge，可能比较久。构建出的 jar 在 `build/libs/`，装进 NeoForge 实例的 `mods` 目录。

模组清单位于 `src/main/templates/META-INF/__TOML__`，由 `generateModMetadata` 展开到构建目录；资源文件放在 `src/main/resources/`。
'@
    $readmeTokens = $tokens.Clone()
    $readmeTokens['NAME'] = $name
    $readmeTokens['DESCRIPTION'] = $description
    $readmeTokens['NEO'] = $neoVersion
    $readmeTokens['PACKAGE'] = $packageName
    $readmeTokens['CLASS'] = $className
    $readmeTokens['TOML'] = $modsTomlFile
    Write-TextFileUtf8 (Join-Path $projectDir 'README.md') (Render-Template $readme $readmeTokens)

    $jdk = $null
    try { $jdk = Find-UsableJdk -minimumMajor $requiredJava } catch { }
    $jdkOk = ($null -ne $jdk -and $jdk.major -eq $requiredJava)

    $runtimeJava = [Math]::Max(21, [int]$requiredJava)
    $runtimeJdk = $null
    if ($runtimeJava -ne $requiredJava) {
        try { $runtimeJdk = Find-UsableJdk -minimumMajor $runtimeJava } catch { }
    }
    $runtimeJdkOk = ($null -ne $runtimeJdk -and $runtimeJdk.major -eq $runtimeJava)

    try { Set-LastProject $projectDir } catch { }

    Write-Output '已新建 NeoForge 模组工程'
    Write-Output ''
    Write-Output ('工程目录：' + $projectDir)
    Write-Output ('mod_id：' + $modId)
    Write-Output ('显示名：' + $name)
    Write-Output ('包名：' + $packageName)
    Write-Output ('主类：' + $packageName + '.' + $className)
    Write-Output ('Minecraft：' + $mc)
    Write-Output ('NeoForge：' + $neoVersion)
    Write-Output ('构建插件：ModDevGradle ' + $pluginVersion)
    Write-Output ('编译用 Java：' + $requiredJava)
    Write-Output ('模组清单：src/main/templates/META-INF/' + $modsTomlFile)
    if ($jdkOk) {
        Write-Output ('构建用 JDK：' + $jdk.home + '（Java ' + $jdk.major + '）')
    } else {
        Write-Output ('构建用 JDK：本机没有 Java ' + $requiredJava + '，构建时会自动下载')
    }
    if ($runtimeJava -ne $requiredJava) {
        if ($runtimeJdkOk) {
            Write-Output ('构建运行 JDK：' + $runtimeJdk.home + '（Java ' + $runtimeJdk.major + '，NFRT 需要）')
        } else {
            Write-Output ('构建运行 JDK：本机没有 Java ' + $runtimeJava + '，构建时会自动下载（NFRT 需要）')
        }
    }
    Write-Output ''
    Write-Output '下一步：'
    Write-Output '1. 用 neoforge_mod_read 看工程；先读 build.gradle、gradle.properties 和模组清单模板。'
    Write-Output '2. 用 neoforge_mod_write 写 Java 代码和资源；改清单模板时改 src/main/templates/META-INF/ 里的文件。'
    Write-Output '3. 用 neoforge_mod_build 构建；第一次构建要下载并处理 Minecraft/NeoForge，可能比较久。'
    Write-Output '4. 构建成功后用 neoforge_mod_install 装进 NeoForge 实例。'
    if ($instanceInfo.fabric -or $instanceInfo.quilt -or $instanceInfo.forge) {
        Write-Output ''
        Write-Output '提醒：当前实例不是 NeoForge 实例；NeoForge 模组要装进 NeoForge 实例，安装时需要选一个 NeoForge 实例（没有的话可以让用户新建/下载一个）。'
    }
    if (-not $jdkOk) {
        Write-Output ''
        Write-Output ('提醒：本机没找到 JDK ' + $requiredJava + '，第一次 neoforge_mod_build 会自动下载；也可以先安装 JDK ' + $requiredJava + '。')
    }
    if ($runtimeJava -ne $requiredJava -and -not $runtimeJdkOk) {
        Write-Output ''
        Write-Output ('提醒：这个 MC 版本的 NeoForge 构建还需要 JDK ' + $runtimeJava + ' 来运行 NFRT；第一次 neoforge_mod_build 会自动下载。')
    }
    exit 0
} catch {
    Write-Output ('新建失败：' + $_.Exception.Message)
    exit 0
}
