//
// Created by PC on 2026/10/29.
//

#pragma once
#ifndef JSONCPP_HAS_STRING_VIEW
#define JSONCPP_HAS_STRING_VIEW 1
#endif
#include <json/json.h>

#include "../json_traits.h"

namespace sc::json {

using J = Json::Value;

template <>
struct JsonTypeTraits<J> {
  template <JsonType T>
  static bool Is(const J& j) noexcept {
    if constexpr (std::is_same_v<T, Object>) {
      return j.isObject();
    } else if constexpr (std::is_same_v<T, Array>) {
      return j.isArray();
    } else if constexpr (std::is_same_v<T, Int>) {
      return j.isInt();
    } else if constexpr (std::is_same_v<T, Uint>) {
      return j.isUInt();
    } else if constexpr (std::is_same_v<T, Int64>) {
      return j.isInt64();
    } else if constexpr (std::is_same_v<T, Uint64>) {
      return j.isUInt64();
    } else if constexpr (std::is_same_v<T, Double>) {
      return j.isDouble();
    } else if constexpr (std::is_same_v<T, String>) {
      return j.isString();
    } else if constexpr (std::is_same_v<T, Bool>) {
      return j.isBool();
    } else if constexpr (std::is_same_v<T, Null>) {
      return j.isNull();
    } else {
      return false;
    }
  }
};

// Json访问器, 假定传入的参数总是符合要求
template <>
struct JsonAccessTraits<J> {
  template <JsonType T>
    requires(!TypeList<Object, Array, Null>::Contains<T>())
  static auto Get(const J& j) noexcept
      -> decltype(JsonAccessTypeMap::GetV<T>()) {
    try {
      if constexpr (std::is_same_v<T, Int>) {
        return j.asInt();
      } else if constexpr (std::is_same_v<T, Uint>) {
        return j.asUInt();
      } else if constexpr (std::is_same_v<T, Int64>) {
        return j.asInt64();
      } else if constexpr (std::is_same_v<T, Uint64>) {
        return j.asUInt64();
      } else if constexpr (std::is_same_v<T, Double>) {
        return j.asDouble();
      } else if constexpr (std::is_same_v<T, String>) {
        const char* begin = nullptr;
        const char* end = nullptr;
        j.getString(&begin, &end);
        return {begin, static_cast<size_t>(end - begin)};
      } else if constexpr (std::is_same_v<T, Bool>) {
        return j.asBool();
      } else {
        static_assert(false, "JsonAccessTraits::Get");
        return {};
      }
    } catch (...) {
    }
    return {};
  }
  static const J* GetArrayElement(const J* j, size_t i) noexcept {
    return &(*j)[static_cast<Json::ArrayIndex>(i)];
  }
  static size_t GetArraySize(const J* j) noexcept { return j->size(); }
  static const J* GetChild(const J* j, std::string_view key) noexcept {
    return j->find(key.data(), key.data() + key.size());
  }

  struct MemberIterator {
    // 距离类型
    using difference_type = std::ptrdiff_t;
    // 指定迭代器能力
    using iterator_concept = std::forward_iterator_tag;
    // 类型
    using value_type = std::pair<std::string_view, const J*>;

    value_type operator*() const {
      const char* end;
      const char* begin = it.memberName(&end);
      return {{begin, static_cast<size_t>(end - begin)}, &*it};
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
    Json::Value::const_iterator it{};
  };
  static MemberIterator MemberBegin(const J* j) noexcept {
    return {j->begin()};
  }
  static MemberIterator MemberEnd(const J* j) noexcept { return {j->end()}; }
};

template <>
struct OwnedJson<J> {
  using Type = J;
};

template <>
struct JsonOwnerTraits<J> {
  using OJ = OwnedJson<J>::Type;

  template <bool kMuteError = false>
  static bool Parse(std::string_view s, OJ& out) {
    Json::CharReaderBuilder builder;
    std::unique_ptr<Json::CharReader> reader(builder.newCharReader());
    std::string err;
    if (reader->parse(s.data(), s.data() + s.size(), &out, &err)) {
      return true;
    }
    if constexpr (!kMuteError) {
      throw std::runtime_error("Failed to parse json from string: " + err);
    }
    return false;
  }

  template <bool kMuteError = false>
  static bool Parse(std::istream& is, OJ& out) {
    std::string err;
    if (Json::CharReaderBuilder builder;
        Json::parseFromStream(builder, is, &out, &err)) {
      return true;
    }
    if constexpr (!kMuteError) {
      throw std::runtime_error("Failed to parse json from stream: " + err);
    }
    return false;
  }

  static OJ Create() { return {Json::objectValue}; }

  template <bool kPrintFormatted = false>
  static std::string ToString(const OJ& j) {
    Json::StreamWriterBuilder builder;
    if constexpr (kPrintFormatted) {
      builder["indentation"] = "  ";
    } else {
      builder["indentation"] = "";
    }
    builder["emitUTF8"] = true;
    return Json::writeString(builder, j);
  }

  template <bool kPrintFormatted = false>
  static void ToStream(const OJ& j, std::ostream& os) {
    Json::StreamWriterBuilder builder;
    if constexpr (kPrintFormatted) {
      builder["indentation"] = "  ";
    } else {
      builder["indentation"] = "";
    }
    builder["emitUTF8"] = true;
    std::unique_ptr<Json::StreamWriter> writer(builder.newStreamWriter());
    writer->write(j, &os);
  }
};

template <>
struct JsonWriteTraits<J> {
  using OJ = OwnedJson<J>::Type;
  template <JsonType T>
    requires(!TypeList<Object, Null>::Contains<T>())
  static void Add(OJ&, J& parent, std::string_view key,
                  const JsonAccessTypeMap::GetV<T>& val) noexcept {
    parent[key] = val;
  }
  static void AddNull(OJ& owned, J& parent, std::string_view key) noexcept {
    parent[key] = Json::Value(Json::nullValue);
  }
  static J* AddChild(OJ&, J& parent, std::string_view key) noexcept {
    J& child = parent[key];
    child = Json::Value(Json::objectValue);
    return &child;
  }
  static void RemoveChild(J& parent, std::string_view key) noexcept {
    parent.removeMember(key);
  }
  static J* AddArray(OJ&, J& parent, std::string_view key) noexcept {
    J& child = parent[key];
    child = Json::Value(Json::arrayValue);
    return &child;
  }
  static void Copy(OJ&, const J& src, J& dst) noexcept { dst = src; }
  static void Move(OJ&, J&& src, J& dst) noexcept { dst = std::move(src); }
  template <JsonType T>
    requires(!TypeList<Object, Null>::Contains<T>())
  static void Append(OJ&, J& array,
                     const JsonAccessTypeMap::GetV<T>& value) noexcept {
    array.append(value);
  }
  static J* AppendObject(OJ&, J& array) noexcept {
    array.append(Json::Value(Json::objectValue));
    return &array.back();
  }
  template <JsonType T>
    requires(!TypeList<Object, Null>::Contains<T>())
  static void WriteNode(OJ&, J& node, const JsonAccessTypeMap::GetV<T>& val) {
    node = val;
  }
};

}  // namespace sc::json
