//
// Created by jiangyuyun3 on 2026/11/16.
//

#pragma once
#include "type_name.h"

namespace sc::reflect::detail {

// 假对象 → 用于获取T字段指针 → 通过函数签名获取字段名
template <typename T>
inline const T kDummyObject{};

template <typename T, auto kPtr>
consteval std::string_view ParseFieldNameFromSignature() noexcept {
#if defined(__clang__)
  constexpr std::string_view kSignature = __PRETTY_FUNCTION__;
  constexpr std::string_view kPrefix = "&kDummyObject.";
  constexpr std::string_view kSuffix = "]";
#elif defined(_MSC_VER)
  constexpr std::string_view kSignature = __FUNCSIG__;
  constexpr std::string_view kPrefix = "kDummyObject";
  constexpr std::string_view kSuffix = ">(void)";
#elif defined(__GNUC__)
  constexpr std::string_view kSignature = __PRETTY_FUNCTION__;
  constexpr std::string_view kPrefix = "auto kPtr = (& ";
  constexpr std::string_view kSuffix = ");";
#else
  static_assert(false, "unsupported compiler");
  return "";
#endif
  auto i = kSignature.find(kPrefix) + kPrefix.size();
  auto j = kSignature.find(kSuffix, i);
  auto name = kSignature.substr(i, j - i);
#if defined(__clang__)
  return name;
#elif defined(_MSC_VER)
  return name.substr(name.find("->") + 2);
#else
  return name.substr(name.find_last_of(':') + 1);
#endif
}

template <typename T, size_t I>
consteval std::string_view ParseFieldName() noexcept {
  constexpr const T& kObjRef = detail::kDummyObject<T>;
  constexpr auto kPtr =
      std::addressof(detail::GetFieldRef<const T, I>(kObjRef));
  return detail::ParseFieldNameFromSignature<T, kPtr>();
}

}  // namespace sc::reflect::detail