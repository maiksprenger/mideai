// The vane position selects: set properties out, the reported angle in (layer 3).

#include "../common.h"

#include "esphome/components/mideai/select/mideai_select.h"
#include "esphome/components/mideai_protocol/frame.h"

namespace esphome::mideai::testing {

using ::testing::NiceMock;
using namespace mideai_protocol;

static const char *const OPTIONS[] = {"1", "2", "3", "4", "5"};

// The answer to set properties (0xB0), frame type 0x02, with the vertical angle and a zero result byte
// (synthetic, in msmart-ng's layout).
static std::vector<uint8_t> properties_answer(uint8_t vertical_angle) {
  std::vector<uint8_t> payload = {0xB0, 0x01, 0x09, 0x00, 0x00, 0x01, vertical_angle, 0x00};
  payload.push_back(crc8(payload.data(), payload.size()));
  return bytes_of(build_frame(DeviceType::DEVICE_TYPE_AIR_CONDITIONER, FrameType::FRAME_TYPE_CONTROL, payload.data(),
                              payload.size()));
}

TEST(VaneMappingTest, PositionNearestTheAngle) {
  EXPECT_EQ(vane_position(0), NO_VANE_POSITION);
  EXPECT_EQ(vane_position(1), 0u);
  EXPECT_EQ(vane_position(13), 0u);  // halfway: the first
  EXPECT_EQ(vane_position(25), 1u);
  EXPECT_EQ(vane_position(60), 2u);
  EXPECT_EQ(vane_position(75), 3u);
  EXPECT_EQ(vane_position(100), 4u);
  EXPECT_EQ(vane_position(255), 4u);
}

// The angle, then the prompt tone, as msmart-ng sends them: id (little endian), length, value.
TEST(VaneMappingTest, Command) {
  const Frame vertical = vane_command(VaneAxis::VANE_AXIS_VERTICAL, 2, false).to_frame(0x10);
  const std::vector<uint8_t> body(vertical.data.begin() + FRAME_HEADER_LENGTH,
                                  vertical.data.begin() + FRAME_HEADER_LENGTH + 10);
  EXPECT_EQ(body, from_hex("b002090001321a000100"));
  EXPECT_EQ(vertical.data[9], 0x02);
  const Frame horizontal = vane_command(VaneAxis::VANE_AXIS_HORIZONTAL, 4, true).to_frame(0x10);
  const std::vector<uint8_t> body2(horizontal.data.begin() + FRAME_HEADER_LENGTH,
                                   horizontal.data.begin() + FRAME_HEADER_LENGTH + 10);
  EXPECT_EQ(body2, from_hex("b0020a0001641a000101"));
}

class MideaiSelectTest : public ::testing::Test {
 protected:
  void SetUp() override {
    this->hub_.set_uart_parent(&this->uart_);
    this->hub_.set_start_on_boot(false);
    for (MideaiVaneSelect *s : {&this->vertical_, &this->horizontal_}) {
      s->traits.set_options_static(OPTIONS, 5);
      s->set_parent(&this->hub_);
    }
    this->vertical_.set_axis(VaneAxis::VANE_AXIS_VERTICAL);
    this->horizontal_.set_axis(VaneAxis::VANE_AXIS_HORIZONTAL);
    this->horizontal_.set_beeper(true);
    LoopBlockingGuard clock{nullptr, nullptr, this->now_};
    this->hub_.setup();
    this->vertical_.setup();
    this->horizontal_.setup();
  }

  void unit_sends_(const std::vector<uint8_t> &bytes) {
    this->uart_.rx.insert(this->uart_.rx.end(), bytes.begin(), bytes.end());
    this->now_ += 10;
    LoopBlockingGuard clock{nullptr, nullptr, this->now_};
    this->hub_.loop();
  }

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
  MideaiVaneSelect vertical_;
  MideaiVaneSelect horizontal_;
};

// The position goes out at once, and the select shows it: not every unit reports the angle.
TEST_F(MideaiSelectTest, PositionIsSentAndShown) {
  this->horizontal_.make_call().set_index(3).perform();
  const std::vector<uint8_t> sent = this->first_frame_out_();
  ASSERT_GE(sent.size(), 3u);
  EXPECT_EQ(sent, bytes_of(vane_command(VaneAxis::VANE_AXIS_HORIZONTAL, 3, true).to_frame(sent[sent.size() - 3])));
  EXPECT_EQ(this->horizontal_.active_index(), 3u);
  EXPECT_FALSE(this->vertical_.has_state());
}

// A unit that reports the angle moves the select; 0 (swinging) and other responses do not.
TEST_F(MideaiSelectTest, ReportedAngleIsShown) {
  int published = 0;
  this->vertical_.add_on_state_callback([&published](size_t) { published++; });
  this->unit_sends_(properties_answer(50));
  EXPECT_EQ(this->vertical_.active_index(), 2u);
  EXPECT_FALSE(this->horizontal_.has_state());
  this->unit_sends_(properties_answer(50));
  EXPECT_EQ(published, 1);
  this->unit_sends_(properties_answer(0));
  this->unit_sends_(from_hex(STATE_HEAT_22));
  EXPECT_EQ(published, 1);
  this->unit_sends_(properties_answer(100));
  EXPECT_EQ(this->vertical_.active_index(), 4u);
}

TEST_F(MideaiSelectTest, QueueFull) {
  const uint8_t frame[] = {0xAA, 0x0B, 0xAC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0x00, 0x00};
  while (this->hub_.send_raw_frame(frame, sizeof(frame))) {
  }
  this->vertical_.make_call().set_index(1).perform();
  EXPECT_FALSE(this->vertical_.has_state());
}

TEST_F(MideaiSelectTest, DumpConfig) {
  this->vertical_.dump_config();
  this->horizontal_.dump_config();
}

}  // namespace esphome::mideai::testing
