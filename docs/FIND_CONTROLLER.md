# Add the ESP32 bridge to Venmar, then confirm it in Home Assistant

[Français](FIND_CONTROLLER.fr.md) · [Installation](INSTALL.md) · [Home](../README.md)

**The sequence is: allow pairing in HA → press the new Override's + on Venmar → confirm the controller in HA.** The bridge learns the controller's BLE address itself; normally there is no address to find, copy or compile.

The **bridge** is the ESP32 running this component. The **main controller** is the Venmar wall touchscreen. The ESP32 presents itself as another 20/40/60 auxiliary; the main controller discovers it and connects to it.

## Why do I see Candidate 1, 2, 3 and 4?

**These are four fixed menu slots, not four detected devices.** They appear even when empty. Displaying them does not create BLE connections.

Two similarly named entities serve different purposes:

| Entity | What it shows |
| --- | --- |
| **Venmar discovery candidate**, under Configuration | Fixed None / Candidate 1 / Candidate 2 / Candidate 3 / Candidate 4 selection menu |
| **Venmar discovery candidates**, under Diagnostic | Clients actually observed during discovery, with their slot and state evidence |

Normally only one candidate is expected: **the main wall controller connecting to the bridge**. Official remotes are paired to Venmar; they do not each become a candidate in this menu.

If diagnostics show only `1: ... (STATE 20 min)`, choose **Candidate 1**. Do not choose Candidate 4 because Venmar calls the bridge Override 4: those numbers refer to different things.

**None only means there is no selection awaiting confirmation.** It is restored after successful confirmation; the saved controller remains visible in **Venmar controller address** and continues to be used.

## Why are there two preparation buttons?

With **Venmar link enabled** on, the ESP32 automatically advertises when listening for a connection.

| HA button | Purpose |
| --- | --- |
| **Venmar allow pairing 3 minutes** | Permit the main controller to pair this new auxiliary for three minutes |
| **Venmar start discovery 3 minutes** | Observe the connecting client so its address can be explicitly saved |

**Starting discovery does not enable new pairing.** Open both windows for a first installation, then use the + on the Venmar screen.

## First installation

Prepare and flash [the ESPHome example](../examples/venmar-esp32.yaml), then add its device to HA as described in [installation](INSTALL.md). Open **Settings → Devices & services → ESPHome → your bridge**.

### 1. In Home Assistant: allow the addition

Check **Venmar link enabled** is on. Press **Venmar start discovery 3 minutes**, then **Venmar allow pairing 3 minutes**.

If the pairing button is missing, enable its entity on the device page; it is disabled by default. No physical ESP32 button or long press on an official remote is required.

### 2. On the Venmar screen: add the new auxiliary

Open **Settings → Installation → Wireless connection**, depending on the controller's labels.

Wait for the full list; **30 seconds or more** was observed. Find the **new Override entry** with a **+**. Its number depends on the existing auxiliaries; it is not always Override 4.

Press **that new entry's + once**, then wait. Preserve the original remotes and their associations. Return to the home screen and allow **one to two minutes, sometimes longer**, for the connection.

The checkmark concerns pairing on the Venmar side. The bridge still needs controller confirmation in HA.

### 3. In Home Assistant: check the observed candidate

Read **Venmar discovery candidates**. For example:

```text
1: 0x020000000002 (STATE 20 min)
```

This address is fictitious. **The 1 means Candidate 1 in HA; it is unrelated to the Override number on Venmar.** There is no address to copy.

Correlate the candidate with your deliberate addition on the main controller. Wait for **STATE OFF**, **STATE 20 min**, **STATE 40 min** or **STATE 60 min**, meaning a valid Venmar state was received.

If it stays at **waiting STATE**, use [the explanation below](#if-the-candidate-stays-at-waiting-state). If discovery expires, restart only **Venmar start discovery 3 minutes** in HA to observe the existing connection; do not repeat the + addition just for that.

### 4. In Home Assistant: save the controller

Choose the matching slot, for example **Candidate 1**, in **Venmar discovery candidate**, then press **Venmar confirm controller**.

Expected **Venmar discovery status**:

```text
Controller saved; no duration sent
```

**Setup is complete: the controller is saved.** Selection returns to **None** and discovery closes. Returning to None is normal; it does not forget the saved controller.

Its address remains visible in **Venmar controller address** and survives reboot/OTA without erasing flash. No rebuild is needed for this selection.

To validate control, wait for **Venmar connection** on, request one duration once, and await its matching return and **Venmar synchronized** on. See [installation validation](INSTALL.md#3-validate-before-enabling-automations). A newly selected peer needs another fresh state before synchronization; confirming the current peer preserves its live state.

## If the candidate stays at waiting STATE

This means **connected, but no valid Venmar state received during this discovery window**. The bridge will not save it yet.

If you have an **already paired official remote**, one short press can provoke a state change to observe in HA. This really changes the ventilation duration. Wait for STATE before confirming; do not long-press for pairing.

On an installation whose controller is **already configured and usable by the bridge**, an HA duration request can also provide this return. However, **HA duration buttons cannot bootstrap a new bridge with no configured controller**: those requests are still refused.

If no state arrives, or no official auxiliary is available to provoke a change, the fully guided flow may remain blocked here. Blank-board setup has not been independently reproduced. The optional manual address configuration below remains available for a locally verified address; never choose an arbitrary nearby client.

## If the bridge is already paired and working

**Do not repeat the + or pairing.** The saved address is reused at startup.

To observe or reconfirm the current controller, start discovery, await a new valid state, select its slot and confirm. The current controller continues to be used during observation.

## Understand the indicators

| Indicator | Meaning / action |
| --- | --- |
| **Venmar discovery active = On** | Three-minute observation window is open |
| **None** in candidate list | No visible candidate in the current window |
| **waiting STATE** | Connected; wait for a valid state received during this window |
| **STATE OFF / 20 / 40 / 60 min** | State received; confirmation possible while connected and recent |
| **stale STATE** | State too old; await another return |
| **disconnected** | Await reconnection and another valid state |
| **Controller saved; no duration sent** | Saved; confirmation sent no duration |
| **Storage error** | Save refused; current controller retained |

**Venmar stop discovery** closes observation without forgetting the controller. Expiry does the same. A separately opened pairing window closes on its own three-minute timer.

## Confirmation details

Confirmation requires an active window, an explicitly selected connected slot, and a checksum-valid OFF/20/40/60 STATE received on FFE9 during this window and no more than 120 seconds ago. Invalid packets, response 41 and unrelated connections cannot qualify a candidate. Confirmation is also refused while a duration command is pending or persistent selection is disabled.

Four slots are available and never silently reassigned during a window. Restart discovery if the table fills. Protocol evidence is not manufacturer authentication. Stop/expiry keeps the previous controller and stored address. A confirmed replacement is saved before activation; a storage error retains the runtime controller and reports failure. Discovery never erases BLE bonds or sends/queues/replays a duration.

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
