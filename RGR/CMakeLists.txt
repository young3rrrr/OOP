cmake_minimum_required(VERSION 3.16)
project(RGR LANGUAGES CXX)

# Встановлюємо стандарт C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Вмикаємо автоматичну генерацію MOC, UIC та RCC для Qt
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Пошук бібліотек Qt Widgets (підтримка Qt6 або Qt5)
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

# Список вихідних файлів проєкту
set(PROJECT_SOURCES
    main.cpp
    mainwindow.h
    mainwindow.cpp
    files.h
    files.cpp
    processor.h
    processor.cpp
    viewer.h
    viewer.cpp
    toolbar.h
    toolbar.cpp
    resources.qrc
)

# Створення виконуваного файлу
add_executable(RGR ${PROJECT_SOURCES})

# Увімкнення попереджень компілятора та підтримки UTF-8 (GCC/Clang та MS Visual Studio)
if(MSVC)
    target_compile_options(RGR PRIVATE /W4 /utf-8)
else()
    target_compile_options(RGR PRIVATE -Wall -Wextra)
endif()

# Підключення модуля Widgets до проєкту
target_link_libraries(RGR PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)
