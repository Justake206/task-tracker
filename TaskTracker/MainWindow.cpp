// --- Наши собственные классы и компоненты ---
#include "MainWindow.h"     // Заголовок главного окна.
#include "digitfilter.h"    // ЛР7: фильтр ввода (только цифры).
#include "hotkeyfilter.h"   // ЛР7: глобальные хоткеи (Ctrl+F).
#include "ProgressCanvas.h" // ЛР6: круглый прогресс (QPainter).
#include "weatherclient.h"  // ЛР13: HTTP-клиент для погоды.
#include "overlays.h"       // ЛР8: уведомления (slide→pause→fade).
#include "TaskDelegate.h"   // ЛР5: делегат отрисовки задач.
#include "TaskDialog.h"     // ЛР5: диалог добавления/редактирования.
#include "UdpSync.h"        // ЛР12: UDP-синхронизация.

// --- Заголовки Qt ---
#include <QListView>        // Виджет для отображения списка задач.
#include <QPushButton>      // Кнопки управления.
#include <QLabel>           // Текстовая метка (статус-бар).
#include <QProgressBar>     // Линейная полоса прогресса.
#include <QHBoxLayout>      // Горизонтальная компоновка.
#include <QVBoxLayout>      // Вертикальная компоновка.
#include <QCloseEvent>      // Событие закрытия окна (для сохранения).
#include <QFile>            // Работа с файлами (чтение/запись).
#include <QStandardPaths>   // Стандартные пути ОС (AppDataLocation).
#include <QDir>             // Работа с каталогами (создание папки).
#include <QDebug>           // Отладочный вывод в консоль.
#include <QApplication>     // Глобальный объект приложения.
#include <QMenuBar>         // Панель меню.
#include <QFileDialog>      // Диалог выбора файла (для экспорта).
#include <QTextStream>      // Поток для записи текста в файл.
#include <QMessageBox>      // Всплывающие окна сообщений.
#include <QInputDialog>     // Диалог ввода строки (для IP).
#include <QJsonDocument>    // ЛР10: сериализация JSON.
#include <QJsonArray>       // ЛР10: массив JSON.
#include <QJsonObject>      // ЛР10: объект JSON.

// --- Конструктор главного окна ---
MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent)
{
    // Создаем интерфейс.
    setupUi();

    // ЛР13: Клиент погоды.
    m_weatherClient = new WeatherClient(this);
    connect(m_weatherClient, &WeatherClient::weatherReceived, this, &MainWindow::onWeatherReceived);

    // ЛР8: Уведомления.
    m_note = new NotificationWidget(this);
    m_note->hide();

    // ЛР12: UDP-синхронизация.
    m_udpSync = new UdpSync(this);
    m_udpSync->start(45454);
    connect(m_udpSync, &UdpSync::taskReceived, this, &MainWindow::onTaskReceived);
    connect(m_udpSync, &UdpSync::logMessage, this, [this](const QString& msg) {
        m_statusLabel->setText(msg);
        qDebug() << "[UDP]" << msg;
        });

    // ЛР10: Загрузка задач из JSON.
    loadTasksFromJson();
    updateProgress();

    // ЛР3: Таймер автосохранения (каждые 30 секунд).
    connect(&m_autoSaveTimer, &QTimer::timeout, this, &MainWindow::saveTasksToJson);
    m_autoSaveTimer.start(30000);
}

MainWindow::~MainWindow() {}

