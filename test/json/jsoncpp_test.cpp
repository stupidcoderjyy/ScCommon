//
// Created by PC on 2026/10/30.
//

#include "json/traits/jsoncpp.h"

#include <json/json.h>

#include "json/json_array_view.h"
#include "json/json_object_view.h"
#include "json/json_owner.h"
#include "json/json_view.h"
#include "json/json_writer.h"
#include "json_test_def.h"

#define JSON_TYPE Json::Value
#define JSON_TEST_NAME JsonCppTest

using J = JSON_TYPE;

template <>
struct sc::json::TypedJsonMaker<J> {
  template <JsonType T, typename... Args>
  static J Make(Args&&... args) {
    if constexpr (NumericMap::Contains<T>()) {
      static_assert(sizeof...(Args) > 0, "sizeof...(Args) > 0");
      return {std::forward<Args>(args)...};
    }
    if constexpr (std::is_same_v<T, Object>) {
      return {Json::objectValue};
    } else if constexpr (std::is_same_v<T, Array>) {
      return {Json::arrayValue};
    } else if constexpr (std::is_same_v<T, String>) {
      if constexpr (sizeof...(Args) > 0) {
        return {std::string(std::forward<Args>(args)...)};
      } else {
        return {"hello"};
      }
    } else if constexpr (std::is_same_v<T, Bool>) {
      if constexpr (sizeof...(Args) > 0) {
        return {std::forward<Args>(args)...};
      } else {
        return {true};
      }
    } else if constexpr (std::is_same_v<T, Null>) {
      return {Json::nullValue};
    } else {
      return {};
    }
  }
};  // namespace sc::json

#include "json_test_suite.h"
