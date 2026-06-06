/**
 * @file messagebroadcaster.h
 * @brief 消息广播器 - 观察者模式 (Observer Pattern)
 * 
 * 【设计模式：观察者模式】
 * MessageBroadcaster 作为"主题(Subject)"，维护一组"观察者(Observer)"
 * 即所有已连接的 ClientHandler。当有新消息到达时，
 * 广播器通知所有观察者（客户端），实现消息的群发功能。
 */

#ifndef MESSAGEBROADCASTER_H
#define MESSAGEBROADCASTER_H

#include <QObject>
#include <QList>
#include <QMutex>

class ClientHandler;

class MessageBroadcaster : public QObject
{
    Q_OBJECT

public:
    explicit MessageBroadcaster(QObject *parent = nullptr);
    ~MessageBroadcaster();

    /**
     * @brief 注册观察者（添加客户端到广播列表）
     * @param handler 客户端处理对象
     */
    void registerObserver(ClientHandler *handler);

    /**
     * @brief 注销观察者（从广播列表移除客户端）
     * @param handler 客户端处理对象
     */
    void unregisterObserver(ClientHandler *handler);

    /**
     * @brief 广播消息给所有已注册的观察者
     * @param message 要广播的消息
     * @param sender 发送者（可为 nullptr 表示系统消息）
     */
    void broadcast(const QString &message, ClientHandler *sender = nullptr);

    /**
     * @brief 获取当前观察者数量
     */
    int observerCount() const;

signals:
    /** 日志输出 */
    void logMessage(const QString &msg);

private:
    QList<ClientHandler*> m_observers;  ///< 观察者列表
    mutable QMutex m_mutex;             ///< 线程安全互斥锁
};

#endif // MESSAGEBROADCASTER_H
