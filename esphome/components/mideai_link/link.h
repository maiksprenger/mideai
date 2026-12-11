#pragma once

// The device layer's core (D-020): everything about talking to the unit that is not ESPHome. It is given the
// bytes that came in and the time, and hands the frames to write to its listener. It never reads a clock or a
// UART itself, so the tests drive it with any time they like. How it talks to the unit is D-018.

#include <cstddef>
#include <cstdint>

#include "esphome/components/mideai_protocol/capabilities.h"
#include "esphome/components/mideai_protocol/command.h"
#include "esphome/components/mideai_protocol/frame.h"
#include "esphome/components/mideai_protocol/response.h"
#include "esphome/components/mideai_protocol/state.h"
#include "esphome/core/frame_reader.h"

namespace esphome::mideai_link {

using mideai_protocol::ApplianceInfo;
using mideai_protocol::Capabilities;
using mideai_protocol::Frame;
using mideai_protocol::FrameError;
using mideai_protocol::NetworkStatusCommand;
using mideai_protocol::ParseOptions;
using mideai_protocol::ResponseType;
using mideai_protocol::State;

// The UART runs at 9600 baud, 8N1: ten bits a byte.
static constexpr uint32_t BAUD_RATE = 9600;

// How long `length` bytes take on the wire, in whole milliseconds, rounded up.
constexpr uint32_t wire_time_ms(size_t length) { return (length * 10 * 1000 + BAUD_RATE - 1) / BAUD_RATE; }

// How many requests of the user (commands, raw frames) can wait at once.
static constexpr size_t REQUEST_QUEUE_SIZE = 4;

// The length rule for the frame reader (D-014): the length byte counts every byte after the start byte, so a
// frame is the length byte plus one.
struct MideaFrameLength {
  static constexpr size_t KNOWN_AT = 2;
  static constexpr size_t get(const uint8_t *buf) { return static_cast<size_t>(buf[1]) + 1; }
};
// Byte 2 is the device type in every frame: an air conditioner (0xAC), a commercial one (0xCC) or any
// appliance (0xFF). Anything else is not the start of a frame, so noise ending in 0xAA does not hold back the
// frame after it until the line goes quiet.
inline bool plausible_frame_start(const uint8_t *buf) { return buf[2] == 0xAC || buf[2] == 0xCC || buf[2] == 0xFF; }
using MideaFrameReader = LengthFrameReader<
    mideai_protocol::MAX_FRAME_LENGTH,
    FrameFormat<FrameHeader<mideai_protocol::FRAME_START>, MideaFrameLength,
                FrameMinLength<mideai_protocol::FRAME_HEADER_LENGTH + 1>, CheckFirstBytes<3, plausible_frame_start>>>;

struct LinkConfig {
  // How long to wait for an answer, from the end of the sent frame (D-018).
  uint32_t timeout_ms{300};
  // The least time between the end of a frame we sent and the start of the next one.
  uint32_t frame_gap_ms{300};
  // How often a request is sent before it is given up.
  uint8_t num_attempts{3};
  // How often the state is asked for.
  uint32_t update_interval_ms{1000};
  // How often the network status is sent (0x0D).
  uint32_t network_status_interval_ms{120000};
  // How often group 4 (power and energy) is asked for, when poll_power is set.
  uint32_t power_interval_ms{30000};
  bool poll_power{false};
  // A partial frame with no new byte for this long is given up: the line has gone quiet.
  uint32_t line_quiet_ms{50};
  ParseOptions parse_options{};
};

enum class Direction : uint8_t {
  DIRECTION_SENT,
  DIRECTION_RECEIVED,
};

enum class RequestResult : uint8_t {
  // The unit answered.
  REQUEST_RESULT_ANSWERED,
  // No answer after every attempt.
  REQUEST_RESULT_GIVEN_UP,
  // Sent; no answer is waited for.
  REQUEST_RESULT_SENT,
};

// What the link tells the device around it. write() is the only one that must do something.
class LinkListener {
 public:
  virtual ~LinkListener() = default;
  // Put these bytes on the UART now.
  virtual void write(const uint8_t *data, size_t length) = 0;
  // Every whole frame sent or received, valid or not (`error`), for log_frames.
  virtual void on_frame(Direction direction, const uint8_t *data, size_t length, FrameError error) {}
  // A frame from the unit changed the state, the capabilities or the appliance info.
  virtual void on_response(ResponseType type) {}
  // A request is done. `reply_ms` is from the end of the last attempt sent to the end of the answer.
  virtual void on_request_done(const Frame &request, RequestResult result, uint32_t reply_ms) {}
};

class Link {
 public:
  explicit Link(LinkListener *listener, const LinkConfig &config = {});

