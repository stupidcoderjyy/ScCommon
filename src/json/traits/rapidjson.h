//
// Created by PC on 2026/9/13.
//

#pragma once

#include <rapidjson/document.h>
#include <rapidjson/istreamwrapper.h>
#include <rapidjson/ostreamwrapper.h>
#include <rapidjson/prettywriter.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include <cstdint>
#include <cstring>
#include <istream>
#include <iterator>
#include <limits>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include "../json_traits.h"

namespace sc::json {

template <>
struct OwnedJson<rapidjson::Value> {
  using Type = rapidjson::Document;
};

template <>
struct JsonTypeTraits<rapidjson::Value> {
  using Json = rapidjson::Value;

  template <JsonType T>
  static bool Is(const Json& json) noexcept {
    if constexpr (std::is_same_v<T, Object>) {
      return json.IsObject();
    } else if constexpr (std::is_same_v<T, Array>) {
      return json.IsArray();
    } else if constexpr (std::is_same_v<T, Int>) {
      return json.IsInt();
    } else if constexpr (std::is_same_v<T, Uint>) {
      return json.IsUint();
    } else if constexpr (std::is_same_v<T, Int64>) {
      return json.IsInt64();
    } else if constexpr (std::is_same_v<T, Uint64>) {
      return json.IsUint64();
    } else if constexpr (std::is_same_v<T, Double>) {
      return json.IsNumber();
    } else if constexpr (std::is_same_v<T, String>) {
      return json.IsString();
    } else if constexpr (std::is_same_v<T, Bool>) {
      return json.IsBool();
    } else if constexpr (std::is_same_v<T, Null>) {
      return json.IsNull();
    } else {
      return false;
    }
  }
};

template <>
struct JsonAccessTraits<rapidjson::Value> {
  using Json = rapidjson::Value;

  template <JsonType T>
    requires(!TypeList<Object, Array, Null>::Contains<T>())
  static auto Get(const Json& json) noexcept -> JsonAccessTypeMap::GetV<T> {
    if constexpr (std::is_same_v<T, Int>) {
      return json.GetInt();
    } else if constexpr (std::is_same_v<T, Uint>) {
      return json.GetUint();
    } else if constexpr (std::is_same_v<T, Int64>) {
      return json.GetInt64();
    } else if constexpr (std::is_same_v<T, Uint64>) {
      return json.GetUint64();
    } else if constexpr (std::is_same_v<T, Double>) {
      return json.GetDouble();
    } else if constexpr (std::is_same_v<T, String>) {
      return {json.GetString(), json.GetStringLength()};
    } else if constexpr (std::is_same_v<T, Bool>) {
      return json.GetBool();
    } else {
      static_assert(false, "JsonAccessTraits::Get");
      return {};
    }
  }

  static const Json* GetArrayElement(const Json* json, size_t i) noexcept {
    return &(*json)[static_cast<rapidjson::SizeType>(i)];
  }

  static size_t GetArraySize(const Json* json) noexcept { return json->Size(); }

  static const Json* GetChild(const Json* json, std::string_view key) noexcept {
    for (auto it = json->MemberBegin(); it != json->MemberEnd(); ++it) {
      if (it->name.GetStringLength() == key.size() &&
          std::memcmp(it->name.GetString(), key.data(), key.size()) == 0) {
        return &it->value;
      }
    }
    return nullptr;
  }

  struct MemberIterator {
    using difference_type = std::ptrdiff_t;
    using value_type = std::pair<std::string_view, const Json*>;
    using iterator_concept = std::forward_iterator_tag;

    value_type operator*() const {
      return {
          std::string_view(it->name.GetString(), it->name.GetStringLength()),
          &it->value};
    }

    MemberIterator& operator++() {
      ++it;
      return *this;
    }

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

  static MemberIterator MemberBegin(const Json* json) noexcept {
    return {json->MemberBegin()};
  }

  static MemberIterator MemberEnd(const Json* json) noexcept {
    return {json->MemberEnd()};
  }
};

template <>
struct JsonOwnerTraits<rapidjson::Value> {
  using Json = rapidjson::Value;
  using OJ = OwnedJson<Json>::Type;

  template <bool kMuteError = false>
  static bool Parse(std::string_view text, OJ& out) {
    out.Parse(text.data(), text.size());
    if (out.HasParseError()) {
      if constexpr (!kMuteError) {
        throw std::runtime_error("Failed to parse json from string");
      }
      return false;
    }
    return true;
  }

  template <bool kMuteError = false>
  static bool Parse(std::istream& input, OJ& out) {
    rapidjson::IStreamWrapper wrapper(input);
    out.ParseStream(wrapper);
    if (out.HasParseError()) {
      if constexpr (!kMuteError) {
        throw std::runtime_error("Failed to parse json from stream");
      }
      return false;
    }
    return true;
  }

