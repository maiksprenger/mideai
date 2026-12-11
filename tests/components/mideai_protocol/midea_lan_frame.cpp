// Derived from midea-lan tests/crc8_test.py and tests/message_test.py (MIT), see midea_lan.md.

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "esphome/components/mideai_protocol/command.h"
#include "esphome/components/mideai_protocol/frame.h"
#include "esphome/components/mideai_protocol/response.h"
#include "midea_lan_helpers.h"

namespace esphome::mideai_protocol::testing::midea_lan {

// crc8_test.py: test_calculate
TEST(MideaLanFrameTest, Crc8) {
  const std::vector<uint8_t> data{0x5A, 0x82, 0x01, 0x11, 0xFF, 0x20};
  EXPECT_EQ(crc8(data.data(), data.size()), 101);
}

// message_ac_test.py: TestGroupOneQuery.test_query_body ends in the CRC-8 of the body before it
TEST(MideaLanFrameTest, Crc8OfGroupQuery) {
  const std::vector<uint8_t> body = from_hex("412101410001");
  EXPECT_EQ(crc8(body.data(), body.size()), 0x3C);
}

// message_ac_test.py: TestMessageACResponse.test_captured_bb_0x30_frequency_response checks a captured
// frame's envelope: the CRC-8 over the payload including its CRC is 0, the checksum matches.
TEST(MideaLanFrameTest, CapturedSubProtocolEnvelope) {
  const std::vector<uint8_t> frame = from_hex("aa6aac00000000000803bb6000ffff3000ff000000a60e8e12433131c000079b"
                                              "0000000000000000000000630000000000000000000000000000000000000000"
                                              "0000000000000000000000000000000000000000000000000000000000000000"
                                              "002f000000000000e5e6df");

  EXPECT_EQ(frame.size(), frame[1] + 1u);
  EXPECT_EQ(frame.size() - 11, frame[11]);  // the sub-protocol length byte
  EXPECT_EQ(crc8(frame.data() + 10, frame.size() - 12), 0);
  EXPECT_EQ(frame_checksum(frame.data() + 1, frame.size() - 2), frame.back());
  EXPECT_EQ(validate_frame(frame.data(), frame.size(), DeviceType::DEVICE_TYPE_AIR_CONDITIONER),
            FrameError::FRAME_ERROR_NONE);
}

// message_test.py: TestNewProtocolMessageBody

struct Entry {
  uint16_t id;
  std::vector<uint8_t> data;
};

static std::vector<Entry> read_entries(const std::vector<uint8_t> &payload) {
  std::vector<Entry> entries;
  PropertyReader reader(payload.data(), payload.size());
  PropertyEntry entry;
  while (reader.next(entry))
    entries.push_back({entry.id, std::vector<uint8_t>(entry.data, entry.data + entry.length)});
  return entries;
}

static void expect_entries(const std::vector<uint8_t> &payload, const std::vector<Entry> &expected) {
  std::vector<Entry> entries = read_entries(payload);
  ASSERT_EQ(entries.size(), expected.size()) << to_hex(payload);
  for (size_t i = 0; i < entries.size(); i++) {
    EXPECT_EQ(entries[i].id, expected[i].id) << to_hex(payload);
    EXPECT_EQ(entries[i].data, expected[i].data) << to_hex(payload);
  }
}

// test_pack: with and without the result byte
TEST(MideaLanPropertyEntryTest, Write) {
  const uint8_t value = 0xAA;
  uint8_t out[8]{};

  size_t length = write_property_entry(0x1234, &value, 1, false, out, sizeof(out));
  EXPECT_EQ(std::vector<uint8_t>(out, out + length), (std::vector<uint8_t>{0x34, 0x12, 0x01, 0xAA}));

  length = write_property_entry(0x1234, &value, 1, true, out, sizeof(out));
  EXPECT_EQ(std::vector<uint8_t>(out, out + length), (std::vector<uint8_t>{0x34, 0x12, 0x00, 0x01, 0xAA}));
}

// test_parse: capabilities entries have no result byte, properties entries do, including an unknown id
// 0xB9
TEST(MideaLanPropertyEntryTest, Read) {
  expect_entries({0xB5, 0x01, 0x34, 0x12, 0x01, 0xAA}, {{0x1234, {0xAA}}});
  expect_entries({0xB1, 0x01, 0x34, 0x12, 0x00, 0x01, 0xAA}, {{0x1234, {0xAA}}});
  expect_entries({0xB0, 0x01, 0x34, 0x12, 0x00, 0x01, 0xAA}, {{0x1234, {0xAA}}});
  expect_entries({0xB9, 0x01, 0x34, 0x12, 0x00, 0x01, 0xAA}, {{0x1234, {0xAA}}});
}

// test_parse_truncated_param: the count says 2 but only one entry is there
TEST(MideaLanPropertyEntryTest, TruncatedEntry) {
  expect_entries({0xB5, 0x02, 0x01, 0x00, 0x01, 0xAA}, {{0x0001, {0xAA}}});
}

// test_parse_truncated_after_param_id: ends before the result byte, then before the length
TEST(MideaLanPropertyEntryTest, TruncatedAfterId) {
  expect_entries({0xB1, 0x01, 0x01, 0x00}, {});
  expect_entries({0xB1, 0x01, 0x01, 0x00, 0x00}, {});
}

// test_parse_truncated_value
TEST(MideaLanPropertyEntryTest, TruncatedValue) { expect_entries({0xB1, 0x01, 0x01, 0x00, 0x05, 0xAA}, {}); }

// test_parse_zero_length_value
TEST(MideaLanPropertyEntryTest, ZeroLengthValueSkipped) { expect_entries({0xB1, 0x01, 0x34, 0x12, 0x00, 0x00}, {}); }

// test_parse_non_standard_short_body: no count byte
TEST(MideaLanPropertyEntryTest, NoCount) { expect_entries({0xB1}, {}); }

// message_test.py: TestMessageQueryAppliance.test_body
// CONFLICT (C-25, decided): midea-lan sends 19 zero bytes. We send 20, as Midea's Lua and Wi-Fi module.
TEST(MideaLanApplianceInfoTest, Query) {
  Frame frame = GetApplianceInfoCommand{}.to_frame();

  ASSERT_GT(frame.size, 11u);
  EXPECT_EQ(frame.data[2], static_cast<uint8_t>(DeviceType::DEVICE_TYPE_AIR_CONDITIONER));
  EXPECT_EQ(frame.data[9], static_cast<uint8_t>(FrameType::FRAME_TYPE_QUERY_APPLIANCE));
  EXPECT_EQ(slice(frame, 10, -1), std::vector<uint8_t>(20, 0));
}

// message_test.py: TestMessageResponse. The frames end in 0x00, which midea-lan strips as the checksum
// without checking it.

// test_appliance_response: one byte is too short for the info
TEST(MideaLanApplianceInfoTest, TooShort) {
  const std::vector<uint8_t> frame{0xAA, 0x0C, 0xAC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0xA0, 0xC0, 0x00};
  ApplianceInfo info;
  EXPECT_FALSE(parse_appliance_info(frame.data(), frame.size(), info));
}

// test_appliance_response_info_full_subtype: the sub type is little endian
TEST(MideaLanApplianceInfoTest, FullSubtype) {
  const std::vector<uint8_t> frame{0xAA, 0x0F, 0xAC, 0x00, 0x00, 0x00, 0x00, 0x00,
                                   0x03, 0xA0, 0xC0, 0xAC, 0x34, 0x12, 0x00};
  ApplianceInfo info;
  ASSERT_TRUE(parse_appliance_info(frame.data(), frame.size(), info));
  EXPECT_EQ(info.device_type, 0xAC);
  EXPECT_EQ(info.subtype, 0x1234);
}

// test_appliance_response_info_missing_high_byte: the high byte defaults to 0
TEST(MideaLanApplianceInfoTest, MissingSubtypeHighByte) {
  const std::vector<uint8_t> frame{0xAA, 0x0E, 0xAC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0xA0, 0xC0, 0xAC, 0x34, 0x00};
  ApplianceInfo info;
  ASSERT_TRUE(parse_appliance_info(frame.data(), frame.size(), info));
  EXPECT_EQ(info.device_type, 0xAC);
  EXPECT_EQ(info.subtype, 0x34);
}

}  // namespace esphome::mideai_protocol::testing::midea_lan
