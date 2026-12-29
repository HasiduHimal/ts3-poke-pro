cmake_minimum_required(VERSION 3.16)
project(PokeProPlugin LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt5 REQUIRED COMPONENTS Core Gui Widgets)

add_library(poke_pro_win64 SHARED
    src/plugin.cpp
    src/plugin.h
    src/pokedialog.cpp
    src/pokedialog.h
)

target_include_directories(poke_pro_win64 PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(poke_pro_win64 PRIVATE
    Qt5::Core
    Qt5::Gui
    Qt5::Widgets
)

if(WIN32)
    target_compile_definitions(poke_pro_win64 PRIVATE
        UNICODE
        _UNICODE
        _CRT_SECURE_NO_WARNINGS
    )
endif()

set_target_properties(poke_pro_win64 PROPERTIES
    PREFIX ""
    OUTPUT_NAME "poke_pro_win64"
)
