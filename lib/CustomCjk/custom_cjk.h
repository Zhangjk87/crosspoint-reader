#pragma once

#include <cstdint>

// Line-breaking and punctuation-spacing rules for Chinese that upstream does not have.
namespace custom_cjk {

inline bool noBreakBefore(const uint32_t cp) {
  switch (cp) {
    case '%':
    case 0x00B7:  // ·
    case 0x2026:  // …
    case 0x2030:  // ‰
    case 0x3005:  // 々
    case 0x301E:  // 〞
    case 0x30FB:  // ・
    case 0xFF05:  // ％
    case 0xFF5E:  // ～
    case 0xFF61:  // ｡
    case 0xFF63:  // ｣
    case 0xFF64:  // ､
      return true;
    default:
      return false;
  }
}

inline bool noBreakAfter(const uint32_t cp) {
  switch (cp) {
    case 0x301D:  // 〝
    case 0xFF04:  // ＄
    case 0xFF62:  // ｢
    case 0xFFE5:  // ￥
      return true;
    default:
      return false;
  }
}

inline bool isCurlyQuote(const uint32_t cp) { return cp >= 0x2018 && cp <= 0x201D; }

// Full-width punctuation with its blank half on the right.
inline bool blankOnRight(const uint32_t cp) {
  switch (cp) {
    case 0x2019:  // ’
    case 0x201D:  // ”
    case 0x3001:  // 、
    case 0x3002:  // 。
    case 0x3009:  // 〉
    case 0x300B:  // 》
    case 0x300D:  // 」
    case 0x300F:  // 』
    case 0x3011:  // 】
    case 0x3015:  // 〕
    case 0xFF01:  // ！
    case 0xFF09:  // ）
    case 0xFF0C:  // ，
    case 0xFF1A:  // ：
    case 0xFF1B:  // ；
    case 0xFF1F:  // ？
      return true;
    default:
      return false;
  }
}

// Full-width punctuation with its blank half on the left.
inline bool blankOnLeft(const uint32_t cp) {
  switch (cp) {
    case 0x2018:  // ‘
    case 0x201C:  // “
    case 0x3008:  // 〈
    case 0x300A:  // 《
    case 0x300C:  // 「
    case 0x300E:  // 『
    case 0x3010:  // 【
    case 0x3014:  // 〔
    case 0xFF08:  // （
      return true;
    default:
      return false;
  }
}

// True if the blank between two adjacent punctuation marks may lose half a character, as in 。”
inline bool isPunctuationPair(const uint32_t left, const uint32_t right) {
  if (isCurlyQuote(left) && isCurlyQuote(right)) return false;
  return (blankOnRight(left) && (blankOnRight(right) || blankOnLeft(right))) ||
         (blankOnLeft(left) && blankOnLeft(right));
}

// The change to the step from `left` to `right`, in the unit of the advances. Some fonts draw
// curly quotes at Latin width; those have no blank half to give.
inline int32_t squeeze(const uint32_t left, const int32_t leftAdvance, const uint32_t right,
                       const int32_t rightAdvance) {
  if (!isPunctuationPair(left, right)) return 0;
  if (isCurlyQuote(left)) return leftAdvance * 10 >= rightAdvance * 9 ? -leftAdvance / 2 : 0;
  // An opening mark before a narrow quote: the blank half would have been the quote's.
  if (blankOnLeft(left) && leftAdvance * 9 > rightAdvance * 10) return 0;
  if (left == 0xFF1F) return -leftAdvance * 2 / 5;  // ？ is wider than half a character
  return -leftAdvance / 2;
}

}  // namespace custom_cjk
