//
// Created by jiangyuyun3 on 2026/11/18.
//

#pragma once
#include "../json_traits.h"
#include "../path.h"
#include "../policy.h"
#include "../type_traits.h"
#include "stringify/stringify.h"

namespace sc::json {

template <typename Derived, typename J, JsonPolicy... P0>
class JsonWriteMixin {
 public:
  using OJ = OwnedJson<J>::Type;
  using Policies = Policies<P0...>;
  using Traits = JsonTraits<J>;

  template <JsonPolicy... P, typename T, size_t N>
  void Write(const Parts<N>& path, T&& value) {
    using U = std::remove_cvref_t<T>;
    static_assert(N > 0 || is_self_writable_v<U>, "T is not self-writable");
    if (!self()->node()) [[unlikely]] {
      detail::OnPathResolveError<P...>(self(), path);
      return;
    }
    auto* node = self()->node();
    if constexpr (is_self_writable_v<U>) {
      if constexpr (N > 0) {
        node = detail::MakePath(self()->owner().json(), node, path);
      }
      if (!node) [[unlikely]] {
        detail::OnPathResolveError<P...>(self(), path);
        return;
      }
      if constexpr (sizeof...(P) == 0) {
        WriteSelf<P0...>(node, std::forward<T>(value));
      } else {
        WriteSelf<P...>(node, std::forward<T>(value));
      }
    } else {
      if constexpr (N > 1) {
        node = detail::MakePath<true>(self()->owner().json(), node, path);
        if (!node) [[unlikely]] {
          detail::OnPathResolveError<P...>(self(), path);
          return;
        }
      }
      if constexpr (sizeof...(P) == 0) {
        WriteChild<P0...>(node, path.parts[N - 1], std::forward<T>(value));
      } else {
        WriteChild<P...>(node, path.parts[N - 1], std::forward<T>(value));
      }
    }
  }

  template <size_t N, JsonPolicy... P>
  class Proxy {
   public:
    Proxy(Derived* writer, const Parts<N>& path)
        : writer_(writer), path_(path) {}

    template <typename T>
    Proxy& operator=(T&& value) {
      writer_->template Write<P...>(path_, std::forward<T>(value));
      return *this;
    }

   private:
    Derived* writer_;
    const Parts<N>& path_;
  };

  template <JsonPolicy... P, std::size_t N>
  Proxy<N, P...> operator[](const Parts<N>& path) {
    return {self(), path};
  }

 private:
  template <JsonPolicy... P, typename T>
  void WriteChild(J* parent, std::string_view key, T&& value) {
    using U = std::remove_cvref_t<T>;
    if constexpr (JsonAccessTypeMap::VTypes::Contains<U>()) {
      using K = JsonAccessTypeMap::GetK<U>;
      Traits::template Add<K>(self()->owner().json(), *parent, key, value);
    } else if constexpr (is_string_view_convertible_v<U>) {
      Traits::template Add<String>(self()->owner().json(), *parent, key,
                                   std::string_view(value));
    } else if constexpr (common::is_seq_v<U>) {
      WriteSeq(parent, key, std::forward<T>(value));
    } else if constexpr (common::is_map_v<U>) {
      auto* obj = Traits::AddChild(self()->owner().json(), *parent, key);
      WriteMap(obj, std::forward<T>(value));
    } else if constexpr (reflect::is_reflectable_v<U>) {
      auto* obj = Traits::AddChild(self()->owner().json(), *parent, key);
      WriteAggregate<P...>(obj, std::forward<T>(value));
    } else if constexpr (std::is_enum_v<U>) {
      if constexpr (Policies::template Contains<EnumByName, P...>()) {
        std::string_view name;
        reflect::EnumValueToName(value, name);
        Traits::template Add<String>(self()->owner().json(), *parent, key,
                                     name);
      } else {
        Traits::template Add<Int>(self()->owner().json(), *parent, key,
                                  static_cast<int>(value));
      }
    } else if constexpr (common::is_optional_v<U>) {
      if (value) {
        WriteChild<P...>(parent, key, *value);
        return;
      }
      if constexpr (Policies::template Contains<NullOnNoValue, P...>()) {
        Traits::AddNull(self()->owner().json(), *parent, key);
      }
    } else if constexpr (common::is_tuple_like_v<U>) {
      WriteTuple(parent, key, std::forward<T>(value));
    } else {
      static_assert(false, "sc::json: unknown T in WriteChild");
    }
  }

