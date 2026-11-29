# 构建并签名鸿蒙运行时探针 HAP。
#   pwsh -File build-probe.ps1 [-Version 0.1.0] [-BuildMode debug]
# 产物：out\BlockBoxProbe-<Version>.hap
param(
    [string]$Version = '0.1.0',
    [string]$BuildMode = 'debug',
    [string]$DevecoHome = 'D:\APP\DevEco Studio\DevEco Studio',
    [string]$RepoRoot = 'D:\BlockBox'
)

$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$sdk = Join-Path $DevecoHome 'sdk'
$hvigor = Join-Path $DevecoHome 'tools\hvigor\bin\hvigorw.bat'
$sign = Join-Path $RepoRoot '软件发布\packaging\sign_harmony.ps1'

foreach ($p in @($hvigor, $sign, (Join-Path $sdk 'default\sdk-pkg.json'))) {
    if (-not (Test-Path $p)) { Write-Host "[探针] 缺少: $p"; exit 1 }
}

$env:DEVECO_SDK_HOME = $sdk
$env:JAVA_HOME = Join-Path $DevecoHome 'jbr'
$env:PATH = "$(Join-Path $DevecoHome 'tools\node');$(Join-Path $DevecoHome 'jbr\bin');$(Join-Path $DevecoHome 'tools\ohpm\bin');$env:PATH"

Push-Location $here
try {
    Write-Host "  [探针] 1/4 ohpm install ..."
    & (Join-Path $DevecoHome 'tools\ohpm\bin\ohpm.bat') install --all | Out-Null

    Write-Host "  [探针] 2/4 放入运行时原生库（libglfw / libgl4es）..."
    $abiMap = @{ 'arm64-v8a' = 'arm64-v8a'; 'x86_64' = 'x86_64' }
    foreach ($abi in $abiMap.Keys) {
        $libDir = Join-Path $here "entry\libs\$abi"
        New-Item -ItemType Directory -Force -Path $libDir | Out-Null
        $glfwLib = Join-Path $here "..\glfw\out\$abi\libglfw.so"
        $gl4esLib = Join-Path $here "..\graphics\out\$abi\libgl4es.so"
        $mgLib = Join-Path $here "..\graphics\out\$abi\libmobileglues.so"
        if (Test-Path $glfwLib) { Copy-Item $glfwLib $libDir -Force } else { Write-Host "  [探针] 警告: 缺 $glfwLib（先跑 harmony/glfw/build-glfw-so.ps1）" }
        if (Test-Path $gl4esLib) { Copy-Item $gl4esLib $libDir -Force } else { Write-Host "  [探针] 警告: 缺 $gl4esLib（先跑 harmony/graphics/build-gl4es-ohos.ps1）" }
        if (Test-Path $mgLib) { Copy-Item $mgLib $libDir -Force } else { Write-Host "  [探针] 警告: 缺 $mgLib（先跑 harmony/graphics/build-mobileglues-ohos.ps1）" }
    }

    Write-Host "  [探针] 3/4 hvigor assembleHap ($BuildMode) ..."
    & $hvigor --mode module -p product=default -p buildMode=$BuildMode assembleHap --no-daemon
    if ($LASTEXITCODE -ne 0) { Write-Host '  [探针] hvigor 构建失败'; exit 1 }

    $unsigned = Join-Path $here "entry\build\default\outputs\default\entry-default-unsigned.hap"
    if (-not (Test-Path $unsigned)) { Write-Host "  [探针] 未找到未签名 HAP: $unsigned"; exit 1 }

    $outDir = Join-Path $here 'out'
    New-Item -ItemType Directory -Force -Path $outDir | Out-Null
    $signed = Join-Path $outDir "BlockBoxProbe-$Version.hap"

    Write-Host "  [探针] 4/4 签名 -> $signed"
    & $sign -HapPath $unsigned -OutHap $signed -Version $Version -BundleName 'com.blockbox.probe'
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path $signed)) { Write-Host '  [探针] 签名失败'; exit 1 }

    Write-Host "  [探针] 完成: $signed"
} finally {
    Pop-Location
}
