#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

// Midea UART frame layout. No ESPHome headers here (see docs/DECISIONS.md, D-005).
//
//   [0]     start byte 0xAA
//   [1]     length of everything after the start byte, checksum included
//   [2]     device type
//   [3..7]  zero
//   [8]     protocol version
//   [9]     frame type
//   [10..]  payload
//   [last]  checksum: two's complement of the sum of bytes [1..last-1]
//
// Air conditioner payloads end with a message id and a CRC-8 (see command.h).

namespace esphome::mideai_protocol {

static constexpr uint8_t FRAME_START = 0xAA;
static constexpr size_t FRAME_HEADER_LENGTH = 10;
// The length byte does not count the start byte, so a frame is at most 256 bytes.
static constexpr size_t MAX_FRAME_LENGTH = 256;

enum class DeviceType : uint8_t {
  DEVICE_TYPE_AIR_CONDITIONER = 0xAC,
  DEVICE_TYPE_COMMERCIAL_AC = 0xCC,
  // node-mideahvac: the electronic id query is addressed to any appliance
  DEVICE_TYPE_ANY = 0xFF,
};

enum class FrameType : uint8_t {
  FRAME_TYPE_UNKNOWN = 0x00,
  FRAME_TYPE_CONTROL = 0x02,
  FRAME_TYPE_QUERY = 0x03,
  FRAME_TYPE_REPORT = 0x04,  // unrequested, midea-lan calls it notify1
  FRAME_TYPE_NOTIFY = 0x05,  // unrequested, midea-lan calls it notify2
  FRAME_TYPE_ABNORMAL_REPORT = 0x06,
  FRAME_TYPE_ELECTRONIC_ID = 0x07,         // node-mideahvac; no message id or CRC
  FRAME_TYPE_NETWORK_STATUS = 0x0D,        // sent by the dongle; no message id or CRC
  FRAME_TYPE_NETWORK_STATUS_QUERY = 0x63,  // sent by the unit, asking for a network status
  FRAME_TYPE_QUERY_APPLIANCE = 0xA0,       // appliance info; its payload has no message id or CRC
};

enum class FrameError : uint8_t {
  FRAME_ERROR_NONE = 0,
  FRAME_ERROR_TOO_SHORT,
  FRAME_ERROR_CHECKSUM,
  FRAME_ERROR_DEVICE_TYPE,
  // The payload's last byte is neither its CRC-8 nor its checksum.
  FRAME_ERROR_PAYLOAD_CRC,
};

struct Frame {
  std::array<uint8_t, MAX_FRAME_LENGTH> data{};
  size_t size{0};
};

// Two's complement of the byte sum.
uint8_t frame_checksum(const uint8_t *data, size_t length);

// CRC-8/MAXIM (polynomial 0x31, reflected), as used on air conditioner payloads.
uint8_t crc8(const uint8_t *data, size_t length);

// Wraps a payload in a header and appends the checksum.
Frame build_frame(DeviceType device_type, FrameType frame_type, const uint8_t *payload, size_t length);

// Checks length, checksum and device type. Does not check the payload CRC.
FrameError validate_frame(const uint8_t *frame, size_t length, DeviceType expected_device_type);

}  // namespace esphome::mideai_protocol
