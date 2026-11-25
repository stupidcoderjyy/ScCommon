//
// Created by jiangyuyun3 on 2026/11/17.
//

#pragma once
#include <limits>
#include <string_view>
#include <type_traits>

#include "enum_access_detail.h"

namespace sc::reflect {

template <typename E>
consteval auto GetEnumInfos() {
  return detail::kEnumInfos<E>;
}

template <typename E>
  requires std::is_enum_v<E>
constexpr bool EnumIndexToValue(size_t idx, E& val) {
  auto& entries = detail::kEnumInfos<E>.entries;
  if (idx > entries.size()) [[unlikely]]
    return false;
  val = entries[idx].value;
  return true;
}

template <typename E>
  requires std::is_enum_v<E>
constexpr bool EnumIndexToName(size_t idx, std::string_view& name) {
  auto& entries = detail::kEnumInfos<E>.entries;
  if (idx > entries.size()) [[unlikely]]
    return false;
  name = entries[idx].name;
  return true;
}

template <typename E>
  requires std::is_enum_v<E>
constexpr bool EnumValueToName(E value, std::string_view& name) {
  for (const auto& [s, val, idx] : detail::kEnumInfos<E>.entries) {
    if (value == static_cast<E>(val)) {
      name = s;
      return true;
    }
  }
  return false;
}

template <typename E>
  requires std::is_enum_v<E>
constexpr bool EnumNameToValue(std::string_view s, E& val) {
  for (const auto& [name, v, idx] : detail::kEnumInfos<E>.entries) {
    if (s == name) {
      val = v;
      return true;
    }
  }
  return false;
}

template <typename E>
  requires std::is_enum_v<E>
constexpr bool EnumValueToIndex(E value, size_t& i) {
  for (const auto& [name, val, idx] : detail::kEnumInfos<E>.entries) {
    if (value == val) {
      i = idx;
      return true;
    }
  }
  return false;
}

template <typename E, typename Fn>
  requires std::is_enum_v<E>
constexpr auto ForEachEnum(Fn&& fn) {
  constexpr auto kSize = detail::kEnumInfos<E>.count;
  IndexList<kSize>::ForEach([&]<size_t I> {
    constexpr std::string_view kName = EnumIndexToName<E, I>();
    constexpr int kVal = EnumIndexToValue<E, I>();
    constexpr bool kHasIndex =
        requires { std::forward<Fn>(fn).template operator()<I>(kName, kVal); };
    if constexpr (kHasIndex) {
      return std::forward<Fn>(fn).template operator()<I>(kName, kVal);
    } else {
      return std::forward<Fn>(fn)(kName, kVal);
    }
  });
}

}  // namespace sc::reflect