# ============================================================================
#  AI Forge 模组生成器 —— Forge 版本 / MDK 辅助
# ============================================================================

# 这些 MC 版本使用 ForgeGradle 6 的 MDK 作底包，再改到目标 Forge 版本。
# ForgeGradle 6 可以用 JDK 17/21 构建；更新的 Forge 版本 MDK 可能要求 JDK 25。
function Get-ForgeMdkBaseVersion([string]$mcVersion) {
    switch ($mcVersion) {
        '1.20.1'  { return '47.3.0' }
        '1.20.4'  { return '49.2.13' }
        '1.20.6'  { return '50.1.0' }
        '1.21'    { return '51.0.33' }
        '1.21.1'  { return '52.0.57' }
        '1.21.4'  { return '54.0.0' }
        '1.21.5'  { return '55.0.0' }
        '1.21.8'  { return '58.0.0' }
        '1.21.11' { return '61.0.0' }
        default   { return '' }
    }
}

function Get-ForgePromotions([string]$mcVersion) {
    $url = 'https://files.minecraftforge.net/net/minecraftforge/forge/promotions_slim.json'
    $r = Invoke-FabricRest $url 30
    $promos = Get-Prop $r 'promos' $null
    $out = @{ recommended = ''; latest = '' }
    if ($null -eq $promos) { return $out }

    $rec = To-Str (Get-Prop $promos ($mcVersion + '-recommended') '')
    $lat = To-Str (Get-Prop $promos ($mcVersion + '-latest') '')
    $out.recommended = $rec
    $out.latest = $lat
    return $out
}

function Get-ForgeMavenVersions([string]$mcVersion) {
    $url = 'https://maven.minecraftforge.net/net/minecraftforge/forge/maven-metadata.xml'
    $headers = @{ 'User-Agent' = $script:FabricUserAgent }
    $resp = Invoke-WebRequest -Uri $url -UseBasicParsing -TimeoutSec 30 -Headers $headers
    $content = $resp.Content
    if ($content -is [byte[]]) { $content = [System.Text.Encoding]::UTF8.GetString($content) } else { $content = [string]$content }
    [xml]$xml = $content
    $all = @($xml.metadata.versioning.versions.version)
    return @($all | Where-Object { $_ -like ($mcVersion + '-*') })
}

function Resolve-ForgeVersion([string]$mcVersion, [string]$explicitVersion, $instanceInfo) {
    $v = To-Str $explicitVersion
    if ($v -ne '') {
        if ($v.StartsWith($mcVersion + '-')) { $v = $v.Substring($mcVersion.Length + 1) }
        return $v
    }

    # 当前实例是同一个 MC 的 Forge 实例时，优先用它的 Forge 版本，装上去最稳。
    if ($null -ne $instanceInfo -and $instanceInfo.forge -and
        (To-Str $instanceInfo.clientVersion) -eq $mcVersion -and
        (To-Str $instanceInfo.forgeVersion) -ne '') {
        return (To-Str $instanceInfo.forgeVersion)
    }

    $promo = @{ recommended = ''; latest = '' }
    try { $promo = Get-ForgePromotions $mcVersion } catch { }

    if ($promo.recommended -ne '') { return $promo.recommended }
    if ($promo.latest -ne '') { return $promo.latest }

    $versions = @()
    try { $versions = Get-ForgeMavenVersions $mcVersion } catch { }
    if ($versions.Count -gt 0) {
        $candidates = @()
        foreach ($full in $versions) {
            if ($full.StartsWith($mcVersion + '-')) {
                $candidates += $full.Substring($mcVersion.Length + 1)
            }
        }
        if ($candidates.Count -gt 0) {
            $best = $candidates | Sort-Object {
                try { [version]($_ -replace '[^0-9.]', '') } catch { [version]'0.0' }
            } | Select-Object -Last 1
            if ($best) { return [string]$best }
        }
    }

    throw ('查不到 Minecraft ' + $mcVersion + ' 对应的 Forge 版本。请换一个 Forge 支持的游戏版本，或显式传 forge_version。')
}

function Get-ForgeMdkUrl([string]$mcVersion, [string]$forgeVersion) {
    return ('https://maven.minecraftforge.net/net/minecraftforge/forge/' + $mcVersion + '-' + $forgeVersion +
            '/forge-' + $mcVersion + '-' + $forgeVersion + '-mdk.zip')
}

function Get-ForgeJdkAsset([int]$major) {
    $url = 'https://api.adoptium.net/v3/assets/latest/' + $major + '/hotspot?architecture=x64&image_type=jdk&os=windows&vendor=eclipse'
    $r = Invoke-FabricRest $url 30
    $list = @($r)
    if ($list.Count -eq 0) { return $null }
    $pkg = Get-Prop (Get-Prop $list[0] 'binary' $null) 'package' $null
    if ($null -eq $pkg) { return $null }
    $name = To-Str (Get-Prop $pkg 'name' '')
    if ($name -eq '') { return $null }
    return @{
        name     = $name
        checksum = (To-Str (Get-Prop $pkg 'checksum' '')).ToLowerInvariant()
        link     = To-Str (Get-Prop $pkg 'link' '')
    }
}

