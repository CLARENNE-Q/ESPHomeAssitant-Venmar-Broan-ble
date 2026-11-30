#pragma once

#include <cstdint>

namespace esphome::venmar::protocol {

// Selected duration is not a countdown. Anchor only a confirmed HA request or
// a transition observed continuously; never a first state after reconnect.
class Estimate {
 public:
  enum class Status { UNKNOWN, OFF, HA_START, EXTERNAL_CHANGE, EXPIRED };
  static constexpr uint32_t MAX_CONFIRM_DELAY_MS = 60000;
  bool have_selection{false};
  bool anchored{false};
  int selection{-1};
  Status origin{Status::UNKNOWN};

  constexpr void reset() {
    have_selection = anchored = have_request_ = false;
    selection = -1;
    origin = Status::UNKNOWN;
  }
  constexpr void request(uint32_t now) {
    request_ms_ = now;
    have_request_ = true;
  }
  constexpr void observe(int value, uint32_t now, bool matched_request) {
    if (value != 0 && value != 20 && value != 40 && value != 60) return;
    const bool changed = have_selection && selection != value;
    const bool confirmed = matched_request && have_request_ &&
        static_cast<uint32_t>(now - request_ms_) < MAX_CONFIRM_DELAY_MS;
    if (value == 0) {
      anchored = false;
      origin = Status::OFF;
    } else if (confirmed || changed) {
      anchored = true;
      start_ms_ = confirmed ? request_ms_ : now;
      duration_ms_ = static_cast<uint32_t>(value) * 60000;
      origin = confirmed ? Status::HA_START : Status::EXTERNAL_CHANGE;
    }
    // Repeated states, including periodic bursts minutes apart, do not rebase.
    have_selection = true;
    selection = value;
    if (matched_request) have_request_ = false;
  }
  constexpr Status status(uint32_t now) const {
    return anchored && static_cast<uint32_t>(now - start_ms_) >= duration_ms_ ? Status::EXPIRED : origin;
  }
  constexpr int remaining_minutes(uint32_t now) const {
    if (origin == Status::OFF) return 0;
    if (!anchored || status(now) == Status::EXPIRED) return -1;
    const uint32_t left = duration_ms_ - static_cast<uint32_t>(now - start_ms_);
    return static_cast<int>((left + 59999) / 60000);
  }

 private:
  bool have_request_{false};
  uint32_t start_ms_{0}, duration_ms_{0}, request_ms_{0};
};

constexpr bool estimate_regressions() {
  Estimate e;
  e.observe(40, 0, false);  // An ongoing cycle at boot has an unknown start.
  if (e.remaining_minutes(0) != -1) return false;
  e.observe(40, 120000, false);
  if (e.remaining_minutes(120000) != -1) return false;
  e.observe(60, 180000, false);
  if (e.remaining_minutes(180000) != 60) return false;
  e.observe(60, 240000, false);
  if (e.remaining_minutes(300000) != 58) return false;
  e.request(310000);
  e.observe(60, 322000, true);  // Explicit same-duration HA restart is identifiable.
  if (e.remaining_minutes(370000) != 59 || e.origin != Estimate::Status::HA_START) return false;
  e.observe(20, 380000, false);  // An official remote changes the active selection.
  if (e.remaining_minutes(440000) != 19 || e.origin != Estimate::Status::EXTERNAL_CHANGE) return false;
  if (e.remaining_minutes(1580000) != -1 || e.status(1580000) != Estimate::Status::EXPIRED) return false;
  e.observe(20, 1600000, false);  // No fabricated OFF and no restart on stale repeats.
  if (e.remaining_minutes(1600000) != -1) return false;
  e.observe(0, 1610000, false);
  if (e.remaining_minutes(1610000) != 0) return false;
  e.reset();
  if (e.have_selection || e.remaining_minutes(1620000) != -1) return false;
  e.observe(20, 1630000, false);
  if (e.remaining_minutes(1630000) != -1) return false;
  e.reset();
  e.observe(0, 0, false);
  e.observe(20, 0xFFFF0000U, false);
  if (e.remaining_minutes(0x0000D4C0U) != 18) return false;  // millis() rollover.
  Estimate late;
  late.request(0);
  late.observe(20, 60001, true);
  if (late.remaining_minutes(60001) != -1) return false;
  return true;
}
static_assert(estimate_regressions(), "Venmar countdown estimation regression failed");

}  // namespace esphome::venmar::protocol
