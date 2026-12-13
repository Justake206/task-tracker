#ifndef TASKDELEGATE_H
#define TASKDELEGATE_H

// QStyledItemDelegate — базовый класс для делегатов, отвечающих за отрисовку ячеек (ЛР5).
#include <QStyledItemDelegate>

// TaskDelegate — кастомный делегат для красивого отображения задач в QListView.
class TaskDelegate : public QStyledItemDelegate
{
    Q_OBJECT // Q_OBJECT не обязателен для делегатов, но не мешает (для сигналов/слотов).

public:
    explicit TaskDelegate(QObject* parent = nullptr);

    // paint() — метод, который рисует одну задачу (ЛР5 + ЛР6).
    // Переопределяем стандартную отрисовку, чтобы нарисовать полоску приоритета,
    // зачеркивание для выполненных, описание мелким шрифтом и дедлайн.
    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;

    // sizeHint() — задаёт высоту строки в списке (чтобы влезло описание и дата).
    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override;
};

#endif // TASKDELEGATE_H