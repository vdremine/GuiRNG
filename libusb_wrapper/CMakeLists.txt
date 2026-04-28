cmake_minimum_required(VERSION 3.16)

project(libusb_wrapper)

find_package(libusb REQUIRED)
find_package(fmt REQUIRED)
find_package(Boost REQUIRED)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB_RECURSE PROJ_HEADER ${CMAKE_CURRENT_SOURCE_DIR}/*.h*)
file(GLOB_RECURSE PROJ_SOURCE ${CMAKE_CURRENT_SOURCE_DIR}/*.c*)

add_library(${PROJECT_NAME} STATIC ${PROJ_HEADER} ${PROJ_SOURCE})

target_link_libraries(${PROJECT_NAME} PUBLIC
    libusb::libusb
    fmt::fmt
    Boost::boost
    UnderKit
)
