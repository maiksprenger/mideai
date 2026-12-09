#include "timer.h"

namespace esphome::mideai_protocol {

// Not implemented yet: written test first (see docs/DECISIONS.md, D-004).

CountdownTimer encode_countdown_timer(uint16_t /*minutes*/) { return {}; }

uint16_t parse_countdown_timer(uint8_t /*value*/, uint8_t /*minute_correction*/) { return 0; }

std::array<uint8_t, 3> encode_properties_timer(uint16_t /*minutes*/) { return {}; }

}  // namespace esphome::mideai_protocol
