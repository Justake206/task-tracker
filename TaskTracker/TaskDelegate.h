#ifndef TASKDELEGATE_H
#define TASKDELEGATE_H

#include <QStyledItemDelegate>

// Делегат для ячеек списка задач (ЛР5: paint + save()/restore()).
class TaskDelegate : public QStyledItemDelegate
{
public:
    explicit TaskDelegate(QObject* parent = nullptr);

    void paint(QPainter* painter,
        const QStyleOptionViewItem& option,
        const QModelIndex& index) const override;
};

#endif // TASKDELEGATE_H