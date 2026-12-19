// MainWindow.h — главное окно Task Tracker Pro: CRUD, JSON, SQLite, UDP, HTTP, таймер,
// QPainter, анимация, eventFilter, QtConcurrent, журнал, темы, меню, фильтр (ЛР2–ЛР15, ЛР17).

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

// QMainWindow — базовый класс главного окна (меню, статус-бар) (ЛР2).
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
class QCheckBox;
class QShortcut;
class QMenu;
class DigitFilter;
class HotkeyFilter;
class ProgressCanvas;
class WeatherClient;
class NotificationWidget;
class TaskDelegate;
class UdpSync;
class TaskDb;

// Главное окно Task Tracker Pro.
// Объединяет CRUD, JSON (ЛР10), SQLite (ЛР11), UDP (ЛР12), HTTP (ЛР13),
// QTimer (ЛР3), QPainter (ЛР6), QPropertyAnimation (ЛР8), eventFilter (ЛР7),
// QtConcurrent (ЛР9), журнал (ЛР15), тёмную/светлую тему (QSS), меню и фильтр (ЛР17).
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    // Конструктор: настраивает журнал, интерфейс, модули, загружает задачи.
    explicit MainWindow(QWidget* parent = nullptr);
    // Деструктор: закрывает БД и журнал.
    ~MainWindow() override;

protected:
    // Перехват закрытия окна: сохраняет задачи.
    void closeEvent(QCloseEvent* event) override;

private slots:
    // --- CRUD задач (ЛР5) ---
    void addTask();      // Добавить задачу через диалог.
    void editTask();     // Редактировать выбранную задачу.
    void removeTask();   // Удалить выбранную задачу (с подтверждением).
    void clearTasks();   // Очистить весь список.

    // --- Прогресс (ЛР6) ---
    void updateProgress();

    // --- Реакция на чекбокс задачи (ЛР5) ---
    void onItemChanged(QStandardItem* item);

    // --- Погода (ЛР13) ---
    void checkWeather();
    void onWeatherReceived(double temp, const QString& desc);

    // --- Экспорт в TXT (ЛР10 + ЛР9) ---
    void exportTasksToFile();

    // --- UDP-синхронизация (ЛР12) ---
    void shareTask();
    void shareTaskToIp();
    void onTaskReceived(const TaskItem& task);

    // --- Поиск (ЛР17, Ctrl+F) ---
    void onFindRequested();

    // --- Журнал (ЛР15) ---
    void showLogPath();

    // --- SQLite (ЛР11) ---
    void saveToDb();
    void loadFromDb();

    // --- Фильтр по приоритету (ЛР17) ---
    void applyPriorityFilter(int index);

private:
    // Создание интерфейса, QSS, иконок.
    void setupUi();
    // Применение тёмной/светлой темы (QSS + цвета делегата).
    void applyDarkTheme();
    void applyLightTheme();
    // Сохранение/загрузка задач в JSON.
    void saveTasksToJson();
    void loadTasksFromJson();
    // Путь к файлу tasks.json в AppData.
    QString getStorageFilePath() const;

    // Преобразование QModelIndex <-> TaskItem.
    TaskItem itemFromIndex(const QModelIndex& index) const;
    void updateItemFromTask(QStandardItem* item, const TaskItem& task);
    // Обновление статус-бара (счётчик, поиск).
    void refreshStatus();

    // --- Виджеты ---
    QStandardItemModel* m_model = nullptr;   // Модель задач (ЛР5).
    QListView* m_view = nullptr;             // Представление списка задач.
    QLineEdit* m_searchEdit = nullptr;       // Поле поиска (ЛР17).
    QComboBox* m_priorityFilter = nullptr;   // Фильтр по приоритету (ЛР17).
    QPushButton* m_addBtn = nullptr;         // Кнопка «Добавить задачу».
    QPushButton* m_editBtn = nullptr;        // Кнопка «Редактировать».
    QPushButton* m_removeBtn = nullptr;      // Кнопка «Удалить».
    QPushButton* m_clearBtn = nullptr;       // Кнопка «Очистить всё».
    QPushButton* m_exportBtn = nullptr;      // Кнопка «Экспорт в TXT».
    QPushButton* m_weatherBtn = nullptr;     // Кнопка «Погода в городе».
    QPushButton* m_shareBtn = nullptr;       // Кнопка «Поделиться (Broadcast)».
    QPushButton* m_shareIpBtn = nullptr;     // Кнопка «Отправить на IP...».
    QPushButton* m_logBtn = nullptr;         // Кнопка «Журнал».
    QPushButton* m_saveDbBtn = nullptr;      // Кнопка «Сохранить в БД».
    QPushButton* m_loadDbBtn = nullptr;      // Кнопка «Загрузить из БД».
    QCheckBox* m_themeCheck = nullptr;       // Переключатель «Тёмная тема».
    QLabel* m_statusLabel = nullptr;         // Статус-бар.
    QProgressBar* m_progressBar = nullptr;   // Полоса прогресса.

    // --- Компоненты из лабораторных работ ---
    DigitFilter* m_digitFilter = nullptr;    // Фильтр «только цифры» (ЛР7).
    HotkeyFilter* m_hotkeyFilter = nullptr;  // Перехватчик Ctrl+F (ЛР7).
    ProgressCanvas* m_canvas = nullptr;      // Круглый индикатор (ЛР6).
    WeatherClient* m_weatherClient = nullptr;// HTTP-клиент погоды (ЛР13).
    NotificationWidget* m_note = nullptr;    // Уведомления (ЛР8).
    TaskDelegate* m_delegate = nullptr;      // Делегат отрисовки (ЛР5).
    UdpSync* m_udpSync = nullptr;            // UDP-синхронизация (ЛР12).
    TaskDb* m_db = nullptr;                  // SQLite-хранилище (ЛР11).

    QTimer m_autoSaveTimer; // Таймер автосохранения (ЛР3).
};

#endif