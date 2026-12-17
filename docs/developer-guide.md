# Руководство разработчика Task Tracker Pro

[Главная страница](../README.md) · [Руководство пользователя](user-guide.md) · [Исходники версии 1.0](https://github.com/Justake206/task-tracker/tree/f32b8ae/TaskTracker)

## Архитектура

Точка входа — `TaskTracker/main.cpp`. После создания QApplication программа задаёт имена организации Justake206 и приложения TaskTracker, запускает самопроверки и создаёт MainWindow. Окно связывает интерфейс, хранилища и сетевые клиенты через сигналы и слоты Qt.

```mermaid
flowchart TD
    D[TaskDialog] --> T[TaskItem]
    T --> W[MainWindow]
    W <--> M[QStandardItemModel]
    M --> V[QListView]
    V --> A[TaskDelegate]
    W --> P[ProgressCanvas и QProgressBar]
    W --> N[NotificationWidget]
    W <--> J[(tasks.json)]
    W <--> B[TaskDb]
    B <--> S[(tasks.db)]
    W <--> U[UdpSync]
    U <--> R[UDP 45454]
    W <--> C[WeatherClient]
    C <--> H[Open-Meteo]
    W --> L[Logger]
    L --> F[app.log]
```

Рабочий список живёт в QStandardItemModel. TaskItem переносит значения между представлениями данных. Загрузка из JSON и SQLite заново заполняет модель. Поступивший по сети объект добавляется отдельной строкой.

## Карта классов

Все пути в таблицах относятся к каталогу `TaskTracker/`.

### Интерфейс

| Класс и файл | Назначение и точки входа |
|---|---|
| MainWindow, `MainWindow.cpp` | `setupUi()` собирает окно. Слоты `addTask()`, `editTask()`, `removeTask()`, `clearTasks()` изменяют модель. `applyDarkTheme()` и `applyLightTheme()` задают стили. |
| TaskDialog, `TaskDialog.cpp` | `applyTheme()` оформляет форму. `setTask()` заполняет поля, `task()` возвращает значения после принятия диалога. Название проверяется в MainWindow. |
| TaskDelegate, `TaskDelegate.cpp` | `paint()` рисует флажок, метку приоритета, текст, дату и город. `sizeHint()` задаёт высоту строки, `setThemeColors()` обновляет палитру. |
| ProgressCanvas, `ProgressCanvas.cpp` | `setProgress(completed, total)` обновляет счётчики. `paintEvent()` рисует окружность, дугу и дробь с помощью QPainter. |
| NotificationWidget, `overlays.cpp` | `showAnimated()` последовательно запускает движение, паузу и затухание. При завершении группа анимаций скрывает виджет. |

### Данные, сеть и служебные классы

| Компонент | Методы, сигналы и связи |
|---|---|
| TaskItem, `TaskItem.h` | `toJson()` и статический `fromJson()` преобразуют задачу в QJsonObject и обратно. Даты кодируются в ISO 8601. |
| TaskDb, `taskdb.cpp` | `open()` открывает SQLite и создаёт таблицу. `saveTasks()` записывает список в транзакции, `loadTasks()` читает записи, `close()` освобождает соединение. Ошибки возвращаются через QString*. |
| UdpSync, `UdpSync.cpp` | `start(45454)` привязывает сокет. `sendTask()` отправляет Broadcast, `sendTaskTo()` — адресный пакет. Слот `readPendingDatagrams()` обрабатывает readyRead. Сигналы — `taskReceived` и `logMessage`. |
| WeatherClient, `weatherclient.cpp` | `requestWeather()` вызывает `startGeocoding()`, затем `startWeather()`. Завершение запросов обрабатывают лямбды. Результат передаётся через `weatherReceived` или `weatherFailed`. |
| HotkeyFilter, `hotkeyfilter.cpp` | `eventFilter()` на qApp перехватывает Ctrl+F. Сигнал `findRequested` вызывает `MainWindow::onFindRequested()`. |
| DigitFilter, `digitfilter.cpp` | `eventFilter()` проверяет ввод и вставку цифр, при отказе испускает `inputBlocked`. К полям текущей формы этот фильтр не подключён. |
| Logger, `logger.cpp` | `install()` устанавливает `messageHandler()` для сообщений Qt. `filePath()` сообщает путь к журналу, `shutdown()` завершает запись. |

## Данные задачи

В файле `tasks.json` верхний уровень содержит массив `tasks`. Тот же формат одной задачи передаётся в поле `payload` UDP-пакета.

```json
{
  "tasks": [
    {
      "id": -1,
      "title": "Подготовить отчёт",
      "description": "Вставить диаграммы",
      "city": "Ставрополь",
      "deadline": "2026-12-18",
      "priority": 1,
      "isDone": false
    }
  ]
}
```

| Поле TaskItem | Роль модели Qt | Столбец SQLite в tasks |
|---|---|---|
| id | В модели не хранится | INTEGER PRIMARY KEY AUTOINCREMENT |
| title | DisplayRole | TEXT NOT NULL |
| description | UserRole + 1 | TEXT |
| city | UserRole + 2 | TEXT |
| deadline | UserRole + 3, QDate | TEXT |
| priority | UserRole + 4, значения 0, 1, 2 | INTEGER DEFAULT 0 |
| isDone | CheckStateRole | INTEGER DEFAULT 0 |

Методы `itemFromIndex()` и `updateItemFromTask()` определяют соответствие ролей полям. Приоритеты по порядку — обычная, важная и срочная задача. При чтении из модели id остаётся равным −1. При записи TaskDb выполняет DELETE и серию INSERT без id, поэтому ключи SQLite не сохраняют идентичность задач между записями.

## Поток данных при изменении задачи

```mermaid
sequenceDiagram
    actor User as Пользователь
    participant W as MainWindow
    participant D as TaskDialog
    participant M as QStandardItemModel
    participant J as tasks.json
    User->>W: Редактировать
    W->>M: Чтение ролей выбранной строки
    M-->>W: Значения полей
    W->>W: Формирование TaskItem в itemFromIndex
    W->>D: setTask и exec
    alt OK и непустое название
        D-->>W: task
        W->>M: updateItemFromTask с прежним isDone
        M-->>W: itemChanged
        W->>W: updateProgress
        W-->>User: Уведомление об изменении
    else Отмена или пустое название
        W-->>User: Прежние данные
    end
    Note over W,J: Каждые 30 секунд и при закрытии окна
    W->>J: saveTasksToJson для всего списка
```

- **Поиск.** Обработчик textChanged приводит запрос, заголовок и описание к нижнему регистру и вызывает `setRowHidden()`. Метод `refreshStatus()` считает видимые строки. Прогресс рассчитывается по всей модели.
- **Экспорт.** `exportTasksToFile()` копирует задачи в QList на потоке интерфейса. Лямбда QtConcurrent::run получает копию и записывает UTF-8. QFutureWatcher сообщает о завершении через finished.
- **UDP.** Пакет содержит `type` со значением `task_transfer`, `senderId` и `payload`. Сокет игнорирует собственные пакеты. `onTaskReceived()` добавляет новую строку без проверки дубликатов.
- **Хранилища.** `loadTasksFromJson()` вызывается на старте. Слоты `saveToDb()` и `loadFromDb()` работают по кнопкам. Все три файла данных и журнала находятся в QStandardPaths::AppDataLocation.

## Сборка и упаковка

Нужны CMake от 3.16, компилятор C++17 и Qt от 6.2 с модулями Core, Gui, Widgets, Sql, Network и Concurrent. В корневом CMakeLists.txt включены AUTOMOC, AUTOUIC и AUTORCC. Все команды выполняются из корня проекта.

### Windows, Visual Studio 2022 x64

Для Qt 6.8.3 и MSVC выполните в PowerShell следующие команды. При другом пути установки измените переменную `$qt`.

```powershell
$qt = 'C:\Qt\6.8.3\msvc2022_64'
cmake -S . -B build_cmake -G "Visual Studio 17 2022" -A x64 "-DCMAKE_PREFIX_PATH=$qt"
cmake --build build_cmake --config Release
New-Item -ItemType Directory -Force dist/windows
Copy-Item build_cmake/Release/TaskTracker.exe dist/windows/
& "$qt\bin\windeployqt.exe" --release .\dist\windows\TaskTracker.exe
.\dist\windows\TaskTracker.exe
```

Проверьте наличие `platforms/qwindows.dll` и `sqldrivers/qsqlite.dll`. Распространяйте папку целиком. В репозитории также есть `TaskTracker.sln` и `TaskTracker/TaskTracker.vcxproj`.

### Linux, Ubuntu

```bash
sudo apt install build-essential cmake qt6-base-dev libqt6sql6-sqlite
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j4
./build/TaskTracker
```

Для проверки готового бинарного файла выполните `ldd dist/linux/TaskTracker`. Он использует системные библиотеки. Собранный локально файл находится в `build/TaskTracker`.

## Самопроверки

Запустите собранный файл из терминала. В `main.cpp` вызов `runSelfTests()` из [tests/test_simple.cpp](https://github.com/Justake206/task-tracker/blob/f32b8ae/tests/test_simple.cpp) предшествует созданию главного окна и установке Logger. Ищите сообщения **[TEST]** в выводе процесса.

| Проверка | Условие успеха |
|---|---|
| TaskItem JSON | После сериализации и чтения совпадают название, описание, город, срок, приоритет и отметка выполнения. |
| TaskDb open, save, load, match | База `:memory:` открылась, две записи сохранились и прочитались. Проверяются размер списка, название первой задачи и отметка второй. |

Ожидаемая итоговая строка — `[TEST] Итог: ВСЕ ТЕСТЫ ПРОЙДЕНЫ`. При FAIL найдите первую неуспешную операцию. Для ошибки open проверьте плагин QSQLITE. Возвращаемое значение проверки в main не обрабатывается, поэтому окно может открыться и при ошибке.

## Проверка интеграции

Используйте тестовый профиль без ценных записей. Самопроверки при запуске не затрагивают пользовательскую базу, но кнопки главного окна работают с настоящим файлом.

| Сценарий | Действия | Ожидаемый результат |
|---|---|---|
| Пустое название | Введите пробелы в поле названия и нажмите OK | Новая строка не появляется. |
| Снимок SQLite | Сохраните две задачи в БД, удалите одну из списка и загрузите БД | Снова видны две задачи с прежними отметками. |
| Получение UDP | На двух компьютерах запустите программу. Выделите строку и отправьте её по IP второго компьютера | На втором компьютере добавляется одна строка с теми же полями. |
| Погода | Запросите погоду для Ставрополя при доступном сервисе | В строке состояния видны температура и ветер. Демонстрационное значение не подтверждает доступ к API. |
| Журнал | Измените задачу и откройте файл по пути из окна «Журнал» | Появляется сообщение «Задача обновлена» с её названием. При превышении 1 МиБ предыдущий журнал переносится в `app.log.1`. |

## Как добавить напоминания о сроке

1. В `MainWindow.h` объявите слот `checkDeadlines()` и поле `QTimer m_reminderTimer`.
2. В `setupUi()` добавьте флажок «Напоминать о сроках». В конструкторе после создания m_note свяжите timeout со слотом через connect. По переключению флажка запускайте или останавливайте таймер.
3. В слоте получите задачи через `itemFromIndex()`. Пропустите выполненные задачи и даты, отличные от QDate::currentDate(). Покажите сводку через `showAnimated()` один раз в день.
4. Запишите число напоминаний через `qInfo()`. Проверьте пустой список, сегодняшнюю и завтрашнюю даты, выполненную задачу и повторное срабатывание таймера. Для напоминания только по дате менять формат файла не требуется.

## Стиль кода и ограничения

- Используйте C++17. Имена классов пишите в PascalCase, методов — в lowerCamelCase, поля класса начинайте с `m_`. Комментируйте назначение класса, контракты методов и причины нестандартных решений.
- Заголовки дней недели и номеров недель скрыты в TaskDialog для обхода дефекта оформления календаря Windows.
- При сетевой ошибке WeatherClient возвращает демонстрационное значение 22,5 °C. Сигнал weatherFailed при неизвестном городе сейчас не связан с обработчиком MainWindow.
- При добавлении поля обновите TaskItem, оба преобразования ролей, диалог, JSON, SQL-запросы и тесты. Для существующих баз предусмотрите миграцию схемы.
