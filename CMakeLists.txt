cmake_minimum_required(VERSION 3.21)

project(mini-gcs
    VERSION 0.1.0
    DESCRIPTION "Minimal Qt/QML ground control station with a UDP vehicle simulator"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Network Gui Quick QuickControls2 LinguistTools Test)
qt_standard_project_setup(REQUIRES 6.5)
if(QT_KNOWN_POLICY_QTP0004)
    qt_policy(SET QTP0004 NEW)
endif()

if(NOT MSVC)
    add_compile_options(-Wall -Wextra)
endif()

enable_testing()

add_subdirectory(common)
add_subdirectory(sim)
add_subdirectory(gcs)
add_subdirectory(tests)
