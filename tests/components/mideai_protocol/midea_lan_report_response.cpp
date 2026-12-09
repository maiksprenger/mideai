// Derived from midea-lan tests/devices/ac/message_ac_test.py (MIT), see midea_lan.md.
//
// Unrequested reports: state (0xA0), sensors (0xA1) and outdoor unit (0xA5). Bodies are synthetic unless
// stated, see visible() in midea_lan_helpers.h.

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <vector>

#include "esphome/components/mideai_protocol/response.h"
#include "midea_lan_helpers.h"

namespace esphome::mideai_protocol::testing::midea_lan {

static constexpr FrameType QUERY = FrameType::FRAME_TYPE_QUERY;
static constexpr FrameType REPORT = FrameType::FRAME_TYPE_REPORT;  // midea-lan: notify1
static constexpr FrameType NOTIFY = FrameType::FRAME_TYPE_NOTIFY;  // midea-lan: notify2
static constexpr float TOLERANCE = 0.001f;

// test_message_notify2_a0. midea-lan checks values for target, mode, fan, power saving and independent
// aux heat, and only that the others are decoded; their values here follow the comments on each byte.
TEST(MideaLanStateReportTest, Fields) {
  State state;
  parse_body(NOTIFY,
             body_of(19, {{0, 0xA0},
                          {1, 0b01011111},     // power on, target with 0.5
                          {2, 0b11100000},     // mode
                          {3, 0b01111111},     // fan speed
                          {7, 0b00001111},     // swing vertical and horizontal
                          {8, 0b00101000},     // turbo, power saving
                          {9, 0b00011101},     // smart eye, dry, aux heat, eco
                          {10, 0b01000011},    // sleep, natural wind
                          {11, 0b00001000},    // independent aux heat (0x08), PMV in the high nibble
                          {13, 0b00100000},    // full dust
                          {14, 0b00000001}}),  // comfort mode
             state);

  EXPECT_TRUE(state.power_on);
  EXPECT_FLOAT_EQ(state.target_temperature, 27.5f);  // (31 >> 1) - 4 + 16 + 0.5
  EXPECT_EQ(state.operational_mode, 7);
  EXPECT_EQ(state.fan_speed, 127);
  EXPECT_EQ(state.swing_mode, 0x0F);
  EXPECT_TRUE(state.turbo);
  EXPECT_TRUE(state.power_saving);
  // The state report has both smart eye (byte 9 bit 0x01) and independent aux heat (byte 11 bit 0x08),
  // midea-lan #1127
  EXPECT_TRUE(state.smart_eye);
  EXPECT_TRUE(state.independent_aux_heat);
  EXPECT_TRUE(state.dry);
  EXPECT_TRUE(state.aux_heat);
  EXPECT_TRUE(state.eco);
  EXPECT_TRUE(state.sleep);
  EXPECT_TRUE(state.natural_wind);
  EXPECT_TRUE(state.filter_alert);
  EXPECT_TRUE(state.comfort_mode);
}

// test_message_notify2_a0_short_body: midea-lan needs 18 bytes counting the CRC, a payload of 17
// CHANGED: midea-lan's body is 18 bytes; 17 here.
TEST(MideaLanStateReportTest, ShortBody) {
  State state = marked_state();
  state.power_on = true;
  parse_body(NOTIFY, body_of(17, {{0, 0xA0}}), state);
  EXPECT_TRUE(state.power_on);
  EXPECT_EQ(state.fan_speed, MARK_U8);
}

// test_message_notify2_a0_fresh_filter: the time used is at bytes 15 and 16 here, at 26 and 27 in the
// state response
TEST(MideaLanStateReportTest, FreshFilter) {
  State state;
  parse_body(NOTIFY, body_of(31, {{0, 0xA0}, {13, 0x40}, {15, 0x20}, {16, 0x02}, {24, 0x10}, {25, 0x01}}), state);
  EXPECT_EQ(state.fresh_filter_time_total, 0x0110);
  EXPECT_EQ(state.fresh_filter_time_use, 0x0220);
  EXPECT_TRUE(state.fresh_filter_timeout);
}

// test_message_notify1_a1: byte 18 holds the tenths, indoor in the low nibble, outdoor in the high one
TEST(MideaLanSensorReportTest, Temperatures) {
  std::vector<uint8_t> body = body_of(22, {{0, 0xA1}, {13, 100}, {14, 60}, {17, 50}, {18, 0xF3}});
  State state;
  EXPECT_EQ(parse_body(REPORT, body, state), ResponseType::RESPONSE_TYPE_SENSOR_REPORT);
  EXPECT_NEAR(state.indoor_temperature, 25.3f, TOLERANCE);  // (100 - 50) / 2 + 0.3
  EXPECT_NEAR(state.outdoor_temperature, 6.5f, TOLERANCE);  // (60 - 50) / 2 + 1.5
  EXPECT_EQ(state.indoor_humidity, 50);

  body[14] = 0xFF;
  parse_body(REPORT, body, state);
  EXPECT_TRUE(std::isnan(state.outdoor_temperature));

  body[13] = 48;
  body[14] = 40;
  parse_body(REPORT, body, state);
  EXPECT_NEAR(state.indoor_temperature, -1.3f, TOLERANCE);
  EXPECT_NEAR(state.outdoor_temperature, -6.5f, TOLERANCE);
}

// test_message_notify1_a1_short_body: a real 7-byte report from a 00000Q1B unit (sub type 44204)
TEST(MideaLanSensorReportTest, ShortBody) {
  State state = marked_state();
  parse_body(REPORT, {0xA1, 0x00, 0x03, 0x8A, 0x95, 0xB6, 0xC1, 0x02}, state);
  EXPECT_EQ(state.indoor_temperature, MARK_FLOAT);
  EXPECT_EQ(state.outdoor_temperature, MARK_FLOAT);
  EXPECT_EQ(state.indoor_humidity, MARK_U8);
}

// test_message_notify1_a1_body_length_boundary: midea-lan needs 18 bytes counting the CRC, a payload of
// 17. The humidity is byte 17, which a 17-byte payload does not have: there midea-lan reads the CRC.
// CHANGED: midea-lan's bodies are 18 and 19 bytes, with the humidity in the second; here 17 and 18 bytes,
// where the 18-byte one has no humidity, and a 19-byte one for the humidity.
TEST(MideaLanSensorReportTest, LengthBoundary) {
  State state = marked_state();
  parse_body(REPORT, body_of(17, {{0, 0xA1}}), state);
  EXPECT_EQ(state.indoor_temperature, MARK_FLOAT);

  parse_body(REPORT, body_of(18, {{0, 0xA1}, {13, 100}, {14, 60}}), state);
  EXPECT_FLOAT_EQ(state.indoor_temperature, 25.0f);
  EXPECT_FLOAT_EQ(state.outdoor_temperature, 5.0f);
  EXPECT_EQ(state.indoor_humidity, MARK_U8);

  parse_body(REPORT, body_of(19, {{0, 0xA1}, {13, 100}, {14, 60}, {17, 50}}), state);
  EXPECT_EQ(state.indoor_humidity, 50);
}

// TestMessageACResponseA5: payloads from a live unit, each with its CRC-8 and without the frame checksum,
// so parse_body() strips the CRC. Protocol version 2.
static const std::vector<uint8_t> A5_HEAT =
    from_hex("a539003900000000da07000000000000030050004b000075231900000000006692");
static const std::vector<uint8_t> A5_OFF =
    from_hex("a500000000000000da01000000000000030000004b0000824029000000000052bc");
static const std::vector<uint8_t> C1_GROUP_44 = from_hex("c1210144005eb8004b6200000000000000000000017a");
static const std::vector<uint8_t> C1_GROUP_41_OFF = from_hex("c121014100000001da055250424109000000000001a6");
static const std::vector<uint8_t> C0_OFF = from_hex("c00085147f7f003f00000066410900730000000000000030fa");

// test_a5_power_parsed
TEST(MideaLanOutdoorUnitReportTest, Heating) {
  State state;
  EXPECT_EQ(parse_body(REPORT, A5_HEAT, state), ResponseType::RESPONSE_TYPE_OUTDOOR_UNIT_REPORT);
  EXPECT_EQ(state.compressor_frequency, 57);
  EXPECT_FLOAT_EQ(state.real_time_power, 2010.0f);
  EXPECT_FLOAT_EQ(state.indoor_coil_temperature, 33.5f);
  EXPECT_FLOAT_EQ(state.outdoor_coil_temperature, -7.5f);
  EXPECT_EQ(state.discharge_pipe_temperature, 25);
}

// test_a5_power_off_is_zero
TEST(MideaLanOutdoorUnitReportTest, Off) {
  State state;
  parse_body(REPORT, A5_OFF, state);
  EXPECT_EQ(state.compressor_frequency, 0);
  EXPECT_FLOAT_EQ(state.real_time_power, 0.0f);
}

// test_a5_is_only_parsed_from_notify1
TEST(MideaLanOutdoorUnitReportTest, OnlyFromReports) {
  State state = marked_state();
  parse_body(QUERY, A5_HEAT, state);
  EXPECT_EQ(state.real_time_power, MARK_FLOAT);
}

// test_c1_group41_running_does_not_set_power, test_c1_group41_zero_has_no_message_power
TEST(MideaLanOutdoorUnitReportTest, GroupOneDoesNotSetPower) {
  std::vector<uint8_t> running = C1_GROUP_41_OFF;
  running[4] = 57;
  State state = marked_state();
  parse_body(QUERY, running, state);
  EXPECT_EQ(state.compressor_frequency, 57);
  EXPECT_EQ(state.real_time_power, MARK_FLOAT);

  state = marked_state();
  parse_body(QUERY, C1_GROUP_41_OFF, state);
  EXPECT_EQ(state.compressor_frequency, 0);
  EXPECT_EQ(state.real_time_power, MARK_FLOAT);
}

// test_c1_group44_power_is_parsed_normally
TEST(MideaLanOutdoorUnitReportTest, GroupFourPower) {
  State state;
  parse_body(QUERY, C1_GROUP_44, state);
  EXPECT_FLOAT_EQ(state.real_time_power, 0.0f);
}

// test_c0_power_off_does_not_reset_a5_power
TEST(MideaLanOutdoorUnitReportTest, StateDoesNotSetPower) {
  State state = marked_state();
  parse_body(QUERY, C0_OFF, state);
  EXPECT_EQ(state.real_time_power, MARK_FLOAT);
}

static void expect_untouched(const State &state) {
  EXPECT_EQ(state.real_time_power, MARK_FLOAT);
  EXPECT_EQ(state.compressor_frequency, MARK_U8);
  EXPECT_EQ(state.indoor_coil_temperature, MARK_FLOAT);
  EXPECT_EQ(state.outdoor_coil_temperature, MARK_FLOAT);
  EXPECT_EQ(state.discharge_pipe_temperature, MARK_U8);
}

// test_a5_dispatcher_short_body_skipped, test_a5_body_short_body_guard: midea-lan needs 27 bytes counting
// the CRC, a payload of 26; this one has 25
TEST(MideaLanOutdoorUnitReportTest, ShortBody) {
  std::vector<uint8_t> body = body_of(26, {{0, 0xA5}});
  State state = marked_state();
  parse_body(REPORT, body, state);
  expect_untouched(state);

  std::vector<uint8_t> payload = visible(body);
  state = marked_state();
  EXPECT_FALSE(parse_outdoor_unit_report(payload.data(), payload.size(), state));
  expect_untouched(state);
}

// test_a5_frequency_echo_mismatch_rejected: bytes 1 and 3 both hold the compressor frequency
TEST(MideaLanOutdoorUnitReportTest, FrequencyEchoMismatch) {
  std::vector<uint8_t> body = A5_HEAT;
  body[1] = 57;
  body[3] = 58;
  State state = marked_state();
  parse_body(REPORT, body, state);
  expect_untouched(state);
}

}  // namespace esphome::mideai_protocol::testing::midea_lan
