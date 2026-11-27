#include "TaskDelegate.h"
#include <QPainter>
#include <QPalette>
#include <QStyle>

TaskDelegate::TaskDelegate(QObject* parent)
    : QStyledItemDelegate(parent)
{
}

void TaskDelegate::paint(QPainter* painter,
    const QStyleOptionViewItem& option,
    const QModelIndex& index) const
{
    // 1. Фон выделения (на всю ширину)
    if (option.state & QStyle::State_Selected) {
        painter->save();
        painter->fillRect(option.rect, option.palette.brush(QPalette::Highlight));
        painter->restore();
    }

    // 2. Базовый текст (сдвинут вправо под точку)
    QStyleOptionViewItem opt = option;
    opt.rect.adjust(20, 0, 0, 0);
    QStyledItemDelegate::paint(painter, opt, index);

    // 3. Оверлей: цветная точка + рамка (в save()/restore()!)
    painter->save();
    const QRect r = option.rect;
    const int dot = 8;

    const QString text = index.data(Qt::DisplayRole).toString();
    QColor dotColor;
    if (text.contains("(!!)"))      dotColor = QColor("#e74c3c"); // срочная — красная
    else if (text.contains("(!)"))  dotColor = QColor("#f39c12"); // важная — оранжевая
    else                            dotColor = QColor("#2ecc71"); // обычная — зелёная

    painter->setBrush(dotColor);
    painter->setPen(Qt::NoPen);
    painter->drawEllipse(r.left() + 6, r.center().y() - dot / 2, dot, dot);

    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(QColor(0, 0, 0, 30), 1));
    painter->drawRect(r.adjusted(1, 1, -1, -1));

    painter->restore();
}