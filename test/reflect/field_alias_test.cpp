//
// Created by jiangyuyun3 on 2026/11/16.
//

#include "reflect/field_alias.h"

#include <gtest/gtest.h>

using namespace sc::reflect;

struct A {};

REGISTER_ALIAS(A, a, aa, bb, b, cc, ccc);

TEST(FieldAlias, Test) {
  ASSERT_EQ("aa", detail::MapFieldNameToAlias<A>("a"));
  ASSERT_EQ("b", detail::MapFieldNameToAlias<A>("bb"));
  ASSERT_EQ("ccc", detail::MapFieldNameToAlias<A>("cc"));
  ASSERT_EQ("a", detail::MapFieldAliasToName<A>("aa"));
  ASSERT_EQ("bb", detail::MapFieldAliasToName<A>("b"));
  ASSERT_EQ("cc", detail::MapFieldAliasToName<A>("ccc"));
}