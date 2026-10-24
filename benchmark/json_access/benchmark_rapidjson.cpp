//
// Created by jiangyuyun3 on 2026/10/15.
//

#include <rapidjson/document.h>

#include <cstdint>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>

#define SC_BENCH_PREFIX rapidjson_access_
#define SC_BENCH_TYPE rapidjson::Value
#define SC_BENCH_JSON_TEXT()                                          \
  std::string_view(                                                   \
      R"({"a":{"b":42},"u":7,"i64":-9007199254740993,)"               \
      R"("u64":9007199254740993,"d":3.5,"flag":true,"s":"hello",)"    \
      R"("list":[1,2,3,4,5],)"                                        \
      R"("long_list":[1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,)" \
      R"(19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,)"     \
      R"(37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,)"     \
      R"(55,56,57,58,59,60,61,62,63,64,65,66,67,68,69,70,71,72,)"     \
      R"(73,74,75,76,77,78,79,80,81,82,83,84,85,86,87,88,89,90,)"     \
      R"(91,92,93,94,95,96,97,98,99,100],)"                           \
      R"("obj":{"x":1,"y":2,"z":3},)"                                 \
      R"("long_nested_key":{"long_nested_value":42},)"                \
      R"("unsigned_value":7,"signed_64_value":-9007199254740993,)"    \
      R"("unsigned_64_value":9007199254740993,"double_value":3.5,)"   \
      R"("boolean_value":true,"string_value":"hello"})")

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

#define SC_BENCH_MAKE_JSON() MakeJson()
#include "benchmark_suite.inc"

std::map<std::string, std::int64_t> SC_BENCH_NATIVE_OBJECT_MAP(
    const SC_BENCH_TYPE& json) {
  std::map<std::string, std::int64_t> out;
  const auto& obj = json["obj"];
  for (auto it = obj.MemberBegin(); it != obj.MemberEnd(); ++it) {
    out.emplace(std::string(it->name.GetString(), it->name.GetStringLength()),
                it->value.GetInt64());
  }
  return out;
}

std::int64_t SC_BENCH_NATIVE_OBJECT_SUM(const SC_BENCH_TYPE& json) {
  std::int64_t sum = 0;
  const auto& obj = json["obj"];
  for (auto it = obj.MemberBegin(); it != obj.MemberEnd(); ++it) {
    sum += it->value.GetInt64();
    sum += static_cast<std::int64_t>(it->name.GetStringLength());
  }
  return sum;
}

std::pair<std::vector<std::int64_t>, std::int64_t> SC_BENCH_NATIVE_ARRAY_SCAN(
    const SC_BENCH_TYPE& json, const char* key) {
  const auto& list = json[key];
  std::vector<std::int64_t> copied;
  copied.reserve(list.Size());
  for (auto it = list.Begin(); it != list.End(); ++it) {
    copied.push_back(it->GetInt64());
  }
  const auto& again = json[key];
  std::int64_t sum = 0;
  for (auto it = again.Begin(); it != again.End(); ++it) {
    sum += it->GetInt64();
  }
  return {std::move(copied), sum};
}
