//
// Created by PC on 2026/11/1.
//

#ifndef SCCOMMON_SCANNER_H
#define SCCOMMON_SCANNER_H

namespace sc::io {

enum class ScannerStatus { kOk, kEof, kErr, kOutOfWindow };

struct ScannerCheckpoint {
  size_t offset;
  size_t gen;
};

template <typename T>
concept Scanner = requires(T t, const T& t_cf, size_t n, std::span<char> buf,
                           ScannerCheckpoint cp) {
  // 状态
  { t_cf.Eof() } noexcept -> std::same_as<bool>;
  // 访问
  { t_cf.Available() } noexcept -> std::convertible_to<size_t>;
  { t.Peek(n) } -> std::convertible_to<std::span<char>>;
  { t.Consume(n) } -> std::same_as<size_t>;
  { t.Ensure(n) } noexcept -> std::convertible_to<size_t>;
  // 检查点
  { t_cf.Save() } noexcept -> std::same_as<ScannerCheckpoint>;
  { t.Restore(cp) } noexcept -> std::same_as<bool>;
};

}  // namespace sc::io

#endif  // SCCOMMON_SCANNER_H
