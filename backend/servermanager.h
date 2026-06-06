/**
 * @file servermanager.h
 * @brief 服务器管理器 - 单例模式 (Singleton Pattern)
 * 
 * 【设计模式：单例模式】
 * 确保服务器实例在整个应用生命周期中唯一，
 * 提供全局访问点来管理服务器的启动、停止和状态查询。
 */

#ifndef SERVERMANAGER_H
#define SERVERMANAGER_H

#include <QObject>
#include <QMutex>

class ChatServer;

class ServerManager : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief 获取 ServerManager 单例实例
     * @return ServerManager 的唯一实例引用
     */
    static ServerManager& instance();

    // 禁止拷贝和赋值（单例模式要求）
    ServerManager(const ServerManager&) = delete;
    ServerManager& operator=(const ServerManager&) = delete;

    /**
     * @brief 启动服务器监听
     * @param port 监听端口号
     * @return 是否启动成功
     */
    bool startServer(quint16 port);

    /**
     * @brief 停止服务器监听
     */
    void stopServer();

    /**
     * @brief 查询服务器是否正在运行
     */
    bool isRunning() const;

    /**
     * @brief 获取内部 ChatServer 指针
     */
    ChatServer* chatServer() const;

signals:
    /** 服务器启动成功 */
    void serverStarted(quint16 port);
    /** 服务器已停止 */
    void serverStopped();
    /** 日志输出 */
    void logMessage(const QString &msg);

private:
    /** 私有构造函数（单例模式） */
    explicit ServerManager(QObject *parent = nullptr);
    ~ServerManager();

    ChatServer *m_chatServer;   ///< 聊天服务器实例
    bool m_running;             ///< 运行状态标志
};

#endif // SERVERMANAGER_H
