set(TARGET sc_io)

# 纯头文件库
add_library(${TARGET} INTERFACE)
add_library(sc::io ALIAS ${TARGET})

target_include_directories(${TARGET} INTERFACE
    # 三方库
    ${PROJECT_SOURCE_DIR}/thirdparty/nlohmann/include
    ${PROJECT_SOURCE_DIR}/thirdparty/rapidjson/include
    # 项目测试使用的头文件路径
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(${TARGET} INTERFACE
    sc::compile_options
)

if (ENABLE_SIMD STREQUAL "SSE42")
    if (CMAKE_HOST_SYSTEM_PROCESSOR MATCHES "AMD64" OR CMAKE_HOST_SYSTEM_PROCESSOR MATCHES "x86_64")
        add_library(sse4_2 INTERFACE IMPORTED)
        if (MSVC)
            target_compile_options(sse4_2 INTERFACE /arch:AVX)
        else ()
            target_compile_options(sse4_2 INTERFACE -msse4.2)
        endif ()
        target_link_libraries(${TARGET} INTERFACE sse4_2)
        target_compile_definitions(${TARGET} INTERFACE ENABLE_SSE)
    endif ()
endif ()