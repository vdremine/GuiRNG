cmake_minimum_required(VERSION 3.16)

project(UnderKit)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(spdlog REQUIRED)

set(PROJ_HEADER
    ${CMAKE_CURRENT_SOURCE_DIR}/linearfit.h
    ${CMAKE_CURRENT_SOURCE_DIR}/quanlogger.h
    ${CMAKE_CURRENT_SOURCE_DIR}/times.hpp
)

set(PROJ_SOURCE
    ${CMAKE_CURRENT_SOURCE_DIR}/linearfit.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/quanlogger.cpp
)

add_library(${PROJECT_NAME} STATIC ${PROJ_HEADER} ${PROJ_SOURCE})

target_link_libraries(${PROJECT_NAME} PUBLIC
    spdlog::spdlog
)

target_compile_definitions(${PROJECT_NAME} PUBLIC ${QUANNODES_DEFS})
