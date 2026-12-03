# Task Tracker — менеджер задач

**Дисциплина:** Основы кроссплатформенного программирования  
**Тип проекта:** Сквозной проект (развивается в течение семестра)  
**Тема:** Трекер задач (Task Tracker)

**Выполнил:** Красненькин Р. А.  
**Группа:** ПИЖ-б-о-24-1  
**Направление:** 09.03.04 «Программная инженерия»

**Год:** 2026

---

## О проекте

**Task Tracker** — кроссплатформенное GUI-приложение на Qt для управления задачами. Разрабатывается как **сквозной проект** по дисциплине «Основы кроссплатформенного программирования» и развивается с каждой лабораторной работой.

К концу семестра проект должен стать полноценным приложением: с моделью данных, хранением в SQLite, экспортом/импортом, многопоточностью и сетевой синхронизацией.

---

## Текущее состояние

**Этап 1 (после ЛР2): Каркас приложения**

- ✅ Главное окно с меню: **Файл / Правка / Справка**
- ✅ Панель инструментов с кнопками
- ✅ Статус-бар
- ✅ Центральный виджет (заглушка)
- ✅ Адаптивный интерфейс (окно 800×600, растягивается)

**Этап 2 (после ЛР3–6): Функциональный трекер**

- ✅ **Model-View-Delegate (ЛР5):** задачи в `QStringListModel`, отображение в `QListView`, кастомный делегат `TaskDelegate` с цветными точками приоритета и рамкой (`paint` + `save()`/`restore()`)
- ✅ **CRUD через модель (ЛР5):** добавление (`insertRow` + `setData`), удаление (`removeRow`), очистка (`setStringList({})`) — view обновляется по сигналам модели
- ✅ **Адаптивная компоновка (ЛР4):** `QFormLayout` для ввода, `addStretch()` для кнопок, `setContentsMargins()` / stretch-факторы, view тянется по вертикали
- ✅ **QTimer и лямбда-слоты (ЛР3):** таймер напоминаний (каждые 3 сек) проверяет наличие срочных задач `(!!)` и мигает кругом прогресса красным/синим
- ✅ **Динамические соединения (ЛР3):** кнопка «+ Приоритет» создаётся в рантайме, подключается лямбдой с контекстом `this`, через 5 сек исчезает (`QTimer::singleShot` + `disconnect`)
- ✅ **QPainter (ЛР6):** `ProgressCanvas` рисует круг прогресса (`drawEllipse`, `drawArc`, `drawText`) с `Antialiasing`; перерисовка только через `update()`
- ✅ Логирование `qDebug()`: `[INIT]`, `[CRUD]`, `[TIMER]`, `[DYNAMIC]`, `[PROGRESS]`

**Этап 3 (после ЛР7–8): Фильтры, хоткеи, анимации**

- ✅ **eventFilter (ЛР7):** `DigitFilter` разрешает ввод только цифр в поле «минут» с сохранением стандартного поведения (Backspace, стрелки, Ctrl+C/V/X/A); блокирует вставку с проверкой буфера, контекстное меню, drag&drop
- ✅ **Глобальные хоткеи (ЛР7):** `Ctrl+S`/`Ctrl+N` через `QShortcut` (`Qt::ApplicationShortcut`), `Ctrl+F` через `HotkeyFilter` на `qApp` с быстрым отсевом по `type()`
- ✅ **closeEvent (ЛР7):** подтверждение закрытия окна через `accept()`/`ignore()`
- ✅ **event() окна (ЛР7):** диспетчер своего объекта логирует Ctrl-сочетания
- ✅ **QPropertyAnimation (ЛР8):** `SpinnerWidget` с `Q_PROPERTY(angle)`, `Q_PROPERTY(spinColor)` — бесконечное вращение + fade in/out через `QGraphicsOpacityEffect`; показывается во время «синхронизации» (2 сек)
- ✅ **Группы анимаций (ЛР8):** `QSequentialAnimationGroup` (slide → pause → fade) для выезжающих уведомлений `NotificationWidget`
- ✅ **Fade-диалог (ЛР8):** `FadeDialog` с плавным появлением/исчезновением через `windowOpacity` (окно верхнего уровня)
- ✅ Логирование `qDebug()`: `[BLOCK]`, `[HOTKEY]`, `[FILTER]`, `[SYNC]`, `[NOTIFY]`, `[DIALOG]`, `[SPIN]`

---

## Технологии

- **Qt 6.8.3** — фреймворк (модули Core, GUI, Widgets)
- **C++17**
- **Visual Studio 2022** + **Qt VS Tools** — среда разработки
- **Git + GitHub** — контроль версий

---

## Стек развития (по этапам семестра)

| Этап | Лабы | Что добавляется | Статус |
|---|---|---|---|
| 1 | 1–4 | Каркас приложения, главное окно, интерфейс | ✅ Выполнен |
| 2 | 5–7 | Model-View, список сущностей, добавление/удаление, таймер, QPainter | ✅ Выполнен (ЛР3–6) |
| 3 | 8–9 | Графика, анимации, кастомизация (QPainter, QSS) | ✅ Выполнен (ЛР7–8) |
| 4 | 10–11 | Хранение данных (SQLite, JSON/CSV, QSettings) | ⏳ В плане |
| 5 | 12–14 | Сеть, API, многопоточность (QThread, QNetwork) | ⏳ В плане |
| 6 | 15–18 | Финализация, CMake, deploy, документация | ⏳ В плане |

