// hotkeyfilter.h — глобальный перехват Ctrl+F (ЛР7): eventFilter, сигнал findRequested.

#ifndef HOTKEYFILTER_H
#define HOTKEYFILTER_H

// QObject — базовый класс (нужен для Q_OBJECT и сигналов).
#include <QObject>

// Фильтр на qApp: видит события ВСЕХ объектов раньше всех (ЛР7).
// Ловит Ctrl+F на уровне приложения (независимо от фокуса).
// Q_OBJECT — из-за собственного сигнала findRequested.
class HotkeyFilter : public QObject
{
    Q_OBJECT // Обязателен: класс вводит собственный сигнал.

public:
    explicit HotkeyFilter(QObject* parent = nullptr);

    // eventFilter() — перехватывает события до того, как они дойдут до виджетов (ЛР7).
    // Возвращает true, если событие "съедено" (не идёт дальше).
    bool eventFilter(QObject* watched, QEvent* event) override;

signals:
    // Сигнал: нажата комбинация Ctrl+F (окно подписывается и выполняет поиск).
    void findRequested();
};

#endif // HOTKEYFILTER_H