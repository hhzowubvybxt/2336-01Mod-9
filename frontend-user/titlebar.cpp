/**
 * @file titlebar.cpp
 * @brief 自定义标题栏实现 - 暖色 Dashboard 风格
 *
 * 使用 paintEvent 手动绘制圆角背景，确保 Windows 上正确渲染。
 */

#include "titlebar.h"
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>

TitleBar::TitleBar(QWidget *parent)
    : QWidget(parent)
    , m_dragging(false)
{
    setFixedHeight(44);

    // 只给子控件设置样式，不给 TitleBar 自身设置背景（由 paintEvent 绘制）
    setStyleSheet(R"(
        QLabel#titleLabel {
            color: white;
            font-size: 14px;
            font-weight: bold;
            font-family: "Microsoft YaHei", "Segoe UI", sans-serif;
            background: transparent;
        }
        QPushButton {
            background: transparent;
            color: rgba(255, 255, 255, 0.6);
            border: none;
            font-size: 14px;
            padding: 4px 12px;
        }
        QPushButton:hover {
            background-color: rgba(255, 255, 255, 0.15);
            color: white;
        }
        QPushButton#closeBtn:hover {
            background-color: #DC2626;
            color: white;
        }
    )");

    QHBoxLayout *layout = new QHBoxLayout(this);
    layout->setContentsMargins(16, 0, 8, 0);
    layout->setSpacing(10);

    // Logo 小方块
    QLabel *logoIcon = new QLabel();
    logoIcon->setFixedSize(18, 18);
    logoIcon->setStyleSheet("background-color: white; border-radius: 3px;");
    layout->addWidget(logoIcon);

    // 标题
    m_titleLabel = new QLabel("TCP 聊天室");
    m_titleLabel->setObjectName("titleLabel");
    layout->addWidget(m_titleLabel);
    layout->addStretch();

    // 最小化按钮
    m_minBtn = new QPushButton(QString::fromUtf8("—"));
    m_minBtn->setFixedSize(32, 32);
    connect(m_minBtn, &QPushButton::clicked, this, &TitleBar::minimizeClicked);
    layout->addWidget(m_minBtn);

    // 关闭按钮
    m_closeBtn = new QPushButton(QString::fromUtf8("✕"));
    m_closeBtn->setObjectName("closeBtn");
    m_closeBtn->setFixedSize(32, 32);
    connect(m_closeBtn, &QPushButton::clicked, this, &TitleBar::closeClicked);
    layout->addWidget(m_closeBtn);
}

TitleBar::~TitleBar() {}

void TitleBar::setTitle(const QString &title)
{
    m_titleLabel->setText(title);
}

/**
 * @brief 手动绘制圆角背景
 * 只有顶部两个角是圆角，底部是直角（与内容区域衔接）
 */
void TitleBar::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor("#1A1A1A"));

    QPainterPath path;
    int r = 12;
    QRect rc = rect();
    // 顶部圆角，底部直角
    path.moveTo(rc.left(), rc.bottom());
    path.lineTo(rc.left(), rc.top() + r);
    path.arcTo(rc.left(), rc.top(), r * 2, r * 2, 180, -90);
    path.lineTo(rc.right() - r, rc.top());
    path.arcTo(rc.right() - r * 2, rc.top(), r * 2, r * 2, 90, -90);
    path.lineTo(rc.right(), rc.bottom());
    path.closeSubpath();

    painter.drawPath(path);
}

void TitleBar::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_dragging = true;
        m_dragPos = event->globalPosition().toPoint() - parentWidget()->frameGeometry().topLeft();
        event->accept();
    }
}

void TitleBar::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragging && (event->buttons() & Qt::LeftButton)) {
        parentWidget()->move(event->globalPosition().toPoint() - m_dragPos);
        event->accept();
    }
}
