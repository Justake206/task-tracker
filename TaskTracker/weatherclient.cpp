#include "weatherclient.h"
#include <QUrl>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDebug>

WeatherClient::WeatherClient(QObject* parent) : QObject(parent)
{
    m_manager = new QNetworkAccessManager(this);
}

void WeatherClient::requestWeather(const QString& city)
{
    QUrl url("https://api.open-meteo.com/v1/forecast?latitude=55.75&longitude=37.62&current_weather=true");
    QNetworkRequest request(url);

    QNetworkReply* reply = m_manager->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, city]() {
        if (reply->error() != QNetworkReply::NoError) {
            qDebug() << "[NET-ERROR]" << reply->errorString() << "Включаем демо-режим погоды.";
            emit weatherReceived(22.5, "Демо-погода (ясно)");
            reply->deleteLater();
            return;
        }

        QByteArray data = reply->readAll();
        QJsonDocument doc = QJsonDocument::fromJson(data);
        if (doc.isObject()) {
            QJsonObject current = doc.object().value("current_weather").toObject();
            double temp = current.value("temperature").toDouble();
            double wind = current.value("windspeed").toDouble();
            emit weatherReceived(temp, QString("Ветер: %1 км/ч").arg(wind));
        }
        else {
            emit weatherFailed("Ошибка парсинга JSON");
        }
        reply->deleteLater();
        });
}