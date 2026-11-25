//
// Created by PC on 2026/9/13.
//

#pragma once

#include <cstdint>
#include <istream>
#include <iterator>
#include <limits>
#include <nlohmann/json.hpp>
#include <string>
#include <string_view>
#include <utility>

#include "../json_traits.h"

namespace sc::json {

template <>
struct JsonTypeTraits<nlohmann::json> {
  using Json = nlohmann::json;

  template <JsonType T>
  static bool Is(const Json& json) noexcept {
    if constexpr (std::is_same_v<T, Object>) {
      return json.is_object();
    } else if constexpr (std::is_same_v<T, Array>) {
      return json.is_array();
    } else if constexpr (std::is_same_v<T, Int>) {
      if (json.is_number_unsigned()) {
        return json.get<std::uint64_t>() <=
               static_cast<std::uint64_t>((std::numeric_limits<int>::max)());
      }
      if (json.is_number_integer()) {
        const auto value = json.get<std::int64_t>();
        return value >= (std::numeric_limits<int>::min)() &&
               value <= (std::numeric_limits<int>::max)();
      }
      return false;
    } else if constexpr (std::is_same_v<T, Uint>) {
      if (json.is_number_unsigned()) {
        return json.get<std::uint64_t>() <=
               static_cast<std::uint64_t>(
                   (std::numeric_limits<unsigned int>::max)());
      }
      if (json.is_number_integer()) {
        const auto value = json.get<std::int64_t>();
        return value >= 0 &&
               value <= static_cast<std::int64_t>(
                            (std::numeric_limits<unsigned int>::max)());
      }
      return false;
    } else if constexpr (std::is_same_v<T, Int64>) {
      if (json.is_number_unsigned()) {
        return json.get<std::uint64_t>() <=
               static_cast<std::uint64_t>(
                   (std::numeric_limits<std::int64_t>::max)());
      }
      return json.is_number_integer();
    } else if constexpr (std::is_same_v<T, Uint64>) {
      if (json.is_number_unsigned()) {
        return true;
      }
      return json.is_number_integer() && json.get<std::int64_t>() >= 0;
    } else if constexpr (std::is_same_v<T, Double>) {
      return json.is_number();
    } else if constexpr (std::is_same_v<T, String>) {
      return json.is_string();
    } else if constexpr (std::is_same_v<T, Bool>) {
      return json.is_boolean();
    } else if constexpr (std::is_same_v<T, Null>) {
      return json.is_null();
    } else {
      return false;
    }
  }
};

template <>
struct JsonAccessTraits<nlohmann::json> {
  using Json = nlohmann::json;

  template <JsonType T>
    requires(!TypeList<Object, Array, Null>::Contains<T>())
  static auto Get(const Json& json) noexcept -> JsonAccessTypeMap::GetV<T> {
    try {
      if constexpr (std::is_same_v<T, Int>) {
        return json.get<int>();
      } else if constexpr (std::is_same_v<T, Uint>) {
        return json.get<unsigned int>();
      } else if constexpr (std::is_same_v<T, Int64>) {
        return json.get<std::int64_t>();
      } else if constexpr (std::is_same_v<T, Uint64>) {
        return json.get<std::uint64_t>();
      } else if constexpr (std::is_same_v<T, Double>) {
        return json.get<double>();
      } else if constexpr (std::is_same_v<T, String>) {
        return std::string_view{json.get_ref<const std::string&>()};
      } else if constexpr (std::is_same_v<T, Bool>) {
        return json.get<bool>();
      }
    } catch (...) {
    }
    return {};
  }

  static const Json* GetArrayElement(const Json* json, size_t i) noexcept {
    return &(*json)[i];
  }

  static size_t GetArraySize(const Json* json) noexcept { return json->size(); }

  static const Json* GetChild(const Json* json, std::string_view key) noexcept {
    const auto it = json->find(std::string(key));
    return it == json->end() ? nullptr : &it.value();
  }

  struct MemberIterator {
    using difference_type = std::ptrdiff_t;
    using value_type = std::pair<std::string_view, const Json*>;
    using iterator_concept = std::forward_iterator_tag;

    value_type operator*() const {
      return {std::string_view(it.key()), &it.value()};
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

    Json::const_iterator it{};
  };

  static MemberIterator MemberBegin(const Json* json) noexcept {
    return {json->begin()};
  }

  static MemberIterator MemberEnd(const Json* json) noexcept {
    return {json->end()};
  }
};

template <>
struct OwnedJson<nlohmann::json> {
  using Type = nlohmann::json;
};

template <>
struct JsonOwnerTraits<nlohmann::json> {
  using Json = nlohmann::json;
  using OJ = OwnedJson<Json>::Type;

  template <bool kMuteError = false>
  static bool Parse(std::string_view text, OJ& out) {
    try {
      out = Json::parse(text);
      return true;
    } catch (const std::exception&) {
      if constexpr (!kMuteError) throw;
      return false;
    }
  }

  template <bool kMuteError = false>
  static bool Parse(std::istream& input, OJ& out) {
    try {
      out = Json::parse(input);
      return true;
    } catch (const std::exception&) {
      if constexpr (!kMuteError) throw;
      return false;
    }
  }

  static OJ Create() { return Json::object(); }

  template <bool kPrintFormatted = false>
  static std::string ToString(const OJ& json) {
    return json.dump(kPrintFormatted ? 2 : -1);
  }

  template <bool kPrintFormatted = false>
  static void ToStream(const OJ& json, std::ostream& os) {
    os << json.dump(kPrintFormatted ? 2 : -1);
  }
};

template <>
struct JsonWriteTraits<nlohmann::json> {
  using Json = nlohmann::json;
  using OJ = OwnedJson<Json>::Type;

  template <JsonType T>
    requires(!TypeList<Object, Null>::Contains<T>())
  static void Add(OJ&, Json& parent, std::string_view key,
                  const JsonAccessTypeMap::GetV<T>& value) noexcept {
    if constexpr (std::is_same_v<T, String>) {
      parent[key] = std::string(value);
    } else {
      parent[key] = value;
    }
  }

  static void AddNull(OJ&, Json& parent, std::string_view key) noexcept {
    parent[key] = nullptr;
  }

  static Json* AddChild(OJ&, Json& parent, std::string_view key) noexcept {
    auto& child = parent[key];
    child = Json::object();
    return &child;
  }

  static void RemoveChild(Json& parent, std::string_view key) noexcept {
    parent.erase(std::string(key));
  }

  static Json* AddArray(OJ&, Json& parent, std::string_view key) noexcept {
    auto& child = parent[key];
    child = Json::array();
    return &child;
  }

  static void Copy(OJ&, const Json& src, Json& dst) noexcept { dst = src; }

  static void Move(OJ&, Json&& src, Json& dst) noexcept {
    dst = std::move(src);
  }

  template <JsonType T>
    requires(!TypeList<Object, Null>::Contains<T>())
  static void Append(OJ&, Json& array,
                     const JsonAccessTypeMap::GetV<T>& value) noexcept {
    if constexpr (std::is_same_v<T, String>) {
      array.push_back(std::string(value));
    } else {
      array.push_back(value);
    }
  }

  static Json* AppendObject(OJ&, Json& array) noexcept {
    array.push_back(Json::object());
    return &array.back();
  }

  template <JsonType T>
    requires(!TypeList<Object, Null>::Contains<T>())
  static void WriteNode(OJ&, Json& node,
                        const JsonAccessTypeMap::GetV<T>& value) noexcept {
    if constexpr (std::is_same_v<T, String>) {
      node = std::string(value);
    } else {
      node = value;
    }
  }
};

}  // namespace sc::json
