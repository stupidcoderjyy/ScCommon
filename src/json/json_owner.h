//
// Created by PC on 2026/11/15.
//

#pragma once
#include "json_traits.h"

namespace sc::json {

template <typename J, JsonPolicy... P>
struct JsonOwner {
  using OJ = OwnedJson<J>::Type;
  using Traits = JsonTraits<J>;
  static constexpr bool kMuteError =
      Policies<P...>::template Contains<MuteError>();

  // 构造一个空的json
  JsonOwner() : json_(Traits::Create()), valid_(true) {}
  // 从字符串和流构造json
  explicit JsonOwner(std::string_view s) {
    valid_ = Traits::template Parse<kMuteError>(s, json_);
  }
  explicit JsonOwner(std::istream& is) {
    valid_ = Traits::template Parse<kMuteError>(is, json_);
  }
  // 从外部json对象构造
  explicit JsonOwner(OJ&& json) : json_(std::move(json)), valid_(true) {}
  // 禁止拷贝构造
  JsonOwner(const JsonOwner&) = delete;
  JsonOwner& operator=(const JsonOwner&) = delete;
  // 移动构造
  JsonOwner(JsonOwner&& o) noexcept
      : json_(std::move(o.json_)), valid_(o.valid_) {
    o.valid_ = false;
  }
  JsonOwner& operator=(JsonOwner&& o) noexcept {
    if (&o != this) {
      json_ = std::move(o.json_);
      valid_ = o.valid_;
      o.valid_ = false;
    }
    return *this;
  }

  template <JsonPolicy... P0>
  [[nodiscard]] std::string ToString() const {
    constexpr bool kPrintFormatted =
        Policies<P...>::template Contains<PrintFormatted, P0...>();
    return Traits::template ToString<kPrintFormatted>(json_);
  }

  template <JsonPolicy... P0>
  void ToStream(std::ostream& os) const {
    constexpr bool kPrintFormatted =
        Policies<P...>::template Contains<PrintFormatted, P0...>();
    Traits::template ToStream<kPrintFormatted>(json_, os);
  }

  [[nodiscard]] bool valid() const noexcept { return valid_; }
  [[nodiscard]] auto& json() { return json_; }
  [[nodiscard]] const auto& json() const { return json_; }

  explicit operator bool() const { return valid_; }

 private:
  OJ json_;
  bool valid_{false};
};

template <typename J, JsonPolicy... P>
std::ostream& operator<<(std::ostream& os, const JsonOwner<J, P...>& owner) {
  owner.ToStream(os);
  return os;
}

}  // namespace sc::json
