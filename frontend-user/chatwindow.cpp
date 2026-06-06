/**
 * @file chatwindow.cpp
 * @brief 聊天客户端主窗口实现 - 不规则窗体 + 暖色 Dashboard 风格
 *
 * 【不规则窗体实现方案】
 * 1. 设置 Qt::FramelessWindowHint 去掉系统边框
 * 2. 设置 Qt::WA_TranslucentBackground 透明背景
 * 3. 重写 paintEvent 使用 QPainterPath 绘制圆角矩形
 * 4. 自定义 TitleBar 实现拖拽移动
 *
 * 【聊天气泡】
 * 使用 QListWidget + ChatBubbleDelegate 自定义绘制气泡，
 * 实现 QQ/YY 群聊风格的消息展示。
 */

#include "chatwindow.h"
#include "connectionmanager.h"
#include "settingsmanager.h"
#include "settingsdialog.h"
#include "titlebar.h"
#include "chatbubbledelegate.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPainter>
#include <QPainterPath>
#include <QStyle>
#include <QDateTime>
#include <QMessageBox>
#include <QDebug>
#include <QScrollBar>

/**
 * @brief 构造函数 - 初始化聊天窗口
 *
 * 【初始化顺序】
 * 1. 创建核心业务组件（ConnectionManager, SettingsManager）
 * 2. 设置窗口属性（无边框、透明背景）
 * 3. 构建 UI 界面
 * 4. 建立信号槽连接
 * 5. 设置初始 UI 状态（未连接）
 *
 * @param parent 父窗口指针
 */
ChatWindow::ChatWindow(QWidget *parent)
    : QWidget(parent)
    , m_connManager(new ConnectionManager(this))  // 连接管理器
    , m_settings(new SettingsManager(this))       // 配置管理器
{
    // 无边框窗口模式，保留任务栏最小化功能
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowMinimizeButtonHint);
    // 启用透明背景，允许绘制阴影效果
    setAttribute(Qt::WA_TranslucentBackground);

    setupUI();                  // 构建 UI
    setupConnections();         // 建立信号槽
    updateConnectionUI(false);  // 初始状态：未连接
}

/**
 * @brief 析构函数
 * ConnectionManager 和 SettingsManager 由 Qt 父对象机制自动释放
 */
ChatWindow::~ChatWindow() {}

/**
 * @brief 绘制不规则窗体背景
 *
 * 【不规则窗体实现核心】
 * 绘制层次（从下到上）：
 * 1. 多层渐变阴影 - 模拟投影效果
 * 2. 圆角主体背景 - 暖白色 (#FDFBF9)
 *
 * 【技术要点】
 * - 阴影通过多层半透明圆角矩形叠加实现
 * - 外层阴影透明度低，内层透明度高
 * - 圆角半径随层级递增，使边缘更柔和
 *
 * @param event 绘图事件
 */
void ChatWindow::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);  // 抗锯齿

    // 阴影宽度（窗口边缘预留空间）
    int shadowMargin = 10;

    // 实际内容区域
    QRect contentRect = rect().adjusted(shadowMargin, shadowMargin,
                                         -shadowMargin, -shadowMargin);

    // 绘制多层渐变阴影
    for (int i = 0; i < shadowMargin; ++i) {
        QPainterPath shadowPath;
        QRect shadowRect = contentRect.adjusted(-i, -i, i, i);
        shadowPath.addRoundedRect(shadowRect, 12 + i, 12 + i);
        int alpha = 5 * (shadowMargin - i);  // 内层更深
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0, 0, 0, alpha));
        painter.drawPath(shadowPath);
    }

    // 绘制主体圆角矩形
    QPainterPath mainPath;
    mainPath.addRoundedRect(contentRect, 12, 12);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor("#FDFBF9"));
    painter.drawPath(mainPath);
}

