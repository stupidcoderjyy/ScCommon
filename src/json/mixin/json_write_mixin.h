//
// Created by jiangyuyun3 on 2026/10/15.
//

#ifndef SCCOMMON_JSON_WRITE_MIXIN_H
#define SCCOMMON_JSON_WRITE_MIXIN_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include "../../reflect/pfr.hpp"
#include "../../stringify/stringify.hpp"
#include "../json_owner.h"
#include "../json_traits.h"
#include "../util/json_detail.h"
#include "../util/json_read_write.h"

namespace sc::json {

namespace detail {

template <typename Json, typename T>
inline constexpr bool self_writable_v =
    std::is_base_of_v<JsonOwnerStorage<Json>, std::remove_cvref_t<T>> ||
    reflect::is_reflectable_v<std::remove_cvref_t<T>> ||
    is_map_v<std::remove_cvref_t<T>>;

template <typename Key>
inline constexpr bool is_string_key_v =
    std::is_convertible_v<const std::remove_cvref_t<Key>&, std::string_view>;

}  // namespace detail

template <typename Derived, typename Json>
class JsonWriteMixin {
 public:
  using Self = Derived;
  using OwnerType = JsonOwnerStorage<Json>;

  template <AccessPolicy Policy = Optional, std::size_t N, typename T>
  void Set(const Parts<N>& path, T&& value) {
    if constexpr (N == 0) {
      if constexpr (detail::self_writable_v<Json, T>) {
        WriteSelf<Policy>(std::forward<T>(value));
      } else {
        PathError<Policy>(path);
      }
    } else {
      Json* parent = nullptr;
      if (self().owner()) [[likely]] {
        if constexpr (N == 1) {
          parent = const_cast<Json*>(self().node());
        } else {
          parent = Parent<Policy, true>(path);
        }
      }
      if (parent) [[likely]] {
        if constexpr (std::is_base_of_v<OwnerType, std::remove_cvref_t<T>>) {
          WriteOwner<Policy>(*self().owner(), *parent, path,
                             std::forward<T>(value));
        } else if (!WriteValue<Policy>(*parent, path[N - 1], value)) {
          TypeError<Policy>(path);
        }
      }
    }
  }

  template <AccessPolicy Policy = Optional, typename T>
  void Set(std::string_view name, T&& value) {
    Set<Policy>(Parts{name}, std::forward<T>(value));
  }

  template <AccessPolicy Policy = Optional, std::size_t N>
  void Remove(const Parts<N>& path) {
    if constexpr (N == 0) {
      PathError<Policy>(path);
    } else if (Json* parent = Parent<Policy, false>(path); parent) {
      if (!JsonTraits<Json>::RemoveChild(*self().owner(), *parent,
                                         path[N - 1])) {
        PathError<Policy>(path);
      }
    }
  }

  template <AccessPolicy Policy = Optional>
  void Remove(std::string_view path) {
    Remove<Policy>(Parts{path});
  }

  template <std::size_t N, AccessPolicy Policy = Optional>
  class Proxy {
   public:
    Proxy(Self& writer, const Parts<N>& path) : writer_(&writer), path_(path) {}

    template <typename T>
    Proxy& operator=(T&& value) {
      if constexpr (N == 1) {
        writer_->template SetKey<Policy>(path_[0], std::forward<T>(value));
      } else {
        writer_->template Set<Policy>(path_, std::forward<T>(value));
      }
      return *this;
    }

   private:
    Self* writer_;
    Parts<N> path_;
  };

  template <AccessPolicy Policy = Optional, std::size_t N>
  Proxy<N, Policy> operator[](const Parts<N>& path) {
    return Proxy<N, Policy>(self(), path);
  }

  template <AccessPolicy Policy = Optional>
  Proxy<1, Policy> operator[](std::string_view name) {
    return Proxy<1, Policy>(self(), Parts{name});
  }

 private:
  Self& self() noexcept { return static_cast<Self&>(*this); }

