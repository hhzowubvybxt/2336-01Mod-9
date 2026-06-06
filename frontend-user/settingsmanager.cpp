/**
 * @file settingsmanager.cpp
 * @brief 设置管理器实现
 * 
 * 使用 QSettings 的 IniFormat 将配置保存为 .ini 文件。
 * 配置文件路径：应用程序同目录下的 config.ini
 */

#include "settingsmanager.h"
#include <QCoreApplication>
#include <QDebug>

SettingsManager::SettingsManager(QObject *parent)
    : QObject(parent)
{
    // 在应用程序目录下创建 config.ini
    QString iniPath = QCoreApplication::applicationDirPath() + "/config.ini";
    m_settings = new QSettings(iniPath, QSettings::IniFormat, this);
    // Qt6 默认使用 UTF-8 编码，无需手动设置 IniCodec

    qInfo() << "[SettingsManager] 配置文件路径:" << iniPath;
}

SettingsManager::~SettingsManager()
{
    save();
    qInfo() << "[SettingsManager] 设置已保存并销毁";
}

QString SettingsManager::serverIp() const
{
    return m_settings->value("Server/IP", "127.0.0.1").toString();
}

void SettingsManager::setServerIp(const QString &ip)
{
    m_settings->setValue("Server/IP", ip);
}

quint16 SettingsManager::serverPort() const
{
    return static_cast<quint16>(m_settings->value("Server/Port", 8888).toUInt());
}

void SettingsManager::setServerPort(quint16 port)
{
    m_settings->setValue("Server/Port", port);
}

QString SettingsManager::username() const
{
    return m_settings->value("User/Username", "").toString();
}

void SettingsManager::setUsername(const QString &name)
{
    m_settings->setValue("User/Username", name);
}

/**
 * @brief 立即将所有设置写入 INI 文件
 */
void SettingsManager::save()
{
    m_settings->sync();
    qInfo() << "[SettingsManager] 配置已同步到磁盘";
}
