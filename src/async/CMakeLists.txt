set(TARGET sc_async)

# 纯头文件库
add_library(${TARGET} INTERFACE)
add_library(sc::async ALIAS ${TARGET})

target_include_directories(${TARGET} INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(${TARGET} INTERFACE sc::compile_options)
