//
// Created by jiangyuyun3 on 2026/11/16.
//

#include "reflect/field_access.h"

#include <gtest/gtest.h>

using namespace sc::reflect;

struct A {
  int a{1};
  std::string b{"test"};
  double c{1.5};
};

TEST(FieldAccess, Test) {
  A a{};
  ForEachField<A>(a, [](std::string_view name, auto& ref) {
    std::cout << name << ": " << ref << std::endl;
  });
}