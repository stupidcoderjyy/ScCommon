//
// Created by PC on 2026/9/13.
//

#ifndef SCCOMMON_RAPIDJSON_H
#define SCCOMMON_RAPIDJSON_H

#include <rapidjson/document.h>
#include <rapidjson/istreamwrapper.h>
#include <rapidjson/ostreamwrapper.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include <cstddef>
#include <cstring>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include "../json_owner.h"
#include "../json_traits.h"

namespace sc::json {

// rapidjson::Value 本身不持有数据
template <>
struct OwnedJson<rapidjson::Value> {
  using Type = rapidjson::Document;
};

template <>
struct JsonTypeTraits<rapidjson::Value> {
  using Json = rapidjson::Value;

  static bool IsObject(const Json& json) { return json.IsObject(); }
  static bool IsArray(const Json& json) { return json.IsArray(); }
  static bool IsInt(const Json& json) {
    return json.IsInt() ||
           (json.IsUint() &&
            json.GetUint() <=
                static_cast<unsigned int>(std::numeric_limits<int>::max())) ||
           (json.IsInt64() &&
            json.GetInt64() >= std::numeric_limits<int>::min() &&
            json.GetInt64() <= std::numeric_limits<int>::max());
  }
  static bool IsUint(const Json& json) {
    return json.IsUint() || (json.IsInt() && json.GetInt() >= 0) ||
           (json.IsInt64() && json.GetInt64() >= 0 &&
            json.GetInt64() <= static_cast<std::int64_t>(
                                   std::numeric_limits<unsigned int>::max()));
  }
  static bool IsInt64(const Json& json) {
    return json.IsInt() || json.IsUint() || json.IsInt64() ||
           (json.IsUint64() &&
            json.GetUint64() <= static_cast<std::uint64_t>((
                                    std::numeric_limits<std::int64_t>::max)()));
  }
  static bool IsUint64(const Json& json) {
    return json.IsUint() || json.IsUint64() ||
           (json.IsInt() && json.GetInt() >= 0) ||
           (json.IsInt64() && json.GetInt64() >= 0);
  }
  static bool IsDouble(const Json& json) { return json.IsDouble(); }
  static bool IsString(const Json& json) { return json.IsString(); }
  static bool IsBool(const Json& json) { return json.IsBool(); }
  static bool IsNull(const Json& json) { return json.IsNull(); }
};

template <>
struct JsonAccessTraits<rapidjson::Value> {
  using Json = rapidjson::Value;

  static bool GetInt(const Json& json, int& out) {
    if (json.IsInt()) {
      out = json.GetInt();
      return true;
    }
    if (json.IsUint()) {
      const unsigned int v = json.GetUint();
      if (v > static_cast<unsigned int>((std::numeric_limits<int>::max)())) {
        return false;
      }
      out = static_cast<int>(v);
      return true;
    }
    if (json.IsInt64()) {
      const std::int64_t v = json.GetInt64();
      if (v < (std::numeric_limits<int>::min)() ||
          v > (std::numeric_limits<int>::max)()) {
        return false;
      }
      out = static_cast<int>(v);
      return true;
    }
    return false;
  }
  static bool GetUint(const Json& json, unsigned int& out) {
    if (json.IsUint()) {
      out = json.GetUint();
      return true;
    }
    if (json.IsInt()) {
      const int v = json.GetInt();
      if (v < 0) {
        return false;
      }
      out = static_cast<unsigned int>(v);
      return true;
    }
    if (json.IsInt64()) {
      const std::int64_t v = json.GetInt64();
      if (v < 0 || v > static_cast<std::int64_t>(
                           (std::numeric_limits<unsigned int>::max)())) {
        return false;
      }
      out = static_cast<unsigned int>(v);
      return true;
    }
    return false;
  }
  static bool GetInt64(const Json& json, std::int64_t& out) {
    if (json.IsInt()) [[likely]] {
      out = json.GetInt();
      return true;
    }
    if (json.IsInt64()) {
      out = json.GetInt64();
      return true;
    }
    if (json.IsUint()) {
      out = json.GetUint();
      return true;
    }
    if (json.IsUint64()) {
      const std::uint64_t v = json.GetUint64();
      if (v > static_cast<std::uint64_t>(
                  (std::numeric_limits<std::int64_t>::max)())) {
        return false;
      }
      out = static_cast<std::int64_t>(v);
      return true;
    }
    return false;
  }
  static bool GetUint64(const Json& json, std::uint64_t& out) {
    if (json.IsUint64()) {
      out = json.GetUint64();
      return true;
    }
    if (json.IsUint()) {
      out = json.GetUint();
      return true;
    }
    if (json.IsInt()) {
      const int v = json.GetInt();
      if (v < 0) {
        return false;
      }
      out = static_cast<std::uint64_t>(v);
      return true;
    }
    if (json.IsInt64()) {
      const std::int64_t v = json.GetInt64();
      if (v < 0) {
        return false;
      }
      out = static_cast<std::uint64_t>(v);
      return true;
    }
    return false;
  }
  static bool GetDouble(const Json& json, double& out) {
    if (!json.IsNumber()) {
      return false;
    }
    out = json.GetDouble();
    return true;
  }
  static bool GetString(const Json& json, std::string_view& out) {
    if (!json.IsString()) {
      return false;
    }
    out = {json.GetString(), json.GetStringLength()};
    return true;
  }
  static bool GetBool(const Json& json, bool& out) {
    if (!json.IsBool()) {
      return false;
    }
    out = json.GetBool();
    return true;
  }

