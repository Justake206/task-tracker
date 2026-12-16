#include "MainWindow.h"
// digitfilter.h — фильтр ввода «только цифры» (ЛР7).
#include "digitfilter.h"
// hotkeyfilter.h — глобальный перехватчик Ctrl+F (ЛР7).
#include "hotkeyfilter.h"
// ProgressCanvas.h — круглый индикатор прогресса (ЛР6).
#include "ProgressCanvas.h"
// weatherclient.h — HTTP-клиент для погоды (ЛР13).
#include "weatherclient.h"
// overlays.h — всплывающие уведомления (ЛР8).
#include "overlays.h"
// TaskDelegate.h — кастомный делегат отрисовки (ЛР5).
#include "TaskDelegate.h"
// TaskDialog.h — диалог добавления/редактирования (ЛР5).
#include "TaskDialog.h"
// UdpSync.h — UDP-синхронизация (ЛР12).
#include "UdpSync.h"
// logger.h — журнал приложения (ЛР15).
#include "logger.h"
// taskdb.h — SQLite-хранилище (ЛР11).
#include "taskdb.h"

// QListView — виджет списка задач (ЛР5).
#include <QListView>
// QPushButton — кнопки (ЛР4).
#include <QPushButton>
// QLabel — текстовая метка (ЛР4).
#include <QLabel>
// QProgressBar — полоса прогресса (ЛР6).
#include <QProgressBar>
// QHBoxLayout / QVBoxLayout — компоновка (ЛР4).
#include <QHBoxLayout>
#include <QVBoxLayout>
// QCloseEvent — событие закрытия (ЛР7 + ЛР10).
#include <QCloseEvent>
// QFile — работа с файлами (ЛР10).
#include <QFile>
// QStandardPaths — стандартные пути (ЛР10).
#include <QStandardPaths>
// QDir — работа с каталогами (ЛР10).
#include <QDir>
// QDebug — отладочный вывод.
#include <QDebug>
// QApplication — глобальный объект приложения.
#include <QApplication>
// QMenuBar — панель меню (ЛР2).
#include <QMenuBar>
// QFileDialog — диалог выбора файла (ЛР10).
#include <QFileDialog>
// QTextStream — запись текста (ЛР10).
#include <QTextStream>
// QMessageBox — сообщения (ЛР4).
#include <QMessageBox>
// QInputDialog — диалог ввода строки (ЛР12).
#include <QInputDialog>
// QLineEdit — поле поиска (ЛР17).
#include <QLineEdit>
// QJsonDocument / QJsonArray / QJsonObject — сериализация (ЛР10).
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
// QtConcurrent::run — многопоточный экспорт (ЛР9).
#include <QtConcurrent/QtConcurrentRun>
// QFutureWatcher — отслеживание фоновой задачи (ЛР9).
#include <QFutureWatcher>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent)
{
    // ЛР15: установка журнала ДО создания интерфейса.
    const QString logDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QString logError;
    if (!Logger::install(logDir, &logError))
        qWarning() << "Не удалось установить журнал:" << logError;
    qInfo() << "Приложение запущено. Журнал:" << Logger::filePath();

    setupUi();

    // ЛР13: клиент погоды.
    m_weatherClient = new WeatherClient(this);
    connect(m_weatherClient, &WeatherClient::weatherReceived, this, &MainWindow::onWeatherReceived);

    // ЛР8: уведомления.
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

    // ЛР11: инициализация SQLite.
    m_db = new TaskDb();
    const QString dbPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/tasks.db";
    QString dbError;
    if (m_db->open(dbPath, &dbError))
        qInfo() << "SQLite открыта:" << dbPath;
    else
        qWarning() << "SQLite не открыта:" << dbError;

    // ЛР10: загрузка задач из JSON.
    loadTasksFromJson();
    updateProgress();

    // ЛР3: автосохранение каждые 30 секунд.
    connect(&m_autoSaveTimer, &QTimer::timeout, this, &MainWindow::saveTasksToJson);
    m_autoSaveTimer.start(30000);
}

MainWindow::~MainWindow()
{
    qInfo() << "Приложение закрывается";
    if (m_db) {
        m_db->close();
        delete m_db;
        m_db = nullptr;
    }
    Logger::shutdown();
}

