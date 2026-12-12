// The switches: they show what the unit reports and ask for a change through the hub (layer 3).

#include "../common.h"

#include "esphome/components/mideai/switch/mideai_switch.h"
#include "esphome/components/mideai_protocol/command.h"
#include "esphome/components/mideai_protocol/frame.h"

namespace esphome::mideai::testing {

using ::testing::NiceMock;
using namespace mideai_protocol;

// STATE_HEAT_22 with the display off (byte 14 bits 4 to 6 set) and the purifier on (byte 9, 0x20), CRC-8 and
// checksum recomputed (synthetic).
static std::vector<uint8_t> display_off_purifier_on() {
  std::vector<uint8_t> frame = from_hex(STATE_HEAT_22);
  std::vector<uint8_t> payload(frame.begin() + 10, frame.end() - 2);
  payload[14] |= 0x70;
  payload[9] |= 0x20;
  payload.push_back(crc8(payload.data(), payload.size()));
  return bytes_of(build_frame(DeviceType::DEVICE_TYPE_AIR_CONDITIONER, FrameType::FRAME_TYPE_QUERY, payload.data(),
                              payload.size()));
}

class MideaiSwitchTest : public ::testing::Test {
 protected:
  void SetUp() override {
    this->hub_.set_uart_parent(&this->uart_);
    this->hub_.set_start_on_boot(false);
    this->display_.set_parent(&this->hub_);
    this->display_.set_kind(SwitchKind::SWITCH_KIND_DISPLAY);
    this->purifier_.set_parent(&this->hub_);
    this->purifier_.set_kind(SwitchKind::SWITCH_KIND_PURIFIER);
    LoopBlockingGuard clock{nullptr, nullptr, this->now_};
    this->hub_.setup();
    this->display_.setup();
    this->purifier_.setup();
  }

  void unit_sends_(const std::vector<uint8_t> &bytes) {
    this->uart_.rx.insert(this->uart_.rx.end(), bytes.begin(), bytes.end());
    this->now_ += 10;
    LoopBlockingGuard clock{nullptr, nullptr, this->now_};
    this->hub_.loop();
  }

  // Starts the link; the first frame out is the first request made.
  std::vector<uint8_t> first_frame_out_() {
    this->now_ += 10;
    {
      LoopBlockingGuard clock{nullptr, nullptr, this->now_};
      this->hub_.start();
    }
    std::vector<uint8_t> &w = this->uart_.written;
    if (w.size() < 2 || w.size() < size_t(w[1]) + 1) {
      ADD_FAILURE() << "no frame sent";
      return {};
    }
    return std::vector<uint8_t>(w.begin(), w.begin() + w[1] + 1);
  }

  uint32_t now_{5000};
  NiceMock<MockUARTComponent> uart_;
  Mideai hub_;
  MideaiSwitch display_;
  MideaiSwitch purifier_;
};

TEST_F(MideaiSwitchTest, ShowWhatTheUnitReports) {
  this->unit_sends_(from_hex(STATE_HEAT_22));
  EXPECT_TRUE(this->display_.state);
  EXPECT_FALSE(this->purifier_.state);
  this->unit_sends_(display_off_purifier_on());
  EXPECT_FALSE(this->display_.state);
  EXPECT_TRUE(this->purifier_.state);
}

// The state comes every second: a switch is published the first time and then only when it changes.
TEST_F(MideaiSwitchTest, PublishedOnlyWhenChanged) {
  int published = 0;
  this->display_.add_on_state_callback([&published](bool) { published++; });
  this->unit_sends_(from_hex(STATE_HEAT_22));
  this->unit_sends_(from_hex(STATE_HEAT_22));
  EXPECT_EQ(published, 1);
  this->unit_sends_(display_off_purifier_on());
  EXPECT_EQ(published, 2);
  // Not a state: nothing
  this->unit_sends_(from_hex(CAPABILITIES));
  EXPECT_EQ(published, 2);
}

TEST_F(MideaiSwitchTest, DisplayIsToggled) {
  this->unit_sends_(from_hex(STATE_HEAT_22));
  this->display_.turn_off();
  const std::vector<uint8_t> sent = this->first_frame_out_();
  ASSERT_GE(sent.size(), 14u);
  const std::vector<uint8_t> toggle = bytes_of(ToggleDisplayCommand{}.to_frame(sent[sent.size() - 3]));
  EXPECT_EQ(sent, toggle);
}

// The display already shows what is asked: no toggle, which would switch it the wrong way.
TEST_F(MideaiSwitchTest, NothingSentWhenAlreadySo) {
  this->unit_sends_(from_hex(STATE_HEAT_22));
  this->display_.turn_on();
  this->purifier_.turn_off();
  const std::vector<uint8_t> sent = this->first_frame_out_();
  ASSERT_GE(sent.size(), 11u);
  EXPECT_EQ(sent[9], 0x07);  // the start-up's electronic id query
}

// The purifier goes out with set state, everything else as the unit reported it.
TEST_F(MideaiSwitchTest, PurifierIsSentWithSetState) {
  this->unit_sends_(from_hex(STATE_HEAT_22));
  this->purifier_.turn_on();
  const std::vector<uint8_t> sent = this->first_frame_out_();
  SetStateCommand command = SetStateCommand::from_state(this->hub_.link().state());
  command.purifier = true;
  ASSERT_GE(sent.size(), 3u);
  EXPECT_EQ(sent, bytes_of(command.to_frame(sent[sent.size() - 3])));
}

TEST_F(MideaiSwitchTest, NothingSentBeforeTheState) {
  this->purifier_.turn_on();
  this->display_.turn_off();
  const std::vector<uint8_t> sent = this->first_frame_out_();
  ASSERT_GE(sent.size(), 11u);
  EXPECT_EQ(sent[9], 0x07);
}

TEST_F(MideaiSwitchTest, QueueFull) {
  this->unit_sends_(from_hex(STATE_HEAT_22));
  const uint8_t frame[] = {0xAA, 0x0B, 0xAC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0x00, 0x00};
  while (this->hub_.send_raw_frame(frame, sizeof(frame))) {
  }
  this->display_.turn_off();
  this->purifier_.turn_on();
  EXPECT_TRUE(this->display_.state);
  EXPECT_FALSE(this->purifier_.state);
}

TEST_F(MideaiSwitchTest, DumpConfig) {
  this->display_.dump_config();
  this->purifier_.dump_config();
}

}  // namespace esphome::mideai::testing
