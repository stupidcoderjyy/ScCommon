//
// Created by jiangyuyun3 on 2026/9/14.
//

#ifndef SCCOMMON_JSON_ACCESS_MIXIN_H
#define SCCOMMON_JSON_ACCESS_MIXIN_H

#include <array>
#include <cstddef>
#include <format>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

#include "../../reflect/pfr.hpp"
#include "../util/json_detail.h"
#include "../util/json_error.h"
#include "../util/json_read_write.h"

namespace sc::json {

namespace detail {

template <typename, typename = void>
struct IsList : std::false_type {};

template <typename T>
struct IsList<
    T, std::void_t<typename T::value_type,
                   decltype(std::declval<T&>().resize(std::size_t{})),
                   decltype(std::declval<T&>()[std::size_t{}])>>
    : std::bool_constant<
          is_sequence_v<T> &&
          std::is_same_v<decltype(std::declval<T&>()[std::size_t{}]),
                         typename T::value_type&>> {};

template <typename T>
inline constexpr bool is_list_v = IsList<T>::value;

}  // namespace detail

template <typename T>
inline constexpr bool is_large_object_v =
    reflect::reflectable_v<T> || detail::is_sequence_v<T> ||
    detail::is_map_v<T>;

template <typename Derived, typename Json>
class JsonAccessMixin {
 public:
  template <typename T, AccessPolicy Policy = Optional, std::size_t N>
  void Put(const Parts<N>& path, T& out,
           std::type_identity_t<T> default_val = {}) {
    if constexpr (detail::is_sequence_v<T>) {
      using Extractor = Extractor<Json, typename T::value_type>;
      FillArray<Policy, Extractor>(path, out);
    } else if constexpr (detail::is_map_v<T>) {
      using Extractor = Extractor<Json, typename T::mapped_type>;
      FillMap<Policy, Extractor>(path, out);
    } else if constexpr (reflect::reflectable_v<T>) {
      const auto view = self().template View<Policy>(path);
      if (!view.valid()) {
        out = std::move(default_val);
        return;
      }
      if (!JsonTraits<Json>::IsObject(*view.node())) {
        if constexpr (std::is_same_v<Policy, Required>) {
          self().error_handler().OnTypeMismatch(detail::PathString(path));
        }
        out = std::move(default_val);
        return;
      }
      LoadType<Policy>(*view.node(), out);
    } else {
      using Extractor = Extractor<Json, T>;
      FillValue<Policy, Extractor>(path, out, std::move(default_val));
    }
  }

  template <typename T, AccessPolicy Policy = Optional>
  void Put(std::string_view name, T& out,
           std::type_identity_t<T> default_val = {}) {
    Put<T, Policy>(Parts{name}, out, std::move(default_val));
  }

  template <typename T, std::size_t N>
  void PutF(const Parts<N>& path, T& out,
            std::type_identity_t<T> default_val = {}) {
    Put<T, Required>(path, out, std::move(default_val));
  }

  template <typename T>
  void PutF(std::string_view name, T& out,
            std::type_identity_t<T> default_val = {}) {
    Put<T, Required>(name, out, std::move(default_val));
  }

  // TODO 继续优化访问性能
  /*
  ①FieldInfo::Get 是函数指针，每字段一次间接调用；改成按 index_sequence 展开
  GetFieldAt<I>(value) 可完全内 联。②Get 在 N==0 时可直接用 self().node()，省掉
  JsonView 包装和一次 Resolve。剩余开销还有签名里的 T default_val =
  {}
   */
  template <typename T, AccessPolicy Policy = Optional, std::size_t N>
  [[nodiscard]] T Get(const Parts<N>& path, T default_val = {}) {
    if constexpr (N == 0) {
      const Json* node = self().node();
      if (!node) return default_val;
      bool ok = false;
      if constexpr (is_large_object_v<T>) {
        ok = LoadType<Policy>(*node, default_val);
      } else {
        ok = Extractor<Json, T>::Extract(*node, default_val);
      }
      if (!ok && std::is_same_v<Policy, Required>) {
        self().error_handler().OnTypeMismatch(detail::PathString(path));
      }
      return default_val;
    } else if constexpr (is_large_object_v<T>) {
      if (const auto view = self().template View<Policy>(path);
          view.valid() && !LoadType<Policy>(*view.node(), default_val)) {
        if constexpr (std::is_same_v<Policy, Required>) {
          self().error_handler().OnTypeMismatch(detail::PathString(path));
        }
      }
      return default_val;
    } else {
      Put<T, Policy>(path, default_val, default_val);
      return default_val;
    }
  }

