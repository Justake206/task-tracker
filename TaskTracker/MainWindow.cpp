#include "MainWindow.h"
#include "digitfilter.h"
#include "hotkeyfilter.h"
#include "ProgressCanvas.h"
#include "weatherclient.h"
#include "overlays.h" // Из ЛР8

#include <QListView>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QProgressBar>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QCloseEvent>
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QStandardPaths>
#include <QDir>
#include <QDebug>
#include <QApplication>
#include <QMenuBar>
#include <QToolBar>

#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setupUi();

    m_weatherClient = new WeatherClient(this);
    connect(m_weatherClient, &WeatherClient::weatherReceived, this, &MainWindow::onWeatherReceived);

    // Инициализация уведомления (из ЛР8)
    m_note = new NotificationWidget(this);
    m_note->hide();

    loadTasksFromJson();
    updateProgress();
}

MainWindow::~MainWindow() {}

void MainWindow::setupUi()
{
    setWindowTitle("Task Tracker (Сквозной проект)");
    resize(800, 600);

    // Меню
    QMenu* fileMenu = menuBar()->addMenu("Файл");
    fileMenu->addAction("Выход", this, &QWidget::close);

    auto* central = new QWidget(this);
    setCentralWidget(central);
    auto* root = new QVBoxLayout(central);

    // Форма (ЛР4)
    auto* form = new QFormLayout();
    m_input = new QLineEdit(this);
    m_input->setPlaceholderText("Название задачи...");
    m_minutesEdit = new QLineEdit(this);
    m_minutesEdit->setPlaceholderText("Минут (только цифры)");

    m_addBtn = new QPushButton("Добавить", this);
    connect(m_addBtn, &QPushButton::clicked, this, &MainWindow::addTask);
    connect(m_input, &QLineEdit::returnPressed, this, &MainWindow::addTask);

    auto* inputRow = new QHBoxLayout();
    inputRow->addWidget(m_input, 1);
    inputRow->addWidget(m_minutesEdit);
    inputRow->addWidget(m_addBtn);
    form->addRow("Новая задача:", inputRow);
    root->addLayout(form);

    // Фильтр цифр (ЛР7)
    m_digitFilter = new DigitFilter(this);
    m_minutesEdit->installEventFilter(m_digitFilter);

    // Список задач (ЛР5)
    m_model = new QStringListModel(this);
    m_view = new QListView(this);
    m_view->setModel(m_model);
    root->addWidget(m_view, 1);

    // Кнопки CRUD
    auto* btnRow = new QHBoxLayout();
    m_removeBtn = new QPushButton("Удалить", this);
    m_clearBtn = new QPushButton("Очистить", this);
    m_weatherBtn = new QPushButton("Погода", this);
    btnRow->addWidget(m_removeBtn);
    btnRow->addWidget(m_clearBtn);
    btnRow->addWidget(m_weatherBtn);
    btnRow->addStretch();
    root->addLayout(btnRow);

    connect(m_removeBtn, &QPushButton::clicked, this, &MainWindow::removeTask);
    connect(m_clearBtn, &QPushButton::clicked, this, &MainWindow::clearTasks);
    connect(m_weatherBtn, &QPushButton::clicked, this, &MainWindow::checkWeather);

    // Прогресс и статус (ЛР6/8)
    auto* botRow = new QHBoxLayout();
    m_canvas = new ProgressCanvas(this);
    m_progressBar = new QProgressBar(this);
    m_progressBar->setRange(0, 100);
    m_statusLabel = new QLabel("Готово", this);

    botRow->addWidget(m_canvas);
    botRow->addWidget(m_progressBar);
    botRow->addWidget(m_statusLabel, 1);
    root->addLayout(botRow);

    // Горячие клавиши (ЛР7)
    m_hotkeyFilter = new HotkeyFilter(this);
    qApp->installEventFilter(m_hotkeyFilter);
    connect(m_hotkeyFilter, &HotkeyFilter::findRequested, this, [this]() {
        m_statusLabel->setText("Поиск (Ctrl+F) нажат");
        });
}

void MainWindow::addTask()
{
    QString text = m_input->text().trimmed();
    if (text.isEmpty()) return;

    QString minutes = m_minutesEdit->text();
    if (!minutes.isEmpty()) {
        text += QString(" [%1 мин]").arg(minutes);
    }

    int row = m_model->rowCount();
    m_model->insertRow(row);
    m_model->setData(m_model->index(row, 0), text);

    m_input->clear();
    m_minutesEdit->clear();
    updateProgress();

    // Показываем уведомление
    if (m_note) m_note->showAnimated("Задача успешно добавлена!");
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
    m_model->setStringList({});
    updateProgress();
    if (m_note) m_note->showAnimated("Список задач очищен");
}

void MainWindow::updateProgress()
{
    int count = m_model->rowCount();
    m_progressBar->setValue(count > 0 ? 100 : 0);
    m_statusLabel->setText(QString("Задач: %1").arg(count));

    if (m_canvas) m_canvas->setProgress(count, 10);
}

void MainWindow::checkWeather()
{
    m_statusLabel->setText("Запрос погоды...");
    m_weatherClient->requestWeather("Москва");
}

void MainWindow::onWeatherReceived(double temp, const QString& desc)
{
    m_statusLabel->setText(QString("Погода: %1°C, %2").arg(temp).arg(desc));
    if (m_note) m_note->showAnimated(QString("Погода: %1°C").arg(temp));
}

// Сохранение и загрузка JSON (ЛР10)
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
        array.append(m_model->data(m_model->index(i, 0)).toString());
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
    QStringList tasks;
    for (const auto& val : array) tasks << val.toString();

    m_model->setStringList(tasks);
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    saveTasksToJson();
    QMainWindow::closeEvent(event);
}