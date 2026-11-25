//
// Created by jiangyuyun3 on 2026/11/18.
//

#pragma once

namespace sc::json::detail {

template <typename T>
struct ArrowProxy {
  T value;
  [[nodiscard]] T* operator->() noexcept { return &value; }
  [[nodiscard]] const T* operator->() const noexcept { return &value; }
};

}  // namespace sc::json::detail