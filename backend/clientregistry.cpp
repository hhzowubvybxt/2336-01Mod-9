/**
 * @file clientregistry.cpp
 * @brief 在线客户端注册表实现
 * 
 * 使用 QReadWriteLock 实现线程安全：
 * - 读操作（查询列表）使用读锁，允许并发读取
 * - 写操作（注册/注销）使用写锁，保证互斥
 */

#include "clientregistry.h"
#include <QDebug>

ClientRegistry::ClientRegistry(QObject *parent)
    : QObject(parent)
{
    qInfo() << "[ClientRegistry] 客户端注册表已创建";
}

ClientRegistry::~ClientRegistry()
{
    qInfo() << "[ClientRegistry] 客户端注册表已销毁";
}

/**
 * @brief 注册新客户端（写操作，使用写锁）
 */
void ClientRegistry::registerClient(const QString &id, const QString &username)
{
    QWriteLocker locker(&m_lock);
    m_clients.insert(id, username);
    qInfo() << "[ClientRegistry] 注册客户端:" << id << "用户名:" << username;
    locker.unlock();
    emit clientListChanged();
}

/**
 * @brief 注销客户端（写操作，使用写锁）
 */
void ClientRegistry::unregisterClient(const QString &id)
{
    QWriteLocker locker(&m_lock);
    QString username = m_clients.value(id, "未知");
    m_clients.remove(id);
    qInfo() << "[ClientRegistry] 注销客户端:" << id << "用户名:" << username;
    locker.unlock();
    emit clientListChanged();
}

/**
 * @brief 获取在线用户名列表（读操作，使用读锁）
 */
QStringList ClientRegistry::onlineUsernames() const
{
    QReadLocker locker(&m_lock);
    return m_clients.values();
}

QMap<QString, QString> ClientRegistry::allClients() const
{
    QReadLocker locker(&m_lock);
    return m_clients;
}

int ClientRegistry::count() const
{
    QReadLocker locker(&m_lock);
    return m_clients.size();
}

QString ClientRegistry::getUsername(const QString &id) const
{
    QReadLocker locker(&m_lock);
    return m_clients.value(id, "未知用户");
}
