//
// Created by jiangyuyun3 on 2026/11/17.
//

#pragma once

namespace sc::stringify::detail {

template <typename T, Sink S>
  requires common::is_range_v<T>
void StringifySeqTo(const T& obj, S& sink, char quote_left, char quote_right) {
  if (std::ranges::empty(obj)) {
    sink << quote_left << quote_right;
    return;
  }
  using E = common::RangeElementType<T>;
  auto it = obj.begin();
  const auto end = obj.end();
  sink << quote_left;
  StringifyTo(*it, sink);
  for (++it; it != end; ++it) {
    sink << ", ";
    StringifyTo<E, S>(*it, sink);
  }
  sink << quote_right;
}

}  // namespace sc::stringify::detail