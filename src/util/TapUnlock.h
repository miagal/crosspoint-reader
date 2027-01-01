#pragma once

#include <cstdint>

// Counts the taps that confirm a power-button wake. The window starts at construction.
class TapUnlock {
 public:
  enum class State : uint8_t { Waiting, Unlocked, Expired };
  static constexpr uint8_t REQUIRED_TAPS = 4;
  static constexpr uint32_t WINDOW_MS = 3000;
  // The touch driver also reports a tap after a long stationary hold.
  static constexpr uint32_t MAX_TAP_HOLD_MS = 500;

  explicit TapUnlock(uint32_t now) : startedAt(now) {}

  // screenY: 0 = top, 1 = bottom of the portrait screen. Call once per input poll.
  State update(uint32_t now, bool tapped, float screenY, uint32_t heldMs) {
    if (state != State::Waiting) return state;
    if (now - startedAt >= WINDOW_MS) return state = State::Expired;
    if (tapped && screenY >= 0.5f && heldMs < MAX_TAP_HOLD_MS && ++taps >= REQUIRED_TAPS) state = State::Unlocked;
    return state;
  }

 private:
  uint32_t startedAt;
  uint8_t taps = 0;
  State state = State::Waiting;
};
