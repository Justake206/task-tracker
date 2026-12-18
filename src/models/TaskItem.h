// TaskItem.h — структура задачи (ЛР10): поля, toJson/fromJson для JSON-сериализации.

#ifndef TASKITEM_H
#define TASKITEM_H

#include <QString>
#include <QDate>
#include <QJsonObject>

// Структура одной задачи. 
// Используется для удобной передачи данных между диалогом, моделью и JSON.
struct TaskItem {
    int id = -1;                  // Уникальный идентификатор
    QString title;                // Название
    QString description;          // Описание
    QString city;                 // Город для погоды (по умолчанию Ставрополь)
    QDate deadline;               // Дедлайн (ЛР10 - работа с датами)
    int priority = 0;             // 0 - обычная, 1 - важная, 2 - срочная
    bool isDone = false;          // Выполнена ли (ЛР5 - чекбоксы)

    // Преобразование в JSON для сохранения (ЛР10)
    QJsonObject toJson() const {
        QJsonObject obj;
        obj["id"] = id;
        obj["title"] = title;
        obj["description"] = description;
        obj["city"] = city;
        obj["deadline"] = deadline.toString(Qt::ISODate);
        obj["priority"] = priority;
        obj["isDone"] = isDone;
        return obj;
    }

    // Чтение из JSON (ЛР10)
    static TaskItem fromJson(const QJsonObject& obj) {
        TaskItem item;
        item.id = obj["id"].toInt();
        item.title = obj["title"].toString();
        item.description = obj["description"].toString();
        item.city = obj["city"].toString();
        item.deadline = QDate::fromString(obj["deadline"].toString(), Qt::ISODate);
        item.priority = obj["priority"].toInt();
        item.isDone = obj["isDone"].toBool();
        return item;
    }
};

#endif // TASKITEM_H