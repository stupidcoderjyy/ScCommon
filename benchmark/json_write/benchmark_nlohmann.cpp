//
// Created by jiangyuyun3 on 2026/10/15.
//

#include <nlohmann/json.hpp>

#include <string_view>

#define SC_BENCH_PREFIX nlohmann_write_
#define SC_BENCH_FLAVOR_NLOHMANN
#define SC_BENCH_TYPE nlohmann::json
#define SC_BENCH_JSON_TEXT()                                            \
  std::string_view(                                                     \
      R"({"a":{"b":42},"u":7,"i64":-9007199254740993,)"              \
      R"("u64":9007199254740993,"d":3.5,"flag":true,)"               \
      R"("s":"hello","list":[1,2,3,4,5],"obj":{"x":1,"y":2,"z":3}})")
#define SC_BENCH_MAKE_JSON() SC_BENCH_TYPE::parse(SC_BENCH_JSON_TEXT())
#include "benchmark_suite.inc"
