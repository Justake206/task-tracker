#include "MainWindow.h"
#include "TaskDelegate.h"
#include "ProgressCanvas.h"
#include "digitfilter.h"
#include "hotkeyfilter.h"
#include "spinner.h"
#include "overlays.h"

#include <QListView>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QCheckBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QDebug>
#include <QColor>
#include <QCloseEvent>
#include <QMessageBox>
#include <QShortcut>
#include <QApplication>
#include <QInputDialog>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , m_model(nullptr), m_view(nullptr), m_delegate(nullptr)
    , m_input(nullptr), m_minutesEdit(nullptr), m_priorityBox(nullptr)
    , m_addBtn(nullptr), m_removeBtn(nullptr), m_clearBtn(nullptr)
    , m_statusLabel(nullptr), m_canvas(nullptr)
    , m_filterCheck(nullptr), m_digitFilter(nullptr), m_hotkeyFilter(nullptr)
    , m_spinner(nullptr), m_note(nullptr), m_dialog(nullptr)
{
    setupUi();

    // ЛР3: таймер напоминаний (по умолчанию выключен)
    m_timer.setInterval(3000);
    m_timerConn = connect(&m_timer, &QTimer::timeout, this, &MainWindow::onTimerTimeout);

    // ЛР7: фильтр цифр на поле «минуты»
    m_digitFilter = new DigitFilter(this);
    m_minutesEdit->installEventFilter(m_digitFilter);
    connect(m_digitFilter, &DigitFilter::inputBlocked, this, [this](const QString& reason) {
        ++m_blockedCount;
        m_statusLabel->setText(QStringLiteral("Заблокировано: %1 (всего: %2)")
            .arg(reason).arg(m_blockedCount));
        log(QStringLiteral("[BLOCK] %1").arg(reason));
        });

    // ЛР7: фильтр хоткеев на qApp (Ctrl+F)
    m_hotkeyFilter = new HotkeyFilter(this);
    qApp->installEventFilter(m_hotkeyFilter);
    connect(m_hotkeyFilter, &HotkeyFilter::findRequested, this, &MainWindow::onFind);

    // ЛР7: Ctrl+S и Ctrl+N через QShortcut
    auto* scSave = new QShortcut(QKeySequence::Save, this);
    scSave->setContext(Qt::ApplicationShortcut);
    connect(scSave, &QShortcut::activated, this, &MainWindow::onSave);

    auto* scNew = new QShortcut(QKeySequence::New, this);
    scNew->setContext(Qt::ApplicationShortcut);
    connect(scNew, &QShortcut::activated, this, &MainWindow::onNew);

    // ЛР8: таймер «синхронизации» (однократный, 2 сек)
    m_syncTimer.setSingleShot(true);
    m_syncTimer.setInterval(2000);
    connect(&m_syncTimer, &QTimer::timeout, this, &MainWindow::finishSync);

    refreshStatus();
    updateProgress();
    qDebug() << "[INIT] Task Tracker + ЛР3–8";
}

MainWindow::~MainWindow()
{
    m_timer.stop();
    qDebug() << "[DESTROY] MainWindow";
}

