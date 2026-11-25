//
// Created by jiangyuyun3 on 2026/11/18.
//

#pragma once

#include <format>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace sc::json::detail {

template <size_t N>
std::string BuildPathString(const Parts<N>& path) {
  if (path.parts.empty()) {
    return {};
  }
  std::ostringstream oss;
  oss << path.parts[0];
  for (size_t i = 1; i < path.parts.size(); ++i) {
    oss << '.' << path.parts[i];
  }
  return oss.str();
}

template <JsonPolicy... P, typename T, size_t N>
void OnPathResolveError(T*, const Parts<N>& path) {
  if constexpr (!T::Policies::template Contains<MuteError, P...>()) {
    auto path_s = detail::BuildPathString(path);
    throw std::runtime_error(
        std::format("sc::json: failed to resolve path '{}'", path_s));
  }
}

template <JsonPolicy... P, typename T, size_t N>
void OnPathResolveError(T*, const Parts<N>& path, std::string_view suffix) {
  if constexpr (!T::Policies::template Contains<MuteError, P...>()) {
    auto path_s = detail::BuildPathString(path);
    throw std::runtime_error(
        std::format("sc::json: failed to resolve path '{}{}'", path_s, suffix));
  }
}

template <typename... P, typename T, size_t N>
void OnTypeMismatchError(T*, const Parts<N>& path) {
  if constexpr (!T::Policies::template Contains<MuteError, P...>()) {
    auto path_s = detail::BuildPathString(path);
    auto msg = std::format("sc::json: type mismatch at '{}'", path_s);
    throw std::runtime_error(msg);
  }
}

template <typename... P, size_t N>
void OnEnumFieldNotFoundError(const Parts<N>& path, std::string_view name) {
  if constexpr (!TypeList<P...>::template Contains<MuteError>()) {
    auto path_s = detail::BuildPathString(path);
    auto msg = std::format("sc::json: enum field '{}' not found at '{}'", name,
                           path_s);
    throw std::runtime_error(msg);
  }
}

}  // namespace sc::json::detail
