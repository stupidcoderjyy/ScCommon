//
// Created by PC on 2026/11/1.
//

#pragma once
#include <tuple>
#include <utility>

namespace sc {

namespace detail_il {

template <typename Fn, std::size_t I>
constexpr auto InvokeOne(Fn&& fn) {
  return std::forward<Fn>(fn).template operator()<I>();
}

template <typename Fn, std::size_t... I>
constexpr auto InvokeHandle(Fn&& fn) {
  return std::forward<Fn>(fn).template operator()<I...>();
}

template <typename Fn, std::size_t... I>
inline constexpr bool has_return_v_foreach = requires(Fn&& fn) {
  requires(!std::is_void_v<decltype(InvokeOne<Fn, I>(fn))> && ...);
};

}  // namespace detail_il

template <std::size_t N>
struct IndexList {
  template <typename Fn>
  static constexpr auto ForEach(Fn&& fn) {
    return [&]<std::size_t... Is>(std::index_sequence<Is...>) {
      if constexpr (detail_il::has_return_v_foreach<Fn, Is...>) {
        return std::make_tuple(
            detail_il::InvokeOne<Fn, Is>(std::forward<Fn>(fn))...);
      } else {
        (detail_il::InvokeOne<Fn, Is>(std::forward<Fn>(fn)), ...);
      }
    }(std::make_index_sequence<N>{});
  }

  template <typename Fn>
  static constexpr auto Handle(Fn&& fn) {
    return [&]<std::size_t... Is>(std::index_sequence<Is...>) {
      return detail_il::InvokeHandle<Fn, Is...>(std::forward<Fn>(fn));
    }(std::make_index_sequence<N>{});
  }
};

}  // namespace sc
