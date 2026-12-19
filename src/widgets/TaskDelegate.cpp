// TaskDelegate.cpp — реализация делегата отрисовки задачи (ЛР5 + ЛР6): paint/sizeHint,
// цвета темы, чекбокс, приоритет, дедлайн, город.

#include "TaskDelegate.h"
// QPainter — рисование ячейки (ЛР6).
#include <QPainter>
// QApplication — доступ к стилю (чекбокс).
#include <QApplication>
// QDate — работа с дедлайном.
#include <QDate>

TaskDelegate::TaskDelegate(QObject* parent) : QStyledItemDelegate(parent) {}

// Установка цветов для тем.
void TaskDelegate::setThemeColors(const QColor& rowEven, const QColor& rowOdd,
    const QColor& text, const QColor& selected)
{
    m_rowEven = rowEven;
    m_rowOdd = rowOdd;
    m_text = text;
    m_selected = selected;
}

// Отрисовка одной задачи (ЛР5 + ЛР6).
void TaskDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option,
    const QModelIndex& index) const
{
    QString title = index.data(Qt::DisplayRole).toString();
    QString desc = index.data(Qt::UserRole + 1).toString();
    QString city = index.data(Qt::UserRole + 2).toString();
    QDate deadline = index.data(Qt::UserRole + 3).toDate();
    int priority = index.data(Qt::UserRole + 4).toInt();
    bool isDone = index.data(Qt::CheckStateRole).toInt() == Qt::Checked;

    QColor priorityColor = QColor("#2ecc71");
    if (priority == 1) priorityColor = QColor("#f39c12");
    if (priority == 2) priorityColor = QColor("#e74c3c");
    if (isDone) priorityColor = QColor("#7f8c8d");

    painter->save();
    const QRect r = option.rect;

    // 1. Фон ячейки: используем цвета текущей темы.
    if (option.state & QStyle::State_Selected) {
        painter->fillRect(r, m_selected);
    }
    else {
        painter->fillRect(r, (index.row() % 2 == 0) ? m_rowEven : m_rowOdd);
    }

    // 2. Полоска приоритета слева.
    painter->fillRect(QRect(r.left(), r.top(), 5, r.height()), priorityColor);

    // 3. Чекбокс.
    QRect checkRect(r.left() + 10, r.top() + (r.height() - 16) / 2, 16, 16);
    QStyleOptionButton checkOpt;
    checkOpt.rect = checkRect;
    checkOpt.state = isDone ? QStyle::State_On : QStyle::State_Off;
    checkOpt.state |= QStyle::State_Enabled;
    QApplication::style()->drawPrimitive(QStyle::PE_IndicatorCheckBox, &checkOpt, painter);

    // 4. Заголовок: цвет текста из темы, выполненные — серые и зачёркнутые.
    painter->setPen(isDone ? QColor("#7f8c8d") : m_text);
    QFont titleFont = painter->font();
    titleFont.setBold(true);
    titleFont.setStrikeOut(isDone);
    painter->setFont(titleFont);
    QRect titleRect = r.adjusted(35, 5, -100, -r.height() / 2);
    painter->drawText(titleRect, Qt::AlignLeft | Qt::AlignVCenter, title);

    // 5. Описание.
    if (!desc.isEmpty() && !isDone) {
        painter->setPen(QColor("#95a5a6"));
        QFont descFont = painter->font();
        descFont.setBold(false);
        descFont.setPointSize(9);
        painter->setFont(descFont);
        QRect descRect = r.adjusted(35, r.height() / 2, -100, -5);
        painter->drawText(descRect, Qt::AlignLeft | Qt::AlignTop, desc);
    }

    // 6. Дедлайн.
    if (deadline.isValid()) {
        painter->setPen(deadline < QDate::currentDate() && !isDone
            ? QColor("#e74c3c") : QColor("#95a5a6"));
        QFont dateFont = painter->font();
        dateFont.setPointSize(8);
        painter->setFont(dateFont);
        QRect dateRect(r.right() - 90, r.top(), 80, r.height());
        painter->drawText(dateRect, Qt::AlignRight | Qt::AlignVCenter,
            deadline.toString("dd.MM.yyyy"));
    }

    // 7. Город (без эмодзи — чтобы не зависеть от шрифта).
    if (!city.isEmpty() && !isDone) {
        painter->setPen(QColor("#3498db"));
        QFont cityFont = painter->font();
        cityFont.setPointSize(8);
        painter->setFont(cityFont);
        QRect cityRect(r.right() - 90, r.top(), 80, r.height() / 2);
        painter->drawText(cityRect, Qt::AlignRight | Qt::AlignVCenter, city);
    }

    painter->restore();
}

QSize TaskDelegate::sizeHint(const QStyleOptionViewItem& option,
    const QModelIndex& index) const
{
    Q_UNUSED(index);
    return QSize(option.rect.width(), 60);
}