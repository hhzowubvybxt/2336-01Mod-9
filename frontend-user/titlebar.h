/**
 * @file titlebar.h
 * @brief 自定义标题栏 - 用于不规则窗体的拖拽和控制
 * 
 * 由于使用 FramelessWindowHint 去掉了系统标题栏，
 * 需要自定义标题栏来实现窗口拖拽、最小化、关闭功能。
 */

#ifndef TITLEBAR_H
#define TITLEBAR_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QPoint>

class TitleBar : public QWidget
{
    Q_OBJECT

public:
    explicit TitleBar(QWidget *parent = nullptr);
    ~TitleBar();

    /** 设置标题文字 */
    void setTitle(const QString &title);

signals:
    /** 最小化按钮点击 */
    void minimizeClicked();
    /** 关闭按钮点击 */
    void closeClicked();

protected:
    /** 鼠标按下 - 记录拖拽起始位置 */
    void mousePressEvent(QMouseEvent *event) override;
    /** 鼠标移动 - 实现窗口拖拽 */
    void mouseMoveEvent(QMouseEvent *event) override;
    /** 绘制圆角背景 */
    void paintEvent(QPaintEvent *event) override;

private:
    QLabel *m_titleLabel;       ///< 标题文字
    QPushButton *m_minBtn;      ///< 最小化按钮
    QPushButton *m_closeBtn;    ///< 关闭按钮
    QPoint m_dragPos;           ///< 拖拽起始位置
    bool m_dragging;            ///< 是否正在拖拽
};

#endif // TITLEBAR_H
