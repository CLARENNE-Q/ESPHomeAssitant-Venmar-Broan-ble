# Find the main controller's BLE address

[Français](FIND_CONTROLLER.fr.md) · [Installation](INSTALL.md) · [Home](../README.md)

The address belongs to the **main wall controller**, not the ESP32 Wi-Fi interface, the ESP32 BLE interface or an official auxiliary remote. In this design the wall controller is the BLE client connecting to the ESP32 server. It may not advertise in a way that a phone scan can identify, so seeing a nearby Bluetooth device is not enough.

## Use the bridge's local connection log

1. Prepare and flash the public ESPHome example on a new bridge board. If you do not already know the controller address, temporarily keep the illustrative `venmar_peer_address: "0x020000000001"`. Actual controller traffic is ignored while that placeholder is configured.
2. Open **ESPHome Device Builder → your bridge → Logs**, or run `esphome logs your-bridge.yaml` against your own configuration. The example's INFO log level is sufficient. An agent with authorized access to these local logs can help interpret them; do not publish the raw address.
3. Open the bridge's three-minute pairing window, then open the main controller's wireless-connection menu as described in [installation](INSTALL.md#2-discover-and-pair-the-new-auxiliary). Wait for the new Override entry and press **its + once**. Keep existing official remotes at rest and do not remove their entries.
4. Watch for a connecting client logged at the same time. For illustration only:

   ```text
   [I][venmar]: unconfigured_peer=0x020000000002; ignored; verify locally before configuring
   ```

   The example value above is fictitious. The twelve digits after `0x` in **your own** correlated log are the candidate controller address. `ignored` is expected before you configure the real peer.
5. Verify the candidate against the deliberate action on the **main controller**. Other nearby clients can connect too. If several addresses appear or timing is ambiguous, collect another controlled connection observation; do not pick the first address or a phone scan result blindly.
6. Put the locally verified value into your configuration, preserving all twelve hex digits:

   ```yaml
   substitutions:
     venmar_peer_address: "0x020000000002" # fictitious example: replace locally
   ```

   Use no colons and no spaces. Do not copy this documentation's address.
7. Validate, rebuild and update the **same bridge** without erasing flash, changing its BLE identity or reordering its GATT characteristics. Wait for the wall controller to reconnect; one to two minutes or more may be needed.
8. Check that **Venmar connection** and **Venmar synchronized** are on and that fresh valid controller states appear. Then test one duration request and its matching return. A checkmark in the wall menu alone does not validate address selection or command delivery.

If no candidate appears, verify the pairing window and advertised service FFE0, let the wall menu finish discovery, and inspect the [known reconnect limitation](COMPATIBILITY.md#known-issues). Do not guess an address or delete the existing official associations.

This procedure uses the public component's ignored-peer diagnostic. The complete fresh-board discovery/association flow still needs independent field reproduction; finding a candidate is an observation, not automatic authentication or proof of compatibility.
