# The following lines of boilerplate have to be in your project's CMakeLists
# in this exact order for cmake to work correctly
cmake_minimum_required(VERSION 3.22)
MESSAGE(STATUS "================================" )
MESSAGE(STATUS "Root Directory ...: " )
MESSAGE(STATUS "cmake root: " ${CMAKE_ROOT})
MESSAGE(STATUS "CMake Current Binary Dir: " ${CMAKE_CURRENT_BINARY_DIR})
MESSAGE(STATUS "Espressif IDF_PATH: " $ENV{IDF_PATH})
MESSAGE(STATUS "================================" )
set(EXTRA_COMPONENT_DIRS ../components)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(now010-led)
