/**
 * @file clienthandlerfactory.h
 * @brief 客户端处理器工厂 - 工厂模式 (Factory Pattern)
 * 
 * 【设计模式：工厂模式】
 * 封装 ClientHandler 和 QThread 的创建逻辑，
 * 将对象创建与使用解耦。工厂负责：
 * 1. 创建 ClientHandler 实例
 * 2. 创建 QThread 子线程
 * 3. 将 ClientHandler 移至子线程 (moveToThread)
 * 4. 建立必要的信号槽连接
 * 5. 启动线程并初始化 Socket
 */

#ifndef CLIENTHANDLERFACTORY_H
#define CLIENTHANDLERFACTORY_H

#include <QObject>

class ClientHandler;
class MessageBroadcaster;
class ClientRegistry;

class ClientHandlerFactory : public QObject
{
    Q_OBJECT

public:
    explicit ClientHandlerFactory(MessageBroadcaster *broadcaster,
                                  ClientRegistry *registry,
                                  QObject *parent = nullptr);
    ~ClientHandlerFactory();

    /**
     * @brief 工厂方法：创建客户端处理器并启动子线程
     * @param socketDescriptor 新连接的套接字描述符
     * @return 创建的 ClientHandler 指针
     * 
     * 【工厂模式核心方法】
     * 封装了复杂的对象创建和线程初始化流程
     */
    ClientHandler* createHandler(qintptr socketDescriptor);

signals:
    /** 日志输出 */
    void logMessage(const QString &msg);

private:
    MessageBroadcaster *m_broadcaster;  ///< 消息广播器
    ClientRegistry *m_registry;         ///< 客户端注册表
};

#endif // CLIENTHANDLERFACTORY_H
