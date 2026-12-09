#pragma once

// Helpers for the tests derived from midea-lan (MIT), see midea_lan.md.

#include <cstdint>
#include <initializer_list>
#include <string_view>
#include <utility>
#include <vector>

#include "esphome/components/mideai_protocol/response.h"
#include "test_helpers.h"

namespace esphome::mideai_protocol::testing::midea_lan {

// midea-lan's tests build a response as header + body and strip the body's last byte. For a captured
// payload given with its CRC-8 that byte is the CRC, for a synthetic body a placeholder. What is left is
// the payload without CRC-8, as parse_frame passes it on. midea-lan's own length limits count the CRC,
// so they are one more than the payload lengths here (see midea_lan.md).
inline std::vector<uint8_t> visible(std::vector<uint8_t> body) {
  if (!body.empty())
    body.pop_back();
  return body;
}

inline ResponseType parse_body(FrameType frame_type, const std::vector<uint8_t> &body, State &state,
                               Capabilities &capabilities, const ParseOptions &options = {}) {
  std::vector<uint8_t> payload = visible(body);
  return parse_payload(frame_type, payload.data(), payload.size(), state, capabilities, options);
}

inline ResponseType parse_body(FrameType frame_type, const std::vector<uint8_t> &body, State &state,
                               const ParseOptions &options = {}) {
  Capabilities capabilities;
  return parse_body(frame_type, body, state, capabilities, options);
}

// A body of n zero bytes with some bytes set, as midea-lan's tests build them.
inline std::vector<uint8_t> body_of(size_t n, std::initializer_list<std::pair<size_t, uint8_t>> set) {
  std::vector<uint8_t> body(n, 0);
  for (auto [index, value] : set)
    body[index] = value;
  return body;
}

// The payload of a captured frame: without header and frame checksum, as midea-lan reads it, so it keeps
// the CRC-8. For captured frames whose length byte or checksum does not match. Its callers decode
// properties and sub-protocol responses, which go by their own lengths and counts (and sub-protocol
// responses have no frame CRC-8), so the extra byte does not matter there.
inline std::vector<uint8_t> frame_body(std::string_view hex) {
  std::vector<uint8_t> frame = from_hex(hex);
  return {frame.begin() + 10, frame.end() - 1};
}

inline ResponseType parse_frame_body(std::string_view hex, State &state, const ParseOptions &options = {}) {
  std::vector<uint8_t> frame = from_hex(hex);
  std::vector<uint8_t> payload(frame.begin() + 10, frame.end() - 1);
  Capabilities capabilities;
  return parse_payload(static_cast<FrameType>(frame[9]), payload.data(), payload.size(), state, capabilities, options);
}

}  // namespace esphome::mideai_protocol::testing::midea_lan
