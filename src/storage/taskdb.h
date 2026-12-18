// taskdb.h — SQLite-хранилище (ЛР11): open/close, saveTasks/loadTasks.

#ifndef TASKDB_H
#define TASKDB_H

// QObject — базовый класс (ЛР11).
#include <QObject>
// QString — для пути и сообщений.
#include <QString>
// QList — для списка задач.
#include <QList>
// TaskItem.h — структура задачи.
#include "TaskItem.h"

class QSqlDatabase;

// Обёртка над QSqlDatabase для хранения задач в SQLite (ЛР11).
// Q_OBJECT не нужен: сигналов/слотов/свойств нет.
class TaskDb
{
public:
    explicit TaskDb();
    ~TaskDb();

    // Открыть/создать базу, создать таблицу, если нет (ЛР11).
    bool open(const QString& path, QString* error = nullptr);

    // Сохранить все задачи (удалить старые + вставить новые) в транзакции.
    bool saveTasks(const QList<TaskItem>& tasks, QString* error = nullptr);

    // Загрузить все задачи.
    bool loadTasks(QList<TaskItem>& tasks, QString* error = nullptr);

    // Закрыть соединение.
    void close();

private:
    QSqlDatabase* m_db = nullptr;
};

#endif // TASKDB_H