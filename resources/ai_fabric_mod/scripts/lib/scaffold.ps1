# ============================================================================
#  AI Fabric 模组生成器 · 工程脚手架
#  写出 build.gradle / gradle.properties / fabric.mod.json / 入口类 / Gradle Wrapper
#  兼容 Windows PowerShell 5.1
# ============================================================================

$ErrorActionPreference = 'Stop'

function ConvertTo-FabricJsonString([string]$value) {
    $s = [string]$value
    $sb = New-Object System.Text.StringBuilder
    [void]$sb.Append('"')
    foreach ($ch in $s.ToCharArray()) {
        $code = [int]$ch
        if ($ch -eq '"') { [void]$sb.Append('\"') }
        elseif ($ch -eq '\') { [void]$sb.Append('\\') }
        elseif ($code -eq 10) { [void]$sb.Append('\n') }
        elseif ($code -eq 13) { [void]$sb.Append('\r') }
        elseif ($code -eq 9) { [void]$sb.Append('\t') }
        elseif ($code -lt 32) { [void]$sb.Append('\u' + $code.ToString('x4')) }
        else { [void]$sb.Append($ch) }
    }
    [void]$sb.Append('"')
    return $sb.ToString()
}

function New-FabricModJson {
    param(
        [string]$ModId,
        [string]$Name,
        [string]$Description,
        [string[]]$Authors,
        [string]$Environment,
        [string]$MainFqcn,
        [string]$ClientFqcn,
        [hashtable]$Target
    )
    $lines = @()
    $lines += '{'
    $lines += '  "schemaVersion": 1,'
    $lines += '  "id": ' + (ConvertTo-FabricJsonString $ModId) + ','
    $lines += '  "version": "${version}",'
    $lines += '  "name": ' + (ConvertTo-FabricJsonString $Name) + ','
    $lines += '  "description": ' + (ConvertTo-FabricJsonString $Description) + ','
    $lines += '  "authors": ['
    for ($i = 0; $i -lt $Authors.Count; $i++) {
        $comma = ''
        if ($i -lt ($Authors.Count - 1)) { $comma = ',' }
        $lines += '    ' + (ConvertTo-FabricJsonString $Authors[$i]) + $comma
    }
    $lines += '  ],'
    $lines += '  "license": "CC0-1.0",'
    $lines += '  "icon": ' + (ConvertTo-FabricJsonString ('assets/' + $ModId + '/icon.png')) + ','
    $lines += '  "environment": ' + (ConvertTo-FabricJsonString $Environment) + ','
    $lines += '  "entrypoints": {'
    $lines += '    "main": ['
    $lines += '      ' + (ConvertTo-FabricJsonString $MainFqcn)
    if ($ClientFqcn -ne '') {
        $lines += '    ],'
        $lines += '    "client": ['
        $lines += '      ' + (ConvertTo-FabricJsonString $ClientFqcn)
    }
    $lines += '    ]'
    $lines += '  },'
    $lines += '  "depends": {'
    $depEntries = @()
    $depEntries += '    "fabricloader": ' + (ConvertTo-FabricJsonString ('>=' + $Target.loaderVersion))
    $depEntries += '    "minecraft": ' + (ConvertTo-FabricJsonString ('~' + $Target.mcVersion))
    $depEntries += '    "java": ' + (ConvertTo-FabricJsonString ('>=' + [string]$Target.javaRelease))
    if ($Target.fabricApiVersion -ne '') {
        $depEntries += '    "fabric-api": "*"'
    }
    $lines += ($depEntries -join ",`n")
    $lines += '  }'
    $lines += '}'
    return (($lines -join "`n") + "`n")
}

function Get-ClassNameFromModId([string]$modId) {
    $parts = @($modId -split '[_\-]+' | Where-Object { $_ -ne '' })
    $sb = New-Object System.Text.StringBuilder
    foreach ($p in $parts) {
        if ($p.Length -gt 0) {
            [void]$sb.Append($p.Substring(0, 1).ToUpperInvariant())
            if ($p.Length -gt 1) { [void]$sb.Append($p.Substring(1)) }
        }
    }
    $base = $sb.ToString()
    if ($base -eq '') { return 'Mod' }
    if ($base -match 'Mod$') { return $base }
    return ($base + 'Mod')
}

function Write-FabricScaffold {
    param(
        [string]$ProjectDir,
        [string]$ModId,
        [string]$Name,
        [string]$PackageName,
        [string]$Description,
        [string[]]$Authors,
        [string]$Environment = '*',
        [string]$ModVersion = '1.0.0',
        [bool]$ClientEntry = $true,
        $Target
    )

    $mainClass = Get-ClassNameFromModId $ModId
    $clientClass = if ($ClientEntry) { $mainClass + 'Client' } else { '' }
    $pkgPath = $PackageName.Replace('.', '\')
    $mainFqcn = $PackageName + '.' + $mainClass
    $clientFqcn = ''
    if ($ClientEntry) { $clientFqcn = $PackageName + '.' + $clientClass }

    Ensure-Directory $ProjectDir
    Ensure-Directory (Join-Path $ProjectDir ('src/main/java/' + $pkgPath.Replace('\', '/')))
    Ensure-Directory (Join-Path $ProjectDir 'src/main/resources/assets')
    Ensure-Directory (Join-Path $ProjectDir 'gradle/wrapper')

    # ---- Gradle Wrapper / LICENSE / 图标：从启动器内置模板复制 ----
    $templateDir = Join-Path $script:FabricPluginRoot 'template'
    $copies = @(
        @('gradlew', 'gradlew'),
        @('gradlew.bat', 'gradlew.bat'),
        @('gradle\wrapper\gradle-wrapper.jar', 'gradle\wrapper\gradle-wrapper.jar'),
        @('gradle\wrapper\gradle-wrapper.properties', 'gradle\wrapper\gradle-wrapper.properties'),
        @('LICENSE', 'LICENSE')
    )
    foreach ($pair in $copies) {
        $src = Join-Path $templateDir $pair[0]
        $dst = Join-Path $ProjectDir $pair[1]
        if (Test-Path -LiteralPath $src) {
            Ensure-Directory (Split-Path -Parent $dst)
            [System.IO.File]::Copy($src, $dst, $true)
        }
    }
    $iconSrc = Join-Path $script:FabricPluginRoot 'assets/icon.png'
    $iconDst = Join-Path $ProjectDir ('src/main/resources/assets/' + $ModId + '/icon.png')
    if (Test-Path -LiteralPath $iconSrc) {
        Ensure-Directory (Split-Path -Parent $iconDst)
        [System.IO.File]::Copy($iconSrc, $iconDst, $true)
    }

    # ---- build.gradle ----
    $loomPlugin = $Target.loomPluginId
    if ([string]::IsNullOrWhiteSpace($loomPlugin)) { $loomPlugin = 'fabric-loom' }

    $mappingLine = ''
    if ($Target.mappings -eq 'yarn') {
        $mappingLine = '    mappings "net.fabricmc:yarn:${project.yarn_mappings}:v2"' + "`n"
    } elseif ($Target.mappings -eq 'mojmap') {
        $mappingLine = '    mappings loom.officialMojangMappings()' + "`n"
    }

    $impl = 'modImplementation'
    if ($Target.unobfuscated) { $impl = 'implementation' }

    $apiLine = ''
    if ($Target.fabricApiVersion -ne '') {
        $apiLine = '    ' + $impl + ' "net.fabricmc.fabric-api:fabric-api:${project.fabric_api_version}"' + "`n"
    }

    $buildGradle = @'
plugins {
    id '@@LOOM_PLUGIN@@' version "${loom_version}"
}

repositories {
    // Loom 会自动添加 Minecraft 与依赖的仓库；需要额外依赖时再加在这里。
}

dependencies {
    minecraft "com.mojang:minecraft:${project.minecraft_version}"
@@MAPPINGS_LINE@@    @@IMPL@@ "net.fabricmc:fabric-loader:${project.loader_version}"
@@API_LINE@@}

processResources {
    def version = project.version
    inputs.property "version", version

    filesMatching("fabric.mod.json") {
        expand "version": version
    }
}

tasks.withType(JavaCompile).configureEach {
    it.options.release = @@JAVA_RELEASE@@
    it.options.encoding = "UTF-8"
}

java {
    sourceCompatibility = JavaVersion.VERSION_@@JAVA_COMPAT@@
    targetCompatibility = JavaVersion.VERSION_@@JAVA_COMPAT@@
}

jar {
    def projectName = project.name
    inputs.property "projectName", projectName

    from("LICENSE") {
        rename { "${it}_$projectName" }
    }
}
'@

    $buildGradle = $buildGradle.Replace('@@LOOM_PLUGIN@@', $loomPlugin)
    $buildGradle = $buildGradle.Replace('@@MODID@@', $ModId)
    $buildGradle = $buildGradle.Replace('@@MAPPINGS_LINE@@', $mappingLine)
    $buildGradle = $buildGradle.Replace('@@API_LINE@@', $apiLine)
    $buildGradle = $buildGradle.Replace('@@IMPL@@', $impl)
    $buildGradle = $buildGradle.Replace('@@JAVA_RELEASE@@', [string]$Target.javaRelease)
    $buildGradle = $buildGradle.Replace('@@JAVA_COMPAT@@', [string]$Target.javaCompat)
    Write-TextFileUtf8 (Join-Path $ProjectDir 'build.gradle') $buildGradle

    # ---- settings.gradle ----
    $settingsGradle = @'
pluginManagement {
    repositories {
        maven {
            name = 'Fabric'
            url = 'https://maven.fabricmc.net/'
        }
        gradlePluginPortal()
    }
}

rootProject.name = '@@MODID@@'
'@
    Write-TextFileUtf8 (Join-Path $ProjectDir 'settings.gradle') $settingsGradle.Replace('@@MODID@@', $ModId)

    # ---- gradle.properties ----
    $props = New-Object System.Text.StringBuilder
    [void]$props.AppendLine('org.gradle.jvmargs=-Xmx2G')
    [void]$props.AppendLine('org.gradle.parallel=true')
    [void]$props.AppendLine('org.gradle.configuration-cache=true')
    [void]$props.AppendLine('')
    [void]$props.AppendLine('# Fabric')
    [void]$props.AppendLine('minecraft_version=' + $Target.mcVersion)
    if ($Target.mappings -eq 'yarn') {
        [void]$props.AppendLine('yarn_mappings=' + $Target.yarnVersion)
    }
    [void]$props.AppendLine('loader_version=' + $Target.loaderVersion)
    [void]$props.AppendLine('loom_version=' + $Target.loomVersion)
    [void]$props.AppendLine('')
    [void]$props.AppendLine('# Mod')
    [void]$props.AppendLine('version=' + $ModVersion)
    [void]$props.AppendLine('group=' + $PackageName)
    [void]$props.AppendLine('')
    [void]$props.AppendLine('# Dependencies')
    if ($Target.fabricApiVersion -ne '') {
        [void]$props.AppendLine('fabric_api_version=' + $Target.fabricApiVersion)
    } else {
        [void]$props.AppendLine('# fabric_api_version=（当前工程未依赖 Fabric API）')
    }
    Write-TextFileUtf8 (Join-Path $ProjectDir 'gradle.properties') $props.ToString()

    # ---- .gitignore ----
    $gitignore = @'
.gradle/
build/
build-logs/
run/
out/
.idea/
*.iml
*.log
.DS_Store
'@
    Write-TextFileUtf8 (Join-Path $ProjectDir '.gitignore') $gitignore

    # ---- fabric.mod.json ----
    $authorList = @($Authors | Where-Object { $_ -ne '' })
    if ($authorList.Count -eq 0) { $authorList = @('Minecraft Player') }

    $modJson = New-FabricModJson -ModId $ModId -Name $Name -Description $Description `
        -Authors $authorList -Environment $Environment -MainFqcn $mainFqcn `
        -ClientFqcn $clientFqcn -Target $Target
    Write-TextFileUtf8 (Join-Path $ProjectDir 'src/main/resources/fabric.mod.json') $modJson

    # ---- 入口类 ----
    $mainSource = @'
package @@PACKAGE@@;

import net.fabricmc.api.ModInitializer;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;

public class @@CLASS@@ implements ModInitializer {
    public static final String MOD_ID = "@@MODID@@";
    public static final Logger LOGGER = LoggerFactory.getLogger(MOD_ID);

    @Override
    public void onInitialize() {
        LOGGER.info("模组 {} 已加载", MOD_ID);
    }
}
'@
    $mainSource = $mainSource.Replace('@@PACKAGE@@', $PackageName).Replace('@@CLASS@@', $mainClass).Replace('@@MODID@@', $ModId)
    Write-TextFileUtf8 (Join-Path $ProjectDir ('src/main/java/' + $pkgPath + '/' + $mainClass + '.java')) ($mainSource + [Environment]::NewLine)

    if ($ClientEntry) {
        $clientSource = @'
package @@PACKAGE@@;

import net.fabricmc.api.ClientModInitializer;

public class @@CLIENT_CLASS@@ implements ClientModInitializer {
    @Override
    public void onInitializeClient() {
        @@MAIN_CLASS@@.LOGGER.info("模组 {} 的客户端已加载", @@MAIN_CLASS@@.MOD_ID);
    }
}
'@
        $clientSource = $clientSource.Replace('@@PACKAGE@@', $PackageName).Replace('@@CLIENT_CLASS@@', $clientClass).Replace('@@MAIN_CLASS@@', $mainClass)
        Write-TextFileUtf8 (Join-Path $ProjectDir ('src/main/java/' + $pkgPath + '/' + $clientClass + '.java')) ($clientSource + [Environment]::NewLine)
    }

    # ---- README ----
    $mappingText = '无（Minecraft 已不再混淆）'
    if ($Target.mappings -eq 'yarn') { $mappingText = 'Yarn ' + $Target.yarnVersion }
    elseif ($Target.mappings -eq 'mojmap') { $mappingText = 'Mojang 官方映射' }
    $apiText = '未依赖'
    if ($Target.fabricApiVersion -ne '') { $apiText = $Target.fabricApiVersion }

    $readme = @'
# @@NAME@@

@@DESCRIPTION@@

- 模组 id：`@@MODID@@`
- Minecraft：@@MC@@
- Fabric Loader：@@LOADER@@
- 映射：@@MAPPINGS@@
- Fabric API：@@API@@
- Java 编译目标：@@JAVA@@；构建用 JDK：@@BUILD_JDK@@
- 作者：@@AUTHORS@@

## 构建

需要安装 JDK @@BUILD_JDK@@ 或更高（Loom @@LOOM@@ 本身的要求；编译目标是 Java @@JAVA@@）。在工程目录打开终端：

```bash
./gradlew build      # Windows 用 gradlew.bat build
```

第一次构建会下载 Minecraft 和依赖。成功后的模组文件在 `build/libs/`，文件名形如 `@@MODID@@-@@VERSION@@.jar`（`-sources.jar` 是源码包，不用装）。

## 装进游戏

把这个 jar 放进 Minecraft 实例的 `mods` 目录，启动 @@MC@@ 的 Fabric 即可。
如果以后用到了 Fabric API，实例里还需要装一份对应游戏版本的 Fabric API。

本工程由「方块盒子 AI 助手 · AI Fabric 模组生成器」创建。
'@
    $readme = $readme.Replace('@@NAME@@', $Name)
    $readme = $readme.Replace('@@DESCRIPTION@@', $Description)
    $readme = $readme.Replace('@@MODID@@', $ModId)
    $readme = $readme.Replace('@@MC@@', $Target.mcVersion)
    $readme = $readme.Replace('@@LOADER@@', $Target.loaderVersion)
    $readme = $readme.Replace('@@MAPPINGS@@', $mappingText)
    $readme = $readme.Replace('@@API@@', $apiText)
    $readme = $readme.Replace('@@JAVA@@', [string]$Target.javaRelease)
    $readme = $readme.Replace('@@BUILD_JDK@@', [string]$Target.jvmMinimum)
    $readme = $readme.Replace('@@LOOM@@', $Target.loomVersion)
    $readme = $readme.Replace('@@AUTHORS@@', ($authorList -join ', '))
    $readme = $readme.Replace('@@VERSION@@', $ModVersion)
    Write-TextFileUtf8 (Join-Path $ProjectDir 'README.md') $readme

    return @{
        mainClass    = $mainClass
        mainFqcn     = $mainFqcn
        clientClass  = $clientClass
        clientFqcn   = $clientFqcn
        package      = $PackageName
    }
}
