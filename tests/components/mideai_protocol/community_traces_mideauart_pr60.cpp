// Trace from a comment by WookyDO on dudanov/MideaUART#60, see community_traces.md.
//
// Bosch Climate 7000i CL7000iU W 35 E (Midea display board EU-KFR35G/BP3N8Y-OPBU(R)), on its UART, with
// MideaUART at maiksprenger/MideaUART@7e58943. The comment gives the start of the follow me frame and the
// bytes of the state response that change; the whole frames were not posted.

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "esphome/components/mideai_protocol/command.h"
#include "esphome/components/mideai_protocol/response.h"
#include "test_helpers.h"

namespace esphome::mideai_protocol::testing::community_traces {

// "Frame sent: AA 19 AC B5 00 00 00 00 08 03 41 21 00 FF 01 5A 00 ... (20.0 C)". The unit answered with a
// state response and used the temperature for more than 10 minutes, resent every 60 s.
// CONFLICT (C-22, decided): MideaUART sends 41 21 in a 0x19 frame, with the length XOR the device type in
// header byte 3 (0x19 ^ 0xAC = 0xB5) and protocol version 8. We send the state query with the temperature,
// 41 81 00 ff 01 T, as Midea's wall controller, with byte 3 and the version as the original Midea module
// (C-17, C-16). authors_first_dimstal_unit accepts both forms (own_captures_authors_first_dimstal_unit.cpp).
TEST(CommunityTracesMideaUartPr60Test, FollowMeFrame) {
  SetFollowMeTemperatureCommand command;
  command.temperature = 20.0f;
  Frame frame = command.to_frame(1);
  ASSERT_GE(frame.size, 16u);
  EXPECT_EQ(slice(frame, 0, 16), from_hex("aa21ac00000000000003418100ff015a"));
  EXPECT_EQ(frame.size, 0x22u);
}

// "The indoor temperature (byte 21) changes from 0x5E to 0x5A (20.0 C) immediately, and bytes 18/19
// change from 00 00 to 80 80 while Follow Me is active." Frame bytes 18, 19 and 21 are payload bytes 8, 9
// and 11. Only those bytes are known; the others are 0 here.
TEST(CommunityTracesMideaUartPr60Test, FollowMeState) {
  std::vector<uint8_t> payload(23, 0);
  payload[0] = 0xC0;
  payload[8] = 0x80;
  payload[9] = 0x80;  // not decoded; msmart-ng reads no bit 7 in byte 9
  payload[11] = 0x5A;
  State state;
  Capabilities capabilities;
  EXPECT_EQ(parse_payload(FrameType::FRAME_TYPE_QUERY, payload.data(), payload.size(), state, capabilities),
            ResponseType::RESPONSE_TYPE_STATE);
  EXPECT_TRUE(state.follow_me);
  EXPECT_FLOAT_EQ(state.indoor_temperature, 20.0f);

  // Before follow me
  payload[8] = 0x00;
  payload[9] = 0x00;
  payload[11] = 0x5E;
  parse_payload(FrameType::FRAME_TYPE_QUERY, payload.data(), payload.size(), state, capabilities);
  EXPECT_FALSE(state.follow_me);
  EXPECT_FLOAT_EQ(state.indoor_temperature, 22.0f);
}

}  // namespace esphome::mideai_protocol::testing::community_traces
