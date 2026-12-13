#include "UdpSync.h"
// QJsonDocument — для сериализации JSON в байты и обратно (ЛР12).
#include <QJsonDocument>
// QJsonObject — для работы с JSON-объектом пакета (ЛР12).
#include <QJsonObject>
// QJsonParseError — для проверки корректности JSON при приёме (ЛР10).
#include <QJsonParseError>
// QNetworkDatagram — удобный класс для приёма UDP-датаграмм (ЛР12).
#include <QNetworkDatagram>
// QDebug — для вывода отладочной информации в консоль.
#include <QDebug>

UdpSync::UdpSync(QObject* parent) : QObject(parent)
{
    // Генерируем уникальный ID для этого экземпляра приложения.
    // Это нужно, чтобы при Broadcast мы не принимали свои же пакеты обратно.
    m_instanceId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    m_socket = new QUdpSocket(this);
}

void UdpSync::start(quint16 port)
{
    // ЛР12: Привязка сокета к порту.
    // ShareAddress | ReuseAddressHint — позволяет запустить несколько 
    // экземпляров приложения на одном компьютере без конфликта портов.
    if (m_socket->bind(QHostAddress::AnyIPv4, port, QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint)) {
        // Подключаем сигнал о появлении данных к нашему слоту чтения.
        connect(m_socket, &QUdpSocket::readyRead, this, &UdpSync::readPendingDatagrams);
        emit logMessage(QString("UDP-синхронизация запущена (ID: %1)").arg(m_instanceId.left(8)));
    }
    else {
        emit logMessage("Ошибка запуска UDP: " + m_socket->errorString());
    }
}

void UdpSync::sendTask(const TaskItem& task)
{
    if (task.title.isEmpty()) return;

    // ЛР12: Формируем JSON-пакет с типом сообщения, ID отправителя и данными.
    QJsonObject packet;
    packet["type"] = "task_transfer";
    packet["senderId"] = m_instanceId; // ID нужен для фильтрации эха.
    packet["payload"] = task.toJson(); // ЛР10: сериализуем задачу в JSON.

    QByteArray datagram = QJsonDocument(packet).toJson(QJsonDocument::Compact);

    // Отправляем Broadcast (широковещательный пакет) на порт 45454.
    // Broadcast уходит всем устройствам в локальной сети.
    qint64 sent = m_socket->writeDatagram(datagram, QHostAddress::Broadcast, 45454);
    if (sent > 0) {
        emit logMessage("Задача отправлена в сеть (Broadcast): " + task.title);
    }
    else {
        emit logMessage("Ошибка отправки Broadcast: " + m_socket->errorString());
    }
}

void UdpSync::sendTaskTo(const TaskItem& task, const QString& ipAddress)
{
    if (task.title.isEmpty()) return;

    // Пробуем преобразовать строку в IP-адрес.
    QHostAddress targetAddress(ipAddress);
    if (targetAddress.isNull()) {
        emit logMessage("Ошибка: неверный IP-адрес " + ipAddress);
        return;
    }

    // Формируем пакет так же, как и для Broadcast.
    QJsonObject packet;
    packet["type"] = "task_transfer";
    packet["senderId"] = m_instanceId;
    packet["payload"] = task.toJson();

    QByteArray datagram = QJsonDocument(packet).toJson(QJsonDocument::Compact);

    // Отправляем на КОНКРЕТНЫЙ IP-адрес и порт 45454.
    qint64 sent = m_socket->writeDatagram(datagram, targetAddress, 45454);
    if (sent > 0) {
        emit logMessage(QString("Задача отправлена на %1: %2").arg(ipAddress, task.title));
    }
    else {
        emit logMessage("Ошибка отправки на " + ipAddress + ": " + m_socket->errorString());
    }
}

void UdpSync::readPendingDatagrams()
{
    // ЛР12: Цикл чтения всех накопившихся датаграмм.
    while (m_socket->hasPendingDatagrams()) {
        // Получаем датаграмму (данные + адрес отправителя).
        QNetworkDatagram datagram = m_socket->receiveDatagram();
        QByteArray data = datagram.data();

        // ЛР10: Разбор JSON-ответа.
        QJsonParseError err;
        QJsonDocument doc = QJsonDocument::fromJson(data, &err);

        if (err.error == QJsonParseError::NoError && doc.isObject()) {
            QJsonObject obj = doc.object();

            // Отбрасываем пакеты, которые мы же и отправили.
            if (obj["senderId"].toString() == m_instanceId) {
                continue;
            }

            if (obj["type"].toString() == "task_transfer") {
                // ЛР10: Десериализация задачи из JSON.
                TaskItem task = TaskItem::fromJson(obj["payload"].toObject());
                emit taskReceived(task);
                emit logMessage("Получена задача по сети: " + task.title);
            }
        }
    }
}