---

## Структура проекта

```text
task-tracker/
├── .gitignore
├── README.md
├── CHANGELOG.md
├── TaskTracker.sln
├── TaskTracker/
│   ├── TaskTracker.vcxproj
│   ├── TaskTracker.pro
│   ├── main.cpp
│   ├── MainWindow.h
│   ├── MainWindow.cpp
│   ├── TaskDelegate.h        ← ЛР5: кастомный делегат (paint + save/restore)
│   ├── TaskDelegate.cpp
│   ├── ProgressCanvas.h      ← ЛР6: холст QPainter (круг прогресса)
│   ├── ProgressCanvas.cpp
│   ├── DigitFilter.h         ← ЛР7: фильтр «только цифры» (eventFilter)
│   ├── DigitFilter.cpp
│   ├── HotkeyFilter.h        ← ЛР7: глобальный хоткей Ctrl+F (eventFilter на qApp)
│   ├── HotkeyFilter.cpp
│   ├── SpinnerWidget.h       ← ЛР8: анимированный спиннер (QPropertyAnimation)
│   ├── SpinnerWidget.cpp
│   ├── Overlays.h            ← ЛР8: уведомление (slide→pause→fade), fade-диалог
│   └── Overlays.cpp
└── screenshots/
    ├── 01-window.png


CRUD (ЛР5)
Добавление: слот addTask() берёт текст, приоритет и минуты, добавляет в строку, вызывает m_model->insertRow() + setData(). Модель излучает rowsInserted + dataChanged → QListView перерисовывается, TaskDelegate::paint() рисует новую строку с цветной точкой. Уведомление «Задача добавлена» (ЛР8).

Удаление: removeTask() берёт m_view->currentIndex(), вызывает m_model->removeRow() → rowsRemoved → view обновляется.

Очистка: clearTasks() → m_model->setStringList({}) → modelReset → view пуст.

Делегат (ЛР5)
TaskDelegate::paint():

Фон выделения на всю ширину (в save()/restore()).

Базовый paint для текста (сдвинут вправо на 20 px).

Цветная точка: красная для (!!), оранжевая для (!), зелёная для обычных.

Тонкая рамка вокруг ячейки.

Всё в save()/restore().

Редактирование по двойному клику (setEditTriggers(DoubleClicked)) — базовая реализация QStyledItemDelegate для QStringListModel.

Таймер напоминаний (ЛР3)
«Старт/Стоп таймер» → toggleTimer(): QTimer (3000 мс).

Каждые 3 сек onTimerTimeout() ищет (!!) в модели:

есть → круг мигает красным/синим, статус «⚠ ВНИМАНИЕ»;

нет → круг синий, статус «Срочных нет».

Соединение сохранено в QMetaObject::Connection m_timerConn.

Динамическая кнопка «+ Приоритет» (ЛР3)
Создаёт в рантайме QPushButton("Срочно!").

Динамическое connect лямбдой с контекстом this: ставит (!!) выделенной задаче через setData + уведомление (ЛР8).

Через 5 сек QTimer::singleShot → disconnect(conn) + btn->deleteLater().

Круг прогресса (ЛР6)
ProgressCanvas::paintEvent():

QPainter p(this) локально, setRenderHint(Antialiasing).

Серый фон drawEllipse, дуга drawArc(completed*360/total), текст «N/M».

Перерисовка только через update() (в setProgress/setColor).

Фильтр «только цифры» (ЛР7)
DigitFilter::eventFilter для поля «минут»:

Служебные клавиши (Backspace, стрелки, Tab, Enter, Escape) → return false.

Ctrl-комбинации: C/X/A/Z → return false; Ctrl+V/Shift+Insert — проверка буфера (isDigitsOnly).

Символы: только цифры → return false, иначе emit inputBlocked + return true.

ContextMenu/Drop → return true (блокировка).

Чекбокс «Фильтр цифр включён» → installEventFilter/removeEventFilter в рантайме.

Глобальные хоткеи (ЛР7)
Ctrl+S/Ctrl+N → QShortcut с Qt::ApplicationShortcut.

Ctrl+F → HotkeyFilter на qApp: быстрый отсев по type(), затем Ctrl+F → emit findRequested() + return true.

closeEvent → QMessageBox::question → accept()/ignore().

Спиннер и синхронизация (ЛР8)
Кнопка «Синхронизация» → startSync(): m_spinner->fadeIn(250) + startSpin(), m_syncTimer.start() (однократный, 2000 мс).

По истечении → finishSync(): fadeOut(300) + stopSpin(), уведомление «Синхронизация завершена».

SpinnerWidget: Q_PROPERTY(angle), Q_PROPERTY(spinColor), сеттеры зовут update(). Бесконечное вращение (0→360, Linear, loop=-1). Fade через QGraphicsOpacityEffect (дочерний виджет).

Уведомления и fade-диалог (ЛР8)
NotificationWidget::showAnimated — QSequentialAnimationGroup: slide (geometry, OutCubic) → QPauseAnimation → fade (opacity эффекта, InQuad) → по finished hide().

FadeDialog::showAnimated — windowOpacity 0→1 (InOutQuad); fadeOutAndClose — 1→0 (OutQuad), по finished hide() + setWindowOpacity(1.0).


Скриншоты
Главное окно
![Главное окно](screenshots/01-window.png)

Автор
Красненькин Роман Александрович
Группа ПИЖ-б-о-24-1
Направление 09.03.04 «Программная инженерия»