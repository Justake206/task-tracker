#include "MainWindow.h"
#include "TaskDelegate.h"
#include "ProgressCanvas.h"

#include <QListView>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QDebug>
#include <QColor>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , m_model(nullptr), m_view(nullptr), m_delegate(nullptr)
    , m_input(nullptr), m_priorityBox(nullptr)
    , m_addBtn(nullptr), m_removeBtn(nullptr), m_clearBtn(nullptr)
    , m_statusLabel(nullptr), m_canvas(nullptr)
{
    setupUi();

    // ЛР3: таймер напоминаний (по умолчанию выключен, интервал 3 сек)
    m_timer.setInterval(3000);
    m_timerConn = connect(&m_timer, &QTimer::timeout, this, &MainWindow::onTimerTimeout);

    refreshStatus();
    updateProgress();
    qDebug() << "[INIT] Task Tracker готов. Таймер напоминаний: выкл.";
}

MainWindow::~MainWindow()
{
    m_timer.stop();
    qDebug() << "[DESTROY] MainWindow";
}

void MainWindow::setupUi()
{
    setWindowTitle(QStringLiteral("Task Tracker — сквозной проект (ЛР3–6)"));
    resize(800, 600);

    auto* central = new QWidget(this);
    setCentralWidget(central);
    auto* root = new QVBoxLayout(central);
    root->setContentsMargins(12, 12, 12, 12); // ЛР4
    root->setSpacing(8);

    // 1. Форма ввода (ЛР4: QFormLayout + addStretch для кнопки)
    auto* form = new QFormLayout();
    m_input = new QLineEdit(this);
    m_input->setPlaceholderText(QStringLiteral("Название задачи..."));

    m_priorityBox = new QComboBox(this);
    m_priorityBox->addItems({ "Обычная", "Важная (!)", "Срочная (!!)" });

    m_addBtn = new QPushButton(QStringLiteral("Добавить"), this);

    auto* inputRow = new QHBoxLayout();
    inputRow->addWidget(m_input, 1);
    inputRow->addWidget(m_priorityBox);
    inputRow->addWidget(m_addBtn);
    form->addRow(QStringLiteral("Новая задача:"), inputRow);
    root->addLayout(form);

    // 2. Список задач (ЛР5: Model-View + делегат)
    m_model = new QStringListModel(this);
    m_model->setStringList({ "Купить хлеб", "Сделать ЛР3", "Сдать отчёт (!!)" });

    m_view = new QListView(this);
    m_view->setModel(m_model);
    m_delegate = new TaskDelegate(this);
    m_view->setItemDelegate(m_delegate);
    m_view->setEditTriggers(QAbstractItemView::DoubleClicked);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);

    root->addWidget(m_view, 1); // ЛР4: view тянется

    // 3. Панель CRUD + динамические (ЛР3 + ЛР4: addStretch)
    auto* btnRow = new QHBoxLayout();
    m_removeBtn = new QPushButton(QStringLiteral("Удалить"), this);
    m_clearBtn = new QPushButton(QStringLiteral("Очистить"), this);
    auto* btnAddPriority = new QPushButton(QStringLiteral("+ Приоритет"), this);
    auto* btnTimer = new QPushButton(QStringLiteral("Старт/Стоп таймер"), this);

    btnRow->addWidget(m_removeBtn);
    btnRow->addWidget(m_clearBtn);
    btnRow->addWidget(btnAddPriority);
    btnRow->addWidget(btnTimer);
    btnRow->addStretch(); // прижимаем влево
    root->addLayout(btnRow);

    // 4. Прогресс + статус (ЛР6)
    auto* bottomRow = new QHBoxLayout();
    m_canvas = new ProgressCanvas(this);
    m_statusLabel = new QLabel(QStringLiteral("Готово"), this);
    bottomRow->addWidget(m_canvas);
    bottomRow->addWidget(m_statusLabel, 1);
    root->addLayout(bottomRow);

    // Соединения (ЛР1/ЛР3: указатели на методы + контекст this)
    connect(m_addBtn, &QPushButton::clicked, this, &MainWindow::addTask);
    connect(m_input, &QLineEdit::returnPressed, this, &MainWindow::addTask);
    connect(m_removeBtn, &QPushButton::clicked, this, &MainWindow::removeTask);
    connect(m_clearBtn, &QPushButton::clicked, this, &MainWindow::clearTasks);
    connect(btnAddPriority, &QPushButton::clicked, this, &MainWindow::addDynamicPriority);
    connect(btnTimer, &QPushButton::clicked, this, &MainWindow::toggleTimer);
}

// ---------- CRUD (ЛР5) ----------

void MainWindow::addTask()
{
    QString text = m_input->text().trimmed();
    if (text.isEmpty()) {
        qDebug() << "[CRUD] addTask: пустой ввод — пропущено";
        return;
    }

    // Приоритет в текст (упрощённо)
    const int prio = m_priorityBox->currentIndex();
    if (prio == 1) text += " (!)";
    else if (prio == 2) text += " (!!)";

    const int row = m_model->rowCount();
    m_model->insertRow(row);
    m_model->setData(m_model->index(row, 0), text, Qt::EditRole);

    m_input->clear();
    refreshStatus();
    updateProgress();
    qDebug() << "[CRUD] addTask:" << text;
}

