#include "venmar.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"
#include <cmath>
#include <nvs.h>

namespace esphome::venmar {
static const char *const TAG = "venmar";

// A scalar uses one NVS entry; an ESPHome blob needs additional metadata entries.
// Reuse the existing ESPHome namespace, with a component-specific string key.
// No namespace/partition cleanup or security-store modification is performed.
class PeerStorage {
 public:
  PeerStorage() { ready_ = check_(nvs_open("esphome", NVS_READWRITE, &handle_)); }
  ~PeerStorage() { if (ready_) nvs_close(handle_); }
  bool load(uint64_t &record) {
    if (!ready_) return false;
    const auto result = nvs_get_u64(handle_, "venmar_peer_v1", &record);
    return result == ESP_ERR_NVS_NOT_FOUND ? false : check_(result);
  }
  bool write(uint64_t record) { return ready_ && check_(nvs_set_u64(handle_, "venmar_peer_v1", record)); }
  bool commit() { return ready_ && check_(nvs_commit(handle_)); }
  bool erase() { return ready_ && check_(nvs_erase_key(handle_, "venmar_peer_v1")); }
  bool healthy() const { return ready_ && error_ == ESP_OK; }
  esp_err_t error() const { return error_; }
 private:
  bool check_(esp_err_t result) {
    if (result != ESP_OK && error_ == ESP_OK) error_ = result;
    return result == ESP_OK;
  }
  nvs_handle_t handle_{0};
  bool ready_{false};
  esp_err_t error_{ESP_OK};
};

static std::string label(int minutes) { return minutes == 0 ? "OFF" : std::to_string(minutes) + " min"; }
static void publish_text(text_sensor::TextSensor *sensor, const std::string &value) {
  if (sensor != nullptr && (!sensor->has_state() || sensor->state != value)) sensor->publish_state(value);
}
static void publish_number(sensor::Sensor *sensor, float value) {
  if (sensor != nullptr && (!sensor->has_state() ||
      (std::isnan(value) ? !std::isnan(sensor->state) : sensor->state != value))) sensor->publish_state(value);
}
static std::string address_label(uint64_t address) {
  if (!Discovery::valid_address(address)) return "Not configured";
  char text[15];
  snprintf(text, sizeof(text), "0x%012llX", static_cast<unsigned long long>(address));
  return text;
}

void VenmarCandidateSelect::control(size_t index) {
  if (parent_ != nullptr) parent_->select_candidate(index);
}

bool VenmarHub::is_peer_(const uint8_t *address) const {
  return esp32_ble::ble_addr_to_uint64(address) == peer_address_;
}
void VenmarHub::setup() {
  PeerStorage storage;
  if (!storage.load(saved_peer_) || saved_peer_address(saved_peer_) == 0) {
    // Read-only migration from 0.2.0. Never erase the legacy key or any bond.
    auto legacy = global_preferences->make_preference<uint64_t>(0x564D0201);
    legacy.load(&saved_peer_);
  }
  if (restore_peer_ && saved_peer_address(saved_peer_) != 0)
    peer_address_ = saved_peer_address(saved_peer_);
  ESP_LOGI(TAG, "0.2.1 experimental; controller_source=%s; no startup command",
           restore_peer_ && saved_peer_address(saved_peer_) != 0 ? "saved" : "YAML");
  if (candidate_select_ != nullptr) candidate_select_->publish_state(size_t{0});
  publish_();
}
void VenmarHub::dump_config() {
  ESP_LOGCONFIG(TAG, "Venmar auxiliary bridge 0.2.1; peer=%012llX enabled=%u active=%u conn=%d",
                static_cast<unsigned long long>(peer_address_), enabled_, active_, static_cast<int>(target_conn_));
  ESP_LOGCONFIG(TAG, "FFE4=%u FFE9=%u CCCD=%u observed=0x%04X; transport=direct; no automatic retry",
                ffe4_handle_, ffe9_handle_, cccd_handle_, cccd_);
}
void VenmarHub::loop() {
  const uint32_t now = millis();
  if (discovery_.tick(now)) {
    discovery_status_ = "Expired; controller unchanged";
    publish_due_ = true;
  }
  if (enabled_ && !active_ && server_->is_running()) {
    active_ = true;
    server_->set_advertising_required(true);
    ble_->advertising_start();
    ESP_LOGI(TAG, "listening_started; pairing unchanged; no duration sent");
    publish_due_ = true;
  }
  if (state_.tick(now)) {
    set_command_status_("Sans retour conforme (60 s); aucun nouvel envoi");
    ESP_LOGW(TAG, "command_timeout requested=%d; no_retry", state_.requested_minutes);
  }
  if (publish_due_ || static_cast<uint32_t>(now - last_publish_ms_) >= 1000) publish_();
}
void VenmarHub::start_discovery() {
  if (!enabled_ || !active_ || !server_->is_running()) {
    discovery_status_ = "Refused: BLE link disabled or not ready";
  } else {
    discovery_.start(millis());
    discovery_status_ = "Observing for 3 min; waiting for fresh STATE";
  }
  publish_due_ = true;
}
void VenmarHub::stop_discovery() {
  discovery_.stop();
  discovery_status_ = "Stopped; controller unchanged";
  publish_due_ = true;
}
void VenmarHub::select_candidate(size_t index) {
  if (!discovery_.select(index, millis()))
    discovery_status_ = "Selection refused: start discovery and choose an observed slot";
  else
    discovery_status_ = index == 0 ? "No candidate selected" : "Selected; verify candidate then press Confirm controller";
  publish_due_ = true;
}
bool VenmarHub::confirm_candidate() {
  const auto *candidate = discovery_.confirmable(millis());
  if (!enabled_ || !active_ || !restore_peer_ || candidate == nullptr || state_.pending) {
    discovery_status_ = !restore_peer_ ? "Refused: restore_peer is disabled in YAML" : state_.pending ?
        "Refused: a duration command is pending" : "Refused: need active discovery, selected connected candidate and fresh STATE";
    publish_due_ = true;
    return false;
  }
  const auto address = candidate->address;
  const auto conn = candidate->conn;
  PeerStorage storage;
  if (!persist_peer(storage, address)) {
    ESP_LOGE(TAG, "controller_save_failed error=%s; runtime_controller_unchanged; no_storage_cleanup",
             storage.error() == ESP_OK ? "readback mismatch" : esp_err_to_name(storage.error()));
    discovery_status_ = "Storage error; controller unchanged; check logs before reboot";
    publish_due_ = true;
    return false;
  }
  saved_peer_ = saved_peer_record(address);
  if (address != peer_address_ || target_conn_ != conn) {
    if (target_conn_ >= 0 && target_conn_ != conn)
      esp_ble_gatts_close(server_->get_gatts_if(), static_cast<uint16_t>(target_conn_));
    peer_address_ = address;
    target_conn_ = conn;
    cccd_ = 0;
    connections_++;
    state_ = protocol::State{};  // Do not carry another controller's history.
    state_.connect();
    estimate_.reset();
    set_command_status_("Controleur confirme; attente etat frais; aucune commande envoyee");
  }
  discovery_.stop();
  discovery_status_ = "Controller saved; no duration sent";
  publish_due_ = true;
  ESP_LOGI(TAG, "controller_confirmed peer=%012llX; saved; no_duration_sent", static_cast<unsigned long long>(peer_address_));
  return true;
}
void VenmarHub::publish_discovery_() {
  const bool observing = discovery_.active(last_publish_ms_);
  if (discovery_active_sensor_ != nullptr) discovery_active_sensor_->publish_state(observing);
  publish_text(controller_address_sensor_, address_label(peer_address_));
  publish_text(discovery_status_sensor_, discovery_status_);
  if (candidate_select_ != nullptr && (!candidate_select_->has_state() ||
      candidate_select_->active_index().value() != discovery_.selected()))
    candidate_select_->publish_state(discovery_.selected());
  std::string candidates;
  if (observing) {
    size_t index = 0;
    for (const auto &candidate : discovery_.candidates()) {
      index++;
      if (candidate.address == 0) continue;
      if (!candidates.empty()) candidates += "; ";
      candidates += std::to_string(index) + ": " + address_label(candidate.address) + " (";
      candidates += candidate.conn < 0 ? "disconnected" : !candidate.verified ? "waiting STATE" :
          static_cast<uint32_t>(last_publish_ms_ - candidate.state_ms) > Discovery::FRESH_MS ? "stale STATE" :
          "STATE " + label(candidate.minutes);
      candidates += ")";
    }
  }
  publish_text(discovery_candidates_sensor_, candidates.empty() ? "None" : candidates);
}
void VenmarHub::set_command_status_(const std::string &status) {
  command_status_ = status;
  publish_due_ = true;
}
void VenmarHub::set_enabled(bool enabled) {
  enabled_ = enabled;
  if (!enabled) {
    discovery_.stop();
    discovery_status_ = "Stopped: link disabled";
    active_ = false;
    server_->set_advertising_required(false);
    ble_->advertising_stop();
    if (target_conn_ >= 0) {
      const auto result = esp_ble_gatts_close(server_->get_gatts_if(), static_cast<uint16_t>(target_conn_));
      ESP_LOGI(TAG, "pause_close_target_only conn=%d status=%d", static_cast<int>(target_conn_), result);
    }
    state_.disconnect();
    estimate_.reset();
    set_command_status_("Liaison en pause; aucune commande envoyee");
  }
  publish_due_ = true;
}
bool VenmarHub::request_duration(int minutes) {
  if (!enabled_ || !active_ || !server_->is_running() || target_conn_ < 0 || ffe4_handle_ == 0xFFFF) {
    set_command_status_("Refusee: liaison indisponible; aucune commande en attente");
    ESP_LOGW(TAG, "request_blocked value=%d; unavailable", minutes);
    return false;
  }
  const auto decision = state_.request(minutes, millis());
  if (decision != protocol::Request::ACCEPTED) {
    set_command_status_(decision == protocol::Request::BUSY ? "Refusee: une demande attend son retour" :
                        decision == protocol::Request::COOLDOWN ? "Refusee: attendre 5 s entre commandes" :
                        "Refusee: valeur ou liaison invalide");
    ESP_LOGW(TAG, "request_blocked value=%d decision=%d", minutes, static_cast<int>(decision));
    return false;
  }
  auto frame = protocol::duration_frame(minutes);
  estimate_.request(millis());
  // This direct transport is experimentally verified on the tested firmware.
  // It does not fabricate a CCCD subscription or replace any native callback.
  const auto result = esp_ble_gatts_send_indicate(server_->get_gatts_if(), static_cast<uint16_t>(target_conn_),
                                                 ffe4_handle_, frame.size(), frame.data(), false);
  ESP_LOGI(TAG, "command_sent value=%d conn=%d api=%d; awaiting_matching_state; no_retry", minutes,
           static_cast<int>(target_conn_), result);
  if (result != ESP_OK) {
    state_.transport_error();
    set_command_status_("Echec transport API " + std::to_string(result) + "; aucun nouvel envoi");
    return false;
  }
  set_command_status_("Demande " + label(minutes) + ": attente du retour");
  return true;
}
void VenmarHub::receive_(const uint8_t *data, size_t size) {
  static const char HEX[] = "0123456789ABCDEF";
  std::string hex;
  hex.reserve(size * 2);
  for (size_t i = 0; i < size; i++) {
    hex.push_back(HEX[data[i] >> 4]);
    hex.push_back(HEX[data[i] & 15]);
  }
  publish_text(raw_packet_sensor_, hex);
  const auto packet = protocol::decode(data, size);
  if (packet.kind == protocol::Kind::INVALID) {
    invalid_frames_++;
    ESP_LOGW(TAG, "invalid_packet ignored size=%u", static_cast<unsigned>(size));
  } else if (packet.kind == protocol::Kind::STATE) {
    const auto old_outcome = state_.outcome;
    const bool matched = state_.receive_state(packet.minutes, millis());
    estimate_.observe(packet.minutes, millis(), matched);
    ESP_LOGI(TAG, "received_state value=%d matched_pending=%u; selected_duration_not_countdown", packet.minutes, matched);
    if (matched) set_command_status_("Retour conforme: " + label(packet.minutes));
    else if (old_outcome == protocol::Outcome::PENDING && state_.outcome == protocol::Outcome::TIMEOUT)
      set_command_status_("Sans retour conforme dans les 60 s; etat tardif recu");
  } else if (packet.kind == protocol::Kind::RESPONSE_41) {
    ESP_LOGI(TAG, "response41_received; not_used_as_state_confirmation");
  } else {
    ESP_LOGD(TAG, "other_valid_packet size=%u; meaning_unknown", static_cast<unsigned>(size));
  }
  publish_due_ = true;
}
void VenmarHub::publish_() {
  last_publish_ms_ = millis();
  publish_due_ = false;
  const bool connected = enabled_ && state_.connected;
  const bool synchronized = connected && state_.known;
  if (connected_sensor_) connected_sensor_->publish_state(connected);
  if (synchronized_sensor_) synchronized_sensor_->publish_state(synchronized);
  if (recent_state_sensor_) recent_state_sensor_->publish_state(connected && state_.recent(last_publish_ms_));
  publish_number(selected_minutes_sensor_, synchronized ? static_cast<float>(state_.minutes) : NAN);
  const int remaining = estimate_.remaining_minutes(last_publish_ms_);
  publish_number(remaining_minutes_sensor_, synchronized && remaining >= 0 ? static_cast<float>(remaining) : NAN);
  const auto estimate_status = estimate_.status(last_publish_ms_);
  publish_text(estimate_status_sensor_, !connected ? "Hors liaison" :
      !synchronized ? "Attente etat" :
      estimate_status == protocol::Estimate::Status::OFF ? "OFF confirme" :
      estimate_status == protocol::Estimate::Status::HA_START ? "Estime depuis commande HA confirmee" :
      estimate_status == protocol::Estimate::Status::EXTERNAL_CHANGE ? "Estime depuis changement recu" :
      estimate_status == protocol::Estimate::Status::EXPIRED ? "Echeance estimee atteinte; attente etat" :
      "Depart inconnu; attente nouveau cycle");
  publish_number(state_age_sensor_, state_.have_last ? static_cast<uint32_t>(last_publish_ms_ - state_.last_state_ms) / 1000.0f : NAN);
  publish_number(invalid_frames_sensor_, invalid_frames_);
  publish_number(connections_sensor_, connections_);
  publish_text(state_sensor_, !enabled_ ? "Pause" : !connected ? "Hors liaison" :
               !synchronized ? "Inconnu" : label(state_.minutes));
  publish_text(last_state_sensor_, state_.have_last ? label(state_.last_minutes) : "Inconnu");
  publish_text(command_status_sensor_, command_status_);
  publish_discovery_();
}
void VenmarHub::ble_before_disabled_event_handler() {
  discovery_.disconnect_all();
  discovery_status_ = "Stopped: Bluetooth unavailable";
  active_ = false;
  target_conn_ = -1;
  state_.disconnect();
  estimate_.reset();
  ffe4_handle_ = ffe9_handle_ = ffe4_service_ = cccd_handle_ = 0xFFFF;
  cccd_ = 0;
  set_command_status_("Bluetooth indisponible; aucune commande conservee");
}
void VenmarHub::gatts_event_handler(esp_gatts_cb_event_t event, esp_gatt_if_t gatts_if,
                                  esp_ble_gatts_cb_param_t *param) {
  switch (event) {
    case ESP_GATTS_ADD_CHAR_EVT: {
      if (param->add_char.status != ESP_GATT_OK) break;
      const auto uuid = esp32_ble::ESPBTUUID::from_uuid(param->add_char.char_uuid);
      if (uuid == esp32_ble::ESPBTUUID::from_uint16(0xFFE4)) {
        ffe4_handle_ = param->add_char.attr_handle;
        ffe4_service_ = param->add_char.service_handle;
      } else if (uuid == esp32_ble::ESPBTUUID::from_uint16(0xFFE9)) ffe9_handle_ = param->add_char.attr_handle;
      break;
    }
    case ESP_GATTS_ADD_CHAR_DESCR_EVT:
      if (param->add_char_descr.status == ESP_GATT_OK && param->add_char_descr.service_handle == ffe4_service_ &&
          esp32_ble::ESPBTUUID::from_uuid(param->add_char_descr.descr_uuid) == esp32_ble::ESPBTUUID::from_uint16(0x2902))
        cccd_handle_ = param->add_char_descr.attr_handle;
      break;
    case ESP_GATTS_CONNECT_EVT:
      if (param->connect.link_role == 1 &&
          !discovery_.connect(esp32_ble::ble_addr_to_uint64(param->connect.remote_bda), param->connect.conn_id)) {
        discovery_status_ = "Candidate table full; restart discovery after clients disconnect";
      }
      if (param->connect.link_role == 1 && !is_peer_(param->connect.remote_bda)) {
        ESP_LOGI(TAG, "unconfigured_peer=0x%012llX; commands blocked; verify locally before confirming",
                 static_cast<unsigned long long>(esp32_ble::ble_addr_to_uint64(param->connect.remote_bda)));
      }
      if (param->connect.link_role != 1 || !is_peer_(param->connect.remote_bda)) break;
      if (!enabled_) {
        esp_ble_gatts_close(gatts_if, param->connect.conn_id);
        break;
      }
      target_conn_ = param->connect.conn_id;
      cccd_ = 0;
      connections_++;
      state_.connect();
      estimate_.reset();
      publish_due_ = true;
      ESP_LOGI(TAG, "target_connected conn=%d; waiting_for_fresh_state; no_duration_sent", static_cast<int>(target_conn_));
      break;
    case ESP_GATTS_DISCONNECT_EVT:
      discovery_.disconnect(esp32_ble::ble_addr_to_uint64(param->disconnect.remote_bda), param->disconnect.conn_id);
      // Proxy client disconnects must not invalidate the Venmar state.
      if (target_conn_ != param->disconnect.conn_id || !is_peer_(param->disconnect.remote_bda)) break;
      ESP_LOGW(TAG, "target_disconnected conn=%d reason=0x%X; state_invalidated; no_retry",
               static_cast<int>(target_conn_), param->disconnect.reason);
      target_conn_ = -1;
      cccd_ = 0;
      state_.disconnect();
      estimate_.reset();
      set_command_status_("Liaison perdue; aucune commande conservee");
      break;
    case ESP_GATTS_WRITE_EVT: {
      const auto &write = param->write;
      if (enabled_ && write.handle == ffe9_handle_ && write.offset == 0 && !write.is_prep)
        discovery_.observe(esp32_ble::ble_addr_to_uint64(write.bda), write.conn_id, write.value, write.len, millis());
      if (!enabled_ || target_conn_ != write.conn_id || !is_peer_(write.bda)) break;
      if (write.handle == cccd_handle_ && write.len == 2 && write.offset == 0 && !write.is_prep)
        cccd_ = static_cast<uint16_t>(write.value[0]) | (static_cast<uint16_t>(write.value[1]) << 8);
      if (write.handle == ffe9_handle_ && write.offset == 0 && !write.is_prep) receive_(write.value, write.len);
      // ATT/security/CCCD responses remain owned by the native ESPHome server.
      break;
    }
    case ESP_GATTS_CONF_EVT:
      if (target_conn_ == param->conf.conn_id && param->conf.status != ESP_GATT_OK && state_.pending) {
        state_.transport_error();
        set_command_status_("Echec de la pile BLE; aucun nouvel envoi");
      }
      break;
    default:
      break;
  }
}
void VenmarHub::gap_event_handler(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t *param) {
  if (event == ESP_GAP_BLE_AUTH_CMPL_EVT && is_peer_(param->ble_security.auth_cmpl.bd_addr)) {
    ESP_LOGI(TAG, "target_auth success=%u; native_security_unchanged", param->ble_security.auth_cmpl.success);
  }
}
}  // namespace esphome::venmar
