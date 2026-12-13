#include "weatherclient.h"
// QUrl — адрес запроса (ЛР13).
#include <QUrl>
// QNetworkRequest — описание запроса (ЛР13).
#include <QNetworkRequest>
// QJsonDocument — разбор JSON-ответа (ЛР13).
#include <QJsonDocument>
// QJsonObject — объект JSON (ЛР13).
#include <QJsonObject>
// QJsonArray — массив JSON (для геокодинга) (ЛР13).
#include <QJsonArray>
// QDebug — для отладки.
#include <QDebug>

WeatherClient::WeatherClient(QObject* parent) : QObject(parent)
{
    // Создаём менеджер один раз. Он переиспользует соединения.
    m_manager = new QNetworkAccessManager(this);
}

void WeatherClient::requestWeather(const QString& city)
{
    if (city.trimmed().isEmpty()) {
        emit weatherFailed("Название города пустое");
        return;
    }
    m_currentCity = city.trimmed();
    // ЛР13: Запускаем цепочку — сначала геокодинг.
    startGeocoding(m_currentCity);
}

void WeatherClient::startGeocoding(const QString& city)
{
    // ЛР13: Первый запрос — геокодинг (поиск координат по названию города).
    QUrl url("https://geocoding-api.open-meteo.com/v1/search");
    QUrlQuery query;
    query.addQueryItem("name", city);
    query.addQueryItem("count", "1");
    query.addQueryItem("language", "ru");
    query.addQueryItem("format", "json");
    url.setQuery(query);

    QNetworkRequest request(url);
    QNetworkReply* reply = m_manager->get(request);

    // ЛР13: Лямбда-обработчик ответа.
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (reply->error() != QNetworkReply::NoError) {
            // Демо-режим при отсутствии сети.
            qDebug() << "[NET-ERROR]" << reply->errorString() << "Демо-режим погоды.";
            emit weatherReceived(22.5, "Демо-погода (ясно)");
            reply->deleteLater();
            return;
        }

        // Разбираем JSON-ответ.
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonArray results = doc.object().value("results").toArray();

        if (results.isEmpty()) {
            emit weatherFailed(QString("Город «%1» не найден").arg(m_currentCity));
            reply->deleteLater();
            return;
        }

        // Берём первый результат и извлекаем координаты.
        QJsonObject first = results.at(0).toObject();
        double lat = first.value("latitude").toDouble();
        double lon = first.value("longitude").toDouble();
        qDebug() << "[GEO] Найдено:" << first.value("name").toString() << lat << lon;

        reply->deleteLater();
        startWeather(lat, lon); // Запускаем второй запрос.
        });
}

void WeatherClient::startWeather(double lat, double lon)
{
    // ЛР13: Второй запрос — погода по координатам.
    QUrl url("https://api.open-meteo.com/v1/forecast");
    QUrlQuery query;
    query.addQueryItem("latitude", QString::number(lat, 'f', 4));
    query.addQueryItem("longitude", QString::number(lon, 'f', 4));
    query.addQueryItem("current_weather", "true");
    url.setQuery(query);

    QNetworkRequest request(url);
    QNetworkReply* reply = m_manager->get(request);

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (reply->error() != QNetworkReply::NoError) {
            qDebug() << "[NET-ERROR]" << reply->errorString() << "Демо-режим погоды.";
            emit weatherReceived(22.5, "Демо-погода (ясно)");
            reply->deleteLater();
            return;
        }

        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject current = doc.object().value("current_weather").toObject();
        double temp = current.value("temperature").toDouble();
        double wind = current.value("windspeed").toDouble();

        emit weatherReceived(temp, QString("Ветер: %1 км/ч").arg(wind));
        reply->deleteLater();
        });
}