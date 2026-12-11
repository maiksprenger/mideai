// Requests of the user: set state, raw frames and raw queries. They go ahead of start-up and polling (D-018).

#include "link_test_helpers.h"

namespace esphome::mideai_link::testing {

using ::testing::ElementsAre;

class LinkRequestTest : public LinkTest {
 protected:
  Frame set_state_() { return SetStateCommand{}.to_frame(this->link().next_message_id()); }
  Frame group_(uint8_t group) { return GetGroupDataCommand{group}.to_frame(this->link().next_message_id()); }
  // What was written after the first `n` frames.
  std::vector<std::string> written_after_(size_t n) {
    auto all = this->written();
    return std::vector<std::string>(all.begin() + std::min(n, all.size()), all.end());
  }
};
MIDEAI_LINK_TEST_SUITE(LinkRequestTest);

TEST_P(LinkRequestTest, GoesAheadOfTheNextPoll) {
  ASSERT_NO_FATAL_FAILURE(this->started_());
  size_t before = this->listener_.written.size();
  ASSERT_TRUE(this->link().request(this->set_state_()));
  this->run_until(this->now_ - this->t0_ + 1500);
  auto after = this->written_after_(before);
  ASSERT_FALSE(after.empty());
  EXPECT_EQ(after[0], "set state");
}

TEST_P(LinkRequestTest, WaitsForTheGapOnly) {
  ASSERT_NO_FATAL_FAILURE(this->started_());
  // Right after a state poll went out and was answered
  size_t last = this->listener_.written.size() - 1;
  this->run_until(this->end_of(last) + 150);
  ASSERT_EQ(this->listener_.written.size(), last + 1);
  ASSERT_TRUE(this->link().request(this->set_state_()));
  this->run_until(this->end_of(last) + 400);
  ASSERT_EQ(this->listener_.written.size(), last + 2);
  EXPECT_EQ(this->listener_.written[last + 1].at, this->end_of(last) + 300);
}

TEST_P(LinkRequestTest, GoesAheadOfTheStartUp) {
  this->unit_like_haupthaus();
  this->start();
  this->run_until(10);
  ASSERT_TRUE(this->link().request(this->set_state_()));
  this->run_until(2000);
  ASSERT_GE(this->listener_.written.size(), 3u);
  EXPECT_THAT(std::vector<std::string>(this->written().begin(), this->written().begin() + 3),
              ElementsAre("electronic id", "set state", "rac serial"));
}

TEST_P(LinkRequestTest, KeepTheirOrder) {
  ASSERT_NO_FATAL_FAILURE(this->started_());
  size_t before = this->listener_.written.size();
  ASSERT_TRUE(this->link().request(this->group_(5)));
  ASSERT_TRUE(this->link().request(this->group_(1)));
  ASSERT_TRUE(this->link().request(this->set_state_()));
  this->run_until(this->now_ - this->t0_ + 3000);
  auto after = this->written_after_(before);
  ASSERT_GE(after.size(), 3u);
  EXPECT_THAT(std::vector<std::string>(after.begin(), after.begin() + 3),
              ElementsAre("group 5", "group 1", "set state"));
}

TEST_P(LinkRequestTest, QueueHasRoomForFour) {
  ASSERT_NO_FATAL_FAILURE(this->started_());
  for (size_t i = 0; i < REQUEST_QUEUE_SIZE; i++)
    EXPECT_TRUE(this->link().request(this->group_(1))) << i;
  EXPECT_FALSE(this->link().request(this->group_(1)));
}

TEST_P(LinkRequestTest, RoomAgainOnceSent) {
  ASSERT_NO_FATAL_FAILURE(this->started_());
  for (size_t i = 0; i < REQUEST_QUEUE_SIZE; i++)
    this->link().request(this->group_(1));
  this->run_until(this->now_ - this->t0_ + 1000);
  EXPECT_TRUE(this->link().request(this->group_(1)));
}

TEST_P(LinkRequestTest, WithoutAnswerIsDoneOnceWritten) {
  ASSERT_NO_FATAL_FAILURE(this->started_());
  size_t before = this->listener_.written.size();
  size_t done_before = this->listener_.done.size();
  ASSERT_TRUE(this->link().request(this->group_(5), false));
  this->run_until(this->now_ - this->t0_ + 1000);
  ASSERT_GT(this->listener_.written.size(), before + 1);
  EXPECT_EQ(describe(this->listener_.written[before].bytes), "group 5");
  // Not waited for: the next frame follows after the gap
  EXPECT_EQ(this->listener_.written[before + 1].at, this->end_of(before) + 300);
  ASSERT_GT(this->listener_.done.size(), done_before);
  EXPECT_EQ(this->listener_.done[done_before].what, "group 5");
  EXPECT_EQ(this->listener_.done[done_before].result, RequestResult::REQUEST_RESULT_SENT);
}

TEST_P(LinkRequestTest, IsSentAsGiven) {
  ASSERT_NO_FATAL_FAILURE(this->started_());
  size_t before = this->listener_.written.size();
  Frame frame = this->set_state_();
  this->link().request(frame);
  this->run_until(this->now_ - this->t0_ + 1500);
  ASSERT_GT(this->listener_.written.size(), before);
  EXPECT_EQ(this->listener_.written[before].bytes, bytes_of(frame));
}

TEST_P(LinkRequestTest, AnswerUpdatesTheState) {
  ASSERT_NO_FATAL_FAILURE(this->started_());
  size_t responses = this->listener_.responses.size();
  this->link().request(this->set_state_());
  this->run_until(this->now_ - this->t0_ + 1500);
  ASSERT_GT(this->listener_.responses.size(), responses);
  EXPECT_EQ(this->listener_.responses[responses], ResponseType::RESPONSE_TYPE_STATE);
  EXPECT_TRUE(this->link().state().power_on);
}

TEST_P(LinkRequestTest, MessageIdsCountUp) {
  uint8_t first = this->link().next_message_id();
  uint8_t second = this->link().next_message_id();
  EXPECT_EQ(static_cast<uint8_t>(first + 1), second);
}

// Polls take their message id from the same counter as the user's requests.
TEST_P(LinkRequestTest, PollsUseTheSameCounter) {
  ASSERT_NO_FATAL_FAILURE(this->started_());
  uint8_t next = this->link().next_message_id();
  size_t before = this->listener_.written.size();
  this->run_until(this->now_ - this->t0_ + 1500);
  ASSERT_GT(this->listener_.written.size(), before);
  const auto &poll = this->listener_.written[before].bytes;
  ASSERT_EQ(describe(poll), "state");
  EXPECT_EQ(poll[poll.size() - 3], static_cast<uint8_t>(next + 1));  // then the CRC-8 and the checksum
}

}  // namespace esphome::mideai_link::testing
