/**
 * @file chatbubbledelegate.cpp
 * @brief 聊天气泡绘制代理实现
 *
 * 【自定义绘制原理】
 * Qt 的 Model/View 架构中，Delegate 负责数据的绘制和编辑。
 * 重写 paint() 方法可以完全自定义项的外观。
 *
 * 【消息类型】
 * - 类型 0: 聊天消息 - 绘制气泡
 *   - 自己发送: 靠右深色气泡 (#1A1A1A)
 *   - 他人发送: 靠左浅色气泡 (#F0EDE8)
 * - 类型 1: 系统消息 - 居中灰色标签
 * - 类型 2: 错误消息 - 居中红色标签
 *
 * 【气泡视觉效果】
 * - 圆角矩形背景
 * - 小三角指向发送者
 * - 用户名 + 时间显示在气泡上方
 * - 支持多行文本自动换行
 */

#include "chatbubbledelegate.h"
#include <QPainter>
#include <QPainterPath>
#include <QFontMetrics>
#include <QApplication>

/**
 * @brief 构造函数 - 初始化绘制参数
 *
 * 【参数说明】
 * - m_bubbleMaxWidth: 气泡最大宽度占列表宽度的百分比
 * - m_padding: 气泡内边距（文字到边缘的距离）
 * - m_radius: 气泡圆角半径
 * - m_margin: 气泡外边距（相邻消息的间距）
 *
 * @param parent 父对象
 */
ChatBubbleDelegate::ChatBubbleDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
    , m_bubbleMaxWidth(65)  // 气泡最大占宽度的 65%
    , m_padding(10)         // 内边距 10px
    , m_radius(10)          // 圆角半径 10px
    , m_margin(6)           // 外边距 6px
{
}

/**
 * @brief 绘制聊天项
 *
 * 【绘制流程】
 * 1. 从 index 读取消息数据（类型、发送者、内容、时间、是否自己）
 * 2. 根据消息类型选择绘制方式：
 *    - 系统/错误消息: 居中标签
 *    - 聊天消息: 气泡（靠左或靠右）
 * 3. 计算气泡尺寸（根据文字内容自动换行）
 * 4. 绘制背景、三角、文字
 *
 * @param painter 绘图器
 * @param option 绘制选项（包含矩形区域、字体等）
 * @param index 数据索引
 */
void ChatBubbleDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option,
                                const QModelIndex &index) const
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);  // 启用抗锯齿

    // 从 model 读取消息数据
    int msgType = index.data(MsgTypeRole).toInt();       // 消息类型
    QString sender = index.data(SenderRole).toString();   // 发送者
    QString content = index.data(ContentRole).toString(); // 内容
    QString time = index.data(TimeRole).toString();       // 时间
    bool isMe = index.data(IsMeRole).toBool();           // 是否自己发送

    QRect itemRect = option.rect;      // 当前项的矩形区域
    int availWidth = itemRect.width(); // 可用宽度

    if (msgType == 1 || msgType == 2) {
        // ===== 系统消息 / 错误消息 - 居中胶囊标签 =====
        // 使用小字体
        QFont smallFont = option.font;
        smallFont.setPointSize(8);
        QFontMetrics smallFm(smallFont);

        // 组合时间和内容
        QString text = time + "  " + content;
        int textW = smallFm.horizontalAdvance(text);
        int labelW = textW + 20;  // 左右各 10px 内边距
        int labelH = smallFm.height() + 10;

        // 居中定位
        int x = itemRect.x() + (availWidth - labelW) / 2;
        int y = itemRect.y() + (itemRect.height() - labelH) / 2;

        // 颜色配置：系统消息灰色，错误消息红色
        QColor bgColor = (msgType == 1) ? QColor("#F0EDE8") : QColor("#FEF2F2");
        QColor textColor = (msgType == 1) ? QColor("#94A3B8") : QColor("#DC2626");

        // 绘制胶囊形状背景（圆角半径 = 高度/2）
        QPainterPath labelPath;
        labelPath.addRoundedRect(x, y, labelW, labelH, labelH / 2, labelH / 2);
        painter->setPen(Qt::NoPen);
        painter->setBrush(bgColor);
        painter->drawPath(labelPath);

        // 绘制居中文字
        painter->setFont(smallFont);
        painter->setPen(textColor);
        painter->drawText(QRect(x, y, labelW, labelH), Qt::AlignCenter, text);

    } else {
        // ===== 聊天消息 - 气泡 =====

        // 字体配置
        QFont nameFont = option.font;    // 用户名字体（小、粗）
        nameFont.setPointSize(7);
        nameFont.setBold(true);
        QFontMetrics nameFm(nameFont);

        QFont timeFont = option.font;    // 时间字体（小）
        timeFont.setPointSize(7);
        QFontMetrics timeFm(timeFont);

        QFont contentFont = option.font; // 内容字体（正常）
        contentFont.setPointSize(10);
        QFontMetrics contentFm(contentFont);

        // ===== 计算气泡尺寸 =====
        // 气泡最大宽度 = 可用宽度 × 百分比
        int maxBubbleW = availWidth * m_bubbleMaxWidth / 100;
        // 文字最大宽度 = 气泡最大宽度 - 左右内边距
        int textMaxW = maxBubbleW - m_padding * 2;

        // 计算文字换行后的边界框
        QRect textBound = contentFm.boundingRect(0, 0, textMaxW, 9999,
                                                  Qt::TextWordWrap, content);
        // 气泡宽度 = 文字宽度 + 内边距（有最大最小限制）
        int bubbleW = qMin(textBound.width() + m_padding * 2 + 4, maxBubbleW);
        bubbleW = qMax(bubbleW, 60);  // 最小宽度 60px
        // 气泡高度 = 文字高度 + 上下内边距
        int bubbleH = textBound.height() + m_padding * 2;

        // 名字 + 时间行高度
        int nameLineH = nameFm.height() + 4;

        // 总高度 = 名字行 + 气泡
        int totalH = nameLineH + bubbleH;
        // 垂直居中定位
        int startY = itemRect.y() + (itemRect.height() - totalH) / 2;

        if (isMe) {
            // ===== 自己发送的消息 - 靠右深色气泡 =====
            int bubbleX = itemRect.right() - bubbleW - 12;  // 右对齐，留 12px 边距

            // 绘制名字 + 时间行（右对齐）
            painter->setFont(timeFont);
            painter->setPen(QColor("#94A3B8"));  // 灰色
            QString nameTime = sender + "  " + time;
            painter->drawText(QRect(bubbleX, startY, bubbleW, nameLineH),
                              Qt::AlignRight | Qt::AlignVCenter, nameTime);

            // 绘制气泡背景（深灰色/近黑色）
            int bubbleY = startY + nameLineH;
            QPainterPath bubblePath;
            bubblePath.addRoundedRect(bubbleX, bubbleY, bubbleW, bubbleH,
                                       m_radius, m_radius);
            painter->setPen(Qt::NoPen);
            painter->setBrush(QColor("#1A1A1A"));
            painter->drawPath(bubblePath);

            // 绘制小三角（指向右上，表示消息方向）
            QPolygonF triangle;
            triangle << QPointF(bubbleX + bubbleW - 2, bubbleY)      // 气泡右上角
                     << QPointF(bubbleX + bubbleW + 6, bubbleY + 4)  // 三角尖端
                     << QPointF(bubbleX + bubbleW - 2, bubbleY + 10);
            painter->drawPolygon(triangle);

            // 绘制消息文字（白色）
            painter->setFont(contentFont);
            painter->setPen(QColor("#FFFFFF"));
            painter->drawText(QRect(bubbleX + m_padding, bubbleY + m_padding,
                                     bubbleW - m_padding * 2, bubbleH - m_padding * 2),
                              Qt::TextWordWrap, content);

        } else {
            // ===== 他人发送的消息 - 靠左浅色气泡 =====
            int bubbleX = itemRect.left() + 12;  // 左对齐，留 12px 边距

            // 绘制用户名（粗体深色）
            painter->setFont(nameFont);
            painter->setPen(QColor("#1A1A1A"));
            int nameW = nameFm.horizontalAdvance(sender);
            painter->drawText(QRect(bubbleX, startY, nameW, nameLineH),
                              Qt::AlignLeft | Qt::AlignVCenter, sender);

            // 绘制时间（在用户名右侧，灰色小字）
            painter->setFont(timeFont);
            painter->setPen(QColor("#94A3B8"));
            painter->drawText(QRect(bubbleX + nameW + 6, startY,
                                     200, nameLineH),
                              Qt::AlignLeft | Qt::AlignVCenter, time);

            // 绘制气泡背景（暖灰色）
            int bubbleY = startY + nameLineH;
            QPainterPath bubblePath;
            bubblePath.addRoundedRect(bubbleX, bubbleY, bubbleW, bubbleH,
                                       m_radius, m_radius);
            painter->setPen(Qt::NoPen);
            painter->setBrush(QColor("#F0EDE8"));
            painter->drawPath(bubblePath);

            // 绘制小三角（指向左上，表示消息来源方向）
            QPolygonF triangle;
            triangle << QPointF(bubbleX + 2, bubbleY)       // 气泡左上角
                     << QPointF(bubbleX - 6, bubbleY + 4)   // 三角尖端
                     << QPointF(bubbleX + 2, bubbleY + 10);
            painter->drawPolygon(triangle);

            // 绘制消息文字（深色）
            painter->setFont(contentFont);
            painter->setPen(QColor("#1A1A1A"));
            painter->drawText(QRect(bubbleX + m_padding, bubbleY + m_padding,
                                     bubbleW - m_padding * 2, bubbleH - m_padding * 2),
                              Qt::TextWordWrap, content);
        }
    }

    painter->restore();  // 恢复绘图器状态
}

