// Derived from midea-lan tests/devices/ac/message_ac_test.py (MIT), see midea_lan.md.

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <ostream>

#include "esphome/components/mideai_protocol/timer.h"

namespace esphome::mideai_protocol::testing::midea_lan {

// TestCountdownTimers.test_encode_round_trips_through_parse
class MideaLanCountdownRoundTripTest : public ::testing::TestWithParam<uint16_t> {};

TEST_P(MideaLanCountdownRoundTripTest, RoundTrips) {
  CountdownTimer timer = encode_countdown_timer(GetParam());
  EXPECT_EQ(parse_countdown_timer(timer.value, timer.minutes), GetParam());
}

INSTANTIATE_TEST_SUITE_P(Minutes, MideaLanCountdownRoundTripTest,
                         ::testing::Values(1, 3, 14, 15, 16, 59, 60, 119, 120, 299, 330, 31 * 60 + 59));

// TestCountdownTimers.test_encode_countdown_timer: disarm, whole quarter hours, minutes below a
// quarter, and clamping
struct EncodeCase {
  uint16_t minutes;
  uint8_t value;
  uint8_t correction;
};

static void PrintTo(const EncodeCase &c, std::ostream *os) { *os << c.minutes << " minutes"; }

class MideaLanCountdownEncodeTest : public ::testing::TestWithParam<EncodeCase> {};

TEST_P(MideaLanCountdownEncodeTest, Encodes) {
  const EncodeCase &c = GetParam();
  CountdownTimer timer = encode_countdown_timer(c.minutes);
  EXPECT_EQ(timer.value, c.value);
  EXPECT_EQ(timer.minutes, c.correction);
}

INSTANTIATE_TEST_SUITE_P(Minutes, MideaLanCountdownEncodeTest,
                         ::testing::Values(EncodeCase{0, 0x7F, 15}, EncodeCase{120, 0x88, 15}, EncodeCase{3, 0x80, 12},
                                           EncodeCase{5000, 0xFF, 1}));

// TestMessageACResponse.test_countdown_timer_minute_correction: 0x95 is 0x7F plus 330 / 15
struct ParseCase {
  uint8_t value;
  uint8_t correction;
  uint16_t minutes;
};

static void PrintTo(const ParseCase &c, std::ostream *os) {
  *os << "value " << int(c.value) << " correction " << int(c.correction);
}

class MideaLanCountdownParseTest : public ::testing::TestWithParam<ParseCase> {};

TEST_P(MideaLanCountdownParseTest, Parses) {
  const ParseCase &c = GetParam();
  EXPECT_EQ(parse_countdown_timer(c.value, c.correction), c.minutes);
}

INSTANTIATE_TEST_SUITE_P(Values, MideaLanCountdownParseTest,
                         ::testing::Values(ParseCase{0x95, 0, 330}, ParseCase{0x95, 1, 329}, ParseCase{0x7F, 0, 0}));

// TestCountdownTimers.test_encode_properties_timer: [switch, hours, minutes], with the hours clamped.
// midea-lan clamps 99999 minutes; the largest value here is 65535, which is also beyond 255 hours.
TEST(MideaLanPropertiesTimerTest, Encodes) {
  EXPECT_EQ(encode_properties_timer(0), (std::array<uint8_t, 3>{0x00, 0x00, 0x00}));
  EXPECT_EQ(encode_properties_timer(75), (std::array<uint8_t, 3>{0x01, 0x01, 0x0F}));
  EXPECT_EQ(encode_properties_timer(65535), (std::array<uint8_t, 3>{0x01, 0xFF, 0x00}));
}

}  // namespace esphome::mideai_protocol::testing::midea_lan
