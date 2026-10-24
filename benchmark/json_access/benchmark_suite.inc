// 每个 JSON 库的 Access 基准文件先定义以下宏，再包含本文件：
//   SC_BENCH_PREFIX      用例名前缀
//   SC_BENCH_TYPE        JSON 库类型
//   SC_BENCH_JSON_TEXT() 基准数据
//   SC_BENCH_MAKE_JSON() 解析后的 JSON
//   SC_BENCH_FLAVOR_*    选择原生访问写法
#pragma once

#include <benchmark/benchmark.h>

#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "json/json_view.h"
#include "json/view/json_array_view.h"
#include "json/view/json_object_view.h"

using namespace sc::json;

#define SC_BENCH_CONCAT_IMPL(a, b) a##b
#define SC_BENCH_CONCAT(a, b) SC_BENCH_CONCAT_IMPL(a, b)
#define SC_BENCH_NAME(x) SC_BENCH_CONCAT(SC_BENCH_PREFIX, x)
#define SC_BENCH_STR_IMPL(x) #x
#define SC_BENCH_STR(x) SC_BENCH_STR_IMPL(x)
#define SC_BENCH_REGISTER(fn) BENCHMARK(fn)->Name(SC_BENCH_STR(fn))

#if defined(SC_BENCH_FLAVOR_NLOHMANN)
#define SC_BENCH_NATIVE_GET_INT(node) ((node).template get<int>())
#define SC_BENCH_NATIVE_GET_UINT(node) ((node).template get<unsigned int>())
#define SC_BENCH_NATIVE_GET_INT64(node) ((node).template get<std::int64_t>())
#define SC_BENCH_NATIVE_GET_UINT64(node) ((node).template get<std::uint64_t>())
#define SC_BENCH_NATIVE_GET_DOUBLE(node) ((node).template get<double>())
#define SC_BENCH_NATIVE_GET_BOOL(node) ((node).template get<bool>())
#define SC_BENCH_NATIVE_GET_STRING(node) ((node).template get<std::string>())
#elif defined(SC_BENCH_FLAVOR_JSONCPP)
#define SC_BENCH_NATIVE_GET_INT(node) ((node).asInt())
#define SC_BENCH_NATIVE_GET_UINT(node) ((node).asUInt())
#define SC_BENCH_NATIVE_GET_INT64(node) ((node).asInt64())
#define SC_BENCH_NATIVE_GET_UINT64(node) ((node).asUInt64())
#define SC_BENCH_NATIVE_GET_DOUBLE(node) ((node).asDouble())
#define SC_BENCH_NATIVE_GET_BOOL(node) ((node).asBool())
#define SC_BENCH_NATIVE_GET_STRING(node) ((node).asString())
#else
#define SC_BENCH_NATIVE_GET_INT(node) ((node).GetInt())
#define SC_BENCH_NATIVE_GET_UINT(node) ((node).GetUint())
#define SC_BENCH_NATIVE_GET_INT64(node) ((node).GetInt64())
#define SC_BENCH_NATIVE_GET_UINT64(node) ((node).GetUint64())
#define SC_BENCH_NATIVE_GET_DOUBLE(node) ((node).GetDouble())
#define SC_BENCH_NATIVE_GET_BOOL(node) ((node).GetBool())
#define SC_BENCH_NATIVE_GET_STRING(node) ((node).GetString())
#endif

std::map<std::string, std::int64_t> SC_BENCH_NATIVE_OBJECT_MAP(
    const SC_BENCH_TYPE& json);
std::int64_t SC_BENCH_NATIVE_OBJECT_SUM(const SC_BENCH_TYPE& json);
std::pair<std::vector<std::int64_t>, std::int64_t> SC_BENCH_NATIVE_ARRAY_SCAN(
    const SC_BENCH_TYPE& json, const char* key);

// ---------------- 标量 ----------------

static void SC_BENCH_NAME(AccessScalarOurs)(benchmark::State& state) {
  const auto json = SC_BENCH_MAKE_JSON();
  JsonView<SC_BENCH_TYPE> view(json);
  for (auto _ : state) {
    auto i = view.GetF<int>("a.b"_p);
    auto u = view.GetF<unsigned int>("u"_p);
    auto i64 = view.GetF<std::int64_t>("i64"_p);
    auto u64 = view.GetF<std::uint64_t>("u64"_p);
    auto d = view.GetF<double>("d"_p);
    auto flag = view.GetF<bool>("flag"_p);
    auto s = view.GetF<std::string_view>("s"_p);
    benchmark::DoNotOptimize(i);
    benchmark::DoNotOptimize(u);
    benchmark::DoNotOptimize(i64);
    benchmark::DoNotOptimize(u64);
    benchmark::DoNotOptimize(d);
    benchmark::DoNotOptimize(flag);
    benchmark::DoNotOptimize(s);
  }
}

