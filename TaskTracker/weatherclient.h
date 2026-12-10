#ifndef WEATHERCLIENT_H
#define WEATHERCLIENT_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>

class WeatherClient : public QObject
{
    Q_OBJECT
public:
    explicit WeatherClient(QObject* parent = nullptr);
    void requestWeather(const QString& city);

signals:
    void weatherReceived(double temperature, const QString& description);
    void weatherFailed(const QString& error);

private:
    QNetworkAccessManager* m_manager;
};

#endif // WEATHERCLIENT_H