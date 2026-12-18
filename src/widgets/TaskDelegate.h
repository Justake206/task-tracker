// TaskDelegate.h — кастомный делегат отрисовки задачи (ЛР5 + ЛР6): paint/sizeHint, цвета темы.

#ifndef TASKDELEGATE_H
#define TASKDELEGATE_H

// QStyledItemDelegate — базовый класс делегата (ЛР5).
#include <QStyledItemDelegate>
// QColor — цвета фона/текста (для переключения темы).
#include <QColor>

// TaskDelegate — кастомный делегат отрисовки задачи (ЛР5).
// Хранит цвета фона и текста, чтобы соответствовать выбранной теме.
class TaskDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    explicit TaskDelegate(QObject* parent = nullptr);

    // Установить цвета для текущей темы (тёмная/светлая).
    void setThemeColors(const QColor& rowEven, const QColor& rowOdd,
        const QColor& text, const QColor& selected);

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
        const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option,
        const QModelIndex& index) const override;

private:
    QColor m_rowEven = QColor("#252526"); // фон чётных строк
    QColor m_rowOdd = QColor("#2d2d30"); // фон нечётных строк
    QColor m_text = QColor("#e0e0e0"); // цвет текста
    QColor m_selected = QColor("#1abc9c"); // цвет выделения
};

#endif // TASKDELEGATE_H