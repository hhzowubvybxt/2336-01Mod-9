/**
 * @file connectionmanager.h
 * @brief 连接管理器 - 封装 QTcpSocket 的连接/断开/收发逻辑
 */

#ifndef CONNECTIONMANAGER_H
#define CONNECTIONMANAGER_H

#include <QObject>
#include <QTcpSocket>

class ConnectionManager : public QObject
{
    Q_OBJECT

public:
    /** 连接状态枚举 */
    enum ConnectionState {
        Disconnected,   ///< 已断开
        Connecting,     ///< 连接中
        Connected       ///< 已连接
    };
    Q_ENUM(ConnectionState)

    explicit ConnectionManager(QObject *parent = nullptr);
    ~ConnectionManager();

    /**
     * @brief 连接到服务器
     * @param ip 服务器 IP
     * @param port 服务器端口
     * @param username 用户名
     */
    void connectToServer(const QString &ip, quint16 port, const QString &username);

    /** 断开连接 */
    void disconnectFromServer();

    /** 发送聊天消息 */
    void sendChatMessage(const QString &message);

    /** 获取当前连接状态 */
    ConnectionState state() const;

signals:
    /** 连接状态变化 */
    void stateChanged(ConnectionState newState);
    /** 收到聊天消息 (格式: [用户名] 内容) */
    void chatMessageReceived(const QString &formattedMessage);
    /** 收到系统消息 */
    void systemMessageReceived(const QString &message);
    /** 收到在线用户列表 */
    void userListReceived(const QStringList &users);
    /** 错误信息 */
    void errorOccurred(const QString &errorMsg);

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void onErrorOccurred(QAbstractSocket::SocketError socketError);

private:
    /** 解析服务器消息 */
    void processMessage(const QString &rawMessage);

    QTcpSocket *m_socket;           ///< TCP 套接字
    ConnectionState m_state;        ///< 当前连接状态
    QString m_username;             ///< 用户名
    QByteArray m_buffer;            ///< 接收缓冲区
};

#endif // CONNECTIONMANAGER_H
