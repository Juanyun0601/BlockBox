# ============================================================================
#  AI 模组生成器 —— 模组构建（fabric_mod_build / forge_mod_build）
#  运行 gradlew build，返回编译结果、jar 与错误摘要；Fabric / Forge 工程自动识别
# ============================================================================

$ErrorActionPreference = 'Stop'

. (Join-Path $PSScriptRoot 'lib/bb.ps1')
. (Join-Path $PSScriptRoot 'lib/fabric.ps1')
. (Join-Path $PSScriptRoot 'lib/forge.ps1')
. (Join-Path $PSScriptRoot 'lib/neoforge.ps1')

function Read-LogFile([string]$path) {
    if (-not (Test-Path -LiteralPath $path)) { return '' }
    try {
        $text = [System.IO.File]::ReadAllText($path, [System.Text.Encoding]::UTF8)
        if ($text.IndexOf([char]0xFFFD) -ge 0) {
            $alt = [System.IO.File]::ReadAllText($path, [System.Text.Encoding]::Default)
            if ($alt.IndexOf([char]0xFFFD) -lt 0) { $text = $alt }
        }
        return ($text -replace "`r`n", "`n")
    } catch {
        return ''
    }
}

function Get-BuildOutputSummary([string]$text, [bool]$ok) {
    if ([string]::IsNullOrWhiteSpace($text)) { return '（没有输出）' }
    if ($text.Length -le 4500) { return $text }
    $lines = $text -split "`n"
    $important = @()
    foreach ($line in $lines) {
        if ($line -match '(?i)(error:|错误:|FAILURE|What went wrong|Caused by:|Could not resolve|Compilation failed|FAILED|Execution failed|OutOfMemoryError|Unsupported class file)') {
            $t = $line.Trim()
            if ($t -ne '' -and -not ($important -contains $t)) { $important += $t }
            if ($important.Count -ge 40) { break }
        }
    }
    $sb = New-Object System.Text.StringBuilder
    if ($important.Count -gt 0) {
        [void]$sb.AppendLine('关键错误行：')
        foreach ($line in $important) {
            if ($sb.Length -gt 3000) { break }
            [void]$sb.AppendLine('  ' + $line)
        }
    }
    $tail = $text.Substring([Math]::Max(0, $text.Length - 2200))
    [void]$sb.AppendLine('末尾输出：')
    [void]$sb.AppendLine($tail)
    return $sb.ToString()
}

