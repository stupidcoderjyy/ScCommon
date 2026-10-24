//
// Created by jiangyuyun3 on 2026/9/14.
//

#ifndef SCCOMMON_JSON_ARRAY_VIEW_H
#define SCCOMMON_JSON_ARRAY_VIEW_H

#include <concepts>
#include <memory>
#include <type_traits>

#include "../json_view.h"
#include "../util/json_detail.h"
#include "../util/json_error.h"

namespace sc::json {

template <typename Json, JsonErrorHandler E = DefaultJsonErrorHandler>
class JsonArrayView {
 public:
  JsonArrayView() noexcept = default;
  JsonArrayView(const JsonArrayView&) noexcept = default;
  JsonArrayView(JsonArrayView&&) noexcept = default;
  JsonArrayView& operator=(const JsonArrayView&) noexcept = default;
  JsonArrayView& operator=(JsonArrayView&&) noexcept = default;

  template <typename U = Json>
    requires std::same_as<std::remove_cvref_t<U>, Json>
  explicit JsonArrayView(const U& array,
                         E& handler = GetDefaultErrorHandler<E>()) noexcept
      : array_(std::addressof(array)),
        size_(JsonTraits<Json>::GetArraySize(array)),
        handler_(&handler) {}

  struct iterator {
    using difference_type = std::ptrdiff_t;
    using value_type = JsonView<Json, E>;
    using reference = value_type;
    using pointer = void;
    using iterator_concept = std::random_access_iterator_tag;
    using iterator_category = std::random_access_iterator_tag;

    value_type operator*() const {
      return value_type{JsonTraits<Json>::GetArrayElement(*array_, index_),
                        *handler_};
    }
    [[nodiscard]] detail::ArrowProxy<value_type> operator->() const {
      return {operator*()};
    }
    iterator& operator++() {
      ++index_;
      return *this;
    }
    iterator operator++(int) {
      iterator copy = *this;
      ++index_;
      return copy;
    }
    iterator& operator--() {
      --index_;
      return *this;
    }
    iterator operator--(int) {
      iterator copy = *this;
      --index_;
      return copy;
    }

    iterator& operator+=(difference_type offset) {
      index_ = static_cast<std::size_t>(static_cast<difference_type>(index_) +
                                        offset);
      return *this;
    }
    iterator& operator-=(difference_type offset) { return *this += -offset; }

    iterator operator+(difference_type offset) const {
      iterator copy = *this;
      copy += offset;
      return copy;
    }
    iterator operator-(difference_type offset) const {
      return *this + (-offset);
    }
    friend iterator operator+(difference_type offset, const iterator& it) {
      return it + offset;
    }
    difference_type operator-(const iterator& other) const {
      return static_cast<difference_type>(index_) -
             static_cast<difference_type>(other.index_);
    }
    value_type operator[](difference_type offset) const {
      return *(*this + offset);
    }
    bool operator==(const iterator& other) const {
      return index_ == other.index_;
    }

    bool operator<(const iterator& other) const {
      return index_ < other.index_;
    }
    bool operator!=(const iterator& other) const { return !(*this == other); }
    bool operator>(const iterator& other) const { return other < *this; }
    bool operator<=(const iterator& other) const { return !(other < *this); }
    bool operator>=(const iterator& other) const { return !(*this < other); }

    const Json* array_ = nullptr;
    std::size_t index_ = 0;
    E* handler_ = nullptr;
  };

  [[nodiscard]] iterator begin() const { return {array_, 0, handler_}; }
  [[nodiscard]] iterator end() const { return {array_, size_, handler_}; }
  [[nodiscard]] std::size_t size() const noexcept { return size_; }
  [[nodiscard]] bool empty() const noexcept { return size_ == 0; }
  [[nodiscard]] const Json* node() const noexcept { return array_; }

 private:
  const Json* array_ = nullptr;
  std::size_t size_ = 0;  // 缓存，使 end()/size() 均 O(1)
  E* handler_ = nullptr;
};

template <typename Json, JsonErrorHandler E>
template <AccessPolicy Policy, std::size_t N>
JsonArrayView<Json, E> JsonView<Json, E>::ViewArray(
    const Parts<N>& path) const {
  if (!valid()) {
    return {};
  }
  const Json* node = detail::ResolvePath<Json, N>(json_, path);
  if (!node) {
    if constexpr (std::is_same_v<Policy, Required>) {
      error_handler().OnPathResolveError(detail::PathString(path), {});
    }
    return {};
  }
  if (!JsonTraits<Json>::IsArray(*node)) {
    if constexpr (std::is_same_v<Policy, Required>) {
      error_handler().OnTypeMismatch(detail::PathString(path), {});
    }
    return {};
  }
  return JsonArrayView<Json, E>(*node, error_handler());
}

template <typename Json, JsonErrorHandler E>
template <AccessPolicy Policy>
JsonArrayView<Json, E> JsonView<Json, E>::ViewArray(
    std::string_view name) const {
  return ViewArray<Policy>(Parts{name});
}

}  // namespace sc::json

#endif  // SCCOMMON_JSON_ARRAY_VIEW_H
