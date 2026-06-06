<#
.SYNOPSIS
    Qt 多线程 TCP 聊天系统 - 一键安装 Qt 依赖 (Windows)
.DESCRIPTION
    自动安装 Qt 6.5.3 (MinGW) 及编译工具链，并配置环境变量。
    支持检测已有安装，避免重复下载。
.EXAMPLE
    .\install-qt.ps1
    .\install-qt.ps1 -QtVersion 6.5.3 -InstallDir C:\Qt
    .\install-qt.ps1 -SkipBuild
#>

param(
    [string]$QtVersion = "6.5.3",
    [string]$InstallDir = "C:\Qt",
    [switch]$SkipBuild,
    [switch]$Force
)

[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
[Console]::InputEncoding = [System.Text.Encoding]::UTF8
$OutputEncoding = [System.Text.Encoding]::UTF8
$ErrorActionPreference = "Continue"

$QtMajorMinor = ($QtVersion -split '\.')[0..1] -join '.'
$QtCompact = $QtVersion -replace '\.', ''
$MingwArch = "win64_mingw"
$MingwDir = "mingw_64"
$ToolsMingw = "tools_mingw90"
$MingwToolName = "win64_mingw900"

$QtBinPath = "$InstallDir\$QtVersion\$MingwDir\bin"
$MingwBinPath = "$InstallDir\Tools\mingw1120_64\bin"

function Write-Header {
    param([string]$Text)
    Write-Host ""
    Write-Host "========================================" -ForegroundColor Cyan
    Write-Host "  $Text" -ForegroundColor Cyan
    Write-Host "========================================" -ForegroundColor Cyan
}

function Write-Step {
    param([string]$Text)
    Write-Host "[*] $Text" -ForegroundColor Green
}

function Write-Warn {
    param([string]$Text)
    Write-Host "[!] $Text" -ForegroundColor Yellow
}

function Write-Err {
    param([string]$Text)
    Write-Host "[X] $Text" -ForegroundColor Red
}

# ============================================================
# Step 1: 检查 Python
# ============================================================
Write-Header "检查 Python 环境"

$python = $null
foreach ($cmd in @("python", "python3", "py")) {
    try {
        $ver = & $cmd --version 2>&1
        if ($ver -match "Python\s+3\.") {
            $python = $cmd
            Write-Step "找到 Python: $ver (命令: $cmd)"
            break
        }
    } catch {}
}

if (-not $python) {
    Write-Err "未找到 Python 3，请先安装 Python 3.8+。"
    Write-Host "  下载地址: https://www.python.org/downloads/" -ForegroundColor Gray
    Write-Host "  或使用: winget install Python.Python.3.11" -ForegroundColor Gray
    exit 1
}

# ============================================================
# Step 2: 安装 aqtinstall
# ============================================================
Write-Header "安装 aqtinstall (Qt 命令行安装工具)"

$aqtVer = $null
try {
    $aqtVer = (& $python -m aqt version 2>&1) -join " " -replace '.*aqtinstall\(aqt\)\s*', 'aqt '
} catch {}

if (-not $aqtVer -or $LASTEXITCODE -ne 0) {
    Write-Step "正在安装 aqtinstall..."
    & $python -m pip install aqtinstall --quiet 2>&1 | Out-Null
    if ($LASTEXITCODE -ne 0) {
        Write-Err "aqtinstall 安装失败"
        exit 1
    }
    try { $aqtVer = (& $python -m aqt version 2>&1) -join " " -replace '.*aqtinstall\(aqt\)\s*', 'aqt ' } catch {}
    Write-Step "aqtinstall 安装成功: $aqtVer"
} else {
    Write-Step "aqtinstall 已安装: $aqtVer"
}

# ============================================================
# Step 3: 安装 Qt SDK
# ============================================================
Write-Header "安装 Qt $QtVersion (MinGW x64)"

$qmakePath = "$QtBinPath\qmake.exe"

if ((Test-Path $qmakePath) -and -not $Force) {
    Write-Step "Qt $QtVersion 已安装在 $InstallDir\$QtVersion\$MingwDir"
    Write-Step "如需重新安装，请使用 -Force 参数"
} else {
    Write-Step "正在下载并安装 Qt $QtVersion ..."
    Write-Step "安装目录: $InstallDir"

    & $python -m aqt install-qt windows desktop $QtVersion $MingwArch --outputdir $InstallDir 2>&1 | ForEach-Object { Write-Host $_ }
    if ($LASTEXITCODE -ne 0) {
        Write-Err "Qt SDK 安装失败"
        exit 1
    }
    Write-Step "Qt $QtVersion 安装成功"
}

# ============================================================
# Step 4: 安装 MinGW 编译器
# ============================================================
Write-Header "安装 MinGW 编译器工具链"

$mingwGccPath = "$MingwBinPath\gcc.exe"
$mingwMakePath = "$MingwBinPath\mingw32-make.exe"

if ((Test-Path $mingwGccPath) -and -not $Force) {
    Write-Step "MinGW 编译器已安装在 $MingwBinPath"
} else {
    Write-Step "正在下载并安装 MinGW..."
    & $python -m aqt install-tool windows desktop $ToolsMingw $MingwToolName --outputdir $InstallDir 2>&1 | ForEach-Object { Write-Host $_ }
    if ($LASTEXITCODE -ne 0) {
        Write-Warn "MinGW 900 安装失败，尝试安装 MinGW 1310..."
        & $python -m aqt install-tool windows desktop tools_mingw1310 win64_mingw1310 --outputdir $InstallDir 2>&1 | ForEach-Object { Write-Host $_ }
        if ($LASTEXITCODE -ne 0) {
            Write-Err "MinGW 编译器安装失败"
            exit 1
        }
        $MingwBinPath = (Get-ChildItem "$InstallDir\Tools" -Directory -Filter "mingw*_64" |
            Sort-Object Name -Descending | Select-Object -First 1).FullName + "\bin"
    }
    Write-Step "MinGW 安装成功"
}

# 自动检测实际的 MinGW 路径
if (-not (Test-Path $mingwGccPath)) {
    $mingwDirs = Get-ChildItem "$InstallDir\Tools" -Directory -Filter "mingw*_64" -ErrorAction SilentlyContinue
    if ($mingwDirs) {
        $MingwBinPath = ($mingwDirs | Sort-Object Name -Descending | Select-Object -First 1).FullName + "\bin"
        Write-Step "检测到 MinGW 路径: $MingwBinPath"
    }
}

# ============================================================
# Step 5: 配置 PATH 环境变量（当前会话）
# ============================================================
Write-Header "配置环境变量"

$pathsToAdd = @($QtBinPath, $MingwBinPath)
$currentPath = $env:PATH

foreach ($p in $pathsToAdd) {
    if (Test-Path $p) {
        if ($currentPath -notlike "*$p*") {
            $env:PATH = "$p;$env:PATH"
            Write-Step "已添加到 PATH (当前会话): $p"
        } else {
            Write-Step "PATH 中已存在: $p"
        }
    } else {
        Write-Warn "路径不存在，跳过: $p"
    }
}

# ============================================================
# Step 6: 验证安装
# ============================================================
Write-Header "验证安装"

$allOk = $true

# 验证 qmake
try {
    $qmakeVer = & "$QtBinPath\qmake.exe" -version 2>&1
    Write-Step "qmake: $($qmakeVer[-1])"
} catch {
    Write-Err "qmake 验证失败"
    $allOk = $false
}

# 验证 gcc
try {
    $gccVer = & gcc --version 2>&1 | Select-Object -First 1
    Write-Step "gcc: $gccVer"
} catch {
    Write-Warn "gcc 未在 PATH 中找到（可能需要重新打开终端）"
}

# 验证 mingw32-make
try {
    $makeVer = & mingw32-make --version 2>&1 | Select-Object -First 1
    Write-Step "mingw32-make: $makeVer"
} catch {
    Write-Warn "mingw32-make 未在 PATH 中找到（可能需要重新打开终端）"
}

# ============================================================
# Step 7: 编译项目（可选）
# ============================================================
if (-not $SkipBuild) {
    Write-Header "编译项目"

    $projectRoot = $PSScriptRoot
    $qmakeExe = "$QtBinPath\qmake.exe"

    # 编译服务器端
    Write-Step "编译服务器端 (backend)..."
    $backendDir = Join-Path $projectRoot "backend"
    if (Test-Path "$backendDir\backend.pro") {
        Push-Location $backendDir
        try {
            & $qmakeExe backend.pro
            if ($LASTEXITCODE -eq 0) {
                & mingw32-make -j4
                if ($LASTEXITCODE -eq 0) {
                    Write-Step "服务器端编译成功"
                } else {
                    Write-Err "服务器端 make 失败"
                }
            } else {
                Write-Err "服务器端 qmake 失败"
            }
        } finally {
            Pop-Location
        }
    } else {
        Write-Warn "未找到 backend/backend.pro，跳过服务器端编译"
    }

    # 编译客户端
    Write-Step "编译客户端 (frontend-user)..."
    $frontendDir = Join-Path $projectRoot "frontend-user"
    if (Test-Path "$frontendDir\frontend-user.pro") {
        Push-Location $frontendDir
        try {
            & $qmakeExe frontend-user.pro
            if ($LASTEXITCODE -eq 0) {
                & mingw32-make -j4
                if ($LASTEXITCODE -eq 0) {
                    Write-Step "客户端编译成功"
                } else {
                    Write-Err "客户端 make 失败"
                }
            } else {
                Write-Err "客户端 qmake 失败"
            }
        } finally {
            Pop-Location
        }
    } else {
        Write-Warn "未找到 frontend-user/frontend-user.pro，跳过客户端编译"
    }
}

# ============================================================
# 完成
# ============================================================
Write-Header "安装完成"

Write-Host ""
Write-Host "  Qt 安装目录:    $InstallDir\$QtVersion\$MingwDir" -ForegroundColor White
Write-Host "  MinGW 目录:     $MingwBinPath" -ForegroundColor White
Write-Host "  qmake 路径:     $QtBinPath\qmake.exe" -ForegroundColor White
Write-Host ""

if ($SkipBuild) {
    Write-Host "  手动编译:" -ForegroundColor White
    Write-Host "    cd backend"  -ForegroundColor Gray
    Write-Host "    qmake backend.pro" -ForegroundColor Gray
    Write-Host "    mingw32-make -j4" -ForegroundColor Gray
    Write-Host ""
    Write-Host "    cd frontend-user"  -ForegroundColor Gray
    Write-Host "    qmake frontend-user.pro" -ForegroundColor Gray
    Write-Host "    mingw32-make -j4" -ForegroundColor Gray
}

Write-Host ""
Write-Host "  提示: 若要将 Qt 和 MinGW 永久加入系统 PATH，请运行:" -ForegroundColor Yellow
Write-Host "    [Environment]::SetEnvironmentVariable('PATH', `"$QtBinPath;$MingwBinPath;`" + [Environment]::GetEnvironmentVariable('PATH', 'User'), 'User')" -ForegroundColor Gray
Write-Host ""
