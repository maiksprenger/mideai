// Tests of our own for guide strips, the separately driven louvres of four-way cassette units (C-08). mideai
// does not support them yet; it must still read a cassette unit's responses, and note the guide strips so
// the device layer can warn. The entries follow the layout Midea's 2024 Lua reads: four bytes for the four
// strips of the main unit (0x0230) and of a twin's second unit (0x0231), one for the type (0x0233). Midea's
// app takes 102 as a strip that swings and 0 as one that stands still. No frame here is from a real cassette
// unit, as we have none (docs/devices.md, wanted for testing).

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "esphome/components/mideai_protocol/response.h"

namespace esphome::mideai_protocol::testing {

static constexpr FrameType QUERY = FrameType::FRAME_TYPE_QUERY;
static constexpr FrameType NOTIFY = FrameType::FRAME_TYPE_NOTIFY;

static void parse(FrameType type, const std::vector<uint8_t> &payload, State &state, Capabilities &capabilities) {
  parse_payload(type, payload.data(), payload.size(), state, capabilities);
}

TEST(GuideStripsTest, CapabilitiesOfACassetteUnit) {
  const std::vector<uint8_t> payload{0xB5, 0x04,                           //
                                     0x30, 0x02, 0x04, 102,  102, 0, 102,  // main unit strips
                                     0x32, 0x02, 0x01, 0x00,               // twins machine: none
                                     0x33, 0x02, 0x01, 0x01,               // guide strip type
                                     0x39, 0x00, 0x01, 0x01,               // self clean
                                     0x00, 0x00};
  State state;
  Capabilities c;
  parse(QUERY, payload, state, c);
  EXPECT_TRUE(c.guide_strips);
  // The entries after them are still read
  EXPECT_TRUE(c.self_clean);
  EXPECT_FALSE(c.additional_capabilities);
}

TEST(GuideStripsTest, CapabilitiesAllZeroAreNoGuideStrips) {
  const std::vector<uint8_t> payload{0xB5, 0x03,                       //
                                     0x30, 0x02, 0x04, 0,    0, 0, 0,  // main unit strips
                                     0x33, 0x02, 0x01, 0x00,           // guide strip type
                                     0x39, 0x00, 0x01, 0x01,           // self clean
                                     0x00, 0x00};
  State state;
  Capabilities c;
  parse(QUERY, payload, state, c);
  EXPECT_FALSE(c.guide_strips);
  EXPECT_TRUE(c.self_clean);
}

TEST(GuideStripsTest, PropertiesOfACassetteUnit) {
  const std::vector<uint8_t> payload{0xB1, 0x04,                               //
                                     0x30, 0x02, 0x00, 0x04, 102,  0, 0, 102,  // main unit strips
                                     0x31, 0x02, 0x00, 0x04, 0,    0, 0, 0,    // second unit strips
                                     0x33, 0x02, 0x00, 0x01, 0x02,             // guide strip type
                                     0x15, 0x00, 0x00, 0x01, 45,               // indoor humidity
                                     0x00};
  State state;
  Capabilities c;
  parse(QUERY, payload, state, c);
  EXPECT_TRUE(state.guide_strips);
  // midea-lan would read 0x0233 = 2 as fresh air on (C-08)
  EXPECT_FALSE(state.fresh_air_power);
  EXPECT_EQ(state.fresh_air, 0);
  // The entries after them are still read
  EXPECT_EQ(state.indoor_humidity, 45);
}

TEST(GuideStripsTest, NotificationOfACassetteUnit) {
  const std::vector<uint8_t> payload{0xB0, 0x02,                             //
                                     0x30, 0x02, 0x00, 0x04, 0,  102, 0, 0,  // main unit strips
                                     0x15, 0x00, 0x00, 0x01, 50,             // indoor humidity
                                     0x00};
  State state;
  Capabilities c;
  parse(NOTIFY, payload, state, c);
  EXPECT_TRUE(state.guide_strips);
  EXPECT_EQ(state.indoor_humidity, 50);
}

// Units without guide strips answer the ids with no value, as in midea-lan's captures (result 0x11).
TEST(GuideStripsTest, AnsweredWithoutValueIsNoGuideStrips) {
  const std::vector<uint8_t> payload{0xB1, 0x02,                  //
                                     0x33, 0x02, 0x11, 0x00,      // guide strip type: no value
                                     0x15, 0x00, 0x00, 0x01, 40,  // indoor humidity
                                     0x00};
  State state;
  Capabilities c;
  parse(QUERY, payload, state, c);
  EXPECT_FALSE(state.guide_strips);
  EXPECT_EQ(state.indoor_humidity, 40);
}

}  // namespace esphome::mideai_protocol::testing
