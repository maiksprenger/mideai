#pragma once

// Helpers for the tests derived from midea-lan (MIT), see midea_lan.md.

#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "esphome/components/mideai_protocol/response.h"
#include "test_helpers.h"

namespace esphome::mideai_protocol::testing::midea_lan {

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

// midea-lan builds a response as header + body and strips the body's last byte as the frame checksum.
// What is left is passed here as the payload, including the byte where a real frame has its CRC-8;
// midea-lan's length limits count that byte (msmart-ng's payloads do not, see midea_lan.md).
inline std::vector<uint8_t> visible(std::vector<uint8_t> body) {
  if (!body.empty())
    body.pop_back();
  return body;
}

inline ResponseType parse_body(FrameType frame_type, const std::vector<uint8_t> &body, State &state,
                               Capabilities &capabilities, const ParseOptions &options = {}) {
  std::vector<uint8_t> payload = visible(body);
  return parse_payload(frame_type, payload.data(), payload.size(), state, capabilities, options);
}

inline ResponseType parse_body(FrameType frame_type, const std::vector<uint8_t> &body, State &state,
                               const ParseOptions &options = {}) {
  Capabilities capabilities;
  return parse_body(frame_type, body, state, capabilities, options);
}

// A body of n zero bytes with some bytes set, as midea-lan's tests build them.
inline std::vector<uint8_t> body_of(size_t n, std::initializer_list<std::pair<size_t, uint8_t>> set) {
  std::vector<uint8_t> body(n, 0);
  for (auto [index, value] : set)
    body[index] = value;
  return body;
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

// The payload of a captured frame: without header and frame checksum, as midea-lan reads it. For
// captured frames whose length byte or checksum does not match.
inline std::vector<uint8_t> frame_body(std::string_view hex) {
  std::vector<uint8_t> frame = from_hex(hex);
  return {frame.begin() + 10, frame.end() - 1};
}

inline ResponseType parse_frame_body(std::string_view hex, State &state, const ParseOptions &options = {}) {
  std::vector<uint8_t> frame = from_hex(hex);
  std::vector<uint8_t> payload(frame.begin() + 10, frame.end() - 1);
  Capabilities capabilities;
  return parse_payload(static_cast<FrameType>(frame[9]), payload.data(), payload.size(), state, capabilities, options);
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

inline std::string to_string(const std::vector<uint8_t> &bytes) {
  static const char *digits = "0123456789abcdef";
  std::string s;
  for (uint8_t b : bytes) {
    s += digits[b >> 4];
    s += digits[b & 0xF];
  }
  return s;
}

}  // namespace esphome::mideai_protocol::testing::midea_lan
