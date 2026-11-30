#pragma once

#include "protocol.h"
#include <array>

namespace esphome::venmar {

// Incoming GATT clients only: this model never scans, connects, pairs or sends.
// Slots stay at the same index throughout a window, including after disconnect.
class Discovery {
 public:
  static constexpr size_t CAPACITY = 4;
  static constexpr uint32_t WINDOW_MS = 180000;
  static constexpr uint32_t FRESH_MS = 120000;
  struct Candidate {
    uint64_t address{0};
    int32_t conn{-1};
    bool verified{false};
    uint32_t state_ms{0};
    int minutes{-1};
  };

  constexpr void start(uint32_t now) {
    active_ = true;
    start_ms_ = now;
    selected_ = 0;
    for (auto &candidate : candidates_) {
      if (candidate.conn < 0) candidate = {};
      candidate.verified = false;  // Require a STATE received in this window.
    }
  }
  constexpr void stop() { active_ = false; selected_ = 0; }
  constexpr bool active(uint32_t now) const {
    return active_ && static_cast<uint32_t>(now - start_ms_) < WINDOW_MS;
  }
  constexpr bool tick(uint32_t now) {
    if (active_ && !active(now)) { stop(); return true; }
    return false;
  }
  constexpr bool connect(uint64_t address, int32_t conn) {
    if (!valid_address(address) || conn < 0) return false;
    for (auto &candidate : candidates_) {
      if (candidate.address == address) {
        if (candidate.conn != conn) candidate = {address, conn};
        return true;
      }
    }
    for (auto &candidate : candidates_) {
      // Never overwrite another candidate while an observation is in progress.
      if (candidate.address == 0 || (!active_ && candidate.conn < 0)) {
        candidate = {address, conn};
        return true;
      }
    }
    return false;
  }
  constexpr void disconnect(uint64_t address, int32_t conn) {
    for (auto &candidate : candidates_) {
      if (candidate.address == address && candidate.conn == conn) {
        candidate.conn = -1;
        candidate.verified = false;
      }
    }
  }
  constexpr void disconnect_all() {
    stop();
    for (auto &candidate : candidates_) candidate = {};
  }
  constexpr void observe(uint64_t address, int32_t conn, const uint8_t *data, size_t size, uint32_t now) {
    if (!active(now)) return;
    const auto packet = protocol::decode(data, size);
    if (packet.kind != protocol::Kind::STATE) return;
    for (auto &candidate : candidates_) {
      if (candidate.address == address && candidate.conn == conn) {
        candidate.verified = true;
        candidate.state_ms = now;
        candidate.minutes = packet.minutes;
      }
    }
  }
  // HA options: 0=None, 1..CAPACITY=Candidate 1..4. Choosing does not trust it.
  constexpr bool select(size_t index, uint32_t now) {
    if (index == 0) { selected_ = 0; return true; }
    if (!active(now) || index > CAPACITY || candidates_[index - 1].address == 0) return false;
    selected_ = index;
    return true;
  }
  constexpr const Candidate *confirmable(uint32_t now) const {
    if (!active(now) || selected_ == 0) return nullptr;
    const auto &candidate = candidates_[selected_ - 1];
    return candidate.conn >= 0 && candidate.verified &&
        static_cast<uint32_t>(now - candidate.state_ms) <= FRESH_MS ? &candidate : nullptr;
  }
  constexpr size_t selected() const { return selected_; }
  constexpr const std::array<Candidate, CAPACITY> &candidates() const { return candidates_; }
  static constexpr bool valid_address(uint64_t address) {
    return address != 0 && address < 0xFFFFFFFFFFFFULL;
  }

 private:
  std::array<Candidate, CAPACITY> candidates_{};
  bool active_{false};
  uint32_t start_ms_{0};
  size_t selected_{0};
};

// One versioned record, independent of entity names and firmware release number.
// The upper 16 bits distinguish this record from a missing/corrupt raw address.
constexpr uint64_t saved_peer_record(uint64_t address) { return (0x5601ULL << 48) | address; }
constexpr uint64_t saved_peer_address(uint64_t record) {
  const auto address = record & 0xFFFFFFFFFFFFULL;
  return (record >> 48) == 0x5601 && Discovery::valid_address(address) ? address : 0;
}

// Store only this component's record. Failure never authorizes a runtime switch.
// Read back before activation; restore only our own previous record on a later
// commit/readback failure. The backend never erases a namespace or BLE bonds.
template<typename Store> bool persist_peer(Store &store, uint64_t address) {
  if (!Discovery::valid_address(address)) return false;
  uint64_t previous = 0, readback = 0;
  const bool had_previous = store.load(previous);
  if (!store.healthy()) return false;
  const uint64_t record = saved_peer_record(address);
  if (had_previous && previous == record) return true;
  if (!store.write(record)) return false;
  if (store.commit() && store.load(readback) && readback == record) return true;
  if (had_previous) store.write(previous);
  else store.erase();
  store.commit();
  return false;
}

}  // namespace esphome::venmar
