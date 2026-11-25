//
// Created by PC on 2026/11/15.
//

#pragma once

#include "../../common/index_list.h"
#include "../json_traits.h"
#include "../path.h"

namespace sc::json::detail {

template <typename J, size_t N>
const J* Resolve(const J* root, const Parts<N>& path) {
  using AccessTraits = JsonAccessTraits<J>;
  using TypeTraits = JsonTypeTraits<J>;
  if constexpr (N == 0) {
    return root;
  } else if constexpr (N == 1) {
    if (root && TypeTraits::template Is<Object>(*root)) [[likely]] {
      return AccessTraits::GetChild(root, path.parts.front());
    }
    return nullptr;
  }
  IndexList<N>::ForEach([&]<size_t I> {
    if (root && TypeTraits::template Is<Object>(*root)) [[likely]] {
      root = AccessTraits::GetChild(root, path.parts.at(I));
    } else {
      root = nullptr;
    }
  });
  return root;
}

template <bool kMakeParent = false, typename J, size_t N>
J* MakePath(typename OwnedJson<J>::Type& owner, J* root,
            const Parts<N>& path) noexcept {
  using AccessTraits = JsonAccessTraits<J>;
  using WriteTraits = JsonWriteTraits<J>;
  using TypeTraits = JsonTypeTraits<J>;
  if constexpr (N == 0) {
    return root;
  }
  if constexpr (N == 1) {
    if constexpr (kMakeParent) {
      return root;
    }
    if (auto* child =
            const_cast<J*>(AccessTraits::GetChild(root, path.parts[0]))) {
      return child;
    }
    return WriteTraits::AddChild(owner, *root, path.parts[0]);
  }
  constexpr auto kSize = kMakeParent ? N - 1 : N;
  IndexList<kSize>::ForEach([&]<size_t I> {
    if (!TypeTraits::template Is<Object>(*root)) [[unlikely]] {
      return;
    }
    if (auto* child =
            const_cast<J*>(AccessTraits::GetChild(root, path.parts[I]))) {
      root = child;
    } else {
      root = WriteTraits::AddChild(owner, *root, path.parts[I]);
    }
  });
  return root;
}

}  // namespace sc::json::detail
