# Qt 多线程 TCP 聊天系统

基于 Qt 6 的多线程 TCP 聊天系统，包含服务器端和客户端两个程序。服务器支持多客户端并发连接，每个客户端由独立线程处理；客户端采用不规则窗体设计，支持实时聊天和在线用户列表。

## How to Run

### 环境要求
- Qt 6.x（推荐 Qt 6.5+）
- C++17 编译器（GCC 9+ / MSVC 2019+ / Clang 10+）
- qmake 或 CMake

### 一键安装 Qt 依赖

项目提供一键安装脚本，自动完成 Qt 6.5.3 SDK、编译器的下载安装和环境配置。

**Windows (PowerShell):**
```powershell
.\install-qt.ps1                    # 安装依赖并自动编译
.\install-qt.ps1 -SkipBuild         # 仅安装依赖
.\install-qt.ps1 -InstallDir D:\Qt  # 自定义安装目录
.\install-qt.ps1 -Force             # 强制重新安装
```

**macOS / Linux (Bash):**
```bash
chmod +x install-qt.sh
./install-qt.sh                     # 安装依赖并自动编译
./install-qt.sh --skip-build        # 仅安装依赖
./install-qt.sh --use-brew          # macOS 使用 Homebrew 安装
./install-qt.sh --install-dir ~/Qt  # 自定义安装目录
./install-qt.sh --force             # 强制重新安装
```

> 前置条件：需要已安装 Python 3.8+（脚本通过 `aqtinstall` 工具自动下载 Qt）。macOS 用户也可使用 `--use-brew` 通过 Homebrew 安装。

### 编译与启动

**1. 编译服务器端**

Linux/macOS:
```bash
cd backend
qmake6 backend.pro
make -j$(nproc)
```

Windows（MinGW）:
```powershell
cd backend
qmake backend.pro
mingw32-make -j4
```

**2. 编译客户端**

Linux/macOS:
```bash
cd frontend-user
qmake6 frontend-user.pro
make -j$(nproc)
```

Windows（MinGW）:
```powershell
cd frontend-user
qmake frontend-user.pro
mingw32-make -j4
```

**3. 启动服务器**

```bash
# Linux/macOS
cd backend && ./ChatServer

# Windows
cd backend\release
ChatServer.exe
```
- 默认监听端口 8888，可在界面中修改
- 点击"启动服务器"按钮开始监听

**4. 启动客户端**

```bash
# Linux/macOS
cd frontend-user && ./ChatClient

# Windows
cd frontend-user\release
ChatClient.exe
```
- 首次使用请点击"设置"配置服务器 IP、端口和用户名
- 配置保存在 `config.ini` 文件中
- 点击"连接"按钮连接到服务器

**5. Docker 方式（服务器端）**
```bash
docker-compose up --build -d
```

## Services

| 服务 | 端口 | 说明 |
|------|------|------|
| ChatServer (TCP) | 8888 | TCP 聊天服务器，处理客户端连接和消息广播 |
| ChatClient (GUI) | - | 桌面 GUI 客户端，本地运行 |

## 测试账号

本系统无需注册，客户端连接时自行设置用户名即可。建议测试用户名：

| 用户名 | 说明 |
|--------|------|
| Alice | 测试用户 1 |
| Bob | 测试用户 2 |
| Charlie | 测试用户 3 |

## 代码行统计

项目提供代码行统计脚本，生成 SourceCounter 格式报告，包含代码行数、注释行数、空行数和注释率统计。

**Windows (PowerShell):**
```powershell
.\count_lines.ps1
```

**macOS / Linux (Bash):**
```bash
chmod +x count_lines.sh
./count_lines.sh
```

统计结果输出：
- 控制台表格报告
- `docs/code_statistics.csv` - CSV 数据文件
- `docs/code_statistics.md` - Markdown 格式报告

## 题目内容

一、 题目要求：设计并实现一套基于Qt的多线程TCP聊天系统，包含服务器端和客户端两个程序。服务器需支持同时处理多个客户端的连接请求，每个客户端连接由独立线程负责数据收发，避免单线程阻塞问题；客户端需能与服务器建立连接，实现消息发送、接收及显示功能。

（一）服务器功能要求
1、支持指定端口监听（默认8888），启动/停止监听功能；
2、当有新客户端连接时，创建独立线程处理该客户端的消息收发（不阻塞主线程）；
3、能接收客户端发送的消息，并将消息广播给所有已连接的客户端（包含发送者信息）；
4、维护在线客户端列表（显示客户端IP:端口），当客户端断开连接时及时从列表移除；
5、线程安全：对共享资源（如客户端列表）的操作需保证线程安全。

（二）客户端功能要求
1、支持输入服务器IP和端口进行连接/断开操作；
2、客户端需设置唯一用户名（连接时提交给服务器）；
3、能向服务器发送文本消息（支持回车发送）；
4、实时显示接收的消息（包括其他客户端的广播消息，格式为 "[用户名]消息内容"）；
5、显示连接状态（连接中/已断开）；
6、服务器IP、端口号等设置参数采用ini文件进行保存，并且可以通过设置界面进行参数配置；
7、客户端界面美观，采用不规则窗体进行设计。

（三）开发约束
1、采用SVN进行代码版本管理
2、代码结构清晰，注释率达到20%以上
3、至少应用三种设计模式

（四）要点提示
1、多线程实现：服务器对客户端的处理需使用QThread（推荐通过moveToThread将业务对象移至子线程，而非子类化QThread）；
2、网络通信：使用QTcpServer（服务器）和QTcpSocket（客户端/服务器端的客户端处理）；
3、线程同步：使用QMutex或QReadWriteLock保证共享资源（如客户端列表）的线程安全访问；
4、UI交互：服务器和客户端均需提供UI面，包含必要的按钮、输入框、消息显示区域等。
