cmake_minimum_required(VERSION 3.16)
project(Lab6 LANGUAGES CXX)

# Встановлюємо стандарт C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Вмикаємо автоматичну генерацію MOC, UIC та RCC для Qt
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Пошук бібліотек Qt Widgets та Network (підтримка Qt6 або Qt5)
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Network)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Network)

# Програма 1: Lab6 (головний менеджер системи об'єктів)
add_executable(Lab6
    lab6_main.cpp
    manager_window.h
    manager_window.cpp
    param_dialog.h
    param_dialog.cpp
    ipc_common.h
)

# Програма 2: Object2 (генератор вектора випадкових чисел)
add_executable(Object2
    object2_main.cpp
    object2_window.h
    object2_window.cpp
    ipc_common.h
)

# Програма 3: Object3 (сортувальник чисел із буфера обміну)
add_executable(Object3
    object3_main.cpp
    object3_window.h
    object3_window.cpp
    ipc_common.h
)

# Налаштування попереджень компілятора, підтримки UTF-8 та бібліотек Qt для всіх трьох програм
foreach(target Lab6 Object2 Object3)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra)
    endif()
    target_link_libraries(${target} PRIVATE
        Qt${QT_VERSION_MAJOR}::Widgets
        Qt${QT_VERSION_MAJOR}::Network
    )
endforeach()
