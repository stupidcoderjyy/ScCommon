# 内嵌 googletest 时禁用其安装规则，避免向安装前缀写入测试框架文件
set(INSTALL_GTEST OFF CACHE BOOL "Disable googletest install rules" FORCE)
add_subdirectory(
    ${LIBS_ROOT}/googletest
    ${CMAKE_BINARY_DIR}/thirdparty/googletest
)
set_target_properties(gtest gtest_main PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<0:>")

# 内嵌 google benchmark 时禁用其测试/安装/工具规则，避免污染安装前缀
set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "Disable benchmark tests" FORCE)
set(BENCHMARK_ENABLE_INSTALL OFF CACHE BOOL "Disable benchmark install rules" FORCE)
set(BENCHMARK_ENABLE_DOXYGEN OFF CACHE BOOL "Disable benchmark docs" FORCE)
set(BENCHMARK_INSTALL_DOCS OFF CACHE BOOL "Disable benchmark docs install" FORCE)
set(BENCHMARK_INSTALL_TOOLS OFF CACHE BOOL "Disable benchmark tools install" FORCE)
add_subdirectory(
    ${LIBS_ROOT}/benchmark
    ${CMAKE_BINARY_DIR}/thirdparty/benchmark
)

# jsoncpp
set(JSONCPP_WITH_TESTS OFF CACHE BOOL "Disable jsoncpp tests" FORCE)
set(JSONCPP_WITH_POST_BUILD_UNITTEST OFF CACHE BOOL "Disable jsoncpp post-build tests" FORCE)
set(JSONCPP_WITH_EXAMPLE OFF CACHE BOOL "Disable jsoncpp examples" FORCE)
set(JSONCPP_WITH_INSTALL OFF CACHE BOOL "Disable jsoncpp install rules" FORCE)
set(JSONCPP_WITH_CMAKE_PACKAGE OFF CACHE BOOL "Disable jsoncpp cmake package" FORCE)
set(JSONCPP_WITH_PKGCONFIG_SUPPORT OFF CACHE BOOL "Disable jsoncpp pkg-config" FORCE)
add_subdirectory(
    ${LIBS_ROOT}/jsoncpp
    ${CMAKE_BINARY_DIR}/thirdparty/jsoncpp
)
