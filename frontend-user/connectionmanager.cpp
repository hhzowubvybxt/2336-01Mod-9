/**
 * @file connectionmanager.cpp
 * @brief 连接管理器实现
 * 
 * 封装 TCP 连接的完整生命周期：连接、认证、收发消息、断开。
 * 实现协议解析，将原始数据转换为结构化的信号。
 */

#include "connectionmanager.h"
#include <QDebug>

ConnectionManager::ConnectionManager(QObject *parent)
    : QObject(parent)
    , m_socket(new QTcpSocket(this))
    , m_state(Disconnected)
{
    // 连接 socket 信号
    connect(m_socket, &QTcpSocket::connected,
            this, &ConnectionManager::onConnected);
    connect(m_socket, &QTcpSocket::disconnected,
            this, &ConnectionManager::onDisconnected);
    connect(m_socket, &QTcpSocket::readyRead,
            this, &ConnectionManager::onReadyRead);
    connect(m_socket, &QAbstractSocket::errorOccurred,
            this, &ConnectionManager::onErrorOccurred);

    qInfo() << "[ConnectionManager] 连接管理器已创建";
}

ConnectionManager::~ConnectionManager()
{
    disconnectFromServer();
    qInfo() << "[ConnectionManager] 连接管理器已销毁";
}

/**
 * @brief 连接到服务器
 */
void ConnectionManager::connectToServer(const QString &ip, quint16 port,
                                         const QString &username)
{
    if (m_state != Disconnected) {
        emit errorOccurred("请先断开当前连接");
        return;
    }

    // 校验参数
    if (ip.isEmpty()) {
        emit errorOccurred("服务器 IP 不能为空");
        return;
    }
    if (username.isEmpty()) {
        emit errorOccurred("用户名不能为空");
        return;
    }

    // 确保 socket 完全重置（修复断开后无法重连的问题）
    m_socket->abort();

    m_username = username;
    m_state = Connecting;
    emit stateChanged(m_state);

    m_buffer.clear();
    m_socket->connectToHost(ip, port);

    qInfo() << "[ConnectionManager] 正在连接:" << ip << ":" << port
            << "用户:" << username;
}

/**
 * @brief 断开连接
 */
void ConnectionManager::disconnectFromServer()
{
    if (m_state == Disconnected) return;

    m_state = Disconnected;           // 先设状态，防止 abort 触发的信号误处理
    emit stateChanged(m_state);
    emit systemMessageReceived("已断开连接");

    m_socket->abort();                // abort 可能触发 errorOccurred/disconnected，
                                      // 但 m_state 已经是 Disconnected，会被跳过
}

/**
 * @brief 发送聊天消息
 */
void ConnectionManager::sendChatMessage(const QString &message)
{
    if (m_state != Connected) {
        emit errorOccurred("未连接到服务器");
        return;
    }

    if (message.trimmed().isEmpty()) return;

    // 按协议格式发送: MSG|内容
    QString data = "MSG|" + message + "\n";
    m_socket->write(data.toUtf8());
    m_socket->flush();

    qInfo() << "[ConnectionManager] 发送消息:" << message;
}

ConnectionManager::ConnectionState ConnectionManager::state() const
{
    return m_state;
}

/**
 * @brief 连接成功回调
 * 发送 LOGIN 消息进行认证
 */
void ConnectionManager::onConnected()
{
    m_state = Connected;
    emit stateChanged(m_state);

    // 发送登录消息: LOGIN|用户名
    QString loginMsg = "LOGIN|" + m_username + "\n";
    m_socket->write(loginMsg.toUtf8());
    m_socket->flush();

    emit systemMessageReceived("已连接到服务器");
    qInfo() << "[ConnectionManager] 连接成功，已发送登录消息";
}

/**
 * @brief 断开连接回调
 */
void ConnectionManager::onDisconnected()
{
    if (m_state == Disconnected) return;  // 避免重复触发
    m_state = Disconnected;
    emit stateChanged(m_state);
    emit systemMessageReceived("已断开连接");
    qInfo() << "[ConnectionManager] 连接已断开";
}

/**
 * @brief 接收数据回调
 * 使用缓冲区处理粘包/拆包
 */
void ConnectionManager::onReadyRead()
{
    m_buffer.append(m_socket->readAll());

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
 * @brief 解析服务器消息
 * 协议格式: TYPE|PAYLOAD
 */
void ConnectionManager::processMessage(const QString &rawMessage)
{
    QStringList parts = rawMessage.split("|");
    if (parts.isEmpty()) return;

    QString type = parts[0].toUpper();

    if (type == "MSG" && parts.size() >= 3) {
        // 聊天消息: MSG|用户名|内容
        QString sender = parts[1];
        QString content = parts.mid(2).join("|");
        QString formatted = "[" + sender + "] " + content;
        emit chatMessageReceived(formatted);

    } else if (type == "SYSTEM" && parts.size() >= 2) {
        // 系统消息: SYSTEM|内容
        QString content = parts.mid(1).join("|");
        emit systemMessageReceived(content);

    } else if (type == "USERLIST" && parts.size() >= 2) {
        // 用户列表: USERLIST|user1,user2,...
        QStringList users = parts[1].split(",", Qt::SkipEmptyParts);
        emit userListReceived(users);

    } else {
        qWarning() << "[ConnectionManager] 未知消息:" << rawMessage;
    }
}

/**
 * @brief 网络错误回调
 * 区分连接失败和主动断开，只在非主动断开时显示错误
 */
void ConnectionManager::onErrorOccurred(QAbstractSocket::SocketError socketError)
{
    // 主动断开时 m_state 已经是 Disconnected，忽略 abort 触发的错误
    if (m_state == Disconnected) return;

    QString errorMsg = m_socket->errorString();

    // 根据错误类型生成友好提示
    QString friendlyMsg;
    switch (socketError) {
    case QAbstractSocket::ConnectionRefusedError:
        friendlyMsg = "连接被拒绝，请检查服务器是否已启动";
        break;
    case QAbstractSocket::HostNotFoundError:
        friendlyMsg = "找不到服务器，请检查 IP 地址是否正确";
        break;
    case QAbstractSocket::SocketTimeoutError:
        friendlyMsg = "连接超时，请检查网络或服务器状态";
        break;
    case QAbstractSocket::RemoteHostClosedError:
        friendlyMsg = "服务器断开了连接";
        break;
    case QAbstractSocket::NetworkError:
        friendlyMsg = "网络错误: " + errorMsg;
        break;
    default:
        friendlyMsg = "连接错误: " + errorMsg;
        break;
    }

    m_state = Disconnected;
    emit stateChanged(m_state);
    emit errorOccurred(friendlyMsg);
    qWarning() << "[ConnectionManager] 错误:" << errorMsg;
}
