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
- Guided main-controller discovery in HA: observe incoming clients, explicitly confirm a candidate and save its address without recompiling (experimental 0.2.0).

```mermaid
flowchart LR
  HA[Home Assistant] <-->|ESPHome native API| ESP[USB-powered ESP32]
  ESP <-->|BLE auxiliary emulation| MAIN[Existing main wall controller]
  REMOTE[Existing official remotes] <-->|BLE| MAIN
  MAIN <-->|Existing wiring| VENT[HRV / ERV]
```

The **compatible main wall controller is still required**. The ESP32 is a BLE GATT server; the main controller connects as a client. A standard Bluetooth proxy alone does not implement this role. UART wiring used during research is not needed for normal installation.

## Controller references

| Role | Reference | Product name |
| --- | --- | --- |
| Main wall controller | [Venmar 41403](https://broan-nutone.com/en-ca/accessory/41403) | **Venmar Virtuo Air Exchanger Advanced Touchscreen Controller**, also listed as **Venmar Advanced Touchscreen Control** |
| Official wireless auxiliary remote | [Venmar 41401](https://broan-nutone.com/en-ca/accessory/41401) | **Venmar 20-40-60 Minute Deluxe Override Control**, also listed as **20-40-60 Deluxe Wireless Override Control** under Broan-NuTone / Venmar / vanEE HRV & ERV controls |

The ESP32 emulates the wireless auxiliary role represented by the 41401; the main touchscreen controller stays installed. These references help identify the hardware family. See [compatibility and known issues](docs/COMPATIBILITY.md) for the project's validation limits.

### Related products in the same Bluetooth control family

| Brand | Main touchscreen controller | Official wireless auxiliary remote | Bridge testing status |
| --- | --- | --- | --- |
| Venmar | **41403** | **41401** — 20-40-60 Deluxe | Reference installation tested; experimental limits still apply |
| vänEE | [**41303** — Advanced Touchscreen](https://broan-nutone.com/en-ca/accessory/41303) | [**41301** — 20-40-60 Deluxe](https://broan-nutone.com/en-ca/accessory/41301) | **Not tested with this bridge** |
| Broan-NuTone | [**VTTOUCHW** — Advanced Touchscreen](https://broan-nutone.com/en-ca/accessory/vttouchw) | [**VBATHBTW** — 20-40-60 Bluetooth Boost Override](https://broan-nutone.com/en-ca/accessory/vbathbtw) | **Not tested with this bridge** |

Manufacturer documentation places these products in the same touchscreen / Bluetooth auxiliary control family: it lists VTTOUCHW as the replacement for 41303, and VBATHBTW as the replacement for 41301. This makes them candidates for further testing, not confirmed bridge-compatible models. Shared branding or similar functions do not establish an identical BLE protocol. All models outside the reference installation remain untested with this project; compatibility is not claimed for the entire Venmar / Broan-NuTone / vänEE range or for wired 20-40-60 controls.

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

## Home Assistant control card

![Actual Home Assistant Venmar card, cropped to exclude personal dashboard information](docs/images/home-assistant-card.fr.jpg)

Actual HA card with French labels; the screenshot is cropped to the Venmar controls only. No entity IDs, network addresses or surrounding household dashboard are included.

| Card field / control | What it does |
| --- | --- |
| État auxiliaire | Received OFF / 20 / 40 / 60 selection; this is not an optimistic button state |
| Temps restant estimé | Approximate remaining minutes, not the wall controller's exact countdown |
| Repère de l'estimation | Explains whether the estimate comes from a confirmed HA request, an observed change, or an unknown start |
| Connexion BLE | Shows whether the main controller is connected to the ESP32 |
| État synchronisé | Confirms that a valid state has been received on the current connection |
| Dernière commande | Distinguishes a pending request from a matching return or a failure |
| OFF / 20 / 40 / 60 buttons | Cancel auxiliary boost or request the selected duration; OFF keeps mains power and normal controller operation |

Use the [English card YAML](examples/dashboard.yaml) or [French card YAML](examples/dashboard.fr.yaml) and replace the example entity IDs with your own.

## Get started

1. Check [compatibility and known issues](docs/COMPATIBILITY.md), especially the upstream bonding limitation.
2. Follow the [installation and pairing guide](docs/INSTALL.md) ([français](docs/INSTALL.fr.md)).
3. Copy [the ESPHome example](examples/venmar-esp32.yaml), replace local secrets and [discover/confirm your main controller in HA](docs/FIND_CONTROLLER.md). No controller address needs to be compiled into a new bridge.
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

## Vibe-coded, with agentic AI assistance

This is a **vibe-coded project**, developed with agentic AI assistance and hands-on hardware testing. AI-assisted development does not change its experimental status or the evidence limits documented here.

You can also use an agentic AI to help install and configure it: read the guides, adapt ESPHome YAML, identify the controller from local logs, validate/compile, and map the HA entities. Physical pairing on the wall controller still needs someone on site. Review the configuration and keep actual credentials and unredacted household logs private.

Suggested starting request: *“Help me install this experimental bridge. Read its English/French installation guide and known issues first, verify my hardware and ESPHome version, prepare a configuration using local secrets, guide me through identifying the main controller's BLE address, and preserve my existing controller and remotes.”*

**Forks, pull requests and GitHub stars are strongly appreciated!** Compatibility reports, reproducible fixes, and English/French documentation improvements are especially welcome. See [CONTRIBUTING.md](CONTRIBUTING.md).

## Related work and naming

[nspitko/broan_erv_uart](https://github.com/nspitko/broan_erv_uart) provides a wired RS-485 approach with a different scope. This project focuses on wireless auxiliary boost control while retaining the main controller.

Venmar Ventilation adopted the name **Broan-NuTone – Venmar** in 2023; Venmar remains a product brand ([manufacturer announcement](https://broan-nutone.com/en-us/home/press/press-releases/venmar-ventilation-is-now-broan-nutone-venmar)). The [VBATHBTW documentation](https://broan-nutone.com/en-ca/accessory/vbathbtw) describes Bluetooth pairing with the VTTOUCHW Advanced Touchscreen controller; this identifies a relevant product family, not verified compatibility with every model.

Independent community project, not affiliated with or endorsed by Venmar or Broan-NuTone. Brand names identify the equipment being studied.
