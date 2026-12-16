#ifndef MAINWINDOW_H
#define MAINWINDOW_H

// QMainWindow — базовый класс главного окна (меню, статус-бар).
#include <QMainWindow>
// QStandardItemModel — модель данных для списка задач (ЛР5).
#include <QStandardItemModel>
// QTimer — таймер автосохранения (ЛР3).
#include <QTimer>
// TaskItem.h — структура данных задачи (ЛР10).
#include "TaskItem.h"

// --- Предварительные объявления (forward declarations) ---
class QListView;
class QPushButton;
class QLabel;
class QProgressBar;
class QLineEdit;
class QComboBox;
class DigitFilter;
class HotkeyFilter;
class ProgressCanvas;
class WeatherClient;
class NotificationWidget;
class TaskDelegate;
class UdpSync;
class Logger;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    // --- CRUD (ЛР5) ---
    void addTask();
    void editTask();
    void removeTask();
    void clearTasks();

    // --- Прогресс (ЛР6) ---
    void updateProgress();

    // --- Обработка изменения чекбокса (ЛР5) ---
    void onItemChanged(QStandardItem* item);

    // --- Погода (ЛР13) ---
    void checkWeather();
    void onWeatherReceived(double temp, const QString& desc);

    // --- Экспорт (ЛР10) ---
    void exportTasksToFile();

    // --- UDP (ЛР12) ---
    void shareTask();
    void shareTaskToIp();
    void onTaskReceived(const TaskItem& task);

    // --- Поиск (ЛР17, Ctrl+F) ---
    void onFindRequested();

private:
    void setupUi();
    void saveTasksToJson();
    void loadTasksFromJson();
    QString getStorageFilePath() const;

    // --- Вспомогательные методы для работы с моделью ---
    TaskItem itemFromIndex(const QModelIndex& index) const;
    void updateItemFromTask(QStandardItem* item, const TaskItem& task);

    // --- Обновление статуса (счётчик, поиск) ---
    void refreshStatus();

    // --- Виджеты и модели ---
    QStandardItemModel* m_model = nullptr;
    QListView* m_view = nullptr;
    QLineEdit* m_searchEdit = nullptr;   // Поле поиска (ЛР17, Ctrl+F)
    QPushButton* m_addBtn = nullptr;
    QPushButton* m_editBtn = nullptr;
    QPushButton* m_removeBtn = nullptr;
    QPushButton* m_clearBtn = nullptr;
    QPushButton* m_exportBtn = nullptr;
    QPushButton* m_weatherBtn = nullptr;
    QPushButton* m_shareBtn = nullptr;
    QPushButton* m_shareIpBtn = nullptr;
    QLabel* m_statusLabel = nullptr;
    QProgressBar* m_progressBar = nullptr;

    // --- Компоненты из лабораторных работ ---
    DigitFilter* m_digitFilter = nullptr;
    HotkeyFilter* m_hotkeyFilter = nullptr;
    ProgressCanvas* m_canvas = nullptr;
    WeatherClient* m_weatherClient = nullptr;
    NotificationWidget* m_note = nullptr;
    TaskDelegate* m_delegate = nullptr;
    UdpSync* m_udpSync = nullptr;

    // --- Автосохранение (ЛР3) ---
    QTimer m_autoSaveTimer;
};

#endif 