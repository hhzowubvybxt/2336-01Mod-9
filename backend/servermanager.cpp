/**
 * @file servermanager.cpp
 * @brief 服务器管理器实现 - 单例模式 (Singleton Pattern)
 */

#include "servermanager.h"
#include "chatserver.h"
#include <QDebug>

// ============================================================
// 【设计模式：单例模式】- 使用局部静态变量实现线程安全的懒汉式单例
// ============================================================

ServerManager& ServerManager::instance()
{
    static ServerManager inst;
    return inst;
}

ServerManager::ServerManager(QObject *parent)
    : QObject(parent)
    , m_chatServer(nullptr)
    , m_running(false)
{
    qInfo() << "[ServerManager] 单例实例已创建";
}

ServerManager::~ServerManager()
{
    stopServer();
    qInfo() << "[ServerManager] 单例实例已销毁";
}

/**
 * @brief 启动服务器
 * 创建 ChatServer 并开始监听指定端口
 */
bool ServerManager::startServer(quint16 port)
{
    if (m_running) {
        emit logMessage("[警告] 服务器已在运行中，请先停止再重新启动");
        return false;
    }

    // 创建聊天服务器实例
    m_chatServer = new ChatServer(this);

    // 转发日志信号
    connect(m_chatServer, &ChatServer::logMessage,
            this, &ServerManager::logMessage);

    if (!m_chatServer->startListening(port)) {
        emit logMessage("[错误] 服务器启动失败，端口可能被占用: " + QString::number(port));
        delete m_chatServer;
        m_chatServer = nullptr;
        return false;
    }

    m_running = true;
    emit serverStarted(port);
    emit logMessage("[信息] 服务器已启动，监听端口: " + QString::number(port));
    qInfo() << "[ServerManager] 服务器启动成功，端口:" << port;
    return true;
}

/**
 * @brief 停止服务器
 * 关闭所有连接并释放资源
 */
void ServerManager::stopServer()
{
    if (!m_running || !m_chatServer) {
        return;
    }

    m_chatServer->stopListening();
    delete m_chatServer;
    m_chatServer = nullptr;
    m_running = false;

    emit serverStopped();
    emit logMessage("[信息] 服务器已停止");
    qInfo() << "[ServerManager] 服务器已停止";
}

bool ServerManager::isRunning() const
{
    return m_running;
}

ChatServer* ServerManager::chatServer() const
{
    return m_chatServer;
}
