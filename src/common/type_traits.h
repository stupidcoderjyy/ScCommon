//
// Created by jiangyuyun3 on 2026/11/18.
//

#pragma once
#include <optional>
#include <variant>

namespace sc::common {
//
// 容器
//
// 可以被for循环访问的类型
template <typename T>
inline constexpr bool is_range_v =
    std::ranges::range<T> && std::ranges::sized_range<T>;

// 元素类型
template <typename T>
using RangeElementType = std::ranges::range_value_t<T>;

template <typename T, typename = void>
inline constexpr bool has_key_v = false;

template <typename T>
inline constexpr bool has_key_v<T, std::void_t<typename T::key_type>> = true;

template <typename T, typename = void>
inline constexpr bool has_mapped_v = false;

template <typename T>
inline constexpr bool has_mapped_v<T, std::void_t<typename T::mapped_type>> =
    true;

// 列表类型
template <typename T>
inline constexpr bool is_seq_v = is_range_v<T> && !has_key_v<T>;

// 连续列表
template <typename T>
inline constexpr bool is_contiguous_seq_v =
    is_seq_v<T> && std::ranges::contiguous_range<T>;

// 集合类型
template <typename T>
inline constexpr bool is_set_v =
    is_range_v<T> && has_key_v<T> && !has_mapped_v<T>;

// 映射类型
template <typename T>
inline constexpr bool is_map_v =
    is_range_v<T> && has_key_v<T> && has_mapped_v<T>;

template <typename T, typename = void>
inline constexpr bool is_map_entry_v = false;

template <typename T>
inline constexpr bool is_map_entry_v<
    T, std::void_t<typename T::first_type, typename T::second_type>> =
    std::is_const_v<typename T::first_type>;

//
// 字符串
//
template <typename T>
inline constexpr bool is_char_v = std::is_same_v<std::remove_cv_t<T>, char>;

// 所有连续存储的字符列表
// 包括string,string_view,vector<char>,...
template <typename T, bool = is_contiguous_seq_v<T>>
inline constexpr bool is_char_sequence_v_impl = false;

template <typename T>
inline constexpr bool is_char_sequence_v_impl<T, true> =
    is_char_v<RangeElementType<T>>;

template <typename T>
inline constexpr bool is_char_sequence_v = is_char_sequence_v_impl<T>;

// C字符串
template <typename T>
inline constexpr bool is_c_string_v = std::is_pointer_v<std::remove_cv_t<T>> &&
                                      is_char_v<std::remove_pointer_t<T>>;

//
// 其他
//
template <typename T>
inline constexpr bool is_tuple_like_v = false;

// tuple
template <typename... Ts>
inline constexpr bool is_tuple_like_v<std::tuple<Ts...>> = true;

// pair
template <typename A, typename B>
inline constexpr bool is_tuple_like_v<std::pair<A, B>> = true;

template <typename T>
inline constexpr bool is_optional_v = false;

template <typename E>
inline constexpr bool is_optional_v<std::optional<E>> = true;

template <typename T>
inline constexpr bool is_variant_v = false;

template <typename... Ts>
inline constexpr bool is_variant_v<std::variant<Ts...>> = true;

}  // namespace sc::common