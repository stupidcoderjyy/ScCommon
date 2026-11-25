//
// Created by PC on 2026/11/14.
//

#pragma once

#include "../common/type_map.h"

namespace sc::json {

struct Object {};
struct Array {};
struct Int {};
struct Uint {};
struct Int64 {};
struct Uint64 {};
struct Double {};
struct String {};
struct Bool {};
struct Null {};

using JsonTypes = TypeList<Object, Array, Int, Uint, Int64, Uint64, Double,
                           String, Bool, Null>;
template <typename T>
concept JsonType = JsonTypes::Contains<T>();

using NumericMap =
    TypeMap<Entry<Int, int32_t>, Entry<Uint, uint32_t>, Entry<Int64, int64_t>,
            Entry<Uint64, uint64_t>, Entry<Double, double>>;

template <JsonType T>
using NumericType = NumericMap::GetV<T>;

using JsonAccessTypeMap =
    TypeMap<Entry<Int, int>, Entry<Uint, uint32_t>, Entry<Int64, int64_t>,
            Entry<Uint64, uint64_t>, Entry<Double, double>, Entry<Bool, bool>,
            Entry<String, std::string_view>>;

}  // namespace sc::json
