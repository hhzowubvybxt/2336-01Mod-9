#!/usr/bin/env bash
# ============================================================
# Qt 多线程 TCP 聊天系统 - 一键安装 Qt 依赖 (macOS / Linux)
#
# 用法:
#   chmod +x install-qt.sh
#   ./install-qt.sh                  # 安装依赖并编译
#   ./install-qt.sh --skip-build     # 仅安装依赖
#   ./install-qt.sh --install-dir ~/Qt  # 自定义安装目录
#   ./install-qt.sh --force          # 强制重新安装
#   ./install-qt.sh --use-brew       # macOS 上使用 Homebrew 安装
# ============================================================

set -euo pipefail

QT_VERSION="${QT_VERSION:-6.5.3}"
INSTALL_DIR="${INSTALL_DIR:-$HOME/Qt}"
SKIP_BUILD=false
FORCE=false
USE_BREW=false
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
CYAN='\033[0;36m'
NC='\033[0m'

header()  { echo -e "\n${CYAN}========================================${NC}"; echo -e "${CYAN}  $1${NC}"; echo -e "${CYAN}========================================${NC}"; }
step()    { echo -e "${GREEN}[*] $1${NC}"; }
warn()    { echo -e "${YELLOW}[!] $1${NC}"; }
err()     { echo -e "${RED}[X] $1${NC}"; }

# 解析参数
while [[ $# -gt 0 ]]; do
    case "$1" in
        --qt-version)  QT_VERSION="$2"; shift 2 ;;
        --install-dir) INSTALL_DIR="$2"; shift 2 ;;
        --skip-build)  SKIP_BUILD=true; shift ;;
        --force)       FORCE=true; shift ;;
        --use-brew)    USE_BREW=true; shift ;;
        -h|--help)
            echo "用法: $0 [选项]"
            echo "  --qt-version VER   Qt 版本 (默认: 6.5.3)"
            echo "  --install-dir DIR  安装目录 (默认: ~/Qt)"
            echo "  --skip-build       仅安装依赖，不编译项目"
            echo "  --force            强制重新安装"
            echo "  --use-brew         macOS 上使用 Homebrew 安装 Qt"
            echo "  -h, --help         显示帮助"
            exit 0
            ;;
        *) err "未知参数: $1"; exit 1 ;;
    esac
done

OS="$(uname -s)"
ARCH="$(uname -m)"

# ============================================================
# 检测平台
# ============================================================
header "检测系统环境"

case "$OS" in
    Darwin)
        PLATFORM="mac"
        step "系统: macOS $(sw_vers -productVersion 2>/dev/null || echo '未知版本')"
        step "架构: $ARCH"
        if [[ "$ARCH" == "arm64" ]]; then
            QT_ARCH="clang_64"
            step "Apple Silicon (arm64) - 使用 clang_64 架构"
        else
            QT_ARCH="clang_64"
            step "Intel (x86_64) - 使用 clang_64 架构"
        fi
        QMAKE_NAME="qmake"
        MAKE_CMD="make"
        NPROC="$(sysctl -n hw.ncpu)"
        ;;
    Linux)
        PLATFORM="linux"
        QT_ARCH="gcc_64"
        step "系统: Linux $(uname -r)"
        step "架构: $ARCH"
        QMAKE_NAME="qmake"
        MAKE_CMD="make"
        NPROC="$(nproc 2>/dev/null || echo 4)"
        ;;
    *)
        err "不支持的操作系统: $OS"
        err "Windows 用户请使用 install-qt.ps1"
        exit 1
        ;;
esac

QT_BIN_PATH="$INSTALL_DIR/$QT_VERSION/$QT_ARCH/bin"