// --- Создание интерфейса (ЛР4: компоновка) ---
void MainWindow::setupUi()
{
    setWindowTitle("Task Tracker Pro");
    resize(1000, 700);

    // Меню (ЛР2).
    QMenu* fileMenu = menuBar()->addMenu("Файл");
    fileMenu->addAction("Экспорт в TXT...", this, &MainWindow::exportTasksToFile);
    fileMenu->addSeparator();
    fileMenu->addAction("Выход", this, &QWidget::close);

    auto* central = new QWidget(this);
    setCentralWidget(central);
    auto* root = new QVBoxLayout(central);

    // --- Панель кнопок ---
    auto* btnRow = new QHBoxLayout();
    m_addBtn = new QPushButton("+ Добавить задачу", this);
    m_editBtn = new QPushButton("Редактировать", this);
    m_removeBtn = new QPushButton("Удалить", this);
    m_clearBtn = new QPushButton("Очистить всё", this);
    m_exportBtn = new QPushButton("Экспорт в TXT", this);
    m_weatherBtn = new QPushButton("Погода в городе", this);
    m_shareBtn = new QPushButton("Поделиться", this);
    m_shareIpBtn = new QPushButton("Отправить на IP...", this);

    // Стилизация кнопок (QSS).
    QString btnStyle = "QPushButton { padding: 8px; border-radius: 4px; background-color: #ecf0f1; border: 1px solid #bdc3c7; }"
        "QPushButton:hover { background-color: #d5dbdb; }";
    m_addBtn->setStyleSheet(btnStyle + "background-color: #2ecc71; color: white; border: none; font-weight: bold;");
    m_weatherBtn->setStyleSheet(btnStyle + "background-color: #3498db; color: white; border: none;");
    m_shareBtn->setStyleSheet(btnStyle + "background-color: #9b59b6; color: white; border: none;");
    m_shareIpBtn->setStyleSheet(btnStyle + "background-color: #8e44ad; color: white; border: none;");

    btnRow->addWidget(m_addBtn);
    btnRow->addWidget(m_editBtn);
    btnRow->addWidget(m_removeBtn);
    btnRow->addWidget(m_clearBtn);
    btnRow->addWidget(m_exportBtn);
    btnRow->addWidget(m_shareBtn);
    btnRow->addWidget(m_shareIpBtn);
    btnRow->addStretch();
    btnRow->addWidget(m_weatherBtn);
    root->addLayout(btnRow);

    // --- Список задач с делегатом ---
    m_model = new QStandardItemModel(this);
    m_model->setHorizontalHeaderLabels({ "Задачи" });

    m_view = new QListView(this);
    m_view->setModel(m_model);
    m_delegate = new TaskDelegate(this);
    m_view->setItemDelegate(m_delegate);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    root->addWidget(m_view, 1);

    // --- Нижняя панель прогресса ---
    auto* botRow = new QHBoxLayout();
    m_canvas = new ProgressCanvas(this);
    m_progressBar = new QProgressBar(this);
    m_progressBar->setRange(0, 100);
    m_statusLabel = new QLabel("Добро пожаловать!", this);

    botRow->addWidget(m_canvas);
    botRow->addWidget(m_progressBar);
    botRow->addWidget(m_statusLabel, 1);
    root->addLayout(botRow);

    // --- Подключения сигналов (ЛР3) ---
    connect(m_addBtn, &QPushButton::clicked, this, &MainWindow::addTask);
    connect(m_editBtn, &QPushButton::clicked, this, &MainWindow::editTask);
    connect(m_removeBtn, &QPushButton::clicked, this, &MainWindow::removeTask);
    connect(m_clearBtn, &QPushButton::clicked, this, &MainWindow::clearTasks);
    connect(m_exportBtn, &QPushButton::clicked, this, &MainWindow::exportTasksToFile);
    connect(m_weatherBtn, &QPushButton::clicked, this, &MainWindow::checkWeather);
    connect(m_shareBtn, &QPushButton::clicked, this, &MainWindow::shareTask);
    connect(m_shareIpBtn, &QPushButton::clicked, this, &MainWindow::shareTaskToIp);

    connect(m_model, &QStandardItemModel::itemChanged, this, &MainWindow::onItemChanged);

    // ЛР7: Горячие клавиши.
    m_hotkeyFilter = new HotkeyFilter(this);
    qApp->installEventFilter(m_hotkeyFilter);
    connect(m_hotkeyFilter, &HotkeyFilter::findRequested, this, [this]() {
        m_statusLabel->setText("Поиск (Ctrl+F) - в разработке");
        });
}

