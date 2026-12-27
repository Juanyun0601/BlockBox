# ============================================================================
#  AI 模组生成器 —— 模组安装（fabric_mod_install / forge_mod_install / neoforge_mod_install）
#  把构建好的 jar 复制到 Minecraft 实例的 mods 目录；Fabric / Forge / NeoForge 工程自动识别
# ============================================================================

$ErrorActionPreference = 'Stop'

. (Join-Path $PSScriptRoot 'lib/bb.ps1')
. (Join-Path $PSScriptRoot 'lib/fabric.ps1')

try {
    $input = Get-BbArgs ''
    $dirArg = To-Str (Get-Prop $input 'dir' '')
    $projectDir = Resolve-ProjectDir $dirArg -Existing
    $projectKind = Assert-ModProject $projectDir (Get-RequestedModLoader)

    $jars = @(Get-BuiltJars $projectDir)
    if ($jars.Count -eq 0) {
        throw ('还没有构建产物（build/libs 里没有可安装的 jar）；先调用 ' + (Get-ModToolName 'build') + '。')
    }

    $jarName = To-Str (Get-Prop $input 'jar_name' '')
    $chosen = $null
    if ($jarName -ne '') {
        if ($jarName -match '[\\/]' -or $jarName -match '\.\.') {
            throw 'jar_name 只写 build/libs 里的文件名，不要带路径。'
        }
        foreach ($j in $jars) {
            if ($j.Name.Equals($jarName, [System.StringComparison]::OrdinalIgnoreCase)) { $chosen = $j; break }
        }
        if ($null -eq $chosen) {
            throw ('build/libs 里没有找到 ' + $jarName + '；现有：' + (($jars | ForEach-Object { $_.Name }) -join '、'))
        }
    } else {
        $chosen = $jars[0]
    }

    $instancePath = To-Str (Get-Prop $input 'instance_path' '')
    if ($instancePath -eq '') { $instancePath = Get-CurrentInstancePath }
    if ($instancePath -eq '') {
        throw '没有指定实例目录（instance_path），也读不到方块盒子的当前实例。'
    }
    if ($instancePath -eq '~') {
        $instancePath = $HOME
    } elseif ($instancePath.StartsWith('~/') -or $instancePath.StartsWith('~\')) {
        $instancePath = Join-Path $HOME $instancePath.Substring(2)
    }
    if (-not [System.IO.Path]::IsPathRooted($instancePath)) {
        throw ('实例目录需要是绝对路径：' + $instancePath + '。可以先用 list_instances 查实例路径。')
    }
    $instancePath = [System.IO.Path]::GetFullPath($instancePath)
    if (-not (Test-Path -LiteralPath $instancePath -PathType Container)) {
        throw ('实例目录不存在：' + $instancePath)
    }
    if (-not (Test-BbPathAllowed $instancePath)) {
        throw ('工作区限制：实例目录不在允许的范围内：' + $instancePath)
    }

    $force = To-Bool (Get-Prop $input 'force' $false) $false
    $info = Get-InstanceVersionInfo $instancePath
    if ($projectKind -eq 'forge') {
        if (-not $info.forge -and -not $force) {
            if ($info.fabric -or $info.quilt) {
                throw ('这个实例是 Fabric/Quilt 实例，Forge 模组装不进去：' + $instancePath + '。请换到 Forge 实例，或先新建/下载一个 Forge 实例；确认要硬装就传 force=true。')
            }
            if ($info.neoforge) {
                throw ('这个实例是 NeoForge 实例，Forge 模组不能直接用：' + $instancePath + '。请换到 Forge 实例；确认要硬装就传 force=true。')
            }
            throw ('这个实例看起来没装 Forge（没在版本信息里找到 forge/fmlloader）：' + $instancePath + '。确认要装就传 force=true。')
        }
    } elseif ($projectKind -eq 'neoforge') {
        if (-not $info.neoforge -and -not $force) {
            if ($info.fabric -or $info.quilt) {
                throw ('这个实例是 Fabric/Quilt 实例，NeoForge 模组装不进去：' + $instancePath + '。请换到 NeoForge 实例，或先新建/下载一个 NeoForge 实例；确认要硬装就传 force=true。')
            }
            if ($info.forge) {
                throw ('这个实例是 Forge 实例，NeoForge 模组不能直接装进去：' + $instancePath + '。请换到 NeoForge 实例；确认要硬装就传 force=true。')
            }
            throw ('这个实例看起来没装 NeoForge（没在版本信息里找到 net.neoforged:neoforge）：' + $instancePath + '。确认要装就传 force=true。')
        }
    } else {
        $fabricLike = ($info.fabric -or $info.quilt)
        if (-not $fabricLike -and -not $force) {
            if ($info.forge -or $info.neoforge) {
                throw ('这个实例是 Forge/NeoForge 实例，Fabric 模组装不进去：' + $instancePath + '。请换到 Fabric 实例，或先新建/下载一个 Fabric 实例；确认要硬装就传 force=true。')
            }
            throw ('这个实例看起来没装 Fabric（没在版本信息里找到 fabric-loader，也没有 .fabric 目录）：' + $instancePath + '。确认要装就传 force=true。')
        }
    }

    # 版本对不上时先提醒（仍然允许安装，由用户决定）。
    $warnings = @()
    $projectMc = Get-ModProjectMcVersion $projectDir
    if ($projectMc -ne '' -and $info.clientVersion -ne '' -and $projectMc -ne $info.clientVersion) {
        $warnings += ('工程目标是 Minecraft ' + $projectMc + '，这个实例是 ' + $info.clientVersion + '；版本对不上时模组可能不会加载。')
    }
    if ($projectKind -eq 'fabric') {
        $projectFabricLoader = Get-GradleProperty $projectDir 'loader_version'
        if ($projectFabricLoader -ne '' -and $info.loaderVersion -ne '') {
            try {
                $a = [version]($projectFabricLoader -replace '[^0-9.]', '')
                $b = [version]($info.loaderVersion -replace '[^0-9.]', '')
                if ($b -lt $a) {
                    $warnings += ('工程要求 Fabric Loader >= ' + $projectFabricLoader + '，实例里是 ' + $info.loaderVersion + '；建议升级实例的 Fabric Loader。')
                }
            } catch { }
        }
    } elseif ($projectKind -eq 'forge') {
        $projectForge = Get-ModProjectForgeVersion $projectDir
        if ($projectForge -ne '' -and $info.forgeVersion -ne '') {
            $pmaj = 0
            $imaj = 0
            if ($projectForge -match '^(\d+)') { $pmaj = [int]$Matches[1] }
            if ($info.forgeVersion -match '^(\d+)') { $imaj = [int]$Matches[1] }
            if ($pmaj -gt 0 -and $imaj -gt 0 -and $imaj -lt $pmaj) {
                $warnings += ('工程按 Forge ' + $projectForge + ' 编译，实例里是 Forge ' + $info.forgeVersion + '；Forge 大版本偏低时模组可能加载失败，建议把实例 Forge 升到 ' + $pmaj + '.x。')
            }
        }
    } elseif ($projectKind -eq 'neoforge') {
        $projectNeo = Get-ModProjectNeoForgeVersion $projectDir
        if ($projectNeo -ne '' -and $info.neoforgeVersion -ne '') {
            try {
                $a = [version]($projectNeo -replace '[^0-9.]', '')
                $b = [version]($info.neoforgeVersion -replace '[^0-9.]', '')
                if ($b -lt $a) {
                    $warnings += ('工程要求 NeoForge >= ' + $projectNeo + '，实例里是 NeoForge ' + $info.neoforgeVersion + '；NeoForge 版本偏低时模组可能加载失败，建议把实例 NeoForge 升到 ' + $projectNeo + ' 或更高。')
                }
            } catch { }
        }
    }

    $modsDir = Join-Path $instancePath 'mods'
    Ensure-Directory $modsDir
    $dest = Join-Path $modsDir $chosen.Name
    $replaced = Test-Path -LiteralPath $dest
    [System.IO.File]::Copy($chosen.FullName, $dest, $true)

    # Fabric 模组如果依赖 Fabric API，实例里没有的话给个提醒。
    $needsApi = $false
    if ($projectKind -eq 'fabric') {
        try {
            $modJsonPath = Join-Path $projectDir 'src/main/resources/fabric.mod.json'
            if (Test-Path -LiteralPath $modJsonPath) {
                $modJsonText = [System.IO.File]::ReadAllText($modJsonPath, [System.Text.Encoding]::UTF8)
                if ($modJsonText -match '"fabric-api"') { $needsApi = $true }
            }
        } catch { }
    }
    if ($needsApi) {
        $hasApi = $false
        foreach ($f in @(Get-ChildItem -LiteralPath $modsDir -Filter '*.jar' -File -ErrorAction SilentlyContinue)) {
            if ($f.Name -match '(?i)fabric[-_ ]?api') { $hasApi = $true; break }
        }
        if (-not $hasApi) {
            $warnings += '实例的 mods 目录里没找到 Fabric API；这个模组依赖它，请先安装一个和游戏版本匹配的 Fabric API，否则进游戏会提示缺少依赖。'
        }
    }

    $kindName = 'Fabric'
    if ($projectKind -eq 'forge') { $kindName = 'Forge' }
    elseif ($projectKind -eq 'neoforge') { $kindName = 'NeoForge' }
    Write-Output ('已安装 ' + $kindName + ' 模组')
    Write-Output ''
    Write-Output ('jar：' + $chosen.FullName + '（' + (Format-ReadableSize $chosen.Length) + '）')
    Write-Output ('实例：' + $instancePath)
    if ($info.clientVersion -ne '') {
        $instLoaderName = $info.loader
        if ($instLoaderName -eq '') { $instLoaderName = 'unknown' }
        Write-Output ('实例版本：Minecraft ' + $info.clientVersion + ' / ' + $instLoaderName + ' ' + $info.loaderVersion)
    }
    Write-Output ('目标位置：' + $dest)
    if ($replaced) { Write-Output '（原来的同名 jar 已被覆盖）' }
    Write-Output ''
    Write-Output '重启游戏后生效；如果游戏已打开，记得先关掉再启动。'
    if ($warnings.Count -gt 0) {
        Write-Output ''
        Write-Output '提醒：'
        foreach ($w in $warnings) { Write-Output ('- ' + $w) }
    }
    try { Set-LastProject $projectDir } catch { }
    exit 0
} catch {
    Write-Output ('安装失败：' + $_.Exception.Message)
    exit 0
}
