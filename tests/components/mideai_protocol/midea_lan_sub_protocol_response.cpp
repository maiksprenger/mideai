// Derived from midea-lan tests/devices/ac/message_ac_test.py (MIT), see midea_lan.md.
//
// Sub-protocol responses (0xBB): BB, length, 00, FF, FF, data type, then the data. midea-lan's tests of
// the whole response end the body in a byte it strips as the frame checksum (see visible() in
// midea_lan_helpers.h); its tests of SubProtocolBody pass the body as it is, as parse_sub_protocol here.

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "esphome/components/mideai_protocol/response.h"
#include "midea_lan_helpers.h"

namespace esphome::mideai_protocol::testing::midea_lan {

static constexpr FrameType QUERY = FrameType::FRAME_TYPE_QUERY;
static constexpr float TOLERANCE = 0.001f;

static std::vector<uint8_t> bb_body(size_t n, uint8_t data_type) {
  std::vector<uint8_t> body(n, 0);
  body[0] = 0xBB;
  body[5] = data_type;
  return body;
}

static void parse_sub(const std::vector<uint8_t> &data, State &state) {
  parse_sub_protocol(data.data(), data.size(), state);
}

// test_message_query_bb_0x20: basic status. Mode is an index into midea-lan's BB_AC_MODES, the target is
// (byte - 30) / 2. midea-lan checks values for mode, target, fan speed and follow me, and only that the
// others are decoded; their values here follow the comments on each byte.
TEST(MideaLanSubProtocolTest, BasicStatus) {
  std::vector<uint8_t> body = bb_body(100, 0x20);
  body[6] = 0b00110001;   // power, dry, turbo (boost)
  body[7] = 0b01000000;   // aux heat
  body[8] = 0b10000000;   // sleep
  body[11] = 2;           // mode index
  body[12] = 0x3C;        // target temperature
  body[13] = 127;         // fan speed
  body[14] = 0xB2;        // fixed byte 8 and follow me (0x80)
  body[31] = 0b01000100;  // timer, eco

  State state;
  EXPECT_EQ(parse_body(QUERY, body, state), ResponseType::RESPONSE_TYPE_SUB_PROTOCOL);
  EXPECT_TRUE(state.power_on);
  EXPECT_TRUE(state.dry);
  EXPECT_TRUE(state.turbo);
  EXPECT_TRUE(state.aux_heat);
  EXPECT_TRUE(state.sleep);
  EXPECT_EQ(state.operational_mode, 1);
  EXPECT_FLOAT_EQ(state.target_temperature, 15.0f);
  EXPECT_EQ(state.fan_speed, 127);
  EXPECT_TRUE(state.follow_me);
  EXPECT_TRUE(state.timer);
  EXPECT_TRUE(state.eco);

  body[11] = 10;  // not a mode index
  parse_body(QUERY, body, state);
  EXPECT_EQ(state.operational_mode, 0);
}

// test_message_query_bb_0x11_fresh_air: intake and exhaust are switched separately (byte 51 bits 0 and
// 1), with their speeds at 52 and 53
TEST(MideaLanSubProtocolTest, FreshAir) {
  std::vector<uint8_t> body = bb_body(56, 0x11);
  body[51] = 0x03;
  body[52] = 60;
  body[53] = 100;
  State state;
  parse_body(QUERY, body, state);
  EXPECT_TRUE(state.fresh_air_power);
  EXPECT_EQ(state.fresh_air, 60);
  EXPECT_TRUE(state.fresh_air_exhaust);
  EXPECT_EQ(state.fresh_air_exhaust_speed, 100);
}

// test_message_query_bb_short_basic_status: without the fresh air bytes, the basic fields still are read
TEST(MideaLanSubProtocolTest, ShortBasicStatus) {
  State state = marked_state();
  state.power_on = true;
  parse_body(QUERY, bb_body(22, 0x11), state);
  EXPECT_FALSE(state.power_on);
  EXPECT_EQ(state.fresh_air, MARK_U8);
  EXPECT_EQ(state.fresh_air_exhaust_speed, MARK_U8);
}

// test_captured_bb_0x11_fresh_air_response: model 23096633. The frame ends in the sub-protocol CRC-8 and
// checksum, then the frame checksum.
TEST(MideaLanSubProtocolTest, CapturedFreshAir) {
  State state;
  ParseResult result = parse_hex("aa5aac00000000000803bb5000ffff1101800000000057663200000000320001"
                                 "2800007804523266000400000000000000000000000000000000000000413c64"
                                 "0000002f000001e00000400003002828003000000000000046b7ef",
                                 state);
  EXPECT_EQ(result.error, FrameError::FRAME_ERROR_NONE);
  EXPECT_TRUE(state.fresh_air_power);
  EXPECT_EQ(state.fresh_air, 60);
  EXPECT_FALSE(state.fresh_air_exhaust);
  EXPECT_EQ(state.fresh_air_exhaust_speed, 100);
}

// A captured X11 notification with humidify on at a 50 % target. Its length byte and checksum do not
// match, so it is read as a payload.
static constexpr const char *HUMIDIFY = "aa3aac00000000000805bb3000ffff1101800000010453663200000000320001"
                                        "010001652c53326600040000000000000000000000000200627c";

// test_captured_bb_0x11_humidify_response: humidify is bit 0 of data byte 4 (frame byte 20)
TEST(MideaLanSubProtocolTest, CapturedHumidify) {
  std::vector<uint8_t> frame = from_hex(HUMIDIFY);
  State state;
  parse_frame_body(to_string(frame), state);
  EXPECT_TRUE(state.humidify);
  EXPECT_EQ(state.target_humidity, 50);

  frame[20] = 0x02;  // another switch bit stays set
  parse_frame_body(to_string(frame), state);
  EXPECT_FALSE(state.humidify);
  EXPECT_EQ(state.target_humidity, 50);
}

// test_captured_bb_0x11_humidify_zero_target: midea-lan reads a zero target as unknown (None); here that
// is 0
TEST(MideaLanSubProtocolTest, CapturedHumidifyZeroTarget) {
  std::vector<uint8_t> frame = from_hex(HUMIDIFY);
  frame[29] = 0x00;  // data byte 13
  State state;
  state.target_humidity = 40;
  parse_frame_body(to_string(frame), state);
  EXPECT_TRUE(state.humidify);
  EXPECT_EQ(state.target_humidity, 0);
}

// test_captured_bb_0x20_skips_humidify: X20 has the basic fields but not humidify
TEST(MideaLanSubProtocolTest, CapturedBasicStatusHasNoHumidify) {
  std::vector<uint8_t> frame = from_hex(HUMIDIFY);
  frame[15] = 0x20;
  State state = marked_state();
  parse_frame_body(to_string(frame), state);
  EXPECT_FALSE(state.humidify);
  EXPECT_EQ(state.target_humidity, MARK_U8);
}

// test_bb_0x11_short_body_skips_humidify: the target humidity is data byte 13; a body without it has no
// humidify either
TEST(MideaLanSubProtocolTest, HumidifyLengthGuard) {
  std::vector<uint8_t> data = bb_body(6 + 14, 0x11);
  data[6] = 0x01;
  data[6 + 4] = 0x01;
  data[6 + 13] = 0x32;
  State state = marked_state();
  parse_sub(data, state);
  EXPECT_TRUE(state.power_on);
  EXPECT_FALSE(state.humidify);
  EXPECT_EQ(state.target_humidity, MARK_U8);

  data.push_back(0x00);
  data[6 + 13] = 0x32;
  state = marked_state();
  parse_sub(data, state);
  EXPECT_TRUE(state.power_on);
  EXPECT_TRUE(state.humidify);
  EXPECT_EQ(state.target_humidity, 50);
}

// test_message_query_bb_0x10: indoor values. The temperature is little endian in hundredths, as midea-lan
// decodes it.
TEST(MideaLanSubProtocolTest, Indoor) {
  std::vector<uint8_t> body = bb_body(100, 0x10);
  body[13] = 0x77;
  body[14] = 0x88;
  body[36] = 60;
  body[86] = 0x31;  // SN8 flag
  State state;
  parse_body(QUERY, body, state);
  EXPECT_NEAR(state.indoor_temperature, 349.35f, TOLERANCE);
  EXPECT_EQ(state.indoor_humidity, 60);
  EXPECT_TRUE(state.sn8_flag);

  body[14] = 0x78;
  parse_body(QUERY, body, state);
  EXPECT_NEAR(state.indoor_temperature, 308.39f, TOLERANCE);
}

// test_message_query_bb_0x30: outdoor values
TEST(MideaLanSubProtocolTest, Outdoor) {
  std::vector<uint8_t> body = bb_body(100, 0x30);
  body[11] = 0x22;
  body[12] = 0x80;
  body[16] = 49;  // target compressor frequency
  body[17] = 47;  // compressor frequency
  State state;
  parse_body(QUERY, body, state);
  EXPECT_NEAR(state.outdoor_temperature, 328.02f, TOLERANCE);
  EXPECT_EQ(state.target_compressor_frequency, 49);
  EXPECT_EQ(state.compressor_frequency, 47);

  body[12] = 0x65;
  parse_body(QUERY, body, state);
  EXPECT_NEAR(state.outdoor_temperature, 258.9f, TOLERANCE);
}

// test_captured_bb_0x30_frequency_response: model 23096633
TEST(MideaLanSubProtocolTest, CapturedOutdoor) {
  State state;
  ParseResult result = parse_hex("aa6aac00000000000803bb6000ffff3000ff000000a60e8e12433131c000079b"
                                 "0000000000000000000000630000000000000000000000000000000000000000"
                                 "0000000000000000000000000000000000000000000000000000000000000000"
                                 "002f000000000000e5e6df",
                                 state);
  EXPECT_EQ(result.error, FrameError::FRAME_ERROR_NONE);
  EXPECT_EQ(state.target_compressor_frequency, 49);
  EXPECT_EQ(state.compressor_frequency, 49);
}

// test_short_subprotocol_bodies_skip_optional_fields
TEST(MideaLanSubProtocolTest, ShortBodies) {
  State state = marked_state();
  parse_sub(bb_body(14, 0x10), state);
  EXPECT_EQ(state.indoor_temperature, MARK_FLOAT);

  parse_sub(bb_body(12, 0x30), state);
  EXPECT_EQ(state.outdoor_temperature, MARK_FLOAT);
  EXPECT_EQ(state.compressor_frequency, MARK_U8);

  parse_sub(bb_body(7, 0x99), state);  // an unknown data type is left alone
}

// test_short_subprotocol_body_skips_follow_me_field: in a 15-byte body, byte 14 is a trailer, not data
// byte 8
TEST(MideaLanSubProtocolTest, ShortBodyHasNoFollowMe) {
  std::vector<uint8_t> data = bb_body(15, 0x20);
  data[6] = 0x01;
  data[13] = 102;
  data[14] = 0x80;
  State state;
  parse_sub(data, state);
  EXPECT_TRUE(state.power_on);
  EXPECT_FALSE(state.follow_me);
}

// test_short_bb_response_does_not_raise: 21 bytes are a sub-protocol response, without the optional
// indoor fields
TEST(MideaLanSubProtocolTest, ShortResponse) {
  for (uint8_t type : {0x10, 0x30}) {
    std::vector<uint8_t> body = bb_body(21, type);
    body.push_back(0x00);
    State state = marked_state();
    EXPECT_EQ(parse_body(QUERY, body, state), ResponseType::RESPONSE_TYPE_SUB_PROTOCOL) << int(type);
    if (type == 0x10) {
      EXPECT_EQ(state.indoor_humidity, MARK_U8);
      EXPECT_FALSE(state.sn8_flag);
    }
  }
}

// test_short_bb_response_stays_unparsed: 20 bytes are too short
TEST(MideaLanSubProtocolTest, TooShortResponse) {
  State state;
  EXPECT_NE(parse_body(QUERY, bb_body(21, 0x00), state), ResponseType::RESPONSE_TYPE_SUB_PROTOCOL);
}

// test_message_query_bb_unimplemented: data types 0x12 and 0x13 are not decoded
TEST(MideaLanSubProtocolTest, Unimplemented) {
  for (uint8_t type : {0x12, 0x13}) {
    State state;
    state.power_on = true;
    parse_body(QUERY, bb_body(100, type), state);
    EXPECT_TRUE(state.power_on) << int(type);
  }
}

}  // namespace esphome::mideai_protocol::testing::midea_lan
