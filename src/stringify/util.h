#pragma once

#include <format>
#include <iterator>
#include <string>
#include <string_view>

namespace sc::stringify::detail {

inline void append_quoted(std::string& output, std::string_view value) {
  output.push_back('"');
  std::size_t chunk_begin = 0;
  for (std::size_t i = 0; i < value.size(); ++i) {
    const char character = value[i];
    if (character != '"' && character != '\\') {
      continue;
    }
    if (chunk_begin != i) {
      std::format_to(std::back_inserter(output), "{}",
                     value.substr(chunk_begin, i - chunk_begin));
    }
    std::format_to(std::back_inserter(output), "\\{}", character);
    chunk_begin = i + 1;
  }
  if (chunk_begin < value.size()) {
    std::format_to(std::back_inserter(output), "{}", value.substr(chunk_begin));
  }
  output.push_back('"');
}

inline void append_c_string(std::string& output, const char* value) {
  if (value == nullptr) {
    std::format_to(std::back_inserter(output), "nullptr");
    return;
  }
  append_quoted(output, std::string_view(value));
}

}  // namespace sc::stringify::detail
