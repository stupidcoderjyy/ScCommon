//
// Created by jiangyuyun3 on 2026/11/2.
//

#include "io/scanner_abilities.h"

#include "gtest/gtest.h"
#include "io/buffered_scanner.h"
#include "io/string_byte_source.h"

using namespace sc::io;

TEST(ScannerAbilitiesTest, ApproachShort) {
  auto src = StringByteSource("abcdef");
  auto scanner = MakeBufferedScanner(src);

  ASSERT_EQ('\0', scanner.Approach("123"));
  ASSERT_EQ('a', scanner.Approach("abc"));
  ASSERT_EQ('b', scanner.Approach("bcd"));
  ASSERT_EQ('c', scanner.Approach("_+c"));
}

TEST(ScannerAbilitiesTest, ApproachLong) {
  auto src = StringByteSource("++++++++++++++++++abcdefg++++123");
  auto scanner = MakeBufferedScanner(src);

  auto cp = scanner.Save();
  ASSERT_EQ('1', scanner.Approach("123"));
  scanner.Restore(cp);
  ASSERT_EQ('3', scanner.Approach("_=3"));
  scanner.Restore(cp);
  ASSERT_EQ('a', scanner.Approach("abc"));
  scanner.Restore(cp);
  ASSERT_EQ('b', scanner.Approach("bcd"));
}