  template <typename T, std::size_t N>
  [[nodiscard]] T GetF(const Parts<N>& path, T default_val = {}) {
    return Get<T, Required>(path, std::move(default_val));
  }

  template <typename T, AccessPolicy Policy = Optional>
  [[nodiscard]] T Get(std::string_view name, T default_val = {}) {
    return Get<T, Policy>(Parts{name}, std::move(default_val));
  }

  template <typename T, std::size_t N>
  [[nodiscard]] T GetF(std::string_view name, T default_val = {}) {
    return Get<T, Required>(name, std::move(default_val));
  }

 private:
  Derived& self() noexcept { return static_cast<Derived&>(*this); }

  template <AccessPolicy Policy, typename Ext, std::size_t N, typename T>
  void FillValue(const Parts<N>& path, T& out, T default_val) {
    static_assert(
        !std::is_same_v<T, Required> && !std::is_same_v<T, Optional>,
        "JsonAccessMixin: 第一个模板参数是数据类型，策略在第二个，"
        "如 Put<int, Required>(path, out) / Get<int, Required>(path)");
    const Json* base = self().node();
    if (base == nullptr) {
      if constexpr (std::is_same_v<Policy, Required>) {
        self().error_handler().OnPathResolveError(detail::PathString(path));
      }
      out = std::move(default_val);
      return;
    }
    const Json* target = nullptr;
    if constexpr (N == 0) {
      target = base;
    } else if constexpr (N == 1) {
      target = JsonTraits<Json>::TryGetChild(*base, path[0]);
      if constexpr (std::is_same_v<Policy, Required>) {
        if (target == nullptr) {
          self().error_handler().OnPathResolveError(detail::PathString(path));
        }
      }
    } else {
      target = detail::ResolveFixedWithPolicy<Json, N, Policy>(
          base, path, self().error_handler());
    }
    if (target == nullptr) {
      out = std::move(default_val);
      return;
    }
    if (!Ext::Extract(*target, out)) {
      if constexpr (std::is_same_v<Policy, Required>) {
        self().error_handler().OnTypeMismatch(detail::PathString(path));
      }
      out = std::move(default_val);
    }
  }

  // 容器以「完整类型」作参数，内部元素类型取自 Container::value_type，
  // 不再需要推导模板模板参数（MSVC 更稳）。
  template <AccessPolicy Policy, typename Ext, typename Container,
            std::size_t N>
  void FillArray(const Parts<N>& path, Container& arr) {
    using T = Container::value_type;
    arr.clear();
    if (self().node() == nullptr) {
      if constexpr (std::is_same_v<Policy, Required>) {
        self().error_handler().OnPathResolveError(detail::PathString(path));
      }
      return;
    }
    const auto range = self().template ViewArray<Policy>(path);
    const Json* array = range.node();
    if (array == nullptr) {
      return;
    }
    const std::size_t size = range.size();
    if constexpr (detail::is_list_v<Container>) {
      arr.resize(size);
      for (std::size_t i = 0; i < size; ++i) {
        if (!Ext::Extract(JsonTraits<Json>::GetArrayElement(*array, i), arr[i])) {
          arr.resize(i);
          auto path_s = std::format("{}[{}]", detail::PathString(path), i);
          self().error_handler().OnTypeMismatch(path_s);
          return;
        }
      }
    } else {
      if constexpr (requires { arr.reserve(std::size_t{}); }) {
        arr.reserve(size);
      }
      for (std::size_t i = 0; i < size; ++i) {
        const Json& element = JsonTraits<Json>::GetArrayElement(*array, i);
        T value{};
        if (!Ext::Extract(element, value)) {
          auto path_s = std::format("{}[{}]", detail::PathString(path), i);
          self().error_handler().OnTypeMismatch(path_s);
          return;
        }
        arr.push_back(std::move(value));
      }
    }
  }

