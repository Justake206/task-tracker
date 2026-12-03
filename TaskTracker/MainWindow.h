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
class QCheckBox;
class TaskDelegate;
class ProgressCanvas;
class DigitFilter;
class HotkeyFilter;
class SpinnerWidget;
class NotificationWidget;
class FadeDialog;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    bool event(QEvent* e) override;          // ЛР7: диспетчер своего окна
    void closeEvent(QCloseEvent* e) override; // ЛР7: accept/ignore

private slots:
    // ЛР5: CRUD
    void addTask();
    void removeTask();
    void clearTasks();

    // ЛР3: таймер, динамика
    void toggleTimer();
    void onTimerTimeout();
    void addDynamicPriority();

    // ЛР6: прогресс
    void updateProgress();

    // ЛР7: фильтры и хоткеи
    void toggleDigitFilter(bool on);
    void onSave();   // Ctrl+S
    void onNew();    // Ctrl+N
    void onFind();   // Ctrl+F

    // ЛР8: синхронизация (спиннер) и уведомления
    void startSync();   // показать спиннер + fade in + «синхронизация»
    void finishSync();  // спиннер fade out + уведомление
    void showAbout();   // FadeDialog «О программе»
    void showNotification(const QString& text); // всплывающее уведомление

private:
    void setupUi();
    void refreshStatus();
    void log(const QString& line);

    // Данные (ЛР5)
    QStringListModel* m_model;
    QListView* m_view;
    TaskDelegate* m_delegate;

    // UI
    QLineEdit* m_input;
    QLineEdit* m_minutesEdit;    // ЛР7: «только цифры»
    QComboBox* m_priorityBox;
    QPushButton* m_addBtn;
    QPushButton* m_removeBtn;
    QPushButton* m_clearBtn;
    QLabel* m_statusLabel;
    ProgressCanvas* m_canvas;      // ЛР6

    // ЛР7
    QCheckBox* m_filterCheck;
    DigitFilter* m_digitFilter;
    HotkeyFilter* m_hotkeyFilter;
    int m_blockedCount = 0;

    // ЛР8
    SpinnerWidget* m_spinner;
    NotificationWidget* m_note;
    FadeDialog* m_dialog;
    QTimer m_syncTimer; // «синхронизация» на 2 секунды

    // ЛР3: таймер напоминаний
    QTimer m_timer;
    QMetaObject::Connection m_timerConn;
    bool m_blinkPhase = false;
};

#endif // MAINWINDOW_H