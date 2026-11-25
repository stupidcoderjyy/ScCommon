//
// Created by jiangyuyun3 on 2026/11/16.
//

#include "reflect/field_index_access.h"

#include <gtest/gtest.h>

using namespace sc::reflect;

// clang-format off
namespace {
struct S1 { int a; };
struct S2 { int a; S1 b; };
}
// clang-format on

TEST(FieldIndexAccess, Test) {
  S1 s1{};
  detail::GetFieldRef<S1, 0>(s1) = 1;
  ASSERT_EQ(1, s1.a);
  S2 s2{};
  detail::GetFieldRef<S2, 1>(s2) = s1;
  ASSERT_EQ(1, s2.b.a);
}