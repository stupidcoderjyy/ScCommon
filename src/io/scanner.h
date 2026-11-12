//
// Created by PC on 2026/11/1.
//

#ifndef SCCOMMON_SCANNER_H
#define SCCOMMON_SCANNER_H
#include <concepts>
#include <span>
#include <string_view>

namespace sc::io {

struct BufPos {
  size_t offset;
  size_t gen;
};

template <typename T>
concept Scanner =
    requires(T t, const T& t_cf, size_t n, std::span<char> buf, BufPos cp) {
      // 状态
      { t_cf.Eof() } noexcept -> std::same_as<bool>;
      // 访问
      { t_cf.Available() } noexcept -> std::convertible_to<size_t>;
      { t.Peek(n) } -> std::convertible_to<std::string_view>;
      { t.Consume(n) } -> std::same_as<size_t>;
      // 检查点
      { t.Save() } noexcept -> std::same_as<BufPos>;
      { t.Restore(cp) } noexcept -> std::same_as<bool>;
      {
        t.CaptureSegment(cp, cp)
      } noexcept -> std::convertible_to<std::string_view>;
    };

}  // namespace sc::io

#endif  // SCCOMMON_SCANNER_H