// --- Вспомогательные методы для работы с моделью ---

TaskItem MainWindow::itemFromIndex(const QModelIndex& index) const
{
    TaskItem t;
    if (!index.isValid()) return t;

    t.title = index.data(Qt::DisplayRole).toString();
    t.description = index.data(Qt::UserRole + 1).toString();
    t.city = index.data(Qt::UserRole + 2).toString();
    t.deadline = index.data(Qt::UserRole + 3).toDate();
    t.priority = index.data(Qt::UserRole + 4).toInt();
    t.isDone = index.data(Qt::CheckStateRole).toInt() == Qt::Checked;
    return t;
}

void MainWindow::updateItemFromTask(QStandardItem* item, const TaskItem& task)
{
    if (!item) return;

    item->setText(task.title);
    item->setData(task.description, Qt::UserRole + 1);
    item->setData(task.city, Qt::UserRole + 2);
    item->setData(task.deadline, Qt::UserRole + 3);
    item->setData(task.priority, Qt::UserRole + 4);
    item->setCheckState(task.isDone ? Qt::Checked : Qt::Unchecked);
}

// --- Слоты CRUD (ЛР5) ---

void MainWindow::addTask()
{
    TaskDialog dlg(this);
    if (dlg.exec() == QDialog::Accepted) {
        TaskItem task = dlg.task();
        if (task.title.isEmpty()) return;

        auto* item = new QStandardItem();
        item->setCheckable(true);
        updateItemFromTask(item, task);

        m_model->appendRow(item);
        updateProgress();
        if (m_note) m_note->showAnimated("Задача добавлена");
    }
}

void MainWindow::editTask()
{
    QModelIndex idx = m_view->currentIndex();
    if (!idx.isValid()) return;

    TaskItem task = itemFromIndex(idx);

    TaskDialog dlg(this);
    dlg.setTask(task);

    if (dlg.exec() == QDialog::Accepted) {
        TaskItem newTask = dlg.task();
        if (newTask.title.isEmpty()) return;

        newTask.isDone = task.isDone;
        newTask.id = task.id;

        auto* item = m_model->itemFromIndex(idx);
        updateItemFromTask(item, newTask);

        updateProgress();
        if (m_note) m_note->showAnimated("Задача обновлена");
    }
}

void MainWindow::removeTask()
{
    QModelIndex idx = m_view->currentIndex();
    if (idx.isValid()) {
        m_model->removeRow(idx.row());
        updateProgress();
        if (m_note) m_note->showAnimated("Задача удалена");
    }
}

void MainWindow::clearTasks()
{
    if (QMessageBox::question(this, "Очистка", "Удалить все задачи?") != QMessageBox::Yes) return;
    m_model->clear();
    m_model->setHorizontalHeaderLabels({ "Задачи" });
    updateProgress();
    if (m_note) m_note->showAnimated("Список очищен");
}

void MainWindow::onItemChanged(QStandardItem* item)
{
    Q_UNUSED(item);
    updateProgress();
}

void MainWindow::updateProgress()
{
    int total = m_model->rowCount();
    int completed = 0;

    for (int i = 0; i < total; ++i) {
        if (m_model->item(i)->checkState() == Qt::Checked) {
            completed++;
        }
    }

    int percent = (total == 0) ? 0 : (completed * 100 / total);
    m_progressBar->setValue(percent);
    m_progressBar->setFormat(QString("%1%").arg(percent));
    m_statusLabel->setText(QString("Выполнено: %1 из %2").arg(completed).arg(total));

    if (m_canvas) m_canvas->setProgress(completed, total);
}

// --- ЛР13: Погода ---

void MainWindow::checkWeather()
{
    QModelIndex idx = m_view->currentIndex();
    QString city = "Ставрополь";

    if (idx.isValid()) {
        city = idx.data(Qt::UserRole + 2).toString();
        if (city.isEmpty()) city = "Ставрополь";
    }

    m_statusLabel->setText(QString("Запрос погоды для %1...").arg(city));
    m_weatherClient->requestWeather(city);
}

