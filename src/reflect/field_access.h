//
// Created by jiangyuyun3 on 2026/11/16.
//

#pragma once

#include "../common/index_list.h"
#include "../common/static_string.h"
#include "field_alias.h"
#include "field_index_access.h"
#include "field_name_access.h"

namespace sc::reflect {

namespace detail {

// 在前置断言全通过的情况下才实例化CountFields
template <typename T>
consteval bool IsReflectable() {
  if constexpr (std::is_aggregate_v<T> && !std::is_reference_v<T> &&
                !std::is_union_v<T> && !std::is_array_v<T>) {
    return CountFields<T>() > 0;
  }
  return false;
}

}  // namespace detail

// 类型T是否支持字段访问
template <typename T>
inline constexpr bool is_reflectable_v = detail::IsReflectable<T>();

namespace detail {

template <typename /*T*/, typename /*F*/>
struct FieldInfo {
  std::string_view name;
  std::string_view alias;
};

// 生成类型T的第I个字段信息
template <typename T, size_t I>
  requires is_reflectable_v<T>
consteval auto MakeFieldInfo() {
  using PF = PureFieldType<T, I>;
  constexpr auto kName = ParseFieldName<T, I>();
  constexpr auto kAlias = MapFieldNameToAlias<T>(kName);
  return FieldInfo<T, PF>{kName, kAlias};
}

// 生成类型T的全部字段信息
template <typename T>
  requires is_reflectable_v<T>
consteval auto MakeFieldInfos() {
  constexpr auto kFieldsSize = CountFields<T>();
  return IndexList<kFieldsSize>::Handle(
      []<size_t... I> { return std::tuple{MakeFieldInfo<T, I>()...}; });
}

template <typename T>
  requires is_reflectable_v<T>
struct TypeDescriptor {
  static constexpr auto kInfos = MakeFieldInfos<T>();
  static constexpr auto kFieldSize = CountFields<T>();
};

// 获取第I个字段的字段信息
template <typename T, size_t I>
  requires is_reflectable_v<T> && (I < TypeDescriptor<T>::kFieldSize)
consteval auto FieldInfoAt() {
  return std::get<I>(TypeDescriptor<T>::kInfos);
}

// 获取名称为S的字段的索引
template <typename T>
constexpr size_t LocateField(std::string_view name) {
  constexpr auto kFieldsSize = TypeDescriptor<T>::kFieldSize;
  constexpr auto kIdx = IndexList<kFieldsSize>::Handle([&]<size_t... I> {
    size_t i;
    ((i = name == FieldInfoAt<T, I>().name ? I : kFieldsSize), ...);
    return i;
  });
  if constexpr (kIdx == kFieldsSize) {
    static_assert(false, "sc::reflect: index out of bound");
  }
  return kIdx;
}

// 获取名称为S的字段的信息
template <typename T>
constexpr auto FieldInfoAt(std::string_view name) {
  constexpr auto kFieldsSize = TypeDescriptor<T>::kFieldSize;
  constexpr size_t kPos = LocateField<T>(name);
  return FieldInfoAt<T, kPos>();
}

}  // namespace detail

//
// 字段访问器
//
// 获取第I个字段的名称
template <typename T, size_t I>
consteval std::string_view GetFieldName() {
  return detail::FieldInfoAt<T, I>().name;
}

// 从索引获取字段引用
template <typename T, size_t I>
constexpr auto& GetFieldRef(T& val) {
  return detail::GetFieldRef<T, I>(val);
}

// 从字段名获取字段引用
template <typename T>
constexpr auto& GetFieldRef(std::string_view name, T& val) {
  constexpr auto kPos = detail::LocateField<T>(name);
  return GetFieldRef<T, kPos>(val);
}

// 遍历所有字段, 必须满足:
// 1. T的字段可被访问
// 2. Fn第一个形参为std::string_view;
// 3. Fn第二个形参为auto&
template <typename T, typename Fn>
constexpr auto ForEachField(T& obj, Fn&& fn) {
  using U = std::remove_cv_t<T>;
  constexpr auto kSize = detail::TypeDescriptor<U>::kFieldSize;
  return IndexList<kSize>::ForEach([&]<size_t I> {
    constexpr auto kName = GetFieldName<U, I>();
    auto& ref = GetFieldRef<T, I>(obj);
    constexpr auto kHasIndex =
        requires { std::forward<Fn>(fn).template operator()<I>(kName, ref); };
    if constexpr (kHasIndex) {
      return std::forward<Fn>(fn).template operator()<I>(kName, ref);
    } else {
      return std::forward<Fn>(fn)(kName, ref);
    }
  });
}

}  // namespace sc::reflect
