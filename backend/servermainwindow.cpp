/**
 * @file servermainwindow.cpp
 * @brief 服务器端主窗口实现
 *
 * 【不规则窗体实现】
 * - 使用 Qt::FramelessWindowHint 去除系统标题栏
 * - 使用 Qt::WA_TranslucentBackground 实现透明背景
 * - 重写 paintEvent 绘制圆角矩形和阴影效果
 * - 自定义标题栏实现窗口拖拽移动
 *
 * 【视觉风格】
 * - 暖色 Dashboard 设计语言
 * - 深色标题栏 (#1A1A1A) + 浅色内容区 (#FDFBF9)
 * - 卡片式布局，统计数据可视化
 * - 彩色日志级别区分
 *
 * 【布局结构】
 * ├─ 标题栏（深色圆角顶部）
 * │   ├─ Logo + 标题
 * │   └─ 最小化/关闭按钮
 * ├─ 左侧边栏
 * │   ├─ 端口配置
 * │   ├─ 启动/停止按钮
 * │   ├─ 运行状态指示
 * │   └─ 在线客户端列表
 * └─ 右侧主内容区
 *     ├─ 统计卡片行（端口/在线数/状态/日志数）
 *     └─ 运行日志区域
 */

#include "servermainwindow.h"
#include "servermanager.h"
#include "chatserver.h"
#include "clientregistry.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDateTime>
#include <QDebug>
#include <QStyle>
#include <QFrame>
#include <QPainter>
#include <QPainterPath>
#include <QIntValidator>
#include <QMouseEvent>

/**
 * @brief 构造函数 - 初始化不规则窗体
 *
 * 【窗口标志设置】
 * - Qt::FramelessWindowHint: 去除系统标题栏和边框
 * - Qt::WindowMinimizeButtonHint: 保留任务栏最小化功能
 *
 * 【窗口属性设置】
 * - WA_TranslucentBackground: 启用透明背景，允许绘制阴影
 *
 * @param parent 父窗口指针
 */
ServerMainWindow::ServerMainWindow(QWidget *parent)
    : QWidget(parent)
    , m_dragging(false)  // 初始化拖拽状态为否
{
    // 设置窗口为无边框模式，但保留任务栏图标的最小化功能
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowMinimizeButtonHint);

    // 启用窗口透明背景，使得 paintEvent 绘制的阴影效果可见
    setAttribute(Qt::WA_TranslucentBackground);

    // 初始化 UI 组件
    setupUI();

    // 建立信号槽连接
    setupConnections();

    // 设置初始按钮状态（未运行）
    updateButtonState(false);
}

ServerMainWindow::~ServerMainWindow()
{
    ServerManager::instance().stopServer();
}

/**
 * @brief 绘制圆角窗体背景 + 阴影
 *
 * 【不规则窗体核心实现】
 * 通过 QPainterPath 绘制圆角矩形实现不规则窗体效果。
 *
 * 绘制层次（从下到上）：
 * 1. 多层渐变阴影 - 模拟真实阴影效果
 * 2. 主体圆角矩形 - 浅色背景 (#FDFBF9)
 * 3. 标题栏区域 - 深色背景 (#1A1A1A)，只有顶部圆角
 *
 * @param event 绘图事件（未使用但需要符合函数签名）
 */
