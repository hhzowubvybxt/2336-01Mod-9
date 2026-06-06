# ============================================================
# ChatClient Dockerfile
# 基于 Qt 的 TCP 聊天客户端
# 支持 ARM64 和 AMD64 跨平台构建
#
# 注意：Qt GUI 应用通常在本地运行而非容器中，
# 此 Dockerfile 主要用于编译验证和 CI/CD 场景。
# ============================================================

FROM --platform=$BUILDPLATFORM ubuntu:22.04 AS builder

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
RUN qmake6 frontend-user.pro && make -j$(nproc)

# ============================================================
# 运行阶段
# ============================================================
FROM ubuntu:22.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y \
    libqt6core6 \
    libqt6network6 \
    libqt6widgets6 \
    libqt6gui6 \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY --from=builder /app/ChatClient .

CMD ["./ChatClient"]
