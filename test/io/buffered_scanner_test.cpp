//
// Created by PC on 2026/11/2.
//

#include "io/buffered_scanner.h"

#include <gtest/gtest.h>

#include "cmd/cmd_loop.h"
#include "io/string_byte_source.h"

using namespace sc::io;
using namespace std::string_view_literals;

TEST(BufferedScannerTest, Ensure1) {
  StringByteSource source("1234");
  auto scanner = MakeBufferedScanner<2>(source);
  // 无预载 + 当前B + 未结束 + 移动
  ASSERT_EQ(1, scanner.Ensure<true>(1));
  ASSERT_EQ(1, scanner.buf_load_count());
  ASSERT_EQ(1, scanner.buf_gen());
}

TEST(BufferedScannerTest, Ensure2) {
  StringByteSource source("1234");
  auto scanner = MakeBufferedScanner<2>(source);
  // 无预载 + 当前B + 未结束 + 不移动
  ASSERT_EQ(1, scanner.Ensure<false>(1));
  ASSERT_EQ(1, scanner.buf_load_count());
  ASSERT_EQ(1, scanner.buf_gen());
}

TEST(BufferedScannerTest, Ensure3) {
  StringByteSource source("12345");
  auto scanner = MakeBufferedScanner<3>(source);
  // 无预载 + 当前B + 已结束
  scanner.Consume(4);
  ASSERT_EQ(1, scanner.Ensure<true>(1));
  ASSERT_EQ(2, scanner.buf_load_count());
  ASSERT_EQ(2, scanner.buf_gen());
}

TEST(BufferedScannerTest, Ensure4) {
  StringByteSource source("123");
  auto scanner = MakeBufferedScanner<2>(source);
  // 无预载 + 当前A + 未结束
  scanner.Consume(2);
  // 此时next_=2, 未触发B加载
  ASSERT_EQ(1, scanner.Ensure<true>(1));
  ASSERT_EQ(2, scanner.buf_load_count());
  ASSERT_EQ(2, scanner.buf_gen());
}

TEST(BufferedScannerTest, Ensure5) {
  StringByteSource source("1234");
  auto scanner = MakeBufferedScanner<6>(source);
  // 无预载 + 当前A + 已结束
  scanner.Consume(2);
  ASSERT_EQ(2, scanner.Ensure<true>(3));
  ASSERT_EQ(1, scanner.buf_load_count());
  ASSERT_EQ(1, scanner.buf_gen());
}

TEST(BufferedScannerTest, Ensure6) {
  StringByteSource source("12345678");
  auto scanner = MakeBufferedScanner<2>(source);
  // 有预载 + 当前A + 未结束
  scanner.Consume(1);
  scanner.Ensure<false>(2);
  ASSERT_EQ(2, scanner.Ensure<true>(2));
  ASSERT_EQ(2, scanner.buf_load_count());
  ASSERT_EQ(2, scanner.buf_gen());
}

TEST(BufferedScannerTest, CheckPoint1) {
  StringByteSource source("123456");
  auto scanner = MakeBufferedScanner<2>(source);
  scanner.Consume(3);
  auto [off1, gen1] = scanner.Save();
  scanner.Peek();  // 在B区触发预载，原B区失效
  ASSERT_TRUE(scanner.Restore({.offset = off1, .gen = gen1}));
}

TEST(BufferedScannerTest, CheckPoint2) {
  StringByteSource source("123456");
  auto scanner = MakeBufferedScanner<2>(source);
  scanner.Consume(3);
  auto [off1, gen1] = scanner.Save();
  ASSERT_EQ(3, off1);
  ASSERT_EQ(2, gen1);
  scanner.Consume(2);  // B区越界
  auto [off2, gen2] = scanner.Save();
  ASSERT_EQ(1, off2);
  ASSERT_EQ(3, gen2);
  ASSERT_TRUE(scanner.Restore({.offset = off1, .gen = gen1}));
}

TEST(BufferedScannerTest, Capture) {
  StringByteSource source("123456789");
  auto scanner = MakeBufferedScanner<3>(source);
  auto p1 = scanner.Save();
  scanner.Consume(2);
  auto p2 = scanner.Save();
  ASSERT_EQ("", scanner.Capture(p1, p1));
  ASSERT_EQ("12", scanner.Capture(p1, p2));
  scanner.Consume(2);
  auto p3 = scanner.Save();
  ASSERT_EQ("34", scanner.Capture(p2, p3));
  ASSERT_EQ("1234", scanner.Capture(p1, p3));
  ASSERT_EQ("34", scanner.CaptureSegment(p2, p3));
  ASSERT_EQ("1234", scanner.CaptureSegment(p1, p3));
  scanner.Consume(3);
  auto p4 = scanner.Save();
  ASSERT_EQ("", scanner.Capture(p1, p4));
  ASSERT_EQ("567", scanner.Capture(p3, p4));
  scanner.Consume(1);
  auto p5 = scanner.Save();
  ASSERT_EQ("", scanner.Capture(p1, p5));
  ASSERT_EQ("5678", scanner.Capture(p3, p5));
  ASSERT_EQ("8", scanner.Capture(p4, p5));
}
