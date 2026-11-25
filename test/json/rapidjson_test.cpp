//
// Created by PC on 2026/10/30.
//

#include "json/traits/rapidjson.h"

#include <rapidjson/document.h>

#include "json/json_array_view.h"
#include "json/json_object_view.h"
#include "json/json_owner.h"
#include "json/json_view.h"
#include "json/json_writer.h"
#include "json_test_def.h"

#define JSON_TYPE rapidjson::Value
#define JSON_TEST_NAME RapidJsonTest

using J = JSON_TYPE;

template <>
struct sc::json::TypedJsonMaker<J> {
  template <JsonType T, typename... Args>
  static J Make(Args&&... args) {
    if constexpr (NumericMap::Contains<T>()) {
      static_assert(sizeof...(Args) > 0, "sizeof...(Args) > 0");
      return J(std::forward<Args>(args)...);
    } else if constexpr (std::is_same_v<T, Object>) {
      return J(rapidjson::kObjectType);
    } else if constexpr (std::is_same_v<T, Array>) {
      return J(rapidjson::kArrayType);
    } else if constexpr (std::is_same_v<T, String>) {
      static std::string storage;
      if constexpr (sizeof...(Args) > 0) {
        storage = std::string(std::forward<Args>(args)...);
      } else {
        storage = "hello";
      }
      J value;
      value.SetString(storage.data(),
                      static_cast<rapidjson::SizeType>(storage.size()));
      return value;
    } else if constexpr (std::is_same_v<T, Bool>) {
      if constexpr (sizeof...(Args) > 0) {
        return J(std::forward<Args>(args)...);
      } else {
        return J(true);
      }
    } else {
      return {};
    }
  }
};  // namespace sc::json

#include "json_test_suite.h"
