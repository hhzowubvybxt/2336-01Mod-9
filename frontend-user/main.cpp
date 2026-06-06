/**
 * @file main.cpp
 * @brief 客户端程序入口
 * 
 * 初始化 Qt 应用并启动聊天客户端主窗口（不规则窗体）。
 */

#include <QApplication>
#include "chatwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("TCP Chat Client");
    app.setApplicationVersion("1.0.0");

    ChatWindow window;
    window.show();

    return app.exec();
}
