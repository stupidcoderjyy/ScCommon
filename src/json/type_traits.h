//
// Created by jiangyuyun3 on 2026/11/18.
//

#pragma once
#include <cstddef>
#include <ranges>
#include <string_view>
#include <type_traits>

#include "../common/type_traits.h"

namespace sc::json {

// 可调整长度的序列。
template <typename T>
inline constexpr bool is_resizable_seq_v =
    common::is_seq_v<T> &&
    std::ranges::output_range<T, std::ranges::range_value_t<T>> &&
    requires(T& t, std::size_t n) { t.resize(n); };

template <typename T>
inline constexpr bool is_json_type_v =
    JsonAccessTypeMap::VTypes::Contains<std::remove_cvref_t<T>>();

template <typename T>
inline constexpr bool is_string_view_convertible_v =
    std::is_convertible_v<std::remove_cvref_t<T>, std::string_view>;

template <typename T>
inline constexpr bool is_json_owner_v = false;

template <typename J, JsonPolicy... P>
inline constexpr bool is_json_owner_v<JsonOwner<J, P...>> = true;

template <typename T>
inline constexpr bool is_self_writable_v =
    is_json_owner_v<T> || common::is_map_v<T> || reflect::is_reflectable_v<T>;

}  // namespace sc::json
