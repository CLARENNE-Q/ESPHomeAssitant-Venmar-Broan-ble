# Installation and pairing — experimental

[Français](INSTALL.fr.md) · [Home](../README.md)

## Requirements

- Existing compatible main controller supporting the wireless 20/40/60 auxiliary family. Exact installation references are still being collected; check [compatibility](COMPATIBILITY.md).
- BLE-capable original ESP32 board (`esp32dev` baseline), USB power and cable, Wi-Fi and Home Assistant with ESPHome.
- ESPHome 2026.11.1 / ESP-IDF for the first reproduction. A dedicated ESP32 is the simplest baseline; proxy coexistence is not the initial setup target.

No opening, soldering, UART adapter, RS-485 adapter, replacement wall controller or SwitchBot is required. Do not alter the original remotes' associations.

## 1. Prepare a local configuration

Copy [examples/venmar-esp32.yaml](../examples/venmar-esp32.yaml) into your ESPHome configuration directory. Copy [the secrets example](../examples/secrets.yaml.example) to `secrets.yaml` in that same directory. Replace **all** values with your own; generate a fresh 32-byte base64 API encryption key locally or through ESPHome's setup flow.

The example retrieves this repository's package and external component from `main`. For a reproducible deployment, set both `ref` values to the same reviewed commit SHA. Avoid updating a working device blindly when the experimental component changes.

The main controller's **BLE** address is required; it is not the ESP32 Wi-Fi address, the ESP32 BLE address or an official remote's address. The included `0x020000000001` is only an illustrative placeholder. With it, real controller traffic will be ignored and commands refused.

If the controller address is already known, put its twelve hexadecimal digits after `0x` in `venmar_peer_address`, without colons. Otherwise use the provisional discovery procedure below. No automatic trust or peer selection is performed.

Validate and compile using ESPHome, then install by USB on the **new bridge board**. Do not flash another working home device. Build regressions are included in the production headers; see [contribution checks](../CONTRIBUTING.md).

## 2. Discover and pair the new auxiliary

This initial setup flow has not yet been reproduced independently from a completely unpaired board. Expect several minutes and use the logs to distinguish discovery, pairing and synchronization.

1. Put the bridge near the main controller for the first setup and add its ESPHome device to HA. Open its ESPHome logs locally.
2. In the HA device page, enable the disabled-by-default **Venmar allow pairing 3 minutes** entity, then press that button once. New pairing is permitted for three minutes; it closes automatically. It does not send a boost command.
3. On the main wall controller, open Settings → Installation → Wireless connection (wording varies). Wait for the complete list; this took around 30 seconds or longer in the observed installation.
4. Identify the **new** Override entry. Do not choose an existing remote. Touch its **+ once**, then wait rather than repeatedly pressing. Do not touch the removal × controls.
5. Return to the home screen and allow at least one to two minutes for reconnection. A spinning icon or a temporarily returning + alone is not conclusive. Later reopen the wireless list to check the new entry and verify the existing entries remain paired.

No long press on an official remote is needed: the ESP32 pairing button opens the emulator's window. Keep official remotes at rest while identifying the new entry.

### If the controller address is not configured yet

Follow the illustrated-log walkthrough in [Find the main controller's BLE address](FIND_CONTROLLER.md). It shows where to open logs, the exact message to look for, how to verify the candidate, and how to configure it.

The component logs an `unconfigured_peer=0x...; ignored` message when an unrecognized BLE client connects. A nearby device can also be a candidate: **do not trust the first address automatically**. Correlate the connection with the explicit + action on your main controller, repeat observation if ambiguous, and keep addresses private.

Put the locally verified controller address in `venmar_peer_address`, rebuild and update the same bridge without erasing its flash. Keep its BLE identity and service order unchanged so that its stored association can be reused. A fresh valid received state is required before HA reports synchronization.

This diagnostic logging is the only implementation addition made while packaging the previously tested prototype. It does not enable control of an unconfigured peer. The complete discovery-to-first-command flow still needs field reproduction.

## 3. Validate before enabling automations

Check **Venmar connection** and **Venmar synchronized** are both on. Press one duration button once, wait for a matching **command result**, then inspect the physical wall display. Responses in the prototype typically took 10–20 seconds; a camera stream can add further delay.

Test 20, 40, 60 and cancel separately. Keep at least five seconds between accepted commands and wait for the previous result first. A transport API success is not proof of a changed ventilation state. There is a 60-second confirmation timeout and no automatic retry.

Next use one official remote and verify HA follows an identifiable state change. Test a bridge reboot and a reconnect without deleting the existing remote associations. See the [upstream bonding issue](COMPATIBILITY.md#known-issues) before interpreting a failed reconnect.

## 4. Add the dashboard and presence automation

See [examples/README.md](../examples/README.md). Replace example entity IDs with your actual IDs. Keep the bridge and ventilator powered; OFF cancels auxiliary boost, not mains power. Do not leave an older SwitchBot automation controlling the same request unintentionally.

## Troubleshooting and rollback

- Missing Override: verify the pairing window is still open, service UUID FFE0 is advertised, BLE is active, and allow the wall menu to finish its search.
- Connected but not synchronized: check the configured peer address and await a valid state. Do not turn cached history into a current state.
- Paired entry returns to +: inspect logs and the upstream limitation; do not erase the three original associations.
- Request refused: link unavailable, an earlier request pending, or the five-second spacing guard may apply. No offline request will be replayed later.
- To stop experimenting, disable **Venmar link enabled**. Restore the bridge's previous firmware if needed while preserving its flash/bond data. Removal of the bridge's own wall-menu entry is optional; do not remove other controls.

Public logs and screenshots must have addresses, network credentials, device identifiers and household details removed. The pairing list checkmark shows association; fresh command feedback is the functional check.
