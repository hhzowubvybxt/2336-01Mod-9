/**
 * @file chatwindow.h
 * @brief 聊天客户端主窗口 - 不规则窗体设计
 * 
 * 使用 FramelessWindowHint + 透明背景 + QPainterPath 实现
 * 圆角不规则窗体，配合自定义标题栏实现拖拽移动。
 */

#ifndef CHATWINDOW_H
#define CHATWINDOW_H

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QListWidget>
#include <QLabel>

#include "connectionmanager.h"

class SettingsManager;
class TitleBar;

class ChatWindow : public QWidget
{
    Q_OBJECT

public:
    explicit ChatWindow(QWidget *parent = nullptr);
    ~ChatWindow();

protected:
    /**
     * @brief 重写绘制事件 - 绘制圆角不规则窗体
     * 使用 QPainterPath 绘制圆角矩形背景和阴影
     */
    void paintEvent(QPaintEvent *event) override;

private slots:
    /** 连接/断开服务器 */
    void onToggleConnection();
    /** 发送消息 */
    void onSendMessage();
    /** 打开设置对话框 */
    void onOpenSettings();
    /** 连接状态变化回调 */
    void onStateChanged(ConnectionManager::ConnectionState newState);
    /** 收到聊天消息 */
    void onChatMessage(const QString &message);
    /** 收到系统消息 */
    void onSystemMessage(const QString &message);
    /** 收到用户列表 */
    void onUserList(const QStringList &users);
    /** 错误回调 */
    void onError(const QString &errorMsg);

private:
    /** 初始化 UI */
    void setupUI();
    /** 连接信号槽 */
    void setupConnections();
    /** 更新连接按钮状态 */
    void updateConnectionUI(bool connected);

    // 核心组件
    ConnectionManager *m_connManager;   ///< 连接管理器
    SettingsManager *m_settings;        ///< 设置管理器
    TitleBar *m_titleBar;               ///< 自定义标题栏

    // UI 控件
    QListWidget *m_chatList;            ///< 聊天消息气泡列表
    QLineEdit *m_inputEdit;             ///< 消息输入框
    QPushButton *m_sendBtn;             ///< 发送按钮
    QPushButton *m_connectBtn;          ///< 连接/断开按钮
    QPushButton *m_settingsBtn;         ///< 设置按钮
    QListWidget *m_userList;            ///< 在线用户列表
    QLabel *m_statusLabel;              ///< 连接状态标签
    QLabel *m_userCountLabel;           ///< 在线人数标签
};

#endif // CHATWINDOW_H
