/**
 * @file clienthandlerfactory.cpp
 * @brief 客户端处理器工厂实现 - 工厂模式 (Factory Pattern)
 */

#include "clienthandlerfactory.h"
#include "clienthandler.h"
#include "messagebroadcaster.h"
#include "clientregistry.h"
#include <QThread>
#include <QDebug>

ClientHandlerFactory::ClientHandlerFactory(MessageBroadcaster *broadcaster,
                                           ClientRegistry *registry,
                                           QObject *parent)
    : QObject(parent)
    , m_broadcaster(broadcaster)
    , m_registry(registry)
{
    qInfo() << "[ClientHandlerFactory] 工厂已创建";
}

ClientHandlerFactory::~ClientHandlerFactory()
{
    qInfo() << "[ClientHandlerFactory] 工厂已销毁";
}

/**
 * @brief 【工厂模式】创建 ClientHandler 并配置子线程
 * 
 * 创建流程：
 * 1. new ClientHandler（不指定 parent，因为要 moveToThread）
 * 2. new QThread
 * 3. handler->moveToThread(thread)
 * 4. 连接 thread::started -> handler::initSocket（在子线程中初始化 socket）
 * 5. 连接清理信号：断开时自动销毁 handler 和 thread
 * 6. thread->start() 启动子线程
 */
ClientHandler* ClientHandlerFactory::createHandler(qintptr socketDescriptor)
{
    // 步骤1: 创建处理器（无 parent，moveToThread 要求）
    ClientHandler *handler = new ClientHandler(socketDescriptor,
                                                m_broadcaster,
                                                m_registry);

    // 步骤2: 创建子线程
    QThread *thread = new QThread();

    // 步骤3: 将处理器移至子线程
    handler->moveToThread(thread);

    // 步骤4: 线程启动后，在子线程中初始化 socket
    // 使用 QueuedConnection 确保 initSocket 在子线程中执行
    connect(thread, &QThread::started,
            handler, &ClientHandler::initSocket);

    // 步骤5: 清理链 - 断开连接时依次清理
    // handler 断开 -> 退出线程事件循环
    connect(handler, &ClientHandler::disconnected,
            thread, &QThread::quit);
    // 线程结束 -> 删除 handler
    connect(thread, &QThread::finished,
            handler, &QObject::deleteLater);
    // 线程结束 -> 删除 thread 自身
    connect(thread, &QThread::finished,
            thread, &QObject::deleteLater);

    // 转发日志信号
    connect(handler, &ClientHandler::logMessage,
            this, &ClientHandlerFactory::logMessage);

    // 步骤6: 启动子线程
    thread->start();

    emit logMessage("[工厂] 已创建客户端处理线程，描述符: "
                    + QString::number(socketDescriptor));
    qInfo() << "[ClientHandlerFactory] 创建处理器，描述符:" << socketDescriptor;

    return handler;
}