void ServerMainWindow::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)  // 标记未使用参数，避免编译警告

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);  // 启用抗锯齿

    // 阴影边距：窗口边缘留出空间绘制阴影
    int shadowMargin = 10;

    // 实际内容区域（去除阴影边距）
    QRect contentRect = rect().adjusted(shadowMargin, shadowMargin,
                                         -shadowMargin, -shadowMargin);

    // ========== 第一层：绘制多层渐变阴影 ==========
    // 从外到内绘制多个半透明圆角矩形，alpha 值逐渐增加
    // 形成自然的阴影渐变效果
    for (int i = 0; i < shadowMargin; ++i) {
        QPainterPath shadowPath;
        QRect shadowRect = contentRect.adjusted(-i, -i, i, i);
        // 阴影圆角半径随距离增加，使阴影边缘更柔和
        shadowPath.addRoundedRect(shadowRect, 12 + i, 12 + i);
        // 外层阴影更透明，内层阴影更深
        int alpha = 5 * (shadowMargin - i);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0, 0, 0, alpha));
        painter.drawPath(shadowPath);
    }

    // ========== 第二层：绘制主体圆角矩形背景 ==========
    QPainterPath mainPath;
    mainPath.addRoundedRect(contentRect, 12, 12);  // 12px 圆角半径
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor("#FDFBF9"));  // 暖白色背景
    painter.drawPath(mainPath);

    // ========== 第三层：绘制标题栏深色背景 ==========
    // 标题栏只有顶部两个角是圆角，底部是直角（与内容区域衔接）
    int titleH = 44;  // 标题栏高度
    QRect titleRect(contentRect.left(), contentRect.top(),
                    contentRect.width(), titleH);

    // 使用 QPainterPath 手动绘制顶部圆角、底部直角的形状
    QPainterPath titlePath;
    int r = 12;  // 圆角半径
    // 从左下角开始，逆时针绘制
    titlePath.moveTo(titleRect.left(), titleRect.bottom());
    titlePath.lineTo(titleRect.left(), titleRect.top() + r);
    // 左上角圆弧
    titlePath.arcTo(titleRect.left(), titleRect.top(), r * 2, r * 2, 180, -90);
    titlePath.lineTo(titleRect.right() - r, titleRect.top());
    // 右上角圆弧
    titlePath.arcTo(titleRect.right() - r * 2, titleRect.top(), r * 2, r * 2, 90, -90);
    titlePath.lineTo(titleRect.right(), titleRect.bottom());
    titlePath.closeSubpath();

    painter.setBrush(QColor("#1A1A1A"));  // 深灰色/近黑色
    painter.drawPath(titlePath);
}

/**
 * @brief 构建 UI 布局
 *
 * 【布局层次结构】
 * QWidget (this)
 * └─ outerLayout (QVBoxLayout) - 包含阴影边距
 *     ├─ m_titleBar (QWidget) - 自定义标题栏
 *     │   ├─ Logo 图标
 *     │   ├─ 标题文字
 *     │   ├─ 最小化按钮
 *     │   └─ 关闭按钮
 *     └─ contentWidget (QWidget)
 *         └─ rootLayout (QHBoxLayout)
 *             ├─ sidebar (QFrame) - 左侧边栏 220px
 *             │   ├─ Logo 区域
 *             │   ├─ 端口输入框
 *             │   ├─ 启动/停止按钮
 *             │   ├─ 状态显示
 *             │   └─ 在线客户端列表
 *             └─ mainArea (QWidget) - 右侧主内容区
 *                 ├─ 标题 + 状态徽章
 *                 ├─ 统计卡片行 (4个)
 *                 └─ 日志卡片 (QTextEdit)
 *
 * 【样式表命名规范】
 * - 使用 setObjectName() 设置对象名称
 * - QSS 通过 #objectName 选择器精确匹配控件
 */
