cmake_minimum_required(VERSION 3.20)
project(AirballMap VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(airball_core
    src/dock_state_machine.cpp
    src/status_lights.cpp
)
target_include_directories(airball_core PUBLIC include)

if(MSVC)
    target_compile_options(airball_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(airball_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(airball_dock src/dock_main.cpp)
target_link_libraries(airball_dock PRIVATE airball_core)

add_executable(airball_drone src/drone_main.cpp)
target_link_libraries(airball_drone PRIVATE airball_core)

add_executable(airball_glasses src/glasses_main.cpp)
target_link_libraries(airball_glasses PRIVATE airball_core)

# Optional graphical applications. Core builds do not require Qt.
find_package(Qt6 COMPONENTS Widgets QUIET)
if(Qt6_FOUND)
    add_executable(airball_console
        src/gui_main.cpp
        src/dashboard_window.cpp
    )
    target_link_libraries(airball_console PRIVATE airball_core Qt6::Widgets)
    target_include_directories(airball_console PRIVATE include)

    add_executable(airball_glasses_preview src/glasses_gui_main.cpp)
    target_link_libraries(airball_glasses_preview PRIVATE Qt6::Widgets)
endif()

enable_testing()
add_executable(airball_tests tests/dock_state_machine_tests.cpp)
target_link_libraries(airball_tests PRIVATE airball_core)
add_test(NAME airball_state_machine COMMAND airball_tests)
