//
// Created by jiangyuyun3 on 2026/11/18.
//

#pragma once
#include "../../reflect/field_access.h"
#include "../detail/error.h"
#include "../policy.h"
#include "../type_traits.h"
#include "reflect/enum_access.h"

namespace sc::json {

template <typename Derived, typename J, JsonPolicy... P0>
class JsonAccessMixin {
 public:
  using AccessTraits = JsonAccessTraits<J>;
  using TypeTraits = JsonTypeTraits<J>;
  using Policies = Policies<P0...>;

  template <JsonPolicy... P, typename T, size_t N>
  void Put(const Parts<N>& path, T& out) {
    if (auto* node = detail::Resolve(Node(), path)) [[likely]] {
      if constexpr (sizeof...(P) != 0) {
        PutType<P...>(path, node, out);
      } else {
        PutType<P0...>(path, node, out);
      }
    } else if constexpr (!common::is_optional_v<T>) {
      detail::OnPathResolveError<P...>(self(), path);
    }
  }

  template <typename T, JsonPolicy... P, size_t N>
  [[nodiscard]] T Get(const Parts<N>& path) {
    T val{};
    Put<P...>(path, val);
    return val;
  }

 private:
  Derived* self() noexcept { return static_cast<Derived*>(this); }

  const J* Node() const noexcept {
    return static_cast<const Derived*>(this)->node();
  }

  template <JsonPolicy... P, typename T, size_t N>
  void PutType(const Parts<N>& path, const J* node, T& out) {
    // node不能为空
    if constexpr (common::is_seq_v<T> && !common::is_char_sequence_v<T>) {
      PutSeq<P...>(path, node, out);
    } else if constexpr (common::is_map_v<T>) {
      PutMap<P...>(path, node, out);
    } else if constexpr (reflect::is_reflectable_v<T>) {
      PutAggregate<P...>(path, node, out);
    } else if constexpr (std::is_enum_v<T>) {
      PutEnum<P...>(path, node, out);
    } else if constexpr (common::is_optional_v<T>) {
      PutOptional<P...>(path, node, out);
    } else if constexpr (common::is_tuple_like_v<T>) {
      PutTuple<P...>(path, node, out);
    } else if constexpr (is_json_type_v<T>) {
      // 使用JsonAccessTraits
      out = AccessTraits::template Get<JsonAccessTypeMap::GetK<T>>(*node);
    } else if constexpr (common::is_char_sequence_v<T>) {
      // std::string 特殊处理
      out = AccessTraits::template Get<String>(*node);
    } else {
      static_assert(false, "sc::json: unimplemented type");
    }
  }

#define PUT_SEQ_ELEMENT()                                                 \
  {                                                                       \
    PutType<P...>(path, AccessTraits::GetArrayElement(node, i++), *it++); \
  }

  template <JsonPolicy... P, typename T, size_t N>
    requires(common::is_seq_v<T>)
  void PutSeq(const Parts<N>& path, const J* node, T& out) {
    if (!TypeTraits::template Is<Array>(*node)) [[unlikely]] {
      detail::OnTypeMismatchError<P...>(this, path);
      return;
    }
    size_t size = AccessTraits::GetArraySize(node);
    if constexpr (is_resizable_seq_v<T>) {
      out.resize(size);
    } else {  // 不可变长容器
      size = std::min(size, out.size());
    }
    size_t i{};
    auto it = out.begin();
    while (i + 8 <= size) [[likely]] {
      PUT_SEQ_ELEMENT();
      PUT_SEQ_ELEMENT();
      PUT_SEQ_ELEMENT();
      PUT_SEQ_ELEMENT();
      PUT_SEQ_ELEMENT();
      PUT_SEQ_ELEMENT();
      PUT_SEQ_ELEMENT();
      PUT_SEQ_ELEMENT();
    }
    while (i < size) [[likely]] {
      PUT_SEQ_ELEMENT();
    }
  }

#undef PUT_SEQ_ELEMENT

