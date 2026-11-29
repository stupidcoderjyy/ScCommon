//
// Created by jiangyuyun3 on 2026/11/17.
//

#pragma once
#include "policy.h"

namespace sc::stringify::detail {

template <StringifyPolicy ... P, typename T, Sink S>
  requires common::is_range_v<T>
void StringifySeqTo(const T& obj, S& sink, char quote_left, char quote_right) {
  if (std::ranges::empty(obj)) {
    sink << quote_left << quote_right;
    return;
  }
  auto it = obj.begin();
  const auto end = obj.end();
  sink << quote_left;
  StringifyTo(*it, sink);
  for (++it; it != end; ++it) {
    sink << ", ";
    StringifyTo<P...>(*it, sink);
  }
  sink << quote_right;
}

}  // namespace sc::stringify::detail