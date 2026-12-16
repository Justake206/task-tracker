#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStandardItemModel>
#include <QTimer>
#include "TaskItem.h"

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
class TaskDb;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void addTask();
    void editTask();
    void removeTask();
    void clearTasks();
    void updateProgress();
    void onItemChanged(QStandardItem* item);
    void checkWeather();
    void onWeatherReceived(double temp, const QString& desc);
    void exportTasksToFile();
    void shareTask();
    void shareTaskToIp();
    void onTaskReceived(const TaskItem& task);
    void onFindRequested();
    void showLogPath();

    // ЛР11: SQLite
    void saveToDb();
    void loadFromDb();

private:
    void setupUi();
    void saveTasksToJson();
    void loadTasksFromJson();
    QString getStorageFilePath() const;

    TaskItem itemFromIndex(const QModelIndex& index) const;
    void updateItemFromTask(QStandardItem* item, const TaskItem& task);
    void refreshStatus();

    QStandardItemModel* m_model = nullptr;
    QListView* m_view = nullptr;
    QLineEdit* m_searchEdit = nullptr;
    QPushButton* m_addBtn = nullptr;
    QPushButton* m_editBtn = nullptr;
    QPushButton* m_removeBtn = nullptr;
    QPushButton* m_clearBtn = nullptr;
    QPushButton* m_exportBtn = nullptr;
    QPushButton* m_weatherBtn = nullptr;
    QPushButton* m_shareBtn = nullptr;
    QPushButton* m_shareIpBtn = nullptr;
    QPushButton* m_logBtn = nullptr;
    QPushButton* m_saveDbBtn = nullptr;
    QPushButton* m_loadDbBtn = nullptr;
    QLabel* m_statusLabel = nullptr;
    QProgressBar* m_progressBar = nullptr;

    DigitFilter* m_digitFilter = nullptr;
    HotkeyFilter* m_hotkeyFilter = nullptr;
    ProgressCanvas* m_canvas = nullptr;
    WeatherClient* m_weatherClient = nullptr;
    NotificationWidget* m_note = nullptr;
    TaskDelegate* m_delegate = nullptr;
    UdpSync* m_udpSync = nullptr;
    TaskDb* m_db = nullptr;

    QTimer m_autoSaveTimer;
};

#endif // MAINWINDOW_H