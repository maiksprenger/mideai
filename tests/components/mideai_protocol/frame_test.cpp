// Tests of our own for frame building and validation: behaviour decided in docs/DECISIONS.md (D-016).

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "esphome/components/mideai_protocol/frame.h"
#include "test_helpers.h"

namespace esphome::mideai_protocol::testing {

static constexpr DeviceType AC = DeviceType::DEVICE_TYPE_AIR_CONDITIONER;

// Puts the settings back after a test that changes them.
struct SettingsGuard {
  FrameSettings saved = frame_settings();
  ~SettingsGuard() { frame_settings() = saved; }
};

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

TEST(FrameTest, SettingsChangeProtocolVersionAndByte3) {
  SettingsGuard guard;
  frame_settings().protocol_version = 3;
  frame_settings().byte3_mode = Byte3Mode::BYTE3_MODE_LENGTH_XOR_DEVICE;

  const uint8_t payload[] = {0x41};
  Frame frame = build_frame(AC, FrameType::FRAME_TYPE_QUERY, payload, 1);

  EXPECT_EQ(frame.data[8], 3);
  EXPECT_EQ(frame.data[3], frame.data[1] ^ 0xAC);
  EXPECT_EQ(validate_frame(frame.data.data(), frame.size, AC), FrameError::FRAME_ERROR_NONE);
}

TEST(FrameTest, DefaultSettingsAreZero) {
  EXPECT_EQ(frame_settings().protocol_version, 0);
  EXPECT_EQ(frame_settings().byte3_mode, Byte3Mode::BYTE3_MODE_ZERO);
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
