// The start-up, in the order of Midea's own Wi-Fi module (D-018), then polling.

#include "link_test_helpers.h"

namespace esphome::mideai_link::testing {

using ::testing::ElementsAre;

class LinkStartUpTest : public LinkTest {};
MIDEAI_LINK_TEST_SUITE(LinkStartUpTest);

TEST_P(LinkStartUpTest, NothingIsSentBeforeStart) {
  this->unit_like_authors_first_dimstal_unit();
  this->run_until(5000);
  EXPECT_TRUE(this->listener_.written.empty());
  EXPECT_FALSE(this->link().started());
}

TEST_P(LinkStartUpTest, InTheModulesOrder) {
  this->unit_like_authors_first_dimstal_unit();
  this->start();
  this->run_until(4000);
  ASSERT_GE(this->listener_.written.size(), 7u);
  const std::vector<std::string> written = this->written();
  EXPECT_THAT(std::vector<std::string>(written.begin(), written.begin() + 7),
              ElementsAre("electronic id", "rac serial", "appliance info", "network status", "capabilities",
                          "capabilities 2", "state"));
}

TEST_P(LinkStartUpTest, FirstFrameGoesOutAtStart) {
  this->start(100);
  ASSERT_FALSE(this->listener_.written.empty());
  EXPECT_EQ(this->listener_.written[0].at, 100u);
  EXPECT_EQ(this->written()[0], "electronic id");
}

// The module's unit never answers the electronic id query, so nothing waits for an answer.
TEST_P(LinkStartUpTest, ElectronicIdIsNotWaitedFor) {
  this->start();
  this->run_until(1000);
  ASSERT_GE(this->listener_.written.size(), 2u);
  EXPECT_EQ(this->written()[1], "rac serial");
  EXPECT_EQ(this->listener_.written[1].at, this->end_of(0) + 300);
  ASSERT_FALSE(this->listener_.done.empty());
  EXPECT_EQ(this->listener_.done[0].what, "electronic id");
  EXPECT_EQ(this->listener_.done[0].result, RequestResult::REQUEST_RESULT_SENT);
}

// authors_first_dimstal_unit never answered the network status in two days of logs (own_captures.md, 2026-12-11).
TEST_P(LinkStartUpTest, NetworkStatusIsNotWaitedFor) {
  this->unit_like_authors_first_dimstal_unit();
  this->start();
  this->run_until(4000);
  auto written = this->written();
  auto it = std::find(written.begin(), written.end(), "network status");
  ASSERT_NE(it, written.end());
  size_t n = it - written.begin();
  ASSERT_LT(n + 1, written.size());
  EXPECT_EQ(this->listener_.written[n + 1].at, this->end_of(n) + 300);
}

// The next frame waits frame_gap from the end of the last one sent, even when the answer came long before.
TEST_P(LinkStartUpTest, NextFrameAfterAnAnswerWaitsForTheGap) {
  this->unit_like_authors_first_dimstal_unit();
  this->start();
  this->run_until(2000);
  ASSERT_GE(this->listener_.written.size(), 3u);
  EXPECT_EQ(this->written()[2], "appliance info");
  EXPECT_EQ(this->listener_.written[2].at, this->end_of(1) + 300);
}

// authors_comfee_unit answers no appliance info query (C-25): it is given up after every attempt, and the start-up
// goes on.
TEST_P(LinkStartUpTest, UnansweredStepIsGivenUpAndStartUpGoesOn) {
  this->unit_answers([](const std::vector<uint8_t> &frame) -> std::optional<std::vector<uint8_t>> {
    const std::string what = describe(frame);
    if (what == "capabilities")
      return authors_first_dimstal_unit::capabilities_2();  // a single page
    if (what == "state")
      return authors_first_dimstal_unit::state();
    return std::nullopt;
  });
  this->start();
  this->run_until(8000);
  EXPECT_EQ(this->times_of("rac serial").size(), 3u);
  EXPECT_EQ(this->times_of("appliance info").size(), 3u);
  EXPECT_EQ(this->times_of("capabilities").size(), 1u);
  EXPECT_TRUE(this->link().started());
}

TEST_P(LinkStartUpTest, SecondCapabilitiesPageWhenTheFirstSaysSo) {
  this->unit_like_authors_first_dimstal_unit();
  this->start();
  this->run_until(4000);
  EXPECT_EQ(this->times_of("capabilities 2").size(), 1u);
  EXPECT_TRUE(this->link().capabilities().heat_mode);
  EXPECT_FALSE(this->link().capabilities().additional_capabilities);
}

TEST_P(LinkStartUpTest, NoSecondCapabilitiesPageWhenTheFirstIsTheLast) {
  this->unit_answers([](const std::vector<uint8_t> &frame) -> std::optional<std::vector<uint8_t>> {
    if (describe(frame) == "capabilities")
      return authors_first_dimstal_unit::capabilities_2();
    return std::nullopt;
  });
  this->start();
  this->run_until(8000);
  EXPECT_EQ(this->times_of("capabilities").size(), 1u);
  EXPECT_TRUE(this->times_of("capabilities 2").empty());
}

// Capabilities given up at start are asked for again every capabilities_interval (60 s), as a poll, until the unit
// answers; then the second page at once, if the first says there is one, and no more.
TEST_P(LinkStartUpTest, UnansweredCapabilitiesAreAskedAgain) {
  bool answer = false;
  this->unit_like_authors_first_dimstal_unit();
  auto authors = this->answer_;
  this->unit_answers([&answer, authors](const std::vector<uint8_t> &frame) -> std::optional<std::vector<uint8_t>> {
    const std::string what = describe(frame);
    if ((what == "capabilities" || what == "capabilities 2") && !answer)
      return std::nullopt;
    return authors(frame);
  });
  this->start();
  this->run_until(8000);
  EXPECT_TRUE(this->link().started());
  auto times = this->times_of("capabilities");
  ASSERT_EQ(times.size(), 3u);
  const uint32_t first = times[0];
  // Not before the interval
  this->run_until(first + 59000);
  EXPECT_EQ(this->times_of("capabilities").size(), 3u);
  this->run_until(first + 65000);
  times = this->times_of("capabilities");
  ASSERT_EQ(times.size(), 6u);
  EXPECT_GE(times[3] - first, 60000u);
  EXPECT_LT(times[3] - first, 61000u);
  EXPECT_FALSE(this->link().capabilities().heat_mode);
  answer = true;
  this->run_until(first + 125000);
  times = this->times_of("capabilities");
  ASSERT_EQ(times.size(), 7u);
  const auto second = this->times_of("capabilities 2");
  ASSERT_EQ(second.size(), 1u);
  EXPECT_LT(second[0] - times[6], 2000u);
  EXPECT_TRUE(this->link().capabilities().heat_mode);
  bool reported = false;
  for (ResponseType type : this->listener_.responses)
    reported |= type == ResponseType::RESPONSE_TYPE_CAPABILITIES;
  EXPECT_TRUE(reported);
  // Answered: no more
  this->run_until(first + 400000);
  EXPECT_EQ(this->times_of("capabilities").size(), 7u);
  EXPECT_EQ(this->times_of("capabilities 2").size(), 1u);
}

// Asking again does not hold up the state poll by more than one request does.
TEST_P(LinkStartUpTest, StatePollsGoOnBesideTheCapabilities) {
  this->unit_like_authors_first_dimstal_unit();
  auto authors = this->answer_;
  this->unit_answers([authors](const std::vector<uint8_t> &frame) -> std::optional<std::vector<uint8_t>> {
    if (describe(frame) == "capabilities")
      return std::nullopt;
    return authors(frame);
  });
  this->start();
  this->run_until(200000);
  EXPECT_EQ(this->times_of("capabilities").size(), 12u);  // 3 at start, 3 more at each of 3 retries
  const auto times = this->times_of("state");
  ASSERT_GE(times.size(), 150u);
  for (size_t i = 1; i < times.size(); i++)
    EXPECT_LE(times[i] - times[i - 1], 2500u) << times[i];
}

TEST_P(LinkStartUpTest, CapabilitiesIntervalIsASetting) {
  this->config_.capabilities_interval_ms = 20000;
  this->unit_answers([](const std::vector<uint8_t> &frame) -> std::optional<std::vector<uint8_t>> {
    if (describe(frame) == "state")
      return authors_first_dimstal_unit::state();
    return std::nullopt;
  });
  this->start();
  this->run_until(30000);
  const auto times = this->times_of("capabilities");
  ASSERT_EQ(times.size(), 6u);
  EXPECT_GE(times[3] - times[0], 20000u);
  EXPECT_LT(times[3] - times[0], 21000u);
}

// The second page given up at start is asked for again; the first, answered, is not.
TEST_P(LinkStartUpTest, UnansweredSecondPageIsAskedAgain) {
  bool answer = false;
  this->unit_like_authors_first_dimstal_unit();
  auto authors = this->answer_;
  this->unit_answers([&answer, authors](const std::vector<uint8_t> &frame) -> std::optional<std::vector<uint8_t>> {
    if (describe(frame) == "capabilities 2" && !answer)
      return std::nullopt;
    return authors(frame);
  });
  this->start();
  this->run_until(8000);
  EXPECT_EQ(this->times_of("capabilities 2").size(), 3u);
  answer = true;
  this->run_until(200000);
  EXPECT_EQ(this->times_of("capabilities").size(), 1u);
  EXPECT_EQ(this->times_of("capabilities 2").size(), 4u);
}

// A restart asks again from the start-up, whatever was answered before.
TEST_P(LinkStartUpTest, RestartAsksForTheCapabilitiesAgain) {
  this->unit_like_authors_first_dimstal_unit();
  this->start();
  this->run_until(4000);
  this->link().start(this->now_);
  this->run_until(8000);
  EXPECT_EQ(this->times_of("capabilities").size(), 2u);
  EXPECT_EQ(this->times_of("capabilities 2").size(), 2u);
  this->run_until(200000);
  EXPECT_EQ(this->times_of("capabilities").size(), 2u);
}

// A unit that never answers the capabilities (older units) is not asked for ever: after three polls it is left
// alone until the next start.
TEST_P(LinkStartUpTest, UnansweredCapabilitiesAreGivenUp) {
  this->unit_answers([](const std::vector<uint8_t> &frame) -> std::optional<std::vector<uint8_t>> {
    if (describe(frame) == "state")
      return authors_first_dimstal_unit::state();
    return std::nullopt;
  });
  this->start();
  this->run_until(200000);
  EXPECT_EQ(this->times_of("capabilities").size(), 12u);  // 3 at start, 3 more at each of 3 polls
  this->run_until(600000);
  EXPECT_EQ(this->times_of("capabilities").size(), 12u);
}

TEST_P(LinkStartUpTest, CapabilitiesPollsIsASetting) {
  this->config_.dead_capabilities_polls = 1;
  this->unit_answers([](const std::vector<uint8_t> &frame) -> std::optional<std::vector<uint8_t>> {
    if (describe(frame) == "state")
      return authors_first_dimstal_unit::state();
    return std::nullopt;
  });
  this->start();
  this->run_until(600000);
  EXPECT_EQ(this->times_of("capabilities").size(), 6u);
}

// The second page counts too: a first page answered starts the count again.
TEST_P(LinkStartUpTest, UnansweredSecondPageIsGivenUp) {
  this->unit_like_authors_first_dimstal_unit();
  auto authors = this->answer_;
  this->unit_answers([authors](const std::vector<uint8_t> &frame) -> std::optional<std::vector<uint8_t>> {
    if (describe(frame) == "capabilities 2")
      return std::nullopt;
    return authors(frame);
  });
  this->start();
  this->run_until(600000);
  EXPECT_EQ(this->times_of("capabilities").size(), 1u);
  EXPECT_EQ(this->times_of("capabilities 2").size(), 12u);
  EXPECT_TRUE(this->link().capabilities().heat_mode);
}

// A restart asks a unit that was given up on again, with the full count.
TEST_P(LinkStartUpTest, RestartAsksAGivenUpUnitAgain) {
  this->unit_answers([](const std::vector<uint8_t> &frame) -> std::optional<std::vector<uint8_t>> {
    if (describe(frame) == "state")
      return authors_first_dimstal_unit::state();
    return std::nullopt;
  });
  this->start();
  this->run_until(300000);
  ASSERT_EQ(this->times_of("capabilities").size(), 12u);
  this->link().start(this->now_);
  this->run_until(900000);
  EXPECT_EQ(this->times_of("capabilities").size(), 24u);
}

TEST_P(LinkStartUpTest, ApplianceInfoIsKept) {
  this->unit_like_authors_first_dimstal_unit();
  this->start();
  this->run_until(4000);
  EXPECT_EQ(this->link().appliance_info().device_type, 0xAC);
  EXPECT_EQ(this->link().appliance_info().subtype, 0x0008);
}

TEST_P(LinkStartUpTest, StartedOnceTheCapabilitiesAreIn) {
  this->unit_like_authors_first_dimstal_unit();
  this->start();
  this->run_until(1000);
  EXPECT_FALSE(this->link().started());
  this->run_until(4000);
  EXPECT_TRUE(this->link().started());
}

TEST_P(LinkStartUpTest, StartAgainStartsOver) {
  this->unit_like_authors_first_dimstal_unit();
  this->start();
  this->run_until(4000);
  size_t before = this->listener_.written.size();
  this->link().start(this->now_);
  this->run_until(8000);
  ASSERT_GT(this->listener_.written.size(), before);
  EXPECT_EQ(describe(this->listener_.written[before].bytes), "electronic id");
}

}  // namespace esphome::mideai_link::testing
