cmake_minimum_required(VERSION 3.21)
project(PuntoVentaAbarrotes VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets Sql PrintSupport)

qt_add_executable(PuntoVenta
    src/main.cpp
    src/Database.cpp
    src/MainWindow.cpp
    include/Database.h
    include/MainWindow.h
)

target_include_directories(PuntoVenta PRIVATE include)
target_link_libraries(PuntoVenta PRIVATE
    Qt6::Widgets
    Qt6::Sql
    Qt6::PrintSupport
)

if(WIN32)
    set_target_properties(PuntoVenta PROPERTIES WIN32_EXECUTABLE TRUE)
endif()
