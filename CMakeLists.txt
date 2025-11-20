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

# Find required packages
find_package(PkgConfig REQUIRED)
find_package(OpenCV REQUIRED)
pkg_check_modules(GPIOD REQUIRED libgpiod)

# Include directories for dependencies
include_directories(${GPIOD_INCLUDE_DIRS})

# Add executable
add_executable(serveur 
    src/serveur.cpp                
    src/serveurFunc.cpp     
    src/serveurCameraManager.cpp 
    src/serveurGpioManager.cpp
    src/serveurImageManager.cpp
    src/serveurNetworkManager.cpp
    src/serveurPhotoresistorManager.cpp
)

# Link libraries
target_link_libraries(serveur 
    ${OpenCV_LIBS}
    ${GPIOD_LIBRARIES}
    pthread
)