//
// Created by jiangyuyun3 on 2026/11/18.
//

#pragma once
#include "json_owner.h"
#include "mixin/json_write_mixin.h"
#include "policy.h"

namespace sc::json {

template <typename J, JsonPolicy... P>
class JsonWriter : public JsonWriteMixin<JsonWriter<J, P...>, J, P...> {
 public:
  // 写入根结点
  explicit JsonWriter(JsonOwner<J>& owner) noexcept
      : owner_(owner), node_(owner ? &owner.json() : nullptr) {}
  // 写入子结点
  explicit JsonWriter(JsonOwner<J>& owner, J* node) noexcept
      : owner_(owner), node_(&node) {}

  [[nodiscard]] const J* node() const noexcept { return node_; }
  [[nodiscard]] J* node() noexcept { return node_; }
  [[nodiscard]] const auto& owner() const noexcept { return owner_; }
  [[nodiscard]] auto& owner() noexcept { return owner_; }
  [[nodiscard]] bool valid() const noexcept { return node_; }

  explicit operator bool() const noexcept { return valid(); }

 private:
  JsonOwner<J>& owner_{};
  J* node_{};
};

}  // namespace sc::json