void ServerMainWindow::setupUI()
{
    setWindowTitle("TCP 聊天服务器");
    setMinimumSize(880, 640);   // 最小尺寸限制
    resize(980, 700);           // 默认尺寸

    // ========== 全局样式表 ==========
    // 使用 QSS (Qt Style Sheet) 定义 UI 风格
    // 样式表采用 CSS 语法，支持选择器、伪状态等
    setStyleSheet(R"(
        QWidget {
            font-family: "Microsoft YaHei", "Segoe UI", sans-serif;
            font-size: 13px;
            color: #1A1A1A;
        }
        QWidget#centralWidget {
            background: transparent;
        }
        QFrame#sidebar {
            background-color: rgba(255, 255, 255, 180);
            border-right: 1px solid #EAE5DC;
        }
        QFrame#card {
            background-color: #F6F4F0;
            border: 1px solid transparent;
            border-radius: 12px;
            padding: 16px;
        }
        QFrame#card:hover {
            border-color: #E0DDD8;
        }
        QFrame#logCard {
            background-color: #FFFFFF;
            border: 1px solid #EAE5DC;
            border-radius: 12px;
            padding: 16px;
        }
        QPushButton#startBtn {
            background-color: #1A1A1A;
            color: white;
            border: none;
            border-radius: 8px;
            padding: 10px 28px;
            font-size: 14px;
            font-weight: bold;
            min-height: 20px;
        }
        QPushButton#startBtn:hover {
            background-color: #000000;
        }
        QPushButton#stopBtn {
            background-color: #FFFFFF;
            color: #1A1A1A;
            border: 1px solid #E0DDD8;
            border-radius: 8px;
            padding: 10px 28px;
            font-size: 14px;
            font-weight: bold;
            min-height: 20px;
        }
        QPushButton#stopBtn:hover {
            background-color: #F6F4F0;
        }
        QTextEdit#logArea {
            background-color: #FAFAF8;
            color: #475569;
            border: 1px solid #EAE5DC;
            border-radius: 8px;
            padding: 12px;
            font-family: "Cascadia Code", "Consolas", "Courier New", monospace;
            font-size: 12px;
            line-height: 1.5;
            selection-background-color: #1A1A1A;
            selection-color: white;
        }
        QListWidget#clientList {
            background-color: #FAFAF8;
            border: 1px solid #EAE5DC;
            border-radius: 8px;
            padding: 4px;
            font-size: 13px;
        }
        QListWidget#clientList::item {
            padding: 8px 10px;
            border-bottom: 1px solid #F0EDE8;
            border-radius: 6px;
            margin: 1px 2px;
        }
        QListWidget#clientList::item:hover {
            background-color: #F6F4F0;
        }
        QLineEdit#portEdit {
            border: 1px solid #E0DDD8;
            border-radius: 8px;
            padding: 8px 14px;
            font-size: 14px;
            background-color: white;
        }
        QLineEdit#portEdit:focus {
            border-color: #1A1A1A;
        }
        QLabel#titleLabel {
            font-size: 18px;
            font-weight: bold;
            color: #1A1A1A;
        }
        QLabel#subtitleLabel {
            font-size: 13px;
            color: #94A3B8;
        }
        QLabel#sectionTitle {
            font-size: 11px;
            font-weight: bold;
            color: #94A3B8;
            text-transform: uppercase;
            letter-spacing: 1px;
        }
        QLabel#statValue {
            font-size: 28px;
            font-weight: bold;
            color: #1A1A1A;
        }
        QLabel#statLabel {
            font-size: 11px;
            font-weight: bold;
            color: #94A3B8;
        }
        QLabel#statusOn {
            color: #16A34A;
            font-weight: bold;
            font-size: 13px;
        }
        QLabel#statusOff {
            color: #94A3B8;
            font-weight: bold;
            font-size: 13px;
        }
        QLabel#badge {
            background-color: rgba(22, 163, 74, 0.1);
            color: #16A34A;
            border-radius: 4px;
            padding: 2px 6px;
            font-size: 11px;
            font-weight: bold;
        }
        QLabel#badgeOff {
            background-color: #F1F5F9;
            color: #94A3B8;
            border-radius: 4px;
            padding: 2px 6px;
            font-size: 11px;
            font-weight: bold;
        }
    )");

    // ========== 外层布局（含阴影边距） ==========
    QVBoxLayout *outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(10, 10, 10, 10);
    outerLayout->setSpacing(0);

    // ========== 自定义标题栏 ==========
    m_titleBar = new QWidget();
    m_titleBar->setFixedHeight(44);
    QHBoxLayout *titleBarLayout = new QHBoxLayout(m_titleBar);
    titleBarLayout->setContentsMargins(16, 0, 8, 0);
    titleBarLayout->setSpacing(10);

    QLabel *logoIcon = new QLabel();
    logoIcon->setFixedSize(18, 18);
    logoIcon->setStyleSheet("background-color: white; border-radius: 3px;");
    titleBarLayout->addWidget(logoIcon);

    QLabel *titleText = new QLabel("TCP 聊天服务器");
    titleText->setStyleSheet("color: white; font-size: 14px; font-weight: bold; background: transparent;");
    titleBarLayout->addWidget(titleText);
    titleBarLayout->addStretch();

    QPushButton *minBtn = new QPushButton(QString::fromUtf8("—"));
    minBtn->setFixedSize(32, 32);
    minBtn->setStyleSheet("background: transparent; color: rgba(255,255,255,0.6); border: none; font-size: 14px; padding: 4px 12px;");
    connect(minBtn, &QPushButton::clicked, this, &QWidget::showMinimized);
    titleBarLayout->addWidget(minBtn);

    QPushButton *closeBtn = new QPushButton(QString::fromUtf8("✕"));
    closeBtn->setFixedSize(32, 32);
    closeBtn->setStyleSheet("background: transparent; color: rgba(255,255,255,0.6); border: none; font-size: 14px; padding: 4px 12px;");
    connect(closeBtn, &QPushButton::clicked, this, &QWidget::close);
    titleBarLayout->addWidget(closeBtn);

    outerLayout->addWidget(m_titleBar);

    // ========== 内容容器 ==========
    QWidget *contentWidget = new QWidget();
    contentWidget->setObjectName("centralWidget");
    QHBoxLayout *rootLayout = new QHBoxLayout(contentWidget);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // ========== 左侧边栏 ==========
    QFrame *sidebar = new QFrame();
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(220);
    QVBoxLayout *sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(20, 16, 20, 24);
    sidebarLayout->setSpacing(6);

    // Logo
    QHBoxLayout *logoLayout = new QHBoxLayout();
    QLabel *sideLogoIcon = new QLabel();
    sideLogoIcon->setFixedSize(22, 22);
    sideLogoIcon->setStyleSheet("background-color: #1A1A1A; border-radius: 4px;");
    QLabel *logoText = new QLabel("ChatServer");
    logoText->setStyleSheet("font-size: 16px; font-weight: bold; color: #1A1A1A;");
    logoLayout->addWidget(sideLogoIcon);
    logoLayout->addWidget(logoText);
    logoLayout->addStretch();
    sidebarLayout->addLayout(logoLayout);
    sidebarLayout->addSpacing(24);

    QLabel *controlSection = new QLabel("服务器");
    controlSection->setObjectName("sectionTitle");
    sidebarLayout->addWidget(controlSection);
    sidebarLayout->addSpacing(8);

    QLabel *portLabel = new QLabel("监听端口");
    portLabel->setStyleSheet("font-size: 13px; color: #64748B; font-weight: 500;");
    sidebarLayout->addWidget(portLabel);
    sidebarLayout->addSpacing(4);

    m_portEdit = new QLineEdit("8888");
    m_portEdit->setObjectName("portEdit");
    m_portEdit->setValidator(new QIntValidator(1024, 65535, this));
    m_portEdit->setFixedHeight(36);
    m_portEdit->setPlaceholderText("1024-65535");
    sidebarLayout->addWidget(m_portEdit);
    sidebarLayout->addSpacing(12);

    m_toggleBtn = new QPushButton("启动服务器");
    m_toggleBtn->setObjectName("startBtn");
    m_toggleBtn->setFixedHeight(40);
    m_toggleBtn->setCursor(Qt::PointingHandCursor);
    sidebarLayout->addWidget(m_toggleBtn);
    sidebarLayout->addSpacing(16);

    QHBoxLayout *statusLayout = new QHBoxLayout();
    QLabel *statusTitle = new QLabel("状态");
    statusTitle->setStyleSheet("font-size: 13px; color: #64748B; font-weight: 500;");
    m_statusLabel = new QLabel("● 未运行");
    m_statusLabel->setObjectName("statusOff");
    statusLayout->addWidget(statusTitle);
    statusLayout->addStretch();
    statusLayout->addWidget(m_statusLabel);
    sidebarLayout->addLayout(statusLayout);
    sidebarLayout->addSpacing(24);

    QFrame *divider = new QFrame();
    divider->setFrameShape(QFrame::HLine);
    divider->setStyleSheet("color: #EAE5DC; background-color: #EAE5DC; max-height: 1px;");
    sidebarLayout->addWidget(divider);
    sidebarLayout->addSpacing(16);

    QLabel *clientSection = new QLabel("在线客户端");
    clientSection->setObjectName("sectionTitle");
    sidebarLayout->addWidget(clientSection);
    sidebarLayout->addSpacing(4);

    m_onlineCountLabel = new QLabel("当前 0 人在线");
    m_onlineCountLabel->setStyleSheet("color: #94A3B8; font-size: 12px;");
    sidebarLayout->addWidget(m_onlineCountLabel);
    sidebarLayout->addSpacing(8);

    m_clientList = new QListWidget();
    m_clientList->setObjectName("clientList");
    sidebarLayout->addWidget(m_clientList, 1);

    rootLayout->addWidget(sidebar);

    // ========== 右侧主内容区 ==========
    QWidget *mainArea = new QWidget();
    QVBoxLayout *mainLayout = new QVBoxLayout(mainArea);
    mainLayout->setContentsMargins(28, 16, 28, 24);
    mainLayout->setSpacing(16);

    QHBoxLayout *headerLayout = new QHBoxLayout();
    QVBoxLayout *headerTextLayout = new QVBoxLayout();
    QLabel *headerTitle = new QLabel("服务器控制台");
    headerTitle->setObjectName("titleLabel");
    QLabel *subtitleLabel = new QLabel("管理 TCP 聊天服务器的运行状态和客户端连接");
    subtitleLabel->setObjectName("subtitleLabel");
    headerTextLayout->addWidget(headerTitle);
    headerTextLayout->addWidget(subtitleLabel);
    headerTextLayout->setSpacing(2);
    headerLayout->addLayout(headerTextLayout);
    headerLayout->addStretch();

    m_statusBadge = new QLabel("已停止");
    m_statusBadge->setObjectName("badgeOff");
    headerLayout->addWidget(m_statusBadge);
    mainLayout->addLayout(headerLayout);

    // 统计卡片
    QHBoxLayout *statsLayout = new QHBoxLayout();
    statsLayout->setSpacing(12);

    auto makeCard = [&](const QString &label, QLabel *&valueLabel, const QString &initVal) {
        QFrame *card = new QFrame();
        card->setObjectName("card");
        QVBoxLayout *cl = new QVBoxLayout(card);
        cl->setSpacing(8);
        QLabel *lbl = new QLabel(label);
        lbl->setObjectName("statLabel");
        valueLabel = new QLabel(initVal);
        valueLabel->setObjectName("statValue");
        cl->addWidget(lbl);
        cl->addWidget(valueLabel);
        statsLayout->addWidget(card);
    };

    makeCard("监听端口", m_portStatValue, "--");
    makeCard("在线客户端", m_onlineStatValue, "0");
    makeCard("运行状态", m_uptimeStatValue, "未启动");
    m_uptimeStatValue->setStyleSheet("font-size: 22px; font-weight: bold; color: #94A3B8;");
    makeCard("日志条数", m_msgStatValue, "0");

    mainLayout->addLayout(statsLayout);

    // 日志区域
    QFrame *logCard = new QFrame();
    logCard->setObjectName("logCard");
    QVBoxLayout *logCardLayout = new QVBoxLayout(logCard);
    logCardLayout->setContentsMargins(16, 12, 16, 12);
    logCardLayout->setSpacing(8);

    QLabel *logTitle = new QLabel("运行日志");
    logTitle->setStyleSheet("font-size: 14px; font-weight: bold; color: #1A1A1A;");
    logCardLayout->addWidget(logTitle);

    m_logArea = new QTextEdit();
    m_logArea->setObjectName("logArea");
    m_logArea->setReadOnly(true);
    m_logArea->setPlaceholderText("服务器日志将在此显示...");
    logCardLayout->addWidget(m_logArea);

    mainLayout->addWidget(logCard, 1);
    rootLayout->addWidget(mainArea, 1);

    outerLayout->addWidget(contentWidget, 1);

    // 定时刷新
    m_refreshTimer = new QTimer(this);
    m_refreshTimer->setInterval(2000);
    m_logCount = 0;
}

