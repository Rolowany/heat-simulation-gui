cmake_minimum_required(VERSION 3.16)
project(heat-simulation-gui LANGUAGES CXX)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets OpenGL)

qt_standard_project_setup()

add_subdirectory(thermal-conductivity-evaluators-main)

file(GLOB_RECURSE LIB_SOURCES CONFIGURE_DEPENDS
        gui/src/*.cpp
        gui/headers/*.h
        gui/headers/*.hpp
)
add_library(gui_logic STATIC ${LIB_SOURCES})
target_include_directories(gui_logic PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/gui/headers)

target_link_libraries(gui_logic
        PRIVATE
        Qt6::Core
        Qt6::Widgets
        Qt6::OpenGL
        thermal_conductivity_evaluators
)

qt_add_executable(heat-simulation-gui
        WIN32 MACOSX_BUNDLE
        main.cpp
        mainwindow.cpp
        mainwindow.h
        mainwindow.ui
)

target_link_libraries(heat-simulation-gui
        PRIVATE
        Qt6::Core
        Qt6::Widgets
        Qt6::OpenGL
        gui_logic
        thermal_conductivity_evaluators
)

install(TARGETS heat-simulation-gui
        BUNDLE  DESTINATION .
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
# ---- Tests (Qt Test) ----
option(BUILD_GUI_TESTS "Build GUI tests" ON)
if(BUILD_GUI_TESTS)
    enable_testing()
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_subdirectory(tests)
endif()
