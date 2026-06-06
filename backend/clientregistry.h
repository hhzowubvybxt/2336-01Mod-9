/**
 * @file clientregistry.h
 * @brief 在线客户端注册表 - 线程安全的客户端列表管理
 * 
 * 使用 QReadWriteLock 实现读写分离的线程安全访问，
 * 多个线程可同时读取客户端列表，写操作互斥。
 */

#ifndef CLIENTREGISTRY_H
#define CLIENTREGISTRY_H

#include <QObject>
#include <QMap>
#include <QReadWriteLock>
#include <QStringList>

class ClientRegistry : public QObject
{
    Q_OBJECT

public:
    explicit ClientRegistry(QObject *parent = nullptr);
    ~ClientRegistry();

    /**
     * @brief 注册客户端
     * @param id 客户端唯一标识（IP:Port）
     * @param username 用户名
     */
    void registerClient(const QString &id, const QString &username);

    /**
     * @brief 注销客户端
     * @param id 客户端唯一标识
     */
    void unregisterClient(const QString &id);

    /**
     * @brief 获取所有在线用户名列表
     */
    QStringList onlineUsernames() const;

    /**
     * @brief 获取所有在线客户端信息（ID -> 用户名）
     */
    QMap<QString, QString> allClients() const;

    /**
     * @brief 获取在线客户端数量
     */
    int count() const;

    /**
     * @brief 根据ID获取用户名
     */
    QString getUsername(const QString &id) const;

signals:
    /** 客户端列表发生变化 */
    void clientListChanged();

private:
    QMap<QString, QString> m_clients;       ///< 客户端映射表 (ID -> 用户名)
    mutable QReadWriteLock m_lock;          ///< 读写锁，保证线程安全
};

#endif // CLIENTREGISTRY_H
