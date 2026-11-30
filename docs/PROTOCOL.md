# Protocol research and state semantics

[Français](PROTOCOL.fr.md) · [Home](../README.md)

## Roles and GATT profile

The ESP32 emulates an auxiliary BLE **peripheral / GATT server**. The main wall controller connects as a central / GATT client. A configured local controller address filters accepted connection events and writes; it is an address filter, not cryptographic authentication by itself. Native ESPHome manages pairing, bonds, security and ATT responses.

| UUID | ESP32 property | Observed direction |
| --- | --- | --- |
| FFE0 | Advertised service | Discovery |
| FFE9 | Write and write without response | Main controller → auxiliary |
| FFE4 | Notify and indicate | Auxiliary → main controller; prototype uses notifications |
| 2902 | Native CCCD on FFE4 | Subscription observation only |

Preserve characteristic ordering after pairing. The prototype used a direct `esp_ble_gatts_send_indicate(..., false)` call on FFE4 and received matching states, even without an observed CCCD write. This is an empirical workaround tied to the tested implementation, not proof of standard GATT interoperability. The component does not manufacture a subscription or replace native ATT/security callbacks.

## Frames

Hexadecimal bytes; decimal durations 20, 40 and 60 correspond to hex 14, 28 and 3C.

```text
01 10 01 01 LL [payload, LL bytes] CC 04
```

Length is `LL + 7`. The decoder checks the header, exact length, trailer and additive checksum. The sum from byte index 1 through the checksum must be zero modulo 256. Only then are recognized payloads interpreted.

The recognized duration frame has payload `40 01 00 01 MM`. `MM` is 00 / 14 / 28 / 3C for OFF / 20 / 40 / 60. The same frame shape is used for outgoing duration requests and recognized incoming auxiliary state.

| Request | Complete frame |
| --- | --- |
| OFF | `01 10 01 01 05 40 01 00 01 00 A7 04` |
| 20 | `01 10 01 01 05 40 01 00 01 14 93 04` |
| 40 | `01 10 01 01 05 40 01 00 01 28 7F 04` |
| 60 | `01 10 01 01 05 40 01 00 01 3C 6B 04` |

**The production generator in `protocol.h` is authoritative; table values are checked by tests.**

Payload `41 01 00` is recognized as a protocol response, not confirmation of the selected duration. Other valid payloads remain unknown. Observed subtypes 02/03/04 and plausible numeric values have not established humidity, speed or countdown semantics.

## Commands and confirmation

Only 0/20/40/60 are accepted. The component refuses offline commands, a second pending command and commands less than five seconds apart. There is no offline queue, automatic retry, boot command or restored request.

A new matching state within 60 seconds confirms a pending request. An API success or response 41 alone does not. A late matching state can update observed state without confirming an expired request. An official remote acting concurrently can produce the same value, so a matching return is not exclusive proof of command attribution.

Status strings currently emitted by the component include French phrases. The HA examples use the actual protocol-facing strings, not translated UI labels:

- `Demande 60 min: attente du retour`
- `Retour conforme: 60 min`
- `Retour conforme: OFF`

## State and estimated time

- Selected duration is a received discrete value, not remaining minutes.
- Disconnect/pause invalidates live selection and the estimated cycle. Last received selection is historical.
- A new connection needs a fresh valid state before synchronization is true.
- Silence alone does not turn an active cycle OFF. After 120 seconds the freshness diagnostic becomes false while the selection remains known.
- A confirmed HA request anchors its estimate at the accepted send time.
- A changed selection during uninterrupted observation anchors an estimate at first receipt, including official remote changes. Communication delay may overestimate remaining time.
- Repeated identical states do not rebase the estimate. A same-duration official restart can be indistinguishable from a repeat.
- The first nonzero state at startup/reconnect has an unknown start: no full-duration estimate is fabricated.
- Received OFF gives estimated zero. Local estimate expiry without received OFF gives unknown remaining time, not a fabricated OFF state.

## Tests and open research

Production `static_assert` regressions cover valid/corrupt/unknown frames, response 41, request guards, timeout, late state, disconnection, reconnect, freshness, repeated states, estimate resets and `millis()` rollover.

Further research should correlate captures with independently timed physical observations, vary one official setting at a time, and keep unknown fields uninterpreted until evidence is repeatable. Raw household captures and radio identifiers are intentionally excluded from this repository.
