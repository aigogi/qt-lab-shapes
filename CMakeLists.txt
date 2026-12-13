cmake_minimum_required(VERSION 3.16)
project(QtLab LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Ищем Qt 6, а если его нет, то Qt 5
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Sql)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Sql)

add_executable(qt_lab
    main.cpp
    mainwindow.h
    mainwindow.cpp
    shapeitem.h
    shapeitem.cpp
    linkitem.h
    linkitem.cpp
    database.h
    database.cpp
    countdelegate.h
    countdelegate.cpp
)

target_link_libraries(qt_lab PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Sql)