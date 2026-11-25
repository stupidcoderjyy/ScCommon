//
// Created by jiangyuyun3 on 2026/11/18.
//

#pragma once

#include "detail/arrow_proxy.h"
#include "json_view.h"
#include "policy.h"

namespace sc::json {

template <typename J, JsonPolicy... P>
class JsonArrayView {
  using AccessTraits = JsonAccessTraits<J>;

 public:
  JsonArrayView() noexcept = default;
  JsonArrayView(const JsonArrayView&) noexcept = default;
  JsonArrayView(JsonArrayView&&) noexcept = default;
  JsonArrayView& operator=(const JsonArrayView&) noexcept = default;
  JsonArrayView& operator=(JsonArrayView&&) noexcept = default;

  explicit JsonArrayView(const J* arr) noexcept
      : arr_(arr), size_(arr ? JsonAccessTraits<J>::GetArraySize(arr) : 0) {}

  struct iterator {
    using difference_type = std::ptrdiff_t;
    using value_type = JsonView<J, P...>;
    using reference = value_type;
    using pointer = void;
    using iterator_concept = std::random_access_iterator_tag;
    using iterator_category = std::random_access_iterator_tag;

    value_type operator*() const {
      return value_type{*AccessTraits::GetArrayElement(data_, index_)};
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
    iterator operator-(difference_type offset) const { return *this - offset; }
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
      return data_ == other.data_ && index_ == other.index_;
    }
    auto operator<=>(const iterator& other) const = default;

    const J* data_ = nullptr;
    std::size_t index_ = 0;
  };

  [[nodiscard]] iterator begin() const noexcept {
    return arr_ ? iterator{.data_ = arr_, .index_ = 0} : iterator{};
  }

  [[nodiscard]] iterator end() const noexcept {
    return arr_ ? iterator{.data_ = arr_, .index_ = size_} : iterator{};
  }

  [[nodiscard]] std::size_t size() const noexcept { return size_; }

 private:
  const J* arr_{};
  std::size_t size_{};
};

template <typename J, JsonPolicy... P>
template <size_t N>
JsonArrayView<J, P...> JsonView<J, P...>::ViewArray(
    const Parts<N>& path) const {
  auto* node = detail::Resolve<>(json_, path);
  if (!node) [[unlikely]] {
    detail::OnPathResolveError<P...>(this, path);
    return {};
  }
  if (!JsonTypeTraits<J>::template Is<Array>(*node)) [[unlikely]] {
    detail::OnTypeMismatchError<P...>(this, path);
    return {};
  }
  return JsonArrayView<J, P...>{node};
}

}  // namespace sc::json
