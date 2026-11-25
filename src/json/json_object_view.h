//
// Created by jiangyuyun3 on 2026/11/18.
//

#pragma once

#include <cstddef>
#include <iterator>
#include <string_view>
#include <utility>

#include "detail/arrow_proxy.h"
#include "json_view.h"
#include "policy.h"

namespace sc::json {

template <typename J, JsonPolicy... P>
class JsonObjectView {
  using AccessTraits = JsonAccessTraits<J>;

 public:
  JsonObjectView() noexcept = default;
  JsonObjectView(const JsonObjectView&) noexcept = default;
  JsonObjectView(JsonObjectView&&) noexcept = default;
  JsonObjectView& operator=(const JsonObjectView&) noexcept = default;
  JsonObjectView& operator=(JsonObjectView&&) noexcept = default;

  explicit JsonObjectView(const J* obj) noexcept : obj_(obj) {}

  struct iterator {
    using difference_type = std::ptrdiff_t;
    using value_type = std::pair<std::string_view, JsonView<J, P...>>;
    using reference = value_type;
    using pointer = void;
    using iterator_concept = std::forward_iterator_tag;
    using iterator_category = std::forward_iterator_tag;

    [[nodiscard]] value_type operator*() const {
      const auto member = *it;
      return {member.first, JsonView<J, P...>{*member.second}};
    }
    [[nodiscard]] detail::ArrowProxy<value_type> operator->() const {
      return {operator*()};
    }
    iterator& operator++() {
      ++it;
      return *this;
    }
    iterator operator++(int) {
      auto copy = *this;
      ++it;
      return copy;
    }
    bool operator==(const iterator& other) const { return it == other.it; }
    AccessTraits::MemberIterator it{};
  };

  [[nodiscard]] iterator begin() const {
    return obj_ ? iterator{AccessTraits::MemberBegin(obj_)} : iterator{};
  }
  [[nodiscard]] iterator end() const {
    return obj_ ? iterator{AccessTraits::MemberEnd(obj_)} : iterator{};
  }
  [[nodiscard]] const J* node() const noexcept { return obj_; }

 private:
  const J* obj_{};
};

template <typename J, JsonPolicy... P>
template <size_t N>
JsonObjectView<J, P...> JsonView<J, P...>::ViewObject(
    const Parts<N>& path) const {
  auto* node = detail::Resolve(json_, path);
  if (!node) [[unlikely]] {
    detail::OnPathResolveError<P...>(this, path);
    return {};
  }
  if (!JsonTypeTraits<J>::template Is<Object>(*node)) [[unlikely]] {
    detail::OnTypeMismatchError<P...>(this, path);
    return {};
  }
  return JsonObjectView<J, P...>{node};
}

}  // namespace sc::json
