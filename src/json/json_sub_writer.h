#ifndef SCCOMMON_JSON_SUB_WRITER_H
#define SCCOMMON_JSON_SUB_WRITER_H

#include "json_writer.h"
#include "mixin/json_write_mixin.h"

namespace sc::json {

template <typename Json, JsonErrorHandler E = DefaultJsonErrorHandler>
class JsonSubWriter : public JsonWriteMixin<JsonSubWriter<Json, E>, Json> {
 public:
  using Self = JsonSubWriter;
  using OwnerType = JsonOwnerStorage<Json>;
  using WriterType = JsonWriter<Json, E>;

  JsonSubWriter(WriterType& writer, Json* json) noexcept
      : writer_(writer), json_(json) {}
  JsonSubWriter() = delete;

  [[nodiscard]] bool valid() const noexcept { return json_ != nullptr; }

  [[nodiscard]] const Json* node() const noexcept { return json_; }

  [[nodiscard]] OwnerType* owner() noexcept { return writer_.owner(); }

  [[nodiscard]] E& error_handler() const noexcept {
    return writer_.error_handler();
  }

  explicit operator bool() const noexcept { return valid(); }

 private:
  WriterType& writer_;
  Json* json_;
};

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

#endif  // SCCOMMON_JSON_SUB_WRITER_H
