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
    src/main.cpp
    src/windows/MainWindow.cpp
    src/windows/MainWindow.h
    src/windows/TaskDialog.cpp
    src/windows/TaskDialog.h
    src/models/TaskItem.h
    src/widgets/TaskDelegate.cpp
    src/widgets/TaskDelegate.h
    src/widgets/ProgressCanvas.cpp
    src/widgets/ProgressCanvas.h
    src/widgets/overlays.cpp
    src/widgets/overlays.h
    src/core/digitfilter.cpp
    src/core/digitfilter.h
    src/core/hotkeyfilter.cpp
    src/core/hotkeyfilter.h
    src/core/logger.cpp
    src/core/logger.h
    src/api/weatherclient.cpp
    src/api/weatherclient.h
    src/network/UdpSync.cpp
    src/network/UdpSync.h
    src/storage/taskdb.cpp
    src/storage/taskdb.h
    resources/resources.qrc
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

# Include-директории: чтобы короткие #include "TaskItem.h" и т.п. находились.
target_include_directories(TaskTracker PRIVATE
    src
    src/core
    src/models
    src/widgets
    src/windows
    src/storage
    src/network
    src/api
)

# MSVC: читать исходники как UTF-8 (убирает C4828 при русском тексте).
if(MSVC)
    target_compile_options(TaskTracker PRIVATE /utf-8)
endif()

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