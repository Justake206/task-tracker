#ifndef MAINWINDOW_H
#define MAINWINDOW_H

// QMainWindow — базовый класс для главного окна (с меню, статус-баром).
#include <QMainWindow>
// QStandardItemModel — модель данных для списка задач.
#include <QStandardItemModel>
// QTimer — таймер автосохранения (ЛР3).
#include <QTimer>
// TaskItem.h — структура данных задачи.
#include "TaskItem.h"

// --- Forward declarations (чтобы не тянуть заголовки в .h) ---
class QListView;
class QPushButton;
class QLabel;
class QProgressBar;
class DigitFilter;
class HotkeyFilter;
class ProgressCanvas;
class WeatherClient;
class NotificationWidget;
class TaskDelegate;
class UdpSync;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    // --- Слоты кнопок ---
    void addTask();
    void editTask();
    void removeTask();
    void clearTasks();
    void checkWeather();
    void onWeatherReceived(double temp, const QString& desc);
    void updateProgress();
    void onItemChanged(QStandardItem* item);
    void exportTasksToFile();

    // --- Слоты UDP (ЛР12) ---
    void shareTask();         // Broadcast.
    void shareTaskToIp();     // На конкретный IP.
    void onTaskReceived(const TaskItem& task);

private:
    void setupUi();
    void saveTasksToJson();
    void loadTasksFromJson();
    QString getStorageFilePath() const;

    TaskItem itemFromIndex(const QModelIndex& index) const;
    void updateItemFromTask(QStandardItem* item, const TaskItem& task);

    // --- Виджеты и модели ---
    QStandardItemModel* m_model;
    QListView* m_view;
    QPushButton* m_addBtn;
    QPushButton* m_editBtn;
    QPushButton* m_removeBtn;
    QPushButton* m_clearBtn;
    QPushButton* m_exportBtn;
    QPushButton* m_weatherBtn;
    QPushButton* m_shareBtn;
    QPushButton* m_shareIpBtn; // Кнопка «Отправить на IP».
    QLabel* m_statusLabel;
    QProgressBar* m_progressBar;

    // --- Компоненты из лаб ---
    DigitFilter* m_digitFilter;
    HotkeyFilter* m_hotkeyFilter;
    ProgressCanvas* m_canvas;
    WeatherClient* m_weatherClient;
    NotificationWidget* m_note;
    TaskDelegate* m_delegate;
    UdpSync* m_udpSync;

    QTimer m_autoSaveTimer;
};

#endif // MAINWINDOW_H