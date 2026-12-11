#pragma once

#include <cstdint>

// Countdown timers, as midea-lan decodes them (https://github.com/wuwentao/midea-lan, MIT).
//
// A state response carries a timer as a byte of quarter hours above 0x7F, with a minutes field that is
// subtracted. 0x7F is no timer. Timers are read only: we do not write them (C-13).

namespace esphome::mideai_protocol {

// 0 when no timer is set.
uint16_t parse_countdown_timer(uint8_t value, uint8_t minute_correction);

}  // namespace esphome::mideai_protocol
