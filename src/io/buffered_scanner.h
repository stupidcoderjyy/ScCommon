//
// Created by PC on 2026/11/1.
//

#ifndef SCCOMMON_BUFFERED_SCANNER_H
#define SCCOMMON_BUFFERED_SCANNER_H

#include <algorithm>
#include <stdexcept>
#include <vector>

#include "byte_source.h"
#include "scanner.h"
#include "scanner_abilities.h"

namespace sc::io {

namespace detail {

struct A {};
struct B {};

template <typename T>
concept Buf = std::same_as<T, A> || std::same_as<T, B>;

}  // namespace detail

template <ByteSource IByteSource, size_t kBufSize = 1024>
  requires(kBufSize > 0 && kBufSize <= 1024)
class BufferedScanner
    : public ScannerAbilities<BufferedScanner<IByteSource, kBufSize>> {
 public:
  static constexpr size_t kBufferSize{kBufSize};

  explicit BufferedScanner(IByteSource& source) : source_(source) {
    buf_.resize(2 * kBufSize);
    LoadBuf<detail::A>();
  }

  [[nodiscard]] bool Eof() const noexcept {
    return source_end_ && next_ == GetCurrentEnd();
  }

  [[nodiscard]] size_t Available() const noexcept {
    size_t n = GetCurrentEnd() - next_;
    if (HasPreload()) {
      n += IsPosInA() ? buf_end_b_ - kBufSize : buf_end_a_;
    }
    return n;
  }

  std::span<char> Peek(size_t n) noexcept {
    const auto available = GetCurrentEnd() - next_;
    if (n <= available) [[likely]] {
      return {buf_.data() + next_, n};
    }
    if (n > kBufSize) {
      n = kBufSize;
    }
    if (source_end_) {
      return {buf_.data() + next_, available};
    }
    if (IsPosInA()) {
      LoadBuf<detail::B>(n - available);
      return {buf_.data() + next_, std::min(n, buf_end_a_ - next_)};
    }
    std::ranges::copy_n(buf_.begin() + next_, available, buf_.begin());
    LoadBuf<detail::A>(available);
    next_ = 0;
    ++buf_gen_;
    return {buf_.data(), std::min(n, buf_end_b_)};
  }

  size_t Consume(size_t n) noexcept {
    const auto end = GetCurrentEnd();
    if (next_ + n < end) [[likely]] {
      next_ += n;
      return n;
    }
    if (!HasPreload()) {  // 没有预加载
      n = end - next_;
      next_ = end;
      return n;
    }
    if (IsPosInA()) {
      n = std::min(n, buf_.size() - next_);
      next_ += n;
    } else {
      const auto rest = buf_end_b_ - next_;
      n = std::min(n - rest, kBufSize);
      next_ = n;
      n += rest;
    }
    ++buf_gen_;
    return n;
  }

  size_t Ensure(size_t n) noexcept {
    const auto available_n = Available();
    if (n <= available_n) [[likely]] {
      return n;
    }
    if (HasPreload() || source_end_) {
      return available_n;
    }
    size_t ensured_n{available_n};
    if (IsPosInA()) {
      ensured_n += LoadBuf<detail::B>();
    } else {
      ensured_n += LoadBuf<detail::A>();
    }
    return std::min(n, ensured_n);
  }

  [[nodiscard]] ScannerCheckpoint Save() const noexcept {
    return {.offset = next_, .gen = buf_gen_};
  }

  bool Restore(ScannerCheckpoint cp) noexcept {
    if (cp.gen > buf_gen_) [[unlikely]] {  // 不允许向后
      return false;
    }
    if (cp.gen == buf_gen_) {
      if (IsPosInA()) {
        if (!IsValidOffset<detail::A>(cp.offset)) {
          return false;
        }
      } else if (!IsValidOffset<detail::B>(cp.offset)) {
        return false;
      }
      next_ = cp.offset;
      return true;
    }
    if (cp.gen == buf_gen_ - 1) {
      if (buf_gen_ == 1) {
        return false;
      }
      if (IsPosInA()) {
        if (!IsValidOffset<detail::B>(cp.offset)) {
          return false;
        }
      } else if (!IsValidOffset<detail::A>(cp.offset)) {
        return false;
      }
      next_ = cp.offset;
      buf_gen_ = cp.gen;
      return true;
    }
    return false;
  }

  [[nodiscard]] size_t buf_gen() const noexcept { return buf_gen_; }
  [[nodiscard]] size_t buf_load_count() const noexcept {
    return buf_load_count_;
  }
  [[nodiscard]] size_t buf_end_a() const noexcept { return buf_end_a_; }
  [[nodiscard]] size_t buf_end_b() const noexcept { return buf_end_b_; }

 private:
  [[nodiscard]] bool IsPosInA() const noexcept { return buf_gen_ & 1; }

  template <detail::Buf T>
  size_t LoadBuf(const size_t offset = 0) noexcept {
    size_t copy_begin{offset};
    if constexpr (std::is_same_v<T, detail::B>) {
      copy_begin += kBufSize;
    }
    const auto req_n = kBufSize - offset;
    const auto loaded_n =
        source_.Read(std::span{buf_.data() + copy_begin, req_n});
    ++buf_load_count_;
    GetEnd<T>() = copy_begin + loaded_n;
    if (loaded_n != req_n) {
      source_end_ = true;
    }
    return loaded_n;
  }

  template <detail::Buf T>
  size_t& GetEnd() {
    if constexpr (std::is_same_v<T, detail::A>) {
      return buf_end_a_;
    } else {
      return buf_end_b_;
    }
  }

  [[nodiscard]] size_t GetCurrentEnd() const noexcept {
    return IsPosInA() ? buf_end_a_ : buf_end_b_;
  }

  [[nodiscard]] size_t GetOtherEnd() const noexcept {
    return IsPosInA() ? buf_end_b_ : buf_end_a_;
  }

  [[nodiscard]] bool HasPreload() const noexcept {
    return (buf_gen_ & 1) != (buf_load_count_ & 1);
  }

  template <detail::Buf T>
  [[nodiscard]] bool IsValidOffset(size_t offset) const noexcept {
    if constexpr (std::is_same_v<T, detail::A>) {
      return offset < kBufSize;
    } else {
      return offset >= kBufSize && offset < buf_.size();
    }
  }

  std::vector<char> buf_;
  IByteSource& source_;
  size_t buf_gen_{1};         // 当前所在缓冲区代数，只有Consume修改
  size_t buf_load_count_{0};  // 缓冲区的加载次数
  size_t next_{0};
  size_t buf_end_a_{0};
  size_t buf_end_b_{0};
  bool source_end_{false};
};

template <size_t kBufSize = 1024, ByteSource IByteSource>
  requires(kBufSize > 0 && kBufSize <= 1024)
auto MakeBufferedScanner(IByteSource& source) noexcept {
  return BufferedScanner<IByteSource, kBufSize>(source);
}

}  // namespace sc::io

#endif  // SCCOMMON_BUFFERED_SCANNER_H
