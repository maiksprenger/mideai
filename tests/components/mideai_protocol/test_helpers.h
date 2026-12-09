#pragma once

#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "esphome/components/mideai_protocol/frame.h"
#include "esphome/components/mideai_protocol/response.h"
#include "esphome/components/mideai_protocol/state.h"

namespace esphome::mideai_protocol::testing {

// Bytes from a hex string such as "aa1eac00". Test data only, so it does not check its input.
inline std::vector<uint8_t> from_hex(std::string_view hex) {
  auto nibble = [](char c) -> uint8_t {
    if (c >= '0' && c <= '9')
      return c - '0';
    if (c >= 'a' && c <= 'f')
      return c - 'a' + 10;
    return c - 'A' + 10;
  };
  std::vector<uint8_t> bytes;
  for (size_t i = 0; i + 1 < hex.size(); i += 2)
    bytes.push_back(static_cast<uint8_t>(nibble(hex[i]) << 4 | nibble(hex[i + 1])));
  return bytes;
}

inline std::vector<uint8_t> to_vector(const Frame &frame) {
  return {frame.data.begin(), frame.data.begin() + frame.size};
}

// Bytes [begin, end) of a frame. A negative end counts from the end, as in Python slices.
inline std::vector<uint8_t> slice(const Frame &frame, int begin, int end) {
  int size = static_cast<int>(frame.size);
  if (end < 0)
    end += size;
  if (end < begin)
    return {};
  return {frame.data.begin() + begin, frame.data.begin() + end};
}

// CRC-8/MAXIM, computed here so tests do not depend on the code under test.
inline uint8_t reference_crc8(const uint8_t *data, size_t length) {
  uint8_t crc = 0;
  for (size_t i = 0; i < length; i++) {
    crc ^= data[i];
    for (int bit = 0; bit < 8; bit++)
      crc = (crc & 1) ? (crc >> 1) ^ 0x8C : crc >> 1;
  }
  return crc;
}

// Sets the frame checksum after a test changed a byte.
inline void refresh_checksum(std::vector<uint8_t> &frame) {
  uint8_t sum = 0;
  for (size_t i = 1; i + 1 < frame.size(); i++)
    sum += frame[i];
  frame.back() = static_cast<uint8_t>(-sum);
}

// A hex string such as "aa1eac00", the inverse of from_hex.
inline std::string to_hex(const std::vector<uint8_t> &bytes) {
  static const char *digits = "0123456789abcdef";
  std::string s;
  for (uint8_t b : bytes) {
    s += digits[b >> 4];
    s += digits[b & 0xF];
  }
  return s;
}

// Values no response sends, so a test can tell a written field from an untouched one.
static constexpr float MARK_FLOAT = -99.0f;
static constexpr uint16_t MARK_U16 = 0xBEEF;
static constexpr uint8_t MARK_U8 = 0xAB;

inline State marked_state() {
  State state;
  for (float *f :
       {&state.target_temperature, &state.indoor_temperature, &state.outdoor_temperature, &state.pmv,
        &state.indoor_ambient_temperature, &state.indoor_coil_temperature, &state.outdoor_coil_temperature,
        &state.outdoor_ambient_temperature, &state.total_energy, &state.current_energy, &state.real_time_power,
        &state.total_energy_binary, &state.current_energy_binary, &state.real_time_power_binary})
    *f = MARK_FLOAT;
  for (uint16_t *u : {&state.target_indoor_fan_speed, &state.indoor_fan_speed, &state.outdoor_fan_speed,
                      &state.outdoor_unit_power, &state.outdoor_fan_target_speed, &state.outdoor_fan_actual_speed,
                      &state.compressor_current_runtime, &state.compressor_cumulative_hours, &state.power_on_timer,
                      &state.power_off_timer, &state.fresh_filter_time_total, &state.fresh_filter_time_use})
    *u = MARK_U16;
  for (uint8_t *u :
       {&state.operational_mode, &state.fan_speed, &state.swing_mode, &state.target_humidity, &state.error_code,
        &state.compressor_frequency, &state.target_compressor_frequency, &state.compressor_current,
        &state.compressor_voltage, &state.discharge_pipe_temperature, &state.indoor_humidity,
        &state.swing_horizontal_angle, &state.swing_vertical_angle, &state.rate_select, &state.ieco_number,
        &state.fresh_air, &state.fresh_air_exhaust_speed, &state.defrost_phase})
    *u = MARK_U8;
  return state;
}

// A whole captured frame, checked and decoded.
inline ParseResult parse_hex(std::string_view hex, State &state, Capabilities &capabilities,
                             const ParseOptions &options = {}) {
  std::vector<uint8_t> frame = from_hex(hex);
  return parse_frame(frame.data(), frame.size(), state, capabilities, options);
}

inline ParseResult parse_hex(std::string_view hex, State &state, const ParseOptions &options = {}) {
  Capabilities capabilities;
  return parse_hex(hex, state, capabilities, options);
}

inline ParseResult parse_hex(std::string_view hex) {
  State state;
  return parse_hex(hex, state);
}

}  // namespace esphome::mideai_protocol::testing
