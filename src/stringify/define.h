//
// Created by jiangyuyun3 on 2026/11/17.
//

#pragma once
#include <string_view>

namespace sc::stringify {

// 约束字符串的输出结构
template <typename S>
concept Sink = requires(S& s, std::string_view text, char ch) {
  s << text;
  s << ch;
};

template <typename T, Sink S>
void StringifyTo(const T& obj, S& sink);

}  // namespace sc::stringify
