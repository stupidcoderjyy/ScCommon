//
// Created by PC on 2026/10/30.
//

#pragma once

#include <gtest/gtest.h>

#include <format>
#include <map>

#include "common/index_list.h"
#include "reflect.hpp"

#ifndef JSON_TYPE
#error "missing JSON_TYPE"
#endif
#ifndef JSON_TEST_NAME
#error "missing JSON_TEST_NAME"
#endif

#define JSON_CONCAT_I(lhs, rhs) lhs##rhs
#define JSON_CONCAT(lhs, rhs) JSON_CONCAT_I(lhs, rhs)
#define JSON_TEST(suite, name) TEST(suite, JSON_CONCAT(name, JSON_TEST_NAME))

using J = JSON_TYPE;

namespace sc::json {

template <typename J>
struct TypeTraitsTest {
  using Maker = TypedJsonMaker<J>;
  using Traits = JsonTypeTraits<J>;

  template <JsonType T, typename... Arg>
  static bool TestSameType(Arg&&... arg) {
    return Traits::template Is<T>(
        Maker::template Make<T>(std::forward<Arg>(arg)...));
  }

  template <JsonType T, typename I>
  static bool TestNumeric(I&& val) {
    return Traits::template Is<T>(
        Maker::template Make<T>(std::forward<I>(val)));
  }

  template <JsonType T1, JsonType T2>
  static bool TestNonNumeric() {
    return Traits::template Is<T1>(Maker::template Make<T2>());
  }
};

static constexpr std::tuple kTestNums{std::numeric_limits<int64_t>::min(),
                                      std::numeric_limits<int>::min(),
                                      0,
                                      std::numeric_limits<int>::max(),
                                      std::numeric_limits<unsigned>::max(),
                                      std::numeric_limits<int64_t>::max(),
                                      std::numeric_limits<uint64_t>::max()};

using Numeric = NumericMap::KTypes;
using NonNumeric = TypeList<Object, Array, String, Bool, Null>;

JSON_TEST(TypeTraits, Traits) {
  using Test = TypeTraitsTest<J>;
  NonNumeric::ForEach([&]<JsonType T1> {
    NonNumeric::ForEach([&]<JsonType T2> {
      bool b1 = Test::TestNonNumeric<T1, T2>();
      bool b2 = std::is_same_v<T1, T2>;
      ASSERT_EQ(b1, b2) << std::format("Get<{}>({}) should be {}",
                                       reflect::TypeName<T1>(),
                                       reflect::TypeName<T2>(), b2);
    });
  });
  constexpr std::array<std::array<uint8_t, 7>, 5> kMatrix{{
      // i64min imin zero imax umax i64max u64max
      {0, 1, 1, 1, 0, 0, 0},  // i
      {0, 0, 1, 1, 1, 0, 0},  // u
      {1, 1, 1, 1, 1, 1, 0},  // i64
      {0, 0, 1, 1, 1, 1, 1},  // u64
      {1, 1, 1, 1, 1, 1, 1},  // double
  }};
  Numeric::ForEach([&]<JsonType T> {
    IndexList<7>::ForEach([&]<size_t I> {
      bool result = Test::TestNumeric<T>(get<I>(kTestNums));
      bool supposed = static_cast<bool>(kMatrix[Numeric::IndexOf<T>()][I]);
      ASSERT_EQ(result, supposed)
          << std::format("Get<{}>({:#x}) should be {}", reflect::TypeName<T>(),
                         get<I>(kTestNums), !result);
    });
  });
}

template <typename J>
struct AccessTraitsTest {
  using Maker = TypedJsonMaker<J>;
  using Traits = JsonAccessTraits<J>;

  template <JsonType T>
  static void Test(JsonAccessTypeMap::GetV<T> val) {
    auto j = Maker::template Make<T>(val);
    auto actual = Traits::template Get<T>(j);
    ASSERT_EQ(val, actual);
  }

