#include "response.h"

namespace esphome::mideai_protocol {

// Not implemented yet: written test first (see docs/DECISIONS.md, D-004).

ParseResult parse_frame(const uint8_t * /*frame*/, size_t /*length*/, State & /*state*/,
                        Capabilities & /*capabilities*/, const ParseOptions & /*options*/) {
  return {};
}

ResponseType parse_payload(FrameType /*frame_type*/, const uint8_t * /*payload*/, size_t /*length*/, State & /*state*/,
                           Capabilities & /*capabilities*/, const ParseOptions & /*options*/) {
  return ResponseType::RESPONSE_TYPE_NONE;
}

bool parse_appliance_info(const uint8_t * /*frame*/, size_t /*length*/, ApplianceInfo & /*info*/) { return false; }

void parse_state(const uint8_t * /*payload*/, size_t /*length*/, State & /*state*/) {}

void parse_capabilities(const uint8_t * /*payload*/, size_t /*length*/, Capabilities & /*capabilities*/) {}

void parse_properties(const uint8_t * /*payload*/, size_t /*length*/, State & /*state*/) {}

ResponseType parse_group_data(const uint8_t * /*payload*/, size_t /*length*/, State & /*state*/,
                              const ParseOptions & /*options*/) {
  return ResponseType::RESPONSE_TYPE_NONE;
}

void parse_state_report(const uint8_t * /*payload*/, size_t /*length*/, State & /*state*/) {}

void parse_sensor_report(const uint8_t * /*payload*/, size_t /*length*/, State & /*state*/) {}

bool parse_outdoor_unit_report(const uint8_t * /*payload*/, size_t /*length*/, State & /*state*/) { return false; }

void parse_sub_protocol(const uint8_t * /*payload*/, size_t /*length*/, State & /*state*/) {}

void parse_status_payload(const uint8_t * /*data*/, size_t /*length*/, State & /*state*/,
                          const ParseOptions & /*options*/) {}

}  // namespace esphome::mideai_protocol
