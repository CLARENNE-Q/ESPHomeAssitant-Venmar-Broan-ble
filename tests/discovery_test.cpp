#include "components/venmar/discovery.h"
#include <cassert>
#include <iostream>

using esphome::venmar::Discovery;
using esphome::venmar::saved_peer_address;
using esphome::venmar::saved_peer_record;
using esphome::venmar::protocol::duration_frame;
using esphome::venmar::persist_peer;

struct MemoryStore {
  uint64_t record{0};
  bool present{false}, readable{true}, no_space{false}, fail_commit_once{false}, bad_readback_once{false};
  bool corrupt_armed{false};
  unsigned writes{0}, erases{0};
  bool load(uint64_t &value) {
    if (!readable || !present) return false;
    value = record;
    if (bad_readback_once && corrupt_armed) { value ^= 1; bad_readback_once = false; corrupt_armed = false; }
    return true;
  }
  bool healthy() const { return readable; }
  bool write(uint64_t value) {
    writes++;
    if (no_space) return false;
    record = value;
    present = true;
    if (bad_readback_once) corrupt_armed = true;
    return true;
  }
  bool commit() {
    if (fail_commit_once) { fail_commit_once = false; return false; }
    return true;
  }
  bool erase() { erases++; present = false; return true; }
};

int main() {
  // Reserved synthetic identities only. No BLE/storage side effects in this test.
  constexpr uint64_t first = 0x020000000001ULL, second = 0x020000000002ULL;
  static_assert(saved_peer_address(saved_peer_record(first)) == first);
  static_assert(saved_peer_address(first) == 0);  // No signature/version.
  static_assert(saved_peer_address(saved_peer_record(0)) == 0);
  static_assert(!Discovery::valid_address(0x1000000000000ULL));
  static_assert(!Discovery::valid_address(0xFFFFFFFFFFFFULL));
  MemoryStore store;
  assert(persist_peer(store, first));
  assert(saved_peer_address(store.record) == first && store.present);
  const auto writes = store.writes;
  store.no_space = true;
  assert(persist_peer(store, first) && store.writes == writes);  // Idempotent.
  assert(!persist_peer(store, second) && saved_peer_address(store.record) == first);
  store.no_space = false;
  store.fail_commit_once = true;
  assert(!persist_peer(store, second) && saved_peer_address(store.record) == first);
  store.bad_readback_once = true;
  assert(!persist_peer(store, second) && saved_peer_address(store.record) == first);
  store.readable = false;
  const auto before_read_error = store.writes;
  assert(!persist_peer(store, second) && store.writes == before_read_error);
  MemoryStore blank;
  blank.fail_commit_once = true;
  assert(!persist_peer(blank, first) && !blank.present && blank.erases == 1);
  assert(!persist_peer(blank, 0) && !blank.present);
  Discovery discovery;
  auto frame = duration_frame(40);
  assert(discovery.connect(first, 0));
  discovery.observe(first, 0, frame.data(), frame.size(), 1);
  assert(!discovery.select(1, 1));
  discovery.start(10);  // Seed the existing connection, never its old proof.
  assert(discovery.candidates()[0].address == first);
  assert(discovery.select(1, 10));
  assert(discovery.confirmable(10) == nullptr);
  constexpr uint8_t response41[]{1, 0x10, 1, 1, 3, 0x41, 1, 0, 0xA9, 4};
  discovery.observe(first, 0, response41, sizeof(response41), 20);
  assert(discovery.confirmable(20) == nullptr);
  frame[10] ^= 1;
  discovery.observe(first, 0, frame.data(), frame.size(), 21);
  assert(discovery.confirmable(21) == nullptr);  // Bad checksum cannot qualify.
  frame = duration_frame(40);
  discovery.observe(second, 0, frame.data(), frame.size(), 22);
  discovery.observe(first, 5, frame.data(), frame.size(), 22);
  assert(discovery.confirmable(22) == nullptr);  // Address AND connection match.
  discovery.observe(first, 0, frame.data(), frame.size(), 30);
  assert(discovery.confirmable(30)->address == first);
  assert(discovery.confirmable(120030) != nullptr);
  assert(discovery.confirmable(120031) == nullptr);  // Stale proof.
  discovery.disconnect(first, 99);
  assert(discovery.confirmable(31) != nullptr);  // Unrelated disconnect.
  discovery.disconnect(first, 0);
  assert(discovery.confirmable(31) == nullptr);
  assert(discovery.connect(first, 3));
  discovery.observe(first, 0, frame.data(), frame.size(), 32);
  assert(discovery.confirmable(32) == nullptr);  // Old connection cannot qualify.
  discovery.observe(first, 3, frame.data(), frame.size(), 33);
  assert(discovery.confirmable(33)->conn == 3);
  assert(discovery.connect(second, 4));
  assert(discovery.connect(0x020000000003ULL, 5));
  assert(discovery.connect(0x020000000004ULL, 6));
  discovery.disconnect(second, 4);
  assert(!discovery.connect(0x020000000005ULL, 7));  // Never reuse a displayed slot.
  assert(discovery.candidates()[1].address == second);
  assert(discovery.select(0, 40));
  assert(discovery.confirmable(40) == nullptr);  // No automatic first selection.
  assert(!discovery.select(5, 40));
  assert(discovery.select(1, 40));
  assert(discovery.tick(180010));
  assert(!discovery.active(180010) && discovery.selected() == 0);
  assert(discovery.confirmable(180010) == nullptr);
  discovery.start(180020);
  assert(discovery.confirmable(180020) == nullptr);
  assert(discovery.candidates()[1].address == 0);  // New window clears old slots.
  discovery.disconnect_all();
  assert(discovery.candidates()[0].address == 0 && !discovery.active(180021));
  // Unsigned clock arithmetic across millis() rollover.
  discovery.start(0xFFFFFF00U);
  assert(discovery.connect(first, 0));
  assert(discovery.select(1, 0xFFFFFF10U));
  discovery.observe(first, 0, frame.data(), frame.size(), 0xFFFFFF20U);
  assert(discovery.confirmable(0x100U) != nullptr);
  assert(!discovery.active(0x2BE20U));
  assert(discovery.confirmable(0x2BE20U) == nullptr);  // Expired even before tick.
  std::cout << "Discovery lifecycle, protocol proof, expiry and record checks passed\n";
}
