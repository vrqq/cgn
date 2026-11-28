#pragma once

#include <cstdint>
#include <string>

namespace boost {
namespace locale {
namespace conv {

template <typename CharOut, typename CharIn>
std::basic_string<CharOut> utf_to_utf(const CharIn* input) {
  std::basic_string<CharOut> output;
  for (std::size_t index = 0; input[index] != 0; ++index) {
    uint32_t codepoint = static_cast<uint16_t>(input[index]);
    if (codepoint >= 0xd800 && codepoint <= 0xdbff) {
      const uint32_t low = static_cast<uint16_t>(input[++index]);
      codepoint = 0x10000 + ((codepoint - 0xd800) << 10) + (low - 0xdc00);
    }
    if (codepoint <= 0x7f) {
      output.push_back(static_cast<CharOut>(codepoint));
    } else if (codepoint <= 0x7ff) {
      output.push_back(static_cast<CharOut>(0xc0 | (codepoint >> 6)));
      output.push_back(static_cast<CharOut>(0x80 | (codepoint & 0x3f)));
    } else if (codepoint <= 0xffff) {
      output.push_back(static_cast<CharOut>(0xe0 | (codepoint >> 12)));
      output.push_back(static_cast<CharOut>(0x80 | ((codepoint >> 6) & 0x3f)));
      output.push_back(static_cast<CharOut>(0x80 | (codepoint & 0x3f)));
    } else {
      output.push_back(static_cast<CharOut>(0xf0 | (codepoint >> 18)));
      output.push_back(static_cast<CharOut>(0x80 | ((codepoint >> 12) & 0x3f)));
      output.push_back(static_cast<CharOut>(0x80 | ((codepoint >> 6) & 0x3f)));
      output.push_back(static_cast<CharOut>(0x80 | (codepoint & 0x3f)));
    }
  }
  return output;
}

} // namespace conv
} // namespace locale
} // namespace boost
