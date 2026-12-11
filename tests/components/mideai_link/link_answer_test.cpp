// Which frame answers which request. A late answer to an earlier request must not end the wait for the next one:
// set state and the state query are answered with C0, a group query with C1 and its group, the rest with their
// own id or frame type.

#include "link_test_helpers.h"

namespace esphome::mideai_link::testing {

class LinkAnswerTest : public LinkTest {
 protected:
  // Sends `frame` as a request of the user before the start-up, so it is the first frame out, and nothing answers.
  void first_out_(const Frame &frame) {
    ASSERT_TRUE(this->link().request(frame));
    this->start();
    ASSERT_EQ(this->listener_.written.size(), 1u);
    ASSERT_TRUE(this->link().busy());
  }
  Frame group_(uint8_t group) {
    GetGroupDataCommand command;
    command.group = group;
    return command.to_frame(this->link().next_message_id());
  }
};
MIDEAI_LINK_TEST_SUITE(LinkAnswerTest);

// A C1 group answer for `selector` (0x40 | group, or a plain 3), with a valid CRC-8 (synthetic).
static std::vector<uint8_t> group_answer(uint8_t selector) {
  std::vector<uint8_t> payload = {0xC1, 0x21, 0x01, selector};
  payload.resize(20, 0);
  payload.push_back(0);  // message id
  payload.push_back(crc8(payload.data(), payload.size()));
  return unit_frame(FrameType::FRAME_TYPE_QUERY, payload);
}

TEST_P(LinkAnswerTest, StateDoesNotAnswerAGroupQuery) {
  ASSERT_NO_FATAL_FAILURE(this->first_out_(this->group_(5)));
  this->unit_sends(60, haupthaus::state());
  EXPECT_TRUE(this->link().busy());
}

TEST_P(LinkAnswerTest, GroupAnswerEndsTheWait) {
  ASSERT_NO_FATAL_FAILURE(this->first_out_(this->group_(5)));
  this->unit_sends(60, group_answer(0x45));
  EXPECT_FALSE(this->link().busy());
}

TEST_P(LinkAnswerTest, AnotherGroupDoesNotAnswer) {
  ASSERT_NO_FATAL_FAILURE(this->first_out_(this->group_(5)));
  this->unit_sends(60, group_answer(0x44));
  EXPECT_TRUE(this->link().busy());
}

// Group 3 is also answered with a plain 3 (C-09).
TEST_P(LinkAnswerTest, GroupThreeAnsweredWithAPlainThree) {
  ASSERT_NO_FATAL_FAILURE(this->first_out_(this->group_(3)));
  this->unit_sends(60, group_answer(0x03));
  EXPECT_FALSE(this->link().busy());
}

TEST_P(LinkAnswerTest, SetStateIsAnsweredWithTheState) {
  ASSERT_NO_FATAL_FAILURE(this->first_out_(SetStateCommand{}.to_frame(this->link().next_message_id())));
  // A state query's answer (frame type 0x03) does not answer set state (0x02)
  this->unit_sends(60, haupthaus::state());
  EXPECT_TRUE(this->link().busy());
  // Haupthaus' answer to set state, switching to heat at 22 C (own_captures.md, 2026-12-11 at 15:42:45)
  this->unit_sends(100,
                   from_hex("AA 23 AC 00 00 00 00 00 02 02 C0 01 86 66 7F 7F 00 00 00 00 00 60 FF 0A 00 04 00 00 00 "
                            "00 00 00 00 00 B0 65"));
  EXPECT_FALSE(this->link().busy());
}

TEST_P(LinkAnswerTest, CapabilitiesAreNotAnsweredWithTheState) {
  ASSERT_NO_FATAL_FAILURE(this->first_out_(GetCapabilitiesCommand{}.to_frame()));
  this->unit_sends(60, haupthaus::state());
  EXPECT_TRUE(this->link().busy());
  this->unit_sends(100, haupthaus::capabilities_2());
  EXPECT_FALSE(this->link().busy());
}

// A frame of the right type with too little body to tell what it answers is not an answer.
TEST_P(LinkAnswerTest, ShortFrameIsNotAnAnswer) {
  ASSERT_NO_FATAL_FAILURE(this->first_out_(this->group_(5)));
  std::vector<uint8_t> payload = {0xC1, 0x21};
  payload.push_back(crc8(payload.data(), payload.size()));
  this->unit_sends(60, unit_frame(FrameType::FRAME_TYPE_QUERY, payload));
  EXPECT_TRUE(this->link().busy());
}

// A request too short to tell what answers it waits out its timeout.
TEST_P(LinkAnswerTest, ShortRequestIsNotAnswered) {
  Frame frame;
  std::vector<uint8_t> bytes = from_hex("aa0bac00000000000003410f");
  std::copy(bytes.begin(), bytes.end(), frame.data.begin());
  frame.size = bytes.size();
  ASSERT_NO_FATAL_FAILURE(this->first_out_(frame));
  this->unit_sends(60, haupthaus::state());
  EXPECT_TRUE(this->link().busy());
}

// MideaUART's follow me query, 41 21 00 ff 01 T, is answered with the state (C0), not as a group query:
// Haupthaus' reply with 28 C sent (own_captures.md, OwnCapturesHaupthausTest.FollowMeWithoutFlag).
TEST_P(LinkAnswerTest, FollowMeQueryIsAnsweredWithTheState) {
  std::vector<uint8_t> body = from_hex("412100ff016a");
  body.resize(20, 0);
  ASSERT_NO_FATAL_FAILURE(this->first_out_(
      build_command_frame(FrameType::FRAME_TYPE_QUERY, body.data(), body.size(), this->link().next_message_id())));
  this->unit_sends(60, from_hex("aa23ac00000000000203c00185667f7f00008000006a40090000000000000000003c749f"));
  EXPECT_FALSE(this->link().busy());
}

// A C1 that is not a group answer does not answer a group query.
TEST_P(LinkAnswerTest, OtherC1IsNotAGroupAnswer) {
  ASSERT_NO_FATAL_FAILURE(this->first_out_(this->group_(5)));
  for (const char *start : {"c1220145", "c1210245"}) {
    std::vector<uint8_t> payload = from_hex(start);
    payload.resize(21, 0);
    payload.push_back(crc8(payload.data(), payload.size()));
    this->unit_sends(60, unit_frame(FrameType::FRAME_TYPE_QUERY, payload));
    EXPECT_TRUE(this->link().busy()) << start;
  }
}

}  // namespace esphome::mideai_link::testing
