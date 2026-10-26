#include "stringify/stringify.hpp"

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <deque>
#include <list>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <variant>
#include <vector>

struct FormattedPoint {
  int x;
  int y;
};

template <>
struct std::formatter<FormattedPoint, char> {
  constexpr auto parse(std::format_parse_context& context) {
    return context.begin();
  }

  auto format(const FormattedPoint& value, std::format_context& context) const {
    return std::format_to(context.out(), "({}, {})", value.x, value.y);
  }
};

namespace {

template <std::size_t N>
struct NestedOptional {
  using type = std::optional<typename NestedOptional<N - 1>::type>;
};

template <>
struct NestedOptional<0> {
  using type = int;
};

template <std::size_t N>
void FillNestedOptional(typename NestedOptional<N>::type& value) {
  if constexpr (N == 0) {
    value = 1;
  } else {
    value.emplace();
    FillNestedOptional<N - 1>(*value);
  }
}

}  // namespace

TEST(Stringify, LeafValues) {
  EXPECT_EQ("42", sc::stringify::ToString(42));
  EXPECT_EQ("3.5", sc::stringify::ToString(3.5));
  EXPECT_EQ("true", sc::stringify::ToString(true));
  EXPECT_EQ("x", sc::stringify::ToString('x'));
  EXPECT_EQ("(1, 2)", sc::stringify::ToString(FormattedPoint{1, 2}));
}

TEST(Stringify, StringLeaves) {
  const std::string string_value = "hello";
  const std::string_view view_value = string_value;
  const char* const_pointer = "world";
  char mutable_buffer[] = "mutable";
  char* mutable_pointer = mutable_buffer;
  const char array_value[] = "array";

  EXPECT_EQ("\"hello\"", sc::stringify::ToString(string_value));
  EXPECT_EQ("\"hello\"", sc::stringify::ToString(view_value));
  EXPECT_EQ("\"world\"", sc::stringify::ToString(const_pointer));
  EXPECT_EQ("\"mutable\"", sc::stringify::ToString(mutable_pointer));
  EXPECT_EQ("\"array\"", sc::stringify::ToString(array_value));
  EXPECT_EQ("\"\"", sc::stringify::ToString(std::string{}));
}

TEST(Stringify, EscapesStringsAndHandlesNullPointer) {
  const char* null_pointer = nullptr;
  EXPECT_EQ("\"a\\\"b\\\\c\"", sc::stringify::ToString(std::string{"a\"b\\c"}));
  EXPECT_EQ("nullptr", sc::stringify::ToString(null_pointer));
}

TEST(Stringify, SequenceContainers) {
  EXPECT_EQ("[1, 2, 3]", sc::stringify::ToString(std::vector<int>{1, 2, 3}));
  EXPECT_EQ("[1, 2, 3]", sc::stringify::ToString(std::list<int>{1, 2, 3}));
  EXPECT_EQ("[1, 2, 3]", sc::stringify::ToString(std::deque<int>{1, 2, 3}));
  EXPECT_EQ("[1, 2, 3]", sc::stringify::ToString(std::array<int, 3>{1, 2, 3}));
  int values[] = {1, 2, 3};
  EXPECT_EQ("[1, 2, 3]", sc::stringify::ToString(values));
  EXPECT_EQ("[]", sc::stringify::ToString(std::vector<int>{}));
  EXPECT_EQ("[1]", sc::stringify::ToString(std::vector<int>{1}));
  EXPECT_EQ(R"(["a", "b"])",
            sc::stringify::ToString(std::vector<std::string>{"a", "b"}));
}

TEST(Stringify, MapContainers) {
  const std::map<std::string, std::vector<int>> value{{"x", {1, 2}},
                                                      {"y", {3}}};
  EXPECT_EQ(R"({"x": [1, 2], "y": [3]})", sc::stringify::ToString(value));
  EXPECT_EQ("{}", sc::stringify::ToString(std::map<int, int>{}));
  EXPECT_EQ(R"({"a": [1]})",
            sc::stringify::ToString(
                std::unordered_map<std::string, std::vector<int>>{{"a", {1}}}));
  EXPECT_EQ(R"({"k": {"n": [1]}})",
            sc::stringify::ToString(
                std::map<std::string, std::map<std::string, std::vector<int>>>{
                    {"k", {{"n", {1}}}}}));
}

TEST(Stringify, SetContainers) {
  EXPECT_EQ(R"({"a", "b"})",
            sc::stringify::ToString(std::set<std::string>{"a", "b"}));
  EXPECT_EQ("{}", sc::stringify::ToString(std::set<int>{}));
  EXPECT_EQ("{1}", sc::stringify::ToString(std::unordered_set<int>{1}));
}

TEST(Stringify, TupleLikeValues) {
  const auto tuple_value = std::tuple{1, std::string{"hi"}, 3.5};
  EXPECT_EQ(R"((1, "hi", 3.5))", sc::stringify::ToString(tuple_value));
  EXPECT_EQ(R"(("a", 2))",
            sc::stringify::ToString(std::pair<std::string, int>{"a", 2}));
  EXPECT_EQ("()", sc::stringify::ToString(std::tuple<>{}));
  EXPECT_EQ("((1, \"a\"), 2)", sc::stringify::ToString(std::tuple{
                                   std::tuple{1, std::string{"a"}}, 2}));
}

TEST(Stringify, OptionalAndVariant) {
  EXPECT_EQ(R"("v")", sc::stringify::ToString(std::optional<std::string>{"v"}));
  EXPECT_EQ("none", sc::stringify::ToString(std::optional<int>{}));
  EXPECT_EQ("1", sc::stringify::ToString(
                     std::optional<std::optional<int>>{std::optional<int>{1}}));
  EXPECT_EQ(R"("v")", sc::stringify::ToString(std::variant<int, std::string>{
                          std::in_place_type<std::string>, "v"}));
  EXPECT_EQ("[1, 2]",
            sc::stringify::ToString(
                std::variant<int, std::vector<int>>{std::vector<int>{1, 2}}));
}

TEST(Stringify, NestedValues) {
  const std::vector<std::vector<int>> sequence{{1}, {2, 3}};
  EXPECT_EQ("[[1], [2, 3]]", sc::stringify::ToString(sequence));
  const std::map<std::string, std::vector<std::tuple<int, char>>> value{
      {"x", {{1, 'a'}, {2, 'b'}}}};
  EXPECT_EQ(R"({"x": [(1, a), (2, b)]})", sc::stringify::ToString(value));
}

TEST(Stringify, DepthProtection) {
  static_assert(sc::stringify::kDefaultMaxDepth >= 32);
  const std::vector<std::vector<int>> value{{1}};
  EXPECT_EQ("[[...]]", sc::stringify::ToString(value, 2));
  NestedOptional<80>::type nested;
  FillNestedOptional<80>(nested);
  EXPECT_EQ("...", sc::stringify::ToString(nested));
}
