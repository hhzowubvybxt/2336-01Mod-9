/**
 * @file settingsdialog.cpp
 * @brief 设置对话框实现 - 暖色 Dashboard 风格
 */

#include "settingsdialog.h"
#include "settingsmanager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QFormLayout>
#include <QMessageBox>
#include <QIntValidator>

SettingsDialog::SettingsDialog(SettingsManager *settings, QWidget *parent)
    : QDialog(parent)
    , m_settings(settings)
{
    setupUI();
}

SettingsDialog::~SettingsDialog() {}

void SettingsDialog::setupUI()
{
    setWindowTitle("连接设置");
    setFixedSize(380, 280);

    setStyleSheet(R"(
        QDialog {
            background-color: #FDFBF9;
            font-family: "Microsoft YaHei", "Segoe UI", sans-serif;
        }
        QLabel {
            font-size: 13px;
            color: #1A1A1A;
        }
        QLabel#dialogTitle {
            font-size: 18px;
            font-weight: bold;
            color: #1A1A1A;
        }
        QLineEdit {
            border: 1px solid #E0DDD8;
            border-radius: 8px;
            padding: 8px 14px;
            font-size: 14px;
            background-color: white;
        }
        QLineEdit:focus {
            border-color: #1A1A1A;
        }
        QPushButton#saveBtn {
            background-color: #1A1A1A;
            color: white;
            border: none;
            border-radius: 8px;
            padding: 10px 32px;
            font-size: 14px;
            font-weight: bold;
            min-height: 20px;
        }
        QPushButton#saveBtn:hover {
            background-color: #000000;
        }
        QPushButton#cancelBtn {
            background-color: #F6F4F0;
            color: #1A1A1A;
            border: 1px solid #EAE5DC;
            border-radius: 8px;
            padding: 10px 24px;
            font-size: 14px;
            min-height: 20px;
        }
        QPushButton#cancelBtn:hover {
            background-color: #EAE5DC;
        }
    )");

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(28, 24, 28, 24);
    mainLayout->setSpacing(16);

    QLabel *title = new QLabel("连接设置");
    title->setObjectName("dialogTitle");
    mainLayout->addWidget(title);

    QFormLayout *formLayout = new QFormLayout();
    formLayout->setSpacing(12);

    m_ipEdit = new QLineEdit(m_settings->serverIp());
    m_ipEdit->setPlaceholderText("例如: 127.0.0.1");
    formLayout->addRow("服务器 IP:", m_ipEdit);

    m_portEdit = new QLineEdit(QString::number(m_settings->serverPort()));
    m_portEdit->setValidator(new QIntValidator(1024, 65535, this));
    m_portEdit->setPlaceholderText("1024-65535");
    formLayout->addRow("端口号:", m_portEdit);

    m_usernameEdit = new QLineEdit(m_settings->username());
    m_usernameEdit->setPlaceholderText("输入你的昵称");
    formLayout->addRow("用户名:", m_usernameEdit);

    mainLayout->addLayout(formLayout);
    mainLayout->addStretch();

    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->addStretch();

    QPushButton *cancelBtn = new QPushButton("取消");
    cancelBtn->setObjectName("cancelBtn");
    cancelBtn->setCursor(Qt::PointingHandCursor);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    btnLayout->addWidget(cancelBtn);

    QPushButton *saveBtn = new QPushButton("保存");
    saveBtn->setObjectName("saveBtn");
    saveBtn->setCursor(Qt::PointingHandCursor);
    connect(saveBtn, &QPushButton::clicked, this, &SettingsDialog::onSave);
    btnLayout->addWidget(saveBtn);

    mainLayout->addLayout(btnLayout);
}

void SettingsDialog::onSave()
{
    QString ip = m_ipEdit->text().trimmed();
    QString username = m_usernameEdit->text().trimmed();

    if (ip.isEmpty()) {
        QMessageBox::warning(this, "提示", "请输入服务器 IP 地址");
        return;
    }
    if (username.isEmpty()) {
        QMessageBox::warning(this, "提示", "请输入用户名");
        return;
    }

    m_settings->setServerIp(ip);
    m_settings->setServerPort(static_cast<quint16>(m_portEdit->text().toUShort()));
    m_settings->setUsername(username);
    m_settings->save();
    accept();
}
