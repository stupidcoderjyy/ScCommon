//
// Created by jiangyuyun3 on 2026/11/17.
//

#include "reflect/enum_access.h"

#include <gtest/gtest.h>

#include <format>

#include "reflect/enum_access_detail.h"
#include "stringify/stringify.h"

using namespace sc::reflect;

// NOLINTBEGIN
// clang-format on
namespace {
enum A { kA1 = 3, kA2 = 1, kA3 = 2 };
enum class B { kB1 = 3, kB2 = 1, kB3 = 2 };
}  // namespace
enum C { kC1 = 3, kC2 = 1, kC3 = 2 };
enum class D { kD1 = 3, kD2 = 1, kD3 = 2 };
// clang-format off
// NOLINTEND

TEST(ParseEnumValName, Test) {
  ASSERT_EQ("kA1", detail::ParseEnumValName<kA1>());
  ASSERT_EQ("kB1", detail::ParseEnumValName<B::kB1>());
  ASSERT_EQ("kC1", detail::ParseEnumValName<kC1>());
  ASSERT_EQ("kD1", detail::ParseEnumValName<D::kD1>());
  ASSERT_EQ("", detail::ParseEnumValName<detail::CastEnumValue<A>(-1)>());
  ASSERT_EQ("", detail::ParseEnumValName<detail::CastEnumValue<B>(-1)>());
  ASSERT_EQ("", detail::ParseEnumValName<detail::CastEnumValue<C>(-1)>());
  ASSERT_EQ("", detail::ParseEnumValName<detail::CastEnumValue<D>(-1)>());
}

TEST(EnumInfo, TestA) {
  const auto& [entries, count] = detail::kEnumInfos<A>;
  ASSERT_EQ(3, count);
  ASSERT_EQ("kA2", entries[0].name);
  ASSERT_EQ("kA3", entries[1].name);
  ASSERT_EQ("kA1", entries[2].name);
  ASSERT_EQ(0, entries[0].index);
  ASSERT_EQ(1, entries[1].index);
  ASSERT_EQ(2, entries[2].index);
  ASSERT_EQ(kA2, entries[0].value);
  ASSERT_EQ(kA3, entries[1].value);
  ASSERT_EQ(kA1, entries[2].value);
}

TEST(EnumInfo, TestB) {
  const auto& [entries, count] = detail::kEnumInfos<B>;
  ASSERT_EQ(3, count);
  ASSERT_EQ("kB2", entries[0].name);
  ASSERT_EQ("kB3", entries[1].name);
  ASSERT_EQ("kB1", entries[2].name);
  ASSERT_EQ(0, entries[0].index);
  ASSERT_EQ(1, entries[1].index);
  ASSERT_EQ(2, entries[2].index);
  ASSERT_EQ(B::kB2, entries[0].value);
  ASSERT_EQ(B::kB3, entries[1].value);
  ASSERT_EQ(B::kB1, entries[2].value);
}

TEST(EnumInfo, TestC) {
  const auto& [entries, count] = detail::kEnumInfos<C>;
  ASSERT_EQ(3, count);
  ASSERT_EQ("kC2", entries[0].name);
  ASSERT_EQ("kC3", entries[1].name);
  ASSERT_EQ("kC1", entries[2].name);
  ASSERT_EQ(0, entries[0].index);
  ASSERT_EQ(1, entries[1].index);
  ASSERT_EQ(2, entries[2].index);
  ASSERT_EQ(kC2, entries[0].value);
  ASSERT_EQ(kC3, entries[1].value);
  ASSERT_EQ(kC1, entries[2].value);
}

TEST(EnumInfo, TestD) {
  const auto& [entries, count] = detail::kEnumInfos<D>;
  ASSERT_EQ(3, count);
  ASSERT_EQ("kD2", entries[0].name);
  ASSERT_EQ("kD3", entries[1].name);
  ASSERT_EQ("kD1", entries[2].name);
  ASSERT_EQ(0, entries[0].index);
  ASSERT_EQ(1, entries[1].index);
  ASSERT_EQ(2, entries[2].index);
  ASSERT_EQ(D::kD2, entries[0].value);
  ASSERT_EQ(D::kD3, entries[1].value);
  ASSERT_EQ(D::kD1, entries[2].value);
}