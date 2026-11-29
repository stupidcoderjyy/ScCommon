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
#include "detail.h"
#include "policy.h"

namespace sc::stringify {

// 字符列表
template <StringifyPolicy ..., typename T, Sink S>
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
template <StringifyPolicy ..., typename T, Sink S>
  requires common::is_c_string_v<T>
void StringifyCString(const T& obj, S& sink) {
  if (obj) {
    sink << '"' << std::string_view{obj} << '"';
  } else {
    sink << "null";
  }
}

// 列表
template <StringifyPolicy ... P, typename T, Sink S>
  requires(common::is_seq_v<T> && !common::is_char_sequence_v<T>)
void StringifySequence(const T& obj, S& sink) {
  detail::StringifySeqTo<P...>(obj, sink, '[', ']');
}

// 集合
template <StringifyPolicy ... P, typename T, Sink S>
  requires(common::is_set_v<T>)
void StringifySet(const T& obj, S& sink) {
  detail::StringifySeqTo<P...>(obj, sink, '{', '}');
}

// 键值对，用于map
template <StringifyPolicy ... P, typename T, Sink S>
  requires(common::is_map_entry_v<T>)
void StringifyMapEntry(const T& obj, S& sink) {
  StringifyTo<P...>(obj.first, sink);
  sink << ':';
  StringifyTo<P...>(obj.second, sink);
}

// 映射
template <StringifyPolicy ... P, typename T, Sink S>
  requires(common::is_map_v<T>)
void StringifyMap(const T& obj, S& sink) {
  detail::StringifySeqTo<P...>(obj, sink, '{', '}');
}

// 元组
template <StringifyPolicy ... P, typename T, Sink S>
  requires(common::is_tuple_like_v<T>)
void StringifyTuple(const T& obj, S& sink) {
  constexpr auto kSize = std::tuple_size_v<std::remove_reference_t<T>>;
  sink << '{';
  IndexList<kSize>::ForEach([&]<size_t I> {
    if constexpr (I != 0) sink << ", ";
    StringifyTo<P...>(std::get<I>(obj), sink);
  });
  sink << '}';
}

// 可打印元素
template <StringifyPolicy ..., typename T, Sink S>
  requires std::semiregular<std::formatter<std::remove_cvref_t<T>>>
void StringifyFormattable(const T& obj, S& sink) {
  sink << std::format("{}", obj);
}

// 聚合体
template <StringifyPolicy ... P, typename T, Sink S>
  requires sc::reflect::is_reflectable_v<T>
void StringifyAggregate(const T& obj, S& sink) {
  sink << '{';
  reflect::ForEachField(obj, [&]<size_t I, typename E>(auto name, E& ref) {
    if constexpr (I != 0) sink << ", ";
    if constexpr (!TypeList<P...>::template Contains<NoFieldName>()) {
      sink << name << ':';
    }
    StringifyTo<P...>(ref, sink);
  });
  sink << '}';
}

// optional
template <StringifyPolicy ... P, typename T, Sink S>
  requires common::is_optional_v<T>
void StringifyOptional(const T& obj, S& sink) {
  if (obj) {
    StringifyTo<P...>(*obj, sink);
  } else {
    sink << "nullopt";
  }
}

// variant
template <StringifyPolicy ... P, typename T, Sink S>
  requires common::is_variant_v<T>
void StringifyVariant(const T& obj, S& sink) {
  if (obj.valueless_by_exception()) {
    sink << "nullvar";
  } else {
    std::visit([&](const auto& v) { StringifyTo<P...>(v, sink); }, obj);
  }
}

template <StringifyPolicy ... P, typename T, Sink S>
  requires std::is_enum_v<T>
void StringifyEnum(const T& obj, S& sink) {
  if constexpr (!TypeList<P...>::template Contains<NoEnumName>()) {
    if (std::string_view name; reflect::EnumValueToName<T>(obj, name)) {
      sink << name;
      return;
    }
  }
  using U = std::underlying_type_t<T>;
  StringifyTo<P...>(static_cast<U>(obj), sink);
}

template <StringifyPolicy ... P, typename T, Sink S>
  requires std::is_pointer_v<T>
void StringifyPointer(const T& obj, S& sink) {
  if (obj) {
    StringifyTo<P...>(*obj, sink);
  } else {
    sink << "nullptr";
  }
}

template <StringifyPolicy ..., typename T, Sink S>
  requires std::is_null_pointer_v<T>
void StringifyNullPointer(const T&, S& sink) {
  sink << "nullptr";
}

}  // namespace sc::stringify
