//
// Created by PC on 2026/11/1.
//

#ifndef SCCOMMON_STREAM_BYTE_SOURCE_H
#define SCCOMMON_STREAM_BYTE_SOURCE_H

#include <iostream>
#include <span>

namespace sc::io {

class StreamByteSource {
 public:
  explicit StreamByteSource(std::istream& in) : in_(in) {};

  [[nodiscard]] size_t Read(std::span<char> buf) const noexcept {
    in_.read(buf.data(), static_cast<std::streamsize>(buf.size()));
    return in_.gcount();
  }

 private:
  std::istream& in_;
};

}  // namespace sc::io

#endif  // SCCOMMON_STREAM_BYTE_SOURCE_H
