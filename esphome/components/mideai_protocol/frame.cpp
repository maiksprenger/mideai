#include "frame.h"

namespace esphome::mideai_protocol {

// Not implemented yet: written test first (see docs/DECISIONS.md, D-004).

uint8_t frame_checksum(const uint8_t * /*data*/, size_t /*length*/) { return 0; }

uint8_t crc8(const uint8_t * /*data*/, size_t /*length*/) { return 0; }

Frame build_frame(DeviceType /*device_type*/, FrameType /*frame_type*/, const uint8_t * /*payload*/,
                  size_t /*length*/) {
  return {};
}

FrameError validate_frame(const uint8_t * /*frame*/, size_t /*length*/, DeviceType /*expected_device_type*/) {
  return FrameError::FRAME_ERROR_NONE;
}

}  // namespace esphome::mideai_protocol
