// ProgressCanvas.h — круглый индикатор прогресса (ЛР6): QPainter, setProgress/setColor.

#ifndef PROGRESSCANVAS_H
#define PROGRESSCANVAS_H

// QWidget — базовый класс для всех виджетов.
#include <QWidget>
// QColor — для задания цвета прогресса.
#include <QColor>

// Виджет-холст для визуализации прогресса (ЛР6: QPainter, paintEvent, update()).
// Рисует круг с дугой, показывающей процент выполненных задач.
class ProgressCanvas : public QWidget
{
    Q_OBJECT

public:
    explicit ProgressCanvas(QWidget* parent = nullptr);

    // setProgress() — обновить данные о прогрессе (вызывает update() для перерисовки).
    void setProgress(int completed, int total);

    // setColor() — изменить цвет дуги (например, красный при тревоге).
    void setColor(const QColor& c);

protected:
    // paintEvent() — перерисовка виджета (ЛР6).
    // Здесь создаётся QPainter и рисуется круг + дуга + текст.
    void paintEvent(QPaintEvent* event) override;

private:
    int m_completed; // Сколько задач выполнено.
    int m_total;     // Всего задач.
    QColor m_color;  // Цвет дуги.
};

#endif // PROGRESSCANVAS_H