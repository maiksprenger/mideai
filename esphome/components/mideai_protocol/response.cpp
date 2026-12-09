#include "response.h"

namespace esphome::mideai_protocol {

// Not implemented yet: written test first (see docs/DECISIONS.md, D-004).

ParseResult parse_frame(const uint8_t * /*frame*/, size_t /*length*/, State & /*state*/,
                        Capabilities & /*capabilities*/) {
  return {};
}

void parse_state(const uint8_t * /*payload*/, size_t /*length*/, State & /*state*/) {}

void parse_capabilities(const uint8_t * /*payload*/, size_t /*length*/, Capabilities & /*capabilities*/) {}

void parse_properties(const uint8_t * /*payload*/, size_t /*length*/, State & /*state*/) {}

ResponseType parse_group_data(const uint8_t * /*payload*/, size_t /*length*/, State & /*state*/) {
  return ResponseType::RESPONSE_TYPE_NONE;
}

}  // namespace esphome::mideai_protocol
