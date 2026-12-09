#pragma once

#include <cstdint>
#include <string_view>
#include <vector>

#include "esphome/components/mideai_protocol/frame.h"

namespace esphome::mideai_protocol::testing {

// Bytes from a hex string such as "aa1eac00". Test data only, so it does not check its input.
inline std::vector<uint8_t> from_hex(std::string_view hex) {
  auto nibble = [](char c) -> uint8_t {
    if (c >= '0' && c <= '9')
      return c - '0';
    if (c >= 'a' && c <= 'f')
      return c - 'a' + 10;
    return c - 'A' + 10;
  };
  std::vector<uint8_t> bytes;
  for (size_t i = 0; i + 1 < hex.size(); i += 2)
    bytes.push_back(static_cast<uint8_t>(nibble(hex[i]) << 4 | nibble(hex[i + 1])));
  return bytes;
}

inline std::vector<uint8_t> to_vector(const Frame &frame) {
  return {frame.data.begin(), frame.data.begin() + frame.size};
}

// Bytes [begin, end) of a frame. A negative end counts from the end, as in Python slices.
inline std::vector<uint8_t> slice(const Frame &frame, int begin, int end) {
  int size = static_cast<int>(frame.size);
  if (end < 0)
    end += size;
  if (end < begin)
    return {};
  return {frame.data.begin() + begin, frame.data.begin() + end};
}

}  // namespace esphome::mideai_protocol::testing
