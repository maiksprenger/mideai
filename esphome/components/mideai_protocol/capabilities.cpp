#include "capabilities.h"

namespace esphome::mideai_protocol {

// Not implemented yet: written test first (see docs/DECISIONS.md, D-004).

bool Capabilities::swing_both() const { return false; }

bool Capabilities::ieco_cool() const { return false; }

bool Capabilities::ieco_heat() const { return false; }

uint8_t Capabilities::ieco_number() const { return 0; }

bool Capabilities::filter_reminder() const { return false; }

bool Capabilities::humidity() const { return false; }

bool Capabilities::target_humidity() const { return false; }

float Capabilities::min_temperature() const { return 0.0f; }

float Capabilities::max_temperature() const { return 0.0f; }

uint8_t Capabilities::rate_select_levels() const { return 0; }

}  // namespace esphome::mideai_protocol