# ============================================================
# macOS: Homebrew 安装方式
# ============================================================
if [[ "$USE_BREW" == true && "$OS" == "Darwin" ]]; then
    header "通过 Homebrew 安装 Qt"

    if ! command -v brew &>/dev/null; then
        err "Homebrew 未安装"
        step "安装 Homebrew: /bin/bash -c \"\$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)\""
        exit 1
    fi

    if brew list qt@6 &>/dev/null && [[ "$FORCE" != true ]]; then
        step "Qt 6 已通过 Homebrew 安装"
        QT_BIN_PATH="$(brew --prefix qt@6)/bin"
    else
        step "正在通过 Homebrew 安装 Qt 6..."
        brew install qt@6
        QT_BIN_PATH="$(brew --prefix qt@6)/bin"
        step "Qt 6 安装成功"
    fi

    # Xcode CLT
    header "检查编译工具"
    if ! xcode-select -p &>/dev/null; then
        step "正在安装 Xcode Command Line Tools..."
        xcode-select --install
        warn "请在弹出窗口中确认安装，完成后重新运行此脚本"
        exit 0
    fi
    step "Xcode Command Line Tools 已安装"

    header "验证安装"
    step "qmake: $("$QT_BIN_PATH/qmake" -version 2>&1 | tail -1)"
    step "clang: $(clang --version 2>&1 | head -1)"
    step "make: $(make --version 2>&1 | head -1)"

    if [[ "$SKIP_BUILD" != true ]]; then
        header "编译项目"

        step "编译服务器端 (backend)..."
        if [[ -f "$SCRIPT_DIR/backend/backend.pro" ]]; then
            cd "$SCRIPT_DIR/backend"
            "$QT_BIN_PATH/qmake" backend.pro && make -j"$NPROC"
            step "服务器端编译成功"
        else
            warn "未找到 backend/backend.pro"
        fi

        step "编译客户端 (frontend-user)..."
        if [[ -f "$SCRIPT_DIR/frontend-user/frontend-user.pro" ]]; then
            cd "$SCRIPT_DIR/frontend-user"
            "$QT_BIN_PATH/qmake" frontend-user.pro && make -j"$NPROC"
            step "客户端编译成功"
        else
            warn "未找到 frontend-user/frontend-user.pro"
        fi
    fi

    header "安装完成 (Homebrew)"
    echo ""
    echo "  Qt 路径: $QT_BIN_PATH"
    echo "  qmake:   $QT_BIN_PATH/qmake"
    echo ""
    exit 0
fi

# ============================================================
# Step 1: 检查/安装编译工具
# ============================================================
header "检查编译工具"

if [[ "$OS" == "Darwin" ]]; then
    if ! xcode-select -p &>/dev/null; then
        step "正在安装 Xcode Command Line Tools..."
        xcode-select --install
        warn "请在弹出窗口中确认安装，完成后重新运行此脚本"
        exit 0
    fi
    step "Xcode Command Line Tools 已安装"
    step "clang: $(clang --version 2>&1 | head -1)"

