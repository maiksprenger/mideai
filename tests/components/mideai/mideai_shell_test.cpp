// The ESPHome shell around mideai_link (D-020): the UART, the loop clock, the settings and the raw actions. What
// the link does with them is tested in tests/components/mideai_link.

#include <string>

#include "common.h"

#include "esphome/components/mideai_protocol/command.h"

namespace esphome::mideai::testing {

using ::testing::NiceMock;
using namespace mideai_protocol;

class MideaiShellTest : public ::testing::Test {
 protected:
  void SetUp() override { this->mideai_.set_uart_parent(&this->uart_); }

  // setup() at t0_ + `at`.
  void setup_(uint32_t at = 0) {
    LoopBlockingGuard clock{nullptr, nullptr, this->t0_ + at};
    this->mideai_.setup();
  }
  // One pass of loop() at t0_ + `at`, with `bytes` arriving at the UART first.
  void loop_(uint32_t at, const std::vector<uint8_t> &bytes = {}) {
    this->uart_.rx.insert(this->uart_.rx.end(), bytes.begin(), bytes.end());
    LoopBlockingGuard clock{nullptr, nullptr, this->t0_ + at};
    this->mideai_.loop();
  }
  // loop() every millisecond from `from` to `to`.
  void loop_through_(uint32_t from, uint32_t to) {
    for (uint32_t at = from; at <= to; at++)
      this->loop_(at);
  }

