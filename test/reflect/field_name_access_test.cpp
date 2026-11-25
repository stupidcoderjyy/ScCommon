//
// Created by jiangyuyun3 on 2026/11/16.
//

#include <gtest/gtest.h>

#include "reflect/field_access.h"

using namespace sc::reflect;

// clang-format off
// NOLINTBEGIN
namespace {
struct S1 { int a; };
namespace sub {
struct S2 { int a; S1 b; };
}
struct S3 { sub::S2 a; };
}
struct S4 { S3 s3; };
namespace sub2 {
struct S5 { S1 s1; };
}
// clang-format on
// NOLINTEND

TEST(FieldNameAccess, Test) {
  ASSERT_EQ("b", (GetFieldName<const sub::S2, 1>()));
  ASSERT_EQ("a", (GetFieldName<S1, 0>()));
  ASSERT_EQ("a", (GetFieldName<S3, 0>()));
  ASSERT_EQ("s3", (GetFieldName<S4, 0>()));
  ASSERT_EQ("s1", (GetFieldName<sub2::S5, 0>()));
}