void MainWindow::setupUi()
{
    setWindowTitle(QStringLiteral("Task Tracker — сквозной проект (ЛР3–8)"));
    resize(900, 680);

    auto* central = new QWidget(this);
    setCentralWidget(central);
    auto* root = new QVBoxLayout(central);
    root->setContentsMargins(12, 12, 12, 12);
    root->setSpacing(8);

    // ЛР4 + ЛР7: форма ввода (название, приоритет, минуты)
    auto* form = new QFormLayout();
    m_input = new QLineEdit(this);
    m_input->setPlaceholderText(QStringLiteral("Название задачи..."));

    m_priorityBox = new QComboBox(this);
    m_priorityBox->addItems({ "Обычная", "Важная (!)", "Срочная (!!)" });

    m_minutesEdit = new QLineEdit(this);
    m_minutesEdit->setPlaceholderText(QStringLiteral("минут (только цифры)"));
    m_minutesEdit->setFixedWidth(150);
    m_minutesEdit->setObjectName("minutesEdit");

    m_addBtn = new QPushButton(QStringLiteral("Добавить"), this);

    auto* inputRow = new QHBoxLayout();
    inputRow->addWidget(m_input, 1);
    inputRow->addWidget(m_priorityBox);
    inputRow->addWidget(m_minutesEdit);
    inputRow->addWidget(m_addBtn);
    form->addRow(QStringLiteral("Новая задача:"), inputRow);
    root->addLayout(form);

    // ЛР7: переключатель фильтра цифр
    m_filterCheck = new QCheckBox(QStringLiteral("Фильтр цифр включён"), this);
    m_filterCheck->setChecked(true);
    connect(m_filterCheck, &QCheckBox::toggled, this, &MainWindow::toggleDigitFilter);
    root->addWidget(m_filterCheck);

    // ЛР5: список задач
    m_model = new QStringListModel(this);
    m_model->setStringList({ "Купить хлеб", "Сделать ЛР8", "Сдать отчёт (!!)" });

    m_view = new QListView(this);
    m_view->setModel(m_model);
    m_delegate = new TaskDelegate(this);
    m_view->setItemDelegate(m_delegate);
    m_view->setEditTriggers(QAbstractItemView::DoubleClicked);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    root->addWidget(m_view, 1);

    // ЛР3/4/7/8: панель кнопок
    auto* btnRow = new QHBoxLayout();
    m_removeBtn = new QPushButton(QStringLiteral("Удалить"), this);
    m_clearBtn = new QPushButton(QStringLiteral("Очистить"), this);
    auto* btnAddPriority = new QPushButton(QStringLiteral("+ Приоритет"), this);
    auto* btnTimer = new QPushButton(QStringLiteral("Старт/Стоп таймер"), this);
    auto* btnSave = new QPushButton(QStringLiteral("Сохранить (Ctrl+S)"), this);
    auto* btnNew = new QPushButton(QStringLiteral("Новый (Ctrl+N)"), this);
    auto* btnFind = new QPushButton(QStringLiteral("Поиск (Ctrl+F)"), this);
    auto* btnSync = new QPushButton(QStringLiteral("Синхронизация"), this); // ЛР8
    auto* btnAbout = new QPushButton(QStringLiteral("О программе"), this);  // ЛР8

    btnRow->addWidget(m_removeBtn);
    btnRow->addWidget(m_clearBtn);
    btnRow->addWidget(btnAddPriority);
    btnRow->addWidget(btnTimer);
    btnRow->addWidget(btnSave);
    btnRow->addWidget(btnNew);
    btnRow->addWidget(btnFind);
    btnRow->addWidget(btnSync);
    btnRow->addWidget(btnAbout);
    btnRow->addStretch();
    root->addLayout(btnRow);

    // ЛР6: прогресс
    auto* bottomRow = new QHBoxLayout();
    m_canvas = new ProgressCanvas(this);
    m_statusLabel = new QLabel(QStringLiteral("Готово"), this);
    bottomRow->addWidget(m_canvas);
    bottomRow->addWidget(m_statusLabel, 1);
    root->addLayout(bottomRow);

    // ЛР8: спиннер (по центру поверх списка? — размещаем в правом нижнем углу сцены)
    m_spinner = new SpinnerWidget(this);
    m_spinner->move(width() - m_spinner->width() - 16, height() - m_spinner->height() - 16);

    // ЛР8: уведомление и диалог
    m_note = new NotificationWidget(this);
    m_note->hide();
    m_dialog = new FadeDialog(this);

    // Соединения
    connect(m_addBtn, &QPushButton::clicked, this, &MainWindow::addTask);
    connect(m_input, &QLineEdit::returnPressed, this, &MainWindow::addTask);
    connect(m_removeBtn, &QPushButton::clicked, this, &MainWindow::removeTask);
    connect(m_clearBtn, &QPushButton::clicked, this, &MainWindow::clearTasks);
    connect(btnAddPriority, &QPushButton::clicked, this, &MainWindow::addDynamicPriority);
    connect(btnTimer, &QPushButton::clicked, this, &MainWindow::toggleTimer);
    connect(btnSave, &QPushButton::clicked, this, &MainWindow::onSave);
    connect(btnNew, &QPushButton::clicked, this, &MainWindow::onNew);
    connect(btnFind, &QPushButton::clicked, this, &MainWindow::onFind);
    connect(btnSync, &QPushButton::clicked, this, &MainWindow::startSync);
    connect(btnAbout, &QPushButton::clicked, this, &MainWindow::showAbout);
}

// ---------- ЛР7: event() и closeEvent() ----------

bool MainWindow::event(QEvent* e)
{
    if (e->type() == QEvent::KeyPress) {
        auto* ke = static_cast<QKeyEvent*>(e);
        if (ke->modifiers() & Qt::ControlModifier) {
            qDebug() << "[EVENT] MainWindow::event: Ctrl+key =" << ke->key();
        }
    }
    return QMainWindow::event(e);
}

