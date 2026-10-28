//
// Created by jiangyuyun3 on 2026/9/14.
//

#ifndef SCCOMMON_JSON_ACCESS_MIXIN_H
#define SCCOMMON_JSON_ACCESS_MIXIN_H

#include <array>
#include <cstddef>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

#include "../../reflect/pfr.hpp"
#include "../util/json_detail.h"
#include "../util/json_error.h"
#include "../util/json_read_write.h"

namespace sc::json {

template <typename Derived, typename Json>
class JsonAccessMixin {
 public:
  template <typename T, AccessPolicy Policy = Optional, std::size_t N>
  void Put(const Parts<N>& path, T& out) {
    const Json* target;
    const Json* base = self().node();
    if constexpr (N == 0) {
      static_assert(detail::is_self_accessible_v<T>,
                    "detail::is_self_accessible_v");
      target = base;
    } else if constexpr (N == 1) {
      target = base && !path[0].empty() && path[0].front() != '['
                   ? JsonTraits<Json>::TryGetChild(*base, path[0])
                   : detail::Step<Json>(base, path[0]);
    } else {
      target = detail::ResolvePath<Json, N>(base, path);
    }
    if (!target) {
      if constexpr (std::is_same_v<Policy, Required>)
        self().error_handler().OnPathResolveError(detail::PathString(path),
                                                  "Put");
      return;
    }
    if (!LoadType<Policy, T>(*target, out)) {
      if constexpr (std::is_same_v<Policy, Required>)
        self().error_handler().OnTypeMismatch(detail::PathString(path), "Put");
    }
  }

  template <typename T, AccessPolicy Policy = Optional>
  void Put(std::string_view name, T& out) {
    Put<T, Policy>(Parts{name}, out);
  }

  template <typename T, std::size_t N>
  void PutF(const Parts<N>& path, T& out) {
    Put<T, Required>(path, out);
  }

  template <typename T>
  void PutF(std::string_view name, T& out) {
    Put<T, Required>(name, out);
  }

  template <typename T, AccessPolicy Policy = Optional, std::size_t N>
  [[nodiscard]] T Get(const Parts<N>& path) {
    T val{};
    Put<T, Policy>(path, val);
    return val;
  }

  template <typename T, std::size_t N>
  [[nodiscard]] T GetF(const Parts<N>& path) {
    return Get<T, Required>(path);
  }

  template <typename T, AccessPolicy Policy = Optional>
  [[nodiscard]] T Get(std::string_view name) {
    return Get<T, Policy>(Parts{name});
  }

  template <typename T>
  [[nodiscard]] T GetF(std::string_view name) {
    return Get<T, Required>(name);
  }

 private:
  Derived& self() noexcept { return static_cast<Derived&>(*this); }

  template <AccessPolicy Policy, typename T>
  bool LoadType(const Json& node, T& out) {
    if constexpr (reflect::is_reflectable_v<T>) {
      LoadFields<Policy>(node, out,
                         std::make_index_sequence<reflect::FieldCount<T>()>{});
      return true;
    } else if constexpr (detail::is_sequence_v<T>) {
      if (!JsonTraits<Json>::IsArray(node)) [[unlikely]] {
        return false;
      }
      const std::size_t size = JsonTraits<Json>::GetArraySize(node);
      out.clear();
      using E = T::value_type;
      if constexpr (detail::is_list_v<T>) {  // 快速路径
        out.resize(size);
        const Json* json_element =
            size == 0 ? nullptr : &JsonTraits<Json>::GetArrayElement(node, 0);
        for (std::size_t i = 0; i < size; ++i) {
          if (!LoadType<Policy>(*json_element, out[i])) [[unlikely]] {
            // 遇到不匹配的类型直接终止
            out.resize(i);
            return false;
          }
          json_element = JsonTraits<Json>::NextArrayElement(
              node, json_element, i + 1);
        }
      } else {  // 不支持is_list_v的列表回退路径
        if constexpr (requires { out.reserve(std::size_t{}); }) {
          out.reserve(size);
        }
        const Json* json_element =
            size == 0 ? nullptr : &JsonTraits<Json>::GetArrayElement(node, 0);
        for (std::size_t i = 0; i < size; ++i) {
          E element{};
          if (!LoadType<Policy>(*json_element, element)) {
            // 遇到不匹配的类型直接终止
            return false;
          }
          out.push_back(std::move(element));
          json_element = JsonTraits<Json>::NextArrayElement(
              node, json_element, i + 1);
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
        const auto alias = reflect::detail::AliasFieldName<T>(member.first);
        (((member.first == reflect::FieldName<I, T>() ||
           alias == reflect::FieldName<I, T>()) &&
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
        self().error_handler().OnPathResolveError(name, "LoadField");
      }
      return;
    }
    if (!LoadType<Policy>(*child, reflect::GetField<I, T>(out))) {
      self().error_handler().OnTypeMismatch(name, "LoadField");
    }
  }
};

}  // namespace sc::json

#endif  // SCCOMMON_JSON_ACCESS_MIXIN_H