void ChatWindow::setupUI()
{
    setMinimumSize(760, 560);
    resize(840, 620);

    QVBoxLayout *outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(10, 10, 10, 10);
    outerLayout->setSpacing(0);

    m_titleBar = new TitleBar(this);
    outerLayout->addWidget(m_titleBar);

    QWidget *contentWidget = new QWidget();
    contentWidget->setStyleSheet(R"(
        QWidget {
            font-family: "Microsoft YaHei", "Segoe UI", sans-serif;
            font-size: 13px;
            color: #1A1A1A;
        }
        QListWidget#chatList {
            background-color: #FFFFFF;
            border: 1px solid #EAE5DC;
            border-radius: 8px;
            padding: 4px;
        }
        QListWidget#chatList::item {
            border: none;
            background: transparent;
            padding: 0px;
        }
        QListWidget#chatList::item:selected {
            background: transparent;
        }
        QListWidget#chatList::item:hover {
            background: transparent;
        }
        QLineEdit#inputEdit {
            background-color: #FFFFFF;
            border: 1px solid #E0DDD8;
            border-radius: 8px;
            padding: 10px 16px;
            font-size: 14px;
            color: #1A1A1A;
        }
        QLineEdit#inputEdit:focus {
            border-color: #1A1A1A;
        }
        QLineEdit#inputEdit:disabled {
            background-color: #F6F4F0;
            color: #94A3B8;
        }
        QPushButton#sendBtn {
            background-color: #1A1A1A;
            color: white;
            border: none;
            border-radius: 8px;
            padding: 10px 24px;
            font-size: 14px;
            font-weight: bold;
            min-height: 20px;
        }
        QPushButton#sendBtn:hover { background-color: #000000; }
        QPushButton#sendBtn:disabled { background-color: #D0CDC8; color: #FDFBF9; }
        QPushButton#connectBtn {
            background-color: #1A1A1A;
            color: white;
            border: none;
            border-radius: 8px;
            padding: 8px 22px;
            font-weight: bold;
            font-size: 13px;
            min-height: 20px;
        }
        QPushButton#connectBtn:hover { background-color: #000000; }
        QPushButton#disconnectBtn {
            background-color: #FFFFFF;
            color: #1A1A1A;
            border: 1px solid #E0DDD8;
            border-radius: 8px;
            padding: 8px 22px;
            font-weight: bold;
            font-size: 13px;
            min-height: 20px;
        }
        QPushButton#disconnectBtn:hover { background-color: #F6F4F0; }
        QPushButton#settingsBtn {
            background-color: #F6F4F0;
            color: #1A1A1A;
            border: 1px solid #EAE5DC;
            border-radius: 8px;
            padding: 8px 18px;
            font-size: 13px;
            min-height: 20px;
        }
        QPushButton#settingsBtn:hover { background-color: #EAE5DC; }
        QListWidget#userList {
            background-color: #FAFAF8;
            border: 1px solid #EAE5DC;
            border-radius: 8px;
            padding: 4px;
            font-size: 13px;
        }
        QListWidget#userList::item {
            padding: 8px 10px;
            border-bottom: 1px solid #F0EDE8;
            border-radius: 6px;
            margin: 1px 2px;
        }
        QListWidget#userList::item:hover { background-color: #F6F4F0; }
        QLabel#sectionTitle {
            font-size: 11px;
            font-weight: bold;
            color: #94A3B8;
            text-transform: uppercase;
            letter-spacing: 1px;
        }
    )");

    QVBoxLayout *contentLayout = new QVBoxLayout(contentWidget);
    contentLayout->setContentsMargins(20, 14, 20, 18);
    contentLayout->setSpacing(12);

    // 顶部工具栏
    QHBoxLayout *toolbarLayout = new QHBoxLayout();
    toolbarLayout->setSpacing(10);
    m_statusLabel = new QLabel("● 未连接");
    m_statusLabel->setStyleSheet("color: #94A3B8; font-weight: bold; font-size: 13px;");
    toolbarLayout->addWidget(m_statusLabel);
    toolbarLayout->addStretch();
    m_settingsBtn = new QPushButton("设置");
    m_settingsBtn->setObjectName("settingsBtn");
    m_settingsBtn->setCursor(Qt::PointingHandCursor);
    toolbarLayout->addWidget(m_settingsBtn);
    m_connectBtn = new QPushButton("连接");
    m_connectBtn->setObjectName("connectBtn");
    m_connectBtn->setCursor(Qt::PointingHandCursor);
    toolbarLayout->addWidget(m_connectBtn);
    contentLayout->addLayout(toolbarLayout);

    // 中间区域
    QHBoxLayout *middleLayout = new QHBoxLayout();
    middleLayout->setSpacing(12);

    // 聊天气泡列表
    QVBoxLayout *chatLayout = new QVBoxLayout();
    chatLayout->setSpacing(6);
    QLabel *chatLabel = new QLabel("聊天消息");
    chatLabel->setObjectName("sectionTitle");
    chatLayout->addWidget(chatLabel);

    m_chatList = new QListWidget();
    m_chatList->setObjectName("chatList");
    m_chatList->setSelectionMode(QAbstractItemView::NoSelection);
    m_chatList->setFocusPolicy(Qt::NoFocus);
    m_chatList->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_chatList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_chatList->setItemDelegate(new ChatBubbleDelegate(m_chatList));
    chatLayout->addWidget(m_chatList);
    middleLayout->addLayout(chatLayout, 3);

    // 在线用户列表
    QVBoxLayout *userLayout = new QVBoxLayout();
    userLayout->setSpacing(6);
    m_userCountLabel = new QLabel("在线用户 (0)");
    m_userCountLabel->setObjectName("sectionTitle");
    userLayout->addWidget(m_userCountLabel);
    m_userList = new QListWidget();
    m_userList->setObjectName("userList");
    m_userList->setFixedWidth(170);
    userLayout->addWidget(m_userList);
    middleLayout->addLayout(userLayout);
    contentLayout->addLayout(middleLayout, 1);

    // 底部输入区域
    QHBoxLayout *inputLayout = new QHBoxLayout();
    inputLayout->setSpacing(10);
    m_inputEdit = new QLineEdit();
    m_inputEdit->setObjectName("inputEdit");
    m_inputEdit->setPlaceholderText("输入消息，按 Enter 发送...");
    m_inputEdit->setEnabled(false);
    inputLayout->addWidget(m_inputEdit, 1);
    m_sendBtn = new QPushButton("发送");
    m_sendBtn->setObjectName("sendBtn");
    m_sendBtn->setEnabled(false);
    m_sendBtn->setFixedWidth(80);
    m_sendBtn->setCursor(Qt::PointingHandCursor);
    inputLayout->addWidget(m_sendBtn);
    contentLayout->addLayout(inputLayout);

    outerLayout->addWidget(contentWidget);
}

