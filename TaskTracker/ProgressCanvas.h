#ifndef PROGRESSCANVAS_H
#define PROGRESSCANVAS_H

#include <QWidget>
#include <QColor>

// Виджет-холст для визуализации прогресса (ЛР6: QPainter, paintEvent, update()).
class ProgressCanvas : public QWidget
{
    Q_OBJECT
public:
    explicit ProgressCanvas(QWidget* parent = nullptr);
    void setProgress(int completed, int total);
    void setColor(const QColor& c);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    int m_completed;
    int m_total;
    QColor m_color;
};

#endif // PROGRESSCANVAS_H