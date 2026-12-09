#pragma once

#include <array>
#include <cstdint>

// Countdown timers, as midea-lan encodes them (https://github.com/wuwentao/midea-lan, MIT).
//
// A state response or a set state command carries a timer as a byte of quarter hours above 0x7F, with
// a minutes field that is subtracted. 0x7F is no timer. A properties command carries
// [switch, hours, minutes].

namespace esphome::mideai_protocol {

struct CountdownTimer {
  uint8_t value{0x7F};  // 0x7F plus quarter hours
  uint8_t minutes{15};  // minutes to subtract, 0 to 15
};

// Clamps to the longest countdown the byte can hold. 0 gives the disarmed value.
CountdownTimer encode_countdown_timer(uint16_t minutes);

// 0 when no timer is set.
uint16_t parse_countdown_timer(uint8_t value, uint8_t minute_correction);

// [switch, hours, minutes] for PROPERTY_ID_POWER_ON_TIMER and PROPERTY_ID_POWER_OFF_TIMER. Hours clamp
// at 255.
std::array<uint8_t, 3> encode_properties_timer(uint16_t minutes);

}  // namespace esphome::mideai_protocol