elif [[ "$OS" == "Linux" ]]; then
    MISSING_PKGS=()
    command -v gcc &>/dev/null   || MISSING_PKGS+=(gcc)
    command -v g++ &>/dev/null   || MISSING_PKGS+=(g++)
    command -v make &>/dev/null  || MISSING_PKGS+=(make)

    if [[ ${#MISSING_PKGS[@]} -gt 0 ]]; then
        step "正在安装编译工具: ${MISSING_PKGS[*]}"
        if command -v apt-get &>/dev/null; then
            sudo apt-get update && sudo apt-get install -y build-essential libgl1-mesa-dev
        elif command -v dnf &>/dev/null; then
            sudo dnf install -y gcc gcc-c++ make mesa-libGL-devel
        elif command -v pacman &>/dev/null; then
            sudo pacman -Sy --noconfirm base-devel mesa
        else
            err "无法自动安装编译工具，请手动安装: ${MISSING_PKGS[*]}"
            exit 1
        fi
    fi
    step "gcc: $(gcc --version 2>&1 | head -1)"
fi

step "make: $(make --version 2>&1 | head -1)"

# ============================================================
# Step 2: 检查 Python
# ============================================================
header "检查 Python 环境"

PYTHON=""
for cmd in python3 python; do
    if command -v "$cmd" &>/dev/null; then
        if "$cmd" --version 2>&1 | grep -q "Python 3\."; then
            PYTHON="$cmd"
            step "找到 Python: $("$cmd" --version 2>&1) (命令: $cmd)"
            break
        fi
    fi
done

if [[ -z "$PYTHON" ]]; then
    err "未找到 Python 3，请先安装 Python 3.8+"
    if [[ "$OS" == "Darwin" ]]; then
        echo "  brew install python3"
    else
        echo "  sudo apt-get install python3 python3-pip"
    fi
    exit 1
fi

# ============================================================
# Step 3: 安装 aqtinstall
# ============================================================
header "安装 aqtinstall (Qt 命令行安装工具)"

if "$PYTHON" -m aqt version &>/dev/null; then
    AQT_VER=$("$PYTHON" -m aqt version 2>&1 | grep -oP 'v[\d.]+' | head -1 || echo "已安装")
    step "aqtinstall 已安装: $AQT_VER"
else
    step "正在安装 aqtinstall..."
    "$PYTHON" -m pip install aqtinstall --quiet --break-system-packages 2>/dev/null \
        || "$PYTHON" -m pip install aqtinstall --quiet
    step "aqtinstall 安装成功"
fi

# ============================================================
# Step 4: 安装 Qt SDK
# ============================================================
header "安装 Qt $QT_VERSION ($QT_ARCH)"

QMAKE_PATH="$QT_BIN_PATH/$QMAKE_NAME"

if [[ -f "$QMAKE_PATH" && "$FORCE" != true ]]; then
    step "Qt $QT_VERSION 已安装在 $INSTALL_DIR/$QT_VERSION/$QT_ARCH"
    step "如需重新安装，请使用 --force 参数"
else
    step "正在下载并安装 Qt $QT_VERSION ..."
    step "安装目录: $INSTALL_DIR"
    mkdir -p "$INSTALL_DIR"

    "$PYTHON" -m aqt install-qt "$PLATFORM" desktop "$QT_VERSION" "$QT_ARCH" --outputdir "$INSTALL_DIR"
    step "Qt $QT_VERSION 安装成功"
fi

# ============================================================
# Step 5: 配置 PATH（当前会话）
# ============================================================
header "配置环境变量"

if [[ -d "$QT_BIN_PATH" ]]; then
    if [[ ":$PATH:" != *":$QT_BIN_PATH:"* ]]; then
        export PATH="$QT_BIN_PATH:$PATH"
        step "已添加到 PATH (当前会话): $QT_BIN_PATH"
    else
        step "PATH 中已存在: $QT_BIN_PATH"
    fi
else
    warn "路径不存在: $QT_BIN_PATH"
fi

# ============================================================
# Step 6: 验证安装
# ============================================================
header "验证安装"

if [[ -f "$QMAKE_PATH" ]]; then
    step "qmake: $("$QMAKE_PATH" -version 2>&1 | tail -1)"
else
    err "qmake 未找到: $QMAKE_PATH"
fi

if [[ "$OS" == "Darwin" ]]; then
    step "clang: $(clang --version 2>&1 | head -1)"
else
    step "gcc: $(gcc --version 2>&1 | head -1)"
fi

step "make: $(make --version 2>&1 | head -1)"

# ============================================================
# Step 7: 编译项目（可选）
# ============================================================
if [[ "$SKIP_BUILD" != true ]]; then
    header "编译项目"

    step "编译服务器端 (backend)..."
    if [[ -f "$SCRIPT_DIR/backend/backend.pro" ]]; then
        cd "$SCRIPT_DIR/backend"
        "$QMAKE_PATH" backend.pro
        "$MAKE_CMD" -j"$NPROC"
        step "服务器端编译成功"
    else
        warn "未找到 backend/backend.pro，跳过服务器端编译"
    fi

    step "编译客户端 (frontend-user)..."
    if [[ -f "$SCRIPT_DIR/frontend-user/frontend-user.pro" ]]; then
        cd "$SCRIPT_DIR/frontend-user"
        "$QMAKE_PATH" frontend-user.pro
        "$MAKE_CMD" -j"$NPROC"
        step "客户端编译成功"
    else
        warn "未找到 frontend-user/frontend-user.pro，跳过客户端编译"
    fi
fi

# ============================================================
# 完成
# ============================================================
header "安装完成"

echo ""
echo "  Qt 安装目录:  $INSTALL_DIR/$QT_VERSION/$QT_ARCH"
echo "  qmake 路径:   $QMAKE_PATH"
echo ""

if [[ "$SKIP_BUILD" == true ]]; then
    echo "  手动编译:"
    echo "    cd backend"
    echo "    $QMAKE_PATH backend.pro"
    echo "    make -j$NPROC"
    echo ""
    echo "    cd frontend-user"
    echo "    $QMAKE_PATH frontend-user.pro"
    echo "    make -j$NPROC"
fi

echo ""

# 检测 shell 配置文件
SHELL_RC=""
case "$(basename "$SHELL")" in
    zsh)  SHELL_RC="~/.zshrc" ;;
    bash) SHELL_RC="~/.bashrc" ;;
    *)    SHELL_RC="~/.profile" ;;
esac

echo -e "${YELLOW}  提示: 若要永久添加 Qt 到 PATH，请运行:${NC}"
echo "    echo 'export PATH=\"$QT_BIN_PATH:\$PATH\"' >> $SHELL_RC"
echo "    source $SHELL_RC"
echo ""
