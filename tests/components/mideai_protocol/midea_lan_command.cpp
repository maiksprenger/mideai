// Derived from midea-lan tests/devices/ac/message_ac_test.py (MIT), see midea_lan.md.
//
// midea-lan compares a command's body without message id and CRC-8 (`body[:-2]`), which is
// slice(frame, 10, -3) here.

#include <gtest/gtest.h>

#include <cstdint>
#include <initializer_list>
#include <ostream>
#include <string>
#include <utility>
#include <vector>

#include "esphome/components/mideai_protocol/command.h"
#include "esphome/components/mideai_protocol/frame.h"
#include "midea_lan_helpers.h"

namespace esphome::mideai_protocol::testing::midea_lan {

static std::vector<uint8_t> body(const Frame &frame) { return slice(frame, 10, -3); }

// TestMessageQuery.test_query_body
// CONFLICT: msmart-ng (msmart_ng_command.cpp, FramesGetStateCommand) sends
// 41 81 00 ff 03 ff 00 02 00.. 03, 21 bytes, with the temperature type in byte 7. midea-lan sends
// 41 81 00 ff and 16 zero bytes. To be settled by captures of the original Wi-Fi module.
TEST(MideaLanCommandTest, GetState) {
  EXPECT_EQ(to_string(body(GetStateCommand{}.to_frame(1))), "418100ff00000000000000000000000000000000");
}

// TestCapabilitiesQuery
TEST(MideaLanCommandTest, GetCapabilities) {
  EXPECT_EQ(body(GetCapabilitiesCommand{false}.to_frame(1)), from_hex("b50100"));
  EXPECT_EQ(body(GetCapabilitiesCommand{true}.to_frame(1)), from_hex("b5010101"));
}

// TestMessageA0Query.test_a0_query_body: id, query, message id, CRC-8
TEST(MideaLanCommandTest, GetStateReport) {
  Frame frame = GetStateReportCommand{false}.to_frame(1);
  EXPECT_EQ(slice(frame, 10, 12), from_hex("a0a7"));
  EXPECT_EQ(slice(frame, 10, -1).size(), 4u);
}

// TestMessageA0Query.test_a0_long_query_body
TEST(MideaLanCommandTest, GetStateReportLong) {
  std::vector<uint8_t> expected(20, 0);
  expected[0] = 0xA0;
  EXPECT_EQ(body(GetStateReportCommand{true}.to_frame(1)), expected);
}

// TestGroupDataQuery.test_group_query_body, TestGroupZeroQuery, TestHumidityQuery, TestPowerQuery:
// midea-lan compares the body without its CRC-8 (`body[:-1]`).
// CONFLICT: midea-lan sends 41 21 01 4g 00 01 and the CRC-8, with no message id. msmart-ng sends 20
// bytes (41 21 01 4g and zeros), then a message id and the CRC-8 (msmart_ng_command.cpp).
class MideaLanGroupQueryTest : public ::testing::TestWithParam<uint8_t> {};

TEST_P(MideaLanGroupQueryTest, Encodes) {
  const uint8_t group = GetParam();
  Frame frame = GetGroupDataCommand{group}.to_frame(1);
  EXPECT_EQ(slice(frame, 10, -2),
            (std::vector<uint8_t>{0x41, 0x21, 0x01, static_cast<uint8_t>(0x40 | group), 0x00, 0x01}));
}

INSTANTIATE_TEST_SUITE_P(Groups, MideaLanGroupQueryTest, ::testing::Values(0, 1, 2, 3, 4, 5, 7));

// TestGroupOneQuery.test_query_body: the whole body with its CRC-8.
// CONFLICT: as MideaLanGroupQueryTest.
TEST(MideaLanCommandTest, GetGroupOneExact) {
  EXPECT_EQ(to_string(slice(GetGroupDataCommand{1}.to_frame(1), 10, -1)), "4121014100013c");
}

// TestToggleDisplay.test_toggle_disply_body. midea-lan's default is no beep.
TEST(MideaLanCommandTest, ToggleDisplay) {
  EXPECT_EQ(to_string(body(ToggleDisplayCommand{false}.to_frame(1))), "410200ff02000200000000000000000000000000");
  EXPECT_EQ(to_string(body(ToggleDisplayCommand{true}.to_frame(1))), "414200ff02000200000000000000000000000000");
}

// TestNewProtocolQuery

static std::vector<uint8_t> get_properties(std::initializer_list<PropertyId> ids) {
  GetPropertiesCommand command;
  for (PropertyId id : ids)
    EXPECT_TRUE(command.add(id));
  return body(command.to_frame(1));
}

// test_new_protocol_default_query_body: midea-lan's 8 default properties, in its order
TEST(MideaLanCommandTest, GetDefaultProperties) {
  EXPECT_EQ(to_string(get_properties({PropertyId::PROPERTY_ID_BREEZE_AWAY, PropertyId::PROPERTY_ID_BREEZELESS,
                                      PropertyId::PROPERTY_ID_INDOOR_HUMIDITY, PropertyId::PROPERTY_ID_SCREEN_DISPLAY,
                                      PropertyId::PROPERTY_ID_FRESH_AIR_ALT, PropertyId::PROPERTY_ID_FRESH_AIR,
                                      PropertyId::PROPERTY_ID_SWING_LR_ANGLE, PropertyId::PROPERTY_ID_SWING_UD_ANGLE})),
            "b108420018001500170033024b000a000900");
}

// test_new_protocol_caps_query1_with_rate_select, _with_self_clean, _with_multiple_properties (midea-lan
// sorts by id), test_new_protocol_caps_query2_independent_properties, test_new_protocol_caps_query_empty_subset,
// and TestCapabilityBodyParsing.test_b5_sound_presence_yields_true_capability (count 1)
TEST(MideaLanCommandTest, GetProperties) {
  EXPECT_EQ(to_string(get_properties({PropertyId::PROPERTY_ID_RATE_SELECT})), "b1014800");
  EXPECT_EQ(to_string(get_properties({PropertyId::PROPERTY_ID_SELF_CLEAN})), "b1013900");
  EXPECT_EQ(to_string(get_properties({PropertyId::PROPERTY_ID_SELF_CLEAN, PropertyId::PROPERTY_ID_RATE_SELECT,
                                      PropertyId::PROPERTY_ID_SOUND})),
            "b10339004800"
            "2c02");
  EXPECT_EQ(to_string(get_properties({PropertyId::PROPERTY_ID_OUT_SILENT})), "b101cd00");
  EXPECT_EQ(to_string(get_properties({})), "b100");
  EXPECT_EQ(to_string(get_properties({PropertyId::PROPERTY_ID_SOUND})), "b1012c02");
}

// TestNewProtocolSet*, TestCountdownTimers.test_properties_set_timer: SetPropertiesCommand bodies

struct SetPropertiesCase {
  const char *name;
  std::vector<PropertySetting> settings;
  const char *expected;
};

static void PrintTo(const SetPropertiesCase &c, std::ostream *os) { *os << c.name; }

class MideaLanSetPropertiesTest : public ::testing::TestWithParam<SetPropertiesCase> {};

TEST_P(MideaLanSetPropertiesTest, Encodes) {
  const SetPropertiesCase &c = GetParam();
  SetPropertiesCommand command;
  for (const PropertySetting &setting : c.settings)
    ASSERT_TRUE(command.add(setting));
  EXPECT_EQ(to_string(body(command.to_frame(1))), c.expected) << c.name;
}

static PropertySetting timer(PropertyId id, uint16_t minutes) {
  PropertySetting setting{id};
  setting.minutes = minutes;
  return setting;
}

static PropertySetting out_silent_on(uint8_t on_value) {
  PropertySetting setting{PropertyId::PROPERTY_ID_OUT_SILENT, 1};
  setting.on_value = on_value;
  return setting;
}

static PropertySetting ieco(bool on, uint8_t number) {
  return PropertySetting{PropertyId::PROPERTY_ID_IECO, static_cast<uint8_t>(on), number};
}

INSTANTIATE_TEST_SUITE_P(
    Settings, MideaLanSetPropertiesTest,
    ::testing::Values(
        // TestNewProtocolSetOutSilent: on sends 0x03 by default, or the unit's own on value
        SetPropertiesCase{"out silent on", {{PropertyId::PROPERTY_ID_OUT_SILENT, 1}}, "b001cd000103"},
        SetPropertiesCase{"out silent off", {{PropertyId::PROPERTY_ID_OUT_SILENT, 0}}, "b001cd000100"},
        SetPropertiesCase{"out silent on value 1", {out_silent_on(0x01)}, "b001cd000101"},
        SetPropertiesCase{"out silent on value 2", {out_silent_on(0x02)}, "b001cd000102"},
        SetPropertiesCase{"out silent on value 3", {out_silent_on(0x03)}, "b001cd000103"},
        SetPropertiesCase{"nothing", {}, "b000"},
        // TestNewProtocolSetAngles
        SetPropertiesCase{"lr angle 25", {{PropertyId::PROPERTY_ID_SWING_LR_ANGLE, 25}}, "b0010a000119"},
        SetPropertiesCase{"lr angle 0", {{PropertyId::PROPERTY_ID_SWING_LR_ANGLE, 0}}, "b0010a000100"},
        SetPropertiesCase{"ud angle 75", {{PropertyId::PROPERTY_ID_SWING_UD_ANGLE, 75}}, "b0010900014b"},
        SetPropertiesCase{"ud angle 0",
                          {{PropertyId::PROPERTY_ID_SWING_UD_ANGLE, 0}},
                          "b001090001"
                          "00"},
        SetPropertiesCase{"rate select 60", {{PropertyId::PROPERTY_ID_RATE_SELECT, 60}}, "b0014800013c"},
        // TestNewProtocolSetNewFeatures: degerming and light sensitivity follow the buzzer, as in a frame
        // captured on model 22019053. Light sensitivity sends 0x03 for on.
        SetPropertiesCase{"degerming off",
                          {{PropertyId::PROPERTY_ID_BUZZER, 1}, {PropertyId::PROPERTY_ID_DEGERMING, 0}},
                          "b0021a0001015a000100"},
        SetPropertiesCase{"degerming on",
                          {{PropertyId::PROPERTY_ID_BUZZER, 1}, {PropertyId::PROPERTY_ID_DEGERMING, 1}},
                          "b0021a0001015a000101"},
        SetPropertiesCase{"buzzer only", {{PropertyId::PROPERTY_ID_BUZZER, 1}}, "b0011a000101"},
        SetPropertiesCase{"light sensitive on",
                          {{PropertyId::PROPERTY_ID_BUZZER, 1}, {PropertyId::PROPERTY_ID_LIGHT_SENSITIVE, 1}},
                          "b0021a00010108020103"},
        SetPropertiesCase{"light sensitive off",
                          {{PropertyId::PROPERTY_ID_BUZZER, 1}, {PropertyId::PROPERTY_ID_LIGHT_SENSITIVE, 0}},
                          "b0021a00010108020100"},
        SetPropertiesCase{"sound on", {{PropertyId::PROPERTY_ID_SOUND, 1}}, "b0012c020101"},
        SetPropertiesCase{"sound off", {{PropertyId::PROPERTY_ID_SOUND, 0}}, "b0012c020100"},
        SetPropertiesCase{"self clean on",
                          {{PropertyId::PROPERTY_ID_SELF_CLEAN, 1}},
                          "b001390001"
                          "01"},
        SetPropertiesCase{"self clean off",
                          {{PropertyId::PROPERTY_ID_SELF_CLEAN, 0}},
                          "b001390001"
                          "00"},
        // TestNewProtocolSetIeco: frame, number, switch, then 10 zero bytes
        SetPropertiesCase{"ieco on",
                          {ieco(true, 3)},
                          "b001e3000d000301"
                          "00000000000000000000"},
        SetPropertiesCase{"ieco off",
                          {ieco(false, 3)},
                          "b001e3000d000300"
                          "00000000000000000000"},
        // test_ieco_defaults_number_to_one: midea-lan uses gear 1 when no number is set.
        // CONFLICT: here no number is ieco_number 0, which msmart-ng passes through as is.
        SetPropertiesCase{"ieco no number",
                          {{PropertyId::PROPERTY_ID_IECO, 1}},
                          "b001e3000d000101"
                          "00000000000000000000"},
        // TestCountdownTimers.test_properties_set_timer: [switch, hours, minutes]
        SetPropertiesCase{
            "power off timer 2 h", {timer(PropertyId::PROPERTY_ID_POWER_OFF_TIMER, 120)}, "b0010c0003010200"},
        SetPropertiesCase{
            "power off timer cancel", {timer(PropertyId::PROPERTY_ID_POWER_OFF_TIMER, 0)}, "b0010c0003000000"},
        SetPropertiesCase{
            "power on timer 5.5 h", {timer(PropertyId::PROPERTY_ID_POWER_ON_TIMER, 330)}, "b0010b000301051e"}));

// TestMessageSet and TestCountdownTimers: SetStateCommand

// midea-lan's defaults: 20 C, auto fan (102), beep, nothing else
static SetStateCommand midea_lan_set_state() {
  SetStateCommand command;
  command.target_temperature = 20.0f;
  command.fan_speed = 102;
  command.beep_on = true;
  command.eco = false;
  command.fahrenheit = false;
  command.target_humidity = 0;
  return command;
}

// midea-lan's body is 23 bytes; msmart-ng's has one more zero byte at the end, so 23 are compared.
static std::vector<uint8_t> set_state_body(const SetStateCommand &command) {
  std::vector<uint8_t> payload = body(command.to_frame(1));
  if (payload.size() > 23)
    payload.resize(23);
  return payload;
}

// test_general_set_body, defaults.
// CONFLICT: byte 1 is 0x40 here (beep) where msmart-ng also sets 0x02 (control source), and bytes 4
// and 5 are 0x00 where msmart-ng sends 0x7F 0x7F (no timer). midea-lan sends 0x7F only when a timer
// is set (see SetStateTimers).
TEST(MideaLanSetStateTest, Defaults) {
  EXPECT_EQ(to_string(set_state_body(midea_lan_set_state())), "4040046600000030000000000000000000000000000000");
}

// test_general_set_body, every field.
// CONFLICT: as Defaults for bytes 1, 4 and 5.
TEST(MideaLanSetStateTest, AllFields) {
  SetStateCommand command = midea_lan_set_state();
  command.power_on = true;
  command.beep_on = false;
  command.operational_mode = 2;
  command.target_temperature = 24.0f;
  command.fan_speed = 92;
  command.swing_mode = 0x0F;  // vertical and horizontal
  command.turbo = true;
  command.power_saving = true;
  command.smart_eye = true;
  command.dry = true;
  command.aux_heat = true;
  command.eco = true;
  command.fahrenheit = true;
  command.sleep = true;
  command.natural_wind = true;
  command.freeze_protection = true;
  command.comfort_mode = true;
  command.independent_aux_heat = true;

  std::vector<uint8_t> expected = from_hex("4040046600000030000000000000000000000000000000");
  expected[1] = 0x01;
  expected[2] = (0x02 << 5) | (24 - 16);
  expected[3] = 92;
  expected[7] = 0x30 | 0x0C | 0x03;
  expected[8] = 0x20 | 0x08;
  expected[9] = 0x01 | 0x04 | 0x08 | 0x80;
  expected[10] = 0x04 | 0x01 | 0x02;
  expected[17] = 0x40;
  expected[21] = 0x80;
  expected[22] = 0x01 | 0x08;
  EXPECT_EQ(to_string(set_state_body(command)), to_string(expected));
}

// test_low_temperature_extension: below 17 C, byte 18 carries the target minus 12
TEST(MideaLanSetStateTest, LowTemperatureExtension) {
  for (auto [target, expected] :
       {std::pair{16.0f, 0x04}, std::pair{16.5f, 0x04}, std::pair{17.0f, 0x00}, std::pair{17.5f, 0x00}}) {
    SetStateCommand command = midea_lan_set_state();
    command.target_temperature = target;
    std::vector<uint8_t> payload = set_state_body(command);
    ASSERT_GT(payload.size(), 18u);
    EXPECT_EQ(payload[18], expected) << target;
  }
}

// TestCountdownTimers.test_state_set_preserves_follow_me_flag: byte 8 bit 0x80
TEST(MideaLanSetStateTest, FollowMe) {
  for (bool follow_me : {false, true}) {
    SetStateCommand command = midea_lan_set_state();
    command.follow_me = follow_me;
    std::vector<uint8_t> payload = set_state_body(command);
    ASSERT_GT(payload.size(), 8u);
    EXPECT_EQ(bool(payload[8] & 0x80), follow_me);
  }
}

// TestMessageSetAnion.test_anion_bit_in_body: midea-lan's anion is msmart-ng's purifier, byte 9 bit 0x20
TEST(MideaLanSetStateTest, Anion) {
  for (bool anion : {false, true}) {
    SetStateCommand command = midea_lan_set_state();
    command.purifier = anion;
    std::vector<uint8_t> payload = set_state_body(command);
    ASSERT_GT(payload.size(), 9u);
    EXPECT_EQ(payload[9] & 0x20, anion ? 0x20 : 0x00);
  }
}

// TestCountdownTimers: bytes 3 to 6 are fan speed, power on timer, power off timer and their minutes.
// A timer sets bit 0x80 of the fan speed byte.
// CONFLICT: without timers, midea-lan sends 66 00 00 00 where msmart-ng sends 66 7f 7f 00.
TEST(MideaLanSetStateTest, Timers) {
  auto timer_bytes = [](int16_t on, int16_t off) {
    SetStateCommand command = midea_lan_set_state();
    command.power_on_timer = on;
    command.power_off_timer = off;
    std::vector<uint8_t> payload = set_state_body(command);
    return payload.size() > 6 ? to_string({payload.begin() + 3, payload.begin() + 7}) : std::string();
  };

  EXPECT_EQ(timer_bytes(-1, -1), "66000000");   // test_state_set_without_timers_keeps_zero_bytes
  EXPECT_EQ(timer_bytes(-1, 120), "e67f88ff");  // test_state_set_power_off_timer, verified on hardware
  EXPECT_EQ(timer_bytes(330, 3), "e69680fc");   // test_state_set_both_timers
  EXPECT_EQ(timer_bytes(0, 0), "e67f7fff");     // test_state_set_disarm_timers
}

// TestMessageSubProtocol: the sub-protocol body without its CRC-8 and checksum

TEST(MideaLanSubProtocolCommandTest, Query) {
  EXPECT_EQ(to_string(body(SubProtocolQueryCommand{0xCC}.to_frame())), "aa0800ffffcc");
}

TEST(MideaLanSubProtocolCommandTest, QueryTypes) {
  for (uint8_t type : {0x10, 0x11, 0x30}) {
    Frame frame = SubProtocolQueryCommand{type}.to_frame();
    EXPECT_EQ(frame.data[15], type);
  }
}

// TestMessageSubProtocolSet.test_sub_protocol_set_body
TEST(MideaLanSubProtocolCommandTest, SetDefaults) {
  EXPECT_EQ(to_string(body(SubProtocolSetCommand{}.to_frame())),
            "aa2d00ffff2002800000000046663200000000000001010001580046326600000000000000000000000008");
}

TEST(MideaLanSubProtocolCommandTest, SetAllFields) {
  SubProtocolSetCommand command;
  command.power_on = true;
  command.operational_mode = 6;
  command.target_temperature = 24.0f;
  command.fan_speed = 90;
  command.turbo = true;
  command.aux_heat = true;
  command.dry = true;
  command.eco = true;
  command.sleep = true;
  command.sn8_flag = true;
  command.timer = true;
  command.beep_on = true;

  std::vector<uint8_t> expected =
      from_hex("aa2d00ffff2002800000000046663200000000000001010001580046326600000000000000000000000008");
  expected[6] = 0x02 | 0x20 | 0x01 | 0x10;
  expected[7] = 0x40;
  expected[8] = 0x80;
  expected[11] = 0x02;
  expected[12] = 24 * 2 + 30;
  expected[13] = 90;
  expected[25] = 23 * 2 + 50;
  expected[26] = 0x01;
  expected[27] = 24 * 2 + 30;
  expected[31] = 0x40 | 0x04;
  EXPECT_EQ(to_string(body(command.to_frame())), to_string(expected));
}

// test_sub_protocol_set_preserves_follow_me_flag
TEST(MideaLanSubProtocolCommandTest, SetFollowMe) {
  SubProtocolSetCommand command;
  command.follow_me = true;
  std::vector<uint8_t> payload = body(command.to_frame());
  ASSERT_GT(payload.size(), 14u);
  EXPECT_TRUE(payload[14] & 0x80);
}

// TestSubProtocolFreshAirSet.test_command_body: the whole body with CRC-8 and checksum
struct FreshAirCase {
  bool power;
  uint8_t speed;
  bool exhaust;
  const char *expected;
};

static void PrintTo(const FreshAirCase &c, std::ostream *os) {
  *os << (c.exhaust ? "exhaust" : "intake") << (c.power ? " on " : " off ") << int(c.speed);
}

class MideaLanFreshAirSetTest : public ::testing::TestWithParam<FreshAirCase> {};

TEST_P(MideaLanFreshAirSetTest, Encodes) {
  const FreshAirCase &c = GetParam();
  EXPECT_EQ(to_string(slice(SubProtocolFreshAirSetCommand{c.power, c.speed, c.exhaust}.to_frame(), 10, -1)),
            c.expected);
}

INSTANTIATE_TEST_SUITE_P(
    Commands, MideaLanFreshAirSetTest,
    ::testing::Values(FreshAirCase{true, 60, false,
                                   "aa6800ffffc0000101000000000000000001c002540000000000000404000000"
                                   "0000000000000000000000000000000000000000000000000000000000000000"
                                   "000000000000000000000000bc00000000000000000000000000000000000000"
                                   "000000000026002d"},
                      FreshAirCase{false, 60, false,
                                   "aa6800ffffc0000101000000000000000001c002540000000000000400000000"
                                   "0000000000000000000000000000000000000000000000000000000000000000"
                                   "000000000000000000000000bc00000000000000000000000000000000000000"
                                   "00000000002a1c11"},
                      FreshAirCase{true, 80, true,
                                   "aa6800ffffc0000101000000000000000001c002540000000000000808000000"
                                   "0000000000000000000000000000000000000000000000000000000000000000"
                                   "00000000000000000000000000d0000000000000000000000000000000000000"
                                   "00000000000af23b"},
                      FreshAirCase{false, 80, true,
                                   "aa6800ffffc0000101000000000000000001c002540000000000000800000000"
                                   "0000000000000000000000000000000000000000000000000000000000000000"
                                   "00000000000000000000000000d0000000000000000000000000000000000000"
                                   "000000000012ca63"}));

}  // namespace esphome::mideai_protocol::testing::midea_lan
