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

}  // namespace sc::json

#endif  // SCCOMMON_JSON_SUB_WRITER_H
