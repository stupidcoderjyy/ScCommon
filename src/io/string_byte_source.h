//
// Created by PC on 2026/11/1.
//

#ifndef SCCOMMON_STRING_BYTE_SOURCE_H
#define SCCOMMON_STRING_BYTE_SOURCE_H
#include <algorithm>

namespace sc::io {

class StringByteSource {
 public:
  explicit StringByteSource(std::string_view data) : data_(data), begin_() {}

  size_t Read(std::span<char> buf) noexcept {
    const size_t n = std::min(buf.size(), data_.size() - begin_);
    if (!n) return 0;
    std::copy_n(data_.data() + begin_, n, buf.begin());
    begin_ += n;
    return n;
  }

 private:
  std::string_view data_;
  size_t begin_;
};

}  // namespace sc::io

#endif  // SCCOMMON_STRING_BYTE_SOURCE_H
