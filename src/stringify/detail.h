#pragma once

#include <concepts>
#include <cstddef>
#include <format>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>

#include "util.h"

namespace sc::stringify::detail {

template <typename>
struct dependent_false : std::false_type {};

template <typename T>
inline constexpr bool dependent_false_v = dependent_false<T>::value;

template <typename T>
struct is_string_object : std::false_type {};

template <typename Traits, typename Allocator>
struct is_string_object<std::basic_string<char, Traits, Allocator>>
    : std::true_type {};

template <typename Traits>
struct is_string_object<std::basic_string_view<char, Traits>> : std::true_type {
};

template <typename T>
inline constexpr bool is_string_object_v =
    is_string_object<std::remove_cvref_t<T>>::value;

template <typename T>
inline constexpr bool is_char_pointer_v =
    std::is_pointer_v<std::remove_cvref_t<T>> &&
    std::is_same_v<
        std::remove_cv_t<std::remove_pointer_t<std::remove_cvref_t<T>>>, char>;

template <typename T>
inline constexpr bool is_char_array_v =
    std::is_array_v<std::remove_cvref_t<T>> &&
    std::is_same_v<
        std::remove_cv_t<std::remove_extent_t<std::remove_cvref_t<T>>>, char>;

template <typename T>
struct is_optional : std::false_type {};

template <typename T>
struct is_optional<std::optional<T>> : std::true_type {};

template <typename T>
inline constexpr bool is_optional_v =
    is_optional<std::remove_cvref_t<T>>::value;

template <typename T>
struct is_variant : std::false_type {};

template <typename... Ts>
struct is_variant<std::variant<Ts...>> : std::true_type {};

template <typename T>
inline constexpr bool is_variant_v = is_variant<std::remove_cvref_t<T>>::value;

template <typename T>
concept range = requires(const std::remove_cvref_t<T>& value) {
  std::begin(value);
  std::end(value);
};

template <typename T>
concept mapped_container = requires {
  typename std::remove_cvref_t<T>::key_type;
  typename std::remove_cvref_t<T>::mapped_type;
};

template <typename T>
concept set_container = requires {
  typename std::remove_cvref_t<T>::key_type;
} && !mapped_container<T>;

template <typename T>
concept tuple_like = !std::is_array_v<std::remove_cvref_t<T>> && requires {
  typename std::tuple_size<std::remove_cvref_t<T>>::type;
};

template <typename T>
concept formattable =
    std::default_initializable<std::formatter<std::remove_cvref_t<T>, char>> &&
    requires(std::formatter<std::remove_cvref_t<T>, char>& formatter,
             const std::remove_cvref_t<T>& value,
             std::format_parse_context& parse_context,
             std::format_context& format_context) {
      formatter.parse(parse_context);
      formatter.format(value, format_context);
    };

template <typename T>
void append_value(std::string& output, const T& value,
                  std::size_t remaining_depth);

template <typename T>
void append_tuple(std::string& output, const T& value,
                  std::size_t remaining_depth) {
  output.push_back('(');
  std::size_t index = 0;
  auto append_item = [&](const auto& item) {
    if (index++ != 0) {
      output.append(", ");
    }
    append_value(output, item, remaining_depth - 1);
  };
  std::apply([&](const auto&... items) { (append_item(items), ...); }, value);
  output.push_back(')');
}

template <typename T>
void append_value(std::string& output, const T& value,
                  std::size_t remaining_depth) {
  if (remaining_depth == 0) {
    std::format_to(std::back_inserter(output), "...");
  } else if constexpr (is_string_object_v<T>) {
    append_quoted(output, std::string_view(value));
  } else if constexpr (is_char_pointer_v<T>) {
    append_c_string(output, value);
  } else if constexpr (is_char_array_v<T>) {
    constexpr std::size_t size = std::extent_v<std::remove_cvref_t<T>>;
    const std::size_t length = size - (value[size - 1] == '\0');
    append_quoted(output, std::string_view(value, length));
  } else if constexpr (mapped_container<T>) {
    output.push_back('{');
    std::size_t index = 0;
    for (const auto& [key, mapped] : value) {
      if (index++ != 0) {
        output.append(", ");
      }
      append_value(output, key, remaining_depth - 1);
      output.append(": ");
      append_value(output, mapped, remaining_depth - 1);
    }
    output.push_back('}');
  } else if constexpr (set_container<T>) {
    output.push_back('{');
    std::size_t index = 0;
    for (const auto& item : value) {
      if (index++ != 0) {
        output.append(", ");
      }
      append_value(output, item, remaining_depth - 1);
    }
    output.push_back('}');
  } else if constexpr (range<T>) {
    output.push_back('[');
    std::size_t index = 0;
    for (const auto& item : value) {
      if (index++ != 0) {
        output.append(", ");
      }
      append_value(output, item, remaining_depth - 1);
    }
    output.push_back(']');
  } else if constexpr (tuple_like<T>) {
    append_tuple(output, value, remaining_depth);
  } else if constexpr (is_optional_v<T>) {
    if (value.has_value()) {
      append_value(output, *value, remaining_depth - 1);
    } else {
      output.append("none");
    }
  } else if constexpr (is_variant_v<T>) {
    std::visit(
        [&](const auto& item) {
          append_value(output, item, remaining_depth - 1);
        },
        value);
  } else if constexpr (std::is_pointer_v<T>) {
    static_assert(dependent_false_v<T>,
                  "sc::stringify: non-character pointers are not supported");
  } else if constexpr (formattable<T>) {
    std::format_to(std::back_inserter(output), "{}", value);
  } else {
    static_assert(dependent_false_v<T>,
                  "sc::stringify: type is neither a supported container nor "
                  "formattable by std::format(\"{}\", value)");
  }
}

}  // namespace sc::stringify::detail
