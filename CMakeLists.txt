cmake_minimum_required(VERSION 3.5)

project(Pulmonary VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

find_package(Qt5 REQUIRED COMPONENTS Core Gui Charts SerialPort Sql Network Widgets Qml Quick)

file(GLOB_RECURSE PROJECT_SOURCES
    "main.cpp"
    "Common/*.cpp"
    "Common/*.h"
    "MainWindow/*.cpp"
    "MainWindow/*.h"
    "MainWindow/*.ui"
    "Module_*/*.cpp"
    "Module_*/*.h"
    "Module_*/*.ui"
    "qml.qrc"
)

if(WIN32)
    list(APPEND PROJECT_SOURCES Pulmonary_resource.rc)
endif()

if(ANDROID)
    add_library(Pulmonary SHARED
        ${PROJECT_SOURCES}
    )
else()
    add_executable(Pulmonary
        ${PROJECT_SOURCES}
    )
endif()

target_link_libraries(Pulmonary PRIVATE
    Qt5::Core
    Qt5::Gui
    Qt5::Charts
    Qt5::SerialPort
    Qt5::Sql
    Qt5::Network
    Qt5::Widgets
    Qt5::Qml
    Qt5::Quick
)

# Install configuration
install(TARGETS Pulmonary
    BUNDLE DESTINATION .
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)

install(FILES run_pulmonary.sh
    DESTINATION bin
    PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE
)
