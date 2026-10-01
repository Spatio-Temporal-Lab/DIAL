cmake_minimum_required(VERSION 3.20)

project(DIAL)

set(CMAKE_CXX_STANDARD 17)

# 静态编译
set(CMAKE_EXE_LINKER_FLAGS "-static")
set(CMAKE_FIND_LIBRARY_SUFFIXES ".a")
set(BUILD_SHARED_LIBS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

get_filename_component(PROJECT_ROOT_DIR "${CMAKE_CURRENT_SOURCE_DIR}" ABSOLUTE)
add_definitions(-DPROJECT_ROOT_PATH="${PROJECT_ROOT_DIR}")

# 启用或禁用各个基线压缩算法的构建
# set(ENABLE_DEFLATE    ON)
# set(ENABLE_XZ         ON)
# set(ENABLE_LZ4        ON)
# set(ENABLE_LZ77       ON)
set(ENABLE_ZSTD       ON)
# set(ENABLE_SNAPPY     ON)
set(ENABLE_GORILLA    ON)
set(ENABLE_CHIMP      ON)
set(ENABLE_ELF        ON)
set(ENABLE_ELF_STAR   ON)
# set(ENABLE_FPC        ON)
set(ENABLE_ALP        ON)
set(ENABLE_CRUSH      ON)
set(ENABLE_DIAL       ON)

if(ENABLE_DEFLATE)
    add_subdirectory(baselines/deflate)
endif()

if(ENABLE_XZ)
    add_subdirectory(baselines/xz)
endif()

if(ENABLE_LZ4)
    add_subdirectory(baselines/lz4)
endif()

if(ENABLE_LZ77)
    add_subdirectory(baselines/lz77)
endif()

if(ENABLE_ZSTD)
    file(GLOB ZSTD_COMMON_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/baselines/zstd/lib/common/*.c")
    file(GLOB ZSTD_COMPRESS_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/baselines/zstd/lib/compress/*.c")
    file(GLOB ZSTD_DECOMPRESS_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/baselines/zstd/lib/decompress/*.c")
    add_library(libzstd_static STATIC
        ${ZSTD_COMMON_SOURCES}
        ${ZSTD_COMPRESS_SOURCES}
        ${ZSTD_DECOMPRESS_SOURCES}
    )
    target_include_directories(libzstd_static PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/baselines/zstd/lib
    )
    target_compile_definitions(libzstd_static PRIVATE
        XXH_NAMESPACE=ZSTD_
        ZSTD_LEGACY_SUPPORT=0
        ZSTD_DISABLE_ASM
    )
endif()

if(ENABLE_SNAPPY)
    add_subdirectory(baselines/snappy)
endif()

if(ENABLE_GORILLA)
    add_subdirectory(baselines/gorilla)
endif()

if(ENABLE_CHIMP)
    add_subdirectory(baselines/chimp128)
endif()

if(ENABLE_ELF)
    add_subdirectory(baselines/elf)
endif()

if(ENABLE_ELF_STAR)
    add_subdirectory(baselines/elf_star)
endif()

if(ENABLE_FPC)
    add_subdirectory(baselines/fpc)
endif()

if(ENABLE_ALP)
    add_subdirectory(baselines/alp)
endif()

if(ENABLE_CRUSH)
    add_subdirectory(baselines/crush)
endif()

if(ENABLE_DIAL)
    add_library(dial
        DIAL/src/compressor/dial_compressor.cc
        DIAL/src/decompressor/dial_decompressor.cc
    )
    add_library(dial32
        DIAL/src/compressor/dial_compressor_32.cc
        DIAL/src/decompressor/dial_decompressor_32.cc
    )
    target_include_directories(dial PUBLIC
        ${CMAKE_SOURCE_DIR}/DIAL/src
        ${CMAKE_SOURCE_DIR}/baselines/crush
    )
    target_include_directories(dial32 PUBLIC
        ${CMAKE_SOURCE_DIR}/DIAL/src
        ${CMAKE_SOURCE_DIR}/baselines/crush
    )
endif()

include_directories(${CMAKE_CURRENT_SOURCE_DIR})

message(STATUS "[SelfCheck] Loading GoogleTest module")

set(GTEST_VER "1.14.0")
include(FetchContent)

FetchContent_Declare(
        googletest
        DOWNLOAD_EXTRACT_TIMESTAMP true
        URL https://github.com/google/googletest/archive/refs/tags/v${GTEST_VER}.tar.gz)

FetchContent_MakeAvailable(googletest)

message(STATUS "[SelfCheck] Loaded GoogleTest module")

if(ENABLE_DEFLATE)
    list(APPEND ALL_TEST_SRC unit_test/deflate_test.cc)
endif()

if(ENABLE_XZ)
    list(APPEND ALL_TEST_SRC unit_test/xz_test.cc)
endif()

if(ENABLE_LZ4)
    list(APPEND ALL_TEST_SRC unit_test/lz4_test.cc)
endif()

if(ENABLE_LZ77)
    list(APPEND ALL_TEST_SRC unit_test/lz77_test.cc)
endif()

if(ENABLE_GORILLA)
    list(APPEND ALL_TEST_SRC unit_test/gorilla_test.cc)
endif()

if(ENABLE_CHIMP)
    list(APPEND ALL_TEST_SRC unit_test/chimp_test.cc)
endif()

if(ENABLE_ELF)
    list(APPEND ALL_TEST_SRC unit_test/elf_test.cc)
endif()

if(ENABLE_ELF_STAR)
    list(APPEND ALL_TEST_SRC unit_test/elf_star_test.cc)
endif()

if(ENABLE_FPC)
    list(APPEND ALL_TEST_SRC unit_test/fpc_test.cc)
endif()

if(ENABLE_CRUSH)
    list(APPEND ALL_TEST_SRC unit_test/crush_test.cc)
endif()

if(ENABLE_DIAL)
    list(APPEND ALL_TEST_SRC unit_test/dial_test.cc)
    list(APPEND ALL_TEST_SRC unit_test/dial32_test.cc)
endif()

if(ENABLE_ALP)
    list(APPEND ALL_TEST_SRC unit_test/alp_test.cc)
endif()

set(TEST_SRC ${ALL_TEST_SRC})
enable_testing()
include(GoogleTest)

if(TEST_SRC)
    foreach(F ${TEST_SRC})
        get_filename_component(TEST_PROG ${F} NAME_WE)
        add_executable(${TEST_PROG} ${F})
        string(REPLACE "_test" "" LIB_NAME ${TEST_PROG})

        target_sources(${TEST_PROG} PRIVATE Perf_file_utils.cc)

        target_link_libraries(${TEST_PROG} PRIVATE ${LIB_NAME} GTest::gtest_main)
        gtest_discover_tests(${TEST_PROG})
        set_target_properties(${TEST_PROG} PROPERTIES EXCLUDE_FROM_ALL FALSE)
    endforeach(F)
endif()

add_executable(PerformanceProgram Perf_test.cc Perf_lossless.cc Perf_file_utils.cc)

if(ENABLE_DEFLATE)
    target_link_libraries(PerformanceProgram PRIVATE deflate)
endif()

if(ENABLE_XZ)
    target_link_libraries(PerformanceProgram PRIVATE xz)
endif()

if(ENABLE_LZ4)
    target_link_libraries(PerformanceProgram PRIVATE lz4)
endif()

if(ENABLE_LZ77)
    target_link_libraries(PerformanceProgram PRIVATE lz77)
endif()

if(ENABLE_ZSTD)
    target_link_libraries(PerformanceProgram PRIVATE libzstd_static)
endif()

if(ENABLE_SNAPPY)
    target_link_libraries(PerformanceProgram PRIVATE snappy)
endif()

if(ENABLE_GORILLA)
    target_link_libraries(PerformanceProgram PRIVATE gorilla)
endif()

if(ENABLE_CHIMP)
    target_link_libraries(PerformanceProgram PRIVATE chimp)
endif()

if(ENABLE_ELF)
    target_link_libraries(PerformanceProgram PRIVATE elf)
endif()

if(ENABLE_ELF_STAR)
    target_link_libraries(PerformanceProgram PRIVATE elf_star)
endif()

if(ENABLE_FPC)
    target_link_libraries(PerformanceProgram PRIVATE fpc)
endif()

if(ENABLE_ALP)
    target_link_libraries(PerformanceProgram PRIVATE alp)
endif()

if(ENABLE_CRUSH)
    target_link_libraries(PerformanceProgram PRIVATE crush)
endif()

if(ENABLE_DIAL)
    target_link_libraries(PerformanceProgram PRIVATE dial dial32)
endif()

if(ENABLE_DIAL)
    add_executable(DIALAblationProgram tools/dial_ablation_benchmark.cc)
    target_link_libraries(DIALAblationProgram PRIVATE dial)

    add_executable(DIALSampleSizeProgram tools/dial_sample_size_benchmark.cc)
    target_link_libraries(DIALSampleSizeProgram PRIVATE dial)

    add_executable(DIAL32SampleSizeProgram
        tools/dial32_sample_size_benchmark.cc)
    target_link_libraries(DIAL32SampleSizeProgram PRIVATE dial32)

endif()

# crush 与 elf_star 均含 PostOfficeSolver；静态链接时需允许多重定义，且 crush 后链接优先
if(ENABLE_CRUSH AND ENABLE_ELF_STAR)
    target_link_options(PerformanceProgram PRIVATE -Wl,--allow-multiple-definition)
endif()

target_link_libraries(PerformanceProgram PRIVATE GTest::gtest_main)

gtest_discover_tests(PerformanceProgram
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    TEST_FILTER "Perf.Overall:Perf.Overall32"
)
