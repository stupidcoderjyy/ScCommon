//
// Created by jiangyuyun3 on 2026/9/14.
//

#ifndef SCCOMMON_JSON_READ_WRITE_H
#define SCCOMMON_JSON_READ_WRITE_H
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>

#include "../json_traits.h"

namespace sc::json {
namespace detail {

// 恒假但依赖模板参数：只有 Extractor 真正实例化到该类型时才会触发断言
template <typename>
inline constexpr bool unsupported_extractor_type = false;

// std::optional 判定：不用 std::__is_optional_v 这类实现私有的名字
template <typename>
struct is_optional : std::false_type {};
template <typename T>
struct is_optional<std::optional<T>> : std::true_type {};
template <typename T>
inline constexpr bool is_optional_v = is_optional<std::remove_cv_t<T>>::value;

// 从成员指针取出成员类型
template <typename M>
struct MemberType;
template <typename C, typename M>
struct MemberType<M C::*> {
  using Type = M;
};
template <typename M>
using member_type_t = typename MemberType<M>::Type;

// 序列容器：有 value_type 且能 push_back（排除 string 这类“值类型”）
template <typename T, typename = void>
struct is_sequence : std::false_type {};
template <typename T>
struct is_sequence<T, std::void_t<typename T::value_type,
                                  decltype(std::declval<T&>().push_back(
                                      std::declval<typename T::value_type>()))>>
    : std::true_type {};
template <typename T>
inline constexpr bool is_sequence_v =
    !std::is_same_v<std::remove_cv_t<T>, std::string> &&
    !std::is_same_v<std::remove_cv_t<T>, std::wstring> && is_sequence<T>::value;

// 映射容器：有 key_type 与 mapped_type
template <typename T, typename = void>
struct is_map : std::false_type {};
template <typename T>
struct is_map<T, std::void_t<typename T::key_type, typename T::mapped_type>>
    : std::true_type {};
template <typename T>
inline constexpr bool is_map_v = is_map<T>::value;

template <typename, typename = void>
struct IsList : std::false_type {};

template <typename T>
struct IsList<T, std::void_t<typename T::value_type,
                             decltype(std::declval<T&>().resize(std::size_t{})),
                             decltype(std::declval<T&>()[std::size_t{}])>>
    : std::bool_constant<
          is_sequence_v<T> &&
          std::is_same_v<decltype(std::declval<T&>()[std::size_t{}]),
                         typename T::value_type&>> {};

template <typename T>
inline constexpr bool is_list_v = IsList<T>::value;

template <typename T>
inline constexpr bool is_large_object_v =
    reflect::is_reflectable_v<T> || detail::is_sequence_v<T> ||
    detail::is_map_v<T>;

template <typename T>
inline constexpr bool is_self_accessible_v =
    reflect::is_reflectable_v<T> || is_map_v<T>;

}  // namespace detail

template <typename Json, typename T>
struct Extractor {
  using ValueType = T;
  static bool Extract(const Json& json, T& val) {
    if constexpr (std::is_same_v<T, int>) {
      return JsonTraits<Json>::GetInt(json, val);
    } else if constexpr (std::is_same_v<T, unsigned int>) {
      return JsonTraits<Json>::GetUint(json, val);
    } else if constexpr (std::is_same_v<T, std::int64_t>) {
      return JsonTraits<Json>::GetInt64(json, val);
    } else if constexpr (std::is_same_v<T, std::uint64_t>) {
      return JsonTraits<Json>::GetUint64(json, val);
    } else if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool> &&
                         std::is_signed_v<T>) {
      std::int64_t raw{};
      if (!JsonTraits<Json>::GetInt64(json, raw) ||
          raw < (std::numeric_limits<T>::min)() ||
          raw > (std::numeric_limits<T>::max)()) {
        return false;
      }
      val = static_cast<T>(raw);
      return true;
    } else if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool> &&
                         std::is_unsigned_v<T>) {
      std::uint64_t raw{};
      if (!JsonTraits<Json>::GetUint64(json, raw) ||
          raw > static_cast<std::uint64_t>((std::numeric_limits<T>::max)())) {
        return false;
      }
      val = static_cast<T>(raw);
      return true;
    } else if constexpr (std::is_same_v<T, double>) {
      return JsonTraits<Json>::GetDouble(json, val);
    } else if constexpr (std::is_same_v<T, std::string_view>) {
      return JsonTraits<Json>::GetString(json, val);
    } else if constexpr (std::is_same_v<T, std::string>) {
      std::string_view view;
      if (!JsonTraits<Json>::GetString(json, view)) {
        return false;
      }
      val.assign(view);
      return true;
    } else if constexpr (std::is_same_v<T, bool>) {
      return JsonTraits<Json>::GetBool(json, val);
    } else if constexpr (detail::is_optional_v<T>) {
      if (JsonTraits<Json>::IsNull(json)) {
        val.reset();
        return true;
      }
      using ValType = T::value_type;
      static_assert(!detail::is_optional_v<ValType>,
                    "JsonExtractor: nested std::optional is not supported");
      ValType inner_val{};
      if (!Extractor<Json, ValType>::Extract(json, inner_val)) {
        return false;
      }
      val = std::move(inner_val);
      return true;
    } else if constexpr (std::is_enum_v<T>) {
      using Underlying = std::underlying_type_t<T>;
      if constexpr (std::is_signed_v<Underlying>) {
        std::int64_t raw{};
        if (!JsonTraits<Json>::GetInt64(json, raw)) {
          return false;
        }
        val = static_cast<T>(raw);
      } else {
        std::uint64_t raw{};
        if (!JsonTraits<Json>::GetUint64(json, raw)) {
          return false;
        }
        val = static_cast<T>(raw);
      }
      return true;
    } else {
      static_assert(detail::unsupported_extractor_type<T>,
                    "JsonExtractor: unsupported type; specialize "
                    "sc::json::Extractor<Json, T> (or use another extractor)");
    }
    return true;
  }
};

