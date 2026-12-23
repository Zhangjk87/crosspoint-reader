#pragma once

#include <cstdint>

// Line-breaking rules for Chinese that upstream CjkBreaks does not have.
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

}  // namespace custom_cjk
