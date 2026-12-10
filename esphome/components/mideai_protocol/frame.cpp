#include "frame.h"

namespace esphome::mideai_protocol {

// Not implemented yet: written test first (see docs/DECISIONS.md, D-004).

uint8_t frame_checksum(const uint8_t *data, size_t length) {
  uint8_t sum = 0;
  for (size_t i = 0; i < length; i++)
    sum += data[i];
  return static_cast<uint8_t>(-sum);
}

// Bitwise: a 256 byte table is not worth the flash on an ESP8266, and frames
// are short.
uint8_t crc8(const uint8_t *data, size_t length) {
  uint8_t crc = 0;
  for (size_t i = 0; i < length; i++) {
    crc ^= data[i];
    for (int bit = 0; bit < 8; bit++)
      crc = (crc & 1) ? (crc >> 1) ^ 0x8C : crc >> 1;
  }
  return crc;
}

FrameSettings &frame_settings() {
  static FrameSettings settings;
  return settings;
}

uint8_t header_byte3(FrameType frame_type, uint8_t length, uint8_t device_type) {
  switch (frame_type) {
    case FrameType::FRAME_TYPE_ELECTRONIC_ID:
    case FrameType::FRAME_TYPE_NETWORK_STATUS:
    case FrameType::FRAME_TYPE_NETWORK_STATUS_QUERY:
      return length ^ device_type;
    default:
      return 0;
  }
}

Frame build_frame(DeviceType device_type, FrameType frame_type, const uint8_t *payload, size_t length) {
  Frame frame;
  // Header, payload and checksum
  if (length > MAX_FRAME_LENGTH - FRAME_HEADER_LENGTH - 1)
    return frame;
  const FrameSettings &settings = frame_settings();
  frame.size = FRAME_HEADER_LENGTH + length + 1;
  frame.data[0] = FRAME_START;
  frame.data[1] = static_cast<uint8_t>(frame.size - 1);
  frame.data[2] = static_cast<uint8_t>(device_type);
  frame.data[3] = header_byte3(frame_type, frame.data[1], frame.data[2]);
  frame.data[8] = settings.protocol_version;
  frame.data[9] = static_cast<uint8_t>(frame_type);
  for (size_t i = 0; i < length; i++)
    frame.data[FRAME_HEADER_LENGTH + i] = payload[i];
  frame.data[frame.size - 1] = frame_checksum(&frame.data[1], frame.size - 2);
  return frame;
}

FrameError validate_frame(const uint8_t *frame, size_t length, DeviceType expected_device_type) {
  if (length < FRAME_HEADER_LENGTH + 1 || length < static_cast<size_t>(frame[1]) + 1)
    return FrameError::FRAME_ERROR_TOO_SHORT;
  if (frame[0] != FRAME_START)
    return FrameError::FRAME_ERROR_START;
  if (length > static_cast<size_t>(frame[1]) + 1)
    return FrameError::FRAME_ERROR_TOO_LONG;
  if (frame_checksum(frame + 1, length - 2) != frame[length - 1])
    return FrameError::FRAME_ERROR_CHECKSUM;
  if (frame[2] != static_cast<uint8_t>(expected_device_type))
    return FrameError::FRAME_ERROR_DEVICE_TYPE;
  return FrameError::FRAME_ERROR_NONE;
}

}  // namespace esphome::mideai_protocol
