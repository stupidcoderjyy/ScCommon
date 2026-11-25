//
// Created by PC on 2026/10/31.
//

#pragma once

namespace sc::reflect {

// 获取字段的类型名称
// 由实现决定，在MSVC和GCC下输出不一致
template <typename T>
consteval std::string_view TypeName() {
#if defined(__clang__)
  // (anonymous namespace)::E
  // E
  // n::E
  constexpr std::string_view kSignature = __PRETTY_FUNCTION__;
  constexpr std::string_view kPrefix = "[T = ";
  constexpr std::string_view kSuffix = "]";
#elif defined(_MSC_VER)
  // enum `anonymous-namespace'::E
  // struct E
  // class n::E
  constexpr std::string_view kSignature = __FUNCSIG__;
  constexpr std::string_view kPrefix = "TypeName<";
  constexpr std::string_view kSuffix = ">";
#elif defined(__GNUC__)
  // {anonymous}::E
  // E
  // n::E
  constexpr std::string_view kSignature = __PRETTY_FUNCTION__;
  constexpr std::string_view kPrefix = "[with T = ";
  constexpr std::string_view kSuffix = ";";
#else
  static_assert(false, "unsupported compiler");
  return "";
#endif
  auto i = kSignature.find(kPrefix) + kPrefix.size();
  auto j = kSignature.find(kSuffix, i);
  return kSignature.substr(i, j - i);
}

}  // namespace sc::reflect