  static std::uint64_t LoadKeyWord(const char* data) {
    std::uint64_t word = 0;
    std::memcpy(&word, data, sizeof(word));
    return word;
  }

  static bool KeyEqualLong(const char* name,
                                  std::string_view key) {
    const std::size_t size = key.size();
    const char* data = key.data();
    if (size < 8) {
      return std::memcmp(name, data, size) == 0;
    }
    if (size <= 16) {
      return LoadKeyWord(name) == LoadKeyWord(data) &&
             LoadKeyWord(name + size - 8) ==
                 LoadKeyWord(data + size - 8);
    }
    if (size <= 24) {
      return LoadKeyWord(name) == LoadKeyWord(data) &&
             LoadKeyWord(name + 8) == LoadKeyWord(data + 8) &&
             LoadKeyWord(name + size - 8) ==
                 LoadKeyWord(data + size - 8);
    }
    return LoadKeyWord(name) == LoadKeyWord(data) &&
           LoadKeyWord(name + size - 8) ==
               LoadKeyWord(data + size - 8) &&
           std::memcmp(name + 8, data + 8, size - 16) == 0;
  }

  template <bool kKnownObject = false>
#if defined(_MSC_VER)
  __forceinline
#else
  inline
#endif
      static const Json* TryGetChild(const Json& json, std::string_view key) {
    if constexpr (!kKnownObject) {
      if (!json.IsObject()) [[unlikely]] {
        return nullptr;
      }
    }
    const auto begin = json.MemberBegin();
    const auto end = json.MemberEnd();
    if (key.empty()) [[unlikely]] {
      for (auto it = begin; it != end; ++it) {
        if (it->name.GetStringLength() == 0) {
          return &it->value;
        }
      }
      return nullptr;
    }
    const auto c0 = key[0];
    const auto size = key.size();
    for (auto it = begin; it != end; ++it) {
      const auto* s = it->name.GetString();
      if (s[0] != c0 || it->name.GetStringLength() != size) {
        continue;
      }
      if (size == 1) [[unlikely]] return &it->value;
      if (s[1] != key[1]) [[unlikely]]  continue;
      if (size == 2) [[unlikely]]  return &it->value;
      if (s[2] != key[2]) [[unlikely]]  continue;
      if (size == 3) [[unlikely]]  return &it->value;
      if (s[3] != key[3]) [[unlikely]]  continue;
      if (size == 4) [[unlikely]]  return &it->value;
      if (KeyEqualLong(s, key)) return &it->value;
    }
    return nullptr;
  }
  static std::size_t GetArraySize(const Json& json) { return json.Size(); }
  static const Json& GetArrayElement(const Json& json, std::size_t index) {
    return json[static_cast<rapidjson::SizeType>(index)];
  }
  static const Json* NextArrayElement(const Json&, const Json* current,
                                      std::size_t) noexcept {
    return current + 1;
  }
};

template <>
struct JsonOtherTraits<rapidjson::Value> {
  using Json = rapidjson::Value;

