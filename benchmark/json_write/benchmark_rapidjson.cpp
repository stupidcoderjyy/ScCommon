//
// Created by jiangyuyun3 on 2026/10/15.
//

#include <rapidjson/document.h>

#include <stdexcept>
#include <string_view>

#define SC_BENCH_PREFIX rapidjson_write_
#define SC_BENCH_TYPE rapidjson::Value
#define SC_BENCH_JSON_TEXT()                            \
  std::string_view(                                     \
      R"({"a":{"b":42},"i":0,"u":7,"i64":-9007199254740993,)" \
      R"("u64":9007199254740993,"d":3.5,"flag":true,)"  \
      R"("s":"hello","list":[1,2,3,4,5],"obj":{"x":1,"y":2,"z":3}})")

rapidjson::MemoryPoolAllocator<>& TestPool() {
  static rapidjson::MemoryPoolAllocator<> pool;
  return pool;
}

namespace {

rapidjson::Value MakeJson() {
  rapidjson::Document doc;
  doc.Parse(SC_BENCH_JSON_TEXT().data(), SC_BENCH_JSON_TEXT().size());
  if (doc.HasParseError()) {
    throw std::runtime_error("rapidjson parse error");
  }
  return {doc, TestPool()};
}

}  // namespace

#define SC_BENCH_NATIVE_ALLOC(doc) (::TestPool())
#define SC_BENCH_MAKE_JSON() MakeJson()
#include "benchmark_suite.inc"
