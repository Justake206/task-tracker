#include "test_simple.h"
// TaskItem.h — структура задачи (ЛР10).
#include "../TaskTracker/TaskItem.h"
// taskdb.h — SQLite-хранилище (ЛР11).
#include "../TaskTracker/taskdb.h"
// QDebug — вывод результатов.
#include <QDebug>
// QDate — для тестового дедлайна.
#include <QDate>

bool runSelfTests()
{
    bool ok = true;

    // --- Тест 1: сериализация TaskItem в JSON и обратно (ЛР10). ---
    {
        TaskItem t;
        t.title = "Тестовая задача";
        t.description = "Описание";
        t.city = "Ставрополь";
        t.deadline = QDate(2026, 12, 31);
        t.priority = 2;
        t.isDone = true;

        const QJsonObject json = t.toJson();
        const TaskItem loaded = TaskItem::fromJson(json);

        const bool pass = loaded.title == t.title
                          && loaded.description == t.description
                          && loaded.city == t.city
                          && loaded.deadline == t.deadline
                          && loaded.priority == t.priority
                          && loaded.isDone == t.isDone;

        qInfo() << "[TEST] TaskItem JSON:" << (pass ? "OK" : "FAIL");
        ok = ok && pass;
    }

    // --- Тест 2: SQLite (in-memory) — сохранение и загрузка (ЛР11). ---
    {
        TaskDb db;
        QString error;
        const bool opened = db.open(":memory:", &error);
        qInfo() << "[TEST] TaskDb open:" << (opened ? "OK" : "FAIL") << error;
        ok = ok && opened;

        if (opened) {
            QList<TaskItem> tasks;
            TaskItem t1;
            t1.title = "Первая";
            t1.priority = 1;
            t1.isDone = false;
            TaskItem t2;
            t2.title = "Вторая";
            t2.isDone = true;
            tasks << t1 << t2;

            const bool saved = db.saveTasks(tasks, &error);
            qInfo() << "[TEST] TaskDb save:" << (saved ? "OK" : "FAIL") << error;
            ok = ok && saved;

            QList<TaskItem> loaded;
            const bool loadedOk = db.loadTasks(loaded, &error);
            qInfo() << "[TEST] TaskDb load:" << (loadedOk ? "OK" : "FAIL") << error;
            ok = ok && loadedOk;

            const bool match = loaded.size() == 2
                               && loaded[0].title == "Первая"
                               && loaded[1].isDone == true;
            qInfo() << "[TEST] TaskDb match:" << (match ? "OK" : "FAIL");
            ok = ok && match;

            db.close();
        }
    }

    qInfo() << "[TEST] Итог:" << (ok ? "ВСЕ ТЕСТЫ ПРОЙДЕНЫ" : "ЕСТЬ ОШИБКИ");
    return ok;
}