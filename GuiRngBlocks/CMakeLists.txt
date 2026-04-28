cmake_minimum_required(VERSION 3.16)

project(GuiRngBlocks LANGUAGES CXX)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt5 COMPONENTS Widgets PrintSupport REQUIRED)

if(WIN32)
    find_package(Boost REQUIRED)
else()
    find_package(Boost REQUIRED)
endif()

file(GLOB_RECURSE PROJ_HEADER   ${CMAKE_CURRENT_SOURCE_DIR}/*.h*)
file(GLOB_RECURSE PROJ_SOURCE   ${CMAKE_CURRENT_SOURCE_DIR}/*.c*)
file(GLOB_RECURSE UI_FORMS      ${CMAKE_CURRENT_SOURCE_DIR}/*.ui)
file(GLOB_RECURSE UI_RESOURCES  ${CMAKE_CURRENT_SOURCE_DIR}/*.qrc)

if(NOT WIN32)
    add_executable(${PROJECT_NAME} ${PROJ_HEADER} ${PROJ_SOURCE} ${UI_FORMS} ${UI_RESOURCES})
else()
    add_executable(${PROJECT_NAME} WIN32 ${PROJ_HEADER} ${PROJ_SOURCE} ${UI_FORMS} ${UI_RESOURCES})
endif()

target_link_libraries(${PROJECT_NAME} PRIVATE
    libusb_wrapper
    UnderKit
    Qt5::Widgets
    Qt5::PrintSupport
    Boost::boost
    )

if (WIN32)
    find_package(Qt5 COMPONENTS QWindowsIntegrationPlugin REQUIRED)
    target_link_libraries(${PROJECT_NAME} PRIVATE
        Qt5::QWindowsIntegrationPlugin
    )
endif()

if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
target_link_libraries(${PROJECT_NAME} PRIVATE
    pthread
    )
endif()