static void SC_BENCH_NAME(AccessScalarNative)(benchmark::State& state) {
  const auto json = SC_BENCH_MAKE_JSON();
  for (auto _ : state) {
    int i = SC_BENCH_NATIVE_GET_INT(json["a"]["b"]);
    unsigned int u = SC_BENCH_NATIVE_GET_UINT(json["u"]);
    std::int64_t i64 = SC_BENCH_NATIVE_GET_INT64(json["i64"]);
    std::uint64_t u64 = SC_BENCH_NATIVE_GET_UINT64(json["u64"]);
    double d = SC_BENCH_NATIVE_GET_DOUBLE(json["d"]);
    bool flag = SC_BENCH_NATIVE_GET_BOOL(json["flag"]);
    std::string s = SC_BENCH_NATIVE_GET_STRING(json["s"]);
    benchmark::DoNotOptimize(i);
    benchmark::DoNotOptimize(u);
    benchmark::DoNotOptimize(i64);
    benchmark::DoNotOptimize(u64);
    benchmark::DoNotOptimize(d);
    benchmark::DoNotOptimize(flag);
    benchmark::DoNotOptimize(s);
  }
}

// ---------------- 标量：长键名 ----------------

static void SC_BENCH_NAME(AccessScalarLongKeyOurs)(benchmark::State& state) {
  const auto json = SC_BENCH_MAKE_JSON();
  JsonView<SC_BENCH_TYPE> view(json);
  for (auto _ : state) {
    auto i = view.GetF<int>("long_nested_key.long_nested_value"_p);
    auto u = view.GetF<unsigned int>("unsigned_value"_p);
    auto i64 = view.GetF<std::int64_t>("signed_64_value"_p);
    auto u64 = view.GetF<std::uint64_t>("unsigned_64_value"_p);
    auto d = view.GetF<double>("double_value"_p);
    auto flag = view.GetF<bool>("boolean_value"_p);
    auto s = view.GetF<std::string_view>("string_value"_p);
    benchmark::DoNotOptimize(i);
    benchmark::DoNotOptimize(u);
    benchmark::DoNotOptimize(i64);
    benchmark::DoNotOptimize(u64);
    benchmark::DoNotOptimize(d);
    benchmark::DoNotOptimize(flag);
    benchmark::DoNotOptimize(s);
  }
}

static void SC_BENCH_NAME(AccessScalarLongKeyNative)(benchmark::State& state) {
  const auto json = SC_BENCH_MAKE_JSON();
  for (auto _ : state) {
    int i = SC_BENCH_NATIVE_GET_INT(
        json["long_nested_key"]["long_nested_value"]);
    unsigned int u = SC_BENCH_NATIVE_GET_UINT(json["unsigned_value"]);
    std::int64_t i64 = SC_BENCH_NATIVE_GET_INT64(json["signed_64_value"]);
    std::uint64_t u64 =
        SC_BENCH_NATIVE_GET_UINT64(json["unsigned_64_value"]);
    double d = SC_BENCH_NATIVE_GET_DOUBLE(json["double_value"]);
    bool flag = SC_BENCH_NATIVE_GET_BOOL(json["boolean_value"]);
    std::string s = SC_BENCH_NATIVE_GET_STRING(json["string_value"]);
    benchmark::DoNotOptimize(i);
    benchmark::DoNotOptimize(u);
    benchmark::DoNotOptimize(i64);
    benchmark::DoNotOptimize(u64);
    benchmark::DoNotOptimize(d);
    benchmark::DoNotOptimize(flag);
    benchmark::DoNotOptimize(s);
  }
}

SC_BENCH_REGISTER(SC_BENCH_NAME(AccessScalarOurs));
SC_BENCH_REGISTER(SC_BENCH_NAME(AccessScalarNative));
SC_BENCH_REGISTER(SC_BENCH_NAME(AccessScalarLongKeyOurs));
SC_BENCH_REGISTER(SC_BENCH_NAME(AccessScalarLongKeyNative));

// ---------------- 数组 ----------------

static void SC_BENCH_NAME(AccessArrayOurs)(benchmark::State& state) {
  const auto json = SC_BENCH_MAKE_JSON();
  JsonView<SC_BENCH_TYPE> view(json);
  for (auto _ : state) {
    auto copied =
        view.Get<std::vector<std::int64_t>, Required>("list"_p);
    std::int64_t sum = 0;
    for (const auto value : copied) {
      sum += value;
    }
    benchmark::DoNotOptimize(copied);
    benchmark::DoNotOptimize(sum);
  }
}