void MainWindow::onWeatherReceived(double temp, const QString& desc)
{
    m_statusLabel->setText(QString("Погода: %1°C, %2").arg(temp).arg(desc));
    if (m_note) m_note->showAnimated(QString("Погода: %1°C").arg(temp));
}

// --- ЛР12: UDP-синхронизация ---

void MainWindow::shareTask()
{
    QModelIndex idx = m_view->currentIndex();
    if (!idx.isValid()) {
        m_statusLabel->setText("Выберите задачу для отправки");
        return;
    }
    TaskItem task = itemFromIndex(idx);
    m_udpSync->sendTask(task); // Broadcast.
}

void MainWindow::shareTaskToIp()
{
    QModelIndex idx = m_view->currentIndex();
    if (!idx.isValid()) {
        m_statusLabel->setText("Выберите задачу для отправки");
        return;
    }
    TaskItem task = itemFromIndex(idx);

    bool ok;
    QString ip = QInputDialog::getText(this, "Отправка по сети",
        "Введите IP-адрес получателя:",
        QLineEdit::Normal, "192.168.1.", &ok);

    if (ok && !ip.trimmed().isEmpty()) {
        m_udpSync->sendTaskTo(task, ip.trimmed());
    }
}

void MainWindow::onTaskReceived(const TaskItem& task)
{
    auto* item = new QStandardItem();
    item->setCheckable(true);
    updateItemFromTask(item, task);
    m_model->appendRow(item);

    updateProgress();
    if (m_note) m_note->showAnimated("Получена новая задача!");
}

// --- ЛР10: Сохранение и Экспорт ---

QString MainWindow::getStorageFilePath() const
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return QDir(dir).filePath("tasks.json");
}

void MainWindow::saveTasksToJson()
{
    QJsonArray array;
    for (int i = 0; i < m_model->rowCount(); ++i) {
        QStandardItem* item = m_model->item(i);
        TaskItem t = itemFromIndex(item->index());
        array.append(t.toJson());
    }
    QJsonObject root;
    root["tasks"] = array;

    QFile file(getStorageFilePath());
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument(root).toJson());
    }
}

void MainWindow::loadTasksFromJson()
{
    QFile file(getStorageFilePath());
    if (!file.open(QIODevice::ReadOnly)) return;

    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    QJsonArray array = doc.object().value("tasks").toArray();

    m_model->clear();
    m_model->setHorizontalHeaderLabels({ "Задачи" });

    for (const auto& val : array) {
        TaskItem t = TaskItem::fromJson(val.toObject());
        auto* item = new QStandardItem();
        item->setCheckable(true);
        updateItemFromTask(item, t);
        m_model->appendRow(item);
    }
}

void MainWindow::exportTasksToFile()
{
    QString fileName = QFileDialog::getSaveFileName(this, "Экспорт задач", "", "Текстовые файлы (*.txt)");
    if (fileName.isEmpty()) return;

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть файл для записи");
        return;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << "=== СПИСОК ЗАДАЧ ===\n\n";

    for (int i = 0; i < m_model->rowCount(); ++i) {
        QStandardItem* item = m_model->item(i);
        TaskItem t = itemFromIndex(item->index());

        out << (t.isDone ? "[x] " : "[ ] ") << t.title << "\n";
        if (!t.description.isEmpty()) out << "    Описание: " << t.description << "\n";
        if (!t.city.isEmpty()) out << "    Город: " << t.city << "\n";
        if (t.deadline.isValid()) out << "    Дедлайн: " << t.deadline.toString("dd.MM.yyyy") << "\n";
        out << "    Приоритет: " << (t.priority == 2 ? "Срочный" : (t.priority == 1 ? "Важный" : "Обычный")) << "\n";
        out << "-----------------------------------\n";
    }

    file.close();
    if (m_note) m_note->showAnimated("Задачи экспортированы");
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    saveTasksToJson();
    QMainWindow::closeEvent(event);
}