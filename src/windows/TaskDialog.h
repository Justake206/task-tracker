// TaskDialog.h — диалог добавления/редактирования задачи (ЛР4 + ЛР5): поля, календарь, тема.

#ifndef TASKDIALOG_H
#define TASKDIALOG_H

// QDialog — базовый класс диалога (ЛР4 + ЛР5).
#include <QDialog>
// TaskItem.h — структура данных задачи (ЛР10).
#include "TaskItem.h"

class QLineEdit;
class QPlainTextEdit;
class QComboBox;
class QCalendarWidget;
class QDialogButtonBox;

// Диалог добавления/редактирования задачи.
// Параметр darkTheme задаёт тёмную (true) или светлую (false) тему.
class TaskDialog : public QDialog
{
    Q_OBJECT

public:
    explicit TaskDialog(QWidget* parent = nullptr, bool darkTheme = true);

    void setTask(const TaskItem& task);
    TaskItem task() const;

private:
    void applyTheme(bool dark); // применить QSS темы

    QLineEdit* m_titleEdit;
    QPlainTextEdit* m_descEdit;
    QLineEdit* m_cityEdit;
    QComboBox* m_priorityCombo;
    QCalendarWidget* m_calendar;
    QDialogButtonBox* m_buttons;
};

#endif // TASKDIALOG_H