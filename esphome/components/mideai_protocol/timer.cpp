#include "timer.h"

namespace esphome::mideai_protocol {

static constexpr uint8_t TIMER_ARMED = 0x80;
static constexpr uint8_t TIMER_HOURS_MASK = 0x7C;
static constexpr uint8_t TIMER_HOURS_SHIFT = 2;
static constexpr uint8_t TIMER_QUARTER_MASK = 0x03;
static constexpr uint8_t TIMER_DISARMED = 0x7F;
static constexpr uint8_t MINUTES_PER_QUARTER = 15;
static constexpr uint16_t MINUTES_PER_HOUR = 60;
// 31 hours and 3 quarters, plus 14 minutes: the most the byte and its correction hold.
static constexpr uint16_t MAX_COUNTDOWN_MINUTES = 31 * MINUTES_PER_HOUR + 59;

CountdownTimer encode_countdown_timer(uint16_t minutes) {
  if (minutes == 0)
    return {TIMER_DISARMED, MINUTES_PER_QUARTER};
  if (minutes > MAX_COUNTDOWN_MINUTES)
    minutes = MAX_COUNTDOWN_MINUTES;
  uint16_t hours = minutes / MINUTES_PER_HOUR;
  uint16_t rest = minutes % MINUTES_PER_HOUR;
  uint16_t quarters = rest / MINUTES_PER_QUARTER;
  uint16_t extra = rest % MINUTES_PER_QUARTER;
  CountdownTimer timer;
  timer.value = static_cast<uint8_t>(TIMER_ARMED | (hours << TIMER_HOURS_SHIFT) | quarters);
  timer.minutes = static_cast<uint8_t>(MINUTES_PER_QUARTER - extra);
  return timer;
}

uint16_t parse_countdown_timer(uint8_t value, uint8_t minute_correction) {
  if (!(value & TIMER_ARMED))
    return 0;
  uint16_t hours = (value & TIMER_HOURS_MASK) >> TIMER_HOURS_SHIFT;
  uint16_t quarters = value & TIMER_QUARTER_MASK;
  return static_cast<uint16_t>(hours * MINUTES_PER_HOUR + quarters * MINUTES_PER_QUARTER + MINUTES_PER_QUARTER -
                               minute_correction);
}

std::array<uint8_t, 3> encode_properties_timer(uint16_t minutes) {
  if (minutes == 0)
    return {0x00, 0x00, 0x00};
  uint16_t hours = minutes / MINUTES_PER_HOUR;
  uint16_t rest = minutes % MINUTES_PER_HOUR;
  if (hours > 255) {
    hours = 255;
    rest = 0;
  }
  return {0x01, static_cast<uint8_t>(hours), static_cast<uint8_t>(rest)};
}

}  // namespace esphome::mideai_protocol
