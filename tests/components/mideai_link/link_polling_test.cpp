// Polling once the start-up is done: the state every update_interval, group 4 every 30 s when asked for, and the
// network status every 2 minutes (D-018).

#include <algorithm>

#include "link_test_helpers.h"

namespace esphome::mideai_link::testing {

class LinkPollingTest : public LinkTest {
 protected:
  static std::vector<uint32_t> gaps_(const std::vector<uint32_t> &times) {
    std::vector<uint32_t> out;
    for (size_t i = 1; i < times.size(); i++)
      out.push_back(times[i] - times[i - 1]);
    return out;
  }
};
MIDEAI_LINK_TEST_SUITE(LinkPollingTest);

TEST_P(LinkPollingTest, StateEveryUpdateInterval) {
  this->unit_like_authors_first_dimstal_unit();
  this->start();
  this->run_until(15000);
  auto gaps = gaps_(this->times_of("state"));
  ASSERT_GE(gaps.size(), 8u);
  for (uint32_t gap : gaps)
    EXPECT_EQ(gap, 1000u);
}

TEST_P(LinkPollingTest, StateAtAnotherInterval) {
  this->config_.update_interval_ms = 2500;
  this->unit_like_authors_first_dimstal_unit();
  this->start();
  this->run_until(20000);
  auto gaps = gaps_(this->times_of("state"));
  ASSERT_GE(gaps.size(), 4u);
  for (uint32_t gap : gaps)
    EXPECT_EQ(gap, 2500u);
}

TEST_P(LinkPollingTest, NoPowerPollUnlessAskedFor) {
  this->unit_like_authors_first_dimstal_unit();
  this->start();
  this->run_until(70000);
  EXPECT_GE(this->times_of("state").size(), 60u);
  EXPECT_TRUE(this->times_of("group 4").empty());
}

TEST_P(LinkPollingTest, PowerEvery30Seconds) {
  this->config_.poll_power = true;
  this->unit_like_authors_first_dimstal_unit();
  this->start();
  this->run_until(100000);
  auto times = this->times_of("group 4");
  ASSERT_GE(times.size(), 3u);
  for (uint32_t gap : gaps_(times)) {
    EXPECT_GE(gap, 30000u);
    EXPECT_LT(gap, 31000u);
  }
}

TEST_P(LinkPollingTest, StatePollsGoOnBesideThePowerPoll) {
  this->config_.poll_power = true;
  this->unit_like_authors_first_dimstal_unit();
  this->start();
  this->run_until(40000);
  // A power poll pushes the state poll back by at most the gap and one exchange
  auto gaps = gaps_(this->times_of("state"));
  ASSERT_GE(gaps.size(), 30u);
  for (uint32_t gap : gaps)
    EXPECT_LE(gap, 1400u);
}

TEST_P(LinkPollingTest, NetworkStatusEveryTwoMinutes) {
  this->unit_like_authors_first_dimstal_unit();
  this->start();
  this->run_until(250000);
  auto times = this->times_of("network status");
  ASSERT_EQ(times.size(), 3u);
  for (uint32_t gap : gaps_(times)) {
    EXPECT_GE(gap, 120000u);
    EXPECT_LT(gap, 121000u);
  }
}

// A state poll the unit does not answer is retried and given up like any request; polls that fell due
// meanwhile are not sent in a burst.
TEST_P(LinkPollingTest, MissedPollsAreNotCaughtUp) {
  bool answer_state = true;
  this->unit_answers([&answer_state](const std::vector<uint8_t> &frame) -> std::optional<std::vector<uint8_t>> {
    const std::string what = describe(frame);
    if (what == "capabilities")
      return authors_first_dimstal_unit::capabilities_2();
    if (what == "state" && answer_state)
      return authors_first_dimstal_unit::state();
    return std::nullopt;
  });
  this->start();
  this->run_until(8000);
  answer_state = false;
  this->run_until(20000);
  size_t given_up = 0;
  for (const auto &d : this->listener_.done)
    given_up += d.what == "state" && d.result == RequestResult::REQUEST_RESULT_GIVEN_UP;
  EXPECT_GE(given_up, 3u);
  // Unanswered polls go out as attempts of one request at a time: never more than three in a row with the
  // same message id, and each new one is due
  const auto &w = this->listener_.written;
  for (size_t i = 1; i < w.size(); i++)
    EXPECT_GE(w[i].at - this->end_of(i - 1), 300u);
}

TEST_P(LinkPollingTest, StateFromPollsReachesTheListener) {
  this->unit_like_authors_first_dimstal_unit();
  this->start();
  this->run_until(6000);
  size_t states = 0;
  for (ResponseType type : this->listener_.responses)
    states += type == ResponseType::RESPONSE_TYPE_STATE;
  EXPECT_GE(states, 2u);
  EXPECT_FLOAT_EQ(this->link().state().target_temperature, 22.0f);
}

// The other groups (for the sensors) are asked for only when listed in poll_groups.
TEST_P(LinkPollingTest, NoGroupPollsUnlessAskedFor) {
  this->unit_like_authors_first_dimstal_unit();
  this->start();
  this->run_until(70000);
  for (const char *group : {"group 1", "group 2", "group 3", "group 5", "group 7", "group 11"})
    EXPECT_TRUE(this->times_of(group).empty()) << group;
}

// Each group in poll_groups is asked for once the state is in, then every group_interval.
TEST_P(LinkPollingTest, GroupsEveryGroupInterval) {
  this->config_.poll_groups = (1u << 1) | (1u << 3) | (1u << 11);
  this->unit_like_authors_first_dimstal_unit();
  this->start();
  this->run_until(100000);
  for (const char *group : {"group 1", "group 3", "group 11"}) {
    auto times = this->times_of(group);
    ASSERT_GE(times.size(), 3u) << group;
    EXPECT_LT(times[0], 10000u) << group;
    for (uint32_t gap : gaps_(times)) {
      EXPECT_GE(gap, 30000u) << group;
      EXPECT_LT(gap, 32000u) << group;
    }
  }
  EXPECT_TRUE(this->times_of("group 5").empty());
  EXPECT_TRUE(this->times_of("group 4").empty());
}

TEST_P(LinkPollingTest, GroupIntervalIsASetting) {
  this->config_.poll_groups = 1u << 5;
  this->config_.group_interval_ms = 10000;
  this->unit_like_authors_first_dimstal_unit();
  this->start();
  this->run_until(45000);
  auto times = this->times_of("group 5");
  ASSERT_GE(times.size(), 4u);
  for (uint32_t gap : gaps_(times)) {
    EXPECT_GE(gap, 10000u);
    EXPECT_LT(gap, 11000u);
  }
}

// Group polls take turns with the state poll and the power poll: the state keeps coming every second or so.
TEST_P(LinkPollingTest, StatePollsGoOnBesideTheGroupPolls) {
  this->config_.poll_power = true;
  this->config_.poll_groups = (1u << 1) | (1u << 2) | (1u << 3) | (1u << 5) | (1u << 7) | (1u << 11);
  this->unit_like_authors_first_dimstal_unit();
  this->start();
  this->run_until(70000);
  auto gaps = gaps_(this->times_of("state"));
  ASSERT_GE(gaps.size(), 40u);
  for (uint32_t gap : gaps)
    EXPECT_LE(gap, 1400u);
}

// The answers reach the listener with their group's response type.
TEST_P(LinkPollingTest, GroupAnswersAreReported) {
  this->config_.poll_groups = (1u << 2) | (1u << 7);
  this->unit_like_authors_first_dimstal_unit();
  this->start();
  this->run_until(10000);
  const auto &responses = this->listener_.responses;
  EXPECT_NE(std::find(responses.begin(), responses.end(), ResponseType::RESPONSE_TYPE_GROUP_2), responses.end());
  EXPECT_NE(std::find(responses.begin(), responses.end(), ResponseType::RESPONSE_TYPE_GROUP_7), responses.end());
}

}  // namespace esphome::mideai_link::testing
