# Venmar / Broan-NuTone BLE — ESPHome & Home Assistant

[English](README.md) · [Français](README.fr.md) · [Installation](docs/INSTALL.md) · [Protocol](docs/PROTOCOL.md)

**Local wireless OFF/20/40/60-minute auxiliary control using an ESP32. Keep the main wall controller and existing remotes.**

**Experimental alpha — one installation tested.** This is a community research project, not a universal or manufacturer-supported controller.

## Why use this bridge?

- No connection to ventilation wiring, serial bus or internal electronics.
- One additional BLE-capable ESP32 board, USB power and Wi-Fi; no RS-485 adapter or SwitchBot required.
- Existing main controller and official remotes stay in place. Coexistence with three paired remotes was observed.
- No additional battery-powered button pusher or dedicated remote to sacrifice. Remotes you keep still need their batteries.
- Local control through Home Assistant's native ESPHome integration and BLE; no vendor cloud service in the command path.
- Received auxiliary selection, connection, synchronization, command result and estimated remaining time exposed to HA.

```mermaid
flowchart LR
  HA[Home Assistant] <-->|ESPHome native API| ESP[USB-powered ESP32]
  ESP <-->|BLE auxiliary emulation| MAIN[Existing main wall controller]
  REMOTE[Existing official remotes] <-->|BLE| MAIN
  MAIN <-->|Existing wiring| VENT[HRV / ERV]
```

The **compatible main wall controller is still required**. The ESP32 is a BLE GATT server; the main controller connects as a client. A standard Bluetooth proxy alone does not implement this role. UART wiring used during research is not needed for normal installation.

## Features and limits

| Feature | Status |
| --- | --- |
| Request 20 / 40 / 60 minutes | Matching received state observed for each |
| OFF: cancel auxiliary boost | Matching OFF observed; does not cut mains power |
| Official remote state changes | Observed in HA while the bridge stays connected |
| Estimated remaining time | Rebased on confirmed HA commands or identifiable selection changes |
| Startup / reconnect | No automatic duration command or offline command replay |
| Presence automation | Real presence request confirmed about 12 seconds after sending |
| Exact wall-display countdown, humidity, fan-speed control | Not decoded or implemented |

OFF ends the auxiliary request. The controller then applies its normal mode, such as SMART. It does not necessarily stop all airflow.

An identical repeated state does not restart the estimated countdown. The first nonzero state after a lost connection has an unknown start time. A same-duration official restart may therefore be indistinguishable from a repeated status. See [state semantics](docs/PROTOCOL.md#state-and-estimated-time).

## Get started

1. Check [compatibility and known issues](docs/COMPATIBILITY.md), especially the upstream bonding limitation.
2. Follow the [installation and pairing guide](docs/INSTALL.md) ([français](docs/INSTALL.fr.md)).
3. Copy [the ESPHome example](examples/venmar-esp32.yaml), replace local secrets and configure **your own main controller's BLE address**.
4. Add the device through HA's native ESPHome integration. Adapt the [dashboard](examples/dashboard.yaml) or [presence blueprint](blueprints/presence.yaml).

This is an **ESPHome external component**, not a HACS integration. The baseline is an original ESP32 (`esp32dev`), ESP-IDF and ESPHome **2026.11.1**. Other boards and versions need testing. Follow [validation instructions](CONTRIBUTING.md) before changing versions.

## Documentation

- [Installation / pairing](docs/INSTALL.md) · [Installation / jumelage](docs/INSTALL.fr.md)
- [Protocol and state semantics](docs/PROTOCOL.md) · [Protocole et états](docs/PROTOCOL.fr.md)
- [Compatibility / known issues / observed tests](docs/COMPATIBILITY.md)
- [Home Assistant examples](examples/README.md)
- [Contributing and anonymized reports](CONTRIBUTING.md)
- [Changelog](CHANGELOG.md) · [MIT license](LICENSE)

The first-time setup guide is a research procedure, not yet reproduced by an independent installer. Extended unattended reliability and compatibility with a second installation remain open work. No prebuilt firmware is supplied.

## Related work and naming

[nspitko/broan_erv_uart](https://github.com/nspitko/broan_erv_uart) provides a wired RS-485 approach with a different scope. This project focuses on wireless auxiliary boost control while retaining the main controller.

Venmar Ventilation adopted the name **Broan-NuTone – Venmar** in 2023; Venmar remains a product brand ([manufacturer announcement](https://broan-nutone.com/en-us/home/press/press-releases/venmar-ventilation-is-now-broan-nutone-venmar)). The [VBATHBTW documentation](https://broan-nutone.com/en-ca/accessory/vbathbtw) describes Bluetooth pairing with the VTTOUCHW Advanced Touchscreen controller; this identifies a relevant product family, not verified compatibility with every model.

Independent community project, not affiliated with or endorsed by Venmar or Broan-NuTone. Brand names identify the equipment being studied.
