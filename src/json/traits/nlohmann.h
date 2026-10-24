//
// Created by PC on 2026/9/13.
//

#ifndef SCCOMMON_NLOHMANN_H
#define SCCOMMON_NLOHMANN_H

#include <exception>
#include <istream>
#include <iterator>
#include <limits>
#include <nlohmann/json.hpp>
#include <string>
#include <string_view>
#include <utility>

#include "../json_owner.h"
#include "../json_traits.h"

namespace sc::json {

template <>
struct JsonTypeTraits<nlohmann::json> {
  using Json = nlohmann::json;

  static bool IsObject(const Json& json) { return json.is_object(); }
  static bool IsArray(const Json& json) { return json.is_array(); }
  static bool IsInt(const Json& json) {
    if (json.is_number_unsigned()) {
      return json.get<std::uint64_t>() <=
             static_cast<std::uint64_t>(std::numeric_limits<int>::max());
    }
    if (json.is_number_integer()) {
      const std::int64_t v = json.get<std::int64_t>();
      return v >= std::numeric_limits<int>::min() &&
             v <= std::numeric_limits<int>::max();
    }
    return false;
  }
  static bool IsUint(const Json& json) {
    if (json.is_number_unsigned()) {
      return json.get<std::uint64_t>() <=
             static_cast<std::uint64_t>(
                 std::numeric_limits<unsigned int>::max());
    }
    if (json.is_number_integer()) {
      const std::int64_t v = json.get<std::int64_t>();
      return v >= 0 && v <= static_cast<std::int64_t>(
                                std::numeric_limits<unsigned int>::max());
    }
    return false;
  }
  static bool IsInt64(const Json& json) {
    if (json.is_number_unsigned()) {
      return json.get<std::uint64_t>() <=
             static_cast<std::uint64_t>(
                 (std::numeric_limits<std::int64_t>::max)());
    }
    return json.is_number_integer();
  }
  static bool IsUint64(const Json& json) {
    if (json.is_number_integer()) {
      return json.get<std::int64_t>() >= 0;
    }
    return json.is_number_unsigned();
  }
  static bool IsDouble(const Json& json) { return json.is_number_float(); }
  static bool IsString(const Json& json) { return json.is_string(); }
  static bool IsBool(const Json& json) { return json.is_boolean(); }
  static bool IsNull(const Json& json) { return json.is_null(); }
};

template <>
struct JsonAccessTraits<nlohmann::json> {
  using Json = nlohmann::json;

