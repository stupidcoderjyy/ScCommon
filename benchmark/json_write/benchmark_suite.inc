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

#include "json.hpp"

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
#define SC_BENCH_NATIVE_ADD_STRING(doc, key, v) ((doc)[key] = std::string(v))
#define SC_BENCH_NATIVE_ADD_NESTED_INT(doc, parent, key, v) \
  ((doc)[parent][key] = (v))
#define SC_BENCH_NATIVE_ALLOC(doc)
#elif defined(SC_BENCH_FLAVOR_JSONCPP)
#define SC_BENCH_NATIVE_SET_INT(doc, node, v) ((node) = (v))
#define SC_BENCH_NATIVE_SET_DOUBLE(doc, node, v) ((node) = (v))
#define SC_BENCH_NATIVE_SET_BOOL(doc, node, v) ((node) = (v))
#define SC_BENCH_NATIVE_SET_STRING(doc, node, v) ((node) = std::string(v))
#define SC_BENCH_NATIVE_ADD_INT(doc, key, v) ((doc)[key] = (v))
#define SC_BENCH_NATIVE_ADD_STRING(doc, key, v) ((doc)[key] = std::string(v))
#define SC_BENCH_NATIVE_ADD_NESTED_INT(doc, parent, key, v) \
  ((doc)[parent][key] = (v))
#define SC_BENCH_NATIVE_ALLOC(doc)
#else
#define SC_BENCH_NATIVE_SET_INT(doc, node, v) ((node).SetInt(v))
#define SC_BENCH_NATIVE_SET_DOUBLE(doc, node, v) ((node).SetDouble(v))
#define SC_BENCH_NATIVE_SET_BOOL(doc, node, v) ((node).SetBool(v))
#define SC_BENCH_NATIVE_SET_STRING(doc, node, v) \
  ((node).SetString((v), SC_BENCH_NATIVE_ALLOC(doc)))
#define SC_BENCH_NATIVE_ADD_INT(doc, key, v)                   \
  do {                                                         \
    if ((doc).HasMember(key)) {                                \
      (doc)[key].SetInt(v);                                    \
    } else {                                                   \
      (doc).AddMember((key), (v), SC_BENCH_NATIVE_ALLOC(doc)); \
    }                                                          \
  } while (false)
#define SC_BENCH_NATIVE_ADD_STRING(doc, key, v)              \
  do {                                                       \
    if ((doc).HasMember(key)) {                              \
      (doc)[key].SetString((v), SC_BENCH_NATIVE_ALLOC(doc)); \
    } else {                                                 \
      (doc).AddMember((key), rapidjson::StringRef(v),        \
                      SC_BENCH_NATIVE_ALLOC(doc));           \
    }                                                        \
  } while (false)
#define SC_BENCH_NATIVE_ADD_NESTED_INT(doc, parent, key, v)               \
  do {                                                                    \
    if (!(doc).HasMember(parent)) {                                       \
      (doc).AddMember((parent), rapidjson::Value(rapidjson::kObjectType), \
                      SC_BENCH_NATIVE_ALLOC(doc));                        \
    }                                                                     \
    if ((doc)[parent].HasMember(key)) {                                   \
      (doc)[parent][key].SetInt(v);                                       \
    } else {                                                              \
      (doc)[parent].AddMember((key), (v), SC_BENCH_NATIVE_ALLOC(doc));    \
    }                                                                     \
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
    JsonTraits<SC_BENCH_TYPE>::template Add<Int>(owner.json(), owner.json(),
                                                 "p", 42);
    JsonTraits<SC_BENCH_TYPE>::template Add<String>(
        owner.json(), owner.json(), "q", std::string_view{"ti"});
    benchmark::DoNotOptimize(owner.json());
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
    writer["new.deep"_p] = 2;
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
