add_test_target(test_json_jsoncpp
    SOURCES jsoncpp_test.cpp
    LIBS sc::json
)
add_test_target(test_json_nlohmann
    SOURCES nlohmann_test.cpp
    LIBS sc::json
)
add_test_target(test_json_rapidjson
    SOURCES rapidjson_test.cpp
    LIBS sc::json
)
add_test_target(test_json_all
    SOURCES
    jsoncpp_test.cpp
    nlohmann_test.cpp
    rapidjson_test.cpp
    LIBS sc::json
)
add_test_target(test_json_path
    SOURCES json_path_test.cpp
    LIBS sc::json
)
