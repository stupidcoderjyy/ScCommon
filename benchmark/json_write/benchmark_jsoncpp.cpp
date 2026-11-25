//
// Created by jiangyuyun3 on 2026/10/15.
//

#include <json/json.h>

#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

#define SC_BENCH_PREFIX jsoncpp_write_
#define SC_BENCH_FLAVOR_JSONCPP
#define SC_BENCH_TYPE Json::Value
#define SC_BENCH_JSON_TEXT()                            \
  std::string_view(                                     \
      R"({"a":{"b":42},"i":0,"u":7,"i64":-9007199254740993,)" \
      R"("u64":9007199254740993,"d":3.5,"flag":true,)"  \
      R"("s":"hello","list":[1,2,3,4,5],"obj":{"x":1,"y":2,"z":3}})")

namespace {

Json::Value MakeJson() {
  Json::CharReaderBuilder builder;
  Json::Value value;
  std::istringstream stream{std::string(SC_BENCH_JSON_TEXT())};
  std::string errors;
  if (!Json::parseFromStream(builder, stream, &value, &errors)) {
    throw std::runtime_error(errors);
  }
  return value;
}

}  // namespace

#define SC_BENCH_MAKE_JSON() MakeJson()
#include "benchmark_suite.inc"
