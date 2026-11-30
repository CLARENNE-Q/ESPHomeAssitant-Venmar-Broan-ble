#pragma once

#include "protocol.h"
#include "estimate.h"
#include "discovery.h"
#include "esphome/core/component.h"
#include "esphome/core/preferences.h"
#include "esphome/components/esp32_ble/ble.h"
#include "esphome/components/esp32_ble_server/ble_server.h"
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/select/select.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include <esp_gap_ble_api.h>
#include <esp_gatts_api.h>
#include <string>

namespace esphome::venmar {

class VenmarHub;
class VenmarCandidateSelect : public select::Select {
 public:
  void set_parent(VenmarHub *parent) { parent_ = parent; }
 protected:
  void control(size_t index) override;
  VenmarHub *parent_{nullptr};
};

class VenmarHub : public Component {
 public:
  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::LATE; }
  void set_ble(esp32_ble::ESP32BLE *ble) { ble_ = ble; }
  void set_server(esp32_ble_server::BLEServer *server) { server_ = server; }
  void set_peer_address(uint64_t address) { peer_address_ = address; }
  void set_restore_peer(bool value) { restore_peer_ = value; }
  void start_discovery();
  void stop_discovery();
  void select_candidate(size_t index);
  bool confirm_candidate();
  void set_candidate_select(VenmarCandidateSelect *value) { candidate_select_ = value; }
  void set_discovery_active_sensor(binary_sensor::BinarySensor *value) { discovery_active_sensor_ = value; }
  void set_controller_address_sensor(text_sensor::TextSensor *value) { controller_address_sensor_ = value; }
  void set_discovery_candidates_sensor(text_sensor::TextSensor *value) { discovery_candidates_sensor_ = value; }
  void set_discovery_status_sensor(text_sensor::TextSensor *value) { discovery_status_sensor_ = value; }
  void set_enabled(bool enabled);
  bool is_enabled() const { return enabled_; }
  bool request_duration(int minutes);
  void gatts_event_handler(esp_gatts_cb_event_t event, esp_gatt_if_t gatts_if, esp_ble_gatts_cb_param_t *param);
  void gap_event_handler(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t *param);
  void ble_before_disabled_event_handler();

  void set_connected_sensor(binary_sensor::BinarySensor *value) { connected_sensor_ = value; }
  void set_synchronized_sensor(binary_sensor::BinarySensor *value) { synchronized_sensor_ = value; }
  void set_recent_state_sensor(binary_sensor::BinarySensor *value) { recent_state_sensor_ = value; }
  void set_selected_minutes_sensor(sensor::Sensor *value) { selected_minutes_sensor_ = value; }
  void set_remaining_minutes_sensor(sensor::Sensor *value) { remaining_minutes_sensor_ = value; }
  void set_estimate_status_sensor(text_sensor::TextSensor *value) { estimate_status_sensor_ = value; }
  void set_state_age_sensor(sensor::Sensor *value) { state_age_sensor_ = value; }
  void set_invalid_frames_sensor(sensor::Sensor *value) { invalid_frames_sensor_ = value; }
  void set_connections_sensor(sensor::Sensor *value) { connections_sensor_ = value; }
  void set_state_sensor(text_sensor::TextSensor *value) { state_sensor_ = value; }
  void set_last_state_sensor(text_sensor::TextSensor *value) { last_state_sensor_ = value; }
  void set_command_status_sensor(text_sensor::TextSensor *value) { command_status_sensor_ = value; }
  void set_raw_packet_sensor(text_sensor::TextSensor *value) { raw_packet_sensor_ = value; }

 protected:
  bool is_peer_(const uint8_t *address) const;
  void publish_();
  void receive_(const uint8_t *data, size_t size);
  void set_command_status_(const std::string &status);
  void publish_discovery_();
  esp32_ble::ESP32BLE *ble_{nullptr};
  esp32_ble_server::BLEServer *server_{nullptr};
  uint64_t peer_address_{0};
  bool restore_peer_{true};
  ESPPreferenceObject peer_preference_;
  uint64_t saved_peer_{0};
  Discovery discovery_;
  VenmarCandidateSelect *candidate_select_{nullptr};
  binary_sensor::BinarySensor *discovery_active_sensor_{nullptr};
  text_sensor::TextSensor *controller_address_sensor_{nullptr}, *discovery_candidates_sensor_{nullptr};
  text_sensor::TextSensor *discovery_status_sensor_{nullptr};
  std::string discovery_status_{"Idle"};
  int32_t target_conn_{-1};
  uint16_t ffe4_handle_{0xFFFF}, ffe9_handle_{0xFFFF}, ffe4_service_{0xFFFF}, cccd_handle_{0xFFFF}, cccd_{0};
  bool enabled_{true}, active_{false}, publish_due_{true};
  uint32_t last_publish_ms_{0}, invalid_frames_{0}, connections_{0};
  protocol::State state_;
  protocol::Estimate estimate_;
  sensor::Sensor *remaining_minutes_sensor_{nullptr};
  text_sensor::TextSensor *estimate_status_sensor_{nullptr};
  std::string command_status_{"Repos"};
  binary_sensor::BinarySensor *connected_sensor_{nullptr}, *synchronized_sensor_{nullptr}, *recent_state_sensor_{nullptr};
  sensor::Sensor *selected_minutes_sensor_{nullptr}, *state_age_sensor_{nullptr};
  sensor::Sensor *invalid_frames_sensor_{nullptr}, *connections_sensor_{nullptr};
  text_sensor::TextSensor *state_sensor_{nullptr}, *last_state_sensor_{nullptr};
  text_sensor::TextSensor *command_status_sensor_{nullptr}, *raw_packet_sensor_{nullptr};
};

}  // namespace esphome::venmar
