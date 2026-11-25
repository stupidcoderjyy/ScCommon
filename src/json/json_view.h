//
// Created by PC on 2026/11/15.
//

#pragma once

#include "detail/path_detail.h"
#include "json_owner.h"
#include "mixin/json_access_mixin.h"
#include "mixin/json_traits_mixin.h"
#include "path.h"
#include "policy.h"

namespace sc::json {

template <typename Json, JsonPolicy... P0>
class JsonArrayView;

template <typename Json, JsonPolicy... P0>
class JsonObjectView;

template <typename Json, JsonPolicy... P0>
class JsonView : public JsonTraitsMixin<JsonView<Json, P0...>, Json>,
                 public JsonAccessMixin<JsonView<Json, P0...>, Json, P0...> {
 public:
  using J = Json;
  using Policies = Policies<P0...>;

  // 构造一个无效的Json视图
  JsonView() noexcept = default;
  // 从外部json构造视图
  explicit JsonView(const J& json) noexcept : json_(&json) {}
  // 从JsonOwner构造视图
  explicit JsonView(const JsonOwner<J>& owner) noexcept
      : json_(owner ? &owner.json() : nullptr) {}
  // 拷贝移动构造
  JsonView(const JsonView&) noexcept = default;
  JsonView(JsonView&&) noexcept = default;
  JsonView& operator=(const JsonView&) noexcept = default;
  JsonView& operator=(JsonView&&) noexcept = default;

  template <JsonPolicy... P, size_t N>
  JsonView View(const Parts<N>& path) const {
    auto* node = detail::Resolve(json_, path);
    if (!node) [[unlikely]] {
      detail::OnPathResolveError<P...>(this, path);
      return {};
    }
    return JsonView{*node};
  }

  template <size_t N>
  JsonArrayView<J, P0...> ViewArray(const Parts<N>& path) const;

  template <size_t N>
  JsonObjectView<J, P0...> ViewObject(const Parts<N>& path) const;

  [[nodiscard]] bool valid() const noexcept { return json_; }
  [[nodiscard]] const J* node() const noexcept { return json_; }

  explicit operator bool() const noexcept { return valid(); }

 private:
  const J* json_{};
};

}  // namespace sc::json
