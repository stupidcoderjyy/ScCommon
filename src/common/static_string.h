//
// Created by PC on 2026/11/15.
//

#pragma once
#include <algorithm>
#include <string_view>

namespace sc::common {

template <size_t N>
struct StaticString {
  consteval StaticString(const char (&s)[N]) {  // NOLINT 支持隐式转换
    std::copy_n(s, N, std::begin(data));
  }
  [[nodiscard]] consteval std::string_view View() const {
    return {data.data(), N - 1};
  }
  std::array<char, N> data;
};

}  // namespace sc::common
