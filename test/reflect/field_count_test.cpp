//
// Created by jiangyuyun3 on 2026/11/16.
//

#include "reflect/field_count.h"

#include <gtest/gtest.h>

using namespace sc::reflect;

// clang-format off
namespace {
struct S0 {};
struct S1 { int a; };
struct S2 { int a; std::string b; };
struct S3 { int a; std::string b; S1 c; };
struct S4 { int a; std::string b; S1 c; S3 d; };
}
// clang-format on

TEST(FieldCount, Test) {
  ASSERT_EQ(0, CountFields<S0>());
  ASSERT_EQ(1, CountFields<S1>());
  ASSERT_EQ(2, CountFields<S2>());
  ASSERT_EQ(3, CountFields<S3>());
  ASSERT_EQ(4, CountFields<S4>());
}