namespace detail {

template <typename T>
inline constexpr bool is_string_literal_v =
    std::is_same_v<std::remove_cvref_t<T>, std::string_view> ||
    (std::is_pointer_v<std::decay_t<T>> &&
     std::is_same_v<std::remove_cv_t<std::remove_pointer_t<std::decay_t<T>>>,
                    char>) ||
    (std::is_array_v<T> &&
     std::is_same_v<std::remove_cv_t<std::remove_extent_t<T>>, char>);

template <typename T>
inline constexpr auto is_int64_v =
    std::is_integral_v<T> && sizeof(T) == sizeof(std::int64_t) &&
    std::is_signed_v<T>;

template <typename T>
inline constexpr auto is_uint64_v =
    std::is_integral_v<T> && sizeof(T) == sizeof(std::uint64_t) &&
    std::is_unsigned_v<T>;

}  // namespace detail

template <typename Json, typename T>
struct Injector {
  static bool Inject(JsonOwnerStorage<Json>& owner, const Json& parent,
                     std::string_view name, const T& val) {
    using ValueType = std::remove_cv_t<T>;
    if constexpr (std::is_same_v<T, int>) {
      return JsonTraits<Json>::AddInt(owner, parent, name, val);
    } else if constexpr (std::is_same_v<T, unsigned int>) {
      return JsonTraits<Json>::AddUint(owner, parent, name, val);
    } else if constexpr (detail::is_int64_v<ValueType>) {
      return JsonTraits<Json>::AddInt64(owner, parent, name,
                                        static_cast<std::int64_t>(val));
    } else if constexpr (detail::is_uint64_v<ValueType>) {
      return JsonTraits<Json>::AddUint64(owner, parent, name,
                                         static_cast<std::uint64_t>(val));
    } else if constexpr (std::is_integral_v<ValueType> &&
                         !std::is_same_v<ValueType, bool> &&
                         std::is_signed_v<ValueType>) {
      return JsonTraits<Json>::AddInt64(owner, parent, name,
                                        static_cast<std::int64_t>(val));
    } else if constexpr (std::is_integral_v<ValueType> &&
                         !std::is_same_v<ValueType, bool>) {
      return JsonTraits<Json>::AddUint64(owner, parent, name,
                                         static_cast<std::uint64_t>(val));
    } else if constexpr (std::is_same_v<T, double>) {
      return JsonTraits<Json>::AddDouble(owner, parent, name, val);
    } else if constexpr (std::is_same_v<T, std::string>) {
      return JsonTraits<Json>::AddString(owner, parent, name, val);
    } else if constexpr (detail::is_string_literal_v<T>) {
      return JsonTraits<Json>::AddString(owner, parent, name,
                                         std::string_view(val));
    } else if constexpr (std::is_same_v<T, bool>) {
      return JsonTraits<Json>::AddBool(owner, parent, name, val);
    } else if constexpr (std::is_same_v<T, std::nullptr_t>) {
      return JsonTraits<Json>::AddNull(owner, parent, name);
    } else if constexpr (detail::is_optional_v<T>) {
      if (!val.has_value()) {
        return JsonTraits<Json>::AddNull(owner, parent, name);
      }
      using ValType = T::value_type;
      static_assert(!detail::is_optional_v<ValType>,
                    "JsonInjector: nested std::optional is not supported");
      return Injector<Json, ValType>::Inject(owner, parent, name, *val);
    } else {
      static_assert(detail::unsupported_extractor_type<T>,
                    "JsonInjector: unsupported type; specialize "
                    "sc::json::Injector<Json, T>");
    }
    return false;
  }
};

}  // namespace sc::json

#endif  // SCCOMMON_JSON_READ_WRITE_H