/**
 * @brief 建立信号槽连接
 *
 * 【Qt 信号槽机制】
 * - 使用 connect() 函数建立信号与槽的连接
 * - 支持 Lambda 表达式作为槽函数
 * - ServerManager 使用单例模式，通过 instance() 获取实例
 *
 * 【连接列表】
 * - 启动/停止按钮 → onToggleServer 槽
 * - 日志消息信号 → appendLog 槽
 * - 服务器启动信号 → 更新 UI 状态
 * - 服务器停止信号 → 重置 UI 状态
 * - 定时器超时 → 刷新客户端列表
 */
void ServerMainWindow::setupConnections()
{
    // 启动/停止按钮点击 → 切换服务器状态
    connect(m_toggleBtn, &QPushButton::clicked,
            this, &ServerMainWindow::onToggleServer);

    // ServerManager 日志信号 → 追加到日志区域
    connect(&ServerManager::instance(), &ServerManager::logMessage,
            this, &ServerMainWindow::appendLog);

    // 服务器启动成功 → 更新 UI 为运行状态
    connect(&ServerManager::instance(), &ServerManager::serverStarted,
            this, [this](quint16 port) {
                updateButtonState(true);                    // 切换按钮为「停止」
                m_portStatValue->setText(QString::number(port));  // 显示监听端口
                m_refreshTimer->start();                    // 启动客户端列表刷新定时器
            });

    // 服务器停止 → 重置 UI 为停止状态
    connect(&ServerManager::instance(), &ServerManager::serverStopped,
            this, [this]() {
                updateButtonState(false);                   // 切换按钮为「启动」
                m_refreshTimer->stop();                     // 停止定时刷新
                m_clientList->clear();                      // 清空客户端列表
                m_onlineCountLabel->setText("当前 0 人在线");
                m_onlineStatValue->setText("0");
            });

    // 定时器超时 → 刷新在线客户端列表（每 2 秒）
    connect(m_refreshTimer, &QTimer::timeout,
            this, &ServerMainWindow::refreshClientList);
}

