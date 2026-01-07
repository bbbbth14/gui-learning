cmake_minimum_required(VERSION 3.15)
project(LVGL_VSCode_Demo CXX C)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_C_STANDARD 11)

# LVGL configuration
add_definitions(-DLV_CONF_INCLUDE_SIMPLE)

# Find SDL2
find_package(SDL2 REQUIRED)
include_directories(${SDL2_INCLUDE_DIRS})

# Include directories
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/lvgl
    ${CMAKE_CURRENT_SOURCE_DIR}/lv_drivers
)

# Collect LVGL source files (v8) - keep as C
file(GLOB_RECURSE LVGL_SOURCES 
    lvgl/src/*.c
)

# Collect driver source files - keep as C
file(GLOB DRIVER_SOURCES
    lv_drivers/sdl/*.c
)

# Create executable with C++ source files
add_executable(lvgl_demo
    main.cpp
    display.cpp
    bootup.cpp
    setup_guide.cpp
    subsequent_boot.cpp
    main_ui.cpp
    common.cpp
    ${LVGL_SOURCES}
    ${DRIVER_SOURCES}
)

# Link SDL2
target_link_libraries(lvgl_demo 
    ${SDL2_LIBRARIES}
)

# Windows-specific console window
if(WIN32)
    target_link_options(lvgl_demo PRIVATE -mconsole)
endif()
