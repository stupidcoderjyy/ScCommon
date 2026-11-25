//
// Created by PC on 2026/10/30.
//

#pragma once

namespace sc::json {

template <typename J>
struct TypedJsonMaker {
  template <JsonType>
  static J Make() {
    return {};
  }
};

}  // namespace sc::json
