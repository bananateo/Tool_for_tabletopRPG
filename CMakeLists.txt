cmake_minimum_required(VERSION 3.16)
project(MyQtApp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(MyQtApp
    main.cpp
    grid/gridscene.hpp
    grid/gridscene.cpp
    ui/panel.hpp
    ui/panel.cpp
    ui/tokenlibrarywidget.hpp
    ui/tokenlibrarywidget.cpp
    ui/tokeneditordialog.hpp
    ui/tokeneditordialog.cpp
    ui/tokenstatsdialog.hpp
    ui/tokenstatsdialog.cpp
    grid/gridview.hpp
    grid/gridview.cpp
    grid/backgrounditem.hpp
    grid/backgrounditem.cpp
    tokens/tokentype.hpp
    tokens/tokentype.cpp
    tokens/tokenlibrary.hpp
    tokens/tokenlibrary.cpp
    tokens/tokenitem.hpp
    tokens/tokenitem.cpp
)

target_include_directories(MyQtApp PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(MyQtApp PRIVATE Qt6::Widgets)