  static std::string ToString(const Json& json) {
    rapidjson::StringBuffer buffer;
    rapidjson::Writer writer(buffer);
    json.Accept(writer);
    return buffer.GetString();
  }

  static void ToStream(std::ostream& os, const Json& json) {
    rapidjson::OStreamWrapper wrapper(os);
    rapidjson::Writer writer(wrapper);
    json.Accept(writer);
  }

  // Json迭代器 (C++20)
  struct MemberIterator {
    // 距离类型
    using difference_type = std::ptrdiff_t;
    // 指定迭代器能力
    using iterator_concept = std::forward_iterator_tag;
    // 类型
    using value_type = std::pair<std::string_view, const Json*>;

    value_type operator*() const {
      return {
          std::string_view(it->name.GetString(), it->name.GetStringLength()),
          &it->value};
    }
    MemberIterator& operator++() {
      ++it;
      return *this;
    }
    // 后置自增
    MemberIterator operator++(int) {
      auto copy = *this;
      ++it;
      return copy;
    }
    bool operator==(const MemberIterator& other) const {
      return it == other.it;
    }

    Json::ConstMemberIterator it{};
  };

  static MemberIterator MemberBegin(const Json& json) {
    return {.it = json.MemberBegin()};
  }
  static MemberIterator MemberEnd(const Json& json) {
    return {.it = json.MemberEnd()};
  }

  static rapidjson::Document Create() {
    return rapidjson::Document(rapidjson::kObjectType);
  }
};

template <>
struct JsonWriteTraits<rapidjson::Value> {
  using Json = rapidjson::Value;

  static Json* AddChild(JsonOwnerStorage<Json>& owner, const Json& parent,
                        std::string_view name) noexcept {
    return AddValue(owner, parent, name, [](Json& node) { node.SetObject(); });
  }

  static bool RemoveChild(JsonOwnerStorage<Json>&, Json& parent,
                          std::string_view name) noexcept {
    if (!parent.IsObject()) {
      return false;
    }
    const Json key(rapidjson::StringRef(
        name.data(), static_cast<rapidjson::SizeType>(name.size())));
    const auto it = parent.FindMember(key);
    if (it == parent.MemberEnd()) {
      return false;
    }
    parent.RemoveMember(it);
    return true;
  }

  static bool Copy(JsonOwnerStorage<Json>& owner, const Json& src,
                   Json& dst) noexcept {
    try {
      dst.CopyFrom(src, owner.GetAllocator());
      return true;
    } catch (...) {
      return false;
    }
  }

  static bool Move(JsonOwnerStorage<Json>& owner, Json&& src,
                   Json& dst) noexcept {
    return Copy(owner, src, dst);
  }

  static void EmptyArray(JsonOwnerStorage<Json>&, Json& node) noexcept {
    node.SetArray();
  }

  static void EmptyObject(JsonOwnerStorage<Json>&, Json& node) noexcept {
    node.SetObject();
  }

  static Json* AddInt(JsonOwnerStorage<Json>& owner, const Json& parent,
                      std::string_view name, int value) noexcept {
    return AddValue(owner, parent, name,
                    [value](Json& node) noexcept { node.SetInt(value); });
  }
  static Json* AddUint(JsonOwnerStorage<Json>& owner, const Json& parent,
                       std::string_view name, unsigned int value) noexcept {
    return AddValue(owner, parent, name,
                    [value](Json& node) noexcept { node.SetUint(value); });
  }
  static Json* AddInt64(JsonOwnerStorage<Json>& owner, const Json& parent,
                        std::string_view name, std::int64_t value) noexcept {
    return AddValue(owner, parent, name,
                    [value](Json& node) noexcept { node.SetInt64(value); });
  }
  static Json* AddUint64(JsonOwnerStorage<Json>& owner, const Json& parent,
                         std::string_view name, std::uint64_t value) noexcept {
    return AddValue(owner, parent, name,
                    [value](Json& node) noexcept { node.SetUint64(value); });
  }
  static Json* AddDouble(JsonOwnerStorage<Json>& owner, const Json& parent,
                         std::string_view name, double value) noexcept {
    return AddValue(owner, parent, name,
                    [value](Json& node) noexcept { node.SetDouble(value); });
  }
  static Json* AddBool(JsonOwnerStorage<Json>& owner, const Json& parent,
                       std::string_view name, bool value) noexcept {
    return AddValue(owner, parent, name,
                    [value](Json& node) noexcept { node.SetBool(value); });
  }
  static Json* AddNull(JsonOwnerStorage<Json>& owner, const Json& parent,
                       std::string_view name) noexcept {
    return AddValue(owner, parent, name,
                    [](Json& node) noexcept { node.SetNull(); });
  }
  static Json* AddString(JsonOwnerStorage<Json>& owner, const Json& parent,
                         std::string_view name,
                         std::string_view value) noexcept {
    auto& allocator = owner.GetAllocator();
    return AddValue(owner, parent, name, [&allocator, value](Json& node) {
      node.SetString(value.data(),
                     static_cast<rapidjson::SizeType>(value.size()), allocator);
    });
  }

