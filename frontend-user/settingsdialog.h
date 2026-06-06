/**
 * @file settingsdialog.h
 * @brief 设置对话框 - 配置服务器IP、端口等参数
 */

#ifndef SETTINGSDIALOG_H
#define SETTINGSDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QPushButton>

class SettingsManager;

class SettingsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SettingsDialog(SettingsManager *settings, QWidget *parent = nullptr);
    ~SettingsDialog();

private slots:
    /** 保存设置并关闭 */
    void onSave();

private:
    void setupUI();

    SettingsManager *m_settings;    ///< 设置管理器
    QLineEdit *m_ipEdit;            ///< IP 输入框
    QLineEdit *m_portEdit;          ///< 端口输入
    QLineEdit *m_usernameEdit;      ///< 用户名输入
};

#endif // SETTINGSDIALOG_H