void MainWindow::setupUi()
{
    setWindowTitle("Task Tracker Pro");
    resize(1000, 700);

    QMenu* fileMenu = menuBar()->addMenu("Файл");
    fileMenu->addAction("Экспорт в TXT...", this, &MainWindow::exportTasksToFile);
    fileMenu->addSeparator();
    fileMenu->addAction("Выход", this, &QWidget::close);

    auto* central = new QWidget(this);
    setCentralWidget(central);
    auto* root = new QVBoxLayout(central);

    auto* btnRow = new QHBoxLayout();
    m_addBtn = new QPushButton("+ Добавить задачу", this);
    m_editBtn = new QPushButton("Редактировать", this);
    m_removeBtn = new QPushButton("Удалить", this);
    m_clearBtn = new QPushButton("Очистить всё", this);
    m_exportBtn = new QPushButton("Экспорт в TXT", this);
    m_weatherBtn = new QPushButton("Погода в городе", this);
    m_shareBtn = new QPushButton("Поделиться", this);
    m_shareIpBtn = new QPushButton("Отправить на IP...", this);
    m_logBtn = new QPushButton("Журнал", this);
    // ЛР11: кнопки SQLite.
    m_saveDbBtn = new QPushButton("В БД", this);
    m_loadDbBtn = new QPushButton("Из БД", this);

    QString btnStyle = "QPushButton { padding: 8px; border-radius: 4px; background-color: #ecf0f1; border: 1px solid #bdc3c7; }"
        "QPushButton:hover { background-color: #d5dbdb; }";
    m_addBtn->setStyleSheet(btnStyle + "background-color: #2ecc71; color: white; border: none; font-weight: bold;");
    m_weatherBtn->setStyleSheet(btnStyle + "background-color: #3498db; color: white; border: none;");
    m_shareBtn->setStyleSheet(btnStyle + "background-color: #9b59b6; color: white; border: none;");
    m_shareIpBtn->setStyleSheet(btnStyle + "background-color: #8e44ad; color: white; border: none;");
    m_saveDbBtn->setStyleSheet(btnStyle + "background-color: #16a085; color: white; border: none;");
    m_loadDbBtn->setStyleSheet(btnStyle + "background-color: #1abc9c; color: white; border: none;");

    btnRow->addWidget(m_addBtn);
    btnRow->addWidget(m_editBtn);
    btnRow->addWidget(m_removeBtn);
    btnRow->addWidget(m_clearBtn);
    btnRow->addWidget(m_exportBtn);
    btnRow->addWidget(m_shareBtn);
    btnRow->addWidget(m_shareIpBtn);
    btnRow->addStretch();
    btnRow->addWidget(m_saveDbBtn);
    btnRow->addWidget(m_loadDbBtn);
    btnRow->addWidget(m_logBtn);
    btnRow->addWidget(m_weatherBtn);
    root->addLayout(btnRow);

    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText("Поиск по задачам... (Ctrl+F)");
    root->addWidget(m_searchEdit);

    m_model = new QStandardItemModel(this);
    m_model->setHorizontalHeaderLabels({ "Задачи" });

    m_view = new QListView(this);
    m_view->setModel(m_model);
    m_delegate = new TaskDelegate(this);
    m_view->setItemDelegate(m_delegate);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    root->addWidget(m_view, 1);

    auto* botRow = new QHBoxLayout();
    m_canvas = new ProgressCanvas(this);
    m_progressBar = new QProgressBar(this);
    m_progressBar->setRange(0, 100);
    m_statusLabel = new QLabel("Добро пожаловать!", this);

    botRow->addWidget(m_canvas);
    botRow->addWidget(m_progressBar);
    botRow->addWidget(m_statusLabel, 1);
    root->addLayout(botRow);

    connect(m_addBtn, &QPushButton::clicked, this, &MainWindow::addTask);
    connect(m_editBtn, &QPushButton::clicked, this, &MainWindow::editTask);
    connect(m_removeBtn, &QPushButton::clicked, this, &MainWindow::removeTask);
    connect(m_clearBtn, &QPushButton::clicked, this, &MainWindow::clearTasks);
    connect(m_exportBtn, &QPushButton::clicked, this, &MainWindow::exportTasksToFile);
    connect(m_weatherBtn, &QPushButton::clicked, this, &MainWindow::checkWeather);
    connect(m_shareBtn, &QPushButton::clicked, this, &MainWindow::shareTask);
    connect(m_shareIpBtn, &QPushButton::clicked, this, &MainWindow::shareTaskToIp);
    connect(m_logBtn, &QPushButton::clicked, this, &MainWindow::showLogPath);
    connect(m_saveDbBtn, &QPushButton::clicked, this, &MainWindow::saveToDb);
    connect(m_loadDbBtn, &QPushButton::clicked, this, &MainWindow::loadFromDb);

    connect(m_model, &QStandardItemModel::itemChanged, this, &MainWindow::onItemChanged);

    connect(m_searchEdit, &QLineEdit::textChanged, this, [this](const QString& text) {
        const QString query = text.trimmed().toLower();
        for (int i = 0; i < m_model->rowCount(); ++i) {
            QStandardItem* item = m_model->item(i);
            const QString title = item->text().toLower();
            const QString desc = item->data(Qt::UserRole + 1).toString().toLower();
            const bool match = query.isEmpty() || title.contains(query) || desc.contains(query);
            m_view->setRowHidden(i, !match);
        }
        refreshStatus();
        });

    m_hotkeyFilter = new HotkeyFilter(this);
    qApp->installEventFilter(m_hotkeyFilter);
    connect(m_hotkeyFilter, &HotkeyFilter::findRequested, this, &MainWindow::onFindRequested);
}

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

