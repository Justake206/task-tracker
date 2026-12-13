#include "TaskDelegate.h"
#include <QPainter>
#include <QApplication>
#include <QDate>

TaskDelegate::TaskDelegate(QObject* parent) : QStyledItemDelegate(parent) {}

void TaskDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    // Получаем данные через роли (передадим их из MainWindow)
    QString title = index.data(Qt::DisplayRole).toString();
    QString desc = index.data(Qt::UserRole + 1).toString();
    QString city = index.data(Qt::UserRole + 2).toString();
    QDate deadline = index.data(Qt::UserRole + 3).toDate();
    int priority = index.data(Qt::UserRole + 4).toInt();
    bool isDone = index.data(Qt::CheckStateRole).toInt() == Qt::Checked;

    // Цвета приоритета
    QColor priorityColor = QColor("#2ecc71"); // Зеленый (обычный)
    if (priority == 1) priorityColor = QColor("#f39c12"); // Оранжевый
    if (priority == 2) priorityColor = QColor("#e74c3c"); // Красный
    if (isDone) priorityColor = Qt::gray;

    painter->save();
    QRect r = option.rect;

    // 1. Фон (чередование строк для красоты)
    if (option.state & QStyle::State_Selected) {
        painter->fillRect(r, option.palette.highlight());
    }
    else {
        painter->fillRect(r, (index.row() % 2 == 0) ? QColor("#f9f9f9") : Qt::white);
    }

    // 2. Цветная полоска слева (ЛР6 - рисование)
    painter->fillRect(QRect(r.left(), r.top(), 5, r.height()), priorityColor);

    // 3. Чекбокс (сдвигаем отрисовку вправо)
    QRect checkRect(r.left() + 10, r.top() + (r.height() - 16) / 2, 16, 16);
    QStyleOptionButton checkOpt;
    checkOpt.rect = checkRect;
    checkOpt.state = isDone ? QStyle::State_On : QStyle::State_Off;
    checkOpt.state |= QStyle::State_Enabled;
    QApplication::style()->drawPrimitive(QStyle::PE_IndicatorCheckBox, &checkOpt, painter);

    // 4. Текст (Заголовок + Описание + Дата)
    painter->setPen(isDone ? Qt::gray : Qt::black);
    QFont titleFont = painter->font();
    titleFont.setBold(true);
    titleFont.setStrikeOut(isDone); // Зачеркиваем выполненные
    painter->setFont(titleFont);

    QRect titleRect = r.adjusted(35, 5, -100, -r.height() / 2);
    painter->drawText(titleRect, Qt::AlignLeft | Qt::AlignVCenter, title);

    // Описание (мелким шрифтом)
    if (!desc.isEmpty() && !isDone) {
        painter->setPen(QColor("#7f8c8d"));
        QFont descFont = painter->font();
        descFont.setBold(false);
        descFont.setPointSize(9);
        painter->setFont(descFont);
        QRect descRect = r.adjusted(35, r.height() / 2, -100, -5);
        painter->drawText(descRect, Qt::AlignLeft | Qt::AlignTop, desc);
    }

    // Дедлайн (справа)
    if (deadline.isValid()) {
        painter->setPen(deadline < QDate::currentDate() && !isDone ? QColor("#e74c3c") : QColor("#95a5a6"));
        QFont dateFont = painter->font();
        dateFont.setPointSize(8);
        painter->setFont(dateFont);
        QRect dateRect(r.right() - 90, r.top(), 80, r.height());
        painter->drawText(dateRect, Qt::AlignRight | Qt::AlignVCenter, deadline.toString("dd.MM.yyyy"));
    }

    // Город (ЛР13 - если есть)
    if (!city.isEmpty() && !isDone) {
        painter->setPen(QColor("#3498db"));
        QFont cityFont = painter->font();
        cityFont.setPointSize(8);
        painter->setFont(cityFont);
        QRect cityRect(r.right() - 90, r.top(), 80, r.height() / 2);
        painter->drawText(cityRect, Qt::AlignRight | Qt::AlignVCenter, "📍" + city);
    }

    painter->restore();
}

QSize TaskDelegate::sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    Q_UNUSED(index);
    // Делаем строки повыше, чтобы влезло описание
    return QSize(option.rect.width(), 60);
}