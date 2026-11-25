//
// Created by PC on 2026/10/29.
//

#pragma once

#include "define.h"
#include "policy.h"

namespace sc::json {

template <typename J>
struct JsonTypeTraits {
  // clang-format off
  template <JsonType>
  static bool Is(const J&) noexcept { return false; }
  // clang-format on
};

template <typename J>
struct JsonAccessTraits {
  // clang-format off
  template <JsonType T>
  static JsonAccessTypeMap::GetV<T> Get(const J&) noexcept { return {}; }
  static const J* GetArrayElement(const J* j, size_t i) noexcept { return nullptr; }
  static size_t GetArraySize(const J* j) noexcept { return 0; }
  static const J* GetChild(const J* j, std::string_view key) noexcept { return nullptr; }

  using MemberIterator = void;
  static MemberIterator MemberBegin(const J* j) noexcept {}
  static MemberIterator MemberEnd(const J* j) noexcept {}
  // clang-format on
};

template <typename J>
struct OwnedJson;  // 未实例化主模板

template <typename J>
struct JsonOwnerTraits {
  // clang-format off
  using OJ = OwnedJson<J>::Type;
  template <bool kMuteError = false>
  static bool Parse(std::string_view s, OJ& out) { return false; }
  template <bool kMuteError = false>
  static bool Parse(std::istream& is, OJ& out) { return false; }
  static OJ Create() { return {}; }
  template <bool kPrintFormatted = false>
  static std::string ToString(const OJ& j) { return {}; }
  template <bool kPrintFormatted = false>
  static void ToStream(const OJ& j, std::ostream& os) {}
  // clang-format on
};

template <typename J>
struct JsonWriteTraits {
  using OJ = OwnedJson<J>::Type;
  // clang-format off
  template <JsonType T>
    requires (!TypeList<Object, Null>::Contains<T>())
  static void Add(OJ& owned, J& parent, std::string_view key, const JsonAccessTypeMap::GetV<T>& val) noexcept {}
  static void AddNull(OJ& owned, J& parent, std::string_view key) noexcept {}
  static J* AddChild(OJ& owned, J& parent, std::string_view key) noexcept { return nullptr; }
  static void RemoveChild(J& parent, std::string_view key) noexcept {}
  static J* AddArray(OJ& owned, J& parent, std::string_view key) noexcept { return nullptr; }
  static void Copy(OJ& owner, const J& src, J& dst) noexcept {}
  static void Move(OJ& owner, J&& src, J& dst) noexcept {}
  template <JsonType T>
    requires (!TypeList<Object, Null>::Contains<T>())
  static void Append(OJ& owned, J& array, const JsonAccessTypeMap::GetK<T>& value) noexcept {}
  static J* AppendObject(OJ& owned, J& array) noexcept { return nullptr; }
  template <JsonType T>
    requires (!TypeList<Object, Null>::Contains<T>())
  static void WriteNode(OJ& owned, J& node, const JsonAccessTypeMap::GetV<T>& val) {}
  // clang-format on
};

template <typename J>
struct JsonTraits : JsonOwnerTraits<J>,
                    JsonAccessTraits<J>,
                    JsonWriteTraits<J> {};

}  // namespace sc::json
