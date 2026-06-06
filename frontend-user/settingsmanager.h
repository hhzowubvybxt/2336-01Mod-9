/**
 * @file settingsmanager.h
 * @brief 设置管理器 - 使用 INI 文件保存配置
 * 
 * 负责读写客户端配置参数（服务器IP、端口、用户名等），
 * 使用 QSettings 以 INI 格式持久化存储。
 */

#ifndef SETTINGSMANAGER_H
#define SETTINGSMANAGER_H

#include <QObject>
#include <QSettings>

class SettingsManager : public QObject
{
    Q_OBJECT

public:
    explicit SettingsManager(QObject *parent = nullptr);
    ~SettingsManager();

    /** 获取服务器 IP 地址 */
    QString serverIp() const;
    /** 设置服务器 IP 地址 */
    void setServerIp(const QString &ip);

    /** 获取服务器端口 */
    quint16 serverPort() const;
    /** 设置服务器端口 */
    void setServerPort(quint16 port);

    /** 获取用户名 */
    QString username() const;
    /** 设置用户名 */
    void setUsername(const QString &name);

    /** 保存所有设置到 INI 文件 */
    void save();

private:
    QSettings *m_settings;  ///< QSettings 实例（INI 格式）
};

#endif // SETTINGSMANAGER_H
