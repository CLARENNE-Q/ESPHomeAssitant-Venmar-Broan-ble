# Compatibility, observed tests and known issues

[English README](../README.md) · [README français](../README.fr.md)

## Tested baseline / Référence testée

| Item / Élément | Evidence / Observation |
| --- | --- |
| Ventilation installation | One Venmar installation with an existing touchscreen main controller and three wireless auxiliary remotes / Une installation Venmar avec écran tactile et trois télécommandes auxiliaires |
| Exact main-controller and HRV/ERV model numbers | Not recorded in a verified public hardware inventory yet / Références exactes à confirmer |
| ESP32 | Original dual-core ESP32 revision 3.1, ESPHome board `esp32dev`; exact retail board SKU not confirmed |
| ESPHome | 2026.11.1 |
| Framework | ESP-IDF 5.5.6 |
| Prototype version | 0.1.1 command/state/estimate baseline; public 0.2.1 adds guided discovery, explicit peer confirmation and compact persistence (tested on the same already paired installation) |

The manufacturer's [VBATHBTW page](https://broan-nutone.com/en-ca/accessory/vbathbtw) describes Bluetooth pairing with VTTOUCHW. This is a relevant control family, **not an independently verified model list for this component**. Branding alone does not establish compatibility. Other Venmar, Broan, NuTone or vänEE systems may use different controls or protocols.

La documentation VBATHBTW décrit le jumelage Bluetooth avec VTTOUCHW. Cela situe une famille, **sans constituer une liste de modèles vérifiés pour ce composant**. La seule marque ne prouve pas la compatibilité. Les autres systèmes peuvent employer des protocoles différents.

## Observed tests / Essais observés

Prototype observations, not a guarantee for another installation. Several tests used BLE feedback without simultaneous wall-display confirmation.

| Test | Observation |
| --- | --- |
| 20-minute command | Matching BLE return in about 12.3 s; HA selection 20; wall-camera countdown later 19 min |
| 40-minute command | Matching BLE return in about 11.5 s; HA selection 40 |
| 60-minute command | Matching BLE return in about 10.4 s; HA selection 60 |
| OFF after reconnect | Matching BLE OFF in about 12.3 s; HA 0/OFF |
| Official remote action | HA received a changed selection without an ESP32 duration request |
| Quiet link beyond 120 s | Selection retained; freshness diagnostic became false |
| Request while paused/offline | Refused, not queued or replayed on resume |
| Resume after pause | Reconnected in about 43 s in one test; a fresh state was required |
| Reboot after firmware update | Automatic listening/reconnection observed without re-adding official remotes |
| Corrupt packet | Ignored; invalid-frame counter incremented |
| Estimated time | HA-confirmed start and received selection changes exercised; repeats did not rebase |
| Presence automation | Real occupancy trigger, one 60-minute request, matching return about 12 s after send |

Le cycle complet d'une heure du nouvel automatisme de présence n'était pas encore observé à la rédaction. Les durées mesurées ci-dessus ne sont pas des délais garantis. Une caméra peut afficher l'état avec retard.

## Known issues

1. **Upstream bonding/reconnect limitation.** ESPHome's [BLE Server documentation](https://esphome.io/components/esp32_ble_server/#ble-security) identifies an ESP-IDF 5.5.6 issue affecting repeated bonded reconnections after boot ([upstream issue](https://github.com/espressif/esp-idf/issues/19286)). Its effect on every Venmar exchange here has not been isolated. A successful reconnect test does not prove repeated reconnect reliability. Rebooting the bridge or opening its short pairing window are documented upstream recovery options; this project does not erase bonds or silently reopen pairing.
2. **Pairing is slow.** Menu discovery can take 30 seconds or more, reconnecting more than a minute. A brief + or spinner is not a functional verdict.
3. **Direct notification transport is experimental.** The prototype sent FFE4 notifications through ESP-IDF even when a CCCD subscription was not observed. This is not a general-purpose compliant GATT transport and is not claimed compatible with all clients.
4. **First-time installation still needs independent reproduction.** Guided HA discovery supports observing and explicitly confirming a local candidate, but the whole new-board flow has not been field-verified independently.
5. **Estimated time has ambiguity.** Repeated identical official selections and reconnects can leave the cycle start unknown; see [protocol semantics](PROTOCOL.md#state-and-estimated-time).
6. **No full controller replacement.** Exact countdown, humidity values, speed settings, automatic humidity sensing and full controller modes are outside the implemented interface.

### Résumé français

La documentation ESPHome signale une limite ESP-IDF 5.5.6 lors de reconnexions répétées avec des clés enregistrées; son effet précis sur tous nos échanges reste à isoler. Le jumelage est lent, le transport direct FFE4 est expérimental, et une installation vierge doit être reproduite indépendamment. Le temps est estimé et peut devenir inconnu. Le projet ne remplace pas toutes les fonctions du contrôleur. Ne pas supprimer les associations officielles pour contourner ces limites.

## Next validation / Prochaines validations

- Independent initial installation with exact model/firmware references.
- Repeated bridge/controller reconnects and several days of normal operation.
- Simultaneous official and HA requests, with explicit source ambiguity documented.
- A complete presence cycle and conditional cancellation.
- Compilation and hardware tests on additional ESP32/ESPHome versions before widening the matrix.

Reports should use the [compatibility issue template](../.github/ISSUE_TEMPLATE/compatibility.yml) and omit MAC addresses, network details, serial numbers and household activity logs.

## Guided discovery 0.2.1 / Découverte guidée 0.2.1

Portable tests cover incoming-client slots, corrupt/unrelated packets, valid-state evidence, disconnect/reconnect, stale evidence, expiry, clock rollover and the saved-record format. Both unconfigured and legacy YAML configurations are checked in CI. On the original already bonded bridge, the main controller reconnected without another wall-menu + action, appeared as Candidate 1 and supplied valid state evidence. Explicit confirmation saved the address and closed discovery without changing the connection. After removing the YAML address and performing another OTA/reboot, the correct peer was restored from NVS. The initial blob format had failed with NVS_NOT_ENOUGH_SPACE; the compact uint64 format succeeded without any storage/bond cleanup. This does not validate a blank-board installation or extended reconnect reliability.

Les tests portables couvrent candidats, trames corrompues/étrangères, état valide, déconnexion/reconnexion, expiration, débordement de l'horloge et format enregistré. Les configurations vierge et historique sont vérifiées en CI. Sur le pont initial déjà jumelé, reconnexion sans nouvel appui sur +, découverte du candidat, état valide puis sauvegarde explicite observés. Adresse retirée du YAML, puis restauration réelle du bon pair après OTA/redémarrage. Le blob initial était refusé pour manque d'espace NVS; le uint64 compact a réussi sans nettoyage des données ou des clés. Une installation vierge et la fiabilité prolongée restent à vérifier.
