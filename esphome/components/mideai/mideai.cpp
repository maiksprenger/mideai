#include "mideai.h"

// Stubs: the interface the tests are written against (D-020). Each is implemented as its tests come up.

namespace esphome::mideai {

void Mideai::setup() {}

void Mideai::loop() {}

void Mideai::dump_config() {}

float Mideai::get_setup_priority() const { return setup_priority::DATA; }

void Mideai::set_timeout(uint32_t timeout_ms) {}
void Mideai::set_frame_gap(uint32_t frame_gap_ms) {}
void Mideai::set_num_attempts(uint8_t num_attempts) {}
void Mideai::set_update_interval(uint32_t update_interval_ms) {}
void Mideai::set_poll_power(bool poll_power) {}
void Mideai::set_log_frames(bool log_frames) {}

bool Mideai::send_raw_frame(const uint8_t *data, size_t length) { return false; }

bool Mideai::send_raw_query(const uint8_t *body, size_t length) { return false; }

void Mideai::write(const uint8_t *data, size_t length) {}

void Mideai::on_frame(mideai_link::Direction direction, const uint8_t *data, size_t length,
                      mideai_protocol::FrameError error) {}

void Mideai::on_response(mideai_protocol::ResponseType type) {}

void Mideai::on_request_done(const mideai_protocol::Frame &request, mideai_link::RequestResult result,
                             uint32_t reply_ms) {}

}  // namespace esphome::mideai
