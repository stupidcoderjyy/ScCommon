// 每个 JSON 库的 Write 基准文件先定义以下宏，再包含本文件：
//   SC_BENCH_PREFIX      用例名前缀
//   SC_BENCH_TYPE        JSON 库类型
//   SC_BENCH_JSON_TEXT() 基准数据
//   SC_BENCH_MAKE_JSON() 解析后的 JSON
//   SC_BENCH_FLAVOR_*    选择原生写入写法
#pragma once

#include <benchmark/benchmark.h>

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "json/json_array_writer.h"
#include "json/json_owner.h"
#include "json/json_traits.h"
#include "json/json_writer.h"

using namespace sc::json;

#define SC_BENCH_CONCAT_IMPL(a, b) a##b
#define SC_BENCH_CONCAT(a, b) SC_BENCH_CONCAT_IMPL(a, b)
#define SC_BENCH_NAME(x) SC_BENCH_CONCAT(SC_BENCH_PREFIX, x)
#define SC_BENCH_STR_IMPL(x) #x
#define SC_BENCH_STR(x) SC_BENCH_STR_IMPL(x)
#define SC_BENCH_REGISTER(fn) BENCHMARK(fn)->Name(SC_BENCH_STR(fn))

#if defined(SC_BENCH_FLAVOR_NLOHMANN)
#define SC_BENCH_NATIVE_SET_INT(doc, node, v) ((node) = (v))
#define SC_BENCH_NATIVE_SET_DOUBLE(doc, node, v) ((node) = (v))
#define SC_BENCH_NATIVE_SET_BOOL(doc, node, v) ((node) = (v))
#define SC_BENCH_NATIVE_SET_STRING(doc, node, v) ((node) = std::string(v))
#define SC_BENCH_NATIVE_ADD_INT(doc, key, v) ((doc)[key] = (v))
#define SC_BENCH_NATIVE_ADD_STRING(doc, key, v) \
  ((doc)[key] = std::string(v))
#define SC_BENCH_NATIVE_ADD_NESTED_INT(doc, parent, key, v) \
  ((doc)[parent][key] = (v))
#define SC_BENCH_NATIVE_ALLOC(doc)
#define SC_BENCH_ARRAY_RESET(doc, key) ((doc)[key] = SC_BENCH_TYPE::array())
#define SC_BENCH_ARRAY_APPEND_ITEM(doc, key, id, res) \
  do {                                                \
    SC_BENCH_TYPE item;                               \
    item["op_cond_id"] = (id);                        \
    item["res"] = (res);                              \
    (doc)[key].push_back(std::move(item));            \
  } while (false)
#elif defined(SC_BENCH_FLAVOR_JSONCPP)
#define SC_BENCH_NATIVE_SET_INT(doc, node, v) ((node) = (v))
#define SC_BENCH_NATIVE_SET_DOUBLE(doc, node, v) ((node) = (v))
#define SC_BENCH_NATIVE_SET_BOOL(doc, node, v) ((node) = (v))
#define SC_BENCH_NATIVE_SET_STRING(doc, node, v) ((node) = std::string(v))
#define SC_BENCH_NATIVE_ADD_INT(doc, key, v) ((doc)[key] = (v))
#define SC_BENCH_NATIVE_ADD_STRING(doc, key, v) \
  ((doc)[key] = std::string(v))
#define SC_BENCH_NATIVE_ADD_NESTED_INT(doc, parent, key, v) \
  ((doc)[parent][key] = (v))
#define SC_BENCH_NATIVE_ALLOC(doc)
#define SC_BENCH_ARRAY_RESET(doc, key) \
  ((doc)[key] = SC_BENCH_TYPE(::Json::arrayValue))
#define SC_BENCH_ARRAY_APPEND_ITEM(doc, key, id, res) \
  do {                                                \
    SC_BENCH_TYPE item(::Json::objectValue);          \
    item["op_cond_id"] = (id);                        \
    item["res"] = (res);                              \
    (doc)[key].append(item);                          \
  } while (false)