  template <JsonType T>
  static void TestMinMax() {
    using V = JsonAccessTypeMap::GetV<T>;
    auto min = std::numeric_limits<V>::min();
    auto max = std::numeric_limits<V>::max();
    Test<T>(min);
    Test<T>(max);
  }
};

JSON_TEST(AccessTraits, Traits) {
  using Test = AccessTraitsTest<J>;
  Test::TestMinMax<Int>();
  Test::TestMinMax<Uint>();
  Test::TestMinMax<Int64>();
  Test::TestMinMax<Uint64>();
  Test::TestMinMax<Double>();
  Test::Test<String>("aaa");
  Test::Test<Bool>(true);
}

static constexpr std::string_view kJsonChild{R"(
{
  "a1": {
    "b1": [
      {
        "c1": 1
      },
      2
    ]
  },
  "a2": 3,
  "a3": {
    "b2": 4
  }
}
)"};

JSON_TEST(PathAccess, Paths) {
  JsonOwner<J> owner(kJsonChild);
  JsonView view(owner);
  ASSERT_EQ(3, view.View("a2"_p).GetInt());
  ASSERT_EQ(4, view.View("a3.b2"_p).GetInt());
  ASSERT_TRUE(view.View(""_p));
  ASSERT_ANY_THROW(view.View("no.such.path"_p));
  ASSERT_NO_THROW(view.View<MuteError>("no.such.path"_p));
}

static constexpr std::string_view kJsonSeq{R"(
{
  "a": [1, 2, 3],
  "b": [1, 2],
  "c": [1]
}
)"};

JSON_TEST(PutTypeTest, Seq) {
  JsonOwner<J> owner(kJsonSeq);
  JsonView<J, MuteError, EnumByName> view(owner);
  auto v1 = view.Get<std::vector<int>>("a"_p);
  ASSERT_EQ(3, v1.size());
  ASSERT_EQ(1, v1[0]);
  ASSERT_EQ(2, v1[1]);
  ASSERT_EQ(3, v1[2]);
  auto v2 = view.Get<std::array<int, 2>>("b"_p);
  ASSERT_EQ(2, v2.size());
  ASSERT_EQ(1, v2[0]);
  ASSERT_EQ(2, v2[1]);
  std::span v3{v2.data() + 1, 1};
  view.Put("c"_p, v3);
  ASSERT_EQ(2, v2.size());
  ASSERT_EQ(1, v2[1]);
}

static constexpr std::string_view kJsonMap{R"(
{ "a": 1, "b": 2, "c": 3 }
)"};

JSON_TEST(PutTypeTest, Map) {
  JsonOwner<J> owner(kJsonMap);
  JsonView view(owner);
  auto v1 = view.Get<std::map<std::string, int>>(""_p);
  ASSERT_EQ(3, v1.size());
  ASSERT_EQ(1, v1["a"]);
  ASSERT_EQ(2, v1["b"]);
  ASSERT_EQ(3, v1["c"]);
  auto v2 = view.Get<std::map<std::string_view, int>>(""_p);
  ASSERT_EQ(3, v2.size());
  ASSERT_EQ(1, v2["a"]);
  ASSERT_EQ(2, v2["b"]);
  ASSERT_EQ(3, v2["c"]);
}

static constexpr std::string_view kJsonAggregate{R"(
{ "a": 1, "b": 2.5, "c": "3", "a2": 5 }
)"};

struct Aggregate {
  int a;
  double b;
  std::string c;
};

JSON_TEST(PutTypeTest, Aggregate) {
  JsonOwner<J> owner(kJsonAggregate);
  JsonView view(owner);
  {
    auto [a, b, c] = view.Get<Aggregate>(""_p);
    ASSERT_EQ(1, a);
    ASSERT_DOUBLE_EQ(2.5, b);
    ASSERT_EQ("3", c);
  }
  {
    auto [a, b, c] = view.Get<Aggregate, FieldByAlias>(""_p);
    ASSERT_EQ(5, a);
    ASSERT_DOUBLE_EQ(2.5, b);
    ASSERT_EQ("3", c);
  }
}

enum class Enum { kA = 2 };

static constexpr std::string_view kJsonEnum{R"(
{ "a": "kA", "b": 2 }
)"};

JSON_TEST(PutTypeTest, Enum) {
  JsonOwner<J> owner(kJsonEnum);
  {
    JsonView<J, EnumByName> view(owner);
    auto e = view.Get<Enum>("a"_p);
    ASSERT_EQ(Enum::kA, e);
    ASSERT_ANY_THROW((void)view.Get<Enum>("b"_p));
  }
  {
    JsonView<J, MuteError> view(owner);
    auto e = view.Get<Enum>("b"_p);
    ASSERT_EQ(Enum::kA, e);
    ASSERT_NO_THROW((void)view.Get<Enum>("a"_p));
  }
}

static constexpr std::string_view kJsonOptional{R"(
{ "a": 1 }
)"};

JSON_TEST(PutTypeTest, Optional) {
  JsonOwner<J> owner(kJsonOptional);
  JsonView view(owner);
  auto v = view.Get<std::optional<int>>("a"_p);
  ASSERT_EQ(1, *v);
  ASSERT_NO_THROW((void)view.Get<std::optional<int>>("b"_p));
  ASSERT_EQ(1, *v);
}

static constexpr std::string_view kJsonTuple{R"(
{ "a": [1, "2", 3.0] }
)"};

JSON_TEST(PutTypeTest, Tuple) {
  JsonOwner<J> owner(kJsonTuple);
  JsonView view(owner);
  auto v = view.Get<std::tuple<int, std::string, double>>("a"_p);
  ASSERT_EQ(1, std::get<0>(v));
  ASSERT_EQ("2", std::get<1>(v));
  ASSERT_DOUBLE_EQ(3.0, std::get<2>(v));
}

static constexpr std::string_view kJsonArrayView{R"(
{ "a": [1, 2, 3] }
)"};

JSON_TEST(ArrayView, View) {
  JsonOwner<J> owner(kJsonArrayView);
  JsonView view(owner);
  std::vector<int> vec;
  for (auto v : view.ViewArray("a"_p)) {
    vec.push_back(v.GetInt());
  }
  ASSERT_EQ(3, vec.size());
  ASSERT_EQ(1, vec[0]);
  ASSERT_EQ(2, vec[1]);
  ASSERT_EQ(3, vec[2]);
}

static constexpr std::string_view kJsonObjectView{R"(
{ "a": 1, "b": 2, "c": 3 }
)"};

JSON_TEST(ObjectView, View) {
  JsonOwner<J> owner(kJsonObjectView);
  JsonView view(owner);
  std::map<std::string_view, int> pairs;
  for (auto [name, value] : view.ViewObject(""_p)) {
    pairs.try_emplace(name, value.GetInt());
  }
  ASSERT_EQ(3, pairs.size());
  ASSERT_EQ(1, pairs["a"]);
  ASSERT_EQ(2, pairs["b"]);
  ASSERT_EQ(3, pairs["c"]);
}

static constexpr std::string_view kJsonWriteOwner{R"(
{ "a": 1 }
)"};

JSON_TEST(WriteMixin, Owner) {
  JsonOwner<J> owner;
  JsonWriter writer(owner);
  JsonOwner<J> temp(kJsonWriteOwner);
  writer[""_p] = temp;
  writer["c.d"_p] = temp;
  JsonView view(owner);
  auto a = view.Get<int>("a"_p);
  ASSERT_EQ(1, a);
  a = view.Get<int>("c.d.a"_p);
  ASSERT_EQ(1, a);
}

JSON_TEST(WriteMixin, Seq1) {
  JsonOwner<J> owner;
  JsonWriter writer(owner);
  std::vector vec{1, 2, 3};
  writer["a"_p] = vec;
  JsonView view(owner);
  auto vec2 = view.Get<std::vector<int>>("a"_p);
  ASSERT_EQ(3, vec2.size());
  ASSERT_EQ(1, vec2[0]);
  ASSERT_EQ(2, vec2[1]);
  ASSERT_EQ(3, vec2[2]);
}

static constexpr std::string_view kJsonWriteSeq{R"(
{ "a": 1 }
)"};

JSON_TEST(WriteMixin, Seq2) {
  JsonOwner<J> owner;
  JsonWriter writer(owner);
  std::vector<JsonOwner<J>> vec;
  for (size_t i = 0; i < 3; ++i) {
    JsonOwner<J> temp;
    JsonWriter w(temp);
    w["a"_p] = 1;
    vec.push_back(std::move(temp));
  }
  writer["a"_p] = std::span{vec};
  std::cout << owner << std::endl;
  JsonView view(owner);  // NOLINT MSVC v142的bug
  for (auto av : view.ViewArray("a"_p)) {
    ASSERT_EQ(1, av.View("a"_p).GetInt());
  }
}

JSON_TEST(WriteMixin, Map1) {
  JsonOwner<J> owner;
  JsonWriter writer(owner);
  std::map<int, std::map<char, int>> map;
  map[1] = {{'a', 1}, {'b', 2}};
  writer[""_p] = map;
  std::cout << owner << std::endl;
  JsonView view(owner);
  auto map2 = view.Get<std::map<std::string, std::map<std::string, int>>>(""_p);
  ASSERT_EQ(1, map2.size());
  ASSERT_EQ(1, map2["1"]["a"]);
  ASSERT_EQ(2, map2["1"]["b"]);
}

JSON_TEST(WriteMixin, Map2) {
  JsonOwner<J> owner;
  JsonWriter writer(owner);
  std::map<std::string, int> map;
  map["a"] = 1;
  map["b"] = 2;
  writer[""_p] = map;
  std::cout << owner << std::endl;
  JsonView view(owner);
  auto map2 = view.Get<std::map<std::string, int>>(""_p);
  ASSERT_EQ(map, map2);
}

JSON_TEST(WriteMixin, String) {
  JsonOwner<J> owner;
  JsonWriter writer(owner);
  writer["a"_p] = "a";
  writer["b"_p] = std::string{"b"};
  writer["c"_p] = std::string_view{"c"};
  std::cout << owner << std::endl;
  JsonView view(owner);
  ASSERT_EQ("a", view.Get<std::string_view>("a"_p));
  ASSERT_EQ("b", view.Get<std::string_view>("b"_p));
  ASSERT_EQ("c", view.Get<std::string_view>("c"_p));
}

struct Aggregate2 {
  int a{2};
  std::string b{"123"};
};

JSON_TEST(WriteMixin, Aggregate1) {
  JsonOwner<J> owner;
  JsonWriter<J, FieldByAlias> writer(owner);
  writer["a"_p] = Aggregate2{};
  std::cout << owner << std::endl;
  JsonView view(owner);
  auto a = view.Get<int>("a.a2"_p);
  auto b = view.Get<std::string>("a.b"_p);
  ASSERT_EQ(2, a);
  ASSERT_EQ("123", b);
}

JSON_TEST(WriteMixin, Aggregate2) {
  JsonOwner<J> owner;
  JsonWriter writer(owner);
  writer[""_p] = Aggregate2{};
  std::cout << owner << std::endl;
  JsonView view(owner);
  auto agg = view.Get<Aggregate2>(""_p);
  ASSERT_EQ(2, agg.a);
  ASSERT_EQ("123", agg.b);
}

enum class Enum2 { kA = 2 };

JSON_TEST(WriteMixin, Enum) {
  JsonOwner<J> owner;
  JsonWriter writer(owner);
  writer["a"_p] = Enum2::kA;
  writer.Write<EnumByName>("b"_p, Enum2::kA);
  std::cout << owner << std::endl;
  JsonView view(owner);
  auto e = view.Get<Enum2>("a"_p);
  auto sv = view.Get<std::string_view>("b"_p);
  ASSERT_EQ(Enum2::kA, e);
  ASSERT_EQ("kA", sv);
}

JSON_TEST(WriteMixin, Optional) {
  JsonOwner<J> owner;
  JsonWriter writer(owner);
  std::optional o1{1};
  std::optional<int> o2{};
  writer["a"_p] = o1;
  writer["b"_p] = o2;
  writer.Write<NullOnNoValue>("c"_p, o2);
  std::cout << owner << std::endl;
  JsonView view(owner);
  auto i1 = view.Get<int>("a"_p);
  ASSERT_EQ(1, i1);
  ASSERT_ANY_THROW((void)view.Get<int>("b"_p));
  ASSERT_TRUE(view.View("c"_p).IsNull());
}

JSON_TEST(WriteMixin, Tuple) {
  JsonOwner<J> owner;
  JsonWriter writer(owner);
  std::tuple t{1, "a"};
  writer["a"_p] = t;
  std::cout << owner << std::endl;
  JsonView view(owner);
  auto t2 = view.Get<std::tuple<int, std::string_view>>("a"_p);
  ASSERT_EQ(1, std::get<0>(t2));
  ASSERT_EQ("a", std::get<1>(t2));
}

}  // namespace sc::json

REGISTER_ALIAS(sc::json::Aggregate, a, a2)
REGISTER_ALIAS(sc::json::Aggregate2, a, a2)
