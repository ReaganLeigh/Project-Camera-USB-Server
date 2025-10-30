cmake_minimum_required(VERSION 3.22)
project(serveur CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED true)

include_directories(
    ${PROJECT_SOURCE_DIR}/inc
    ${PROJECT_SOURCE_DIR}/src
)

file(GLOB all_SRCS
    "${PROJECT_SOURCE_DIR}/inc/*.h"
    "${PROJECT_SOURCE_DIR}/src/*.cpp"
    "${PROJECT_SOURCE_DIR}/src/*.hpp"
)

# Find OpenCV
find_package(OpenCV REQUIRED)
add_executable(serveur src/serveur.cpp)
include_directories(${OpenCV_INCLUDE_DIRS})
target_link_libraries(serveur ${OPENCV_LIBRARIES})