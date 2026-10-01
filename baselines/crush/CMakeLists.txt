cmake_minimum_required(VERSION 3.20)

project(Crush)

# Set C++ standard version
set(CMAKE_CXX_STANDARD 17)

# -O3 Optimization for release version
# set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3 -march=core-avx2 -mavx2 -fopt-info-vec-optimized")
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3 -march=native -funroll-loops -mtune=native -DNDEBUG -fopt-info-vec-optimized")

# Set parallel compilation level as 4
set(CMAKE_BUILD_PARALLEL_LEVEL 4)

include_directories(${CMAKE_CURRENT_SOURCE_DIR})

file(GLOB_RECURSE LIB_SRC *.cpp *.c *.cc)

if(NOT ENABLE_CRUSH_ABLATION)
    # 排除消融实验文件
    list(REMOVE_ITEM LIB_SRC 
        "${CMAKE_CURRENT_SOURCE_DIR}/CrushAbCompressor.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/CrushAbDecompressor.cpp"
    )
endif()

add_library(crush STATIC ${LIB_SRC})
