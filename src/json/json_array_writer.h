#ifndef SCCOMMON_JSON_ARRAY_WRITER_H
#define SCCOMMON_JSON_ARRAY_WRITER_H

#include <cstddef>
#include <type_traits>

#include "json_owner.h"
#include "json_sub_writer.h"
#include "json_writer.h"
#include "util/json_detail.h"

namespace sc::json {

template <typename Json, JsonErrorHandler E = DefaultJsonErrorHandler>
class JsonArrayWriter {
 public:
  using WriterType = JsonWriter<Json, E>;
  using SubWriterType = JsonSubWriter<Json, E>;

  JsonArrayWriter(WriterType& writer, Json* json) noexcept
      : writer_(writer), json_(json) {}

  [[nodiscard]] bool valid() const noexcept { return json_ != nullptr; }

  [[nodiscard]] SubWriterType Write() {
    if (!valid()) {
      return SubWriterType(writer_, nullptr);
    }
    return SubWriterType(
        writer_,
        const_cast<Json*>(&JsonTraits<Json>::GetArrayElement(*json_, pos_)));
  }

  void Shift() {
    if (!valid()) {
      return;
    }
    if (JsonTraits<Json>::AppendObject(*writer_.owner(), *json_) == nullptr) {
      return;
    }
    ++pos_;
  }

  void Reset() noexcept { pos_ = 0; }

  explicit operator bool() const noexcept { return valid(); }

  [[nodiscard]] SubWriterType operator*() { return Write(); }

  [[nodiscard]] SubWriterType operator++() {
    Shift();
    return Write();
  }

  [[nodiscard]] SubWriterType operator++(int) {
    SubWriterType current = Write();
    Shift();
    return current;
  }

 private:
  WriterType& writer_;
  Json* json_{nullptr};
  std::size_t pos_{0};
};

template <typename Json, JsonErrorHandler E>
template <AccessPolicy Policy, std::size_t N>
JsonArrayWriter<Json, E> JsonWriter<Json, E>::ArrayWriter(
    const Parts<N>& path) {
  if (owner_ == nullptr) {
    return JsonArrayWriter<Json, E>(*this, nullptr);
  }
  JsonOwnerStorage<Json>& owner = *owner_;
  E& handler = *handler_;
  Json* node = nullptr;
  if constexpr (std::is_same_v<Policy, Required>) {
    node = detail::ResolvePath<Json, N>(&owner.json(), path);
    if (node == nullptr) {
      handler.OnPathResolveError(detail::PathString(path), {});
      return JsonArrayWriter<Json, E>(*this, nullptr);
    }
    if (!JsonTraits<Json>::IsArray(*node)) {
      handler.OnTypeMismatch(detail::PathString(path), {});
      return JsonArrayWriter<Json, E>(*this, nullptr);
    }
  } else {
    Json* parent = &owner.json();
    if constexpr (N > 1) {
      const auto sub = path.template Sub<0, N - 1>();
      parent =
          detail::ResolvePath<Json, N - 1, true>(&owner.json(), sub, &owner);
    }
    if (parent == nullptr) {
      return JsonArrayWriter<Json, E>(*this, nullptr);
    }
    if constexpr (N == 0) {
      node = parent;
    } else {
      node = JsonTraits<Json>::AddChild(owner, *parent, path[N - 1]);
    }
    if (node == nullptr) {
      return JsonArrayWriter<Json, E>(*this, nullptr);
    }
    JsonTraits<Json>::EmptyArray(owner, *node);
  }
  if (JsonTraits<Json>::GetArraySize(*node) == 0 &&
      JsonTraits<Json>::AppendObject(owner, *node) == nullptr) {
    return JsonArrayWriter<Json, E>(*this, nullptr);
  }
  return JsonArrayWriter<Json, E>(*this, node);
}

template <typename Json, JsonErrorHandler E>
template <AccessPolicy Policy, std::size_t N>
JsonSubWriter<Json, E> JsonWriter<Json, E>::SubWriter(const Parts<N>& path) {
  if (owner_ == nullptr) {
    return JsonSubWriter<Json, E>(*this, nullptr);
  }
  JsonOwnerStorage<Json>& owner = *owner_;
  E& handler = *handler_;
  Json* node = nullptr;
  if constexpr (std::is_same_v<Policy, Required>) {
    node = detail::ResolvePath<Json, N>(&owner.json(), path);
    if (!node) {
      handler.OnPathResolveError(detail::PathString(path), {});
      return JsonSubWriter<Json, E>(*this, nullptr);
    }
    if (!JsonTraits<Json>::IsObject(*node)) {
      handler.OnTypeMismatch(detail::PathString(path), {});
      return JsonSubWriter<Json, E>(*this, nullptr);
    }
  } else {
    Json* parent = &owner.json();
    if constexpr (N > 1) {
      const auto sub = path.template Sub<0, N - 1>();
      parent =
          detail::ResolvePath<Json, N - 1, true>(&owner.json(), sub, &owner);
    }
    if (parent == nullptr) {
      return JsonSubWriter<Json, E>(*this, nullptr);
    }
    if constexpr (N == 0) {
      node = parent;
    } else {
      node = JsonTraits<Json>::AddChild(owner, *parent, path[N - 1]);
    }
    if (node == nullptr) {
      return JsonSubWriter<Json, E>(*this, nullptr);
    }
    JsonTraits<Json>::EmptyObject(owner, *node);
  }
  return JsonSubWriter<Json, E>(*this, node);
}

}  // namespace sc::json

#endif  // SCCOMMON_JSON_ARRAY_WRITER_H
