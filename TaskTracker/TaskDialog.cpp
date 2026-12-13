#include "TaskDialog.h"
// QFormLayout — компоновка «метка: поле» для формы (ЛР4).
#include <QFormLayout>
// QLineEdit — однострочное поле ввода (для названия и города).
#include <QLineEdit>
// QPlainTextEdit — многострочное поле (для описания).
#include <QPlainTextEdit>
// QComboBox — выпадающий список (для приоритета).
#include <QComboBox>
// QDateEdit — виджет выбора даты (для дедлайна).
#include <QDateEdit>
// QDialogButtonBox — стандартные кнопки OK/Cancel для диалога.
#include <QDialogButtonBox>
// QVBoxLayout — вертикальная компоновка.
#include <QVBoxLayout>
// QPushButton — кнопка (используется внутри QDialogButtonBox).
#include <QPushButton>

TaskDialog::TaskDialog(QWidget* parent) : QDialog(parent)
{
    setWindowTitle("Задача");
    resize(400, 350);

    auto* layout = new QVBoxLayout(this);
    auto* form = new QFormLayout();

    // 1. Название (ЛР5: поле для названия задачи).
    m_titleEdit = new QLineEdit(this);
    m_titleEdit->setPlaceholderText("Например: Сходить в магазин");
    form->addRow("Название:", m_titleEdit);

    // 2. Описание (ЛР5: многострочное поле).
    m_descEdit = new QPlainTextEdit(this);
    m_descEdit->setPlaceholderText("Детали задачи...");
    m_descEdit->setMaximumHeight(100);
    form->addRow("Описание:", m_descEdit);

    // 3. Город (ЛР13: для запроса погоды).
    m_cityEdit = new QLineEdit(this);
    m_cityEdit->setText("Ставрополь"); // По умолчанию
    form->addRow("Город (для погоды):", m_cityEdit);

    // 4. Приоритет (ЛР5: влияет на цвет в делегате).
    m_priorityCombo = new QComboBox(this);
    m_priorityCombo->addItems({ "Обычная", "Важная (!)", "Срочная (!!)" });
    form->addRow("Приоритет:", m_priorityCombo);

    // 5. Дедлайн (ЛР10: работа с датами).
    m_deadlineEdit = new QDateEdit(QDate::currentDate(), this);
    m_deadlineEdit->setCalendarPopup(true); // Красивый выпадающий календарь
    form->addRow("Дедлайн:", m_deadlineEdit);

    layout->addLayout(form);

    // Кнопки OK / Cancel (стандартные).
    m_buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(m_buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(m_buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(m_buttons);
}

void TaskDialog::setTask(const TaskItem& task)
{
    // Заполняем поля текущими значениями задачи (для режима редактирования).
    m_titleEdit->setText(task.title);
    m_descEdit->setPlainText(task.description);
    if (!task.city.isEmpty()) m_cityEdit->setText(task.city);
    m_priorityCombo->setCurrentIndex(task.priority);
    if (task.deadline.isValid()) m_deadlineEdit->setDate(task.deadline);
}

TaskItem TaskDialog::task() const
{
    // Собираем данные из полей в структуру TaskItem.
    TaskItem t;
    t.title = m_titleEdit->text().trimmed();
    t.description = m_descEdit->toPlainText().trimmed();
    t.city = m_cityEdit->text().trimmed();
    t.priority = m_priorityCombo->currentIndex();
    t.deadline = m_deadlineEdit->date();
    // isDone и id выставляются в MainWindow при сохранении
    return t;
}