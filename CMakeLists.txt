# Минимальная версия CMake.
cmake_minimum_required(VERSION 3.16)
# Название проекта и язык.
project(TaskTracker VERSION 1.0.0 LANGUAGES CXX)

# Стандарт C++17.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

# Автоматическая обработка метаобъектов, форм и ресурсов.
# (В Qt 6.2 нет qt_standard_project_setup(), поэтому задаём вручную.)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Модули Qt: Core, Gui, Widgets, Sql (ЛР11), Network (ЛР12/13), Concurrent (ЛР9).
# Минимальная версия — 6.2 (совместимость с Ubuntu 22.04).
find_package(Qt6 6.2 REQUIRED COMPONENTS Core Gui Widgets Sql Network Concurrent)

# Цель — исполняемый файл.
qt_add_executable(TaskTracker
    TaskTracker/main.cpp
    TaskTracker/MainWindow.cpp
    TaskTracker/MainWindow.h
    TaskTracker/TaskItem.h
    TaskTracker/TaskDialog.cpp
    TaskTracker/TaskDialog.h
    TaskTracker/TaskDelegate.cpp
    TaskTracker/TaskDelegate.h
    TaskTracker/ProgressCanvas.cpp
    TaskTracker/ProgressCanvas.h
    TaskTracker/digitfilter.cpp
    TaskTracker/digitfilter.h
    TaskTracker/hotkeyfilter.cpp
    TaskTracker/hotkeyfilter.h
    TaskTracker/overlays.cpp
    TaskTracker/overlays.h
    TaskTracker/weatherclient.cpp
    TaskTracker/weatherclient.h
    TaskTracker/UdpSync.cpp
    TaskTracker/UdpSync.h
    TaskTracker/taskdb.cpp
    TaskTracker/taskdb.h
    TaskTracker/logger.cpp
    TaskTracker/logger.h
    tests/test_simple.cpp
    tests/test_simple.h
)

# Подключение модулей.
target_link_libraries(TaskTracker PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Sql
    Qt6::Network
    Qt6::Concurrent
)

# Для Windows: оконное приложение (без консоли) — по желанию.
set_target_properties(TaskTracker PROPERTIES
    WIN32_EXECUTABLE OFF
    MACOSX_BUNDLE OFF
)

# Установка.
install(TARGETS TaskTracker
    BUNDLE DESTINATION .
    RUNTIME DESTINATION bin
)