# ============================================================================
#  AI Fabric 模组生成器 · Fabric 版本解析 / 网络 / JDK 查找
#  兼容 Windows PowerShell 5.1
# ============================================================================

$ErrorActionPreference = 'Stop'

$script:FabricUserAgent = 'BlockBox-AI-FabricMod/1.0 (+https://mcblockbox.top)'

try { Add-Type -AssemblyName System.IO.Compression.FileSystem -ErrorAction SilentlyContinue } catch { }

function Get-InstalledFabricApiVersion([string]$instancePath) {
    $p = To-Str $instancePath
    if ($p -eq '') { return '' }
    $mods = Join-Path $p 'mods'
    if (-not (Test-Path -LiteralPath $mods)) { return '' }
    $jars = @(Get-ChildItem -LiteralPath $mods -Filter '*.jar' -File -ErrorAction SilentlyContinue |
        Where-Object { $_.Name -match '(?i)fabric[-_ ]?api' } |
        Sort-Object LastWriteTime -Descending)
    foreach ($jar in $jars) {
        try {
            $z = [System.IO.Compression.ZipFile]::OpenRead($jar.FullName)
            try {
                $entry = $z.Entries | Where-Object { $_.FullName -eq 'fabric.mod.json' } | Select-Object -First 1
                if ($null -ne $entry) {
                    $reader = New-Object System.IO.StreamReader($entry.Open(), [System.Text.Encoding]::UTF8)
                    try { $text = $reader.ReadToEnd() } finally { $reader.Close() }
                    $mod = $text | ConvertFrom-Json
                    if ((To-Str (Get-Prop $mod 'id' '')) -eq 'fabric-api') {
                        $v = To-Str (Get-Prop $mod 'version' '')
                        if ($v -ne '') { return $v }
                    }
                }
            } finally {
                $z.Dispose()
            }
        } catch { }
    }
    return ''
}

function Get-McVersionFacts([string]$mcVersion) {
    $mc = To-Str $mcVersion
    $major = 0
    $minor = 0
    $patch = 0
    $snapshotYear = 0

    if ($mc -match '^(\d{2})w\d+[a-z]') {
        $snapshotYear = [int]$Matches[1]
    } elseif ($mc -match '^1\.(\d+)(?:\.(\d+))?') {
        $major = 1
        $minor = [int]$Matches[1]
        if ($Matches.Count -gt 2 -and $Matches[2] -ne '') { $patch = [int]$Matches[2] }
    } elseif ($mc -match '^(\d+)(?:\.(\d+))?(?:\.(\d+))?') {
        $major = [int]$Matches[1]
        if ($Matches.Count -gt 2 -and $Matches[2] -ne '') { $minor = [int]$Matches[2] }
        if ($Matches.Count -gt 3 -and $Matches[3] -ne '') { $patch = [int]$Matches[3] }
    }

    $release = 21
    if ($snapshotYear -gt 0) {
        if ($snapshotYear -ge 26) { $release = 25 } else { $release = 21 }
    } elseif ($major -ge 26) {
        $release = 25
    } elseif ($major -eq 1) {
        if ($minor -le 16) { $release = 8 }
        elseif ($minor -eq 17) { $release = 16 }
        elseif ($minor -le 19 -or ($minor -eq 20 -and $patch -le 4)) { $release = 17 }
        else { $release = 21 }
    }

    $compat = [string]$release
    if ($release -eq 8) { $compat = '1_8' }

    return @{
        mcVersion   = $mc
        major       = $major
        minor       = $minor
        patch       = $patch
        javaRelease = $release
        javaCompat  = $compat
        unobfuscated = (($major -ge 26) -or ($snapshotYear -ge 26))
    }
}

