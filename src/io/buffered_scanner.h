//
// Created by PC on 2026/11/1.
//

#ifndef SCCOMMON_BUFFERED_SCANNER_H
#define SCCOMMON_BUFFERED_SCANNER_H

#include <array>
#include <string>
#include <string_view>

#include "byte_source.h"
#include "scanner.h"
#include "scanner_abilities.h"

namespace sc::io {

template <ByteSource IByteSource, size_t kBufSize = 1024>
  requires(kBufSize > 0 && kBufSize <= 1024)
class BufferedScanner
    : public ScannerAbilities<BufferedScanner<IByteSource, kBufSize>> {
 public:
  static constexpr size_t kBufferSize{kBufSize};

  explicit BufferedScanner(IByteSource& source) : source_(source) {}

  [[nodiscard]] bool Eof() const noexcept {
    return source_end_ && Available() == 0;
  }

  [[nodiscard]] size_t Available() const noexcept {
    if (buf_gen_ == 0) return 0;
    auto n = buf_end_[CurrentSlot()] - next_;
    if (const auto other = CurrentSlot() ^ 1;
        buf_gen_mark_[other] == buf_gen_ + 1) {
      n += buf_end_[other] - SlotBase(other);
    }
    return n;
  }

  int Peek() noexcept {
    return EnsureCurrent() ? static_cast<unsigned char>(buf_[next_]) : -1;
  }

  std::string_view Peek(size_t n) noexcept {
    const auto available = Ensure<false>(n);
    return {buf_.data() + next_, available};
  }

  size_t Consume(size_t n) noexcept { return Ensure<true>(n); }

  int Read() noexcept {
    return EnsureCurrent() ? static_cast<unsigned char>(buf_[next_++]) : -1;
  }

  template <bool kMove>
  size_t Ensure(size_t n) noexcept {
    if (n == 0) return 0;
    if constexpr (!kMove) {
      EnsureCurrent();
      return std::min(n, buf_end_[CurrentSlot()] - next_);
    }
    size_t result{};
    while (result < n && EnsureCurrent()) {
      const auto consume_n =
          std::min(n - result, buf_end_[CurrentSlot()] - next_);
      next_ += consume_n;
      result += consume_n;
    }
    return result;
  }

  [[nodiscard]] BufPos Save() noexcept {
    Ensure<false>(1);
    return {.offset = next_, .gen = buf_gen_};
  }

  bool Restore(BufPos cp) noexcept {
    if (!IsValidPos(cp)) return false;
    buf_gen_ = cp.gen;
    next_ = cp.offset;
    return true;
  }

  bool Retract(size_t n = 1) noexcept {
    if (n == 0) return true;
    if (buf_gen_ == 0) return false;

    auto offset = next_;
    auto gen = buf_gen_;
    if (const auto used = offset - SlotBase(CurrentSlot()); n > used) {
      n -= used;
      if (gen == 1)
        return false;
      --gen;
      const auto slot = SlotOf(gen);
      offset = buf_end_[slot];
      if (n > offset - SlotBase(slot))
        return false;
    }
    return Restore({.offset = offset - n, .gen = gen});
  }

  std::string_view CaptureSegment(BufPos begin, BufPos end) noexcept {
    if (!IsValidPos(begin) || !IsValidPos(end) || begin.gen > end.gen ||
        begin.offset > end.offset) {
      return {};
    }
    return {buf_.data() + begin.offset, end.offset - begin.offset};
  }

  [[nodiscard]] std::string Capture(BufPos begin, BufPos end) const {
    if (!IsValidPos(begin) || !IsValidPos(end)) return {};
    if (begin.gen == end.gen) {
      if (begin.offset >= end.offset) return {};
      return {buf_.data() + begin.offset, end.offset - begin.offset};
    }
    if (end.gen != begin.gen + 1) return {};

    const auto begin_slot = SlotOf(begin.gen);
    const auto end_slot = SlotOf(end.gen);
    const auto begin_end = buf_end_[begin_slot];
    const auto end_begin = SlotBase(end_slot);
    std::string result;
    result.reserve(begin_end - begin.offset + end.offset - end_begin);
    result.append(buf_.data() + begin.offset, begin_end - begin.offset);
    result.append(buf_.data() + end_begin, end.offset - end_begin);
    return result;
  }

  [[nodiscard]] size_t buf_gen() const noexcept { return buf_gen_; }
  [[nodiscard]] size_t buf_load_count() const noexcept {
    return buf_load_count_;
  }
  [[nodiscard]] size_t buf_end_a() const noexcept { return buf_end_[0]; }
  [[nodiscard]] size_t buf_end_b() const noexcept { return buf_end_[1]; }

 private:
  [[nodiscard]] static size_t SlotOf(size_t gen) noexcept {
    return gen & 1 ? 0 : 1;
  }

  [[nodiscard]] size_t CurrentSlot() const noexcept { return SlotOf(buf_gen_); }

  [[nodiscard]] static size_t SlotBase(size_t slot) noexcept {
    return slot * kBufSize;
  }

  void LoadCurrent() noexcept {
    const auto slot = CurrentSlot();
    const auto base = SlotBase(slot);
    const auto loaded_n =
        source_.Read(std::span{buf_.data() + base, kBufSize});
    ++buf_load_count_;
    buf_end_[slot] = base + loaded_n;
    buf_gen_mark_[slot] = buf_gen_;
    source_end_ = loaded_n != kBufSize;
  }

  bool Advance() noexcept {
    const auto next_gen = buf_gen_ + 1;
    const auto slot = SlotOf(next_gen);
    if (buf_gen_mark_[slot] != next_gen) {
      if (source_end_) return false;
      buf_gen_ = next_gen;
      next_ = SlotBase(slot);
      LoadCurrent();
    } else {
      buf_gen_ = next_gen;
      next_ = SlotBase(slot);
    }
    return next_ < buf_end_[slot];
  }

  bool EnsureCurrent() noexcept {
    if (buf_gen_ == 0) [[unlikely]] {
      buf_gen_ = 1;
      LoadCurrent();
    } else if (next_ == buf_end_[CurrentSlot()]) [[unlikely]] {
      return Advance();
    }
    return next_ < buf_end_[CurrentSlot()];
  }

  [[nodiscard]] bool IsValidPos(BufPos pos) const noexcept {
    if (pos.gen == 0 || pos.gen > buf_gen_ || buf_gen_ - pos.gen > 1) {
      return false;
    }
    const auto slot = SlotOf(pos.gen);
    if (buf_gen_mark_[slot] != pos.gen) return false;
    const auto end = pos.gen == buf_gen_ ? next_ : buf_end_[slot];
    return pos.offset >= SlotBase(slot) && pos.offset <= end;
  }

  std::array<char, 2 * kBufSize> buf_;
  IByteSource& source_;
  std::array<size_t, 2> buf_end_{};
  std::array<size_t, 2> buf_gen_mark_{};
  size_t buf_gen_{0};
  size_t buf_load_count_{0};
  size_t next_{0};
  bool source_end_{false};
};

template <size_t kBufSize = 1024, ByteSource IByteSource>
  requires(kBufSize > 0 && kBufSize <= 1024)
auto MakeBufferedScanner(IByteSource& source) noexcept {
  return BufferedScanner<IByteSource, kBufSize>(source);
}

}  // namespace sc::io

#endif  // SCCOMMON_BUFFERED_SCANNER_H