#else
#define SC_BENCH_NATIVE_SET_INT(doc, node, v) ((node).SetInt(v))
#define SC_BENCH_NATIVE_SET_DOUBLE(doc, node, v) ((node).SetDouble(v))
#define SC_BENCH_NATIVE_SET_BOOL(doc, node, v) ((node).SetBool(v))
#define SC_BENCH_NATIVE_SET_STRING(doc, node, v) \
  ((node).SetString((v), SC_BENCH_NATIVE_ALLOC(doc)))
#define SC_BENCH_NATIVE_ADD_INT(doc, key, v)             \
  do {                                                   \
    if ((doc).HasMember(key)) {                          \
      (doc)[key].SetInt(v);                              \
    } else {                                             \
      (doc).AddMember((key), (v), SC_BENCH_NATIVE_ALLOC(doc)); \
    }                                                    \
  } while (false)
#define SC_BENCH_NATIVE_ADD_STRING(doc, key, v)            \
  do {                                                     \
    if ((doc).HasMember(key)) {                            \
      (doc)[key].SetString((v), SC_BENCH_NATIVE_ALLOC(doc)); \
    } else {                                               \
      (doc).AddMember((key), rapidjson::StringRef(v),      \
                      SC_BENCH_NATIVE_ALLOC(doc));          \
    }                                                      \
  } while (false)
#define SC_BENCH_NATIVE_ADD_NESTED_INT(doc, parent, key, v) \
  do {                                                      \
    if (!(doc).HasMember(parent)) {                         \
      (doc).AddMember((parent),                             \
                      rapidjson::Value(rapidjson::kObjectType), \
                      SC_BENCH_NATIVE_ALLOC(doc));          \
    }                                                       \
    if ((doc)[parent].HasMember(key)) {                     \
      (doc)[parent][key].SetInt(v);                         \
    } else {                                                \
      (doc)[parent].AddMember((key), (v),                   \
                              SC_BENCH_NATIVE_ALLOC(doc));  \
    }                                                       \
  } while (false)
#define SC_BENCH_ARRAY_RESET(doc, key) ((doc)[key].SetArray())
#define SC_BENCH_ARRAY_APPEND_ITEM(doc, key, id, res)              \
  do {                                                             \
    SC_BENCH_TYPE item(rapidjson::kObjectType);                    \
    item.AddMember("op_cond_id", (id), SC_BENCH_NATIVE_ALLOC(doc)); \
    item.AddMember("res", (res), SC_BENCH_NATIVE_ALLOC(doc));       \
    (doc)[key].PushBack(item, SC_BENCH_NATIVE_ALLOC(doc));          \
  } while (false)
#endif

// ---------------- 标量 ----------------

static void SC_BENCH_NAME(WriteScalarOurs)(benchmark::State& state) {
  JsonOwner<SC_BENCH_TYPE> owner(SC_BENCH_JSON_TEXT());
  JsonWriter<SC_BENCH_TYPE> writer(owner);
  for (auto _ : state) {
    writer["i"_p] = 42;
    writer["d"_p] = 3.5;
    writer["flag"_p] = true;
    writer["s"_p] = std::string("hello");
    benchmark::DoNotOptimize(owner.json());
  }
}

static void SC_BENCH_NAME(WriteScalarNative)(benchmark::State& state) {
  SC_BENCH_TYPE json = SC_BENCH_MAKE_JSON();
  for (auto _ : state) {
    SC_BENCH_NATIVE_SET_INT(json, json["i"], 42);
    SC_BENCH_NATIVE_SET_DOUBLE(json, json["d"], 3.5);
    SC_BENCH_NATIVE_SET_BOOL(json, json["flag"], true);
    SC_BENCH_NATIVE_SET_STRING(json, json["s"], "hello");
    benchmark::DoNotOptimize(json);
  }
}

SC_BENCH_REGISTER(SC_BENCH_NAME(WriteScalarOurs));
SC_BENCH_REGISTER(SC_BENCH_NAME(WriteScalarNative));

// ---------------- 新建子节点 ----------------