function Invoke-FabricRest([string]$url, [int]$timeoutSeconds = 25) {
    try { [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12 } catch { }
    $headers = @{ 'User-Agent' = $script:FabricUserAgent }
    return (Invoke-RestMethod -Uri $url -Headers $headers -TimeoutSec $timeoutSeconds -ErrorAction Stop)
}

function Get-FabricLatestStableGame {
    $games = @(Invoke-FabricRest 'https://meta.fabricmc.net/v2/versions/game')
    $stable = @($games | Where-Object { $_.stable -eq $true }) | Select-Object -First 1
    if ($null -eq $stable) { $stable = $games | Select-Object -First 1 }
    if ($null -eq $stable) { throw 'Fabric 版本清单为空' }
    return (To-Str $stable.version)
}

function Resolve-FabricTarget {
    param(
        [string]$mcVersion = '',
        [string]$loaderVersion = '',
        [string]$yarnVersion = '',
        [string]$fabricApiVersion = '',
        [string]$mappings = '',
        [string]$modVersion = '1.0.0',
        $instanceInfo = $null
    )

    $notes = New-Object System.Collections.ArrayList
    $mc = To-Str $mcVersion

    if ($mc -eq '' -and $instanceInfo -and (To-Str $instanceInfo.clientVersion) -ne '') {
        $mc = To-Str $instanceInfo.clientVersion
        [void]$notes.Add('Minecraft 版本取自方块盒子当前实例：' + $mc)
    }
    if ($mc -eq '') {
        try {
            $mc = Get-FabricLatestStableGame
            [void]$notes.Add('Minecraft 版本取 Fabric 最新稳定版：' + $mc)
        } catch {
            throw ('无法获取 Minecraft 版本清单（' + $_.Exception.Message + '）；请传入 mc_version，或检查网络。')
        }
    }

    $facts = Get-McVersionFacts $mc

    $map = (To-Str $mappings).ToLowerInvariant()
    if ($map -eq '') { $map = 'yarn' }
    if ($map -ne 'yarn' -and $map -ne 'mojmap') {
        throw 'mappings 只能是 yarn 或 mojmap。'
    }
    if ($facts.unobfuscated) {
        $map = 'none'
        [void]$notes.Add($mc + ' 的 Minecraft 已不再混淆，工程不需要也不会使用映射。')
    }

    # ---- Fabric Loader ----
    # 当前实例和目标是同一个游戏版本时，优先用它正在用的 Loader / Fabric API 版本，
    # 这样建出来的模组能直接装进这个实例，不会因为版本比实例里的新而加载失败。
    $loader = To-Str $loaderVersion
    $instanceMatches = ($null -ne $instanceInfo -and (To-Str $instanceInfo.clientVersion) -eq $mc)
    if ($loader -eq '' -and $instanceMatches -and $instanceInfo.fabric -and (To-Str $instanceInfo.loaderVersion) -ne '') {
        $loader = To-Str $instanceInfo.loaderVersion
        [void]$notes.Add('Fabric Loader 版本取自当前实例：' + $loader)
    }
    if ($loader -eq '') {
        try {
            $list = @(Invoke-FabricRest ('https://meta.fabricmc.net/v2/versions/loader/' + [uri]::EscapeDataString($mc)))
            if ($list.Count -gt 0) {
                $loader = To-Str $list[0].loader.version
                [void]$notes.Add('Fabric Loader 版本取自 Fabric 官方元数据。')
            }
        } catch {
            [void]$notes.Add('查询 Fabric Loader 版本失败：' + $_.Exception.Message)
        }
    }
    if ($loader -eq '' -and $instanceMatches -and (To-Str $instanceInfo.loaderVersion) -ne '') {
        $loader = To-Str $instanceInfo.loaderVersion
        [void]$notes.Add('Fabric Loader 版本取自当前实例。')
    }
    if ($loader -eq '') {
        throw '无法获取 Fabric Loader 版本；请传入 loader_version，或检查网络。'
    }

    # ---- Yarn 映射（Mojmap / 未混淆版本不需要） ----
    $yarn = ''
    if ($map -eq 'yarn') {
        $yarn = To-Str $yarnVersion
        if ($yarn -eq '') {
            try {
                $list = @(Invoke-FabricRest ('https://meta.fabricmc.net/v2/versions/yarn/' + [uri]::EscapeDataString($mc)))
                if ($list.Count -gt 0) {
                    $yarn = To-Str $list[0].version
                    [void]$notes.Add('Yarn 映射版本取自 Fabric 官方元数据。')
                }
            } catch {
                [void]$notes.Add('查询 Yarn 映射版本失败：' + $_.Exception.Message)
            }
        }
        if ($yarn -eq '') {
            throw '无法获取 Yarn 映射版本；请传入 yarn_version，或把 mappings 改成 mojmap（Mojang 官方映射）。'
        }
    } elseif ($map -eq 'mojmap') {
        [void]$notes.Add('使用 Mojang 官方映射（代码里的类名和 Mojang 文档一致）。')
    }

    # ---- Fabric API ----
    $api = To-Str $fabricApiVersion
    if ($api -eq '' -and $instanceMatches -and (To-Str $instanceInfo.path) -ne '') {
        $installedApi = Get-InstalledFabricApiVersion (To-Str $instanceInfo.path)
        if ($installedApi -ne '') {
            $api = $installedApi
            [void]$notes.Add('Fabric API 版本取自当前实例已安装的模组：' + $api)
        }
    }
    if ($api -eq '') {
        try {
            $encGame = [uri]::EscapeDataString('["' + $mc + '"]')
            $encLoader = [uri]::EscapeDataString('["fabric"]')
            $url = 'https://api.modrinth.com/v2/project/fabric-api/version?game_versions=' + $encGame + '&loaders=' + $encLoader
            $versions = @(Invoke-FabricRest $url)
            if ($versions.Count -gt 0) {
                $api = To-Str $versions[0].version_number
                [void]$notes.Add('Fabric API 版本取自 Modrinth。')
            }
        } catch {
            [void]$notes.Add('查询 Modrinth 的 Fabric API 版本失败：' + $_.Exception.Message)
        }
    }
    if ($api -eq '') {
        try {
            try { [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12 } catch { }
            $headers = @{ 'User-Agent' = $script:FabricUserAgent }
            $resp = Invoke-WebRequest -Uri 'https://maven.fabricmc.net/net/fabricmc/fabric-api/fabric-api/maven-metadata.xml' `
                -Headers $headers -UseBasicParsing -TimeoutSec 25 -ErrorAction Stop
            [xml]$xml = $resp.Content
            $candidates = @($xml.metadata.versioning.versions.version | Where-Object { $_ -like ('*+' + $mc) })
            if ($candidates.Count -gt 0) {
                $api = To-Str ($candidates | Select-Object -Last 1)
                [void]$notes.Add('Fabric API 版本取自 Fabric Maven 元数据。')
            }
        } catch {
            [void]$notes.Add('查询 Fabric Maven 的 Fabric API 版本失败：' + $_.Exception.Message)
        }
    }
    if ($api -eq '') {
        [void]$notes.Add('没有查到匹配 ' + $mc + ' 的 Fabric API 版本，工程会先不依赖 Fabric API；需要时再用 fabric_mod_write 补上。')
    }

    # ---- Loom / Gradle ----
    # Loom 1.20 起需要 Java 25 才能跑 Gradle；1.21 及更早的版本用 Loom 1.15.5，
    # JDK 17 / 21 就能构建，和大多数玩家机器上的 Java 一致。
    $loom = '1.15.5'
    $loomPluginId = 'fabric-loom'
    $jvmMinimum = 21
    if ($facts.unobfuscated) {
        $loom = '1.20-SNAPSHOT'
        $loomPluginId = 'net.fabricmc.fabric-loom'
        $jvmMinimum = 25
        [void]$notes.Add('目标版本使用 Loom ' + $loom + '，运行 Gradle 需要 JDK 25。')
    } else {
        [void]$notes.Add('使用 Loom ' + $loom + '，运行 Gradle 需要 JDK 21。')
    }
    $gradleVersion = ''
    try {
        $wrapperProps = Join-Path $script:FabricPluginRoot 'template/gradle/wrapper/gradle-wrapper.properties'
        if (Test-Path -LiteralPath $wrapperProps) {
            $distLine = Get-Content -LiteralPath $wrapperProps -Encoding UTF8 -ErrorAction SilentlyContinue |
                Where-Object { $_ -match '^distributionUrl=' } | Select-Object -First 1
            if ($distLine -and $distLine -match 'gradle-([0-9][^\-]+)-bin\.zip') {
                $gradleVersion = $Matches[1]
            }
        }
    } catch { }

    return @{
        mcVersion          = $mc
        loaderVersion      = $loader
        yarnVersion        = $yarn
        fabricApiVersion   = $api
        mappings           = $map
        modVersion         = (To-Str $modVersion)
        javaRelease        = $facts.javaRelease
        javaCompat         = $facts.javaCompat
        unobfuscated       = $facts.unobfuscated
        loomVersion        = $loom
        loomPluginId       = $loomPluginId
        jvmMinimum         = $jvmMinimum
        gradleVersion      = $gradleVersion
        notes              = $notes
    }
}

function Get-GradleProperty([string]$projectDir, [string]$key) {
    $file = Join-Path $projectDir 'gradle.properties'
    if (-not (Test-Path -LiteralPath $file)) { return '' }
    $escaped = [regex]::Escape($key)
    foreach ($line in (Get-Content -LiteralPath $file -Encoding UTF8 -ErrorAction SilentlyContinue)) {
        if ($line -match ('^\s*' + $escaped + '\s*=\s*(.*)$')) {
            return $Matches[1].Trim()
        }
    }
    return ''
}

function Get-ModProjectMcVersion([string]$projectDir) {
    $mc = Get-GradleProperty $projectDir 'minecraft_version'
    if ($mc -ne '') { return $mc }

    foreach ($name in @('build.gradle', 'build.gradle.kts')) {
        $p = Join-Path $projectDir $name
        if (-not (Test-Path -LiteralPath $p)) { continue }
        $text = [System.IO.File]::ReadAllText($p, [System.Text.Encoding]::UTF8)
        if ($text -match 'net\.minecraftforge:forge:([0-9]+(?:\.[0-9]+)+)-') { return $Matches[1] }
        if ($text -match "mappings\s+channel:\s*['""]official['""],\s*version:\s*['""]([0-9]+(?:\.[0-9]+)+)['""]") { return $Matches[1] }
    }
    return ''
}

function Get-ModProjectForgeVersion([string]$projectDir) {
    $forge = Get-GradleProperty $projectDir 'forge_version'
    if ($forge -ne '') { return $forge }

    foreach ($name in @('build.gradle', 'build.gradle.kts')) {
        $p = Join-Path $projectDir $name
        if (-not (Test-Path -LiteralPath $p)) { continue }
        $text = [System.IO.File]::ReadAllText($p, [System.Text.Encoding]::UTF8)
        if ($text -match 'net\.minecraftforge:forge:[0-9]+(?:\.[0-9]+)+-([0-9][0-9A-Za-z.\-]*)') { return $Matches[1] }
    }
    return ''
}

function Get-ModProjectNeoForgeVersion([string]$projectDir) {
    $neo = Get-GradleProperty $projectDir 'neo_version'
    if ($neo -ne '') { return $neo }

    foreach ($name in @('build.gradle', 'build.gradle.kts')) {
        $p = Join-Path $projectDir $name
        if (-not (Test-Path -LiteralPath $p)) { continue }
        $text = [System.IO.File]::ReadAllText($p, [System.Text.Encoding]::UTF8)
        if ($text -match "neoForge\s*\{[\s\S]*?version\s*=\s*['""]([^'""]+)['""]") { return $Matches[1] }
    }
    return ''
}

function Get-ForgeGradleMajor([string]$projectDir) {
    foreach ($name in @('build.gradle', 'build.gradle.kts')) {
        $p = Join-Path $projectDir $name
        if (-not (Test-Path -LiteralPath $p)) { continue }
        $text = [System.IO.File]::ReadAllText($p, [System.Text.Encoding]::UTF8)
        if ($text -match "net\.minecraftforge\.gradle'?\s+version\s+'\[?([0-9]+)") { return [int]$Matches[1] }
    }
    return 0
}

function Get-JavacMajor([string]$javacPath) {
    if ([string]::IsNullOrWhiteSpace($javacPath) -or -not (Test-Path -LiteralPath $javacPath)) { return 0 }
    try {
        $out = (& $javacPath -version 2>&1 | Out-String)
    } catch {
        return 0
    }
    if ($out -match 'javac\s+1\.(\d+)') { return [int]$Matches[1] }
    if ($out -match 'javac\s+(\d+)') { return [int]$Matches[1] }
    return 0
}

function Get-JdkInfo([string]$jdkHome) {
    $h = To-Str $jdkHome
    if ($h -eq '') { return $null }
    $javac = Join-Path $h 'bin\javac.exe'
    if (-not (Test-Path -LiteralPath $javac)) { return $null }
    $major = Get-JavacMajor $javac
    if ($major -le 0) { return $null }
    return @{ home = $h; major = $major }
}

function Find-UsableJdk([int]$minimumMajor, [string]$preferredHome = '') {
    $min = [int]$minimumMajor
    if ($min -lt 17) { $min = 17 }   # Gradle 9 自身需要 Java 17+

    $preferred = To-Str $preferredHome
    if ($preferred -ne '') {
        $info = Get-JdkInfo $preferred
        if ($null -eq $info) {
            throw ('指定的 java_home 不是可用的 JDK（找不到 bin\javac.exe）：' + $preferred)
        }
        if ($info.major -lt $min) {
            throw ('指定的 JDK 是 Java ' + $info.major + '，这个工程至少需要 Java ' + $min + '。')
        }
        return $info
    }

    $candidates = New-Object System.Collections.ArrayList
    $seen = @{}

    $addCandidate = {
        param([string]$jdkHome)
        if ([string]::IsNullOrWhiteSpace($jdkHome)) { return }
        $h = $jdkHome.Trim().Trim('"')
        if ($h -eq '') { return }
        if ($h -match 'Oracle\\Java\\javapath$') { return }
        $key = $h.ToLowerInvariant()
        if ($seen.ContainsKey($key)) { return }
        $seen[$key] = $true
        $info = Get-JdkInfo $h
        if ($null -ne $info) { [void]$candidates.Add($info) }
    }

    if ($env:JAVA_HOME) { & $addCandidate $env:JAVA_HOME }

    # 当前 PATH 里的 java 如果是 JDK（而不是 javapath 链接），也可以作为候选。
    try {
        $cmd = Get-Command javac.exe -ErrorAction SilentlyContinue
        if ($cmd -and $cmd.Source) {
            $binDir = Split-Path -Parent $cmd.Source
            $homeDir = Split-Path -Parent $binDir
            & $addCandidate $homeDir
        }
    } catch { }

    $patterns = @()
    if ($env:ProgramFiles) {
        $patterns += (Join-Path $env:ProgramFiles 'Java\*')
        $patterns += (Join-Path $env:ProgramFiles 'Eclipse Adoptium\*')
        $patterns += (Join-Path $env:ProgramFiles 'Microsoft\*')
        $patterns += (Join-Path $env:ProgramFiles 'Zulu\*')
        $patterns += (Join-Path $env:ProgramFiles 'BellSoft\*')
        $patterns += (Join-Path $env:ProgramFiles 'Amazon Corretto\*')
        $patterns += (Join-Path $env:ProgramFiles 'AdoptOpenJDK\*')
        $patterns += (Join-Path $env:ProgramFiles 'OpenJDK\*')
    }
    if (${env:ProgramFiles(x86)}) {
        $patterns += (Join-Path ${env:ProgramFiles(x86)} 'Java\*')
    }
    if ($env:LOCALAPPDATA) {
        $patterns += (Join-Path $env:LOCALAPPDATA 'Programs\Eclipse Adoptium\*')
        $patterns += (Join-Path $env:LOCALAPPDATA 'Programs\Microsoft\*')
    }
    if ($HOME) {
        $patterns += (Join-Path $HOME '.jdks\*')
    }
    try {
        if (Get-Command Get-BbDataDir -ErrorAction SilentlyContinue) {
            $bbJdks = Join-Path (Get-BbDataDir) 'ai_jdks'
            if (Test-Path -LiteralPath $bbJdks) {
                $patterns += (Join-Path $bbJdks '*')
            }
        }
    } catch { }

    foreach ($pattern in $patterns) {
        try {
            $dirs = @(Get-ChildItem -Path $pattern -Directory -ErrorAction SilentlyContinue)
            foreach ($d in $dirs) { & $addCandidate $d.FullName }
        } catch { }
    }

    if ($candidates.Count -eq 0) { return $null }

    $exact = @($candidates | Where-Object { $_.major -eq $min })
    if ($exact.Count -gt 0) { return ($exact | Sort-Object { $_.home } | Select-Object -First 1) }

    $usable = @($candidates | Where-Object { $_.major -ge $min } | Sort-Object { $_.major })
    if ($usable.Count -gt 0) { return ($usable | Select-Object -First 1) }
    return $null
}

function Get-BuiltJars([string]$projectDir) {
    $libs = Join-Path $projectDir 'build/libs'
    if (-not (Test-Path -LiteralPath $libs)) { return @() }
    return @(Get-ChildItem -LiteralPath $libs -Filter '*.jar' -File -ErrorAction SilentlyContinue |
        Where-Object { $_.Name -notmatch '-sources\.jar$' -and $_.Name -notmatch '-javadoc\.jar$' -and $_.Name -notmatch '-dev\.jar$' -and $_.Name -notmatch '-unobfuscated\.jar$' } |
        Sort-Object LastWriteTime -Descending)
}
