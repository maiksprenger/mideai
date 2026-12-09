#pragma once

#include <cstddef>
#include <cstdint>

#include "capabilities.h"
#include "frame.h"
#include "state.h"

namespace esphome::mideai_protocol {

enum class ResponseType : uint8_t {
  RESPONSE_TYPE_NONE = 0,  // the frame was rejected
  RESPONSE_TYPE_OTHER,     // a valid frame that is not decoded
  RESPONSE_TYPE_STATE,
  RESPONSE_TYPE_CAPABILITIES,
  RESPONSE_TYPE_PROPERTIES,
  RESPONSE_TYPE_GROUP_1,
  RESPONSE_TYPE_GROUP_2,
  RESPONSE_TYPE_GROUP_4,
  RESPONSE_TYPE_GROUP_5,
  RESPONSE_TYPE_GROUP_7,
  RESPONSE_TYPE_GROUP_11,
};

struct ParseResult {
  FrameError error{FrameError::FRAME_ERROR_NONE};
  ResponseType type{ResponseType::RESPONSE_TYPE_NONE};
};

// Validates a whole air conditioner frame and decodes it into state or capabilities. The payload
// CRC is not checked for properties responses, because some units send a wrong one. Capabilities
// are only decoded from query frames; some units send unrequested ones with another frame type.
ParseResult parse_frame(const uint8_t *frame, size_t length, State &state, Capabilities &capabilities);

// The functions below take a payload: the frame without header, CRC and checksum. Its first byte is
// the response id.
void parse_state(const uint8_t *payload, size_t length, State &state);
void parse_capabilities(const uint8_t *payload, size_t length, Capabilities &capabilities);
void parse_properties(const uint8_t *payload, size_t length, State &state);
// Returns the group that was decoded, or RESPONSE_TYPE_OTHER for a group that is not decoded.
ResponseType parse_group_data(const uint8_t *payload, size_t length, State &state);

}  // namespace esphome::mideai_protocol