function Install-ForgeJdk([int]$major, [string]$dataRoot) {
    $found = Find-UsableJdk -minimumMajor $major
    if ($null -ne $found -and $found.major -eq $major) { return $found }

    $jdksDir = Join-Path $dataRoot 'ai_jdks'
    Ensure-Directory $jdksDir
    $dest = Join-Path $jdksDir ('jdk-' + $major)
    $existing = Get-JdkInfo $dest
    if ($null -ne $existing -and $existing.major -eq $major) { return $existing }

    $asset = $null
    try { $asset = Get-ForgeJdkAsset $major } catch { }

    if ($null -eq $asset) {
        # 退路：直接取清华镜像目录里的最新 zip。
        $indexUrl = 'https://mirrors.tuna.tsinghua.edu.cn/Adoptium/' + $major + '/jdk/x64/windows/'
        try {
            $html = (Invoke-WebRequest -Uri $indexUrl -UseBasicParsing -TimeoutSec 30 -Headers @{ 'User-Agent' = $script:FabricUserAgent }).Content
            $zips = @([regex]::Matches($html, 'href="([^"]+\.zip)"') | ForEach-Object { $_.Groups[1].Value })
            if ($zips.Count -gt 0) {
                $name = $zips[$zips.Count - 1]
                $asset = @{ name = $name; checksum = ''; link = ($indexUrl + $name) }
            }
        } catch { }
    }
    if ($null -eq $asset) {
        throw ('本机没有 JDK ' + $major + '，也查不到可下载的 Adoptium JDK 包。请手动安装 JDK ' + $major + '，或在有网络的环境重试。')
    }

    $name = To-Str $asset.name
    $tsinghua = 'https://mirrors.tuna.tsinghua.edu.cn/Adoptium/' + $major + '/jdk/x64/windows/' + $name
    $official = To-Str $asset.link
    $tmpRoot = Join-Path ([System.IO.Path]::GetTempPath()) ('BlockBox_jdk_' + [guid]::NewGuid().ToString('N'))
    Ensure-Directory $tmpRoot
    $zipPath = Join-Path $tmpRoot $name
    $extractDir = Join-Path $tmpRoot 'extract'
    Ensure-Directory $extractDir
    try {
        Write-Output ('没有找到 JDK ' + $major + '，正在下载 Adoptium JDK ' + $major + '（约 180MB）……')
        $oldProgress = $ProgressPreference
        $ProgressPreference = 'SilentlyContinue'
        $downloaded = $false
        $curl = Get-Command curl.exe -ErrorAction SilentlyContinue
        foreach ($u in @($tsinghua, $official)) {
            if ([string]::IsNullOrWhiteSpace($u)) { continue }
            if ($curl -and $curl.Source) {
                try {
                    & $curl.Source -L --fail --retry 2 --max-time 900 -sS -o $zipPath $u 2>$null
                    if ($LASTEXITCODE -eq 0 -and (Test-Path -LiteralPath $zipPath)) { $downloaded = $true; break }
                } catch { }
                try { [System.IO.File]::Delete($zipPath) } catch { }
            }
            try {
                Invoke-WebRequest -Uri $u -OutFile $zipPath -UseBasicParsing -TimeoutSec 900 -Headers @{ 'User-Agent' = $script:FabricUserAgent }
                if (Test-Path -LiteralPath $zipPath) { $downloaded = $true; break }
            } catch {
                try { [System.IO.File]::Delete($zipPath) } catch { }
            }
        }
        $ProgressPreference = $oldProgress
        if (-not $downloaded) {
            throw ('下载 JDK ' + $major + ' 失败；请检查网络，或手动安装 JDK ' + $major + '。')
        }

        $expected = To-Str $asset.checksum
        if ($expected -ne '') {
            $actual = (Get-FileHash -LiteralPath $zipPath -Algorithm SHA256).Hash.ToLowerInvariant()
            if ($actual -ne $expected) {
                throw ('下载的 JDK ' + $major + ' 校验失败（SHA-256 不匹配），已删除；请重试或手动安装。')
            }
        }

        Add-Type -AssemblyName System.IO.Compression.FileSystem -ErrorAction SilentlyContinue
        [System.IO.Compression.ZipFile]::ExtractToDirectory($zipPath, $extractDir)
        $javac = Get-ChildItem -LiteralPath $extractDir -Recurse -Filter 'javac.exe' -File -ErrorAction SilentlyContinue |
            Where-Object { $_.Directory.Name -eq 'bin' } | Select-Object -First 1
        if ($null -eq $javac) {
            throw ('下载的 JDK ' + $major + ' 解压后找不到 bin\javac.exe。')
        }
        $jdkHome = Split-Path -Parent (Split-Path -Parent $javac.FullName)
        $info = Get-JdkInfo $jdkHome
        if ($null -eq $info -or $info.major -ne $major) {
            throw ('下载的 JDK 版本不对（需要 Java ' + $major + '）。')
        }

        if (Test-Path -LiteralPath $dest) {
            [System.IO.Directory]::Delete($dest, $true)
        }
        Move-Item -LiteralPath $jdkHome -Destination $dest
        Write-Output ('已准备好 JDK ' + $major + '：' + $dest)
        return (Get-JdkInfo $dest)
    } finally {
        try { if (Test-Path -LiteralPath $extractDir) { [System.IO.Directory]::Delete($extractDir, $true) } } catch { }
        try { if (Test-Path -LiteralPath $tmpRoot) { [System.IO.Directory]::Delete($tmpRoot, $true) } } catch { }
    }
}