void MainWindow::closeEvent(QCloseEvent* e)
{
    const auto reply = QMessageBox::question(
        this, "Закрытие", "Точно закрыть приложение?",
        QMessageBox::Yes | QMessageBox::No);
    if (reply == QMessageBox::Yes) {
        e->accept();
    }
    else {
        e->ignore();
    }
}

// ---------- ЛР7: фильтр, хоткеи ----------

void MainWindow::toggleDigitFilter(bool on)
{
    if (on) {
        m_minutesEdit->installEventFilter(m_digitFilter);
        log(QStringLiteral("[FILTER] Цифровой фильтр ВКЛЮЧЁН"));
    }
    else {
        m_minutesEdit->removeEventFilter(m_digitFilter);
        log(QStringLiteral("[FILTER] Цифровой фильтр ВЫКЛЮЧЕН"));
    }
    m_minutesEdit->clear();
}

void MainWindow::onSave()
{
    log(QStringLiteral("[HOTKEY] Ctrl+S: сохранение"));
    showNotification(QStringLiteral("Задачи сохранены (демо)"));
}

void MainWindow::onNew()
{
    log(QStringLiteral("[HOTKEY] Ctrl+N: новая задача"));
    m_input->clear();
    m_minutesEdit->clear();
    m_input->setFocus();
}

void MainWindow::onFind()
{
    log(QStringLiteral("[HOTKEY] Ctrl+F: поиск"));
    bool ok = false;
    const QString query = QInputDialog::getText(this, "Поиск", "Введите текст:",
        QLineEdit::Normal, "", &ok);
    if (!ok || query.isEmpty()) return;

    for (int i = 0; i < m_model->rowCount(); ++i) {
        const QString t = m_model->data(m_model->index(i, 0)).toString();
        if (t.contains(query, Qt::CaseInsensitive)) {
            m_view->setCurrentIndex(m_model->index(i, 0));
            m_statusLabel->setText(QStringLiteral("Найдено: %1").arg(t));
            return;
        }
    }
    m_statusLabel->setText(QStringLiteral("Не найдено: %1").arg(query));
}

// ---------- ЛР3: таймер напоминаний ----------

void MainWindow::toggleTimer()
{
    if (m_timer.isActive()) {
        m_timer.stop();
        m_canvas->setColor(QColor("#3498db"));
        m_statusLabel->setText(QStringLiteral("Напоминания: ВЫКЛ"));
        log(QStringLiteral("[TIMER] Напоминания остановлены"));
    }
    else {
        m_timer.start();
        m_statusLabel->setText(QStringLiteral("Напоминания: ВКЛ (каждые 3 сек)"));
        log(QStringLiteral("[TIMER] Напоминания запущены"));
    }
    refreshStatus();
}

void MainWindow::onTimerTimeout()
{
    bool hasUrgent = false;
    for (int i = 0; i < m_model->rowCount(); ++i) {
        const QString t = m_model->data(m_model->index(i, 0)).toString();
        if (t.contains("(!!)")) { hasUrgent = true; break; }
    }
    if (hasUrgent) {
        m_blinkPhase = !m_blinkPhase;
        m_canvas->setColor(m_blinkPhase ? QColor("#e74c3c") : QColor("#3498db"));
        m_statusLabel->setText(QStringLiteral("⚠ ВНИМАНИЕ: есть срочные задачи!"));
        log(QStringLiteral("[TIMER] Тик: срочные есть, мигание %1")
            .arg(m_blinkPhase ? "красный" : "синий"));
    }
    else {
        m_blinkPhase = false;
        m_canvas->setColor(QColor("#3498db"));
        m_statusLabel->setText(QStringLiteral("Напоминания: ВКЛ | Срочных нет"));
        log(QStringLiteral("[TIMER] Тик: срочных нет"));
    }
}

// ---------- ЛР3: динамическая кнопка ----------

