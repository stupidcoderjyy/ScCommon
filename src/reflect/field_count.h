//
// Created by jiangyuyun3 on 2026/11/16.
//

#pragma once

#include <utility>

#include "define.h"

namespace sc::reflect {

namespace detail {

// 用于在聚合初始化中构造任意类型的对象
// 在遇到T类型的字段时，Any{} -匹配→ Any{}<T>() -隐式转换→ T的右值
// 由于不会实际运行，故不需要提供实现
struct Any {
  template <typename T>
  constexpr operator T() const noexcept;  // NOLINT
};

// 判断T类型是否可以用sizeof(...I)个元素进行聚合初始化
template <typename T, size_t... I>
consteval auto MakeBracesType(std::index_sequence<I...>)  // NOLINT
    -> decltype(T{(static_cast<void>(I), Any{})...});

// 将N展开为形参包
template <typename T, size_t N>
using BracesType = decltype(MakeBracesType<T>(std::make_index_sequence<N>{}));

// 主模板
template <typename, size_t N, typename = void>
constexpr bool has_braces_construct = false;

// 偏特化,
// 提供的参数过多或T不支持聚合初始化，BracesType会匹配失败并回到主模板
template <typename T, size_t N>
constexpr bool has_braces_construct<T, N, std::void_t<BracesType<T, N>>> = true;

// 二分查找定位能够聚合初始化T的最大字段数量
template <typename T, size_t kL, size_t kR>
consteval size_t FieldCount() {
  if constexpr (kL == kR) {
    return kL;
  }
  constexpr auto kMid = kL + (kR - kL + 1) / 2;
  if constexpr (has_braces_construct<T, kMid>) {
    if constexpr (kMid == kMaxFields) {
      static_assert(!has_braces_construct<T, kMid + 1>,
                    "sc::reflect: Too many fields (max=64)");
      return kMid;
    }
    return FieldCount<T, kMid, kR>();
  }
  return FieldCount<T, kL, kMid - 1>();
}

}  // namespace detail

template <typename T>
consteval size_t CountFields() {
  return detail::FieldCount<std::remove_reference_t<T>, 0, kMaxFields>();
}

}  // namespace sc::reflect