  // Replaces the settings. Takes effect from the next start().
  void configure(const LinkConfig &config);
  const LinkConfig &config() const { return this->config_; }

  // Begins the start-up: the electronic id query, the RAC serial query, the appliance info, the network status,
  // the capabilities, then polling (D-018).
  void start(uint32_t now);
  // Bytes from the UART, in whatever pieces they came. Answers the unit's network status query and echoes its
  // notifications at once.
  void receive(const uint8_t *data, size_t length, uint32_t now);
  // Sends what is due and gives up on what took too long. Call it often: the link is only as punctual as this.
  void loop(uint32_t now);

  // A request of the user, sent ahead of start-up and polling, in the order they came. Without
  // `expects_answer` it counts as done once written. False when the queue is full.
  bool request(const Frame &frame, bool expects_answer = true);
  // The message id for the next frame that carries one. Each call gives a new one.
  uint8_t next_message_id();

  // What the network status says, from the next one sent on.
  void set_network_status(const NetworkStatusCommand &status);

  const State &state() const { return this->state_; }
  const Capabilities &capabilities() const { return this->capabilities_; }
  const ApplianceInfo &appliance_info() const { return this->appliance_info_; }
  // True once the start-up is done and polling has begun.
  bool started() const;
  // True while a request waits for its answer.
  bool busy() const;

 protected:
  // What a request is for, so its end can move the start-up on.
  enum class Purpose : uint8_t {
    PURPOSE_USER,
    PURPOSE_START_UP,
    PURPOSE_POLL,
  };
  enum class Step : uint8_t {
    STEP_IDLE,  // not started
    STEP_ELECTRONIC_ID,
    STEP_RAC_SERIAL,
    STEP_APPLIANCE_INFO,
    STEP_NETWORK_STATUS,
    STEP_CAPABILITIES,
    STEP_CAPABILITIES_2,
    STEP_DONE,
  };
  struct Request {
    Frame frame{};
    bool expects_answer{true};
    Purpose purpose{Purpose::PURPOSE_USER};
  };

  // The next request due, if any: the user's first, then the start-up, then polling.
  bool next_request_(uint32_t now, Request &request);
  void send_(const Request &request, uint32_t now);
  void write_(const uint8_t *data, size_t length, uint32_t now);
  void finish_(RequestResult result, uint32_t reply_ms);
  bool handle_frame_(const uint8_t *frame, size_t length, uint32_t now);
  // Whether a valid frame from the unit answers the request waiting: the same frame type and, for commands and
  // queries, the reply that request gets (C0 to set state and the state query, C1 with the same group to a
  // group query, the same id to the rest). A late answer to an earlier request does not end the wait.
  bool answers_current_(const uint8_t *frame, size_t length) const;
  // The partial frame has had no new byte for line_quiet_ms: search it for frames, then drop it.
  void give_up_partial_frame_(uint32_t now);
  // Whether `elapsed` ms have passed since `since`, written to work across the clock's wrap.
  static bool passed_(uint32_t now, uint32_t since, uint32_t elapsed) { return now - since >= elapsed; }
  NetworkStatusCommand network_status_(bool answer) const;

  LinkListener *listener_;
  LinkConfig config_;
  State state_{};
  Capabilities capabilities_{};
  ApplianceInfo appliance_info_{};
  NetworkStatusCommand network_status_command_{};

  MideaFrameReader reader_{};
  uint32_t last_byte_at_{0};

  Request queue_[REQUEST_QUEUE_SIZE]{};
  size_t queue_head_{0};
  size_t queue_count_{0};

  // The request on the wire or waiting for its answer
  Request current_{};
  bool waiting_{false};
  uint8_t attempts_{0};
  uint32_t current_sent_at_{0};

  // The last frame written, for frame_gap
  bool sent_any_{false};
  uint32_t last_write_at_{0};
  uint32_t last_write_length_{0};

  // Set by start(): until then the link sends nothing, it only listens
  bool running_{false};
  Step step_{Step::STEP_IDLE};
  uint32_t last_state_poll_at_{0};
  uint32_t last_power_poll_at_{0};
  uint32_t last_network_status_at_{0};
  bool state_polled_{false};
  bool power_polled_{false};

  uint8_t message_id_{0};
};

}  // namespace esphome::mideai_link
