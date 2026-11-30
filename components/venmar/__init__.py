"""Experimental Venmar auxiliary bridge, ESPHome 2026.11.1 / ESP-IDF.

The ESP32 is the GATT server; the Venmar main controller connects to it.
No duration command is sent at boot, reconnect, or on a received state.
"""

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import binary_sensor, esp32_ble, esp32_ble_server, select, sensor, text_sensor
from esphome.const import CONF_ID

DEPENDENCIES = ["esp32_ble", "esp32_ble_server"]
AUTO_LOAD = ["binary_sensor", "select", "sensor", "text_sensor"]
CODEOWNERS = []
venmar_ns = cg.esphome_ns.namespace("venmar")
VenmarHub = venmar_ns.class_("VenmarHub", cg.Component)
VenmarCandidateSelect = venmar_ns.class_("VenmarCandidateSelect", select.Select)

BINARY = {"connected": "connectivity", "synchronized": None, "recent_state": None, "discovery_active": None}
NUMERIC = {
    "selected_minutes": {"unit_of_measurement": "min", "accuracy_decimals": 0},
    "remaining_minutes": {"unit_of_measurement": "min", "accuracy_decimals": 0, "device_class": "duration"},
    "state_age": {"unit_of_measurement": "s", "accuracy_decimals": 0, "device_class": "duration"},
    "invalid_frames": {"accuracy_decimals": 0},
    "connections": {"accuracy_decimals": 0},
}
TEXT = ("state", "last_state", "command_status", "raw_packet", "estimate_status",
        "controller_address", "discovery_candidates", "discovery_status")


def peer_address(value):
    value = cv.hex_uint64_t(value)
    if value >= 0xFFFFFFFFFFFF:
        raise cv.Invalid("peer_address must be a 48-bit BLE address, or 0 for guided discovery")
    return value

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(VenmarHub),
        cv.Required("ble_id"): cv.use_id(esp32_ble.ESP32BLE),
        cv.Required("server_id"): cv.use_id(esp32_ble_server.BLEServer),
        cv.Optional("peer_address", default=0): peer_address,
        cv.Optional("restore_peer", default=True): cv.boolean,
        cv.Optional("candidate"): select.select_schema(VenmarCandidateSelect, entity_category="config"),
        **{
            cv.Optional(key): binary_sensor.binary_sensor_schema(**({"device_class": value} if value else {}))
            for key, value in BINARY.items()
        },
        **{cv.Optional(key): sensor.sensor_schema(**options) for key, options in NUMERIC.items()},
        **{cv.Optional(key): text_sensor.text_sensor_schema() for key in TEXT},
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    ble = await cg.get_variable(config["ble_id"])
    server = await cg.get_variable(config["server_id"])
    cg.add(var.set_ble(ble))
    cg.add(var.set_server(server))
    cg.add(var.set_peer_address(config["peer_address"]))
    cg.add(var.set_restore_peer(config["restore_peer"]))
    if "candidate" in config:
        entity = await select.new_select(config["candidate"], options=["None", "Candidate 1", "Candidate 2", "Candidate 3", "Candidate 4"])
        cg.add(entity.set_parent(var))
        cg.add(var.set_candidate_select(entity))
    # Registration reserves ESPHome callback slots; never replace native callbacks.
    esp32_ble.register_gatts_event_handler(ble, var)
    esp32_ble.register_gap_event_handler(ble, var)
    esp32_ble.register_ble_status_event_handler(ble, var)
    for key in BINARY:
        if key in config:
            entity = await binary_sensor.new_binary_sensor(config[key])
            cg.add(getattr(var, f"set_{key}_sensor")(entity))
    for key in NUMERIC:
        if key in config:
            entity = await sensor.new_sensor(config[key])
            cg.add(getattr(var, f"set_{key}_sensor")(entity))
    for key in TEXT:
        if key in config:
            entity = await text_sensor.new_text_sensor(config[key])
            cg.add(getattr(var, f"set_{key}_sensor")(entity))
