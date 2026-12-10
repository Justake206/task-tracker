#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStringListModel>
#include <QTimer>

class QListView;
class QLineEdit;
class QPushButton;
class QLabel;
class QProgressBar;
class DigitFilter;
class HotkeyFilter;
class ProgressCanvas;
class WeatherClient;
class NotificationWidget; // Из ЛР8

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
    void removeTask();
    void clearTasks();
    void checkWeather();
    void onWeatherReceived(double temp, const QString& desc);
    void updateProgress();

private:
    void setupUi();
    void saveTasksToJson();
    void loadTasksFromJson();
    QString getStorageFilePath() const;

    QStringListModel* m_model;
    QListView* m_view;
    QLineEdit* m_input;
    QLineEdit* m_minutesEdit;
    QPushButton* m_addBtn;
    QPushButton* m_removeBtn;
    QPushButton* m_clearBtn;
    QPushButton* m_weatherBtn;
    QLabel* m_statusLabel;
    QProgressBar* m_progressBar;

    // Компоненты из предыдущих лаб
    DigitFilter* m_digitFilter;
    HotkeyFilter* m_hotkeyFilter;
    ProgressCanvas* m_canvas;
    WeatherClient* m_weatherClient;
    NotificationWidget* m_note; // Из ЛР8
};

#endif // MAINWINDOW_H