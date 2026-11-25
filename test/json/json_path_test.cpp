//
// Created by PC on 2026/11/15.
//

#include <gtest/gtest.h>

#include "json/path.h"

namespace sc::json {

TEST(JsonPath, Test) {
  {
    auto p = ""_p;
    ASSERT_EQ(0, p.kSize);
  }
  {
    auto p = "aa"_p;
    ASSERT_EQ(1, p.kSize);
    ASSERT_EQ("aa", p.parts[0]);
  }
  {
    auto p = "a"_p;
    ASSERT_EQ(1, p.kSize);
    ASSERT_EQ("a", p.parts[0]);
  }
  {
    auto p = "a.bb"_p;
    ASSERT_EQ(2, p.kSize);
    ASSERT_EQ("a", p.parts[0]);
    ASSERT_EQ("bb", p.parts[1]);
  }
  {
    auto p = "aa.b"_p;
    ASSERT_EQ(2, p.kSize);
    ASSERT_EQ("aa", p.parts[0]);
    ASSERT_EQ("b", p.parts[1]);
  }
}

}  // namespace sc::json