//
// Created by PC on 2026/10/30.
//

#include "json/traits/nlohmann.h"

#include <nlohmann/json.hpp>

#include "json/json_array_view.h"
#include "json/json_object_view.h"
#include "json/json_owner.h"
#include "json/json_view.h"
#include "json/json_writer.h"
#include "json_test_def.h"

#define JSON_TYPE nlohmann::json
#define JSON_TEST_NAME NlohmannTest

using J = JSON_TYPE;

template <>
struct sc::json::TypedJsonMaker<J> {
  template <JsonType T, typename... Args>
  static J Make(Args&&... args) {
    if constexpr (NumericMap::Contains<T>()) {
      static_assert(sizeof...(Args) > 0, "sizeof...(Args) > 0");
      return J(std::forward<Args>(args)...);
    } else if constexpr (std::is_same_v<T, Object>) {
      return J::object();
    } else if constexpr (std::is_same_v<T, Array>) {
      return J::array();
    } else if constexpr (std::is_same_v<T, String>) {
      if constexpr (sizeof...(Args) > 0) {
        return J(std::string(std::forward<Args>(args)...));
      } else {
        return J("hello");
      }
    } else if constexpr (std::is_same_v<T, Bool>) {
      if constexpr (sizeof...(Args) > 0) {
        return J(std::forward<Args>(args)...);
      } else {
        return J(true);
      }
    } else if constexpr (std::is_same_v<T, Null>) {
      return J(nullptr);
    } else {
      return {};
    }
  }
};  // namespace sc::json

#include "json_test_suite.h" //NOLINT