  template <AccessPolicy Policy, typename T>
#if defined(_MSC_VER)
  __forceinline
#else
  inline
#endif
      void SetKey(std::string_view name, T&& value) {
    auto* owner = self().owner();
    auto* root = const_cast<Json*>(self().node());
    if (!owner || !root) {
      return;
    }
    if constexpr (std::is_base_of_v<OwnerType, std::remove_cvref_t<T>>) {
      Json* child = JsonTraits<Json>::AddChild(*owner, *root, name);
      if (!child || !Transfer(*owner, *child, std::forward<T>(value))) {
        TypeError<Policy>(name);
      }
    } else if (!WriteValue<Policy>(*root, name, value)) {
      TypeError<Policy>(name);
    }
  }

  template <AccessPolicy Policy, bool kCreate, std::size_t N>
  Json* Parent(const Parts<N>& path) {
    auto* owner = self().owner();
    auto* root = const_cast<Json*>(self().node());
    if (!owner || !root) return nullptr;
    if constexpr (N == 1) {
      return root;
    } else {
      Json* parent = detail::ResolvePath<Json, N - 1, kCreate>(
          root, path.template Sub<0, N - 1>(), owner);
      if (!parent) {
        PathError<Policy>(path);
      }
      return parent;
    }
  }

  template <AccessPolicy Policy, std::size_t N>
  void PathError(const Parts<N>& path) {
    if constexpr (std::is_same_v<Policy, Required>) {
      self().error_handler().OnPathResolveError(detail::PathString(path), {});
    }
  }

  template <AccessPolicy Policy, std::size_t N>
  void TypeError(const Parts<N>& path) {
    if constexpr (std::is_same_v<Policy, Required>) {
      self().error_handler().OnTypeMismatch(detail::PathString(path), {});
    }
  }

  template <AccessPolicy Policy>
  void PathError(std::string_view path) {
    if constexpr (std::is_same_v<Policy, Required>) {
      self().error_handler().OnPathResolveError(path, {});
    }
  }

  template <AccessPolicy Policy>
  void TypeError(std::string_view path) {
    if constexpr (std::is_same_v<Policy, Required>) {
      self().error_handler().OnTypeMismatch(path, {});
    }
  }

  template <AccessPolicy Policy, typename T>
  bool WriteFields(Json& target, const T& value) {
    return WriteFieldSequence<Policy>(
        target, value, std::make_index_sequence<reflect::FieldCount<T>()>{});
  }

  template <AccessPolicy Policy, typename T, std::size_t... I>
  bool WriteFieldSequence(Json& target, const T& value,
                          std::index_sequence<I...>) {
    bool ok = true;
    ((ok = ok && WriteValue<Policy>(target, reflect::FieldName<I, T>(),
                                    reflect::GetField<I, T>(value))),
     ...);
    return ok;
  }

  template <AccessPolicy Policy, typename T>
  bool WriteValue(const Json& parent, std::string_view name, const T& value) {
    if constexpr (reflect::is_reflectable_v<T>) {
      Json* child = JsonTraits<Json>::AddChild(*self().owner(), parent, name);
      return child != nullptr && WriteFields<Policy>(*child, value);
    } else if constexpr (detail::is_sequence_v<T>) {
      Json* array = JsonTraits<Json>::AddList(*self().owner(), parent, name);
      if (array == nullptr) {
        return false;
      }
      for (const auto& element : value) {
        if (!WriteElement<Policy>(*array, element)) {
          return false;
        }
      }
      return true;
    } else if constexpr (detail::is_map_v<T>) {
      auto* child = JsonTraits<Json>::AddChild(*self().owner(), parent, name);
      return child && WriteMapEntries<Policy>(*child, value);
    } else if constexpr (std::is_enum_v<T>) {
      if constexpr (sizeof(T) <= sizeof(int)) {
        return JsonTraits<Json>::AddInt(*self().owner(), parent, name,
                                        static_cast<int>(value));
      } else {
        return JsonTraits<Json>::AddInt64(*self().owner(), parent, name,
                                          static_cast<std::int64_t>(value));
      }
    } else if constexpr (detail::is_optional_v<T>) {
      if (!value.has_value()) {
        return JsonTraits<Json>::AddNull(*self().owner(), parent, name) !=
               nullptr;
      }
      return WriteValue<Policy>(parent, name, *value);
    } else {
      return Injector<Json, T>::Inject(*self().owner(), parent, name, value);
    }
  }