static void SC_BENCH_NAME(AccessArrayNative)(benchmark::State& state) {
  const auto json = SC_BENCH_MAKE_JSON();
  for (auto _ : state) {
    auto [copied, sum] = SC_BENCH_NATIVE_ARRAY_SCAN(json, "list");
    benchmark::DoNotOptimize(copied);
    benchmark::DoNotOptimize(sum);
  }
}

SC_BENCH_REGISTER(SC_BENCH_NAME(AccessArrayOurs));
SC_BENCH_REGISTER(SC_BENCH_NAME(AccessArrayNative));

// ---------------- 长数组（100 个元素） ----------------

static void SC_BENCH_NAME(AccessArrayLongOurs)(benchmark::State& state) {
  const auto json = SC_BENCH_MAKE_JSON();
  JsonView<SC_BENCH_TYPE> view(json);
  for (auto _ : state) {
    auto copied =
        view.Get<std::vector<std::int64_t>, Required>("long_list"_p);
    std::int64_t sum = 0;
    for (const auto value : copied) {
      sum += value;
    }
    benchmark::DoNotOptimize(copied);
    benchmark::DoNotOptimize(sum);
  }
}

static void SC_BENCH_NAME(AccessArrayLongNative)(benchmark::State& state) {
  const auto json = SC_BENCH_MAKE_JSON();
  for (auto _ : state) {
    auto [copied, sum] = SC_BENCH_NATIVE_ARRAY_SCAN(json, "long_list");
    benchmark::DoNotOptimize(copied);
    benchmark::DoNotOptimize(sum);
  }
}

SC_BENCH_REGISTER(SC_BENCH_NAME(AccessArrayLongOurs));
SC_BENCH_REGISTER(SC_BENCH_NAME(AccessArrayLongNative));

// ---------------- 对象 ----------------

static void SC_BENCH_NAME(AccessObjectOurs)(benchmark::State& state) {
  const auto json = SC_BENCH_MAKE_JSON();
  JsonView<SC_BENCH_TYPE> view(json);
  for (auto _ : state) {
    auto copied = view.Get<std::map<std::string, std::int64_t>, Required>(
        "obj"_p);
    std::int64_t sum = 0;
    for (auto&& [key, value] : view.ViewObject<Required>("obj"_p)) {
      sum += value.GetInt64();
      sum += static_cast<std::int64_t>(key.size());
    }
    benchmark::DoNotOptimize(copied);
    benchmark::DoNotOptimize(sum);
  }
}

static void SC_BENCH_NAME(AccessObjectNative)(benchmark::State& state) {
  const auto json = SC_BENCH_MAKE_JSON();
  for (auto _ : state) {
    auto copied = SC_BENCH_NATIVE_OBJECT_MAP(json);
    const std::int64_t sum = SC_BENCH_NATIVE_OBJECT_SUM(json);
    benchmark::DoNotOptimize(copied);
    benchmark::DoNotOptimize(sum);
  }
}

SC_BENCH_REGISTER(SC_BENCH_NAME(AccessObjectOurs));
SC_BENCH_REGISTER(SC_BENCH_NAME(AccessObjectNative));

// ---------------- 结构化解析 ----------------

struct SC_BENCH_NAME(BenchStruct) {
  unsigned int u = 0;
  double d = 0;
  bool flag = false;
  std::string_view s;
};

static void SC_BENCH_NAME(AccessStructOurs)(benchmark::State& state) {
  const auto json = SC_BENCH_MAKE_JSON();
  JsonView<SC_BENCH_TYPE> view(json);
  for (auto _ : state) {
    auto value = view.Get<SC_BENCH_NAME(BenchStruct)>(""_p);
    benchmark::DoNotOptimize(value);
  }
}

static void SC_BENCH_NAME(AccessStructNative)(benchmark::State& state) {
  const auto json = SC_BENCH_MAKE_JSON();
  for (auto _ : state) {
    SC_BENCH_NAME(BenchStruct) value;
    value.u = SC_BENCH_NATIVE_GET_UINT(json["u"]);
    value.d = SC_BENCH_NATIVE_GET_DOUBLE(json["d"]);
    value.flag = SC_BENCH_NATIVE_GET_BOOL(json["flag"]);
    value.s = SC_BENCH_NATIVE_GET_STRING(json["s"]);
    benchmark::DoNotOptimize(value);
  }
}

SC_BENCH_REGISTER(SC_BENCH_NAME(AccessStructOurs));
SC_BENCH_REGISTER(SC_BENCH_NAME(AccessStructNative));