  template <JsonPolicy... P, typename T, size_t N>
    requires common::is_map_v<T>
  void PutMap(const Parts<N>& path, const J* node, T& out) {
    if (!TypeTraits::template Is<Object>(*node)) [[unlikely]] {
      detail::OnTypeMismatchError<P...>(this, path);
      return;
    }
    using K = T::key_type;
    using M = T::mapped_type;
    static_assert(common::is_char_sequence_v<K>,
                  "sc::json PutMap: key type must be string");
    auto end = AccessTraits::MemberEnd(node);
    for (auto it = AccessTraits::MemberBegin(node); it != end; ++it) {
      auto pair = *it;
      M val;
      PutType<P...>(path, pair.second, val);
      if constexpr (common::is_c_string_v<K>) {
        out.emplace(pair.first.data(), std::move(val));
      } else {
        out.emplace(pair.first, std::move(val));
      }
    }
  }

  template <JsonPolicy... P, typename T, size_t N>
    requires reflect::is_reflectable_v<T>
  void PutAggregate(const Parts<N>& path, const J* node, T& out) {
    if (!TypeTraits::template Is<Object>(*node)) [[unlikely]] {
      detail::OnTypeMismatchError<P...>(this, path);
      return;
    }
    reflect::ForEachField(out, [&]<size_t I, typename E>(auto name, E& ref) {
      if constexpr (constexpr auto kInfo = reflect::detail::FieldInfoAt<T, I>();
                    Policies::template Contains<FieldByAlias, P...>() &&
                    !kInfo.alias.empty()) {
        name = kInfo.alias;
      }
      auto* child = AccessTraits::GetChild(node, name);
      if (!child) [[unlikely]] {
        detail::OnPathResolveError<P...>(
            this, path, std::format(N == 0 ? "{}" : ".{}", name));
        return;
      }
      PutType<P...>(path, child, ref);
    });
  }

  template <JsonPolicy... P, typename T, size_t N>
    requires std::is_enum_v<T>
  void PutEnum(const Parts<N>& path, const J* node, T& out) {
    if constexpr (TypeList<P...>::template Contains<EnumByName>()) {
      if (!TypeTraits::template Is<String>(*node)) [[unlikely]] {
        detail::OnTypeMismatchError<P...>(this, path);
        return;
      }
      if (const auto name = AccessTraits::template Get<String>(*node);
          !reflect::EnumNameToValue<T>(name, out)) {
        detail::OnEnumFieldNotFoundError<P...>(path, name);
      }
    } else {
      if (!TypeTraits::template Is<Int>(*node)) [[unlikely]] {
        detail::OnTypeMismatchError<P...>(this, path);
        return;
      }
      out = reflect::detail::CastEnumValue<T>(
          AccessTraits::template Get<Int>(*node));
    }
  }

  template <JsonPolicy... P, typename T, size_t N>
    requires common::is_optional_v<T>
  void PutOptional(const Parts<N>& path, const J* node, T& out) {
    using E = T::value_type;
    static_assert(!common::is_optional_v<E>,
                  "sc::json: nested optional is forbidden");
    E val;
    PutType<P...>(path, node, val);
    out.emplace(val);
  }

  template <JsonPolicy... P, typename T, size_t N>
    requires common::is_tuple_like_v<T>
  void PutTuple(const Parts<N>& path, const J* node, T& out) {
    if (!TypeTraits::template Is<Array>(*node)) [[unlikely]] {
      detail::OnTypeMismatchError<P...>(this, path);
      return;
    }
    constexpr auto kTupleSize = std::tuple_size_v<T>;
    IndexList<kTupleSize>::ForEach([&]<size_t I> {
      auto* child = AccessTraits::GetArrayElement(node, I);
      if (!child) [[unlikely]] {
        detail::OnPathResolveError<P...>(this, path, std::format("[{}]", I));
      }
      PutType<P...>(path, child, std::get<I>(out));
    });
  }
};

}  // namespace sc::json