/**
 * @brief 启动/停止服务器按钮点击处理
 *
 * 根据当前服务器运行状态切换操作：
 * - 运行中 → 停止服务器
 * - 已停止 → 启动服务器
 *
 * 端口范围校验：1024-65535（保护系统端口）
 */
void ServerMainWindow::onToggleServer()
{
    if (ServerManager::instance().isRunning()) {
        // 当前运行中，执行停止操作
        ServerManager::instance().stopServer();
    } else {
        // 当前已停止，执行启动操作
        quint16 port = static_cast<quint16>(m_portEdit->text().toUShort());
        // 端口号低于 1024 时使用默认端口（1-1023 为系统保留端口）
        if (port < 1024) port = 8888;
        ServerManager::instance().startServer(port);
    }
}

/**
 * @brief 追加日志到日志区域
 *
 * 【日志着色规则】
 * - 错误信息（红色 #DC2626）：包含 [错误] 或 失败
 * - 成功信息（绿色 #16A34A）：包含 [信息]、已启动、开始监听
 * - 广播消息（蓝色 #2563EB）：包含 [广播]
 * - 连接事件（紫色 #7C3AED）：包含 [连接]、[登录]、[工厂]
 * - 服务器事件（橙色 #D97706）：包含 [服务器]
 * - 默认（灰蓝色 #475569）：其他消息
 *
 * 【HTML 格式化】
 * 使用 HTML 富文本格式化日志输出，支持：
 * - 时间戳（浅灰色小字体）
 * - 彩色消息内容
 * - 状态图标前缀
 *
 * @param msg 日志消息内容
 */