/**
 * @brief 返回项的推荐大小
 *
 * Qt 的 Model/View 框架使用 sizeHint 确定每个项的高度。
 * 根据消息类型和内容计算所需高度：
 * - 系统/错误消息: 固定 36px
 * - 聊天消息: 根据文字换行后的实际高度计算
 *
 * @param option 绘制选项
 * @param index 数据索引
 * @return 推荐尺寸
 */
QSize ChatBubbleDelegate::sizeHint(const QStyleOptionViewItem &option,
                                    const QModelIndex &index) const
{
    int msgType = index.data(MsgTypeRole).toInt();
    QString content = index.data(ContentRole).toString();

    // 获取可用宽度（首次可能为 0，使用默认值）
    int availWidth = option.rect.width();
    if (availWidth <= 0) availWidth = 500;

    if (msgType == 1 || msgType == 2) {
        // 系统/错误消息 - 固定高度
        return QSize(availWidth, 36);
    }

    // ===== 聊天消息 - 动态计算高度 =====
    QFont contentFont = option.font;
    contentFont.setPointSize(10);
    QFontMetrics contentFm(contentFont);

    // 计算文字换行后的边界框
    int maxBubbleW = availWidth * m_bubbleMaxWidth / 100;
    int textMaxW = maxBubbleW - m_padding * 2;
    QRect textBound = contentFm.boundingRect(0, 0, textMaxW, 9999,
                                              Qt::TextWordWrap, content);

    // 计算名字行高度
    QFont nameFont = option.font;
    nameFont.setPointSize(7);
    QFontMetrics nameFm(nameFont);
    int nameLineH = nameFm.height() + 4;

    // 气泡高度
    int bubbleH = textBound.height() + m_padding * 2;
    // 总高度 = 名字行 + 气泡 + 上下外边距
    int totalH = nameLineH + bubbleH + m_margin * 2;

    // 最小高度 50px
    return QSize(availWidth, qMax(totalH, 50));
}
