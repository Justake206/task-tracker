// weatherclient.h — HTTP-клиент погоды (ЛР13): запрос к API, сигналы результата/ошибки.

#ifndef WEATHERCLIENT_H
#define WEATHERCLIENT_H

// QObject — базовый класс (нужен для сигналов/слотов).
#include <QObject>
// QNetworkAccessManager — менеджер HTTP-запросов (ЛР13).
#include <QNetworkAccessManager>
// QNetworkReply — ответ от сервера (ЛР13).
#include <QNetworkReply>
// QUrlQuery — параметры запроса (ЛР13).
#include <QUrlQuery>

class WeatherClient : public QObject
{
    Q_OBJECT

public:
    explicit WeatherClient(QObject* parent = nullptr);

    // Запрос погоды по названию города.
    void requestWeather(const QString& city);

signals:
    // Сигнал: погода получена (температура + описание).
    void weatherReceived(double temperature, const QString& description);
    // Сигнал: ошибка запроса.
    void weatherFailed(const QString& error);

private:
    // Внутренние методы для цепочки запросов (ЛР13).
    void startGeocoding(const QString& city);
    void startWeather(double lat, double lon);

    QNetworkAccessManager* m_manager;
    QString m_currentCity; // Запоминаем текущий город для сообщений.
};

#endif // WEATHERCLIENT_H