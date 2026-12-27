# ============================================================================
#  AI NeoForge 模组生成器 —— NeoForge 版本 / 构建插件辅助
# ============================================================================

function Get-NeoForgeMcPrefix([string]$mcVersion) {
    $parts = $mcVersion -split '\.'
    if ($parts.Count -ge 2 -and $parts[0] -eq '1') {
        return ($parts[1] + '.' + $parts[2] + '.')
    }
    return ($mcVersion + '.')
}

function Compare-McVersion([string]$a, [string]$b) {
    try {
        $va = [version](($a -replace '[^0-9.]', ''))
        $vb = [version](($b -replace '[^0-9.]', ''))
        return $va.CompareTo($vb)
    } catch {
        return 0
    }
}

function Test-NeoForgeMcSupported([string]$mcVersion) {
    if ([string]::IsNullOrWhiteSpace($mcVersion)) { return $false }
    # 本工具只支持 1.21.1 及以上；1.20.x / 1.21.0 的 NeoForge 构建依赖与当前
    # ModDevGradle 工具链不匹配，旧版本请改用 Forge。
    return ((Compare-McVersion $mcVersion '1.21.1') -ge 0)
}

function Get-NeoForgeVersions([string]$mcVersion) {
    $versions = @()
    try {
        $list = Invoke-FabricRest ('https://bmclapi2.bangbang93.com/neoforge/list/' + $mcVersion) 30
        foreach ($item in @($list)) {
            $v = To-Str (Get-Prop $item 'version' '')
            if ($v -ne '') { $versions += $v }
        }
    } catch { }

    if ($versions.Count -eq 0) {
        # 退路：直接读 NeoForged Maven 元数据（ForgeCDN 镜像）。
        $prefix = Get-NeoForgeMcPrefix $mcVersion
        try {
            $url = 'https://neoforged.forgecdn.net/releases/net/neoforged/neoforge/maven-metadata.xml'
            $resp = Invoke-WebRequest -Uri $url -UseBasicParsing -TimeoutSec 30 -Headers @{ 'User-Agent' = $script:FabricUserAgent }
            $content = $resp.Content
            if ($content -is [byte[]]) { $content = [System.Text.Encoding]::UTF8.GetString($content) } else { $content = [string]$content }
            [xml]$xml = $content
            foreach ($v in @($xml.metadata.versioning.versions.version)) {
                $sv = [string]$v
                if ($sv.StartsWith($prefix)) { $versions += $sv }
            }
        } catch { }
    }

    return @($versions)
}

function Resolve-NeoForgeVersion([string]$mcVersion, [string]$explicitVersion, $instanceInfo) {
    $v = To-Str $explicitVersion
    if ($v -ne '') {
        if ($v.StartsWith($mcVersion + '-')) { $v = $v.Substring($mcVersion.Length + 1) }
        return $v
    }

    if ($null -ne $instanceInfo -and $instanceInfo.neoforge -and
        (To-Str $instanceInfo.clientVersion) -eq $mcVersion -and
        (To-Str $instanceInfo.neoforgeVersion) -ne '') {
        return (To-Str $instanceInfo.neoforgeVersion)
    }

    $versions = @(Get-NeoForgeVersions $mcVersion)
    if ($versions.Count -eq 0) {
        throw ('找不到 Minecraft ' + $mcVersion + ' 的 NeoForge 版本。NeoForge 模组编写支持 1.21.1 及以上，请换一个版本或显式传 neoforge_version。')
    }

    $stable = @($versions | Where-Object { $_ -notmatch '(?i)-beta' })
    if ($stable.Count -gt 0) { return [string]$stable[$stable.Count - 1] }
    return [string]$versions[$versions.Count - 1]
}

function Initialize-NeoForgeNfrtCache {
    # NeoForge 的 NFRT 在重编译阶段会按 NeoForge 依赖去官方 Maven 下载少量库；
    # 这里先把已知会缺的几个小库预置到 NFRT 缓存（来自 ForgeCDN 镜像），
    # 避免官方仓库不可达时构建卡住。
    $gradleHome = To-Str $env:GRADLE_USER_HOME
    if ($gradleHome -eq '') { $gradleHome = Join-Path $HOME '.gradle' }
    $nfrtHome = Join-Path $gradleHome 'caches\neoformruntime'
    $libs = @(
        @{ Path = 'com/google/j2objc/j2objc-annotations/1.3/j2objc-annotations-1.3.jar' },
        @{ Path = 'commons-io/commons-io/2.11.0/commons-io-2.11.0.jar' },
        @{ Path = 'com/google/code/gson/gson/2.10/gson-2.10.jar' },
        @{ Path = 'com/google/errorprone/error_prone_annotations/2.11.0/error_prone_annotations-2.11.0.jar' },
        @{ Path = 'org/slf4j/slf4j-api/2.0.7/slf4j-api-2.0.7.jar' }
    )
    foreach ($lib in $libs) {
        $rel = [string]$lib.Path
        $dest = Join-Path $nfrtHome ('artifacts\' + $rel.Replace('/', '\'))
        if (Test-Path -LiteralPath $dest) { continue }
        Ensure-Directory (Split-Path -Parent $dest)
        $url = 'https://neoforged.forgecdn.net/releases/' + $rel
        $tmp = $dest + '.download'
        try {
            Invoke-WebRequest -Uri $url -OutFile $tmp -UseBasicParsing -TimeoutSec 60 -Headers @{ 'User-Agent' = $script:FabricUserAgent }
            if ((Test-Path -LiteralPath $tmp) -and ((Get-Item -LiteralPath $tmp).Length -gt 0)) {
                Move-Item -LiteralPath $tmp -Destination $dest -Force
            }
        } catch {
            try { if (Test-Path -LiteralPath $tmp) { [System.IO.File]::Delete($tmp) } } catch { }
        }
    }
}

function Get-NeoForgePluginVersion {
    $fallback = '2.0.152'
    try {
        $url = 'https://neoforged.forgecdn.net/releases/net/neoforged/moddev-gradle/maven-metadata.xml'
        $resp = Invoke-WebRequest -Uri $url -UseBasicParsing -TimeoutSec 30 -Headers @{ 'User-Agent' = $script:FabricUserAgent }
        $content = $resp.Content
        if ($content -is [byte[]]) { $content = [System.Text.Encoding]::UTF8.GetString($content) } else { $content = [string]$content }
        [xml]$xml = $content
        $candidates = @($xml.metadata.versioning.versions.version | ForEach-Object { [string]$_ } |
            Where-Object { $_ -match '^2\.0\.' -and $_ -notmatch '(?i)-' })
        if ($candidates.Count -gt 0) { return $candidates[$candidates.Count - 1] }
    } catch { }
    return $fallback
}
