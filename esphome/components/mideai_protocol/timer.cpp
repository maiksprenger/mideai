#include "timer.h"

namespace esphome::mideai_protocol {

static constexpr uint8_t TIMER_ARMED = 0x80;
static constexpr uint8_t TIMER_HOURS_MASK = 0x7C;
static constexpr uint8_t TIMER_HOURS_SHIFT = 2;
static constexpr uint8_t TIMER_QUARTER_MASK = 0x03;
static constexpr uint8_t MINUTES_PER_QUARTER = 15;
static constexpr uint16_t MINUTES_PER_HOUR = 60;

uint16_t parse_countdown_timer(uint8_t value, uint8_t minute_correction) {
  if (!(value & TIMER_ARMED))
    return 0;
  uint16_t hours = (value & TIMER_HOURS_MASK) >> TIMER_HOURS_SHIFT;
  uint16_t quarters = value & TIMER_QUARTER_MASK;
  return static_cast<uint16_t>(hours * MINUTES_PER_HOUR + quarters * MINUTES_PER_QUARTER + MINUTES_PER_QUARTER -
                               minute_correction);
}

}  // namespace esphome::mideai_protocol
