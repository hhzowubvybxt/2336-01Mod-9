/**
 * @file chatserver.cpp
 * @brief TCP 聊天服务器实现
 */

#include "chatserver.h"
#include "clienthandlerfactory.h"
#include "messagebroadcaster.h"
#include "clientregistry.h"
#include "clienthandler.h"
#include <QDebug>

ChatServer::ChatServer(QObject *parent)
    : QTcpServer(parent)
    , m_broadcaster(new MessageBroadcaster(this))
    , m_registry(new ClientRegistry(this))
    , m_factory(new ClientHandlerFactory(m_broadcaster, m_registry, this))
{
    // 转发子组件的日志信号
    connect(m_broadcaster, &MessageBroadcaster::logMessage,
            this, &ChatServer::logMessage);
    connect(m_factory, &ClientHandlerFactory::logMessage,
            this, &ChatServer::logMessage);

    qInfo() << "[ChatServer] 服务器实例已创建";
}

ChatServer::~ChatServer()
{
    stopListening();
    qInfo() << "[ChatServer] 服务器实例已销毁";
}

/**
 * @brief 开始监听
 */
bool ChatServer::startListening(quint16 port)
{
    if (!listen(QHostAddress::Any, port)) {
        qWarning() << "[ChatServer] 监听失败:" << errorString();
        return false;
    }
    emit logMessage("[服务器] 开始监听端口: " + QString::number(port));
    qInfo() << "[ChatServer] 监听端口:" << port;
    return true;
}

/**
 * @brief 停止监听并清理所有连接
 */
void ChatServer::stopListening()
{
    if (isListening()) {
        close();
    }
    // 清空处理器列表（线程会自动清理）
    m_handlers.clear();
    emit logMessage("[服务器] 已停止监听");
    qInfo() << "[ChatServer] 停止监听";
}

MessageBroadcaster* ChatServer::broadcaster() const
{
    return m_broadcaster;
}

ClientRegistry* ChatServer::registry() const
{
    return m_registry;
}

/**
 * @brief 处理新的客户端连接
 * 
 * 由 QTcpServer 在主线程中调用。
 * 通过工厂模式创建 ClientHandler 并移至子线程。
 */
void ChatServer::incomingConnection(qintptr socketDescriptor)
{
    emit logMessage("[服务器] 新连接到来，描述符: " + QString::number(socketDescriptor));
    qInfo() << "[ChatServer] 新连接，描述符:" << socketDescriptor;

    // 使用工厂创建处理器（内部完成 moveToThread）
    ClientHandler *handler = m_factory->createHandler(socketDescriptor);

    // 连接断开信号，用于清理
    connect(handler, &ClientHandler::disconnected,
            this, &ChatServer::onClientDisconnected,
            Qt::QueuedConnection);

    // 转发处理器日志
    connect(handler, &ClientHandler::logMessage,
            this, &ChatServer::logMessage,
            Qt::QueuedConnection);

    m_handlers.append(handler);
}

/**
 * @brief 客户端断开后的清理
 */
void ChatServer::onClientDisconnected(ClientHandler *handler)
{
    m_handlers.removeAll(handler);
    emit logMessage("[服务器] 客户端已清理，当前连接数: "
                    + QString::number(m_handlers.size()));
    qInfo() << "[ChatServer] 清理客户端，剩余:" << m_handlers.size();
}
