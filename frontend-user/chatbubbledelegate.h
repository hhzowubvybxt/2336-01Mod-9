/**
 * @file chatbubbledelegate.h
 * @brief 聊天气泡绘制代理 - QQ/YY 群聊风格
 *
 * 自定义 QStyledItemDelegate，在 QListWidget 中绘制聊天气泡。
 * 自己的消息靠右深色气泡，别人的消息靠左浅色气泡，
 * 系统消息居中灰色标签。
 */

#ifndef CHATBUBBLEDELEGATE_H
#define CHATBUBBLEDELEGATE_H

#include <QStyledItemDelegate>

/**
 * 消息数据通过 QListWidgetItem 的自定义 role 存储：
 * - MsgTypeRole:   int (0=聊天, 1=系统, 2=错误)
 * - SenderRole:    QString 发送者用户名
 * - ContentRole:   QString 消息内容
 * - TimeRole:      QString 时间字符串
 * - IsMeRole:      bool 是否是自己发的
 */
enum ChatDataRole {
    MsgTypeRole = Qt::UserRole + 1,
    SenderRole,
    ContentRole,
    TimeRole,
    IsMeRole
};

class ChatBubbleDelegate : public QStyledItemDelegate
{
    Q_OBJECT

public:
    explicit ChatBubbleDelegate(QObject *parent = nullptr);

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override;

    QSize sizeHint(const QStyleOptionViewItem &option,
                   const QModelIndex &index) const override;

private:
    int m_bubbleMaxWidth;   ///< 气泡最大宽度比例
    int m_padding;          ///< 气泡内边距
    int m_radius;           ///< 气泡圆角半径
    int m_margin;           ///< 气泡外边距
};

#endif // CHATBUBBLEDELEGATE_H
