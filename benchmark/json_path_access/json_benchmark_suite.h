//
// Created by PC on 2026/10/30.
//

#pragma once

#include <benchmark/benchmark.h>

#include "json.hpp"

#ifndef JSON_TYPE
#error "missing JSON_TYPE"
#endif
#ifndef JSON_TEST_NAME
#error "missing JSON_TEST_NAME"
#endif

using J = JSON_TYPE;

namespace sc::json {

static constexpr std::string_view kJsonChild{R"(
  {"a":{"b":{"c":{"d":{"e":1}}}}}
)"};

static void AccessLongChild(benchmark::State& state) {
  using Owner = JsonOwner<J>;
  using View = JsonView<J>;

  Owner owner{kJsonChild};
  View view{owner};
  auto* j = view.node();
  for (auto _ : state) {
    benchmark::DoNotOptimize(detail::Resolve(j, "a.b.c.d.e"_p));
  }
}

static void AccessLongChildNative(benchmark::State& state) {
  using Owner = JsonOwner<J>;
  using View = JsonView<J>;
  using AccessTraits = JsonAccessTraits<J>;
  using TypeTraits = JsonTypeTraits<J>;

  Owner owner{kJsonChild};
  View view{owner};
  auto* j = view.node();
  for (auto _ : state) {
    if (TypeTraits::Is<Object>(*j)) {
      if (auto* j1 = AccessTraits::GetChild(j, "a"); j1 && TypeTraits::Is<Object>(*j1)) {
        if (auto* j2 = AccessTraits::GetChild(j1, "b"); j2 && TypeTraits::Is<Object>(*j2)) {
          if (auto* j3 = AccessTraits::GetChild(j2, "c"); j3 && TypeTraits::Is<Object>(*j3)) {
            if (auto* j4 = AccessTraits::GetChild(j3, "d"); j4 && TypeTraits::Is<Object>(*j4)) {
              if (auto* j5 = AccessTraits::GetChild(j4, "e"); j5) {
                benchmark::DoNotOptimize(j);
                benchmark::DoNotOptimize(j1);
                benchmark::DoNotOptimize(j2);
                benchmark::DoNotOptimize(j3);
                benchmark::DoNotOptimize(j4);
                benchmark::DoNotOptimize(j5);
              }
            }
          }
        }
      }
    }
  }
}

static void AccessShortChild(benchmark::State& state) {
  using Owner = JsonOwner<J>;
  using View = JsonView<J>;

  Owner owner{kJsonChild};
  View view{owner};
  auto* j = view.node();
  for (auto _ : state) {
    benchmark::DoNotOptimize(detail::Resolve(j, "a"_p));
  }
}

static void AccessShortChildNative(benchmark::State& state) {
  using Owner = JsonOwner<J>;
  using View = JsonView<J>;
  using AccessTraits = JsonAccessTraits<J>;
  using TypeTraits = JsonTypeTraits<J>;

  Owner owner{kJsonChild};
  View view{owner};
  auto* j = view.node();
  for (auto _ : state) {
    if (TypeTraits::Is<Object>(*j)) {
      if (auto* j1 = AccessTraits::GetChild(j, "a"); j1) {
        benchmark::DoNotOptimize(j);
        benchmark::DoNotOptimize(j1);
      }
    }
  }
}

BENCHMARK(AccessLongChild);
BENCHMARK(AccessLongChildNative);
BENCHMARK(AccessShortChild);
BENCHMARK(AccessShortChildNative);

}  // namespace sc::json
