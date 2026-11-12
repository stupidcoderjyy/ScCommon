//
// Created by jiangyuyun3 on 2026/11/2.
//

#ifndef SCCOMMON_SCANNER_ABILITIES_H
#define SCCOMMON_SCANNER_ABILITIES_H

#include <utility>

#ifdef ENABLE_SSE
#ifdef _MSC_VER
#include <nmmintrin.h>
#else
#include <x86intrin.h>
#endif
#endif

#ifdef _MSC_VER
#define ALIGNED(n) __declspec(align(n))
#else
#define ALIGNED(n) __attribute__((aligned(n)))
#endif

namespace sc::io {

template <typename S>
class ScannerAbilities {
 public:
#define COMPARE_CHARS(n)                          \
  if (CompareChars(sp[n], ranges)) [[unlikely]] { \
    self().Consume(n);                            \
    return static_cast<unsigned char>(sp[n]);     \
  }

  template <size_t N>
  int Approach(const char (&ranges)[N]) noexcept {
    if constexpr (N == 0) {
      return 0;
    }
    while (true) {
#ifdef ENABLE_SSE
      auto sp = self().Peek(16);
      if (sp.empty()) return 0;
      if (sp.size() == 16) {
        __m128i r16 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(ranges));
        __m128i b16 =
            _mm_loadu_si128(reinterpret_cast<const __m128i*>(sp.data()));
        const auto pos = _mm_cmpestri(
            r16, N, b16, 16,
            _SIDD_LEAST_SIGNIFICANT | _SIDD_CMP_EQUAL_ANY | _SIDD_UBYTE_OPS);
        self().Consume(pos);
        if (pos != 16) [[unlikely]] {
          return static_cast<unsigned char>(sp[pos]);
        }
        continue;
      }
#else
      auto sp = self().Peek(8);
      if (sp.empty()) return 0;
      if (sp.size() == 8) {
        COMPARE_CHARS(0);
        COMPARE_CHARS(1);
        COMPARE_CHARS(2);
        COMPARE_CHARS(3);
        COMPARE_CHARS(4);
        COMPARE_CHARS(5);
        COMPARE_CHARS(6);
        COMPARE_CHARS(7);
        self().Consume(8);
        continue;
      }
#endif
      for (size_t i = 0; i < sp.size(); ++i) [[unlikely]] {
        COMPARE_CHARS(i);
      }
      self().Consume(sp.size());
    }
  }

#undef COMPARE_CHARS

  template <size_t N>
  int Find(const char (&ranges)[N]) noexcept {
    auto ch = Approach(ranges);
    self().Consume(1);
    return ch;
  }

#define COMPARE_CHARS(n)                           \
  if (!CompareChars(sp[n], ranges)) [[unlikely]] { \
    self().Consume(n);                             \
    return static_cast<unsigned char>(sp[n]);      \
  }

  template <size_t N>
  int Skip(const char (&ranges)[N]) noexcept {
    if constexpr (N == 0) {
      return 0;
    }
    while (true) {
#ifdef ENABLE_SSE
      auto sp = self().Peek(16);
      if (sp.empty()) return 0;
      if (sp.size() == 16) {
        __m128i r16 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(ranges));
        __m128i b16 =
            _mm_loadu_si128(reinterpret_cast<const __m128i*>(sp.data()));
        const auto pos =
            _mm_cmpestri(r16, N, b16, 16,
                         _SIDD_LEAST_SIGNIFICANT | _SIDD_CMP_EQUAL_ANY |
                             _SIDD_NEGATIVE_POLARITY | _SIDD_UBYTE_OPS);
        self().Consume(pos);
        if (pos != 16) [[unlikely]] {
          return static_cast<unsigned char>(sp[pos]);
        }
        continue;
      }
#else
      auto sp = self().Peek(8);
      if (sp.empty()) return 0;
      if (sp.size() == 8) {
        COMPARE_CHARS(0);
        COMPARE_CHARS(1);
        COMPARE_CHARS(2);
        COMPARE_CHARS(3);
        COMPARE_CHARS(4);
        COMPARE_CHARS(5);
        COMPARE_CHARS(6);
        COMPARE_CHARS(7);
        self().Consume(8);
        continue;
      }
#endif
      for (size_t i = 0; i < sp.size(); ++i) [[unlikely]] {
        COMPARE_CHARS(i);
      }
      self().Consume(sp.size());
    }
  }

#undef COMPARE_CHARS

 private:
  template <size_t N>
  static bool CompareChars(char ch, const char (&ranges)[N]) noexcept {
    return CompareChars(ch, ranges, std::make_index_sequence<N>{});
  }

  template <size_t N, size_t... I>
  static bool CompareChars(char ch, const char (&ranges)[N],
                           std::index_sequence<I...>) noexcept {
    return ((ch == ranges[I]) || ...);
  }

  S& self() { return static_cast<S&>(*this); }
};

}  // namespace sc::io

#endif  // SCCOMMON_SCANNER_ABILITIES_H
