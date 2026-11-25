//
// Created by jiangyuyun3 on 2026/11/17.
//

#pragma once

#include <format>
#include <ranges>
#include <string_view>
#include <type_traits>

#include "../common/index_list.h"
#include "../common/type_traits.h"
#include "../reflect/enum_access.h"
#include "../reflect/field_access.h"
#include "define.h"
#include "detail.h"

namespace sc::stringify {

// 字符列表
template <typename T, Sink S>
  requires common::is_char_sequence_v<T>
void StringifyCharSeq(const T& obj, S& sink) {
  using U = std::remove_cvref_t<T>;
  const auto* data = std::ranges::data(obj);
  auto size = static_cast<std::size_t>(std::ranges::size(obj));
  if constexpr (std::is_array_v<U>) {
    if (size > 0 && data[size - 1] == '\0') --size;
  }
  sink << '"' << std::string_view{data, size} << '"';
}

// C字符串
template <typename T, Sink S>
  requires common::is_c_string_v<T>
void StringifyCString(const T& obj, S& sink) {
  if (obj) {
    sink << '"' << std::string_view{obj} << '"';
  } else {
    sink << "null";
  }
}

// 列表
template <typename T, Sink S>
  requires(common::is_seq_v<T> && !common::is_char_sequence_v<T>)
void StringifySequence(const T& obj, S& sink) {
  detail::StringifySeqTo(obj, sink, '[', ']');
}

// 集合
template <typename T, Sink S>
  requires(common::is_set_v<T>)
void StringifySet(const T& obj, S& sink) {
  detail::StringifySeqTo(obj, sink, '{', '}');
}

// 键值对，用于map
template <typename T, Sink S>
  requires(common::is_map_entry_v<T>)
void StringifyMapEntry(const T& obj, S& sink) {
  using K = T::first_type;
  using V = T::second_type;
  StringifyTo<K, S>(obj.first, sink);
  sink << ':';
  StringifyTo<V, S>(obj.second, sink);
}

// 映射
template <typename T, Sink S>
  requires(common::is_map_v<T>)
void StringifyMap(const T& obj, S& sink) {
  detail::StringifySeqTo(obj, sink, '{', '}');
}

// 元组
template <typename T, Sink S>
  requires(common::is_tuple_like_v<T>)
void StringifyTuple(const T& obj, S& sink) {
  constexpr auto kSize = std::tuple_size_v<std::remove_reference_t<T>>;
  sink << "tuple(";
  IndexList<kSize>::ForEach([&]<size_t I> {
    if constexpr (I != 0) sink << ", ";
    StringifyTo(std::get<I>(obj), sink);
  });
  sink << ')';
}

// 可打印元素
template <typename T, Sink S>
  requires std::semiregular<std::formatter<std::remove_cvref_t<T>>>
void StringifyFormattable(const T& obj, S& sink) {
  sink << std::format("{}", obj);
}

// 聚合体
template <typename T, Sink S>
  requires sc::reflect::is_reflectable_v<T>
void StringifyAggregate(const T& obj, S& sink) {
  sink << '{';
  reflect::ForEachField(obj, [&]<size_t I, typename E>(auto name, E& ref) {
    if constexpr (I != 0) sink << ", ";
    sink << name << "=";
    StringifyTo<E, S>(ref, sink);
  });
  sink << '}';
}

// optional
template <typename T, Sink S>
  requires common::is_optional_v<T>
void StringifyOptional(const T& obj, S& sink) {
  sink << "optional(";
  if (obj) {
    StringifyTo<typename T::value_type, S>(*obj, sink);
  }
  sink << ')';
}

// variant
template <typename T, Sink S>
  requires common::is_variant_v<T>
void StringifyVariant(const T& obj, S& sink) {
  sink << "variant(";
  if (!obj.valueless_by_exception()) {
    std::visit([&](const auto& v) { StringifyTo(v, sink); }, obj);
  }
  sink << ')';
}

template <typename T, Sink S>
  requires std::is_enum_v<T>
void StringifyEnum(const T& obj, S& sink) {
  std::string_view name;
  if (reflect::EnumValueToName<T>(obj, name)) {
    sink << name;
  }
}

template <typename T, Sink S>
  requires std::is_pointer_v<T>
void StringifyPointer(const T& obj, S& sink) {
  if (obj) {
    sink << "*(";
    StringifyTo<std::remove_pointer_t<T>>(*obj, sink);
    sink << ')';
  } else {
    sink << "nullptr";
  }
}

template <typename T, Sink S>
  requires std::is_null_pointer_v<T>
void StringifyNullPointer(const T& obj, S& sink) {
  sink << "nullptr";
}

}  // namespace sc::stringify
