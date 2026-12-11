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

}  // namespace esphome::mideai::testing
