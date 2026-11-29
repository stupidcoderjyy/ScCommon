cmake_minimum_required(VERSION 4.2)
project(ScCommon)

include(cmake/format.cmake)
include(cmake/add_test_target.cmake)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/$<0:>)

# 版本号
set(SC_COMMON_VERSION "3.5")

# 三方库
set(LIBS_ROOT ${PROJECT_SOURCE_DIR}/../CommonLibs CACHE STRING "Common Libs")

if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "${LIB_PREFIX_PATH}/${SC_COMMON_VERSION}")
else ()
    set(CMAKE_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}/${SC_COMMON_VERSION}")
endif()

# 头文件安装：把 json 与 reflect 下的头文件复制到 CMAKE_INSTALL_PREFIX 下面
install(DIRECTORY
    ${CMAKE_CURRENT_SOURCE_DIR}/src/common
    ${CMAKE_CURRENT_SOURCE_DIR}/src/json
    ${CMAKE_CURRENT_SOURCE_DIR}/src/reflect
    ${CMAKE_CURRENT_SOURCE_DIR}/src/stringify
    ${CMAKE_CURRENT_SOURCE_DIR}/src/async
    ${CMAKE_CURRENT_SOURCE_DIR}/src/io
    ${CMAKE_CURRENT_SOURCE_DIR}/src/cmd
    DESTINATION include
    FILES_MATCHING
    PATTERN "*.h"
    PATTERN "*.hpp"
)

install(FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/json.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/reflect.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/stringify.hpp
    DESTINATION include
)

add_subdirectory(thirdparty)
add_subdirectory(src)
add_subdirectory(benchmark)
add_subdirectory(test)
add_subdirectory(obsidian)

#
# 用于性能分析的目标
#
set(TARGET main)

add_executable(${TARGET} main.cpp)

target_link_libraries(${TARGET} PRIVATE
    sc::json
)

if (MSVC)
    target_compile_options(${TARGET} PRIVATE $<$<CONFIG:Release>:/O2>)
else ()
    target_compile_options(${TARGET} PRIVATE $<$<CONFIG:Release>:-O2>)
endif ()

# 代码格式化
add_format_target(format
    ${PROJECT_SOURCE_DIR}/src/**.h
    ${PROJECT_SOURCE_DIR}/src/**.hpp
    ${PROJECT_SOURCE_DIR}/benchmark/**.cpp
    ${PROJECT_SOURCE_DIR}/benchmark/**.inc
    ${PROJECT_SOURCE_DIR}/test/**.inc
    ${PROJECT_SOURCE_DIR}/test/**.cpp
)