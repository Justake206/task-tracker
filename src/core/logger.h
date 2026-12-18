// logger.h — журнал приложения (ЛР15): установка qInstallMessageHandler, файл лога, ротация.

#ifndef LOGGER_H
#define LOGGER_H

// QMessageLogContext — контекст сообщения (файл, строка, функция).
#include <QMessageLogContext>
// QString — для работы со строками.
#include <QString>

// Журнал приложения: сообщения идут и в файл, и в консоль (ЛР15).
// Состояния у экземпляра нет, поэтому объект создавать не нужно.
class Logger
{
public:
    // Установка обработчика (пишет в файл + консоль).
    static bool install(const QString& directory, QString* error = nullptr);
    // Возврат к обработчику по умолчанию.
    static void shutdown();
    // Путь к файлу журнала (для отображения пользователю).
    static QString filePath();

private:
    // Обработчик сообщений — вызывается подсистемой сообщений Qt.
    static void messageHandler(QtMsgType type,
        const QMessageLogContext& context,
        const QString& message);
    // Перевод уровня в текст.
    static QString levelName(QtMsgType type);
};

#endif // LOGGER_H