void MainWindow::refreshStatus()
{
    int total = m_model->rowCount();
    int visible = 0;
    for (int i = 0; i < total; ++i) {
        if (!m_view->isRowHidden(i))
            ++visible;
    }
    if (!m_searchEdit->text().trimmed().isEmpty()) {
        m_statusLabel->setText(QString("Найдено: %1 из %2").arg(visible).arg(total));
    }
    else {
        m_statusLabel->setText(QString("Задач: %1").arg(total));
    }
}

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
        refreshStatus();
        qInfo() << "Добавлена задача:" << task.title;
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
        qInfo() << "Задача обновлена:" << newTask.title;
        if (m_note) m_note->showAnimated("Задача обновлена");
    }
}

void MainWindow::removeTask()
{
    QModelIndex idx = m_view->currentIndex();
    if (idx.isValid()) {
        const QString title = idx.data(Qt::DisplayRole).toString();
        m_model->removeRow(idx.row());
        updateProgress();
        refreshStatus();
        qInfo() << "Задача удалена:" << title;
        if (m_note) m_note->showAnimated("Задача удалена");
    }
}

void MainWindow::clearTasks()
{
    if (QMessageBox::question(this, "Очистка", "Удалить все задачи?") != QMessageBox::Yes) return;
    const int count = m_model->rowCount();
    m_model->clear();
    m_model->setHorizontalHeaderLabels({ "Задачи" });
    updateProgress();
    refreshStatus();
    qInfo() << "Список очищен, удалено задач:" << count;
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
        if (m_model->item(i)->checkState() == Qt::Checked)
            completed++;
    }
    int percent = (total == 0) ? 0 : (completed * 100 / total);
    m_progressBar->setValue(percent);
    m_progressBar->setFormat(QString("%1%").arg(percent));
    if (m_canvas) m_canvas->setProgress(completed, total);
}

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
    qInfo() << "Погода получена:" << temp << desc;
    if (m_note) m_note->showAnimated(QString("Погода: %1°C").arg(temp));
}

void MainWindow::shareTask()
{
    QModelIndex idx = m_view->currentIndex();
    if (!idx.isValid()) {
        m_statusLabel->setText("Выберите задачу для отправки");
        return;
    }
    TaskItem task = itemFromIndex(idx);
    m_udpSync->sendTask(task);
    qInfo() << "Отправка задачи (Broadcast):" << task.title;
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
        qInfo() << "Отправка задачи на" << ip << ":" << task.title;
    }
}

void MainWindow::onTaskReceived(const TaskItem& task)
{
    auto* item = new QStandardItem();
    item->setCheckable(true);
    updateItemFromTask(item, task);
    m_model->appendRow(item);
    updateProgress();
    refreshStatus();
    qInfo() << "Получена задача по сети:" << task.title;
    if (m_note) m_note->showAnimated("Получена новая задача!");
}

void MainWindow::onFindRequested()
{
    m_searchEdit->setFocus();
    m_searchEdit->selectAll();
}