  static OJ Create() { return OJ(rapidjson::kObjectType); }

  template <bool kPrintFormatted = false>
  static std::string ToString(const OJ& json) {
    rapidjson::StringBuffer buffer;
    using Writer =
        std::conditional_t<kPrintFormatted,
                           rapidjson::PrettyWriter<rapidjson::StringBuffer>,
                           rapidjson::Writer<rapidjson::StringBuffer>>;
    Writer writer(buffer);
    json.Accept(writer);
    return buffer.GetString();
  }

  template <bool kPrintFormatted = false>
  static void ToStream(const OJ& json, std::ostream& os) {
    rapidjson::OStreamWrapper wrapper(os);
    using Writer =
        std::conditional_t<kPrintFormatted,
                           rapidjson::PrettyWriter<rapidjson::OStreamWrapper>,
                           rapidjson::Writer<rapidjson::OStreamWrapper>>;
    Writer writer(wrapper);
    json.Accept(writer);
  }
};

template <>
struct JsonWriteTraits<rapidjson::Value> {
  using Json = rapidjson::Value;
  using OJ = OwnedJson<Json>::Type;

  template <JsonType T>
    requires(!TypeList<Object, Null>::Contains<T>())
  static void Add(OJ& owner, Json& parent, std::string_view key,
                  const JsonAccessTypeMap::GetV<T>& value) noexcept {
    Json* node = FindOrCreate(owner, parent, key);
    WriteNode<T>(owner, *node, value);
  }

  static void AddNull(OJ& owner, Json& parent, std::string_view key) noexcept {
    Json* node = FindOrCreate(owner, parent, key);
    node->SetNull();
  }

  static Json* AddChild(OJ& owner, Json& parent,
                        std::string_view key) noexcept {
    Json* node = FindOrCreate(owner, parent, key);
    node->SetObject();
    return node;
  }

  static void RemoveChild(Json& parent, std::string_view key) noexcept {
    for (auto it = parent.MemberBegin(); it != parent.MemberEnd(); ++it) {
      if (it->name.GetStringLength() == key.size() &&
          std::memcmp(it->name.GetString(), key.data(), key.size()) == 0) {
        parent.RemoveMember(it);
        return;
      }
    }
  }

  static Json* AddArray(OJ& owner, Json& parent,
                        std::string_view key) noexcept {
    Json* node = FindOrCreate(owner, parent, key);
    node->SetArray();
    return node;
  }

  static void Copy(OJ& owner, const Json& src, Json& dst) noexcept {
    dst.CopyFrom(src, owner.GetAllocator());
  }

  static void Move(OJ& owner, Json&& src, Json& dst) noexcept {
    dst.CopyFrom(src, owner.GetAllocator());
  }

  template <JsonType T>
    requires(!TypeList<Object, Null>::Contains<T>())
  static void Append(OJ& owner, Json& array,
                     const JsonAccessTypeMap::GetV<T>& value) noexcept {
    Json element;
    WriteNode<T>(owner, element, value);
    array.PushBack(element, owner.GetAllocator());
  }

  static Json* AppendObject(OJ& owner, Json& array) noexcept {
    Json child(rapidjson::kObjectType);
    array.PushBack(child, owner.GetAllocator());
    return &array[array.Size() - 1];
  }

  template <JsonType T>
    requires(!TypeList<Object, Null>::Contains<T>())
  static void WriteNode(OJ& owner, Json& node,
                        const JsonAccessTypeMap::GetV<T>& value) noexcept {
    if constexpr (std::is_same_v<T, Int>) {
      node.SetInt(value);
    } else if constexpr (std::is_same_v<T, Uint>) {
      node.SetUint(value);
    } else if constexpr (std::is_same_v<T, Int64>) {
      node.SetInt64(value);
    } else if constexpr (std::is_same_v<T, Uint64>) {
      node.SetUint64(value);
    } else if constexpr (std::is_same_v<T, Double>) {
      node.SetDouble(value);
    } else if constexpr (std::is_same_v<T, Bool>) {
      node.SetBool(value);
    } else if constexpr (std::is_same_v<T, String>) {
      node.SetString(value.data(),
                     static_cast<rapidjson::SizeType>(value.size()),
                     owner.GetAllocator());
    }
  }

 private:
  static Json* FindOrCreate(OJ& owner, Json& parent,
                            std::string_view key) noexcept {
    if (const Json* found = JsonAccessTraits<Json>::GetChild(&parent, key)) {
      return const_cast<Json*>(found);
    }
    Json name, child(rapidjson::kObjectType);
    name.SetString(key.data(), static_cast<rapidjson::SizeType>(key.size()),
                   owner.GetAllocator());
    parent.AddMember(name, child, owner.GetAllocator());
    return &(--parent.MemberEnd())->value;
  }
};

}  // namespace sc::json
