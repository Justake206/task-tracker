#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStringListModel>
#include <QTimer>
#include <QMetaObject>
#include <QColor>

class QListView;
class QLineEdit;
class QComboBox;
class QPushButton;
class QLabel;
class TaskDelegate;
class ProgressCanvas;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private slots:
    void addTask();                 // ЛР5: CRUD
    void removeTask();              // ЛР5: CRUD
    void clearTasks();              // ЛР5: CRUD
    void toggleTimer();             // ЛР3: старт/стоп таймера
    void onTimerTimeout();          // ЛР3: тик напоминания
    void addDynamicPriority();      // ЛР3: динамическая кнопка + соединение
    void updateProgress();          // ЛР6: пересчёт и перерисовка холста

private:
    void setupUi();
    void refreshStatus();

    // Данные (ЛР5)
    QStringListModel* m_model;
    QListView* m_view;
    TaskDelegate* m_delegate;

    // UI
    QLineEdit* m_input;
    QComboBox* m_priorityBox;
    QPushButton* m_addBtn;
    QPushButton* m_removeBtn;
    QPushButton* m_clearBtn;
    QLabel* m_statusLabel;
    ProgressCanvas* m_canvas; // ЛР6

    // ЛР3: таймер
    QTimer m_timer;
    QMetaObject::Connection m_timerConn;
    bool m_blinkPhase = false; // фаза мигания для срочных задач
};

#endif // MAINWINDOW_H