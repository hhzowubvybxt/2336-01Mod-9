/**
 * @file main.cpp
 * @brief 服务器端程序入口
 * 
 * 支持两种运行模式：
 * - GUI 模式（默认）：显示服务器控制窗口
 * - 无头模式（--headless 或无 DISPLAY 环境变量）：纯命令行运行，适用于 Docker
 */

#include <QCoreApplication>
#include <QApplication>
#include <QCommandLineParser>
#include <cstdlib>
#include "servermanager.h"
#include "servermainwindow.h"

int main(int argc, char *argv[])
{
    // 判断是否以无头模式运行
    bool headless = false;

    // 检查命令行参数中是否有 --headless
    for (int i = 1; i < argc; ++i) {
        if (QString(argv[i]) == "--headless") {
            headless = true;
            break;
        }
    }

    // 仅在 Linux 下检测 DISPLAY 环境变量，无桌面环境时自动切换无头模式
    // Windows 和 macOS 不依赖 DISPLAY，始终默认 GUI 模式
#ifdef Q_OS_LINUX
    if (!headless) {
        const char *display = std::getenv("DISPLAY");
        const char *wayland = std::getenv("WAYLAND_DISPLAY");
        if (!display && !wayland) {
            headless = true;
        }
    }
#endif

    if (headless) {
        // ===== 无头模式：使用 QCoreApplication，无 GUI 依赖 =====
        QCoreApplication app(argc, argv);
        app.setApplicationName("TCP Chat Server");
        app.setApplicationVersion("1.0.0");

        quint16 port = 8888;

        // 支持 --port 参数
        for (int i = 1; i < argc - 1; ++i) {
            if (QString(argv[i]) == "--port") {
                port = QString(argv[i + 1]).toUShort();
                break;
            }
        }

        // 连接日志输出到控制台
        QObject::connect(&ServerManager::instance(), &ServerManager::logMessage,
                         [](const QString &msg) {
                             qInfo().noquote() << msg;
                         });

        if (!ServerManager::instance().startServer(port)) {
            qCritical() << "服务器启动失败，端口:" << port;
            return 1;
        }

        qInfo() << "服务器以无头模式运行，端口:" << port;
        return app.exec();
    } else {
        // ===== GUI 模式：使用 QApplication，显示控制窗口 =====
        QApplication app(argc, argv);
        app.setApplicationName("TCP Chat Server");
        app.setApplicationVersion("1.0.0");

        ServerMainWindow window;
        window.show();

        return app.exec();
    }
}
