// Derived from msmart-ng msmart/device/AC/test_command.py (MIT), see msmart_ng.md.

#include <gtest/gtest.h>

#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "esphome/components/mideai_protocol/command.h"
#include "esphome/components/mideai_protocol/response.h"
#include "test_helpers.h"

namespace esphome::mideai_protocol::testing::msmart_ng {

// The capability values msmart-ng exposes, by its names, so a whole set can be compared at once and a
// failure names the values that differ. Flags are 0 or 1; rate_select_levels is 0 when unsupported.
using CapabilityMap = std::map<std::string, double>;

static CapabilityMap capability_map(const Capabilities &c) {
  return {
      {"anion", c.anion},
      {"fan_silent", c.fan_silent},
      {"fan_low", c.fan_low},
      {"fan_medium", c.fan_medium},
      {"fan_high", c.fan_high},
      {"fan_auto", c.fan_auto},
      {"fan_custom", c.fan_custom},
      {"breeze_away", c.breeze_away},
      {"breeze_away_direction", c.breeze_away_direction},
      {"breeze_control", c.breeze_control},
      {"breezeless", c.breezeless},
      {"cascade", c.cascade},
      {"fresh_air", c.fresh_air},
      {"swing_horizontal_angle", c.swing_horizontal_angle},
      {"swing_vertical_angle", c.swing_vertical_angle},
      {"swing_horizontal", c.swing_horizontal},
      {"swing_vertical", c.swing_vertical},
      {"swing_both", c.swing_both()},
      {"dry_mode", c.dry_mode},
      {"cool_mode", c.cool_mode},
      {"heat_mode", c.heat_mode},
      {"auto_mode", c.auto_mode},
      {"aux_heat_mode", c.aux_heat_mode},
      {"aux_mode", c.aux_mode},
      {"aux_electric_heat", c.aux_electric_heat},
      {"eco", c.eco},
      {"ieco_cool", c.ieco_cool()},
      {"ieco_heat", c.ieco_heat()},
      {"turbo_cool", c.turbo_cool},
      {"turbo_heat", c.turbo_heat},
      {"freeze_protection", c.freeze_protection},
      {"display_control", c.display_control},
      {"filter_reminder", c.filter_reminder()},
      {"min_temperature", c.min_temperature()},
      {"max_temperature", c.max_temperature()},
      {"energy_stats", c.energy_stats},
      {"humidity", c.humidity()},
      {"target_humidity", c.target_humidity()},
      {"self_clean", c.self_clean},
      {"rate_select_levels", c.rate_select_levels()},
      {"out_silent", c.out_silent},
  };
}

// Parses a whole capabilities frame into `capabilities`, which may already hold an earlier response.
static void parse_capabilities_frame(std::string_view hex, Capabilities &capabilities) {
  std::vector<uint8_t> frame = from_hex(hex);
  State state;
  ParseResult result = parse_frame(frame.data(), frame.size(), state, capabilities);
  EXPECT_EQ(result.error, FrameError::FRAME_ERROR_NONE) << hex;
  EXPECT_EQ(result.type, ResponseType::RESPONSE_TYPE_CAPABILITIES) << hex;
}

static Capabilities parse_capabilities_frame(std::string_view hex) {
  Capabilities capabilities;
  parse_capabilities_frame(hex, capabilities);
  return capabilities;
}

// A payload with one capability of one byte.
static Capabilities parse_one_capability(CapabilityId id, uint8_t value) {
  auto raw_id = static_cast<uint16_t>(id);
  std::vector<uint8_t> payload{0xBA, 0x01, static_cast<uint8_t>(raw_id & 0xFF), static_cast<uint8_t>(raw_id >> 8),
                               0x01, value};
  Capabilities capabilities;
  parse_capabilities(payload.data(), payload.size(), capabilities);
  return capabilities;
}

// test_properties: a response with no capabilities leaves the defaults
TEST(MsmartNgCapabilitiesTest, EmptyResponseGivesDefaults) {
  std::vector<uint8_t> payload{0xB5, 0x00};
  Capabilities capabilities;
  parse_capabilities(payload.data(), payload.size(), capabilities);

  // Everything off except the fan speeds every unit has, and the default temperature range
  CapabilityMap expected;
  for (const auto &entry : capability_map(capabilities))
    expected[entry.first] = 0;
  expected["fan_low"] = true;
  expected["fan_medium"] = true;
  expected["fan_high"] = true;
  expected["fan_auto"] = true;
  expected["min_temperature"] = 16.0;
  expected["max_temperature"] = 30.0;
  EXPECT_EQ(capability_map(capabilities), expected);
  EXPECT_FALSE(capabilities.additional_capabilities);
}

// test_capabilities_parsers
TEST(MsmartNgCapabilitiesTest, ValueParsers) {
  // Flag: value == 1
  EXPECT_FALSE(parse_one_capability(CapabilityId::CAPABILITY_ID_BREEZELESS, 0).breezeless);
  EXPECT_TRUE(parse_one_capability(CapabilityId::CAPABILITY_ID_BREEZELESS, 1).breezeless);
  EXPECT_FALSE(parse_one_capability(CapabilityId::CAPABILITY_ID_BREEZELESS, 100).breezeless);

  EXPECT_FALSE(parse_one_capability(CapabilityId::CAPABILITY_ID_FRESH_AIR, 0).fresh_air);
  EXPECT_TRUE(parse_one_capability(CapabilityId::CAPABILITY_ID_FRESH_AIR, 1).fresh_air);
  EXPECT_FALSE(parse_one_capability(CapabilityId::CAPABILITY_ID_FRESH_AIR, 100).fresh_air);

  // One of a set of values
  EXPECT_FALSE(parse_one_capability(CapabilityId::CAPABILITY_ID_PRESET_ECO, 0).eco);
  EXPECT_TRUE(parse_one_capability(CapabilityId::CAPABILITY_ID_PRESET_ECO, 1).eco);
  EXPECT_TRUE(parse_one_capability(CapabilityId::CAPABILITY_ID_PRESET_ECO, 2).eco);

  // Two values from one byte: turbo heat is 1 or 3, turbo cool is 0 or 1
  Capabilities turbo = parse_one_capability(CapabilityId::CAPABILITY_ID_PRESET_TURBO, 0);
  EXPECT_FALSE(turbo.turbo_heat);
  EXPECT_TRUE(turbo.turbo_cool);
  turbo = parse_one_capability(CapabilityId::CAPABILITY_ID_PRESET_TURBO, 1);
  EXPECT_TRUE(turbo.turbo_heat);
  EXPECT_TRUE(turbo.turbo_cool);
  turbo = parse_one_capability(CapabilityId::CAPABILITY_ID_PRESET_TURBO, 3);
  EXPECT_TRUE(turbo.turbo_heat);
  EXPECT_FALSE(turbo.turbo_cool);
  turbo = parse_one_capability(CapabilityId::CAPABILITY_ID_PRESET_TURBO, 4);
  EXPECT_FALSE(turbo.turbo_heat);
  EXPECT_FALSE(turbo.turbo_cool);

  EXPECT_FALSE(parse_one_capability(CapabilityId::CAPABILITY_ID_BREEZE_AWAY_DIRECTION, 0).breeze_away_direction);
  EXPECT_TRUE(parse_one_capability(CapabilityId::CAPABILITY_ID_BREEZE_AWAY_DIRECTION, 1).breeze_away_direction);
  EXPECT_TRUE(parse_one_capability(CapabilityId::CAPABILITY_ID_BREEZE_AWAY_DIRECTION, 2).breeze_away_direction);
  EXPECT_TRUE(parse_one_capability(CapabilityId::CAPABILITY_ID_BREEZE_AWAY_DIRECTION, 3).breeze_away_direction);
}

// test_capabilities
// https://github.com/mill1000/midea-ac-py/issues/13#issuecomment-1657485359
// Same payload in https://github.com/mill1000/midea-msmart/issues/88#issuecomment-1781972832
TEST(MsmartNgCapabilitiesTest, Capabilities1) {
  Capabilities c =
      parse_capabilities_frame("aa29ac00000000000303b5071202010113020101140201011502010116020101170201001a020101dedb");

  EXPECT_FALSE(c.energy_setting);
  EXPECT_FALSE(c.energy_bcd);
  EXPECT_FALSE(c.filter_clean);

  CapabilityMap expected = {
      {"anion", false},
      {"fan_silent", false},
      {"fan_low", true},
      {"fan_medium", true},
      {"fan_high", true},
      {"fan_auto", true},
      {"fan_custom", false},
      {"breeze_away", false},
      {"breeze_away_direction", false},
      {"breeze_control", false},
      {"breezeless", false},
      {"cascade", false},
      {"fresh_air", false},
      {"swing_horizontal_angle", false},
      {"swing_vertical_angle", false},
      {"swing_horizontal", true},
      {"swing_vertical", true},
      {"swing_both", true},
      {"dry_mode", true},
      {"cool_mode", true},
      {"heat_mode", true},
      {"auto_mode", true},
      {"aux_heat_mode", false},
      {"aux_mode", false},
      {"aux_electric_heat", false},
      {"eco", true},
      {"ieco_cool", false},
      {"ieco_heat", false},
      {"turbo_cool", true},
      {"turbo_heat", true},
      {"freeze_protection", true},
      {"display_control", false},
      {"filter_reminder", false},
      {"min_temperature", 16.0},
      {"max_temperature", 30.0},
      {"energy_stats", false},
      {"humidity", false},
      {"target_humidity", false},
      {"self_clean", false},
      {"rate_select_levels", 0},
      {"out_silent", false},
  };
  EXPECT_EQ(capability_map(c), expected);
  EXPECT_FALSE(c.additional_capabilities);
}

// test_capabilities_2, includes the unknown id 0x0040, which is skipped
// https://github.com/mac-zhou/midea-ac-py/pull/177#issuecomment-1259772244
TEST(MsmartNgCapabilitiesTest, Capabilities2) {
  Capabilities c = parse_capabilities_frame(
      "aa3dac00000000000203b50a12020101180001001402010115020101160201001a020101100201011f020100250207203c203c203c0040"
      "0001000100c83a");

  EXPECT_FALSE(c.energy_setting);
  EXPECT_FALSE(c.energy_bcd);
  EXPECT_FALSE(c.humidity_auto_set);
  EXPECT_FALSE(c.humidity_manual_set);
  EXPECT_FLOAT_EQ(c.cool_min_temperature, 16.0f);
  EXPECT_FLOAT_EQ(c.cool_max_temperature, 30.0f);
  EXPECT_FLOAT_EQ(c.auto_min_temperature, 16.0f);
  EXPECT_FLOAT_EQ(c.auto_max_temperature, 30.0f);
  EXPECT_FLOAT_EQ(c.heat_min_temperature, 16.0f);
  EXPECT_FLOAT_EQ(c.heat_max_temperature, 30.0f);
  EXPECT_FALSE(c.decimals);

  CapabilityMap expected = {
      {"anion", false},
      {"fan_silent", true},
      {"fan_low", true},
      {"fan_medium", true},
      {"fan_high", true},
      {"fan_auto", true},
      {"fan_custom", true},
      {"breeze_away", false},
      {"breeze_away_direction", false},
      {"breeze_control", false},
      {"breezeless", false},
      {"cascade", false},
      {"fresh_air", false},
      {"swing_horizontal_angle", false},
      {"swing_vertical_angle", false},
      {"swing_horizontal", true},
      {"swing_vertical", true},
      {"swing_both", true},
      {"dry_mode", true},
      {"cool_mode", true},
      {"heat_mode", true},
      {"auto_mode", true},
      {"aux_heat_mode", false},
      {"aux_mode", false},
      {"aux_electric_heat", false},
      {"eco", true},
      {"ieco_cool", false},
      {"ieco_heat", false},
      {"turbo_cool", true},
      {"turbo_heat", true},
      {"freeze_protection", false},
      {"display_control", false},
      {"filter_reminder", false},
      {"min_temperature", 16.0},
      {"max_temperature", 30.0},
      {"energy_stats", false},
      {"humidity", false},
      {"target_humidity", false},
      {"self_clean", false},
      {"rate_select_levels", 0},
      {"out_silent", false},
  };
  EXPECT_EQ(capability_map(c), expected);
  EXPECT_TRUE(c.additional_capabilities);
}

// test_capabilities_3: Toshiba Smart Window Unit (2019)
TEST(MsmartNgCapabilitiesTest, Capabilities3) {
  Capabilities c =
      parse_capabilities_frame("aa29ac00000000000303b507120201021402010015020102170201021a0201021002010524020101990d");

  EXPECT_FALSE(c.filter_clean);

  CapabilityMap expected = {
      {"anion", false},
      {"fan_silent", false},
      {"fan_low", true},
      {"fan_medium", true},
      {"fan_high", true},
      {"fan_auto", true},
      {"fan_custom", false},
      {"breeze_away", false},
      {"breeze_away_direction", false},
      {"breeze_control", false},
      {"breezeless", false},
      {"cascade", false},
      {"fresh_air", false},
      {"swing_horizontal_angle", false},
      {"swing_vertical_angle", false},
      {"swing_horizontal", false},
      {"swing_vertical", false},
      {"swing_both", false},
      {"dry_mode", true},
      {"cool_mode", true},
      {"heat_mode", false},
      {"auto_mode", true},
      {"aux_heat_mode", false},
      {"aux_mode", false},
      {"aux_electric_heat", false},
      {"eco", true},
      {"ieco_cool", false},
      {"ieco_heat", false},
      {"turbo_cool", false},
      {"turbo_heat", false},
      {"freeze_protection", false},
      {"display_control", true},
      {"filter_reminder", true},
      {"min_temperature", 16.0},
      {"max_temperature", 30.0},
      {"energy_stats", false},
      {"humidity", false},
      {"target_humidity", false},
      {"self_clean", false},
      {"rate_select_levels", 0},
      {"out_silent", false},
  };
  EXPECT_EQ(capability_map(c), expected);
  EXPECT_FALSE(c.additional_capabilities);
}

// test_capabilities_4: Midea U-shaped Window Unit (2022)
TEST(MsmartNgCapabilitiesTest, Capabilities4) {
  Capabilities c = parse_capabilities_frame(
      "aa39ac00000000000303b50912020102130201001402010015020100170201021a02010010020101250207203c203c203c002402010101"
      "02a1a0");

  EXPECT_FALSE(c.filter_clean);
  EXPECT_FLOAT_EQ(c.cool_min_temperature, 16.0f);
  EXPECT_FLOAT_EQ(c.heat_max_temperature, 30.0f);
  EXPECT_FALSE(c.decimals);

  CapabilityMap expected = {
      {"anion", false},
      {"fan_silent", true},
      {"fan_low", true},
      {"fan_medium", true},
      {"fan_high", true},
      {"fan_auto", true},
      {"fan_custom", true},
      {"breeze_away", false},
      {"breeze_away_direction", false},
      {"breeze_control", false},
      {"breezeless", false},
      {"cascade", false},
      {"fresh_air", false},
      {"swing_horizontal_angle", false},
      {"swing_vertical_angle", false},
      {"swing_horizontal", false},
      {"swing_vertical", true},
      {"swing_both", false},
      {"dry_mode", true},
      {"cool_mode", true},
      {"heat_mode", false},
      {"auto_mode", true},
      {"aux_heat_mode", false},
      {"aux_mode", false},
      {"aux_electric_heat", false},
      {"eco", true},
      {"ieco_cool", false},
      {"ieco_heat", false},
      {"turbo_cool", true},
      {"turbo_heat", false},
      {"freeze_protection", false},
      {"display_control", true},
      {"filter_reminder", true},
      {"min_temperature", 16.0},
      {"max_temperature", 30.0},
      {"energy_stats", false},
      {"humidity", false},
      {"target_humidity", false},
      {"self_clean", false},
      {"rate_select_levels", 0},
      {"out_silent", false},
  };
  EXPECT_EQ(capability_map(c), expected);
  EXPECT_TRUE(c.additional_capabilities);
}

// test_additional_capabilities: a response that asks for the additional query, its answer, and both
// merged by parsing them into one struct.
// https://github.com/mill1000/midea-ac-py/issues/60#issuecomment-1867498321
static constexpr std::string_view ISSUE_60_FIRST =
    "aa3dac00000000000303b50a12020101430001011402010115020101160201001a020101100201011f020103250207203c203c203c0540"
    "0001000100c805";
static constexpr std::string_view ISSUE_60_ADDITIONAL =
    "aa23ac00000000000303b5051e020101130201012202010019020100390001010000febe";

TEST(MsmartNgCapabilitiesTest, AdditionalCapabilities) {
  Capabilities first = parse_capabilities_frame(ISSUE_60_FIRST);
  EXPECT_TRUE(first.breeze_control);
  EXPECT_TRUE(first.fan_custom);
  EXPECT_FALSE(first.humidity_auto_set);
  EXPECT_TRUE(first.humidity_manual_set);
  EXPECT_TRUE(first.decimals);
  EXPECT_FALSE(first.freeze_protection);
  EXPECT_TRUE(first.additional_capabilities);

  Capabilities additional = parse_capabilities_frame(ISSUE_60_ADDITIONAL);
  EXPECT_TRUE(additional.freeze_protection);
  EXPECT_TRUE(additional.fahrenheit);
  EXPECT_FALSE(additional.aux_electric_heat);
  EXPECT_TRUE(additional.self_clean);
  EXPECT_TRUE(additional.anion);
  EXPECT_FALSE(additional.additional_capabilities);

  Capabilities merged;
  parse_capabilities_frame(ISSUE_60_FIRST, merged);
  parse_capabilities_frame(ISSUE_60_ADDITIONAL, merged);
  EXPECT_TRUE(merged.fahrenheit);
  EXPECT_TRUE(merged.decimals);

  CapabilityMap expected = {
      {"anion", true},
      {"fan_silent", true},
      {"fan_low", true},
      {"fan_medium", true},
      {"fan_high", true},
      {"fan_auto", true},
      {"fan_custom", true},
      {"breeze_away", false},
      {"breeze_away_direction", false},
      {"breeze_control", true},
      {"breezeless", false},
      {"cascade", false},
      {"fresh_air", false},
      {"swing_horizontal_angle", false},
      {"swing_vertical_angle", false},
      {"swing_horizontal", true},
      {"swing_vertical", true},
      {"swing_both", true},
      {"dry_mode", true},
      {"cool_mode", true},
      {"heat_mode", true},
      {"auto_mode", true},
      {"aux_heat_mode", false},
      {"aux_mode", false},
      {"aux_electric_heat", false},
      {"eco", true},
      {"ieco_cool", false},
      {"ieco_heat", false},
      {"turbo_cool", true},
      {"turbo_heat", true},
      {"freeze_protection", true},
      {"display_control", false},
      {"filter_reminder", false},
      {"min_temperature", 16.0},
      {"max_temperature", 30.0},
      {"energy_stats", false},
      {"humidity", true},
      {"target_humidity", true},
      {"self_clean", true},
      {"rate_select_levels", 0},
      {"out_silent", false},
  };
  EXPECT_EQ(capability_map(merged), expected);
}

// test_capabilities_aux_heat
// https://github.com/mill1000/midea-ac-py/issues/297#issuecomment-2622720960
TEST(MsmartNgCapabilitiesTest, AuxHeat) {
  Capabilities c;
  parse_capabilities_frame("aa29ac00000000000303b50514020109150201021a020101250207203c203c203c003402010101007b1d", c);
  EXPECT_TRUE(c.aux_mode);
  EXPECT_TRUE(c.aux_heat_mode);

  parse_capabilities_frame(
      "aa2fac00000000000303b508100201051f020100300001001302010019020101390001009300010194000101000095ca", c);
  EXPECT_TRUE(c.aux_mode);
  EXPECT_TRUE(c.aux_heat_mode);
  EXPECT_TRUE(c.aux_electric_heat);
}

// test_capabilities_flash
TEST(MsmartNgCapabilitiesTest, Flash) {
  const std::string_view responses[] = {
      // https://github.com/mill1000/midea-ac-py/issues/343#issuecomment-2864149742
      "aa27ac00000000000303b5051f0201002c020101670001011602010451000101e30001010004f564",
      // https://github.com/mill1000/midea-ac-py/issues/425#issuecomment-4744546069
      "aa56ac00000000000803b51012020100180001001402010115020101160201041a020101100201011f020103250207203c203c203c05"
      "51000101e30002080867000102c200010098000101950001019d00010101008b43",
      // https://github.com/mill1000/midea-ac-py/issues/426#issue-4693037160
      "aa52ac00000000000803b50f120201001402010015020101160201041a02010110020101250207203c203c203c002402010151000101"
      "e3000208086700010495000101980001017c000100cd0001000100bd47",
  };
  for (std::string_view hex : responses)
    EXPECT_TRUE(parse_capabilities_frame(hex).flash) << hex;
}

// test_capabilities_cascade and test_capabilities_breeze_away_direction
// https://github.com/mill1000/midea-ac-py/issues/359#issuecomment-3028509967
TEST(MsmartNgCapabilitiesTest, CascadeAndBreezeAwayDirection) {
  Capabilities c = parse_capabilities_frame(
      "aa3bac00000000000303b50a1e02010113020101220201001902010039000101580001024200010159000101090001010a00010100000000"
      "0000cfbf");
  EXPECT_TRUE(c.cascade);
  EXPECT_TRUE(c.breeze_away_direction);
}

// test_capabilities_out_silent: PortaSplit with id 0x00CD, value 3
TEST(MsmartNgCapabilitiesTest, OutSilent) {
  Capabilities c = parse_capabilities_frame(
      "aa2fac00000000000803b5081f0201002c020101160201043900010151000101e300010113020101cd0001030002365b");
  EXPECT_TRUE(c.out_silent);
}

// test_capabilities_ieco
// https://github.com/mill1000/midea-msmart/issues/148#issuecomment-2271734098
TEST(MsmartNgCapabilitiesTest, Ieco) {
  Capabilities c = parse_capabilities_frame(
      "aa2bac00000000000803b5071f0201002c020101160201043900010151000101e3000101130201010002fa6d");
  EXPECT_EQ(c.ieco, 1);
  EXPECT_EQ(c.ieco_end, 0);  // not sent
  EXPECT_TRUE(c.ieco_cool());
  EXPECT_FALSE(c.ieco_heat());
  EXPECT_EQ(c.ieco_number(), 1);
}

// test_capabilities_ieco_ecomaster
// https://github.com/mill1000/midea-ac-py/issues/426#issue-4693037160
TEST(MsmartNgCapabilitiesTest, IecoEcoMaster) {
  Capabilities c = parse_capabilities_frame(
      "aa52ac00000000000803b50f120201001402010015020101160201041a02010110020101250207203c203c203c002402010151000101"
      "e3000208086700010495000101980001017c000100cd0001000100bd47");
  EXPECT_EQ(c.ieco, 8);
  EXPECT_EQ(c.ieco_end, 8);
  EXPECT_TRUE(c.ieco_cool());
  EXPECT_TRUE(c.ieco_heat());
  EXPECT_EQ(c.ieco_number(), 8);
}

}  // namespace esphome::mideai_protocol::testing::msmart_ng
