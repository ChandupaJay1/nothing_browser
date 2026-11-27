cmake_minimum_required(VERSION 3.16)
project(noting_browser VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(noting_browser_core STATIC
    src/browser_config.cpp
)

target_include_directories(noting_browser_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_options(noting_browser_core PRIVATE
    -Wall -Wextra -Wpedantic
)

enable_testing()

add_executable(noting_browser_tests
    tests/test_browser_config.cpp
)

target_link_libraries(noting_browser_tests PRIVATE
    noting_browser_core
)

target_compile_options(noting_browser_tests PRIVATE
    -Wall -Wextra -Wpedantic
)

add_test(NAME noting_browser_unit_tests COMMAND noting_browser_tests)

find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(GTK4 QUIET gtk4)
    pkg_check_modules(WEBKITGTK QUIET webkitgtk-6.0)
endif()

if(GTK4_FOUND AND WEBKITGTK_FOUND)
    add_executable(noting_browser
        src/main.cpp
        src/memory_manager.cpp
        src/tab.cpp
        src/browser_window.cpp
        src/theme.cpp
    )

    target_include_directories(noting_browser PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${GTK4_INCLUDE_DIRS}
        ${WEBKITGTK_INCLUDE_DIRS}
    )

    target_link_directories(noting_browser PRIVATE
        ${GTK4_LIBRARY_DIRS}
        ${WEBKITGTK_LIBRARY_DIRS}
    )

    target_link_libraries(noting_browser PRIVATE
        noting_browser_core
        ${GTK4_LIBRARIES}
        ${WEBKITGTK_LIBRARIES}
    )

    target_compile_options(noting_browser PRIVATE
        -Wall -Wextra -Wpedantic
        ${GTK4_CFLAGS_OTHER}
        ${WEBKITGTK_CFLAGS_OTHER}
    )
else()
    message(STATUS "gtk4 and webkitgtk-6.0 were not found via pkg-config.")
    message(STATUS "Building pure C++ core + unit tests only.")
    message(STATUS "On Ubuntu/WSL2, install: sudo apt install libgtk-4-dev libwebkitgtk-6.0-dev pkg-config cmake ninja-build g++")
endif()
