#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace esphome::venmar::protocol {

// Only the auxiliary OFF/20/40/60 field is decoded. Unknown fields stay unknown.
enum class Kind { INVALID, OTHER, STATE, RESPONSE_41 };
struct Packet {
  Kind kind{Kind::INVALID};
  int minutes{-1};
};
constexpr bool valid_minutes(int value) { return value == 0 || value == 20 || value == 40 || value == 60; }

constexpr Packet decode(const uint8_t *data, size_t size) {
  if (size < 7 || data[0] != 1 || data[1] != 0x10 || data[2] != 1 || data[3] != 1 ||
      size != static_cast<size_t>(data[4]) + 7 || data[size - 1] != 4)
    return {};
  uint8_t sum = 0;
  for (size_t i = 1; i < size - 1; i++) sum = static_cast<uint8_t>(sum + data[i]);
  if (sum != 0) return {};
  if (size == 12 && data[5] == 0x40 && data[6] == 1 && data[7] == 0 && data[8] == 1 &&
      valid_minutes(data[9]))
    return {Kind::STATE, data[9]};
  if (size == 10 && data[5] == 0x41 && data[6] == 1 && data[7] == 0)
    return {Kind::RESPONSE_41, -1};
  return {Kind::OTHER, -1};
}

constexpr std::array<uint8_t, 12> duration_frame(int minutes) {
  std::array<uint8_t, 12> result{{1, 0x10, 1, 1, 5, 0x40, 1, 0, 1, static_cast<uint8_t>(minutes), 0, 4}};
  uint8_t sum = 0;
  for (size_t i = 1; i < 10; i++) sum = static_cast<uint8_t>(sum + result[i]);
  result[10] = static_cast<uint8_t>(0U - sum);
  return result;
}

enum class Request { ACCEPTED, INVALID, DISCONNECTED, BUSY, COOLDOWN };
enum class Outcome { NONE, PENDING, MATCHED, TIMEOUT, DISCONNECTED, TRANSPORT_ERROR };

// Portable state machine: no BLE/API/storage side effects and no automatic retry.
class State {
 public:
  static constexpr uint32_t CONFIRM_TIMEOUT_MS = 60000;
  static constexpr uint32_t MIN_COMMAND_INTERVAL_MS = 5000;
  bool connected{false};
  bool known{false};
  bool have_last{false};
  bool pending{false};
  int minutes{-1};
  int last_minutes{-1};
  int requested_minutes{-1};
  uint32_t last_state_ms{0};
  Outcome outcome{Outcome::NONE};

  constexpr void connect() {
    connected = true;
    known = false;  // Never turn a cached pre-disconnection value into a live state.
    if (pending) {
      pending = false;
      outcome = Outcome::DISCONNECTED;
    }
  }
  constexpr void disconnect() {
    connected = false;
    known = false;
    if (pending) {
      pending = false;
      outcome = Outcome::DISCONNECTED;
    }
  }
  constexpr Request request(int value, uint32_t now) {
    if (!valid_minutes(value)) return Request::INVALID;
    if (!connected) return Request::DISCONNECTED;
    if (pending) return Request::BUSY;
    if (have_sent_ && static_cast<uint32_t>(now - last_send_ms_) < MIN_COMMAND_INTERVAL_MS)
      return Request::COOLDOWN;
    have_sent_ = true;
    last_send_ms_ = now;
    requested_minutes = value;
    pending = true;
    outcome = Outcome::PENDING;
    return Request::ACCEPTED;
  }
  constexpr void transport_error() {
    if (pending) {
      pending = false;
      outcome = Outcome::TRANSPORT_ERROR;
    }
  }
  constexpr bool receive_state(int value, uint32_t now) {
    if (!connected || !valid_minutes(value)) return false;
    // A delayed packet cannot confirm a command whose timeout has already elapsed.
    tick(now);
    known = have_last = true;
    minutes = last_minutes = value;
    last_state_ms = now;
    if (pending && requested_minutes == value) {
      pending = false;
      outcome = Outcome::MATCHED;
      return true;
    }
    return false;
  }
  constexpr bool tick(uint32_t now) {
    if (pending && static_cast<uint32_t>(now - last_send_ms_) >= CONFIRM_TIMEOUT_MS) {
      pending = false;
      outcome = Outcome::TIMEOUT;
      return true;
    }
    return false;
  }
  constexpr bool recent(uint32_t now) const {
    return connected && known && static_cast<uint32_t>(now - last_state_ms) <= 120000;
  }

 private:
  bool have_sent_{false};
  uint32_t last_send_ms_{0};
};

// Compile-time regression checks use captured corrupt/unknown frames and lifecycle
// cases. They compile against the very same decoder and state machine used on ESP32.
constexpr bool regression_checks() {
  for (int value : {0, 20, 40, 60}) {
    const auto frame = duration_frame(value);
    const auto packet = decode(frame.data(), frame.size());
    if (packet.kind != Kind::STATE || packet.minutes != value) return false;
  }
  constexpr uint8_t corrupt1[]{1, 0x10, 1, 1, 5, 0x40, 1, 0, 1, 0x4C, 3, 0};
  constexpr uint8_t corrupt2[]{1, 0x10, 1, 1, 5, 0x40, 1, 0, 1, 0x14, 0, 0};
  constexpr uint8_t unknown[]{1, 0x10, 1, 1, 5, 0x40, 2, 0, 1, 0x64, 0x42, 4};
  constexpr uint8_t response[]{1, 0x10, 1, 1, 3, 0x41, 1, 0, 0xA9, 4};
  if (decode(corrupt1, 12).kind != Kind::INVALID || decode(corrupt2, 12).kind != Kind::INVALID ||
      decode(unknown, 12).kind != Kind::OTHER || decode(response, 10).kind != Kind::RESPONSE_41 ||
      decode(response, 9).kind != Kind::INVALID)
    return false;
  State state;
  if (state.request(20, 0) != Request::DISCONNECTED) return false;
  state.connect();
  if (state.request(30, 0) != Request::INVALID || state.request(40, 0) != Request::ACCEPTED ||
      state.request(60, 1) != Request::BUSY || state.known)
    return false;
  if (state.receive_state(20, 1000) || !state.pending || !state.receive_state(40, 2000)) return false;
  if (state.request(60, 3000) != Request::COOLDOWN || !state.known || state.recent(123000)) return false;
  // A quiet but connected cycle remains known after 120s; only freshness changes.
  if (!state.known || state.minutes != 40) return false;
  state.disconnect();
  if (state.known || !state.have_last || state.last_minutes != 40) return false;
  state.connect();
  if (state.known || state.request(60, 130000) != Request::ACCEPTED) return false;
  if (!state.tick(190000) || state.pending || state.outcome != Outcome::TIMEOUT) return false;
  if (state.receive_state(60, 191000) || state.outcome != Outcome::TIMEOUT) return false;
  if (state.request(0, 200000) != Request::ACCEPTED) return false;
  state.disconnect();
  if (state.pending || state.outcome != Outcome::DISCONNECTED) return false;
  State wrap;
  wrap.connect();
  if (wrap.request(20, 0xFFFFF000U) != Request::ACCEPTED || !wrap.receive_state(20, 0xFFFFF100U))
    return false;
  if (wrap.request(40, 0x00001000U) != Request::ACCEPTED || !wrap.tick(0x00010000U)) return false;
  return true;
}
static_assert(regression_checks(), "Venmar protocol/state regression failed");

}  // namespace esphome::venmar::protocol
