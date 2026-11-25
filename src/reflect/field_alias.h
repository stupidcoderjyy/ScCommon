//
// Created by jiangyuyun3 on 2026/11/16.
//

#pragma once
#include <string_view>

namespace sc::reflect {

// 主模板, 通过提供特化来注册别名
// 格式为 <字段名> <别名> <字段名> <别名> ...
template <typename /*T*/>
inline constexpr std::string_view kFieldAlias{};

namespace detail {

constexpr std::string_view TrimSpace(std::string_view str) noexcept {
  if (str.empty()) return str;
  size_t l{}, r{str.size() - 1};
  while (l < str.size() && str[l] == ' ') ++l;
  while (r >= l && str[r] == ' ') --r;
  if (r < l) return {};
  return str.substr(l, r - l + 1);
}

consteval bool ParsePair(std::string_view& expr, std::string_view& field,
                         std::string_view& alias) {
  if (expr.empty()) {
    return false;
  }
  size_t l{};
  size_t r = expr.find_first_of(',', l);
  if (r == std::string_view::npos || l == r) {
    return false;
  }
  field = TrimSpace(expr.substr(l, r - l));
  l = r + 1;
  r = expr.find_first_of(',', l);
  if (r == std::string_view::npos) {
    r = expr.size();
  }
  alias = TrimSpace(expr.substr(l, r - l));
  if (alias == field) {
    return false;
  }
  expr = expr.substr(std::min(r + 1, expr.size()));
  return true;
}

// 检测表达式是否合法
template <typename T>
consteval bool IsValidAliasExpr() noexcept {
  auto expr = kFieldAlias<T>;
  while (!expr.empty()) {
    if (std::string_view field, alias; !ParsePair(expr, field, alias)) {
      return false;
    }
  }
  return true;
}

// 字段名和别名的相互映射
template <typename T, bool kFieldToAlias>
  requires(IsValidAliasExpr<T>())
consteval std::string_view MapFieldName(std::string_view name) noexcept {
  auto expr = kFieldAlias<T>;
  TrimSpace({expr.data(), expr.size()});
  while (!expr.empty()) {
    std::string_view field, alias;
    ParsePair(expr, field, alias);
    if constexpr (kFieldToAlias) {
      if (field == name) return alias;
    } else {
      if (alias == name) return field;
    }
  }
  return {};
}

template <typename T>
consteval std::string_view MapFieldNameToAlias(std::string_view name) noexcept {
  return detail::MapFieldName<T, true>(name);
}

template <typename T>
consteval std::string_view MapFieldAliasToName(std::string_view name) noexcept {
  return detail::MapFieldName<T, false>(name);
}

}  // namespace detail

#define REGISTER_ALIAS(T, ...)                                    \
  template <>                                                     \
  inline constexpr std::string_view sc::reflect::kFieldAlias<T> = \
      #__VA_ARGS__;

}  // namespace sc::reflect
