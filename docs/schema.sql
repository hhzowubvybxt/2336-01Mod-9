-- ============================================================
-- Qt TCP 聊天系统 - 数据库 Schema（可选扩展）
--
-- 本系统为纯 TCP Socket 通信，核心功能不依赖数据库。
-- 此 Schema 为可选扩展，用于持久化聊天记录和用户信息。
-- 如需启用，可在服务器端集成 SQLite (QSqlDatabase)。
-- ============================================================

-- 用户表
CREATE TABLE IF NOT EXISTS `t_user` (
    `id`            INTEGER PRIMARY KEY AUTOINCREMENT,
    `username`      VARCHAR(64)  NOT NULL UNIQUE COMMENT '用户名',
    `last_login`    DATETIME     DEFAULT NULL COMMENT '最后登录时间',
    `login_count`   INT          DEFAULT 0 COMMENT '登录次数',
    `created_at`    DATETIME     DEFAULT CURRENT_TIMESTAMP COMMENT '创建时间'
);

-- 聊天记录表
CREATE TABLE IF NOT EXISTS `t_chat_message` (
    `id`            INTEGER PRIMARY KEY AUTOINCREMENT,
    `sender`        VARCHAR(64)  NOT NULL COMMENT '发送者用户名',
    `content`       TEXT         NOT NULL COMMENT '消息内容',
    `msg_type`      VARCHAR(16)  DEFAULT 'MSG' COMMENT '消息类型: MSG/SYSTEM',
    `created_at`    DATETIME     DEFAULT CURRENT_TIMESTAMP COMMENT '发送时间'
);

-- 连接日志表
CREATE TABLE IF NOT EXISTS `t_connection_log` (
    `id`            INTEGER PRIMARY KEY AUTOINCREMENT,
    `client_ip`     VARCHAR(64)  NOT NULL COMMENT '客户端IP',
    `client_port`   INT          NOT NULL COMMENT '客户端端口',
    `username`      VARCHAR(64)  DEFAULT NULL COMMENT '用户名',
    `action`        VARCHAR(16)  NOT NULL COMMENT '操作: CONNECT/DISCONNECT',
    `created_at`    DATETIME     DEFAULT CURRENT_TIMESTAMP COMMENT '操作时间'
);
