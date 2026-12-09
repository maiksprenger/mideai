// Derived from msmart-ng msmart/device/AC/test_command.py (MIT), see msmart_ng.md.

#include <gtest/gtest.h>

#include <cstdint>
#include <string_view>
#include <vector>

#include "esphome/components/mideai_protocol/response.h"
#include "test_helpers.h"

namespace esphome::mideai_protocol::testing::msmart_ng {

static ParseResult parse(std::string_view hex) {
  std::vector<uint8_t> frame = from_hex(hex);
  State state;
  Capabilities capabilities;
  return parse_frame(frame.data(), frame.size(), state, capabilities);
}

// TestResponseConstruct.test_invalid_checksum
TEST(MsmartNgFrameTest, RejectsBadChecksum) {
  ParseResult result = parse("aa14ac00000000000303b10109000001003c0000FF");
  EXPECT_EQ(result.error, FrameError::FRAME_ERROR_CHECKSUM);
  EXPECT_EQ(result.type, ResponseType::RESPONSE_TYPE_NONE);
}

// TestResponseConstruct.test_properties_response_invalid_crc: properties responses are accepted with
// a bad payload CRC, other responses are not.
// https://github.com/mill1000/midea-ac-py/issues/101#issuecomment-1994824924
TEST(MsmartNgFrameTest, AcceptsBadCrcOnPropertiesOnly) {
  // Made-up state response with a bad CRC
  ParseResult state = parse("aa22ac00000000000303c0014566000000300010045eff00000000000000000069aa0c");
  EXPECT_EQ(state.error, FrameError::FRAME_ERROR_PAYLOAD_CRC);
  EXPECT_EQ(state.type, ResponseType::RESPONSE_TYPE_NONE);

  ParseResult properties = parse("aa14ac00000000000303b10109000001003c000042");
  EXPECT_EQ(properties.error, FrameError::FRAME_ERROR_NONE);
  EXPECT_EQ(properties.type, ResponseType::RESPONSE_TYPE_PROPERTIES);
}

// TestResponseConstruct.test_short_packet
// https://github.com/mill1000/midea-msmart/issues/234#issuecomment-3299199631
TEST(MsmartNgFrameTest, RejectsShortFrame) {
  ParseResult result = parse("01000000");
  EXPECT_EQ(result.error, FrameError::FRAME_ERROR_TOO_SHORT);
  EXPECT_EQ(result.type, ResponseType::RESPONSE_TYPE_NONE);
}

// TestResponseConstruct.test_invalid_device_type: a commercial AC (0xCC) frame
// https://github.com/mill1000/midea-ac-py/issues/374#issuecomment-3240831784
TEST(MsmartNgFrameTest, RejectsOtherDeviceType) {
  ParseResult result = parse(
      "aa63cc0000000000000301fe00000043005000728c8000bc00728c728c808000010141ff010203000603010000000000000001000103"
      "010000000000000000000001000100010000000000000000000000000001000200000100000101000102ff02ffa2");
  EXPECT_EQ(result.error, FrameError::FRAME_ERROR_DEVICE_TYPE);
  EXPECT_EQ(result.type, ResponseType::RESPONSE_TYPE_NONE);
}

}  // namespace esphome::mideai_protocol::testing::msmart_ng
