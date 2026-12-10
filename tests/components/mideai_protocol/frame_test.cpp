// Tests of our own for frame building and validation: behaviour decided in docs/DECISIONS.md (D-016).

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "esphome/components/mideai_protocol/frame.h"
#include "test_helpers.h"

namespace esphome::mideai_protocol::testing {

static constexpr DeviceType AC = DeviceType::DEVICE_TYPE_AIR_CONDITIONER;

TEST(FrameTest, BuildsHeaderPayloadAndChecksum) {
  const std::vector<uint8_t> payload{0x41, 0x81};
  Frame frame = build_frame(AC, FrameType::FRAME_TYPE_QUERY, payload.data(), payload.size());

  // The same frame as msmart-ng builds, whose header bytes are all 0 except the length, device type and
  // frame type.
  EXPECT_EQ(to_hex(to_vector(frame)), "aa0cac0000000000"
                                      "0003"
                                      "4181"
                                      "83");
  EXPECT_EQ(validate_frame(frame.data.data(), frame.size, AC), FrameError::FRAME_ERROR_NONE);
}

TEST(FrameTest, BuildsEmptyPayload) {
  Frame frame = build_frame(AC, FrameType::FRAME_TYPE_QUERY, nullptr, 0);
  EXPECT_EQ(frame.size, FRAME_HEADER_LENGTH + 1);
  EXPECT_EQ(frame.data[1], 10);
  EXPECT_EQ(validate_frame(frame.data.data(), frame.size, AC), FrameError::FRAME_ERROR_NONE);
}

TEST(FrameTest, LargestPayloadFits) {
  std::vector<uint8_t> payload(MAX_FRAME_LENGTH - FRAME_HEADER_LENGTH - 1, 0x55);
  Frame frame = build_frame(AC, FrameType::FRAME_TYPE_QUERY, payload.data(), payload.size());
  EXPECT_EQ(frame.size, MAX_FRAME_LENGTH);
  EXPECT_EQ(frame.data[1], 255);
  EXPECT_EQ(validate_frame(frame.data.data(), frame.size, AC), FrameError::FRAME_ERROR_NONE);
}

TEST(FrameTest, PayloadThatDoesNotFitGivesEmptyFrame) {
  std::vector<uint8_t> payload(MAX_FRAME_LENGTH - FRAME_HEADER_LENGTH, 0x55);
  Frame frame = build_frame(AC, FrameType::FRAME_TYPE_QUERY, payload.data(), payload.size());
  EXPECT_EQ(frame.size, 0u);
}

// C-16: the protocol version as the original Midea module sends it (blaueis-hvacshark-traces).
TEST(FrameTest, ProtocolVersionAsTheOriginalModule) {
  auto version = [](FrameType type, std::vector<uint8_t> payload) {
    return build_frame(AC, type, payload.data(), payload.size()).data[8];
  };
  EXPECT_EQ(version(FrameType::FRAME_TYPE_CONTROL, {0x40, 0x43}), 0);
  EXPECT_EQ(version(FrameType::FRAME_TYPE_QUERY, {0x41, 0x81}), 0);
  EXPECT_EQ(version(FrameType::FRAME_TYPE_QUERY, {0xB1, 0x01}), 0);
  EXPECT_EQ(version(FrameType::FRAME_TYPE_QUERY, {0xB5, 0x01, 0x00}), 3);
  EXPECT_EQ(version(FrameType::FRAME_TYPE_CONTROL, {0xB0, 0x01}), 2);
  EXPECT_EQ(version(FrameType::FRAME_TYPE_QUERY_APPLIANCE, {}), 3);
  EXPECT_EQ(version(FrameType::FRAME_TYPE_NETWORK_STATUS, std::vector<uint8_t>(20, 0)), 2);
  EXPECT_EQ(version(FrameType::FRAME_TYPE_NETWORK_STATUS_QUERY, std::vector<uint8_t>(20, 0)), 2);
}

// The module's capabilities query, byte for byte: aa 0e ac 00 00 00 00 00 03 03 b5 01 00 4d 3d.
TEST(FrameTest, CapabilitiesQueryAsTheOriginalModule) {
  const std::vector<uint8_t> payload{0xB5, 0x01, 0x00, 0x4D};
  Frame frame = build_frame(AC, FrameType::FRAME_TYPE_QUERY, payload.data(), payload.size());
  EXPECT_EQ(to_hex(to_vector(frame)), "aa0eac00000000000303b501004d3d");
}

// C-20: the module's electronic id query, byte for byte (session 4).
TEST(FrameTest, ElectronicIdAsTheOriginalModule) {
  const uint8_t payload[] = {0x00};
  Frame frame = build_frame(DeviceType::DEVICE_TYPE_ANY, FrameType::FRAME_TYPE_ELECTRONIC_ID, payload, 1);
  EXPECT_EQ(to_hex(to_vector(frame)), "aa0bfff400000100000700fa");
}

// C-17: byte 3 as the original Midea module sends it (blaueis-hvacshark-traces): 0 in commands and
// queries, the length XOR the device type in the module's own frames.
TEST(FrameTest, Byte3AsTheOriginalModule) {
  const uint8_t payload[20] = {};
  EXPECT_EQ(build_frame(AC, FrameType::FRAME_TYPE_CONTROL, payload, 20).data[3], 0);
  EXPECT_EQ(build_frame(AC, FrameType::FRAME_TYPE_QUERY, payload, 20).data[3], 0);
  // The module's network status and its answer to the unit's query: aa 1e ac b2
  EXPECT_EQ(build_frame(AC, FrameType::FRAME_TYPE_NETWORK_STATUS, payload, 20).data[3], 0xB2);
  EXPECT_EQ(build_frame(AC, FrameType::FRAME_TYPE_NETWORK_STATUS_QUERY, payload, 20).data[3], 0xB2);
  // The electronic id query: aa 0b ff f4
  EXPECT_EQ(build_frame(DeviceType::DEVICE_TYPE_ANY, FrameType::FRAME_TYPE_ELECTRONIC_ID, payload, 1).data[3], 0xF4);
}

TEST(FrameValidateTest, TooShort) {
  const std::vector<uint8_t> frame = from_hex("aa0cac000000000003");
  EXPECT_EQ(validate_frame(frame.data(), frame.size(), AC), FrameError::FRAME_ERROR_TOO_SHORT);
  EXPECT_EQ(validate_frame(frame.data(), 0, AC), FrameError::FRAME_ERROR_TOO_SHORT);
}

TEST(FrameValidateTest, ShorterThanLengthByte) {
  Frame frame = build_frame(AC, FrameType::FRAME_TYPE_QUERY, nullptr, 0);
  EXPECT_EQ(validate_frame(frame.data.data(), frame.size - 1, AC), FrameError::FRAME_ERROR_TOO_SHORT);
}

TEST(FrameValidateTest, WrongStartByte) {
  std::vector<uint8_t> bytes = to_vector(build_frame(AC, FrameType::FRAME_TYPE_QUERY, nullptr, 0));
  bytes[0] = 0x55;
  EXPECT_EQ(validate_frame(bytes.data(), bytes.size(), AC), FrameError::FRAME_ERROR_START);
}

// A wrong start byte makes the length byte meaningless, so it is reported first.
TEST(FrameValidateTest, WrongStartByteBeatsTooLong) {
  std::vector<uint8_t> bytes = to_vector(build_frame(AC, FrameType::FRAME_TYPE_QUERY, nullptr, 0));
  bytes[0] = 0x55;
  bytes.push_back(0x00);
  EXPECT_EQ(validate_frame(bytes.data(), bytes.size(), AC), FrameError::FRAME_ERROR_START);
}

TEST(FrameValidateTest, LongerThanLengthByte) {
  std::vector<uint8_t> bytes = to_vector(build_frame(AC, FrameType::FRAME_TYPE_QUERY, nullptr, 0));
  bytes.push_back(0x00);
  EXPECT_EQ(validate_frame(bytes.data(), bytes.size(), AC), FrameError::FRAME_ERROR_TOO_LONG);
}

TEST(FrameValidateTest, BadChecksum) {
  std::vector<uint8_t> bytes = to_vector(build_frame(AC, FrameType::FRAME_TYPE_QUERY, nullptr, 0));
  bytes.back() ^= 0x01;
  EXPECT_EQ(validate_frame(bytes.data(), bytes.size(), AC), FrameError::FRAME_ERROR_CHECKSUM);
}

TEST(FrameValidateTest, OtherDeviceType) {
  Frame frame = build_frame(DeviceType::DEVICE_TYPE_COMMERCIAL_AC, FrameType::FRAME_TYPE_QUERY, nullptr, 0);
  EXPECT_EQ(validate_frame(frame.data.data(), frame.size, AC), FrameError::FRAME_ERROR_DEVICE_TYPE);
}

}  // namespace esphome::mideai_protocol::testing