  const uint32_t t0_{5000};
  NiceMock<MockUARTComponent> uart_;
  Mideai mideai_;
};

TEST_F(MideaiShellTest, SetupSendsTheFirstFrameOfTheStartUp) {
  this->setup_();
  EXPECT_EQ(this->uart_.written, bytes_of(GetElectronicIdCommand{}.to_frame()));
}

// The link runs on the loop clock: the second frame goes out frame_gap after the first has left.
TEST_F(MideaiShellTest, LoopGivesTheLinkTheClock) {
  this->setup_();
  size_t first = this->uart_.written.size();
  ASSERT_GT(first, 0u);
  uint32_t end = mideai_link::wire_time_ms(first);
  this->loop_through_(1, end + 299);
  EXPECT_EQ(this->uart_.written.size(), first);
  this->loop_(end + 300);
  EXPECT_EQ(std::vector<uint8_t>(this->uart_.written.begin() + first, this->uart_.written.end()),
            bytes_of(GetRacSerialCommand{}.to_frame()));
}

TEST_F(MideaiShellTest, BytesFromTheUartReachTheLink) {
  this->setup_();
  uint32_t end = mideai_link::wire_time_ms(this->uart_.written.size());
  this->loop_through_(1, end + 300);
  ASSERT_TRUE(this->mideai_.link().busy());
  // The unit's answer to the RAC serial query (tests/components/mideai_protocol/frame_test.cpp)
  this->loop_(end + 400, from_hex(std::string("aa20ac0000000000026500ac") + std::string(40, '0') + "21"));
  EXPECT_FALSE(this->mideai_.link().busy());
}

TEST_F(MideaiShellTest, SettingsReachTheLink) {
  this->mideai_.set_timeout(100);
  this->mideai_.set_frame_gap(20);
  this->mideai_.set_num_attempts(2);
  this->mideai_.set_update_interval(2500);
  this->mideai_.set_poll_power(true);
  this->setup_();
  const mideai_link::LinkConfig &config = this->mideai_.link().config();
  EXPECT_EQ(config.timeout_ms, 100u);
  EXPECT_EQ(config.frame_gap_ms, 20u);
  EXPECT_EQ(config.num_attempts, 2u);
  EXPECT_EQ(config.update_interval_ms, 2500u);
  EXPECT_TRUE(config.poll_power);
}

TEST_F(MideaiShellTest, RawFrameIsSentAsItIs) {
  this->setup_();
  size_t before = this->uart_.written.size();
  std::vector<uint8_t> raw = from_hex("aa0bac00000000000003410f");
  ASSERT_TRUE(this->mideai_.send_raw_frame(raw.data(), raw.size()));
  this->loop_through_(1, 500);
  ASSERT_GE(this->uart_.written.size(), before + raw.size());
  EXPECT_EQ(
      std::vector<uint8_t>(this->uart_.written.begin() + before, this->uart_.written.begin() + before + raw.size()),
      raw);
}

// A raw query gets a message id and its CRC-8, and is a valid frame.
TEST_F(MideaiShellTest, RawQueryIsAWholeFrame) {
  this->setup_();
  size_t before = this->uart_.written.size();
  std::vector<uint8_t> body = from_hex("41210145000000000000000000000000000000000000");
  ASSERT_TRUE(this->mideai_.send_raw_query(body.data(), body.size()));
  this->loop_through_(1, 500);
  ASSERT_GT(this->uart_.written.size(), before);
  std::vector<uint8_t> sent(this->uart_.written.begin() + before, this->uart_.written.end());
  ASSERT_GE(sent.size(), 2u);
  ASSERT_EQ(sent[1] + 1u, sent.size());
  EXPECT_EQ(validate_frame(sent.data(), sent.size(), DeviceType::DEVICE_TYPE_AIR_CONDITIONER),
            FrameError::FRAME_ERROR_NONE);
  EXPECT_EQ(sent[9], 0x03);
  EXPECT_EQ(std::vector<uint8_t>(sent.begin() + 10, sent.begin() + 10 + body.size()), body);
}

TEST_F(MideaiShellTest, RawQueryTooLongIsRefused) {
  this->setup_();
  std::vector<uint8_t> body(250, 0x41);
  EXPECT_FALSE(this->mideai_.send_raw_query(body.data(), body.size()));
}

// start_on_boot: false: setup() sends nothing, the link only listens until start() (D-018).
TEST_F(MideaiShellTest, WithoutStartOnBootNothingIsSent) {
  this->mideai_.set_start_on_boot(false);
  this->setup_();
  this->loop_through_(1, 3000);
  EXPECT_TRUE(this->uart_.written.empty());
}

TEST_F(MideaiShellTest, StartStartsTheStartUp) {
  this->mideai_.set_start_on_boot(false);
  this->setup_();
  this->loop_through_(1, 100);
  {
    LoopBlockingGuard clock{nullptr, nullptr, this->t0_ + 100};
    this->mideai_.start();
  }
  EXPECT_EQ(this->uart_.written, bytes_of(GetElectronicIdCommand{}.to_frame()));
}

// The entities hear what changed through callbacks: the shell does not know them (D-020).
TEST_F(MideaiShellTest, ResponsesReachTheCallbacks) {
  std::vector<ResponseType> heard;
  this->mideai_.add_on_response_callback([&heard](ResponseType type) { heard.push_back(type); });
  this->mideai_.set_start_on_boot(false);
  this->setup_();
  // authors_first_dimstal_unit's state, heating at 22 C
  this->loop_(10, from_hex(STATE_HEAT_22));
  ASSERT_EQ(heard.size(), 1u);
  EXPECT_EQ(heard[0], ResponseType::RESPONSE_TYPE_STATE);
}

// Set state goes out as a request, with the next message id, ahead of polling.
TEST_F(MideaiShellTest, SetStateIsARequest) {
  this->mideai_.set_start_on_boot(false);
  this->setup_();
  SetStateCommand command;
  command.power_on = true;
  command.operational_mode = 4;
  command.target_temperature = 23.0f;
  ASSERT_TRUE(this->mideai_.set_state(command));
  {
    LoopBlockingGuard clock{nullptr, nullptr, this->t0_ + 10};
    this->mideai_.start();
  }
  const std::vector<uint8_t> expected = bytes_of(command.to_frame(1));
  ASSERT_GE(this->uart_.written.size(), expected.size());
  EXPECT_EQ(std::vector<uint8_t>(this->uart_.written.begin(), this->uart_.written.begin() + expected.size()), expected);
}

// While follow me is wanted, every set state carries its flag, so a change of mode does not end it (C-22).
TEST_F(MideaiShellTest, SetStateCarriesFollowMe) {
  this->mideai_.set_start_on_boot(false);
  this->setup_();
  this->mideai_.set_follow_me(true);
  this->mideai_.set_follow_me_temperature(20.5f);
  SetStateCommand command;
  command.power_on = true;
  command.operational_mode = 2;
  ASSERT_TRUE(this->mideai_.set_state(command));
  {
    LoopBlockingGuard clock{nullptr, nullptr, this->t0_ + 10};
    this->mideai_.start();
  }
  command.follow_me = true;
  const std::vector<uint8_t> expected = bytes_of(command.to_frame(1));
  ASSERT_GE(this->uart_.written.size(), expected.size());
  EXPECT_EQ(std::vector<uint8_t>(this->uart_.written.begin(), this->uart_.written.begin() + expected.size()), expected);
}

// log_frames: every frame is logged, sent ones with >>>, received ones with <<<, an invalid one as a warning.
TEST_F(MideaiShellTest, LogFramesLogsEveryFrame) {
  this->mideai_.set_log_frames(true);
  this->mideai_.set_start_on_boot(false);
  this->setup_();
  std::vector<uint8_t> state = from_hex(STATE_HEAT_22);
  std::vector<uint8_t> broken = state;
  broken.back() ^= 0xFF;  // the checksum
  const std::string log = captured_log([&] {
    this->loop_(10, state);
    this->loop_(20, broken);
    {
      LoopBlockingGuard clock{nullptr, nullptr, this->t0_ + 30};
      this->mideai_.start();
    }
  });
  EXPECT_NE(log.find("<<< AA 23 AC"), std::string::npos) << log;
  EXPECT_NE(log.find("(invalid, error"), std::string::npos) << log;
  EXPECT_NE(log.find(">>> AA"), std::string::npos) << log;
}

TEST_F(MideaiShellTest, WithoutLogFramesNoFramesAreLogged) {
  this->mideai_.set_start_on_boot(false);
  this->setup_();
  const std::string log = captured_log([&] { this->loop_(10, from_hex(STATE_HEAT_22)); });
  EXPECT_EQ(log.find("<<<"), std::string::npos) << log;
}

// A UART that reports more than it can read: the loop stops reading instead of handing on garbage.
class ShortUART : public MockUARTComponent {
 public:
  size_t available() override { return this->rx.size() + 1; }
};

TEST_F(MideaiShellTest, FailedReadIsNotHandedOn) {
  NiceMock<ShortUART> uart;
  Mideai mideai;
  mideai.set_uart_parent(&uart);
  mideai.set_start_on_boot(false);
  std::vector<ResponseType> heard;
  mideai.add_on_response_callback([&heard](ResponseType type) { heard.push_back(type); });
  std::vector<uint8_t> state = from_hex(STATE_HEAT_22);
  uart.rx.insert(uart.rx.end(), state.begin(), state.end());
  LoopBlockingGuard clock{nullptr, nullptr, this->t0_};
  mideai.setup();
  mideai.loop();
  EXPECT_TRUE(heard.empty());
  EXPECT_EQ(uart.rx.size(), state.size());
}

TEST_F(MideaiShellTest, DumpConfigShowsTheSettings) {
  this->mideai_.add_poll_group(1);
  this->mideai_.add_poll_group(11);
  this->setup_();
  const std::string log = captured_log([&] { this->mideai_.dump_config(); });
  EXPECT_NE(log.find("Group polling: 0x0802"), std::string::npos) << log;
  EXPECT_EQ(this->mideai_.get_setup_priority(), setup_priority::DATA);
}

// Each yes/no setting both ways.
TEST_F(MideaiShellTest, DumpConfigShowsYesAndNo) {
  this->mideai_.set_poll_power(true);
  this->mideai_.set_log_frames(true);
  this->mideai_.set_start_on_boot(false);
  this->setup_();
  std::string log = captured_log([&] { this->mideai_.dump_config(); });
  EXPECT_NE(log.find("Power polling: YES"), std::string::npos) << log;
  EXPECT_NE(log.find("Log frames: YES"), std::string::npos) << log;
  EXPECT_NE(log.find("Start on boot: NO"), std::string::npos) << log;
  Mideai other;
  other.set_uart_parent(&this->uart_);
  log = captured_log([&] { other.dump_config(); });
  EXPECT_NE(log.find("Power polling: NO"), std::string::npos) << log;
  EXPECT_NE(log.find("Log frames: NO"), std::string::npos) << log;
  EXPECT_NE(log.find("Start on boot: YES"), std::string::npos) << log;
}

TEST_F(MideaiShellTest, DumpConfigWithoutGroups) {
  this->setup_();
  const std::string log = captured_log([&] { this->mideai_.dump_config(); });
  EXPECT_FALSE(log.empty());
  EXPECT_EQ(log.find("Group polling"), std::string::npos) << log;
}

// Group 4 is the power poll; groups outside 1 to 15 do not exist and are ignored.
TEST_F(MideaiShellTest, PollGroups) {
  this->mideai_.add_poll_group(4);
  this->mideai_.add_poll_group(0);
  this->mideai_.add_poll_group(16);
  this->mideai_.add_poll_group(15);
  this->setup_();
  const mideai_link::LinkConfig &config = this->mideai_.link().config();
  EXPECT_TRUE(config.poll_power);
  EXPECT_EQ(config.poll_groups, 1u << 15);
}

TEST_F(MideaiShellTest, RawFrameEmptyOrTooLongIsRefused) {
  this->setup_();
  std::vector<uint8_t> raw(mideai_protocol::MAX_FRAME_LENGTH + 1, 0xAA);
  EXPECT_FALSE(this->mideai_.send_raw_frame(raw.data(), 0));
  EXPECT_FALSE(this->mideai_.send_raw_frame(raw.data(), raw.size()));
}

// What is logged when a request ends: nothing for a frame sent without waiting, short or not; debug when the unit
// does not answer the start-up's serial number or appliance info query, which not every unit answers (C-25).
TEST_F(MideaiShellTest, RequestOutcomesAreLogged) {
  this->mideai_.set_start_on_boot(false);
  this->setup_();
  std::string log = captured_log([&] {
    const std::vector<uint8_t> raw = from_hex("aa0bac");
    ASSERT_TRUE(this->mideai_.send_raw_frame(raw.data(), raw.size()));
    {
      LoopBlockingGuard clock{nullptr, nullptr, this->t0_ + 10};
      this->mideai_.start();
    }
    this->loop_through_(11, 6000);
  });
  EXPECT_EQ(log.find("Frame type 00"), std::string::npos) << log;
  // Neither start-up query is answered, as on authors_comfee_unit
  // Both at debug: the line that says so starts with [D]
  for (const char *what :
       {"Frame type 65: no answer after 3 attempts, fine", "Frame type A0: no answer after 3 attempts, fine"}) {
    const size_t at = log.find(what);
    ASSERT_NE(at, std::string::npos) << log;
    const size_t line = log.rfind('\n', at) + 1;  // npos + 1 is 0: the first line
    EXPECT_NE(log.substr(line, at - line).find("[D]"), std::string::npos) << log;
  }
  // The capabilities query is not answered either: that one stays a warning
  EXPECT_NE(log.find("Frame type 03: no answer after 3 attempts"), std::string::npos) << log;
  EXPECT_EQ(log.find("Group"), std::string::npos) << log;
}

// A query that looks like a group query in some bytes but not all is not one: its give-up is a warning.
TEST_F(MideaiShellTest, OnlyGroupQueriesAreGroupQueries) {
  this->mideai_.set_start_on_boot(false);
  this->mideai_.set_num_attempts(1);
  this->setup_();
  {
    LoopBlockingGuard clock{nullptr, nullptr, this->t0_};
    this->mideai_.start();
  }
  // Each differs from a group query 41 21 01 4n in one byte
  const char *bodies[] = {"42210141", "41220141", "41210241", "41210111"};
  std::string log = captured_log([&] {
    uint32_t at = 1;
    for (const char *hex : bodies) {
      const std::vector<uint8_t> body = from_hex(hex);
      ASSERT_TRUE(this->mideai_.send_raw_query(body.data(), body.size()));
      this->loop_through_(at, at + 2000);
      at += 2001;
    }
  });
  EXPECT_EQ(log.find("Group"), std::string::npos) << log;
  EXPECT_GE(count_of(log, "Frame type 03: no answer"), 4u) << log;
}

// A group the unit does not answer: each give-up at debug, and once dead, one line at info, not repeated when
// it is asked for again with a raw query.
TEST_F(MideaiShellTest, DeadGroupIsLoggedOnce) {
  this->mideai_.set_start_on_boot(false);
  this->mideai_.set_num_attempts(1);
  this->mideai_.set_update_interval(600000);
  this->mideai_.add_poll_group(7);
  this->setup_();
  std::string log = captured_log([&] {
    {
      LoopBlockingGuard clock{nullptr, nullptr, this->t0_};
      this->mideai_.start();
    }
    this->loop_through_(1, 200000);
  });
  EXPECT_EQ(this->mideai_.link().dead_groups(), 1u << 7);
  EXPECT_EQ(count_of(log, "Group 7: no answer after 1 attempts"), 3u) << log;
  EXPECT_EQ(count_of(log, "Group 7: not answered, no longer asked for"), 1u) << log;
  log = captured_log([&] {
    const std::vector<uint8_t> body = from_hex("41210147");
    ASSERT_TRUE(this->mideai_.send_raw_query(body.data(), body.size()));
    this->loop_through_(200001, 203000);
  });
  EXPECT_EQ(count_of(log, "Group 7: no answer"), 1u) << log;
  EXPECT_EQ(log.find("not answered"), std::string::npos) << log;
}

// An answered request is not a warning.
TEST_F(MideaiShellTest, AnsweredRequestIsNoWarning) {
  this->mideai_.set_start_on_boot(false);
  this->setup_();
  std::string log = captured_log([&] {
    const std::vector<uint8_t> body = from_hex("41210147");
    ASSERT_TRUE(this->mideai_.send_raw_query(body.data(), body.size()));
    {
      LoopBlockingGuard clock{nullptr, nullptr, this->t0_};
      this->mideai_.start();
    }
    // authors_first_dimstal_unit's group 7 answer (own_captures.md, 2026-12-12)
    this->loop_(100, from_hex("AA20AC00000000000203C121014700FD04010600780100000000000000002EB79F"));
  });
  EXPECT_EQ(log.find("no answer"), std::string::npos) << log;
}

}  // namespace esphome::mideai::testing
