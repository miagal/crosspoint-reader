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

// Keeps touch ignored after unlocking: people tap on until they see the screen
// change, and those taps must not reach the first screen.
class TouchSettle {
 public:
  static constexpr uint32_t QUIET_MS = 500;
  // Touch is not read while the loop is blocked, so a longer gap is not quiet time.
  static constexpr uint32_t MAX_GAP_MS = 200;
  // A screen that never stops drawing must not lock out touch.
  static constexpr uint32_t LIMIT_MS = 5000;

  void start(uint32_t now) {
    startedAt = lastUpdateAt = lastBusyAt = now;
    active = true;
  }

  // busy: touch activity or drawing. Call once per loop; returns true while touch must be ignored.
  bool update(uint32_t now, bool busy) {
    if (!active) return false;
    if (busy || now - lastUpdateAt > MAX_GAP_MS) lastBusyAt = now;
    lastUpdateAt = now;
    active = now - lastBusyAt < QUIET_MS && now - startedAt < LIMIT_MS;
    return active;
  }

 private:
  uint32_t startedAt = 0;
  uint32_t lastUpdateAt = 0;
  uint32_t lastBusyAt = 0;
  bool active = false;
};
