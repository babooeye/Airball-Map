cmake_minimum_required(VERSION 3.20)
project(AirballMap VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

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

# Standalone field-flight simulator that publishes telemetry to airball_hub.
add_executable(airball_drone_sim src/drone_sim_main.cpp)
if(WIN32)
    target_link_libraries(airball_drone_sim PRIVATE ws2_32)
endif()

add_executable(airball_glasses src/glasses_main.cpp)
target_link_libraries(airball_glasses PRIVATE airball_core)

# Cross-platform LAN simulator hub used to test dock and glasses clients in separate VMs.
add_library(airball_prototype_core src/prototype_simulation.cpp)
target_include_directories(airball_prototype_core PUBLIC include)
if(MSVC)
    target_compile_options(airball_prototype_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(airball_prototype_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(airball_hub src/prototype_server.cpp)
target_link_libraries(airball_hub PRIVATE airball_prototype_core Threads::Threads)
if(WIN32)
    target_link_libraries(airball_hub PRIVATE ws2_32)
endif()

# Copy browser UI next to build outputs so the hub can run from the build directory.
file(COPY ${CMAKE_SOURCE_DIR}/web DESTINATION ${CMAKE_BINARY_DIR})
install(TARGETS airball_hub airball_drone_sim RUNTIME DESTINATION .)
install(DIRECTORY web DESTINATION .)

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

add_executable(airball_prototype_tests tests/prototype_simulation_tests.cpp)
target_link_libraries(airball_prototype_tests PRIVATE airball_prototype_core)
add_test(NAME airball_prototype_simulation COMMAND airball_prototype_tests)
