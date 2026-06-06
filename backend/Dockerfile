# ============================================================
# ChatServer Dockerfile
# 基于 Qt 的多线程 TCP 聊天服务器
# 支持 GUI 模式和无头模式（Docker 中自动使用无头模式）
# ============================================================

FROM ubuntu:22.04 AS builder

# 避免交互式安装提示
ENV DEBIAN_FRONTEND=noninteractive

# 安装 Qt 开发依赖
RUN apt-get update && apt-get install -y \
    build-essential \
    qt6-base-dev \
    qt6-base-dev-tools \
    qmake6 \
    libgl1-mesa-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

# 复制源码
COPY . .

# 编译项目
RUN qmake6 backend.pro && make -j$(nproc)

# ============================================================
# 运行阶段 - 使用精简镜像
# ============================================================
FROM ubuntu:22.04

ENV DEBIAN_FRONTEND=noninteractive

# 安装运行时依赖
# 无头模式只需要 Qt Core 和 Network，但编译时链接了 Widgets/GUI，
# 所以运行时也需要这些 .so 文件存在（即使不会真正使用 GUI 功能）
RUN apt-get update && apt-get install -y --no-install-recommends \
    libqt6core6 \
    libqt6network6 \
    libqt6widgets6 \
    libqt6gui6 \
    libgl1 \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

# 从构建阶段复制编译产物
COPY --from=builder /app/ChatServer .

# 服务器监听端口
EXPOSE 8888

# 以无头模式启动（不需要 DISPLAY 环境变量）
CMD ["./ChatServer", "--headless", "--port", "8888"]
