//
// Created by jiangyuyun3 on 2026/11/17.
//

#pragma once

#include "sinks.h"
#include "stringifers.h"

namespace sc::stringify {

template <typename T, Sink S>
void StringifyTo(const T& obj, S& sink) {
  if constexpr (common::is_char_sequence_v<T>) {
    StringifyCharSeq(obj, sink);
  } else if constexpr (common::is_c_string_v<T>) {
    StringifyCString(obj, sink);
  } else if constexpr (common::is_seq_v<T> && !common::is_char_sequence_v<T>) {
    StringifySequence(obj, sink);
  } else if constexpr (common::is_set_v<T>) {
    StringifySet(obj, sink);
  } else if constexpr (common::is_map_entry_v<T>) {
    StringifyMapEntry(obj, sink);
  } else if constexpr (common::is_map_v<T>) {
    StringifyMap(obj, sink);
  } else if constexpr (common::is_tuple_like_v<T>) {
    StringifyTuple(obj, sink);
  } else if constexpr (sc::reflect::is_reflectable_v<T>) {
    StringifyAggregate(obj, sink);
  } else if constexpr (common::is_optional_v<T>) {
    StringifyOptional(obj, sink);
  } else if constexpr (common::is_variant_v<T>) {
    StringifyVariant(obj, sink);
  } else if constexpr (std::is_enum_v<T>) {
    StringifyEnum(obj, sink);
  } else if constexpr (std::is_pointer_v<T>) {
    StringifyPointer(obj, sink);
  } else if constexpr (std::is_null_pointer_v<T>) {
    StringifyNullPointer(obj, sink);
  } else if constexpr (std::semiregular<
                           std::formatter<std::remove_cvref_t<T>>>) {
    StringifyFormattable(obj, sink);
  } else {
    static_assert(!std::is_same_v<T, T>, "sc::stringify: unimplemented type");
  }
}

template <typename T>
std::string ToString(const T& obj) {
  StringSink sink;
  StringifyTo(obj, sink);
  return sink.str();
}

template <typename T>
void ToStream(const T& obj, std::ostream& os) {
  StreamSink sink(os);
  StringifyTo(obj, sink);
}

}  // namespace sc::stringify