static void SC_BENCH_NAME(WriteChildOurs)(benchmark::State& state) {
  JsonOwner<SC_BENCH_TYPE> owner(SC_BENCH_JSON_TEXT());
  for (auto _ : state) {
    auto* i = JsonTraits<SC_BENCH_TYPE>::AddInt(owner, owner.json(), "p", 42);
    auto* s =
        JsonTraits<SC_BENCH_TYPE>::AddString(owner, owner.json(), "q", "ti");
    benchmark::DoNotOptimize(i);
    benchmark::DoNotOptimize(s);
  }
}

static void SC_BENCH_NAME(WriteChildNative)(benchmark::State& state) {
  SC_BENCH_TYPE json = SC_BENCH_MAKE_JSON();
  for (auto _ : state) {
    SC_BENCH_NATIVE_ADD_INT(json, "p", 42);
    SC_BENCH_NATIVE_ADD_STRING(json, "q", "ti");
    benchmark::DoNotOptimize(json);
  }
}

SC_BENCH_REGISTER(SC_BENCH_NAME(WriteChildOurs));
SC_BENCH_REGISTER(SC_BENCH_NAME(WriteChildNative));

// ---------------- 多段路径 ----------------

static void SC_BENCH_NAME(WriteNestedOurs)(benchmark::State& state) {
  JsonOwner<SC_BENCH_TYPE> owner(SC_BENCH_JSON_TEXT());
  JsonWriter<SC_BENCH_TYPE> writer(owner);
  for (auto _ : state) {
    writer["a.b"_p] = 1;
    writer.Set<Required>("new.deep"_p, 2);
    benchmark::DoNotOptimize(owner.json());
  }
}

static void SC_BENCH_NAME(WriteNestedNative)(benchmark::State& state) {
  SC_BENCH_TYPE json = SC_BENCH_MAKE_JSON();
  for (auto _ : state) {
    SC_BENCH_NATIVE_SET_INT(json, json["a"]["b"], 1);
    SC_BENCH_NATIVE_ADD_NESTED_INT(json, "new", "deep", 2);
    benchmark::DoNotOptimize(json);
  }
}

SC_BENCH_REGISTER(SC_BENCH_NAME(WriteNestedOurs));
SC_BENCH_REGISTER(SC_BENCH_NAME(WriteNestedNative));

// ---------------- 数组写入器 ----------------

static void SC_BENCH_NAME(WriteArrayOurs)(benchmark::State& state) {
  JsonOwner<SC_BENCH_TYPE> owner(std::string_view("{}"));
  JsonWriter<SC_BENCH_TYPE> writer(owner);
  const std::vector<std::pair<int, double>> results = {
      {1, 1.5}, {2, 2.5}, {3, 3.5}, {4, 4.5},
      {5, 5.5}, {6, 6.5}, {7, 7.5}, {8, 8.5}};
  for (auto _ : state) {
    auto arr_writer = writer.ArrayWriter("results"_p);
    for (const auto& [op_cond_id, res] : results) {
      auto w = arr_writer++;
      w["op_cond_id"_p] = op_cond_id;
      w["res"_p] = res;
    }
    benchmark::DoNotOptimize(owner.json());
  }
}

static void SC_BENCH_NAME(WriteArrayNative)(benchmark::State& state) {
  SC_BENCH_TYPE json = SC_BENCH_MAKE_JSON();
  const std::vector<std::pair<int, double>> results = {
      {1, 1.5}, {2, 2.5}, {3, 3.5}, {4, 4.5},
      {5, 5.5}, {6, 6.5}, {7, 7.5}, {8, 8.5}};
  for (auto _ : state) {
    SC_BENCH_ARRAY_RESET(json, "results");
    for (const auto& [op_cond_id, res] : results) {
      SC_BENCH_ARRAY_APPEND_ITEM(json, "results", op_cond_id, res);
    }
    benchmark::DoNotOptimize(json);
  }
}

SC_BENCH_REGISTER(SC_BENCH_NAME(WriteArrayOurs));
SC_BENCH_REGISTER(SC_BENCH_NAME(WriteArrayNative));
