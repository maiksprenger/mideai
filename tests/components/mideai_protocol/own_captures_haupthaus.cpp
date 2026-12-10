// Captures from our own "Haupthaus" unit (docs/devices.md), see own_captures.md and docs/UART-TESTS.md.
//
// Group data queries sent with the raw_query test action, replies logged by ESPHome's uart debug. The unit
// was off, then switched to heat at 30 C with the room at 21 C and polled every 3 s for 12 minutes
// (2026-12-10). Frames are as received, header to checksum.

#include <gtest/gtest.h>

#include <cstdint>
#include <ostream>
#include <vector>

#include "esphome/components/mideai_protocol/response.h"
#include "test_helpers.h"

namespace esphome::mideai_protocol::testing::own_captures {

static ParseResult parse(const char *hex, State &state) {
  std::vector<uint8_t> frame = from_hex(hex);
  Capabilities capabilities;
  return parse_frame(frame.data(), frame.size(), state, capabilities);
}

// Group 5 answered in the 21-byte layout midea-lan calls diagnostic (C-09): header c1 21 01 45, the
// message id last. Off: no fan, no compressor. Byte 4 (humidity) is 0, this unit has no sensor.
// Bytes 14 and 15 (53 0e) read as 3667 compressor hours in midea-lan's model. Unverified: bytes 4 to 14
// of this reply equal the group 4 power reply byte for byte.
TEST(OwnCapturesHaupthausTest, GroupFiveOff) {
  State state;
  ParseResult result = parse("aa20ac00000000000203c12101450042fa2f000000000000530e00be8700c37fb4", state);
  EXPECT_EQ(result.error, FrameError::FRAME_ERROR_NONE);
  EXPECT_EQ(result.type, ResponseType::RESPONSE_TYPE_GROUP_5);
  EXPECT_EQ(state.outdoor_fan_target_speed, 0);
  EXPECT_EQ(state.compressor_current_runtime, 0);
  EXPECT_EQ(state.compressor_cumulative_hours, 3667);
  EXPECT_EQ(state.defrost_phase, DEFROST_PHASE_INACTIVE);
  EXPECT_FALSE(state.defrost);
  EXPECT_EQ(state.indoor_humidity, 0);
}

// About 10 s after switching to heat, byte 8 jumped from 0 to 100 (800 RPM) in one step and stayed there
// for the 12 minutes, while group 3 byte 10 ramped 15, 96, 99 (see GroupThree). A value that is there at
// once and does not move is the target, as midea-lan names it (C-09).
TEST(OwnCapturesHaupthausTest, GroupFiveHeating) {
  State state;
  ParseResult result = parse("aa20ac00000000000203c1210145005efa2f640000000000530e00be8700ce3573", state);
  EXPECT_EQ(result.error, FrameError::FRAME_ERROR_NONE);
  EXPECT_EQ(result.type, ResponseType::RESPONSE_TYPE_GROUP_5);
  EXPECT_EQ(state.outdoor_fan_target_speed, 800);
  EXPECT_EQ(state.compressor_current_runtime, 0);
  EXPECT_EQ(state.compressor_cumulative_hours, 3667);
  EXPECT_FALSE(state.defrost);
}

// Byte 13 counted up by one about every 64 s while heating, as midea-lan's compressor runtime in 64 s
// steps: 10 after about 11 minutes.
TEST(OwnCapturesHaupthausTest, GroupFiveRuntime) {
  State state;
  ParseResult result = parse("aa20ac00000000000203c1210145005afb2f64000000000a530e00be870041d658", state);
  EXPECT_EQ(result.error, FrameError::FRAME_ERROR_NONE);
  EXPECT_EQ(state.outdoor_fan_target_speed, 800);
  EXPECT_EQ(state.compressor_current_runtime, 640);
}

// Group 3 answered with a plain 03 as its group byte. Byte 10 is the outdoor fan speed it is running at:
// 0 while off, then 15, 96 and 99 (120, 768, 792 RPM) as the fan spun up, and 99 for the rest of the run,
// just below the target of 100 in group 5.
struct GroupThreeCase {
  const char *name;
  const char *frame;
  uint16_t actual_speed;
};

static void PrintTo(const GroupThreeCase &c, std::ostream *os) { *os << c.name; }

class OwnCapturesHaupthausGroupThreeTest : public ::testing::TestWithParam<GroupThreeCase> {};

TEST_P(OwnCapturesHaupthausGroupThreeTest, Decodes) {
  const GroupThreeCase &c = GetParam();
  State state;
  ParseResult result = parse(c.frame, state);
  EXPECT_EQ(result.error, FrameError::FRAME_ERROR_NONE);
  EXPECT_EQ(result.type, ResponseType::RESPONSE_TYPE_GROUP_3);
  EXPECT_EQ(state.outdoor_fan_actual_speed, c.actual_speed);
}

INSTANTIATE_TEST_SUITE_P(
    FanRamp, OwnCapturesHaupthausGroupThreeTest,
    ::testing::Values(
        GroupThreeCase{"off", "aa20ac00000000000203c1210103000000000000000000ad000000000000c49a3e", 0},
        GroupThreeCase{"starting, 11 s", "aa20ac00000000000203c12101030000000000080f0072a8b30000000000cd4454", 120},
        GroupThreeCase{"ramping, 19 s", "aa20ac00000000000203c1210103000000000008600072b2b30041000000d54ca8", 768},
        GroupThreeCase{"running, 28 s", "aa20ac00000000000203c1210103000000000008630072b1b30041000000decf1a", 792}));

}  // namespace esphome::mideai_protocol::testing::own_captures
