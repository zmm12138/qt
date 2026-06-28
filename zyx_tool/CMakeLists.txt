cmake_minimum_required(VERSION 3.16)

project(zyx_tool VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Sql)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Sql)

set(PROJECT_SOURCES
    main.cpp
    mainwindow.cpp
    mainwindow_annotation.cpp
    mainwindow_training.cpp
    mainwindow_quantization.cpp
    mainwindow_inference.cpp
    mainwindow.h
    database.cpp
    database.h
)

add_executable(zyx_tool ${PROJECT_SOURCES}
    mainwindow_annotation.cpp
    mainwindow_training.cpp
    mainwindow_quantization.cpp
    mainwindow_inference.cpp)

target_link_libraries(zyx_tool PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Sql
)

set_target_properties(zyx_tool PROPERTIES
    WIN32_EXECUTABLE TRUE
)

set(PYTHON_SCRIPTS
    train_yolo.py
    inference_yolo.py
    quantize_model.py
)
add_custom_target(Python_Scripts SOURCES ${PYTHON_SCRIPTS})