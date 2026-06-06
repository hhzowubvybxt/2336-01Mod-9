/**
 * @file clienthandler.cpp
 * @brief 客户端处理器实现
 * 
 * 核心要点：
 * 1. QTcpSocket 在 initSocket() 中创建，该方法在子线程中被调用
 * 2. 所有 socket 操作都在子线程中执行，遵循线程亲和性
 * 3. 通过信号槽与主线程通信，使用 QueuedConnection
 */

#include "clienthandler.h"
#include "messagebroadcaster.h"
#include "clientregistry.h"
#include <QDebug>
#include <QThread>

ClientHandler::ClientHandler(qintptr socketDescriptor,
                             MessageBroadcaster *broadcaster,
                             ClientRegistry *registry,
                             QObject *parent)
    : QObject(parent)
    , m_socketDescriptor(socketDescriptor)
    , m_socket(nullptr)
    , m_broadcaster(broadcaster)
    , m_registry(registry)
    , m_username("未命名")
{
    qInfo() << "[ClientHandler] 处理器已创建，描述符:" << socketDescriptor;
}

ClientHandler::~ClientHandler()
{
    qInfo() << "[ClientHandler] 处理器已销毁:" << m_clientId;
}

QString ClientHandler::clientId() const
{
    return m_clientId;
}

QString ClientHandler::username() const
{
    return m_username;
}

/**
 * @brief 在子线程中初始化套接字
 * 
 * 【关键】QTcpSocket 必须在其所属线程中创建和使用。
 * 此方法通过 QueuedConnection 在子线程启动后被调用。
 */
void ClientHandler::initSocket()
{
    // 在子线程中创建 socket（线程亲和性要求）
    m_socket = new QTcpSocket(this);

    if (!m_socket->setSocketDescriptor(m_socketDescriptor)) {
        emit logMessage("[错误] 无法设置套接字描述符");
        qWarning() << "[ClientHandler] setSocketDescriptor 失败";
        return;
    }

    // 记录客户端标识
    m_clientId = m_socket->peerAddress().toString() + ":"
                 + QString::number(m_socket->peerPort());

    // 连接信号槽（同线程，DirectConnection）
    connect(m_socket, &QTcpSocket::readyRead,
            this, &ClientHandler::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected,
            this, &ClientHandler::onDisconnected);

    emit logMessage("[连接] 新客户端连接: " + m_clientId);
    qInfo() << "[ClientHandler] Socket 初始化完成:" << m_clientId
            << "线程:" << QThread::currentThread();
}

/**
 * @brief 发送消息给此客户端
 */
void ClientHandler::sendMessage(const QString &message)
{
    if (m_socket && m_socket->state() == QAbstractSocket::ConnectedState) {
        QByteArray data = message.toUtf8() + "\n";
        m_socket->write(data);
        m_socket->flush();
    }
}

/**
 * @brief 处理接收到的数据
 * 使用换行符分割消息，支持粘包处理
 */
void ClientHandler::onReadyRead()
{
    m_buffer.append(m_socket->readAll());

    // 按换行符分割消息（处理粘包）
    while (m_buffer.contains('\n')) {
        int idx = m_buffer.indexOf('\n');
        QByteArray line = m_buffer.left(idx).trimmed();
        m_buffer.remove(0, idx + 1);

        if (!line.isEmpty()) {
            processMessage(QString::fromUtf8(line));
        }
    }
}

/**
 * @brief 解析协议消息并执行对应操作
 * 协议格式: TYPE|PAYLOAD
 */
void ClientHandler::processMessage(const QString &rawMessage)
{
    QStringList parts = rawMessage.split("|");
    if (parts.isEmpty()) return;

    QString type = parts[0].toUpper();

    if (type == "LOGIN" && parts.size() >= 2) {
        // 处理登录消息
        m_username = parts[1].trimmed();
        if (m_username.isEmpty()) {
            m_username = "匿名用户";
        }

        // 注册到客户端列表
        m_registry->registerClient(m_clientId, m_username);

        // 注册为广播观察者
        m_broadcaster->registerObserver(this);

        // 广播系统消息：用户上线
        QString sysMsg = "SYSTEM|[" + m_username + "] 加入了聊天室";
        m_broadcaster->broadcast(sysMsg, this);

        // 广播更新后的用户列表
        broadcastUserList();

        emit logMessage("[登录] " + m_username + " (" + m_clientId + ")");
        qInfo() << "[ClientHandler] 用户登录:" << m_username << m_clientId;

    } else if (type == "MSG" && parts.size() >= 2) {
        // 处理聊天消息
        QString content = parts.mid(1).join("|"); // 消息内容可能包含 |
        QString broadcastMsg = "MSG|" + m_username + "|" + content;
        m_broadcaster->broadcast(broadcastMsg, this);
        qInfo() << "[ClientHandler] 消息:" << m_username << "->" << content;

    } else {
        qWarning() << "[ClientHandler] 未知消息类型:" << rawMessage;
    }
}

/**
 * @brief 广播在线用户列表给所有客户端
 */
void ClientHandler::broadcastUserList()
{
    QStringList users = m_registry->onlineUsernames();
    QString userListMsg = "USERLIST|" + users.join(",");
    m_broadcaster->broadcast(userListMsg);
}

/**
 * @brief 处理客户端断开连接
 * 清理资源并通知其他客户端
 */
void ClientHandler::onDisconnected()
{
    emit logMessage("[断开] " + m_username + " (" + m_clientId + ") 已断开");
    qInfo() << "[ClientHandler] 客户端断开:" << m_username << m_clientId;

    // 从广播列表注销
    m_broadcaster->unregisterObserver(this);

    // 从客户端注册表移除
    m_registry->unregisterClient(m_clientId);

    // 广播系统消息：用户离线
    QString sysMsg = "SYSTEM|[" + m_username + "] 离开了聊天室";
    m_broadcaster->broadcast(sysMsg);

    // 广播更新后的用户列表
    broadcastUserList();

    // 通知上层进行清理
    emit disconnected(this);
}