void ServerMainWindow::appendLog(const QString &msg)
{
    // 生成时间戳（时:分:秒格式）
    QString timestamp = QDateTime::currentDateTime().toString("hh:mm:ss");

    // 根据日志内容关键字判断级别并设置颜色和图标
    QString color = "#475569";   // 默认灰蓝色
    QString icon;                // 状态图标

    if (msg.contains("[错误]") || msg.contains("失败")) {
        // 错误级别 - 红色警示
        color = "#DC2626";
        icon = "✕ ";
    } else if (msg.contains("[信息]") || msg.contains("已启动") || msg.contains("开始监听")) {
        // 成功/信息级别 - 绿色
        color = "#16A34A";
        icon = "● ";
    } else if (msg.contains("[广播]")) {
        // 广播消息 - 蓝色
        color = "#2563EB";
        icon = "▸ ";
    } else if (msg.contains("[连接]") || msg.contains("[登录]") || msg.contains("[工厂]")) {
        // 连接相关事件 - 紫色
        color = "#7C3AED";
        icon = "◆ ";
    } else if (msg.contains("[服务器]")) {
        // 服务器事件 - 橙色
        color = "#D97706";
        icon = "◇ ";
    }

    // 使用 HTML 格式追加日志条目
    // QTextEdit 支持 HTML 富文本，可实现彩色日志
    m_logArea->append(
        "<div style='margin:1px 0;padding:2px 0;'>"
        "<span style='color:#94A3B8;font-size:11px;'>" + timestamp + "</span>"
        "&nbsp;&nbsp;<span style='color:" + color + ";font-size:12px;'>"
        + icon + msg + "</span></div>");

    // 更新日志计数
    m_logCount++;
    m_msgStatValue->setText(QString::number(m_logCount));
}