void MainWindow::showLogPath()
{
    QMessageBox::information(this, "Журнал",
        QString("Путь к журналу:\n%1").arg(Logger::filePath()));
}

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
        qDebug() << "[SAVE] Задачи сохранены в" << getStorageFilePath();
    }
    else {
        qCritical() << "Не удалось сохранить файл:" << file.errorString();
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
    refreshStatus();
    qInfo() << "Загружено задач из JSON:" << m_model->rowCount();
}

// --- ЛР9 + ЛР10: многопоточный экспорт в TXT ---
void MainWindow::exportTasksToFile()
{
    QString fileName = QFileDialog::getSaveFileName(this, "Экспорт задач", "", "Текстовые файлы (*.txt)");
    if (fileName.isEmpty()) return;

    QList<TaskItem> tasks;
    for (int i = 0; i < m_model->rowCount(); ++i) {
        QStandardItem* item = m_model->item(i);
        tasks.append(itemFromIndex(item->index()));
    }

    m_statusLabel->setText("Экспорт в фоне...");

    // ЛР9: QtConcurrent::run — задача уходит в пул потоков.
    QFuture<bool> future = QtConcurrent::run([tasks, fileName]() -> bool {
        QFile file(fileName);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
            return false;

        QTextStream out(&file);
        out.setEncoding(QStringConverter::Utf8);
        out << "=== СПИСОК ЗАДАЧ ===\n\n";

        for (const TaskItem& t : tasks) {
            out << (t.isDone ? "[x] " : "[ ] ") << t.title << "\n";
            if (!t.description.isEmpty()) out << "    Описание: " << t.description << "\n";
            if (!t.city.isEmpty()) out << "    Город: " << t.city << "\n";
            if (t.deadline.isValid()) out << "    Дедлайн: " << t.deadline.toString("dd.MM.yyyy") << "\n";
            out << "    Приоритет: " << (t.priority == 2 ? "Срочный" : (t.priority == 1 ? "Важный" : "Обычный")) << "\n";
            out << "-----------------------------------\n";
        }
        file.close();
        return true;
        });

    auto* watcher = new QFutureWatcher<bool>(this);
    connect(watcher, &QFutureWatcher<bool>::finished, this, [this, watcher]() {
        const bool ok = watcher->result();
        watcher->deleteLater();
        m_statusLabel->setText(ok ? "Экспорт завершён" : "Ошибка экспорта");
        qInfo() << (ok ? "Экспорт в TXT завершён" : "Ошибка экспорта в TXT");
        if (m_note) m_note->showAnimated(ok ? "Экспорт завершён" : "Ошибка экспорта");
        });
    watcher->setFuture(future);
}

// --- ЛР11: SQLite ---
void MainWindow::saveToDb()
{
    if (!m_db) return;

    QList<TaskItem> tasks;
    for (int i = 0; i < m_model->rowCount(); ++i) {
        QStandardItem* item = m_model->item(i);
        tasks.append(itemFromIndex(item->index()));
    }

    QString error;
    if (m_db->saveTasks(tasks, &error)) {
        m_statusLabel->setText(QString("Сохранено в БД: %1 задач").arg(tasks.size()));
        qInfo() << "Сохранено в SQLite:" << tasks.size();
        if (m_note) m_note->showAnimated("Сохранено в БД");
    }
    else {
        m_statusLabel->setText("Ошибка БД: " + error);
        qWarning() << "Ошибка сохранения в SQLite:" << error;
    }
}

void MainWindow::loadFromDb()
{
    if (!m_db) return;

    QList<TaskItem> tasks;
    QString error;
    if (!m_db->loadTasks(tasks, &error)) {
        m_statusLabel->setText("Ошибка БД: " + error);
        qWarning() << "Ошибка загрузки из SQLite:" << error;
        return;
    }

    m_model->clear();
    m_model->setHorizontalHeaderLabels({ "Задачи" });
    for (const TaskItem& t : tasks) {
        auto* item = new QStandardItem();
        item->setCheckable(true);
        updateItemFromTask(item, t);
        m_model->appendRow(item);
    }
    updateProgress();
    refreshStatus();
    m_statusLabel->setText(QString("Загружено из БД: %1 задач").arg(tasks.size()));
    qInfo() << "Загружено из SQLite:" << tasks.size();
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    qInfo() << "Приложение закрывается";
    saveTasksToJson();
    QMainWindow::closeEvent(event);
}