try {
    $input = Get-BbArgs ''
    $dirArg = To-Str (Get-Prop $input 'dir' '')
    $projectDir = Resolve-ProjectDir $dirArg -Existing
    $projectLoader = Assert-ModProject $projectDir (Get-RequestedModLoader)

    if ($projectLoader -eq 'neoforge') {
        try { Initialize-NeoForgeNfrtCache } catch { }
    }

    $mc = Get-ModProjectMcVersion $projectDir
    if ($mc -eq '') { throw '读不出目标游戏版本：gradle.properties 里没有 minecraft_version。' }
    $facts = Get-McVersionFacts $mc
    $requiredJava = $facts.javaRelease

    $requiredJdk = 0
    if ($projectLoader -eq 'forge') {
        # ForgeGradle 的 MCP 阶段要求与目标 Java 一致的 JDK（1.20.1 要 17，1.21.1 要 21）。
        # ForgeGradle 7 自身还要求 JDK 25；启动器为受支持的 MC 版本选的 MDK 是 ForgeGradle 6。
        $forgeGradleMajor = Get-ForgeGradleMajor $projectDir
        if ($forgeGradleMajor -ge 7) {
            if ($requiredJava -lt 25) {
                throw ('这个 Forge 工程用 ForgeGradle 7 构建，需要 JDK 25；而目标 Java 是 ' + $requiredJava + '，工具链还需要 JDK ' + $requiredJava + '。请改用 ForgeGradle 6 的 MDK（forge_mod_init 会为受支持的 MC 版本自动选 6），或手动准备两个 JDK。')
            }
            $requiredJdk = 25
        } else {
            $requiredJdk = $requiredJava
        }
        $jvmMinimum = $requiredJdk
    } elseif ($projectLoader -eq 'neoforge') {
        # 项目 toolchain 与目标 Java 一致：1.20.4→17，1.20.5–1.21.x→21，26.x→25。
        # 但 NFRT/ModDevGradle 运行时至少需要 JDK 21；1.20.4 因此要同时有 JDK 17（工具链）和 JDK 21（运行）。
        $requiredJdk = $requiredJava
        $jvmMinimum = [Math]::Max(21, $requiredJdk)
    } else {
        # Loom 1.15.5 的 class 文件要求 JVM 21；Loom 1.19+ 要求 JVM 25。
        $loomVersion = Get-GradleProperty $projectDir 'loom_version'
        $jvmMinimum = 21
        if ($loomVersion -match '^(1\.(19|20)|[2-9]\.)') { $jvmMinimum = 25 }
    }
    $minJava = [Math]::Max($jvmMinimum, $requiredJava)

    $javaHomeParam = To-Str (Get-Prop $input 'java_home' '')
    $autoDownloadJdk = To-Bool (Get-Prop $input 'auto_download_jdk' $true) $true
    $clean = To-Bool (Get-Prop $input 'clean' $false) $false
    $defaultTimeout = 1200
    $maxTimeout = 1500
    if ($projectLoader -eq 'neoforge') {
        # NeoForge 第一次构建要拉取并反编译 Minecraft/NeoForge，可能很慢。
        $defaultTimeout = 1800
        $maxTimeout = 3600
    }
    $timeoutSec = To-Int (Get-Prop $input 'timeout_seconds' $defaultTimeout) $defaultTimeout
    if ($timeoutSec -lt 30) { $timeoutSec = 30 }
    if ($timeoutSec -gt $maxTimeout) { $timeoutSec = $maxTimeout }

    $jdk = $null
    $jdkNote = ''
    $extraGradleArgs = @()
    if ($projectLoader -eq 'forge' -or $projectLoader -eq 'neoforge') {
        $productLabel = 'Forge'
        if ($projectLoader -eq 'neoforge') { $productLabel = 'NeoForge' }

        # 先找项目工具链需要的 JDK（1.20.4 是 17，1.21.x 是 21，26.x 是 25）。
        try {
            $jdk = Find-UsableJdk -minimumMajor $requiredJdk -preferredHome $javaHomeParam
        } catch {
            throw $_.Exception.Message
        }
        if ($null -eq $jdk -or $jdk.major -ne $requiredJdk) {
            if ($javaHomeParam -ne '') {
                throw ('指定的 java_home 是 Java ' + $jdk.major + '，这个 ' + $productLabel + ' 工程需要 Java ' + $requiredJdk + '（项目工具链要求与目标版本一致的 JDK）。')
            }
            if (-not $autoDownloadJdk) {
                throw ('这个 ' + $productLabel + ' 工程需要 JDK ' + $requiredJdk + '，本机没找到；请安装 JDK ' + $requiredJdk + '，或把 auto_download_jdk 设为 true 让启动器下载。')
            }
            $jdk = Install-ForgeJdk -major $requiredJdk -dataRoot (Get-BbDataDir)
            if ($null -eq $jdk -or $jdk.major -ne $requiredJdk) {
                throw ('没能准备好 JDK ' + $requiredJdk + '。请手动安装后重试。')
            }
        }

        # NeoForge 1.20.4 还需要一个 JDK 21 来运行 NFRT/ModDevGradle；
        # 运行时用 JDK 21，项目工具链仍然用 JDK 17，并把 JDK 17 的路径交给 Gradle。
        if ($projectLoader -eq 'neoforge' -and $jvmMinimum -ne $requiredJdk) {
            $targetJdk = $jdk
            $runtimeJdk = $null
            try {
                $runtimeJdk = Find-UsableJdk -minimumMajor $jvmMinimum
            } catch { }
            if ($null -eq $runtimeJdk -or $runtimeJdk.major -ne $jvmMinimum) {
                if (-not $autoDownloadJdk) {
                    throw ('这个 NeoForge 工程还需要 JDK ' + $jvmMinimum + ' 来运行构建工具；请安装 JDK ' + $jvmMinimum + '，或把 auto_download_jdk 设为 true。')
                }
                $runtimeJdk = Install-ForgeJdk -major $jvmMinimum -dataRoot (Get-BbDataDir)
                if ($null -eq $runtimeJdk -or $runtimeJdk.major -ne $jvmMinimum) {
                    throw ('没能准备好构建运行用的 JDK ' + $jvmMinimum + '。请手动安装后重试。')
                }
            }
            $extraGradleArgs += ('-Porg.gradle.java.installations.paths="' + $targetJdk.home + '"')
            $jdk = $runtimeJdk
        }
    } else {
        try {
            $jdk = Find-UsableJdk -minimumMajor $minJava -preferredHome $javaHomeParam
        } catch {
            throw $_.Exception.Message
        }
        if ($null -eq $jdk) {
            $jdkNote = '没有找到 Java ' + $minJava + ' 或更高的 JDK，将使用当前 JAVA_HOME / PATH 里的 Java；如果版本不够，构建会报错。'
        }
    }

    $isWindows = ([System.Environment]::OSVersion.Platform -eq [System.PlatformID]::Win32NT)
    $gradlewBat = Join-Path $projectDir 'gradlew.bat'
    $gradlewSh = Join-Path $projectDir 'gradlew'
    $useBat = (Test-Path -LiteralPath $gradlewBat)
    if (-not $useBat -and -not (Test-Path -LiteralPath $gradlewSh)) {
        throw '工程里没有 gradlew(.bat)；Gradle Wrapper 不完整，需要重新 init 或补回 gradle/wrapper。'
    }

    $tasks = @('build')
    if ($clean) { $tasks = @('clean', 'build') }
    # --no-daemon：构建结束后不留后台 Gradle 进程；超时也能把整棵构建进程树收干净。
    $taskArgs = ($tasks -join ' ') + ' --console=plain --no-daemon'
    if ($extraGradleArgs.Count -gt 0) {
        $taskArgs += ' ' + ($extraGradleArgs -join ' ')
    }

    # 日志放在工程根目录下的 build-logs：Gradle 的 clean 会删掉 build/，
    # 日志放在 build/ 里会在构建时被占用或被清理。
    $logDir = Join-Path $projectDir 'build-logs'
    Ensure-Directory $logDir
    $outLog = Join-Path $logDir 'ai-build.out.log'
    $errLog = Join-Path $logDir 'ai-build.err.log'
    $consoleLog = Join-Path $logDir 'ai-build.log'

    $oldJavaHome = $env:JAVA_HOME
    $oldPath = $env:PATH
    if ($null -ne $jdk) {
        $env:JAVA_HOME = $jdk.home
        $env:PATH = (Join-Path $jdk.home 'bin') + [System.IO.Path]::PathSeparator + $env:PATH
    }

    $sw = [System.Diagnostics.Stopwatch]::StartNew()
    $timedOut = $false
    $proc = $null
    try {
        if ($useBat) {
            $inner = '"' + $gradlewBat + '" ' + $taskArgs
            $argLine = '/d /c "' + $inner + '"'
            $proc = Start-Process -FilePath $env:ComSpec -ArgumentList $argLine -WorkingDirectory $projectDir `
                -PassThru -WindowStyle Hidden -RedirectStandardOutput $outLog -RedirectStandardError $errLog
        } else {
            $argLine = '"' + $gradlewSh + '" ' + $taskArgs
            $proc = Start-Process -FilePath '/bin/sh' -ArgumentList ('-c ' + $argLine) -WorkingDirectory $projectDir `
                -PassThru -RedirectStandardOutput $outLog -RedirectStandardError $errLog
        }

        $finished = $proc.WaitForExit($timeoutSec * 1000)
        if (-not $finished) {
            $timedOut = $true
            try {
                if ($isWindows) {
                    Stop-BbProcessTree ([int]$proc.Id)
                } else {
                    try { $proc.Kill() } catch { }
                }
            } catch { }
            try { [void]$proc.WaitForExit(10000) } catch { }
        } else {
            try { [void]$proc.WaitForExit() } catch { }
        }
    } finally {
        $sw.Stop()
        $env:JAVA_HOME = $oldJavaHome
        $env:PATH = $oldPath
    }

    $outText = Read-LogFile $outLog
    $errText = Read-LogFile $errLog
    $combined = $outText
    if ($errText.Trim() -ne '') {
        $combined = $combined + "`n--- stderr ---`n" + $errText
    }
    try { Write-TextFileUtf8 $consoleLog $combined } catch { }

    # Start-Process 的 Process.ExitCode 在 Windows PowerShell 5.1 里读不到（返回空），
    # 所以按 Gradle 自己的结果行判断成功与否：成功一定打印 BUILD SUCCESSFUL。
    $gradleSuccess = ($combined -match '(?m)^BUILD SUCCESSFUL')
    $gradleFailed = ($combined -match '(?m)^BUILD FAILED')
    $ok = (-not $timedOut -and $gradleSuccess)
    $jars = @(Get-BuiltJars $projectDir)

    if ($ok) { Write-Output '构建成功' } else { Write-Output '构建失败' }
    Write-Output ''
    Write-Output ('工程目录：' + $projectDir)
    $loaderName = 'Fabric'
    if ($projectLoader -eq 'forge') { $loaderName = 'Forge' }
    elseif ($projectLoader -eq 'neoforge') { $loaderName = 'NeoForge' }
    Write-Output ('工程类型：' + $loaderName)
    Write-Output ('Minecraft：' + $mc + '（编译需要 Java ' + $requiredJava + '，Gradle 运行时至少 Java ' + $jvmMinimum + '）')
    if ($null -ne $jdk) { Write-Output ('使用 JDK：' + $jdk.home + '（Java ' + $jdk.major + '）') }
    else { Write-Output ('使用 JDK：未自动找到；' + $jdkNote) }
    Write-Output ('命令：gradlew.bat ' + $taskArgs)
    if ($timedOut) {
        Write-Output ('结果：超过 ' + $timeoutSec + ' 秒还没构建完，已经结束这次构建。')
    } else {
        Write-Output ('用时：' + [math]::Round($sw.Elapsed.TotalSeconds, 1) + ' 秒')
        if ($gradleSuccess) { Write-Output 'Gradle 结果：BUILD SUCCESSFUL' }
        elseif ($gradleFailed) { Write-Output 'Gradle 结果：BUILD FAILED' }
        else { Write-Output 'Gradle 结果：没有看到 BUILD SUCCESSFUL，按失败处理。' }
    }
    Write-Output ''
    if ($ok) {
        if ($jars.Count -gt 0) {
            Write-Output '生成的模组 jar：'
            foreach ($j in $jars) { Write-Output ('  ' + (Join-Path 'build/libs' $j.Name) + ' | ' + (Format-ReadableSize $j.Length)) }
            Write-Output ('下一步：用 ' + (Get-ModToolName 'install') + ' 把这个 jar 装进实例。')
        } else {
            Write-Output '构建命令成功了，但 build/libs 里没找到可安装的 jar。'
            Write-Output '可以检查 build.gradle 的 jar 配置，或者把完整日志发给 AI 看看。'
        }
    } else {
        Write-Output '下一步：读上面的错误，修好源码或 build.gradle 再构建。'
        if ($jdkNote -ne '') { Write-Output ('JDK 提醒：' + $jdkNote) }
    }
    Write-Output ('完整日志：' + $consoleLog)
    Write-Output ''
    Write-Output '构建输出摘要：'
    Write-Output (Get-BuildOutputSummary $combined $ok)
    try { Set-LastProject $projectDir } catch { }
    exit 0
} catch {
    Write-Output ('构建失败：' + $_.Exception.Message)
    exit 0
}