/**
 * @brief 建立信号槽连接
 *
 * 【UI 控件信号】
 * - 标题栏最小化/关闭按钮
 * - 连接/断开按钮
 * - 设置按钮
 * - 发送按钮和回车键
 *
 * 【ConnectionManager 信号】
 * - stateChanged: 连接状态变化（连接中/已连接/已断开）
 * - chatMessageReceived: 收到聊天消息
 * - systemMessageReceived: 收到系统消息（用户上线/离线）
 * - userListReceived: 收到在线用户列表
 * - errorOccurred: 发生错误
 */
void ChatWindow::setupConnections()
{
    // ===== 标题栏按钮 =====
    connect(m_titleBar, &TitleBar::minimizeClicked, this, &QWidget::showMinimized);
    connect(m_titleBar, &TitleBar::closeClicked, this, &QWidget::close);

    // ===== 工具栏按钮 =====
    connect(m_connectBtn, &QPushButton::clicked, this, &ChatWindow::onToggleConnection);
    connect(m_settingsBtn, &QPushButton::clicked, this, &ChatWindow::onOpenSettings);

    // ===== 消息发送 =====
    connect(m_sendBtn, &QPushButton::clicked, this, &ChatWindow::onSendMessage);
    connect(m_inputEdit, &QLineEdit::returnPressed, this, &ChatWindow::onSendMessage);  // 回车发送

    // ===== 连接管理器信号 =====
    connect(m_connManager, &ConnectionManager::stateChanged, this, &ChatWindow::onStateChanged);
    connect(m_connManager, &ConnectionManager::chatMessageReceived, this, &ChatWindow::onChatMessage);
    connect(m_connManager, &ConnectionManager::systemMessageReceived, this, &ChatWindow::onSystemMessage);
    connect(m_connManager, &ConnectionManager::userListReceived, this, &ChatWindow::onUserList);
    connect(m_connManager, &ConnectionManager::errorOccurred, this, &ChatWindow::onError);
}

