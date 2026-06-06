/**
 * @file messagebroadcaster.cpp
 * @brief 消息广播器实现 - 观察者模式 (Observer Pattern)
 * 
 * 【设计模式：观察者模式】
 * 当收到消息时，遍历所有已注册的观察者并逐一通知。
 * 使用 QMutex 保证观察者列表的线程安全访问。
 */

#include "messagebroadcaster.h"
#include "clienthandler.h"
#include <QDebug>

MessageBroadcaster::MessageBroadcaster(QObject *parent)
    : QObject(parent)
{
    qInfo() << "[MessageBroadcaster] 广播器已创建";
}

MessageBroadcaster::~MessageBroadcaster()
{
    qInfo() << "[MessageBroadcaster] 广播器已销毁";
}

/**
 * @brief 注册观察者 - 将客户端加入广播列表
 * 线程安全操作，使用 QMutexLocker 自动加解锁
 */
void MessageBroadcaster::registerObserver(ClientHandler *handler)
{
    QMutexLocker locker(&m_mutex);
    if (!m_observers.contains(handler)) {
        m_observers.append(handler);
        qInfo() << "[MessageBroadcaster] 注册观察者，当前数量:" << m_observers.size();
    }
}

/**
 * @brief 注销观察者 - 将客户端从广播列表移除
 */
void MessageBroadcaster::unregisterObserver(ClientHandler *handler)
{
    QMutexLocker locker(&m_mutex);
    m_observers.removeAll(handler);
    qInfo() << "[MessageBroadcaster] 注销观察者，当前数量:" << m_observers.size();
}

/**
 * @brief 广播消息给所有观察者
 * 遍历观察者列表，通过信号槽机制跨线程发送消息
 */
void MessageBroadcaster::broadcast(const QString &message, ClientHandler *sender)
{
    QMutexLocker locker(&m_mutex);
    for (ClientHandler *handler : m_observers) {
        // 通过信号槽跨线程安全地发送消息
        QMetaObject::invokeMethod(handler, "sendMessage",
                                  Qt::QueuedConnection,
                                  Q_ARG(QString, message));
    }
    Q_UNUSED(sender)
    emit logMessage("[广播] " + message);
}

int MessageBroadcaster::observerCount() const
{
    QMutexLocker locker(&m_mutex);
    return m_observers.size();
}
