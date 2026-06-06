# Qt多线程TCP聊天系统 - 项目设计文档

## 1. 系统架构

```mermaid
flowchart TD
    subgraph Server["服务器端 (ChatServer)"]
        A[QTcpServer 监听] --> B{新连接到来}
        B --> C[ClientHandlerFactory 创建处理对象]
        C --> D[moveToThread 移至子线程]
        D --> E[ClientHandler 处理收发]
        E --> F[MessageBroadcaster 广播消息]
        F --> G[所有已连接客户端]
        H[ServerManager 单例] --> A
        H --> I[ClientRegistry 在线列表]
        I -->|QMutex 线程安全| J[增删查客户端]
    end

    subgraph Client["客户端 (ChatClient)"]
        K[连接界面] --> L[QTcpSocket 连接服务器]
        L --> M[发送消息]
        L --> N[接收广播消息]
        O[SettingsManager INI配置] --> K
        P[不规则窗体 FramelessWindow] --> K
    end

    Client -->|TCP 连接| Server
```

## 2. 设计模式应用

| 设计模式 | 应用位置 | 说明 |
|---------|---------|------|
| 单例模式 (Singleton) | `ServerManager` | 服务器实例全局唯一管理 |
| 观察者模式 (Observer) | `MessageBroadcaster` | 消息广播通知所有客户端 |
| 工厂模式 (Factory) | `ClientHandlerFactory` | 创建客户端处理线程对象 |

## 3. 模块划分

### 服务器端 (backend/)
- `ServerManager` - 单例，管理服务器生命周期
- `ChatServer` - QTcpServer 封装，监听端口
- `ClientHandler` - 单个客户端的消息收发处理（运行在子线程）
- `ClientHandlerFactory` - 工厂模式创建 ClientHandler
- `MessageBroadcaster` - 观察者模式，广播消息
- `ClientRegistry` - 线程安全的在线客户端列表

### 客户端 (frontend-user/)
- `ChatWindow` - 不规则主窗体
- `ConnectionManager` - 连接管理
- `SettingsManager` - INI 配置读写
- `SettingsDialog` - 设置界面

## 4. 通信协议

采用简单文本协议，消息格式：
```
TYPE|PAYLOAD
```

| 类型 | 格式 | 说明 |
|------|------|------|
| LOGIN | `LOGIN|username` | 客户端登录 |
| MSG | `MSG|username|content` | 聊天消息 |
| SYSTEM | `SYSTEM|content` | 系统通知 |
| USERLIST | `USERLIST|user1,user2,...` | 在线用户列表 |

## 5. UI/UX 规范

- 主色调: `#2B5CE6` (科技蓝)
- 辅助色: `#F0F4FF` (浅蓝背景)
- 成功色: `#52C41A`
- 警告色: `#FAAD14`
- 错误色: `#FF4D4F`
- 圆角: 8px / 12px
- 字体: Microsoft YaHei, 14px
- 卡片阴影: `0 2px 8px rgba(0,0,0,0.1)`
- 客户端采用不规则窗体（圆角 + 无边框 + 自定义标题栏）
