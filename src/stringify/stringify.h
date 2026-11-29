//
// Created by jiangyuyun3 on 2026/11/17.
//

#pragma once

#include "sinks.h"
#include "stringifers.h"
#include "policy.h"

namespace sc::stringify {

template <StringifyPolicy ... P, typename T, Sink S>
void StringifyTo(const T& obj, S& sink) {
  using U = std::remove_cvref_t<T>;
  if constexpr (common::is_char_sequence_v<U>) {
    StringifyCharSeq<P...>(obj, sink);
  } else if constexpr (common::is_c_string_v<U>) {
    StringifyCString<P...>(obj, sink);
  } else if constexpr (common::is_seq_v<U> && !common::is_char_sequence_v<U>) {
    StringifySequence<P...>(obj, sink);
  } else if constexpr (common::is_set_v<U>) {
    StringifySet<P...>(obj, sink);
  } else if constexpr (common::is_map_entry_v<U>) {
    StringifyMapEntry<P...>(obj, sink);
  } else if constexpr (common::is_map_v<U>) {
    StringifyMap<P...>(obj, sink);
  } else if constexpr (common::is_tuple_like_v<U>) {
    StringifyTuple<P...>(obj, sink);
  } else if constexpr (sc::reflect::is_reflectable_v<U>) {
    StringifyAggregate<P...>(obj, sink);
  } else if constexpr (common::is_optional_v<U>) {
    StringifyOptional<P...>(obj, sink);
  } else if constexpr (common::is_variant_v<U>) {
    StringifyVariant<P...>(obj, sink);
  } else if constexpr (std::is_enum_v<U>) {
    StringifyEnum<P...>(obj, sink);
  } else if constexpr (std::is_pointer_v<U>) {
    StringifyPointer<P...>(obj, sink);
  } else if constexpr (std::is_null_pointer_v<U>) {
    StringifyNullPointer<P...>(obj, sink);
  } else if constexpr (std::semiregular<std::formatter<U>>) {
    StringifyFormattable<P...>(obj, sink);
  } else {
    static_assert(false, "sc::stringify: unimplemented type");
  }
}

template <StringifyPolicy ... P, typename T>
std::string ToString(const T& obj) {
  StringSink sink;
  StringifyTo<P...>(obj, sink);
  return sink.str();
}

template <StringifyPolicy ... P, typename T>
void ToStream(const T& obj, std::ostream& os) {
  StreamSink sink(os);
  StringifyTo<P...>(obj, sink);
}

}  // namespace sc::stringify
