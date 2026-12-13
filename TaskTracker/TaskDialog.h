#ifndef TASKDIALOG_H
#define TASKDIALOG_H

// QDialog — базовый класс для диалоговых окон.
#include <QDialog>
// TaskItem.h — структура данных задачи (поля: title, description, city, deadline, priority).
#include "TaskItem.h"

// Forward declarations (предварительные объявления) для классов Qt,
// которые используются только как указатели (чтобы не тянуть их заголовки в .h).
class QLineEdit;
class QPlainTextEdit;
class QComboBox;
class QDateEdit;
class QDialogButtonBox;

// TaskDialog — диалоговое окно для добавления или редактирования задачи.
// Включает поля: название, описание, город, приоритет, дедлайн.
class TaskDialog : public QDialog
{
    Q_OBJECT

public:
    explicit TaskDialog(QWidget* parent = nullptr);

    // setTask() — заполнить поля диалога данными существующей задачи (для редактирования).
    // ЛР5: редактирование задачи.
    void setTask(const TaskItem& task);

    // task() — собрать данные из полей и вернуть новую задачу.
    TaskItem task() const;

private:
    // Указатели на виджеты полей ввода.
    QLineEdit* m_titleEdit;            // Поле для названия.
    QPlainTextEdit* m_descEdit;        // Поле для описания (многострочное).
    QLineEdit* m_cityEdit;             // Поле для города (ЛР13 - погода).
    QComboBox* m_priorityCombo;        // Выбор приоритета (Обычная/Важная/Срочная).
    QDateEdit* m_deadlineEdit;         // Выбор даты (дедлайн).
    QDialogButtonBox* m_buttons;       // Кнопки OK / Cancel.
};

#endif // TASKDIALOG_H