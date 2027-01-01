#include <gtest/gtest.h>

#include <cstdint>

#include "util/TapUnlock.h"

namespace {
using State = TapUnlock::State;
constexpr float LOWER = 0.75f;
constexpr float UPPER = 0.25f;
constexpr uint32_t SHORT_TAP = 80;

// Makes all but one of the required taps, 100 ms apart.
void tapUntilOneLeft(TapUnlock& unlock, uint32_t start) {
  for (uint8_t i = 1; i < TapUnlock::REQUIRED_TAPS; ++i) {
    ASSERT_EQ(unlock.update(start + i * 100, true, LOWER, SHORT_TAP), State::Waiting);
  }
}
}  // namespace

TEST(TapUnlock, UnlocksOnTheLastRequiredTap) {
  TapUnlock unlock(1000);
  tapUntilOneLeft(unlock, 1000);
  EXPECT_EQ(unlock.update(1900, false, LOWER, SHORT_TAP), State::Waiting);
  EXPECT_EQ(unlock.update(2000, true, LOWER, SHORT_TAP), State::Unlocked);
}

TEST(TapUnlock, IgnoresUpperHalfAndLongHolds) {
  TapUnlock unlock(0);
  tapUntilOneLeft(unlock, 0);
  EXPECT_EQ(unlock.update(1000, true, UPPER, SHORT_TAP), State::Waiting);
  EXPECT_EQ(unlock.update(1600, true, LOWER, TapUnlock::MAX_TAP_HOLD_MS), State::Waiting);
  EXPECT_EQ(unlock.update(1700, true, 0.5f, TapUnlock::MAX_TAP_HOLD_MS - 1), State::Unlocked);
}

TEST(TapUnlock, ExpiresAtTheEndOfTheWindow) {
  TapUnlock inTime(0);
  tapUntilOneLeft(inTime, 0);
  EXPECT_EQ(inTime.update(TapUnlock::WINDOW_MS - 1, true, LOWER, SHORT_TAP), State::Unlocked);

  TapUnlock late(0);
  tapUntilOneLeft(late, 0);
  EXPECT_EQ(late.update(TapUnlock::WINDOW_MS, true, LOWER, SHORT_TAP), State::Expired);
  EXPECT_EQ(late.update(TapUnlock::WINDOW_MS + 1, true, LOWER, SHORT_TAP), State::Expired);
}

TEST(TapUnlock, HandlesClockWrap) {
  const uint32_t start = UINT32_MAX - 150;
  TapUnlock unlock(start);
  tapUntilOneLeft(unlock, start);
  EXPECT_EQ(unlock.update(start + 1000, true, LOWER, SHORT_TAP), State::Unlocked);
}

TEST(TouchSettle, StaysInactiveUntilStarted) {
  TouchSettle settle;
  EXPECT_FALSE(settle.update(0, true));
}

TEST(TouchSettle, EndsOnlyAfterAFullQuietPeriod) {
  TouchSettle settle;
  settle.start(0);
  uint32_t now = 0;
  for (; now < 400; now += 10) ASSERT_TRUE(settle.update(now, false));
  ASSERT_TRUE(settle.update(now, true));  // a late tap restarts the quiet period
  const uint32_t lastTap = now;
  for (now += 10; now < lastTap + TouchSettle::QUIET_MS; now += 10) ASSERT_TRUE(settle.update(now, false));
  EXPECT_FALSE(settle.update(now, false));
  EXPECT_FALSE(settle.update(now + 10, true));
}

TEST(TouchSettle, DoesNotCountABlockedLoopAsQuiet) {
  TouchSettle settle;
  settle.start(0);
  EXPECT_TRUE(settle.update(0, false));
  EXPECT_TRUE(settle.update(TouchSettle::QUIET_MS * 2, false));
}

TEST(TouchSettle, EndsAtTheLimitWhenNeverQuiet) {
  const uint32_t start = UINT32_MAX - 100;
  TouchSettle settle;
  settle.start(start);
  EXPECT_TRUE(settle.update(start + TouchSettle::LIMIT_MS - 1, true));
  EXPECT_FALSE(settle.update(start + TouchSettle::LIMIT_MS, true));
}
