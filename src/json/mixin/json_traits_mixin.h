//
// Created by PC on 2026/11/15.
//

#pragma once
#include <iostream>

#include "../../reflect/type_name.h"

namespace sc::json {

// 用于外部访问
template <typename Derived, typename J>
class JsonTraitsMixin {
  using TypeTraits = JsonTypeTraits<J>;
  using AccessTraits = JsonAccessTraits<J>;

 public:
  // clang-format off
  [[nodiscard]] bool IsObject() const noexcept { return Is<Object>(); }
  [[nodiscard]] bool IsArray() const noexcept { return Is<Array>(); }
  [[nodiscard]] bool IsInt() const noexcept { return Is<Int>(); }
  [[nodiscard]] bool IsUint() const noexcept { return Is<Uint>(); }
  [[nodiscard]] bool IsInt64() const noexcept { return Is<Int64>(); }
  [[nodiscard]] bool IsUint64() const noexcept { return Is<Uint64>(); }
  [[nodiscard]] bool IsDouble() const noexcept { return Is<Double>(); }
  [[nodiscard]] bool IsString() const noexcept { return Is<String>(); }
  [[nodiscard]] bool IsBool() const noexcept { return Is<Bool>(); }
  [[nodiscard]] bool IsNull() const noexcept { return Is<Null>(); }

  [[nodiscard]] int GetInt() const noexcept { return GetVal<Int>(); }
  [[nodiscard]] unsigned GetUint() const noexcept { return GetVal<Uint>(); }
  [[nodiscard]] int64_t GetInt64() const noexcept { return GetVal<Int64>(); }
  [[nodiscard]] uint64_t GetUint64() const noexcept { return GetVal<Uint64>(); }
  [[nodiscard]] double GetDouble() const noexcept { return GetVal<Double>(); }
  [[nodiscard]] std::string_view GetString() const noexcept { return GetVal<String>(); }
  [[nodiscard]] bool GetBool() const noexcept { return GetVal<Bool>(); }
  // clang-format on

 private:
  const J* Node() const noexcept {
    return static_cast<const Derived*>(this)->node();
  }

  template <JsonType T>
  [[nodiscard]] bool Is() const noexcept {
    auto* node = Node();
    if (!node) [[unlikely]] {
      std::cerr << "JsonTraitsMixin::Is<" << reflect::TypeName<T>() << ">: null"
                << std::endl;
      std::abort();
    }
    return TypeTraits::template Is<T>(*node);
  }

  template <JsonType T>
  JsonAccessTypeMap::GetV<T> GetVal() const noexcept {
    auto* node = Node();
    if (!node) [[unlikely]] {
      std::cerr << "JsonTraitsMixin::Get<" << reflect::TypeName<T>()
                << ">: null" << std::endl;
      std::abort();
    }
    return AccessTraits::template Get<T>(*node);
  }
};

}  // namespace sc::json
