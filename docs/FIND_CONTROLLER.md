# Find and save the main controller from Home Assistant

[Français](FIND_CONTROLLER.fr.md) · [Installation](INSTALL.md) · [Home](../README.md)

Experimental feature introduced in **0.2.0**, with compact storage in **0.2.1**. A new installation no longer needs a controller address compiled into its firmware. The ESP32 observes **incoming GATT clients**, exposes candidates in HA, and saves only the candidate you explicitly confirm. It does not scan nearby advertisers, make outbound connections, or send duration commands.

The address belongs to the **main wall controller**, not the ESP32 Wi-Fi/BLE interface or an official remote. A phone scan does not necessarily identify it: the controller connects as a BLE client.

## Guided discovery

Open **Settings → Devices & services → ESPHome → your bridge** in HA.

| Entity | Purpose |
| --- | --- |
| Venmar start discovery 3 minutes | Open observation; does not enable new pairing |
| Venmar discovery active | Show whether the window is open |
| Venmar discovery candidates | Numbered slots, local addresses and state evidence |
| Venmar discovery candidate | Choose None or Candidate 1–4; choosing alone changes nothing |
| Venmar confirm controller | Save the selected, connected candidate after valid state evidence |
| Venmar controller address | Controller currently trusted for commands |
| Venmar discovery status | Observation, refusal, expiry or save result |
| Venmar stop discovery | End observation and clear selection; keep the current controller |

1. Press **Venmar start discovery 3 minutes**. Existing installations keep their controller and connection. An already connected client appears without disconnecting it, but a new state must arrive during this window.
2. For a **new, unpaired bridge only**, enable the disabled-by-default **Venmar allow pairing 3 minutes** entity and press it once. On the main controller open Wireless connection, wait for the list, then touch the **new** Override entry's **+ once**. Keep the existing official associations untouched. Discovery and permission for new pairing are separate windows; restart discovery if the menu takes too long.
3. Return the wall controller to its home screen and allow one to two minutes or more. In HA, wait for a candidate showing **STATE OFF**, **STATE 20 min**, **STATE 40 min** or **STATE 60 min**. `waiting STATE`, `stale STATE` and `disconnected` cannot be confirmed. A wall-menu checkmark alone is insufficient.
4. Correlate the candidate with your deliberate action on the main controller. Choose its numbered slot in **Venmar discovery candidate**, then press **Venmar confirm controller** once. Never choose a device only because it is nearby. Protocol evidence is not manufacturer authentication.
5. Check **Controller saved; no duration sent** and **Venmar controller address**. The window closes and selection returns to None. No rebuild or reboot is required. A newly selected peer waits for another fresh state before synchronization; confirming the current peer keeps its live state.
6. Validate connection, synchronization and one duration's matching return according to [installation](INSTALL.md#3-validate-before-enabling-automations).

Confirmation requires an active window, an explicitly selected connected slot, and a checksum-valid OFF/20/40/60 STATE received on FFE9 during this window and no more than 120 seconds ago. Invalid packets, response 41 and unrelated connections cannot qualify a candidate. Confirmation is also refused while a duration command is pending or persistent selection is disabled.

Four slots are available and never silently reassigned during a window. Restart discovery if the table fills. Stop/expiry keeps the previous controller and stored address. A confirmed replacement is saved before activation; a storage error retains the runtime controller and reports failure. Discovery never erases BLE bonds, restores a candidate selection after reboot, or queues/replays a duration.

## Persistence and manual fallback

A confirmed address is saved in NVS on the **same ESP32**, survives reboot/OTA without flash erase, and takes precedence over `venmar_peer_address`. Version 0.2.1 uses a compact uint64 record and also reads the earlier 0.2.0 ESPHome preference. Existing YAML-only installations continue to work; YAML addresses are not automatically saved as confirmations.

If the address is already known, the optional manual fallback remains available:

```yaml
substitutions:
  venmar_peer_address: "0x020000000002" # fictitious: replace locally
```

Use twelve hex digits after `0x`, without colons. The default `0x0` means unconfigured. To deliberately pin the YAML fallback and ignore a stored choice, add:

```yaml
venmar:
  restore_peer: false
```

This refuses guided confirmation while preserving the saved record and bonds. Restore `true` to use the saved choice again. Do not erase all preferences or official associations.

## Troubleshooting and evidence limits

Verify power, **Venmar link enabled**, and allow time for the wall controller to reconnect. Existing bonds normally need no new + action. New bridges need the separate short pairing window. Preserve FFE0 and the FFE9/FFE4 ordering. See the [upstream reconnect limitation](COMPATIBILITY.md#known-issues); discovery does not fix it.

Local INFO logs remain available in **ESPHome Device Builder → your bridge → Logs** or `esphome logs your-bridge.yaml`. Unknown clients are logged as `unconfigured_peer=0x...; commands blocked`. Actual addresses and unredacted discovery entities should stay private.

If confirmation reports **Storage error**, inspect the native error locally. `ESP_ERR_NVS_NOT_ENOUGH_SPACE` means the save could not fit; it does not mean the controller was changed. The bridge does not clear unrelated data to make room. Preserve the current working YAML address and bonds while investigating. The compact record reduces storage overhead but cannot guarantee success in an exhausted NVS partition. See [Espressif's NVS documentation](https://docs.espressif.com/projects/esp-idf/en/v5.5.6/esp32/api-reference/storage/nvs_flash.html).

On the original, already paired installation, discovery, explicit saving/readback and restoration after OTA/reboot were observed. The address was removed from YAML before that OTA, so restoration used the saved record. The blank-board workflow, another installation and extended reconnect reliability still need reproduction; see [compatibility](COMPATIBILITY.md).
