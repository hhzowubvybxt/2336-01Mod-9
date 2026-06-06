/**
 * @file chatserver.h
 * @brief TCP 聊天服务器 - 封装 QTcpServer
 * 
 * 重写 incomingConnection() 处理新连接，
 * 通过 ClientHandlerFactory 创建子线程处理器。
 */

#ifndef CHATSERVER_H
#define CHATSERVER_H

#include <QTcpServer>
#include <QList>

class ClientHandlerFactory;
class MessageBroadcaster;
class ClientRegistry;
class ClientHandler;

class ChatServer : public QTcpServer
{
    Q_OBJECT

public:
    explicit ChatServer(QObject *parent = nullptr);
    ~ChatServer();

    /**
     * @brief 开始监听指定端口
     * @param port 端口号
     * @return 是否成功
     */
    bool startListening(quint16 port);

    /**
     * @brief 停止监听并断开所有客户端
     */
    void stopListening();

    /** 获取消息广播器 */
    MessageBroadcaster* broadcaster() const;

    /** 获取客户端注册表 */
    ClientRegistry* registry() const;

signals:
    /** 日志输出 */
    void logMessage(const QString &msg);

protected:
    /**
     * @brief 重写：处理新的客户端连接
     * @param socketDescriptor 新连接的套接字描述符
     */
    void incomingConnection(qintptr socketDescriptor) override;

private slots:
    /** 处理客户端断开连接的清理工作 */
    void onClientDisconnected(ClientHandler *handler);

private:
    MessageBroadcaster *m_broadcaster;      ///< 消息广播器（观察者模式）
    ClientRegistry *m_registry;             ///< 客户端注册表
    ClientHandlerFactory *m_factory;        ///< 处理器工厂（工厂模式）
    QList<ClientHandler*> m_handlers;       ///< 活跃的客户端处理器列表
};

#endif // CHATSERVER_H