  template <JsonPolicy... P, typename T>
  void WriteSelf(J* node, T&& value) {
    using U = std::remove_cvref_t<T>;
    if constexpr (JsonAccessTypeMap::VTypes::Contains<U>()) {
      using K = JsonAccessTypeMap::GetK<U>;
      Traits::template WriteNode<K>(self()->owner().json(), *node, value);
    } else if constexpr (is_string_view_convertible_v<U>) {
      Traits::template WriteNode<String>(self()->owner().json(), *node,
                                         std::string_view{value});
    } else if constexpr (is_json_owner_v<U>) {
      WriteOwner(node, std::forward<T>(value));
    } else if constexpr (common::is_map_v<U>) {
      WriteMap(node, std::forward<T>(value));
    } else if constexpr (reflect::is_reflectable_v<U>) {
      WriteAggregate<P...>(node, std::forward<T>(value));
    } else {
      static_assert(false, "unknown T in WriteSelf");
    }
  }

  template <typename T>
  void WriteOwner(J* node, T&& owner) {
    if constexpr (std::is_lvalue_reference_v<T>) {
      Traits::Copy(self()->owner().json(), owner.json(), *node);
    } else {
      Traits::Move(self()->owner().json(), std::move(owner.json()), *node);
    }
  }

#define WRITE_SEQ_ELEMENT()                 \
  {                                         \
    AppendArrayElement<P...>(array, *it++); \
  }

  template <JsonPolicy... P, typename T>
  void WriteSeq(J* parent, std::string_view key, T&& value) {
    auto& oj = self()->owner().json();
    auto* array = Traits::AddArray(oj, *parent, key);
    size_t size = std::ranges::size(value);
    auto it = std::ranges::begin(value);
    while (size >= 8) [[likely]] {
      WRITE_SEQ_ELEMENT();
      WRITE_SEQ_ELEMENT();
      WRITE_SEQ_ELEMENT();
      WRITE_SEQ_ELEMENT();
      WRITE_SEQ_ELEMENT();
      WRITE_SEQ_ELEMENT();
      WRITE_SEQ_ELEMENT();
      WRITE_SEQ_ELEMENT();
      size -= 8;
    }
    while (size > 0) [[likely]] {
      WRITE_SEQ_ELEMENT();
      --size;
    }
  }

#undef WRITE_SEQ_ELEMENT

  template <typename T>
  void WriteMap(J* node, T&& value) {
    using U = std::remove_cvref_t<T>;
    using K = U::key_type;
    for (const auto& [k, v] : value) {
      if constexpr (is_string_view_convertible_v<K>) {
        WriteChild(node, k, v);
      } else {
        WriteChild(node, stringify::ToString(k), v);
      }
    }
  }

  template <JsonPolicy... P, typename T>
  void WriteAggregate(J* node, T&& value) {
    reflect::ForEachField(value, [&]<size_t I, typename E>(auto, E& ref) {
      if constexpr (constexpr auto kInfo = reflect::detail::FieldInfoAt<T, I>();
                    Policies::template Contains<FieldByAlias, P...>() &&
                    !kInfo.alias.empty()) {
        WriteChild(node, kInfo.alias, ref);
      } else {
        WriteChild(node, kInfo.name, ref);
      }
    });
  }

  template <JsonPolicy... P, typename T>
  void WriteTuple(J* parent, std::string_view key, T&& value) {
    using U = std::remove_cvref_t<T>;
    auto& oj = self()->owner().json();
    auto* array = Traits::AddArray(oj, *parent, key);
    constexpr auto kTupleSize = std::tuple_size_v<U>;
    IndexList<kTupleSize>::ForEach(
        [&]<size_t I> { AppendArrayElement<P...>(array, std::get<I>(value)); });
  }

  template <JsonPolicy... P, typename T>
  void AppendArrayElement(J* array, T&& value) {
    auto& oj = self()->owner().json();
    using U = std::remove_cvref_t<T>;
    if constexpr (is_json_type_v<U>) {
      Traits::template Append<JsonAccessTypeMap::GetK<U>>(oj, *array, value);
    } else {
      WriteSelf<P...>(Traits::AppendObject(oj, *array), value);
    }
  }

  Derived* self() noexcept { return static_cast<Derived*>(this); }
};

}  // namespace sc::json
