cmake_minimum_required(VERSION 3.20)

project(XZ)

# Set C++ standard version
set(CMAKE_CXX_STANDARD 17)

# -O3 Optimization for release version
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3")

# Set parallel compilation level as 4
set(CMAKE_BUILD_PARALLEL_LEVEL 4)

include_directories(${CMAKE_CURRENT_SOURCE_DIR})

# Find liblzma
# Note: Need to install:    sudo apt-get install pkg-config     sudo apt-get install liblzma-dev
find_package(PkgConfig REQUIRED)
pkg_check_modules(LZMA REQUIRED liblzma)

# Scan and collect all source code file
file(GLOB_RECURSE LIB_SRC *.cc)

add_library(xz STATIC ${LIB_SRC})
target_link_libraries(xz ${LZMA_LIBRARIES})
target_include_directories(xz PUBLIC ${LZMA_INCLUDE_DIRS})