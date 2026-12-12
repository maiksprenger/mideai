#pragma once

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "esphome/components/logger/logger.h"
#include "esphome/components/mideai/mideai.h"
#include "esphome/components/uart/uart_component.h"
#include "esphome/core/application.h"

namespace esphome::mideai::testing {

// What `f` logged. The test logger prints only while it has a baud rate (as ESPHome's pcf8563 tests do).
template<typename F> std::string captured_log(F &&f) {
  const uint32_t baud_rate = logger::global_logger->get_baud_rate();
  logger::global_logger->set_baud_rate(115200);
  ::testing::internal::CaptureStdout();
  f();
  std::string log = ::testing::internal::GetCapturedStdout();
  logger::global_logger->set_baud_rate(baud_rate);
  return log;
}

// How often `what` occurs in `text`
inline size_t count_of(const std::string &text, const std::string &what) {
  size_t count = 0;
  for (size_t at = text.find(what); at != std::string::npos; at = text.find(what, at + what.size()))
    count++;
  return count;
}

// Mock UART: bytes in rx are what the shell reads, written holds what it wrote.
class MockUARTComponent : public uart::UARTComponent {
 public:
  void write_array(const uint8_t *data, size_t len) override {
    this->written.insert(this->written.end(), data, data + len);
  }
  bool read_array(uint8_t *data, size_t len) override {
    if (this->rx.size() < len)
      return false;
    std::copy(this->rx.begin(), this->rx.begin() + len, data);
    this->rx.erase(this->rx.begin(), this->rx.begin() + len);
    return true;
  }
  size_t available() override { return this->rx.size(); }
  MOCK_METHOD(bool, peek_byte, (uint8_t *data), (override));
  MOCK_METHOD(uart::UARTFlushResult, flush, (), (override));
  MOCK_METHOD(void, check_logger_conflict, (), (override));
#if defined(USE_ESP8266) || defined(USE_ESP32)
  void load_settings(bool dump_config) override {}
#endif

  std::vector<uint8_t> rx;
  std::vector<uint8_t> written;
};

// Frames from authors_first_dimstal_unit (own_captures.md, 2026-12-11)
// State: heating at 22 C, fan auto, room 22 C
static constexpr const char *STATE_HEAT_22 = "aa23ac00000000000203c00186667f7f00008000005e340a001000000000000000494fbd";
// State: off, last in heat at 21 C, fan auto
static constexpr const char *STATE_OFF = "aa23ac00000000000203c00085667f7f000000000062340900200000000000000050e193";
// The two capabilities pages
static constexpr const char *CAPABILITIES = "aa3dac00000000000203b50a12020101180001001402010115020101160201001a02010110"
                                            "0201011f020100250207203c203c203c00400001000100c83a";
static constexpr const char *CAPABILITIES_2 =
    "aa2fac00000000000203b5081e0201011302010122020100190201003900010142000101090001010a00010100008bc8";

inline std::vector<uint8_t> from_hex(std::string_view hex) {
  std::vector<uint8_t> bytes;
  auto nibble = [](char c) -> uint8_t { return c <= '9' ? c - '0' : (c | 0x20) - 'a' + 10; };
  for (size_t i = 0; i + 1 < hex.size(); i += 2)
    bytes.push_back((nibble(hex[i]) << 4) | nibble(hex[i + 1]));
  return bytes;
}

inline std::vector<uint8_t> bytes_of(const mideai_protocol::Frame &frame) {
  return std::vector<uint8_t>(frame.data.begin(), frame.data.begin() + frame.size);
}

}  // namespace esphome::mideai::testing
