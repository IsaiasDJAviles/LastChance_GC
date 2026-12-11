cmake_minimum_required(VERSION 3.15)
project(gd_editor C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Usa raylib instalado en el sistema; si no lo encuentra, lo descarga y compila.
find_package(raylib 5.0 QUIET)
if (NOT raylib_FOUND)
    include(FetchContent)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BUILD_GAMES    OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG        5.5
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(raylib)
endif()

file(GLOB SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.c)
add_executable(gd_editor ${SOURCES})
target_include_directories(gd_editor PRIVATE src)
target_link_libraries(gd_editor PRIVATE raylib)

if (MSVC)
    # /utf-8: los fuentes están en UTF-8 (acentos y "¡" en los textos)
    target_compile_options(gd_editor PRIVATE /W3 /utf-8)
    target_compile_definitions(gd_editor PRIVATE _CRT_SECURE_NO_WARNINGS)
    # Que F5 en Visual Studio ejecute el juego y no ALL_BUILD
    set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT gd_editor)
    # nivel.txt se guarda junto al proyecto al depurar
    set_property(TARGET gd_editor PROPERTY VS_DEBUGGER_WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
else()
    target_compile_options(gd_editor PRIVATE -Wall -Wextra)
    target_link_libraries(gd_editor PRIVATE m)
endif()

if (APPLE)
    target_link_libraries(gd_editor PRIVATE "-framework IOKit" "-framework Cocoa" "-framework OpenGL")
endif()