/**
 * @brief 刷新在线客户端列表
 *
 * 从 ClientRegistry 获取当前所有在线客户端信息，
 * 更新左侧边栏的客户端列表和在线人数统计。
 *
 * 【调用时机】
 * - 由 m_refreshTimer 定时触发（每 2 秒）
 * - 确保 UI 显示与实际连接状态保持同步
 *
 * 【显示格式】
 * 用户名  (IP:端口)
 */
void ServerMainWindow::refreshClientList()
{
    // 获取服务器实例
    ChatServer *server = ServerManager::instance().chatServer();
    if (!server) return;  // 服务器未启动

    // 获取客户端注册表
    ClientRegistry *registry = server->registry();
    if (!registry) return;  // 注册表不存在

    // 获取所有在线客户端 (ID → 用户名 映射)
    QMap<QString, QString> clients = registry->allClients();

    // 清空并重新填充列表
    m_clientList->clear();
    for (auto it = clients.constBegin(); it != clients.constEnd(); ++it) {
        // 格式：用户名  (IP:Port)
        QString display = it.value() + "  (" + it.key() + ")";
        m_clientList->addItem(display);
    }

    // 更新在线人数显示
    int count = clients.size();
    m_onlineCountLabel->setText("当前 " + QString::number(count) + " 人在线");
    m_onlineStatValue->setText(QString::number(count));
}

/**
 * @brief 根据运行状态更新 UI 控件
 *
 * 【状态切换逻辑】
 * running=true (运行中):
 * - 按钮显示「停止服务器」，样式为白底黑字
 * - 状态标签显示绿色「● 运行中」
 * - 端口输入框禁用（防止运行时修改）
 * - 状态徽章显示绿色「运行中」
 *
 * running=false (已停止):
 * - 按钮显示「启动服务器」，样式为黑底白字
 * - 状态标签显示灰色「● 未运行」
 * - 端口输入框启用
 * - 重置统计数据
 *
 * 【Qt 样式刷新】
 * 修改 objectName 后需调用 unpolish/polish 强制刷新样式
 *
 * @param running 服务器是否正在运行
 */
