//
// Created by PC on 2026/10/31.
//

#pragma once

#include "type_list.h"

namespace sc {

template <typename K, typename V>
struct Entry {
  using KType = K;
  using VType = V;
};

template <typename T>
inline constexpr bool is_entry_v = false;

template <typename K, typename V>
inline constexpr bool is_entry_v<Entry<K, V>> = true;

template <typename... E>
  requires(is_entry_v<E> && ...)
struct TypeMap {
  using KTypes = TypeList<typename E::KType...>;
  using VTypes = TypeList<typename E::VType...>;

  template <typename K>
  static consteval bool Contains() {
    return (std::is_same_v<K, typename E::KType> || ...);
  }

  template <typename K>
  using GetV = VTypes::template Get<KTypes::template IndexOf<K>()>;

  template <typename V>
  using GetK = KTypes::template Get<VTypes::template IndexOf<V>()>;
};
}  // namespace sc
