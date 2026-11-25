#include <nlohmann/json.hpp>

#define JSON_TYPE nlohmann::json
#define JSON_TEST_NAME NlohmannTest

using J = JSON_TYPE;

#include "json_benchmark_suite.h"
