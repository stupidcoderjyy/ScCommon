//
// Created by PC on 2026/11/2.
//

#include "io/buffered_scanner.h"

#include <gtest/gtest.h>

#include "io/string_byte_source.h"

using namespace sc::io;
using namespace std::string_view_literals;

TEST(BufferedScannerTest, Ensure1) {
  StringByteSource source("12345");
  auto scanner = MakeBufferedScanner<2>(source);
  ASSERT_EQ(1, scanner.buf_load_count());
  ASSERT_EQ(1, scanner.Ensure(1));
  ASSERT_EQ(2, scanner.Ensure(2));
  ASSERT_EQ(3, scanner.Ensure(3));
  ASSERT_EQ(2, scanner.buf_load_count());
  ASSERT_EQ(4, scanner.Ensure(4));
  ASSERT_EQ(4, scanner.Ensure(5));
}

TEST(BufferedScannerTest, Ensure2) {
  StringByteSource source("12345");
  auto scanner = MakeBufferedScanner<2>(source);
  scanner.Ensure(4);
  ASSERT_EQ(3, scanner.Consume(3));
  ASSERT_EQ(2, scanner.buf_load_count());
  ASSERT_EQ(1, scanner.Ensure(1));
  ASSERT_EQ(2, scanner.Ensure(2));
  ASSERT_EQ(3, scanner.buf_load_count());
  ASSERT_EQ(2, scanner.Ensure(3));
  ASSERT_EQ(2, scanner.Ensure(4));
  ASSERT_EQ(2, scanner.Ensure(5));
}

static bool Compare(std::string_view s1, std::span<char> span) {
  return s1 == std::string_view(span.data(), span.size());
}

TEST(BufferedScannerTest, Peek1) {
  StringByteSource source("12345");
  auto scanner = MakeBufferedScanner<2>(source);
  ASSERT_TRUE(Compare("", scanner.Peek(0)));
  ASSERT_TRUE(Compare("1", scanner.Peek(1)));
  ASSERT_TRUE(Compare("12", scanner.Peek(2)));
  ASSERT_TRUE(Compare("12", scanner.Peek(3)));
}

TEST(BufferedScannerTest, Peek2) {
  StringByteSource source("12345");
  auto scanner = MakeBufferedScanner<2>(source);
  scanner.Ensure(3);
  scanner.Consume(3);
  ASSERT_TRUE(Compare("", scanner.Peek(0)));
  ASSERT_TRUE(Compare("4", scanner.Peek(1)));
  ASSERT_TRUE(Compare("45", scanner.Peek(2)));
  ASSERT_EQ(3, scanner.buf_load_count());
  ASSERT_EQ(3, scanner.buf_gen());
  ASSERT_TRUE(Compare("45", scanner.Peek(2)));
  ASSERT_TRUE(Compare("45", scanner.Peek(3)));
}

TEST(BufferedScannerTest, Peek3) {
  StringByteSource source("1");
  auto scanner = MakeBufferedScanner<2>(source);
  ASSERT_TRUE(Compare("", scanner.Peek(0)));
  ASSERT_TRUE(Compare("1", scanner.Peek(1)));
  ASSERT_TRUE(Compare("1", scanner.Peek(2)));
  ASSERT_TRUE(Compare("1", scanner.Peek(3)));
  ASSERT_TRUE(Compare("1", scanner.Peek(4)));
}

TEST(BufferedScannerTest, Consume) {
  StringByteSource source("123456");
  auto scanner = MakeBufferedScanner<2>(source);
  scanner.Ensure(4);
  ASSERT_EQ(4, scanner.Consume(4));
  ASSERT_EQ(2, scanner.buf_load_count());
  ASSERT_EQ(2, scanner.buf_gen());
  ASSERT_EQ(0, scanner.Consume(1));
  scanner.Ensure(2);
  ASSERT_EQ(1, scanner.Consume(1));
  ASSERT_EQ(3, scanner.buf_load_count());
  ASSERT_EQ(3, scanner.buf_gen());
}

TEST(BufferedScannerTest, Empty) {
  StringByteSource source("");
  auto scanner = MakeBufferedScanner<2>(source);
  ASSERT_EQ(0, scanner.Ensure(1));
  ASSERT_EQ(0, scanner.Ensure(2));
  ASSERT_EQ(0, scanner.Ensure(3));
  ASSERT_EQ(0, scanner.Ensure(4));
  ASSERT_EQ(0, scanner.Consume(1));
  ASSERT_EQ(0, scanner.Consume(999));
  ASSERT_TRUE(Compare("", scanner.Peek(0)));
}

TEST(BufferedScannerTest, CheckPoint1) {
  StringByteSource source("123456");
  auto scanner = MakeBufferedScanner<2>(source);
  auto [off1, gen1] = scanner.Save();
  ASSERT_EQ(0, off1);
  ASSERT_EQ(1, gen1);
  scanner.Consume(1);
  auto [off2, gen2] = scanner.Save();
  ASSERT_EQ(1, off2);
  ASSERT_EQ(1, gen2);
  ASSERT_TRUE(scanner.Restore({.offset = off1, .gen = gen1}));
  auto [off3, gen3] = scanner.Save();
  ASSERT_EQ(0, off3);
  ASSERT_EQ(1, gen3);
}

TEST(BufferedScannerTest, CheckPoint2) {
  StringByteSource source("123456");
  auto scanner = MakeBufferedScanner<2>(source);
  auto [off1, gen1] = scanner.Save();
  ASSERT_EQ(0, off1);
  ASSERT_EQ(1, gen1);
  scanner.Ensure(4);
  scanner.Consume(2);
  auto [off2, gen2] = scanner.Save();
  ASSERT_EQ(2, off2);
  ASSERT_EQ(2, gen2);
  ASSERT_TRUE(scanner.Restore({.offset = off1, .gen = gen1}));
  auto [off3, gen3] = scanner.Save();
  ASSERT_EQ(0, off3);
  ASSERT_EQ(1, gen3);
}

TEST(BufferedScannerTest, CheckPoint3) {
  StringByteSource source("123456");
  auto scanner = MakeBufferedScanner<2>(source);
  scanner.Ensure(4);
  scanner.Consume(3);
  auto [off1, gen1] = scanner.Save();
  ASSERT_EQ(3, off1);
  ASSERT_EQ(2, gen1);
  scanner.Ensure(2);
  scanner.Consume(2);
  auto [off2, gen2] = scanner.Save();
  ASSERT_EQ(1, off2);
  ASSERT_EQ(3, gen2);
  ASSERT_TRUE(scanner.Restore({.offset = off1, .gen = gen1}));
  auto [off3, gen3] = scanner.Save();
  ASSERT_EQ(3, off3);
  ASSERT_EQ(2, gen3);
}