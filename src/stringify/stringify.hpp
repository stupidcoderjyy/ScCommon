#pragma once

#include <string>

#include "detail.h"

namespace sc::stringify {

inline constexpr std::size_t kDefaultMaxDepth = 64;

template <typename T>
std::string ToString(const T& value, std::size_t max_depth = kDefaultMaxDepth) {
  std::string output;
  detail::append_value(output, value, max_depth);
  return output;
}

}  // namespace sc::stringify
