//
// Created by jiangyuyun3 on 2026/11/17.
//

#pragma once
#include <array>
#include <cstdint>
#include <string_view>

#include "../common/index_list.h"
#include "../common/static_string.h"

namespace sc::reflect::detail {

constexpr bool IsDigit(char ch) { return ch >= '0' && ch <= '9'; }

template <auto kEnumValue>
consteval std::string_view ParseEnumValName() noexcept {
#if defined(__clang__) || defined(__GNUC__)
  constexpr std::string_view kSignature = __PRETTY_FUNCTION__;
#elif defined(_MSC_VER)
  constexpr std::string_view kSignature = __FUNCSIG__;
#else
  static_assert(false, "unsupported compiler");
  return "";
#endif
  size_t i{}, j{};
#if defined(__clang__)
  // 合法值: [kEnumValue = (anonymous namespace)::kA2]
  // 合法值: [kEnumValue = kC1]
  // 非法值: [kEnumValue = ((anonymous namespace)::A)4294967295]
  // 非法值: [kEnumValue = (C)4294967295]
  constexpr std::string_view kPrefix = "[kEnumValue = ";
  i = kSignature.find(kPrefix) + kPrefix.size();
  j = kSignature.find(']', i);
#elif defined(_MSC_VER)
  // 非法值 <(enum C)0xffffff80>
  // 非法值 <(enum `anonymous-namespace'::A)0xffffff80>
  // 合法值 <`anonymous-namespace'::kA2>
  // 合法值 <kC1>
  constexpr std::string_view kPrefix = "ParseEnumValName<";
  i = kSignature.find(kPrefix) + kPrefix.size();
  j = kSignature.find('>', i);
#elif defined(__GNUC__)
  //[with auto kEnumValue = 命名空间::名称;
  constexpr std::string_view kPrefix = "kEnumValue = ";
  i = kSignature.find(kPrefix) + kPrefix.size();
  j = kSignature.find(';', i);
#else
  static_assert(false, "unsupported compiler");
  return kSignature;
#endif
  auto name = kSignature.substr(i, j - i);
  if (name.empty()) return {};
  // 如果最后一个右括号跟着数字，则非法
  if (auto q = name.find_last_of(')', i); q != std::string_view::npos) {
    if (IsDigit(name[q + 1]) || name[q + 1] == '-') return {};
  }
  if (auto p = name.find_last_of(':'); p != std::string_view::npos) {
    return name.substr(p + 1);
  }
  return name;
}

template <typename E>
  requires std::is_enum_v<E>
struct EnumRange {
  static constexpr int kMin{-128};
  static constexpr int kMax{127};
};

// 在位掩码枚举中手动开启以优化解析速度
template <typename E>
  requires std::is_enum_v<E>
inline constexpr bool is_bitmask_enum_v = false;

template <typename E>
  requires std::is_enum_v<E>
struct EnumEntry {
  std::string_view name;
  E value{};
  size_t index{};
};

template <typename E, size_t N>
  requires std::is_enum_v<E>
struct EnumInfo {
  std::array<EnumEntry<E>, N> entries;
  size_t count{};
};

template <typename E>
constexpr E CastEnumValue(int val) {
#if defined(__clang__)
  return __builtin_bit_cast(E, static_cast<std::underlying_type_t<E>>(val));
#else
  return static_cast<E>(val);
#endif
}

template <typename E>
  requires std::is_enum_v<E>
consteval auto ScanEnum() noexcept {
  if constexpr (is_bitmask_enum_v<E>) {
    using U = std::underlying_type_t<E>;
    constexpr auto kL = sizeof(U);
    EnumInfo<E, kL> result;
    size_t count{};
    IndexList<kL>::ForEach([&]<size_t I> {
      constexpr auto kEnumVal = CastEnumValue<E>(1ull << I);
      constexpr auto kName = ParseEnumValName<kEnumVal>();
      if (kName.empty()) return;
      result[I] = {kName, CastEnumValue<E>(static_cast<int>(I)), count++};
      ++result.count;
    });
    return result;
  } else {
    constexpr int kMin = EnumRange<E>::kMin;
    constexpr int kMax = EnumRange<E>::kMax;
    if constexpr (kMax > INT16_MAX || kMin < INT16_MIN ||
                  kMax - kMin > UINT16_MAX) {
      static_assert(false, "sc::reflect: invalid enum range");
    }
    constexpr size_t kL = kMax - kMin + 1;
    EnumInfo<E, kL> result;
    size_t count{};
    IndexList<kL>::ForEach([&]<size_t I> {
      constexpr auto kEnumVal = CastEnumValue<E>(kMin + static_cast<int>(I));
      constexpr auto kName = ParseEnumValName<kEnumVal>();
      if (kName.empty()) return;
      result.entries[I] = {kName, kEnumVal, count++};
      ++result.count;
    });
    return result;
  }
}

template <typename E>
  requires std::is_enum_v<E>
inline constexpr auto kEnumScanResult = ScanEnum<E>();

template <typename E>
  requires std::is_enum_v<E>
consteval auto MakeEnumInfos() {
  constexpr size_t kRange = kEnumScanResult<E>.entries.size();
  constexpr size_t kEnumCount = kEnumScanResult<E>.count;
  EnumInfo<E, kEnumCount> result;
  result.count = kEnumCount;
  size_t i{};
  IndexList<kRange>::ForEach([&]<size_t I> {
    constexpr auto& kEntry = kEnumScanResult<E>.entries[I];
    if (kEntry.name.empty()) return;
    result.entries[i++] = kEntry;
  });
  return result;
};

// 枚举的全部字段信息，以值增大的顺序排列
template <typename E>
  requires std::is_enum_v<E>
inline constexpr auto kEnumInfos = MakeEnumInfos<E>();

}  // namespace sc::reflect::detail