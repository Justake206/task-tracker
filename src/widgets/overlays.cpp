// overlays.cpp — реализация всплывающих уведомлений (ЛР8): анимация slide/fade,
// контрастный текст для тёмной и светлой темы.

#include "overlays.h"
// QDebug — вывод отладочной информации в консоль.
#include <QDebug>
// QEasingCurve — кривые анимации (плавность движения) (ЛР8).
#include <QEasingCurve>
// QGraphicsOpacityEffect — эффект прозрачности для дочерних виджетов (ЛР8).
#include <QGraphicsOpacityEffect>
// QLabel — текстовая метка (для текста уведомления).
#include <QLabel>
// QPaintEvent — событие перерисовки (нужно для paintEvent).
#include <QPaintEvent>
// QPainter — рисование на виджете (ЛР6).
#include <QPainter>
// QPauseAnimation — пауза в последовательности анимаций (ЛР8).
#include <QPauseAnimation>
// QPropertyAnimation — анимация свойств (geometry, opacity) (ЛР8).
#include <QPropertyAnimation>
// QPushButton — кнопка (для диалога закрытия).
#include <QPushButton>
// QSequentialAnimationGroup — последовательная группа анимаций (slide → pause → fade) (ЛР8).
#include <QSequentialAnimationGroup>
// QVBoxLayout — вертикальная компоновка.
#include <QVBoxLayout>

// ---------- NotificationWidget ----------

NotificationWidget::NotificationWidget(QWidget* parent)
    : QWidget(parent)
{
    auto* lay = new QVBoxLayout(this);
    lay->setContentsMargins(12, 10, 12, 10);

    m_label = new QLabel(this);
    m_label->setWordWrap(true);
    m_label->setFixedWidth(236);
    // Белый текст на тёмной плашке; прозрачный фон — плашку рисует paintEvent.
    // Так текст читается и в тёмной, и в светлой теме.
    m_label->setStyleSheet(QStringLiteral("color: #ffffff; background: transparent;"));
    lay->addWidget(m_label);

    // Эффект прозрачности для плавного исчезновения (ЛР8).
    m_opacity = new QGraphicsOpacityEffect(this);
    setGraphicsEffect(m_opacity);
    m_opacity->setOpacity(0.0);

    // Группа анимаций: slide → pause → fade (ЛР8).
    m_group = new QSequentialAnimationGroup(this);
    connect(m_group, &QSequentialAnimationGroup::finished, this, [this] {
        hide(); // По завершении всей цепочки скрываем уведомление.
        qDebug() << "[NOTIFY] группа завершена, уведомление скрыто";
        });

    qDebug() << "[CREATE] NotificationWidget";
}

void NotificationWidget::showAnimated(const QString& text, int slideMs, int holdMs, int fadeMs)
{
    if (!parentWidget())
        return;

    m_label->setText(text);

    // Размер под текст и позиция: старт ЗА правой границей родителя.
    const int h = m_label->sizeHint().height() + 20;
    setFixedSize(260, h);

    const QRect target(parentWidget()->width() - width() - 12, 12, width(), h);
    const QRect offscreen(parentWidget()->width(), 12, width(), h);

    setGeometry(offscreen);
    m_opacity->setOpacity(1.0);
    raise();
    show();

    // Пересобираем группу: slide -> pause -> fade.
    m_group->clear(); // удаляет прошлые дочерние анимации

    // 1. Анимация выезда (geometry) (ЛР8).
    auto* slide = new QPropertyAnimation(this, "geometry");
    slide->setDuration(slideMs);
    slide->setStartValue(offscreen);
    slide->setEndValue(target);
    slide->setEasingCurve(QEasingCurve::OutCubic); // быстрый выезд с доводкой

    // 2. Пауза (держим уведомление на экране) (ЛР8).
    auto* pause = new QPauseAnimation(holdMs);

    // 3. Анимация исчезновения (opacity) (ЛР8).
    auto* fade = new QPropertyAnimation(m_opacity, "opacity");
    fade->setDuration(fadeMs);
    fade->setStartValue(1.0);
    fade->setEndValue(0.0);
    fade->setEasingCurve(QEasingCurve::InQuad);

    m_group->addAnimation(slide);
    m_group->addAnimation(pause);
    m_group->addAnimation(fade);
    m_group->start();

    qDebug() << "[NOTIFY] показ: slide" << slideMs << "мс, hold" << holdMs
        << "мс, fade" << fadeMs << "мс";
}

void NotificationWidget::paintEvent(QPaintEvent* /*event*/)
{
    // ЛР6: Рисуем скруглённый прямоугольник — тёмная плашка.
    // Белый текст (m_label) на ней читается в любой теме.
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(44, 62, 80, 235));
    p.drawRoundedRect(rect(), 10, 10);
}

// ---------- FadeDialog ----------

FadeDialog::FadeDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("Диалог с плавным появлением"));

    auto* lay = new QVBoxLayout(this);
    auto* label = new QLabel(QStringLiteral("Я появился через анимацию windowOpacity.\n"
        "Закрой меня кнопкой — будет плавное исчезновение."), this);
    auto* ok = new QPushButton(QStringLiteral("Закрыть (fade out)"), this);
    lay->addWidget(label);
    lay->addWidget(ok);

    connect(ok, &QPushButton::clicked, this, &FadeDialog::fadeOutAndClose);

    qDebug() << "[CREATE] FadeDialog";
}

void FadeDialog::showAnimated()
{
    // ЛР8: windowOpacity работает только у окон верхнего уровня (диалог).
    setWindowOpacity(0.0);
    show();

    auto* a = new QPropertyAnimation(this, "windowOpacity", this);
    a->setDuration(400);
    a->setStartValue(0.0);
    a->setEndValue(1.0);
    a->setEasingCurve(QEasingCurve::InOutQuad);
    a->start(QAbstractAnimation::DeleteWhenStopped);

    qDebug() << "[DIALOG] fade in (windowOpacity 0->1)";
}

void FadeDialog::fadeOutAndClose()
{
    auto* a = new QPropertyAnimation(this, "windowOpacity", this);
    a->setDuration(300);
    a->setStartValue(windowOpacity());
    a->setEndValue(0.0);
    a->setEasingCurve(QEasingCurve::OutQuad);

    connect(a, &QPropertyAnimation::finished, this, [this] {
        hide();
        setWindowOpacity(1.0); // вернуть непрозрачность к следующему показу
        });

    a->start(QAbstractAnimation::DeleteWhenStopped);
    qDebug() << "[DIALOG] fade out (windowOpacity ->0)";
}