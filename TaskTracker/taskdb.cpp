#include "taskdb.h"
// QSqlDatabase — подключение к SQLite (ЛР11).
#include <QSqlDatabase>
// QSqlQuery — выполнение запросов (ЛР11).
#include <QSqlQuery>
// QSqlError — текст ошибки (ЛР11).
#include <QSqlError>
// QSqlRecord — строка результата.
#include <QSqlRecord>
// QVariant — значения полей.
#include <QVariant>

TaskDb::TaskDb() {}

TaskDb::~TaskDb()
{
    close();
}

void TaskDb::close()
{
    if (m_db) {
        m_db->close();
        delete m_db;
        m_db = nullptr;
    }
    QSqlDatabase::removeDatabase("taskdb_connection");
}

bool TaskDb::open(const QString& path, QString* error)
{
    // ЛР11: драйвер SQLite.
    if (!QSqlDatabase::isDriverAvailable("QSQLITE")) {
        if (error) *error = "Драйвер QSQLITE недоступен";
        return false;
    }

    m_db = new QSqlDatabase(QSqlDatabase::addDatabase("QSQLITE", "taskdb_connection"));
    m_db->setDatabaseName(path);

    if (!m_db->open()) {
        if (error) *error = m_db->lastError().text();
        return false;
    }

    // ЛР11: создание таблицы (IF NOT EXISTS — не ломает при повторном запуске).
    QSqlQuery query(*m_db);
    const QString create = QStringLiteral(
        "CREATE TABLE IF NOT EXISTS tasks ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "title TEXT NOT NULL,"
        "description TEXT,"
        "city TEXT,"
        "deadline TEXT,"
        "priority INTEGER DEFAULT 0,"
        "isDone INTEGER DEFAULT 0)");
    if (!query.exec(create)) {
        if (error) *error = query.lastError().text();
        return false;
    }
    return true;
}

bool TaskDb::saveTasks(const QList<TaskItem>& tasks, QString* error)
{
    if (!m_db || !m_db->isOpen()) {
        if (error) *error = "База не открыта";
        return false;
    }

    // ЛР11: транзакция — либо все задачи сохранятся, либо ни одной.
    if (!m_db->transaction()) {
        if (error) *error = m_db->lastError().text();
        return false;
    }

    QSqlQuery query(*m_db);
    // Очищаем старые задачи.
    if (!query.exec("DELETE FROM tasks")) {
        if (error) *error = query.lastError().text();
        m_db->rollback();
        return false;
    }

    // Вставляем новые.
    query.prepare("INSERT INTO tasks (title, description, city, deadline, priority, isDone) "
        "VALUES (?, ?, ?, ?, ?, ?)");
    for (const TaskItem& t : tasks) {
        query.bindValue(0, t.title);
        query.bindValue(1, t.description);
        query.bindValue(2, t.city);
        query.bindValue(3, t.deadline.toString(Qt::ISODate));
        query.bindValue(4, t.priority);
        query.bindValue(5, t.isDone ? 1 : 0);
        if (!query.exec()) {
            if (error) *error = query.lastError().text();
            m_db->rollback();
            return false;
        }
    }

    if (!m_db->commit()) {
        if (error) *error = m_db->lastError().text();
        return false;
    }
    return true;
}

bool TaskDb::loadTasks(QList<TaskItem>& tasks, QString* error)
{
    if (!m_db || !m_db->isOpen()) {
        if (error) *error = "База не открыта";
        return false;
    }

    QSqlQuery query(*m_db);
    if (!query.exec("SELECT title, description, city, deadline, priority, isDone FROM tasks")) {
        if (error) *error = query.lastError().text();
        return false;
    }

    tasks.clear();
    while (query.next()) {
        TaskItem t;
        t.title = query.value(0).toString();
        t.description = query.value(1).toString();
        t.city = query.value(2).toString();
        t.deadline = QDate::fromString(query.value(3).toString(), Qt::ISODate);
        t.priority = query.value(4).toInt();
        t.isDone = query.value(5).toInt() != 0;
        tasks.append(t);
    }
    return true;
}