  template <AccessPolicy Policy, typename T>
  bool WriteMapEntries(Json& target, const T& value) {
    for (const auto& [key, mapped] : value) {
      if constexpr (detail::is_string_key_v<decltype(key)>) {
        if (!WriteValue<Policy>(target, key, mapped)) {
          return false;
        }
      } else {
        if (!WriteValue<Policy>(target, stringify::ToString(key), mapped)) {
          return false;
        }
      }
    }
    return true;
  }

  template <AccessPolicy Policy, typename T>
  bool WriteElement(Json& array, const T& value) {
    if constexpr (std::is_enum_v<T>) {
      if constexpr (sizeof(T) <= sizeof(int)) {
        return JsonTraits<Json>::Append(*self().owner(), array,
                                        static_cast<int>(value)) != nullptr;
      } else {
        return JsonTraits<Json>::Append(*self().owner(), array,
                                        static_cast<std::int64_t>(value)) !=
               nullptr;
      }
    } else if constexpr (std::is_integral_v<T> &&
                         !std::is_same_v<T, bool> &&
                         std::is_signed_v<T>) {
      return JsonTraits<Json>::Append(*self().owner(), array,
                                      static_cast<std::int64_t>(value)) !=
             nullptr;
    } else if constexpr (std::is_integral_v<T> &&
                         !std::is_same_v<T, bool>) {
      return JsonTraits<Json>::Append(*self().owner(), array,
                                      static_cast<std::uint64_t>(value)) !=
             nullptr;
    } else if constexpr (reflect::is_reflectable_v<T>) {
      Json* child = JsonTraits<Json>::AppendObject(*self().owner(), array);
      return child != nullptr && WriteFields<Policy>(*child, value);
    } else {
      return JsonTraits<Json>::Append(*self().owner(), array, value) != nullptr;
    }
  }

  template <typename T>
  bool Transfer(OwnerType& owner, Json& dst, T&& value) {
    if constexpr (std::is_lvalue_reference_v<T>) {
      return JsonTraits<Json>::Copy(owner, value.json(), dst);
    } else {
      return JsonTraits<Json>::Move(owner, std::move(value.json()), dst);
    }
  }

  void ClearObject(OwnerType& owner, Json& root) {
    std::vector<std::string> keys;
    for (auto it = JsonTraits<Json>::MemberBegin(root);
         it != JsonTraits<Json>::MemberEnd(root); ++it) {
      keys.emplace_back((*it).first);
    }
    for (const auto& key : keys) {
      JsonTraits<Json>::RemoveChild(owner, root, key);
    }
  }

  template <AccessPolicy Policy, std::size_t N, typename T>
  void WriteOwner(OwnerType& owner, Json& parent, const Parts<N>& path,
                  T&& value) {
    Json* child = JsonTraits<Json>::AddChild(owner, parent, path[N - 1]);
    if (!child || !Transfer(owner, *child, std::forward<T>(value))) {
      TypeError<Policy>(path);
    }
  }

  template <AccessPolicy Policy, typename T>
  void WriteSelf(T&& value) {
    OwnerType* owner = self().owner();
    Json* base = const_cast<Json*>(self().node());
    if (!owner || !base) {
      return;
    }
    Json& root = *base;
    using U = std::remove_cvref_t<T>;
    if constexpr (std::is_base_of_v<OwnerType, U>) {
      if (!Transfer(*owner, root, std::forward<T>(value))) {
        PathError<Policy>(std::string_view{});
      }
    } else {
      ClearObject(*owner, root);
      if constexpr (reflect::is_reflectable_v<U>) {
        if (!WriteFields<Policy>(root, value)) {
          TypeError<Policy>(std::string_view{});
        }
      } else if constexpr (detail::is_map_v<U>) {
        if (!WriteMapEntries<Policy>(root, value)) {
          TypeError<Policy>(std::string_view{});
        }
      }
    }
  }
};

}  // namespace sc::json

#endif  // SCCOMMON_JSON_WRITE_MIXIN_H
