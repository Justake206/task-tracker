#include "TaskDialog.h"
// QFormLayout — компоновка «метка: поле» (ЛР4).
#include <QFormLayout>
// QLineEdit — однострочное поле.
#include <QLineEdit>
// QPlainTextEdit — многострочное поле (описание).
#include <QPlainTextEdit>
// QComboBox — выпадающий список (приоритет).
#include <QComboBox>
// QCalendarWidget — календарь выбора даты.
#include <QCalendarWidget>
// QDialogButtonBox — стандартные кнопки OK / Cancel.
#include <QDialogButtonBox>
// QVBoxLayout — вертикальная компоновка.
#include <QVBoxLayout>
// QPushButton — кнопки внутри QDialogButtonBox.
#include <QPushButton>
// QTableView — внутренняя таблица календаря.
#include <QTableView>
// QHeaderView — заголовки таблицы календаря.
#include <QHeaderView>
// QTextCharFormat — формат дат вне месяца.
#include <QTextCharFormat>

TaskDialog::TaskDialog(QWidget* parent, bool darkTheme) : QDialog(parent)
{
    setWindowTitle("Задача");
    resize(460, 560);

    auto* layout = new QVBoxLayout(this);
    auto* form = new QFormLayout();

    // 1. Название.
    m_titleEdit = new QLineEdit(this);
    m_titleEdit->setPlaceholderText("Например: Сходить в магазин");
    form->addRow("Название:", m_titleEdit);

    // 2. Описание.
    m_descEdit = new QPlainTextEdit(this);
    m_descEdit->setPlaceholderText("Детали задачи...");
    m_descEdit->setMaximumHeight(80);
    form->addRow("Описание:", m_descEdit);

    // 3. Город (для ЛР13 — погода).
    m_cityEdit = new QLineEdit(this);
    m_cityEdit->setText("Ставрополь");
    form->addRow("Город (для погоды):", m_cityEdit);

    // 4. Приоритет.
    m_priorityCombo = new QComboBox(this);
    m_priorityCombo->addItems({ "Обычная", "Важная (!)", "Срочная (!!)" });
    form->addRow("Приоритет:", m_priorityCombo);

    layout->addLayout(form);

    // 5. Календарь дедлайна.
    m_calendar = new QCalendarWidget(this);
    m_calendar->setGridVisible(true);
    m_calendar->setSelectedDate(QDate::currentDate());

    // Скрываем оба заголовка календаря — убираем белые квадраты
    // (в Windows-стиле QSS на QHeaderView::section не перекрывает нативную отрисовку).
    m_calendar->setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);
    m_calendar->setHorizontalHeaderFormat(QCalendarWidget::NoHorizontalHeader);

    layout->addWidget(m_calendar);

    // Кнопки OK / Cancel.
    m_buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(m_buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(m_buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(m_buttons);

    // Применить тему по флагу.
    applyTheme(darkTheme);
}

// ---------------------------------------------------------------
// Применение тёмной/светлой темы к диалогу и календарю
// ---------------------------------------------------------------
void TaskDialog::applyTheme(bool dark)
{
    if (dark) {
        setStyleSheet(R"(
            QDialog { background-color: #1e1e1e; color: #e0e0e0; }
            QLabel { color: #e0e0e0; }
            QLineEdit, QPlainTextEdit, QComboBox {
                background-color: #2d2d30; color: #e0e0e0;
                border: 1px solid #3c3c3c; border-radius: 6px; padding: 4px;
            }
            QPushButton {
                padding: 6px 14px; border-radius: 6px;
                background-color: #2d2d30; color: #e0e0e0; border: 1px solid #3c3c3c;
            }
            QPushButton:hover { background-color: #3a3a3d; border-color: #1abc9c; }
            QCalendarWidget QWidget { background-color: #2d2d30; color: #e0e0e0; }
            QCalendarWidget QTableView { background-color: #252526; color: #e0e0e0; gridline-color: #3c3c3c; }
            QCalendarWidget QAbstractItemView:enabled {
                background-color: #252526; color: #e0e0e0;
                selection-background-color: #1abc9c; selection-color: #ffffff;
            }
            QCalendarWidget QToolButton { background-color: #2d2d30; color: #e0e0e0; }
            QCalendarWidget QMenu { background-color: #252526; color: #e0e0e0; }
            QCalendarWidget QSpinBox { background-color: #2d2d30; color: #e0e0e0; }
        )");

        // Приглушить дни вне месяца (тёмный фон, серый текст).
        const QDate current = m_calendar->selectedDate();
        const QDate firstOfMonth(current.year(), current.month(), 1);
        QTextCharFormat outside;
        outside.setBackground(QColor("#1e1e1e"));
        outside.setForeground(QColor("#555555"));
        for (QDate d = firstOfMonth.addDays(-7); d < firstOfMonth; d = d.addDays(1))
            m_calendar->setDateTextFormat(d, outside);
        for (QDate d = firstOfMonth.addMonths(1);
            d < firstOfMonth.addMonths(1).addDays(7); d = d.addDays(1))
            m_calendar->setDateTextFormat(d, outside);
    }
    else {
        setStyleSheet(R"(
            QDialog { background-color: #f5f6fa; color: #2c3e50; }
            QLabel { color: #2c3e50; }
            QLineEdit, QPlainTextEdit, QComboBox {
                background-color: #ffffff; color: #2c3e50;
                border: 1px solid #bdc3c7; border-radius: 6px; padding: 4px;
            }
            QPushButton {
                padding: 6px 14px; border-radius: 6px;
                background-color: #ffffff; color: #2c3e50; border: 1px solid #bdc3c7;
            }
            QPushButton:hover { background-color: #ecf0f1; border-color: #2980b9; }
            QCalendarWidget QWidget { background-color: #ffffff; color: #2c3e50; }
            QCalendarWidget QTableView { background-color: #ffffff; color: #2c3e50; gridline-color: #bdc3c7; }
            QCalendarWidget QAbstractItemView:enabled {
                background-color: #ffffff; color: #2c3e50;
                selection-background-color: #2980b9; selection-color: #ffffff;
            }
            QCalendarWidget QToolButton { background-color: #ffffff; color: #2c3e50; }
            QCalendarWidget QMenu { background-color: #ffffff; color: #2c3e50; }
            QCalendarWidget QSpinBox { background-color: #ffffff; color: #2c3e50; }
        )");

        // Дни вне месяца — светлый фон, серый текст.
        const QDate current = m_calendar->selectedDate();
        const QDate firstOfMonth(current.year(), current.month(), 1);
        QTextCharFormat outside;
        outside.setBackground(QColor("#f5f6fa"));
        outside.setForeground(QColor("#95a5a6"));
        for (QDate d = firstOfMonth.addDays(-7); d < firstOfMonth; d = d.addDays(1))
            m_calendar->setDateTextFormat(d, outside);
        for (QDate d = firstOfMonth.addMonths(1);
            d < firstOfMonth.addMonths(1).addDays(7); d = d.addDays(1))
            m_calendar->setDateTextFormat(d, outside);
    }
}

void TaskDialog::setTask(const TaskItem& task)
{
    m_titleEdit->setText(task.title);
    m_descEdit->setPlainText(task.description);
    if (!task.city.isEmpty()) m_cityEdit->setText(task.city);
    m_priorityCombo->setCurrentIndex(task.priority);
    if (task.deadline.isValid()) m_calendar->setSelectedDate(task.deadline);
}

TaskItem TaskDialog::task() const
{
    TaskItem t;
    t.title = m_titleEdit->text().trimmed();
    t.description = m_descEdit->toPlainText().trimmed();
    t.city = m_cityEdit->text().trimmed();
    t.priority = m_priorityCombo->currentIndex();
    t.deadline = m_calendar->selectedDate();
    return t;
}