void MainWindow::removeTask()
{
    const QModelIndex idx = m_view->currentIndex();
    if (!idx.isValid()) {
        qDebug() << "[CRUD] removeTask: ничего не выделено";
        return;
    }
    qDebug() << "[CRUD] removeTask:" << idx.data().toString();
    m_model->removeRow(idx.row());
    refreshStatus();
    updateProgress();
}

void MainWindow::clearTasks()
{
    if (m_model->rowCount() == 0) return;
    m_model->setStringList({});
    refreshStatus();
    updateProgress();
    qDebug() << "[CRUD] clearTasks: список очищен";
}

// ---------- Таймер (ЛР3) ----------

void MainWindow::toggleTimer()
{
    if (m_timer.isActive()) {
        m_timer.stop();
        m_canvas->setColor(QColor("#3498db"));
        m_statusLabel->setText(QStringLiteral("Напоминания: ВЫКЛ"));
        qDebug() << "[TIMER] Напоминания остановлены";
    }
    else {
        m_timer.start();
        m_statusLabel->setText(QStringLiteral("Напоминания: ВКЛ (каждые 3 сек)"));
        qDebug() << "[TIMER] Напоминания запущены, интервал" << m_timer.interval() << "мс";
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
        qDebug() << "[TIMER] Тик: срочные есть, мигание" << (m_blinkPhase ? "красный" : "синий");
    }
    else {
        m_blinkPhase = false;
        m_canvas->setColor(QColor("#3498db"));
        m_statusLabel->setText(QStringLiteral("Напоминания: ВКЛ | Срочных нет"));
        qDebug() << "[TIMER] Тик: срочных нет";
    }
}

// ---------- Динамические соединения (ЛР3) ----------

void MainWindow::addDynamicPriority()
{
    auto* btn = new QPushButton(QStringLiteral("Срочно!"), this);
    btn->setStyleSheet("background-color: #e74c3c; color: white;");
    btn->setFixedSize(90, 28);

    // Динамическое соединение: лямбда с контекстом this
    QMetaObject::Connection conn = connect(btn, &QPushButton::clicked, this, [this]() {
        if (m_model->rowCount() == 0) return;
        // Добавляем (!!) к текущей выделенной задаче (или к первой)
        QModelIndex idx = m_view->currentIndex();
        if (!idx.isValid()) idx = m_model->index(0, 0);
        QString t = idx.data().toString();
        if (!t.contains("(!!)")) {
            t += " (!!)";
            m_model->setData(idx, t, Qt::EditRole);
            qDebug() << "[DYNAMIC] Отмечено срочным:" << t;
            updateProgress();
        }
        });

    // Добавляем кнопку в панель CRUD (btnRow)
    auto* central = centralWidget();
    if (central) {
        auto* rootLayout = qobject_cast<QVBoxLayout*>(central->layout());
        if (rootLayout) {
            // btnRow — второй layout сверху (после form). Ищем QHBoxLayout с m_removeBtn.
            for (int i = 0; i < rootLayout->count(); ++i) {
                if (auto* h = qobject_cast<QHBoxLayout*>(rootLayout->itemAt(i)->layout())) {
                    if (h->indexOf(m_removeBtn) >= 0) {
                        h->insertWidget(2, btn);
                        break;
                    }
                }
            }
        }
    }

    // Демонстрация singleShot + disconnect: кнопка исчезает через 5 сек
    QTimer::singleShot(5000, this, [btn, conn]() {
        disconnect(conn);
        btn->deleteLater();
        });

    qDebug() << "[DYNAMIC] Создана кнопка 'Срочно!' с динамическим соединением (исчезнет через 5 сек)";
}

// ---------- ЛР6 ----------

void MainWindow::updateProgress()
{
    const int total = m_model->rowCount();
    int completed = 0;
    for (int i = 0; i < total; ++i) {
        const QString t = m_model->data(m_model->index(i, 0)).toString();
        if (!t.contains("!")) completed++; // «выполненные» = без приоритета (упрощённо)
    }
    m_canvas->setProgress(completed, total);
}

// ---------- Статус ----------

void MainWindow::refreshStatus()
{
    if (m_statusLabel && m_model) {
        m_statusLabel->setText(
            QStringLiteral("Задач: %1 | Таймер: %2 | Срочных: %3")
            .arg(m_model->rowCount())
            .arg(m_timer.isActive() ? "ВКЛ" : "ВЫКЛ")
            .arg([this]() {
                int n = 0;
                for (int i = 0; i < m_model->rowCount(); ++i)
                    if (m_model->data(m_model->index(i, 0)).toString().contains("(!!)")) ++n;
                return n;
                }()));
    }
}