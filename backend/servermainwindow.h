/**
 * @file servermainwindow.h
 * @brief 服务器端主窗口 UI - 现代 Dashboard 风格（无边框 + 自定义标题栏）
 */

#ifndef SERVERMAINWINDOW_H
#define SERVERMAINWINDOW_H

#include <QWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QTextEdit>
#include <QListWidget>
#include <QLabel>
#include <QTimer>
#include <QPoint>

class ServerMainWindow : public QWidget
{
    Q_OBJECT

public:
    explicit ServerMainWindow(QWidget *parent = nullptr);
    ~ServerMainWindow();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private slots:
    void onToggleServer();
    void appendLog(const QString &msg);
    void refreshClientList();

private:
    void setupUI();
    void setupConnections();
    void updateButtonState(bool running);

    // 标题栏
    QWidget *m_titleBar;
    QPoint m_dragPos;
    bool m_dragging;

    // 侧边栏控件
    QLineEdit *m_portEdit;
    QPushButton *m_toggleBtn;
    QLabel *m_statusLabel;
    QLabel *m_onlineCountLabel;
    QListWidget *m_clientList;

    // 主内容区控件
    QLabel *m_statusBadge;
    QLabel *m_portStatValue;
    QLabel *m_onlineStatValue;
    QLabel *m_uptimeStatValue;
    QLabel *m_msgStatValue;
    QTextEdit *m_logArea;

    QTimer *m_refreshTimer;
    int m_logCount;
};

#endif // SERVERMAINWINDOW_H