void MainWindow::addDynamicPriority()
{
    auto* btn = new QPushButton(QStringLiteral("Срочно!"), this);
    btn->setStyleSheet("background-color: #e74c3c; color: white;");
    btn->setFixedSize(90, 28);

    QMetaObject::Connection conn = connect(btn, &QPushButton::clicked, this, [this]() {
        if (m_model->rowCount() == 0) return;
        QModelIndex idx = m_view->currentIndex();
        if (!idx.isValid()) idx = m_model->index(0, 0);
        QString t = idx.data().toString();
        if (!t.contains("(!!)")) {
            t += " (!!)";
            m_model->setData(idx, t, Qt::EditRole);
            log(QStringLiteral("[DYNAMIC] Отмечено срочным: %1").arg(t));
            updateProgress();
            showNotification(QStringLiteral("Задача помечена срочной"));
        }
        });

    // Вставляем в панель кнопок
    auto* root = qobject_cast<QVBoxLayout*>(centralWidget()->layout());
    if (root) {
        for (int i = 0; i < root->count(); ++i) {
            if (auto* h = qobject_cast<QHBoxLayout*>(root->itemAt(i)->layout())) {
                if (h->indexOf(m_removeBtn) >= 0) {
                    h->insertWidget(2, btn);
                    break;
                }
            }
        }
    }

    QTimer::singleShot(5000, this, [btn, conn]() {
        disconnect(conn);
        btn->deleteLater();
        });
    log(QStringLiteral("[DYNAMIC] Кнопка «Срочно!» создана (исчезнет через 5 сек)"));
}

// ---------- ЛР5: CRUD ----------

void MainWindow::addTask()
{
    QString text = m_input->text().trimmed();
    if (text.isEmpty()) return;

    const int prio = m_priorityBox->currentIndex();
    if (prio == 1) text += " (!)";
    else if (prio == 2) text += " (!!)";

    const QString minutes = m_minutesEdit->text();
    if (!minutes.isEmpty()) text += QStringLiteral(" [%1 мин]").arg(minutes);

    const int row = m_model->rowCount();
    m_model->insertRow(row);
    m_model->setData(m_model->index(row, 0), text, Qt::EditRole);
    m_input->clear();
    m_minutesEdit->clear();
    refreshStatus();
    updateProgress();
    log(QStringLiteral("[CRUD] addTask: %1").arg(text));
    showNotification(QStringLiteral("Задача добавлена"));
}

void MainWindow::removeTask()
{
    const QModelIndex idx = m_view->currentIndex();
    if (!idx.isValid()) return;
    const QString removed = idx.data().toString();
    m_model->removeRow(idx.row());
    refreshStatus();
    updateProgress();
    log(QStringLiteral("[CRUD] removeTask: %1").arg(removed));
    showNotification(QStringLiteral("Задача удалена"));
}

void MainWindow::clearTasks()
{
    if (m_model->rowCount() == 0) return;
    m_model->setStringList({});
    refreshStatus();
    updateProgress();
    log(QStringLiteral("[CRUD] clearTasks"));
    showNotification(QStringLiteral("Список очищен"));
}

// ---------- ЛР6: прогресс ----------

void MainWindow::updateProgress()
{
    const int total = m_model->rowCount();
    int completed = 0;
    for (int i = 0; i < total; ++i) {
        const QString t = m_model->data(m_model->index(i, 0)).toString();
        if (!t.contains("!")) ++completed;
    }
    m_canvas->setProgress(completed, total);
}

// ---------- ЛР8: синхронизация (спиннер + fade) ----------

void MainWindow::startSync()
{
    log(QStringLiteral("[SYNC] синхронизация: спиннер fade in + старт"));
    m_spinner->fadeIn(250);
    m_spinner->startSpin();
    m_syncTimer.start();
    m_statusLabel->setText(QStringLiteral("Синхронизация..."));
}

void MainWindow::finishSync()
{
    log(QStringLiteral("[SYNC] синхронизация завершена: спиннер fade out"));
    m_spinner->fadeOut(300);
    m_spinner->stopSpin();
    m_statusLabel->setText(QStringLiteral("Синхронизация завершена"));
    showNotification(QStringLiteral("Синхронизация завершена"));
}

void MainWindow::showAbout()
{
    m_dialog->showAnimated();
    log(QStringLiteral("[DIALOG] О программе (fade in windowOpacity)"));
}

// ---------- ЛР8: уведомление ----------

void MainWindow::showNotification(const QString& text)
{
    m_note->showAnimated(text);
}

// ---------- вспомогательное ----------

void MainWindow::refreshStatus()
{
    if (!m_model || !m_statusLabel) return;
    int urgent = 0;
    for (int i = 0; i < m_model->rowCount(); ++i)
        if (m_model->data(m_model->index(i, 0)).toString().contains("(!!)")) ++urgent;

    m_statusLabel->setText(QStringLiteral("Задач: %1 | Таймер: %2 | Срочных: %3")
        .arg(m_model->rowCount())
        .arg(m_timer.isActive() ? "ВКЛ" : "ВЫКЛ")
        .arg(urgent));
}

void MainWindow::log(const QString& line)
{
    qDebug().noquote() << line;
}