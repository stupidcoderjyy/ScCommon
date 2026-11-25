//
// Created by PC on 2026/10/31.
//

#pragma once
#include <algorithm>
#include <tuple>

namespace sc {

namespace detail_tl {

template <std::size_t N, typename... Ts>
struct ListGetHelper {
  static_assert(N < sizeof...(Ts), "Get<N>: index out of range");
  using Result = std::tuple_element_t<N, std::tuple<Ts...>>;
};

template <typename Fn, typename Arg>
constexpr auto InvokeOne(Fn&& fn) {
  return std::forward<Fn>(fn).template operator()<Arg>();
}

template <typename Fn, typename... Args>
constexpr auto InvokeHandle(Fn&& fn) {
  return std::forward<Fn>(fn).template operator()<Args...>();
}

template <typename Fn, typename... Ts>
inline constexpr bool has_return_foreach_v = requires(Fn&& fn) {
  requires(!std::is_void_v<decltype(InvokeOne<Fn, Ts>(fn))> && ...);
};

}  // namespace detail_tl

template <typename... Ts>
struct TypeList {
  template <typename T>
  static consteval bool Contains() {
    return (std::is_same_v<T, Ts> || ...);
  }
  template <typename... T>
  static consteval bool ContainsAll() {
    return (Contains<T>() && ...);
  }
  template <typename Fn>
  static auto ForEach(Fn&& fn) {
    if constexpr (detail_tl::has_return_foreach_v<Fn, Ts...>) {
      return std::make_tuple(
          detail_tl::InvokeOne<Fn, Ts>(std::forward<Fn>(fn))...);
    } else {
      (detail_tl::InvokeOne<Fn, Ts>(std::forward<Fn>(fn)), ...);
    }
  }

  template <typename Fn>
  static auto Handle(Fn&& fn) {
    return detail_tl::InvokeHandle<Fn, Ts...>(std::forward<Fn>(fn));
  }

  static consteval std::size_t Size() { return sizeof...(Ts); }

  template <typename T>
  static consteval std::size_t IndexOf() {
    return IndexOf<T>(std::index_sequence_for<Ts...>{});
  }

  template <std::size_t N>
  using Get = detail_tl::ListGetHelper<N, Ts...>::Result;

  template <template <class> class Pred, typename... Ts2>
  using Filter = decltype(std::apply(
      []<class... Us>(std::tuple<Us...>) { return TypeList<Us...>{}; },
      std::tuple_cat(std::conditional_t<Pred<Ts2>::value, std::tuple<Ts2>,
                                        std::tuple<>>{}...)));

 private:
  template <typename T, std::size_t... N>
  static consteval std::size_t IndexOf(std::index_sequence<N...>) {
    std::initializer_list<std::size_t> candidates{
        (std::is_same_v<T, Ts> ? N : Size())..., Size()};
    return std::min<size_t>(candidates);
  }
};

}  // namespace sc