  static bool GetInt(const Json& json, int& out) {
    if (json.is_number_unsigned()) {
      const std::uint64_t v = json.get<std::uint64_t>();
      if (v > static_cast<std::uint64_t>((std::numeric_limits<int>::max)())) {
        return false;
      }
      out = static_cast<int>(v);
      return true;
    }
    if (json.is_number_integer()) {
      const std::int64_t v = json.get<std::int64_t>();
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
    if (json.is_number_unsigned()) {
      const std::uint64_t v = json.get<std::uint64_t>();
      if (v > static_cast<std::uint64_t>(
                  (std::numeric_limits<unsigned int>::max)())) {
        return false;
      }
      out = static_cast<unsigned int>(v);
      return true;
    }
    if (json.is_number_integer()) {
      const std::int64_t v = json.get<std::int64_t>();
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
    if (json.is_number_unsigned()) {
      const std::uint64_t v = json.get<std::uint64_t>();
      if (v > static_cast<std::uint64_t>(
                  (std::numeric_limits<std::int64_t>::max)())) {
        return false;
      }
      out = static_cast<std::int64_t>(v);
      return true;
    }
    if (!json.is_number_integer()) {
      return false;
    }
    out = json.get<std::int64_t>();
    return true;
  }
  static bool GetUint64(const Json& json, std::uint64_t& out) {
    if (json.is_number_unsigned()) {
      out = json.get<std::uint64_t>();
      return true;
    }
    if (json.is_number_integer()) {
      const std::int64_t v = json.get<std::int64_t>();
      if (v < 0) {
        return false;
      }
      out = static_cast<std::uint64_t>(v);
      return true;
    }
    return false;
  }
  static bool GetDouble(const Json& json, double& out) {
    if (!json.is_number()) {
      return false;
    }
    out = json.get<double>();
    return true;
  }
  static bool GetString(const Json& json, std::string_view& out) {
    if (!json.is_string()) {
      return false;
    }
    out = json.get_ref<const std::string&>();
    return true;
  }
  static bool GetBool(const Json& json, bool& out) {
    if (!json.is_boolean()) {
      return false;
    }
    out = json.get<bool>();
    return true;
  }

  static const Json* TryGetChild(const Json& json, std::string_view key) {
    if (!json.is_object()) {
      return nullptr;
    }
    const auto it = json.find(key);
    return it == json.end() ? nullptr : &*it;
  }
  static std::size_t GetArraySize(const Json& json) { return json.size(); }
  static const Json& GetArrayElement(const Json& json, std::size_t index) {
    return json.at(index);
  }
  static const Json* NextArrayElement(const Json&, const Json* current,
                                      std::size_t) noexcept {
    return current + 1;
  }
};

template <>
struct JsonOtherTraits<nlohmann::json> {
  using Json = nlohmann::json;

  static std::string ToString(const Json& json) { return json.dump(); }

  static void ToStream(std::ostream& os, const Json& json) { os << json; }

  // Json迭代器 (C++20)
  struct MemberIterator {
    // 距离类型
    using difference_type = std::ptrdiff_t;
    // 指定迭代器能力
    using iterator_concept = std::forward_iterator_tag;
    // 类型
    using value_type = std::pair<std::string_view, const Json*>;

    value_type operator*() const {
      return {std::string_view(it.key()), &it.value()};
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

    Json::const_iterator it{};
  };

  static MemberIterator MemberBegin(const Json& json) {
    return {.it = json.begin()};
  }
  static MemberIterator MemberEnd(const Json& json) {
    return {.it = json.end()};
  }

  static Json Create() { return Json::object(); }
};

template <>
struct JsonWriteTraits<nlohmann::json> {
  using Json = nlohmann::json;

  static Json* AddChild(JsonOwnerStorage<Json>&, const Json& parent,
                        std::string_view name) noexcept {
    try {
      auto& node = const_cast<Json&>(parent);
      if (!node.is_object()) {
        return nullptr;
      }
      const std::string key(name);
      if (auto it = node.find(key); it != node.end()) {
        return &*it;
      }
      node[key] = Json::object();
      return &node[key];
    } catch (...) {
      return nullptr;
    }
  }

  static bool RemoveChild(JsonOwnerStorage<Json>&, Json& parent,
                          std::string_view name) noexcept {
    try {
      if (!parent.is_object()) {
        return false;
      }
      const std::string key(name);
      if (auto it = parent.find(key); it == parent.end()) {
        return false;
      } else {
        parent.erase(it);
        return true;
      }
    } catch (...) {
      return false;
    }
  }

  static bool Copy(JsonOwnerStorage<Json>&, const Json& src,
                   Json& dst) noexcept {
    try {
      dst = src;
      return true;
    } catch (...) {
      return false;
    }
  }

  static bool Move(JsonOwnerStorage<Json>&, Json&& src, Json& dst) noexcept {
    try {
      dst = std::move(src);
      return true;
    } catch (...) {
      return false;
    }
  }

  static void EmptyArray(JsonOwnerStorage<Json>&, Json& node) noexcept {
    node = Json::array();
  }

  static void EmptyObject(JsonOwnerStorage<Json>&, Json& node) noexcept {
    node = Json::object();
  }

  static Json* AddInt(JsonOwnerStorage<Json>&, const Json& parent,
                      std::string_view name, int value) noexcept {
    return SetAt(parent, name, value);
  }
  static Json* AddUint(JsonOwnerStorage<Json>&, const Json& parent,
                       std::string_view name, unsigned int value) noexcept {
    return SetAt(parent, name, value);
  }
  static Json* AddInt64(JsonOwnerStorage<Json>&, const Json& parent,
                        std::string_view name, std::int64_t value) noexcept {
    return SetAt(parent, name, value);
  }
  static Json* AddUint64(JsonOwnerStorage<Json>&, const Json& parent,
                         std::string_view name, std::uint64_t value) noexcept {
    return SetAt(parent, name, value);
  }
  static Json* AddDouble(JsonOwnerStorage<Json>&, const Json& parent,
                         std::string_view name, double value) noexcept {
    return SetAt(parent, name, value);
  }
  static Json* AddBool(JsonOwnerStorage<Json>&, const Json& parent,
                       std::string_view name, bool value) noexcept {
    return SetAt(parent, name, value);
  }
  static Json* AddNull(JsonOwnerStorage<Json>&, const Json& parent,
                       std::string_view name) noexcept {
    return SetAt(parent, name, nullptr);
  }
  static Json* AddString(JsonOwnerStorage<Json>&, const Json& parent,
                         std::string_view name,
                         std::string_view value) noexcept {
    return SetAt(parent, name, std::string(value));
  }

  static Json* AddList(JsonOwnerStorage<Json>&, const Json& parent,
                       std::string_view name) noexcept {
    return SetAt(parent, name, Json::array());
  }

  template <typename T>
  static Json* Append(JsonOwnerStorage<Json>&, Json& array,
                      const T& value) noexcept {
    try {
      if constexpr (std::is_same_v<T, int> || std::is_same_v<T, unsigned int> ||
                    std::is_same_v<T, std::int64_t> ||
                    std::is_same_v<T, std::uint64_t> ||
                    std::is_same_v<T, double> || std::is_same_v<T, bool>) {
        array.push_back(value);
        return &array.back();
      } else {
        return nullptr;
      }
    } catch (...) {
      return nullptr;
    }
  }

  static Json* AppendObject(JsonOwnerStorage<Json>&, Json& array) noexcept {
    try {
      array.push_back(Json::object());
      return &array.back();
    } catch (...) {
      return nullptr;
    }
  }

 private:
  template <typename T>
  static Json* SetAt(const Json& parent, std::string_view name,
                     T&& value) noexcept {
    try {
      auto& node = const_cast<Json&>(parent);
      if (!node.is_object()) {
        return nullptr;
      }
      const std::string key(name);
      if (auto it = node.find(key); it != node.end()) {
        *it = std::forward<T>(value);
        return &*it;
      }
      return &node.emplace(key, std::forward<T>(value)).first.value();
    } catch (...) {
      return nullptr;
    }
  }
};

template <JsonErrorHandler E>
struct JsonParseTraits<nlohmann::json, E> {
  static bool Parse(std::string_view text, nlohmann::json& out, E& handler) {
    try {
      out = nlohmann::json::parse(text.data(), text.data() + text.size());
    } catch (std::exception& e) {
      handler.OnJsonParseError(e.what());
      return false;
    }
    return true;
  }

  static bool Parse(std::istream& is, nlohmann::json& out, E& handler) {
    try {
      out = nlohmann::json::parse(is);
    } catch (std::exception& e) {
      handler.OnJsonParseError(e.what());
      return false;
    }
    return true;
  }
};

}  // namespace sc::json

#endif  // SCCOMMON_NLOHMANN_H
