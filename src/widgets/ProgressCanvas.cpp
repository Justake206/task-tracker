#include "ProgressCanvas.h"
#include <QPainter>
#include <QDebug>

ProgressCanvas::ProgressCanvas(QWidget* parent)
    : QWidget(parent), m_completed(0), m_total(0), m_color(QColor("#3498db"))
{
    setMinimumSize(120, 120);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding); // ЛР4: тянется
}

void ProgressCanvas::setProgress(int completed, int total)
{
    m_completed = completed;
    m_total = total;
    update(); // ЛР6: запрос перерисовки через цикл событий
    qDebug() << "[PROGRESS] Обновлён прогресс:" << completed << "/" << total;
}

void ProgressCanvas::setColor(const QColor& c)
{
    m_color = c;
    update();
}

void ProgressCanvas::paintEvent(QPaintEvent* /*event*/)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing); // ЛР6: сглаживание

    // 1. Фон (серый круг)
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(230, 230, 230));
    p.drawEllipse(rect().adjusted(10, 10, -10, -10));

    // 2. Прогресс (дуга)
    if (m_total > 0) {
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(m_color, 8));
        int angle = (m_completed * 360) / m_total;
        // Qt: дуги в 1/16 градуса, старт с 12 часов (90*16)
        p.drawArc(rect().adjusted(10, 10, -10, -10), 90 * 16, -angle * 16);
    }

    // 3. Текст по центру
    p.setPen(Qt::black);
    QFont font = p.font();
    font.setPointSize(12);
    font.setBold(true);
    p.setFont(font);
    p.drawText(rect(), Qt::AlignCenter,
        QString("%1/%2").arg(m_completed).arg(m_total));
}