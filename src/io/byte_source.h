//
// Created by PC on 2026/11/1.
//

#ifndef SCCOMMON_BYTE_SOURCE_H
#define SCCOMMON_BYTE_SOURCE_H
#include <concepts>
#include <span>

namespace sc::io {

template <typename T>
concept ByteSource = requires(T t, std::span<char> buf) {
  { t.Read(buf) } noexcept -> std::convertible_to<size_t>;
};

struct EmptyByteSource {
  static size_t Read(std::span<char>) noexcept { return 0; }
};

}  // namespace sc::io

#endif  // SCCOMMON_BYTE_SOURCE_H
