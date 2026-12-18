// UdpSync.h — UDP-синхронизация (ЛР12): broadcast/отправка на IP, приём задач, DEFAULT_PORT.

#ifndef UDPSYNC_H
#define UDPSYNC_H

// QObject — базовый класс для всех объектов Qt (нужен для сигналов/слотов).
#include <QObject>
// QUdpSocket — класс для работы с UDP-сокетами (ЛР12).
#include <QUdpSocket>
// QJsonObject — для формирования JSON-пакета (ЛР12 + ЛР10).
#include <QJsonObject>
// QUuid — для генерации уникального ID экземпляра (защита от эха).
#include <QUuid>
// TaskItem.h — наша структура для хранения данных задачи.
#include "TaskItem.h"

// Класс UdpSync инкапсулирует всю логику UDP-синхронизации (ЛР12).
class UdpSync : public QObject
{
    Q_OBJECT // Q_OBJECT обязателен, так как класс вводит собственные сигналы.

public:
    // Порт по умолчанию для UDP-синхронизации (UPPER_SNAKE_CASE).
    static constexpr quint16 DEFAULT_PORT = 45454;

    explicit UdpSync(QObject* parent = nullptr);

    // Запуск прослушивания порта (по умолчанию DEFAULT_PORT).
    void start(quint16 port = DEFAULT_PORT);

    // Отправка задачи всем в локальной сети (Broadcast).
    void sendTask(const TaskItem& task);

    // Отправка задачи на конкретный IP-адрес.
    void sendTaskTo(const TaskItem& task, const QString& ipAddress);

signals:
    // Сигнал: получена задача от другого экземпляра.
    void taskReceived(const TaskItem& task);
    // Сигнал: служебное сообщение для лога.
    void logMessage(const QString& msg);

private slots:
    // Слот для чтения входящих датаграмм (вызывается при readyRead).
    void readPendingDatagrams();

private:
    QUdpSocket* m_socket = nullptr;    // Указатель на сокет.
    QString m_instanceId;              // Уникальный ID этого экземпляра (для отбрасывания своих пакетов).
};

#endif // UDPSYNC_H