  template <AccessPolicy Policy, typename Ext, typename Container,
            std::size_t N>
  void FillMap(const Parts<N>& path, Container& map) {
    using T = Container::mapped_type;
    map.clear();
    if (self().node() == nullptr) {
      if constexpr (std::is_same_v<Policy, Required>) {
        self().error_handler().OnPathResolveError(detail::PathString(path));
      }
      return;
    }
    const auto range = self().template ViewObject<Policy>(path);
    const Json* object = range.node();
    if (object == nullptr) {
      return;
    }
    for (auto it = JsonTraits<Json>::MemberBegin(*object);
         it != JsonTraits<Json>::MemberEnd(*object); ++it) {
      const auto member = *it;
      T value{};
      if (!Ext::Extract(*member.second, value)) {
        std::string member_path = detail::PathString(path);
        if (!member_path.empty()) {
          member_path += '.';
        }
        member_path += member.first;
        self().error_handler().OnTypeMismatch(member_path);
        return;
      }
      map.emplace(std::string(member.first), std::move(value));
    }
  }

  template <AccessPolicy Policy, typename T>
  bool LoadType(const Json& node, T& out) {
    if constexpr (reflect::reflectable_v<T>) {
      LoadFields<Policy>(node, out,
                         std::make_index_sequence<reflect::FieldCount<T>()>{});
      return true;
    } else if constexpr (detail::is_sequence_v<T>) {
      if (!JsonTraits<Json>::IsArray(node)) {
        return false;
      }
      const std::size_t size = JsonTraits<Json>::GetArraySize(node);
      out.clear();
      using Element = T::value_type;
      if constexpr (detail::is_list_v<T>) { //快速路径
        out.resize(size);
        for (std::size_t i = 0; i < size; ++i) {
          if (!LoadType<Policy>(JsonTraits<Json>::GetArrayElement(node, i),
                                out[i])) {
            out.resize(i);
            return false;
          }
        }
      } else { //不支持is_list_v的列表回退路径
        if constexpr (requires { out.reserve(std::size_t{}); }) {
          out.reserve(size);
        }
        for (std::size_t i = 0; i < size; ++i) {
          Element element{};
          if (!LoadType<Policy>(JsonTraits<Json>::GetArrayElement(node, i),
                                element)) {
            return false;
          }
          out.push_back(std::move(element));
        }
      }
      return true;
    } else if constexpr (detail::is_map_v<T>) {
      if (!JsonTraits<Json>::IsObject(node)) {
        return false;
      }
      out.clear();
      for (auto it = JsonTraits<Json>::MemberBegin(node);
           it != JsonTraits<Json>::MemberEnd(node); ++it) {
        const auto member = *it;
        using Mapped = T::mapped_type;
        Mapped value{};
        if (!LoadType<Policy>(*member.second, value)) {
          return false;
        }
        out.emplace(std::string(member.first), std::move(value));
      }
      return true;
    } else {
      return Extractor<Json, T>::Extract(node, out);
    }
  }

  template <AccessPolicy Policy, typename T, std::size_t... I>
  void LoadFields(const Json& node, T& out, std::index_sequence<I...>) {
    std::array<const Json*, sizeof...(I)> children{};
    if (JsonTraits<Json>::IsObject(node)) {
      for (auto it = JsonTraits<Json>::MemberBegin(node);
           it != JsonTraits<Json>::MemberEnd(node); ++it) {
        const auto member = *it;
        ((member.first == reflect::FieldName<I, T>() &&
                  children[I] == nullptr
              ? static_cast<void>(children[I] = member.second)
              : void()),
         ...);
      }
    }
    (LoadField<Policy, I>(children[I], out), ...);
  }

  template <AccessPolicy Policy, std::size_t I, typename T>
  void LoadField(const Json* child, T& out) {
    constexpr auto name = reflect::FieldName<I, T>();
    if (!child) {
      if constexpr (std::is_same_v<Policy, Required>) {
        self().error_handler().OnPathResolveError(name);
      }
      return;
    }
    using Member = std::remove_cvref_t<decltype(reflect::GetField<I, T>(out))>;
    auto& member = reflect::GetField<I, T>(out);
    bool ok = false;
    if constexpr (is_large_object_v<Member>) {
      ok = LoadType<Policy>(*child, member);
    } else {
      ok = Extractor<Json, Member>::Extract(*child, member);
    }
    if (!ok) {
      self().error_handler().OnTypeMismatch(name);
    }
  }
};

}  // namespace sc::json

#endif  // SCCOMMON_JSON_ACCESS_MIXIN_H
