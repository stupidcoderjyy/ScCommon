//
// Created by PC on 2026/9/14.
//

#ifndef SCCOMMON_JSON_OBJECT_VIEW_H
#define SCCOMMON_JSON_OBJECT_VIEW_H

#include <concepts>
#include <cstddef>
#include <iterator>
#include <memory>
#include <string_view>
#include <type_traits>
#include <utility>

#include "../json_view.h"
#include "../util/json_detail.h"

namespace sc::json {

template <typename Json, JsonErrorHandler E = DefaultJsonErrorHandler>
class JsonObjectView {
 public:
  JsonObjectView() noexcept = default;
  JsonObjectView(const JsonObjectView&) noexcept = default;
  JsonObjectView(JsonObjectView&&) noexcept = default;
  JsonObjectView& operator=(const JsonObjectView&) noexcept = default;
  JsonObjectView& operator=(JsonObjectView&&) noexcept = default;

  template <typename U = Json>
    requires std::same_as<std::remove_cvref_t<U>, Json>
  explicit JsonObjectView(const U& obj,
                          E& handler = GetDefaultErrorHandler<E>()) noexcept
      : obj_(std::addressof(obj)), handler_(&handler) {}

  struct iterator {
    using difference_type = std::ptrdiff_t;
    using value_type = std::pair<std::string_view, JsonView<Json, E>>;
    using reference = value_type;
    using pointer = void;
    using iterator_concept = std::forward_iterator_tag;
    using iterator_category = std::forward_iterator_tag;

    value_type operator*() const {
      const auto member = *it;
      return {member.first, JsonView<Json, E>(*member.second, *handler_)};
    }
    [[nodiscard]] detail::ArrowProxy<value_type> operator->() const {
      return {operator*()};
    }
    iterator& operator++() {
      ++it;
      return *this;
    }
    // 后置自增
    iterator operator++(int) {
      auto copy = *this;
      ++it;
      return copy;
    }
    bool operator==(const iterator& other) const { return it == other.it; }

    JsonTraits<Json>::MemberIterator it{};
    E* handler_ = nullptr;
  };

  iterator begin() const {
    return obj_ ? iterator{JsonTraits<Json>::MemberBegin(*obj_), handler_}
                : iterator{};
  }

  iterator end() const {
    return obj_ ? iterator{JsonTraits<Json>::MemberEnd(*obj_), handler_}
                : iterator{};
  }

  [[nodiscard]] const Json* node() const noexcept { return obj_; }

 private:
  const Json* obj_ = nullptr;
  E* handler_ = nullptr;
};

template <typename Json, JsonErrorHandler E>
template <AccessPolicy Policy, std::size_t N>
JsonObjectView<Json, E> JsonView<Json, E>::ViewObject(
    const Parts<N>& path) const {
  if (!valid()) {
    return JsonObjectView<Json, E>{};
  }
  const Json* node = detail::ResolvePath<Json, N>(json_, path);
  if (!node) {
    if constexpr (std::is_same_v<Policy, Required>) {
      error_handler().OnPathResolveError(detail::PathString(path), {});
    }
    return JsonObjectView<Json, E>{};
  }
  if (!JsonTraits<Json>::IsObject(*node)) {
    if constexpr (std::is_same_v<Policy, Required>) {
      error_handler().OnTypeMismatch(detail::PathString(path), {});
    }
    return JsonObjectView<Json, E>{};
  }
  return JsonObjectView<Json, E>(*node, error_handler());
}

template <typename Json, JsonErrorHandler E>
template <AccessPolicy Policy>
JsonObjectView<Json, E> JsonView<Json, E>::ViewObject(
    std::string_view name) const {
  return ViewObject<Policy>(Parts{name});
}

}  // namespace sc::json

#endif  // SCCOMMON_JSON_OBJECT_VIEW_H
