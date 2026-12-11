// Tests of our own for frame building and validation: behaviour decided in docs/DECISIONS.md (D-016).

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "esphome/components/mideai_protocol/command.h"
#include "esphome/components/mideai_protocol/frame.h"
#include "esphome/components/mideai_protocol/response.h"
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

// The module's queries, built by our commands with the module's message ids, byte for byte (session 1 at
// 7.64 s, 8.80 s, 7.92 s, 30.93 s and 10.31 s). C-10, C-11, C-15, C-18.
TEST(FrameTest, QueriesAsTheOriginalModule) {
  EXPECT_EQ(to_hex(to_vector(GetStateCommand{}.to_frame(0x04))),
            "aa20ac00000000000003418100ff000000000000000000000000000000000494d8");
  EXPECT_EQ(to_hex(to_vector(GetGroupDataCommand{4}.to_frame(0xDF))),
            "aa20ac000000000000034121014400000000000000000000000000000000df7e2d");
  EXPECT_EQ(to_hex(to_vector(GetGroupDataCommand{5}.to_frame(0x04))),
            "aa20ac000000000000034121014500000000000000000000000000000000046b1a");
  EXPECT_EQ(to_hex(to_vector(GetCapabilitiesCommand{}.to_frame())), "aa0eac00000000000303b501004d3d");
  EXPECT_EQ(to_hex(to_vector(GetCapabilitiesCommand{true}.to_frame())), "aa0fac00000000000303b50101012166");

  GetPropertiesCommand properties;
  for (PropertyId id : {PropertyId::PROPERTY_ID_RATE_SELECT, PropertyId::PROPERTY_ID_SWING_UD_ANGLE,
                        PropertyId::PROPERTY_ID_SWING_LR_ANGLE, PropertyId::PROPERTY_ID_BREEZE_AWAY})
    properties.add(id);
  EXPECT_EQ(to_hex(to_vector(properties.to_frame(0x27))), "aa16ac00000000000003b104480009000a00420027bf03");
}

// C-25: the module's two appliance info queries, byte for byte (session 1 at 35.55 s and 38.12 s), as
// Midea's 2024 Lua plugin has them (a0_query, a0_query_long).
TEST(FrameTest, ApplianceInfoAsTheOriginalModule) {
  EXPECT_EQ(to_hex(to_vector(GetApplianceInfoCommand{false}.to_frame())), "aa0aac000000000003a0a7");
  EXPECT_EQ(to_hex(to_vector(GetApplianceInfoCommand{true}.to_frame())),
            "aa1eac000000000003a0000000000000000000000000000000000000000093");
}

// C-26: the module's display toggle, byte for byte (session 1 at 16.83 s, message id 78).
TEST(FrameTest, ToggleDisplayAsTheOriginalModule) {
  EXPECT_EQ(to_hex(to_vector(ToggleDisplayCommand{}.to_frame(0x78))),
            "aa21ac00000000000003416100ff0200020000000000000000000000000000"
            "78d93a");
}

// C-20: the module's electronic id query, byte for byte (session 4).
TEST(FrameTest, ElectronicIdAsTheOriginalModule) {
  const uint8_t payload[] = {0x00};
  Frame frame = build_frame(DeviceType::DEVICE_TYPE_ANY, FrameType::FRAME_TYPE_ELECTRONIC_ID, payload, 1);
  EXPECT_EQ(to_hex(to_vector(frame)), "aa0bfff400000100000700fa");
}

// The module's RAC serial query, byte for byte (session 4 at 15.35 s): 20 zero bytes, no message id or CRC-8,
// addressed to any appliance, with byte 3 and byte 6 as in its electronic id query.
TEST(FrameTest, RacSerialAsTheOriginalModule) {
  EXPECT_EQ(to_hex(to_vector(GetRacSerialCommand{}.to_frame())), "aa1effe1000001000065"
                                                                 "0000000000000000000000000000000000000000"
                                                                 "9c");
}

// The answer to the unit's network status query (0x63): the network status data with frame type 0x63, as the
// original module sends it (C-17: byte 3 is the length XOR the device type; C-16: version 2) and midea-uart.
TEST(FrameTest, NetworkStatusAnswerAsTheOriginalModule) {
  NetworkStatusCommand status;
  const Frame plain = status.to_frame();
  status.answer = true;
  const Frame answer = status.to_frame();
  ASSERT_EQ(answer.size, plain.size);
  EXPECT_EQ(answer.data[9], 0x63);
  EXPECT_EQ(answer.data[3], answer.data[1] ^ 0xAC);
  EXPECT_EQ(answer.data[8], 2);
  for (size_t i = 10; i + 1 < plain.size; i++)
    EXPECT_EQ(answer.data[i], plain.data[i]) << "byte " << i;
  EXPECT_EQ(validate_frame(answer.data.data(), answer.size, DeviceType::DEVICE_TYPE_AIR_CONDITIONER),
            FrameError::FRAME_ERROR_NONE);
}

// The unit's answer to it (session 4 at 15.43 s): device type 0xAC, no CRC-8. Valid, nothing to decode.
TEST(FrameTest, RacSerialAnswerIsAccepted) {
  const std::vector<uint8_t> frame = from_hex("aa20ac00000000000265"
                                              "00ac0000000000000000000000000000000000000000"
                                              "21");
  State state;
  Capabilities capabilities;
  ParseResult result = parse_frame(frame.data(), frame.size(), state, capabilities);
  EXPECT_EQ(result.error, FrameError::FRAME_ERROR_NONE);
  EXPECT_EQ(result.type, ResponseType::RESPONSE_TYPE_OTHER);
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