/**
 * @brief 连接/断开按钮点击处理
 *
 * 【状态机逻辑】
 * - 当前已断开 → 执行连接（需先验证用户名）
 * - 当前已连接或连接中 → 执行断开
 *
 * 【连接前校验】
 * 用户名不能为空，否则弹出设置对话框
 */
void ChatWindow::onToggleConnection()
{
    if (m_connManager->state() == ConnectionManager::Disconnected) {
        // 当前未连接，执行连接操作
        QString username = m_settings->username();

        // 校验用户名
        if (username.isEmpty()) {
            QMessageBox::warning(this, "提示", "请先在设置中配置用户名");
            onOpenSettings();
            return;
        }

        // 发起连接
        m_connManager->connectToServer(m_settings->serverIp(), m_settings->serverPort(), username);
    } else {
        // 当前已连接或连接中，执行断开操作
        m_connManager->disconnectFromServer();
    }
}

/**
 * @brief 发送消息
 *
 * 获取输入框内容，发送给服务器，然后清空输入框。
 * 空消息不发送。
 */
void ChatWindow::onSendMessage()
{
    QString text = m_inputEdit->text().trimmed();
    if (text.isEmpty()) return;  // 忽略空消息

    m_connManager->sendChatMessage(text);  // 发送到服务器
    m_inputEdit->clear();                  // 清空输入框
    m_inputEdit->setFocus();               // 保持输入焦点
}

/**
 * @brief 打开设置对话框
 *
 * 使用模态对话框 (exec) 阻塞主窗口，
 * 用户必须关闭设置对话框后才能继续操作主窗口。
 */
void ChatWindow::onOpenSettings()
{
    SettingsDialog dialog(m_settings, this);
    dialog.exec();  // 模态显示
}

/**
 * @brief 连接状态变化回调
 *
 * 【状态处理】
 * - Connected: 更新 UI 为已连接状态
 * - Connecting: 显示橙色「连接中...」
 * - Disconnected: 重置 UI，清空用户列表
 *
 * @param newState 新的连接状态
 */
void ChatWindow::onStateChanged(ConnectionManager::ConnectionState newState)
{
    switch (newState) {
    case ConnectionManager::Connected:
        // 连接成功
        updateConnectionUI(true);
        break;

    case ConnectionManager::Connecting:
        // 连接中 - 显示橙色提示
        m_statusLabel->setText("● 连接中...");
        m_statusLabel->setStyleSheet("color: #D97706; font-weight: bold; font-size: 13px;");
        break;

    case ConnectionManager::Disconnected:
        // 已断开
        updateConnectionUI(false);
        m_userList->clear();                        // 清空用户列表
        m_userCountLabel->setText("在线用户 (0)");   // 重置计数
        break;
    }
}

/**
 * @brief 添加聊天消息气泡
 *
 * 【消息格式解析】
 * 输入格式: [用户名] 消息内容
 * 解析出发送者和内容，判断是否是自己发送的消息
 *
 * 【气泡数据存储】
 * 使用 QListWidgetItem 的自定义 role 存储消息数据：
 * - MsgTypeRole: 消息类型（0=聊天消息）
 * - SenderRole: 发送者用户名
 * - ContentRole: 消息内容
 * - TimeRole: 时间字符串
 * - IsMeRole: 是否是自己发送
 *
 * @param message 格式化的消息字符串 [用户名] 内容
 */
void ChatWindow::onChatMessage(const QString &message)
{
    // 生成时间戳
    QString time = QDateTime::currentDateTime().toString("hh:mm:ss");
    QString myName = m_settings->username();

    // 解析消息格式: [用户名] 内容
    QString sender;
    QString content;
    int bracketEnd = message.indexOf(']');

    if (message.startsWith('[') && bracketEnd > 0) {
        sender = message.mid(1, bracketEnd - 1);        // 提取用户名
        content = message.mid(bracketEnd + 1).trimmed(); // 提取内容
    } else {
        sender = "";
        content = message;
    }

    // 判断是否是自己发送的消息（决定气泡靠左还是靠右）
    bool isMe = (!sender.isEmpty() && sender == myName);

    // 创建列表项并存储数据
    QListWidgetItem *item = new QListWidgetItem();
    item->setData(MsgTypeRole, 0);       // 0 = 聊天消息
    item->setData(SenderRole, sender);
    item->setData(ContentRole, content);
    item->setData(TimeRole, time);
    item->setData(IsMeRole, isMe);
    item->setFlags(item->flags() & ~Qt::ItemIsSelectable);  // 禁止选中

    m_chatList->addItem(item);
    m_chatList->scrollToBottom();  // 自动滚动到底部
}

