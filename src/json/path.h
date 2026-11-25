//
// Created by PC on 2026/11/15.
//

#pragma once

#include "../common/static_string.h"

namespace sc::json {

template <size_t N>
struct Parts {
  static constexpr size_t kSize = N;
  std::array<std::string_view, N> parts;

  template <size_t kStart, size_t kLen>
  [[nodiscard]] constexpr Parts<kLen> Sub() const noexcept {
    Parts<kLen> sub{};
    for (size_t i = 0; i < kLen; ++i) {
      sub.parts[i] = parts[kStart + i];
    }
    return sub;
  }
};

consteval bool NextToken(std::string_view s, size_t& i, size_t& l, size_t& r) {
  if (i >= s.size()) return false;
  l = i;
  r = s.find('.', i);
  if (r == std::string_view::npos) {
    i = r = s.size();
  } else {
    i = r + 1;
  }
  return true;
}

template <size_t N>
consteval Parts<N> MakeParts(std::string_view s) {
  Parts<N> parts{};
  size_t i{}, n{}, a{}, b{};
  while (NextToken(s, i, a, b)) {
    parts.parts[n++] = s.substr(a, b - a);
  }
  return parts;
}

template <size_t N>
constexpr bool CheckParts(const Parts<N>& parts) {
  return std::ranges::all_of(parts.parts,
                             [](auto& seg) { return !seg.empty(); });
}

consteval size_t CountParts(std::string_view s) {
  size_t n = 0, i = 0, a, b;
  while (NextToken(s, i, a, b)) ++n;
  return n;
}

consteval bool CheckString(std::string_view s) {
  if (s.empty()) return true;
  if (s.starts_with('.')) return false;
  if (s.ends_with('.')) return false;
  return true;
}

template <common::StaticString S>
consteval auto operator""_p() {
  constexpr auto view = S.View();
  static_assert(CheckString(view), "sc::json: invalid path string");
  constexpr auto size = CountParts(view);
  constexpr auto parts = MakeParts<size>(view);
  static_assert(CheckParts(parts), "sc::json: invalid path string");
  return parts;
}

// template<typename ... E>
// Parts(E&&...) -> Parts<sizeof...(E)>;

}  // namespace sc::json