void ServerMainWindow::updateButtonState(bool running)
{
    if (running) {
        // ===== 运行中状态 =====
        m_toggleBtn->setText("停止服务器");
        m_toggleBtn->setObjectName("stopBtn");      // 切换样式

        m_statusLabel->setText("● 运行中");
        m_statusLabel->setObjectName("statusOn");   // 绿色样式

        m_portEdit->setEnabled(false);              // 禁止修改端口

        m_uptimeStatValue->setText("运行中");
        m_uptimeStatValue->setStyleSheet("font-size: 22px; font-weight: bold; color: #16A34A;");

        m_statusBadge->setText("运行中");
        m_statusBadge->setObjectName("badge");      // 绿色徽章
    } else {
        // ===== 已停止状态 =====
        m_toggleBtn->setText("启动服务器");
        m_toggleBtn->setObjectName("startBtn");     // 切换样式

        m_statusLabel->setText("● 未运行");
        m_statusLabel->setObjectName("statusOff");  // 灰色样式

        m_portEdit->setEnabled(true);               // 允许修改端口

        m_portStatValue->setText("--");             // 清空端口显示
        m_uptimeStatValue->setText("未启动");
        m_uptimeStatValue->setStyleSheet("font-size: 22px; font-weight: bold; color: #94A3B8;");

        m_statusBadge->setText("已停止");
        m_statusBadge->setObjectName("badgeOff");   // 灰色徽章

        // 重置日志计数
        m_logCount = 0;
        m_msgStatValue->setText("0");
    }

    // ===== 强制刷新 Qt 样式 =====
    // 修改 objectName 后，QSS 样式不会自动应用
    // 需要调用 unpolish + polish 强制重新应用样式表
    m_toggleBtn->style()->unpolish(m_toggleBtn);
    m_toggleBtn->style()->polish(m_toggleBtn);

    m_statusLabel->style()->unpolish(m_statusLabel);
    m_statusLabel->style()->polish(m_statusLabel);

    m_statusBadge->style()->unpolish(m_statusBadge);
    m_statusBadge->style()->polish(m_statusBadge);
}

/**
 * @brief 鼠标按下事件 - 开始拖拽
 *
 * 【无边框窗口拖拽实现】
 * 由于去除了系统标题栏，需要自己实现窗口拖拽功能。
 * 只在标题栏区域（顶部 54px = 10px阴影 + 44px标题栏）允许拖拽。
 *
 * @param event 鼠标事件
 */
void ServerMainWindow::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        // 获取鼠标在窗口内的位置
        QPoint pos = event->position().toPoint();

        // 只在标题栏区域允许拖拽（阴影边距 + 标题栏高度）
        if (pos.y() <= 10 + 44) {
            m_dragging = true;
            // 记录鼠标相对于窗口左上角的偏移量
            m_dragPos = event->globalPosition().toPoint() - frameGeometry().topLeft();
            event->accept();
            return;
        }
    }
    // 其他区域交给父类处理
    QWidget::mousePressEvent(event);
}

/**
 * @brief 鼠标移动事件 - 执行拖拽
 *
 * 根据鼠标移动距离更新窗口位置，实现平滑拖拽效果。
 *
 * @param event 鼠标事件
 */
void ServerMainWindow::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragging && (event->buttons() & Qt::LeftButton)) {
        // 计算新的窗口位置：当前鼠标全局位置 - 初始偏移量
        move(event->globalPosition().toPoint() - m_dragPos);
        event->accept();
        return;
    }
    QWidget::mouseMoveEvent(event);
}

/**
 * @brief 鼠标释放事件 - 结束拖拽
 *
 * @param event 鼠标事件
 */
void ServerMainWindow::mouseReleaseEvent(QMouseEvent *event)
{
    m_dragging = false;  // 重置拖拽状态
    QWidget::mouseReleaseEvent(event);
}
