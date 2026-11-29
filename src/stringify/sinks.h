//
// Created by jiangyuyun3 on 2026/11/17.
//

#pragma once

#include <ostream>
#include <string>
#include <string_view>

namespace sc::stringify {

// 约束字符串的输出结构
template <typename S>
concept Sink = requires(S& s, std::string_view text, char ch) {
  s << text;
  s << ch;
};

class StreamSink {
 public:
  explicit StreamSink(std::ostream& os) : os_(os) {};
  StreamSink& operator<<(std::string_view text) {
    os_ << text;
    return *this;
  }
  StreamSink& operator<<(char ch) {
    os_.put(ch);
    return *this;
  }
  [[nodiscard]] std::ostream& os() const { return os_; }

 private:
  std::ostream& os_;
};

class StringSink {
 public:
  explicit StringSink() = default;
  StringSink& operator<<(std::string_view text) {
    str_ += text;
    return *this;
  }
  StringSink& operator<<(char ch) {
    str_ += ch;
    return *this;
  }
  [[nodiscard]] const std::string& str() const { return str_; }

 private:
  std::string str_;
};

}  // namespace sc::stringify
