add_benchmark_target(benchmark_json_path_access_nlohmann
    SOURCES nlohmann_benchmark.cpp
    LIBS sc::json
)

add_benchmark_target(benchmark_json_path_access_rapidjson
    SOURCES rapidjson_benchmark.cpp
    LIBS sc::json
)

add_benchmark_target(benchmark_json_path_access_jsoncpp
    SOURCES jsoncpp_benchmark.cpp
    LIBS sc::json
)
