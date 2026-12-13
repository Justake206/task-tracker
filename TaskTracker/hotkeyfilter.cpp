#include "hotkeyfilter.h"
// QDebug — вывод отладочной информации в консоль.
#include <QDebug>
// QEvent — базовый класс для всех событий (нужен для eventFilter).
#include <QEvent>
// QKeyEvent — событие нажатия клавиши (ЛР7).
#include <QKeyEvent>

HotkeyFilter::HotkeyFilter(QObject* parent)
    : QObject(parent)
{
    qDebug() << "[CREATE] HotkeyFilter (уровень приложения)";
}

bool HotkeyFilter::eventFilter(QObject* /*watched*/, QEvent* event)
{
    // БЫСТРЫЙ ОТСЕВ: фильтр на qApp видит paint/timer/move и т. д.
    // Без этой строки приложение тормозило бы на каждом событии.
    if (event->type() != QEvent::KeyPress)
        return false;

    auto* ke = static_cast<QKeyEvent*>(event);
    // ЛР7: Проверяем, что нажат именно Ctrl+F.
    if (ke->modifiers() == Qt::ControlModifier && ke->key() == Qt::Key_F) {
        qDebug() << "[HOTKEY] Ctrl+F перехвачен на уровне приложения";
        emit findRequested();
        return true; // съесть: сочетание не уйдёт дальше и не сработает дважды
    }
    return false; // остальные клавиши — стандартная доставка
}