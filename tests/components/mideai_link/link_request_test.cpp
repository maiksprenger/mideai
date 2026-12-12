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
  this->unit_like_authors_first_dimstal_unit();
  this->start();
  this->run_until(10);
  ASSERT_TRUE(this->link().request(this->set_state_()));
  this->run_until(2000);
  ASSERT_GE(this->listener_.written.size(), 3u);
  const std::vector<std::string> written = this->written();
  EXPECT_THAT(std::vector<std::string>(written.begin(), written.begin() + 3),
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

// Not waited for: done once written, and the request behind it follows after the gap.
TEST_P(LinkRequestTest, WithoutAnswerIsDoneOnceWritten) {
  ASSERT_NO_FATAL_FAILURE(this->started_());
  size_t done_before = this->listener_.done.size();
  ASSERT_TRUE(this->link().request(this->group_(5), false));
  ASSERT_TRUE(this->link().request(this->group_(1)));
  this->run_until(this->now_ - this->t0_ + 2000);
  auto group_5 = this->times_of("group 5");
  auto group_1 = this->times_of("group 1");
  ASSERT_EQ(group_5.size(), 1u);
  ASSERT_EQ(group_1.size(), 1u);
  const auto &w = this->listener_.written;
  size_t n =
      std::find_if(w.begin(), w.end(), [](const Written &x) { return describe(x.bytes) == "group 5"; }) - w.begin();
  EXPECT_EQ(group_1[0], this->end_of(n) + 300);
  bool found = false;
  for (size_t i = done_before; i < this->listener_.done.size(); i++) {
    if (this->listener_.done[i].what == "group 5") {
      EXPECT_EQ(this->listener_.done[i].result, RequestResult::REQUEST_RESULT_SENT);
      found = true;
    }
  }
  EXPECT_TRUE(found);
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

// Set state on its way: the next one is built on it (expected_state), or a change made before the last one is
// answered would undo it.

static SetStateCommand cool_at_20() {
  SetStateCommand command;
  command.power_on = true;
  command.operational_mode = 2;
  command.target_temperature = 20.0f;
  return command;
}

TEST_P(LinkRequestTest, ExpectedStateHasTheSetStateOnItsWay) {
  ASSERT_NO_FATAL_FAILURE(this->started_());
  ASSERT_EQ(this->link().state().operational_mode, 4);  // heat
  ASSERT_TRUE(this->link().request_set_state(cool_at_20()));
  EXPECT_EQ(this->link().expected_state().operational_mode, 2);
  EXPECT_FLOAT_EQ(this->link().expected_state().target_temperature, 20.0f);
  EXPECT_EQ(this->link().state().operational_mode, 4);
  // Answered: the unit's state is what counts again (this unit answers heat at 22 C)
  this->run_until(this->now_ - this->t0_ + 1500);
  EXPECT_EQ(this->link().expected_state().operational_mode, this->link().state().operational_mode);
  EXPECT_FLOAT_EQ(this->link().expected_state().target_temperature, this->link().state().target_temperature);
}

// Two on their way: the last one counts until both are done.
TEST_P(LinkRequestTest, ExpectedStateHasTheLastSetState) {
  ASSERT_NO_FATAL_FAILURE(this->started_());
  ASSERT_TRUE(this->link().request_set_state(cool_at_20()));
  SetStateCommand off = cool_at_20();
  off.power_on = false;
  ASSERT_TRUE(this->link().request_set_state(off));
  EXPECT_FALSE(this->link().expected_state().power_on);
  this->run_until(this->now_ - this->t0_ + 3000);
  EXPECT_TRUE(this->link().expected_state().power_on);  // this unit answers on
}

TEST_P(LinkRequestTest, GivenUpSetStateIsNotExpected) {
  this->unit_like_authors_first_dimstal_unit();
  auto authors = this->answer_;
  this->unit_answers([authors](const std::vector<uint8_t> &frame) -> std::optional<std::vector<uint8_t>> {
    if (describe(frame) == "set state")
      return std::nullopt;
    return authors(frame);
  });
  this->start();
  this->run_until(4000);
  ASSERT_TRUE(this->link().started());
  ASSERT_TRUE(this->link().request_set_state(cool_at_20()));
  this->run_until(this->now_ - this->t0_ + 5000);
  EXPECT_EQ(this->link().expected_state().operational_mode, 4);
}

// A restart drops the request that was waiting, but keeps the queue.
TEST_P(LinkRequestTest, RestartKeepsOnlyQueuedSetStates) {
  ASSERT_TRUE(this->link().request_set_state(cool_at_20()));  // queued, not started
  ASSERT_TRUE(this->link().request(this->group_(1)));
  this->unit_answers([](const std::vector<uint8_t> &) { return std::nullopt; });
  this->start();
  // The set state went out first and waits; the group query is still queued
  ASSERT_EQ(this->written(), (std::vector<std::string>{"set state"}));
  EXPECT_EQ(this->link().expected_state().operational_mode, 2);
  this->link().start(this->now_);
  EXPECT_EQ(this->link().expected_state().operational_mode, 0);
  // Queued again before a restart: kept
  ASSERT_TRUE(this->link().request_set_state(cool_at_20()));
  this->link().start(this->now_);
  EXPECT_EQ(this->link().expected_state().operational_mode, 2);
}

}  // namespace esphome::mideai_link::testing
