//
// Created by jiangyuyun3 on 2026/11/17.
//

#include "stringify.hpp"

#include <gtest/gtest.h>

#include <deque>
#include <unordered_set>

using namespace sc::stringify;

TEST(StringifyTest, String) {
  std::vector v1{'1', '2'};
  std::span v2 = v1;
  std::array v3{'1', '2'};
  std::string v4{'1', '2'};
  auto v5{"12"};
  std::string_view v6{};
  const char* v7{};
  ASSERT_EQ(R"("12")", ToString(v1));
  ASSERT_EQ(R"("12")", ToString(v2));
  ASSERT_EQ(R"("12")", ToString(v3));
  ASSERT_EQ(R"("12")", ToString(v4));
  ASSERT_EQ(R"("12")", ToString(v5));
  ASSERT_EQ(R"("")", ToString(v6));
  ASSERT_EQ(R"(null)", ToString(v7));
}

TEST(StringifyTest, Range) {
  std::vector v1{1, 2, 3};
  std::deque v2{1.5};
  std::initializer_list<int> v3{};
  std::set v4{1, 2, 3};
  std::unordered_set<int> v5{};
  std::span v6 = v1;
  std::unordered_map<int, std::string_view> v7{{1, "a"}, {2, "b"}};
  std::map<int, std::string_view> v8{{1, "a"}, {2, "b"}};
  ASSERT_EQ("[1, 2, 3]", ToString(v1));
  ASSERT_EQ("[1.5]", ToString(v2));
  ASSERT_EQ("[]", ToString(v3));
  ASSERT_EQ("{1, 2, 3}", ToString(v4));
  ASSERT_EQ("{}", ToString(v5));
  ASSERT_EQ("[1, 2, 3]", ToString(v6));
  const auto v7_str = ToString(v7);
  ASSERT_TRUE(v7_str == R"({1:"a", 2:"b"})" || v7_str == R"({2:"b", 1:"a"})");
  ASSERT_EQ(R"({1:"a", 2:"b"})", ToString(v8));
}

TEST(StringifyTest, Tuple) {
  std::tuple v1{1, std::vector{0.5, 2.5}, "123"};
  ASSERT_EQ(R"({1, [0.5, 2.5], "123"})", ToString(v1));
}

TEST(StringifyTest, Aggregate) {
  struct A {
    int a{1};
    std::vector<double> b{0.5, 2.5};
    std::string_view c{"123"};
  };
  ASSERT_EQ(R"({a:1, b:[0.5, 2.5], c:"123"})", ToString(A{}));
  ASSERT_EQ(R"({1, [0.5, 2.5], "123"})", ToString<NoFieldName>(A{}));
}

TEST(StringifyTest, Optional) {
  std::optional<std::string> v1{"aa"};
  std::optional<std::string> v2{};
  ASSERT_EQ(R"("aa")", ToString(v1));
  ASSERT_EQ(R"(nullopt)", ToString(v2));
}

TEST(StringifyTest, Variant) {
  std::variant<int, std::string> v1{"aa"};
  ASSERT_EQ(R"("aa")", ToString(v1));
  v1 = 1;
  ASSERT_EQ(R"(1)", ToString(v1));
}

TEST(StringifyTest, Enum) {
  enum class Enum { kTest };
  std::variant<int, std::string> v1{"aa"};
  ASSERT_EQ(R"(kTest)", ToString(Enum::kTest));
  ASSERT_EQ(R"(0)", ToString<NoEnumName>(Enum::kTest));
}

TEST(StringifyTest, Pointer) {
  std::string v{"aa"};
  ASSERT_EQ(R"("aa")", ToString(&v));
  int* v2 = nullptr;
  ASSERT_EQ(R"(nullptr)", ToString(v2));
  ASSERT_EQ(R"(nullptr)", ToString(nullptr));
}