/**
 * @brief 添加系统消息（用户上线/离线、连接状态等）
 *
 * 系统消息以居中灰色标签形式显示，
 * 与聊天气泡在视觉上有明显区分。
 *
 * @param message 系统消息内容
 */
void ChatWindow::onSystemMessage(const QString &message)
{
    QString time = QDateTime::currentDateTime().toString("hh:mm:ss");

    QListWidgetItem *item = new QListWidgetItem();
    item->setData(MsgTypeRole, 1);       // 1 = 系统消息
    item->setData(ContentRole, message);
    item->setData(TimeRole, time);
    item->setFlags(item->flags() & ~Qt::ItemIsSelectable);

    m_chatList->addItem(item);
    m_chatList->scrollToBottom();
}

/**
 * @brief 更新在线用户列表
 *
 * 服务器定期推送在线用户列表，客户端收到后更新显示。
 *
 * @param users 用户名列表
 */
void ChatWindow::onUserList(const QStringList &users)
{
    m_userList->clear();
    for (const QString &user : users)
        m_userList->addItem(user);
    m_userCountLabel->setText("在线用户 (" + QString::number(users.size()) + ")");
}

/**
 * @brief 添加错误消息
 *
 * 错误消息以居中红色标签形式显示，
 * 提示用户连接问题或其他异常。
 *
 * @param errorMsg 错误信息
 */
void ChatWindow::onError(const QString &errorMsg)
{
    QString time = QDateTime::currentDateTime().toString("hh:mm:ss");

    QListWidgetItem *item = new QListWidgetItem();
    item->setData(MsgTypeRole, 2);       // 2 = 错误消息
    item->setData(ContentRole, errorMsg);
    item->setData(TimeRole, time);
    item->setFlags(item->flags() & ~Qt::ItemIsSelectable);

    m_chatList->addItem(item);
    m_chatList->scrollToBottom();
}

/**
 * @brief 根据连接状态更新 UI
 *
 * 【已连接状态】
 * - 状态标签显示绿色「● 已连接」
 * - 按钮切换为「断开」
 * - 启用消息输入框和发送按钮
 * - 自动聚焦到输入框
 *
 * 【未连接状态】
 * - 状态标签显示灰色「● 未连接」
 * - 按钮切换为「连接」
 * - 禁用消息输入框和发送按钮
 *
 * @param connected 是否已连接
 */
void ChatWindow::updateConnectionUI(bool connected)
{
    if (connected) {
        // ===== 已连接状态 =====
        m_statusLabel->setText("● 已连接");
        m_statusLabel->setStyleSheet("color: #16A34A; font-weight: bold; font-size: 13px;");

        m_connectBtn->setText("断开");
        m_connectBtn->setObjectName("disconnectBtn");

        m_inputEdit->setEnabled(true);   // 允许输入
        m_sendBtn->setEnabled(true);     // 允许发送
        m_inputEdit->setFocus();         // 自动聚焦
    } else {
        // ===== 未连接状态 =====
        m_statusLabel->setText("● 未连接");
        m_statusLabel->setStyleSheet("color: #94A3B8; font-weight: bold; font-size: 13px;");

        m_connectBtn->setText("连接");
        m_connectBtn->setObjectName("connectBtn");

        m_inputEdit->setEnabled(false);  // 禁止输入
        m_sendBtn->setEnabled(false);    // 禁止发送
    }

    // 强制刷新按钮样式（objectName 改变后需要）
    m_connectBtn->style()->unpolish(m_connectBtn);
    m_connectBtn->style()->polish(m_connectBtn);
}