  static Json* AddList(JsonOwnerStorage<Json>& owner, const Json& parent,
                       std::string_view name) noexcept {
    return AddValue(owner, parent, name, [](Json& node) { node.SetArray(); });
  }

  template <typename T>
  static Json* Append(JsonOwnerStorage<Json>& owner, Json& array,
                      const T& value) noexcept {
    try {
      if constexpr (std::is_same_v<T, int> || std::is_same_v<T, unsigned int> ||
                    std::is_same_v<T, std::int64_t> ||
                    std::is_same_v<T, std::uint64_t> ||
                    std::is_same_v<T, double> || std::is_same_v<T, bool>) {
        array.PushBack(value, owner.GetAllocator());
        return &array[array.Size() - 1];
      } else {
        return nullptr;
      }
    } catch (...) {
      return nullptr;
    }
  }

  static Json* AppendObject(JsonOwnerStorage<Json>& owner,
                            Json& array) noexcept {
    try {
      rapidjson::Value child(rapidjson::kObjectType);
      array.PushBack(child, owner.GetAllocator());
      return &array[array.Size() - 1];
    } catch (...) {
      return nullptr;
    }
  }

 private:
  template <typename Setter>
#if defined(_MSC_VER)
  __forceinline
#else
  inline
#endif
  static Json* AddValue(JsonOwnerStorage<Json>& owner, const Json& parent,
                        std::string_view name, Setter setter) noexcept {
    if (!parent.IsObject()) [[unlikely]] {
      return nullptr;
    }
    auto& node = const_cast<Json&>(parent);
    if (const Json* found =
            JsonAccessTraits<Json>::template TryGetChild<true>(parent,
                                                               name))
        [[likely]] {
      auto* value = const_cast<Json*>(found);
      if constexpr (noexcept(setter(*value))) {
        setter(*value);
        return value;
      } else {
        try {
          setter(*value);
          return value;
        } catch (...) {
          return nullptr;
        }
      }
    }
    try {
      Json child;
      setter(child);
      node.AddMember(
          rapidjson::StringRef(name.data(),
                               static_cast<rapidjson::SizeType>(name.size())),
          child, owner.GetAllocator());
      return &(--node.MemberEnd())->value;
    } catch (...) {
      return nullptr;
    }
  }
};

template <JsonErrorHandler E>
struct JsonParseTraits<rapidjson::Value, E> {
  static bool Parse(std::string_view text, rapidjson::Document& out,
                    E& handler) {
    out.Parse<rapidjson::kParseDefaultFlags, rapidjson::UTF8<>>(text.data(),
                                                                text.size());
    if (out.HasParseError()) {
      handler.OnJsonParseError("rapidjson parse error at offset " +
                               std::to_string(out.GetErrorOffset()));
      return false;
    }
    return true;
  }

  static bool Parse(std::istream& is, rapidjson::Document& out, E& handler) {
    rapidjson::IStreamWrapper wrapper(is);
    out.ParseStream(wrapper);
    if (out.HasParseError()) {
      handler.OnJsonParseError("rapidjson parse error at offset " +
                               std::to_string(out.GetErrorOffset()));
      return false;
    }
    return true;
  }
};

}  // namespace sc::json

#endif  // SCCOMMON_RAPIDJSON_H
