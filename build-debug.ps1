<#
.SYNOPSIS
  LabelDriver 5.0 一键构建 Debug 版本。
.DESCRIPTION
  自动把 LD_PUBLISH 指向仓库内置的 publish/ 目录，校验 QT_PATH，
  用 CMake + Visual Studio 2022 (x64) 配置并构建 Debug，
  并对 Qt 宿主 labelDeviceView 执行 windeployqt 部署运行库。
  不修改任何 CMake 工程文件，仅通过环境变量驱动原有构建。
#>
$ErrorActionPreference = 'Stop'

# 仓库根 = 本脚本所在目录
$RepoRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$SrcDir   = Join-Path $RepoRoot 'labelDriver5.0\labelDriver'
$BuildDir = Join-Path $RepoRoot 'build'
$BinDir   = Join-Path $SrcDir 'bin\windows\x64\debug'

function Stop-WithMessage($msg) {
    Write-Host ""
    Write-Host "[错误] $msg" -ForegroundColor Red
    exit 1
}

Write-Host "============================================================" -ForegroundColor Cyan
Write-Host " LabelDriver 5.0 - Debug 一键构建" -ForegroundColor Cyan
Write-Host "============================================================" -ForegroundColor Cyan
Write-Host "仓库根: $RepoRoot"

# ---------- 1) LD_PUBLISH -> 内置 publish/ ----------
$env:LD_PUBLISH = (Join-Path $RepoRoot 'publish')
if (-not (Test-Path (Join-Path $env:LD_PUBLISH 'ossLib\cmake\env.cmake'))) {
    Stop-WithMessage "内置 publish 目录不完整: $env:LD_PUBLISH"
}
Write-Host ("LD_PUBLISH = " + $env:LD_PUBLISH)

# ---------- 2) QT_PATH ----------
if (-not $env:QT_PATH) {
    $cands = @()
    if (Test-Path 'C:\Qt') {
        Get-ChildItem 'C:\Qt' -Directory -ErrorAction SilentlyContinue | ForEach-Object {
            Get-ChildItem $_.FullName -Directory -ErrorAction SilentlyContinue |
                Where-Object { $_.Name -like 'msvc*_64' } | ForEach-Object { $cands += $_.FullName }
        }
    }
    if ($cands.Count -gt 0) { $env:QT_PATH = $cands[0] }
}
$qtOk = $false
if ($env:QT_PATH -and (Test-Path (Join-Path $env:QT_PATH 'lib\cmake\Qt6'))) { $qtOk = $true }
if (-not $qtOk) {
    Write-Host ""
    Write-Host "[警告] 未检测到 Qt6 (QT_PATH)，界面类示例将无法构建。" -ForegroundColor Yellow
    Write-Host "       请安装 Qt 6.x (msvc2022_64) 并设置环境变量 QT_PATH，例如:"
    Write-Host "       C:\Qt\6.9.3\msvc2022_64"
    Stop-WithMessage "QT_PATH 未设置或无效。按当前配置要求构建全部示例，需先安装 Qt6 并设置 QT_PATH。"
}
Write-Host ("QT_PATH    = " + $env:QT_PATH)

# ---------- 3) cmake ----------
$cmake = Get-Command cmake -ErrorAction SilentlyContinue
if (-not $cmake) {
    Stop-WithMessage "未找到 cmake。请安装 Visual Studio 2022（勾选“使用 C++ 的桌面开发”及 CMake 工具），或单独安装 CMake 并加入 PATH。"
}
Write-Host ("cmake      = " + $cmake.Source)

# ---------- 4) CMake 配置 ----------
Write-Host ""
Write-Host "==> CMake 配置 (Visual Studio 17 2022, x64)..." -ForegroundColor Cyan
& cmake -S $SrcDir -B $BuildDir -G "Visual Studio 17 2022" -A x64
if ($LASTEXITCODE -ne 0) { Stop-WithMessage "CMake 配置失败，请检查上方日志。" }

# ---------- 5) 构建 Debug ----------
Write-Host ""
Write-Host "==> 构建 Debug (全部目标)..." -ForegroundColor Cyan
& cmake --build $BuildDir --config Debug
if ($LASTEXITCODE -ne 0) { Stop-WithMessage "构建失败，请检查上方日志。" }

# ---------- 6) windeployqt 部署 Qt 运行库 ----------
$windeploy = Join-Path $env:QT_PATH 'bin\windeployqt.exe'
$hostExe   = Join-Path $BinDir 'labelDeviceView.exe'
if ((Test-Path $windeploy) -and (Test-Path $hostExe)) {
    Write-Host ""
    Write-Host "==> 部署 Qt 运行库到 labelDeviceView 目录..." -ForegroundColor Cyan
    # windeployqt 会把“缺 dxcompiler.dll/dxil.dll”等非致命情况输出到 stderr，
    # 在 $ErrorActionPreference='Stop' 下会被误判为终止错误导致脚本退出 1；
    # 此处临时放宽并合并输出，按 windeployqt 的真实退出码判断是否成功。
    $prevEAP = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    try {
        & $windeploy $hostExe 2>&1 | ForEach-Object { Write-Host $_ }
    } finally {
        $ErrorActionPreference = $prevEAP
    }
    if ($LASTEXITCODE -ne 0) {
        Write-Host ("[警告] windeployqt 退出码 {0}，Qt 运行库部署可能不完整（不影响已编译产物）。" -f $LASTEXITCODE) -ForegroundColor Yellow
    }
}

# ---------- 完成 ----------
Write-Host ""
Write-Host "============================================================" -ForegroundColor Green
Write-Host " 构建成功！" -ForegroundColor Green
Write-Host "============================================================" -ForegroundColor Green
Write-Host "产物目录: $BinDir"
Write-Host "  控制台示例: $BinDir\consoleTest.exe"
Write-Host "  界面示例  : $BinDir\labelDeviceView.exe"
Write-Host "  驱动目录  : $BinDir\drvs\  与  $BinDir\uis\"
Write-Host ""
Write-Host "运行示例（工作目录需在 exe 所在目录，驱动位于 drvs/ 与 uis/）:"
Write-Host "  cd `"$BinDir`""
Write-Host "  .\consoleTest.exe ..\..\..\..\examples\testMain\consoleTest\config\labelDriver.cfg"
