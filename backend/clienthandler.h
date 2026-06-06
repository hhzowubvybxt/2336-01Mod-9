/**
 * @file clienthandler.h
 * @brief 客户端处理器 - 运行在子线程中处理单个客户端的消息收发
 * 
 * 使用 moveToThread 模式将此对象移至子线程，
 * QTcpSocket 在子线程的槽函数中创建，遵循线程亲和性规则。
 */

#ifndef CLIENTHANDLER_H
#define CLIENTHANDLER_H

#include <QObject>
#include <QTcpSocket>

class MessageBroadcaster;
class ClientRegistry;

class ClientHandler : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief 构造函数
     * @param socketDescriptor 套接字描述符（由主线程传入）
     * @param broadcaster 消息广播器指针
     * @param registry 客户端注册表指针
     */
    explicit ClientHandler(qintptr socketDescriptor,
                           MessageBroadcaster *broadcaster,
                           ClientRegistry *registry,
                           QObject *parent = nullptr);
    ~ClientHandler();

    /** 获取客户端标识 (IP:Port) */
    QString clientId() const;

    /** 获取用户名 */
    QString username() const;

public slots:
    /**
     * @brief 初始化套接字（在子线程中调用）
     * 遵循线程亲和性：QTcpSocket 必须在目标线程中创建
     */
    void initSocket();

    /**
     * @brief 发送消息给此客户端
     * @param message 消息内容
     */
    void sendMessage(const QString &message);

signals:
    /** 客户端已断开连接 */
    void disconnected(ClientHandler *handler);
    /** 日志输出 */
    void logMessage(const QString &msg);

private slots:
    /** 处理接收到的数据 */
    void onReadyRead();
    /** 处理客户端断开 */
    void onDisconnected();

private:
    /** 解析并处理协议消息 */
    void processMessage(const QString &rawMessage);
    /** 发送在线用户列表给所有客户端 */
    void broadcastUserList();

    qintptr m_socketDescriptor;         ///< 套接字描述符
    QTcpSocket *m_socket;               ///< TCP 套接字（子线程中创建）
    MessageBroadcaster *m_broadcaster;  ///< 消息广播器
    ClientRegistry *m_registry;         ///< 客户端注册表
    QString m_clientId;                 ///< 客户端标识 IP:Port
    QString m_username;                 ///< 用户名
    QByteArray m_buffer;                ///< 数据接收缓冲区
};

#endif // CLIENTHANDLER_H
